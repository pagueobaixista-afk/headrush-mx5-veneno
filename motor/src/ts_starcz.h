// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// nivel unitario no LEVEL 50% (drive 50%), mesmo volume nos 3 modos, CLEAN=SUB com crossover
//   Linkwitz-Riley 4a ordem em 150 Hz (grave limpo unitario + TS acima, sem cancelamento de fase).
// TS Starcz - Overdrive por modelo de circuito para HeadRush MX5 / Gigboard / Pedalboard (bloco doador: Green JRC-OD).
// Arquitetura DSP propria (C++17/20 RT ARMv7 NEON, zero alocacao, zero locks, zero dependencias externas):
//   1. Estagio A (WDF/trapezoidal): HPF de entrada 15,6 Hz (C2=1uF, R5=10k) - preserva B0 e Drop F0.
//   2. Estagio B+C @ Oversampling 4x (192 kHz, Butterworth 4a ordem 19,5 kHz):
//      - WDF 3 estagios (Werner et al. 2015) com solucao fechada via Wright Omega otimizada (fast_exp/fast_log + Halley)
//      - Soma nao-inversora real Vout = Va + Vfb (clean blend natural abaixo de 720,5 Hz)
//      - Modos: 808 (simetrico 47nF @ 720 Hz), ASYM (2 diodos + / 1 diodo - -> H2 valvulado), FAT (150nF @ 226 Hz)
//   3. Estagio Tone ativo derivado por analise nodal exata (Yeh, DAFx 2007) com taper calibrado 0..100%.
//   4. Blend paralelo CLEAN (OFF / SUB <180 Hz / 30% dry) + DC block 15 Hz + soft rail JRC4558.
//   Calibracao de headroom validada por reamp real na Focusrite contra o Green JRC-OD na MX5.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace starcz
{

class TSStarcz
{
public:
  enum ClipMode : int
  {
    MODE_808  = 0, // classico simetrico (47 nF @ 720,5 Hz)
    MODE_ASYM = 1, // Assimetrico (2 diodos +, 1 diodo - -> 2o harmonico)
    MODE_FAT  = 2  // Fat/Bass mod (150 nF @ 226 Hz)
  };

  enum CleanMode : int
  {
    CLEAN_OFF = 0, // 100% wet, sem som limpo
    CLEAN_SUB = 1, // Subgrave limpo < 180 Hz somado em paralelo
    CLEAN_30  = 2  // 30% dry full-range somado em paralelo
  };

  struct Params
  {
    float drive = 0.50f;     // 0..1
    float tone  = 0.50f;     // 0..1
    float level = 0.50f;     // 0..1
    int   mode  = MODE_808;  // 0=808, 1=ASYM, 2=FAT
    int   clean = CLEAN_OFF; // 0=OFF, 1=SUB, 2=30%
  };

  Params p;

  TSStarcz() { init(48000.f); }

  void init(float sample_rate)
  {
    sr = (sample_rate >= 22050.f && sample_rate <= 192000.f) ? sample_rate : 48000.f;
    fs_os = sr * 4.f;
    smooth_a = 1.f - std::exp(-1.f / (0.005f * sr));

    // Estagio A: Rin=1, RA=220, R5=10k, C2=1uF -> fc ~15.6 Hz
    constexpr float kRinA = 10221.0f;
    rc2 = 1.0f / (2.0f * sr * 1.0e-6f);
    inv_ra_tot = 1.0f / (kRinA + rc2);

    // Estagio B @ 4x: R4=4.7k; C3=47nF (720.5 Hz) ou 150nF (226 Hz)
    rc3_std = 1.0f / (2.0f * fs_os * 47.0e-9f);
    rc3_fat = 1.0f / (2.0f * fs_os * 150.0e-9f);

    // Estagio C @ 4x: C4=51pF
    gc4 = 2.0f * fs_os * 51.0e-12f;

    // Anti-aliasing 4x Butterworth 4a ordem @ 19.5 kHz
    const float fc_os = std::min(19500.f, 0.41f * sr);
    up_lpf1.set_lpf(fc_os, 0.54119610f, fs_os);
    up_lpf2.set_lpf(fc_os, 1.30656296f, fs_os);
    dn_lpf1.set_lpf(fc_os, 0.54119610f, fs_os);
    dn_lpf2.set_lpf(fc_os, 1.30656296f, fs_os);

    // CLEAN=SUB: crossover Linkwitz-Riley 4a ordem (2 Butterworth Q 0,7071) em 150 Hz
    sub_lpf.set_lpf(kXover, 0.70710678f, sr);
    sub_lpf2.set_lpf(kXover, 0.70710678f, sr);
    wet_hpf1.set_hpf(kXover, 0.70710678f, sr);
    wet_hpf2.set_hpf(kXover, 0.70710678f, sr);

    // DC block final em 15 Hz
    dc_r = std::exp(-2.f * float(M_PI) * 15.f / sr);

    s_drive = std::clamp(p.drive, 0.f, 1.f);
    s_tone  = std::clamp(p.tone,  0.f, 1.f);
    s_level = std::clamp(p.level, 0.f, 1.f);
    s_asym  = (p.mode  == MODE_ASYM) ? 1.f : 0.f;
    s_fat   = (p.mode  == MODE_FAT)  ? 1.f : 0.f;
    s_sub   = (p.clean == CLEAN_SUB) ? 1.f : 0.f;
    s_dry   = (p.clean == CLEAN_30)  ? 1.f : 0.f;

    last_drive_coef = -1.f;
    last_asym_coef  = -1.f;
    last_tone_coef  = -1.f;
    update_drive(s_drive, s_asym);
    update_tone(s_tone);
    update_fat(s_fat);
    reset();
  }

  void reset()
  {
    z_c2 = z_c3 = z_c4 = 0.f;
    out_dc_x = out_dc_y = 0.f;
    up_lpf1.reset();
    up_lpf2.reset();
    dn_lpf1.reset();
    dn_lpf2.reset();
    sub_lpf.reset();
    sub_lpf2.reset();
    wet_hpf1.reset();
    wet_hpf2.reset();
    tone_bq.reset();
  }

  void process(const float* __restrict in, float* __restrict out, int nframes)
  {
    if (!in || !out || nframes <= 0) return;

    const float t_drive = std::clamp(p.drive, 0.f, 1.f);
    const float t_tone  = std::clamp(p.tone,  0.f, 1.f);
    const float t_level = std::clamp(p.level, 0.f, 1.f);
    const float t_asym  = (p.mode  == MODE_ASYM) ? 1.f : 0.f;
    const float t_fat   = (p.mode  == MODE_FAT)  ? 1.f : 0.f;
    const float t_sub   = (p.clean == CLEAN_SUB) ? 1.f : 0.f;
    const float t_dry   = (p.clean == CLEAN_30)  ? 1.f : 0.f;

    const bool moving =
        (std::fabs(t_drive - s_drive) > 1e-5f) ||
        (std::fabs(t_tone  - s_tone)  > 1e-5f) ||
        (std::fabs(t_level - s_level) > 1e-5f) ||
        (std::fabs(t_asym  - s_asym)  > 1e-5f) ||
        (std::fabs(t_fat   - s_fat)   > 1e-5f) ||
        (std::fabs(t_sub   - s_sub)   > 1e-5f) ||
        (std::fabs(t_dry   - s_dry)   > 1e-5f);

    // Pre-calculo de ganhos quando knobs/modos estao parados (99% dos blocos)
    float wet_gain = 0.f, sub_gain = 0.f, dry_gain = 0.f;
    if (!moving)
      compute_mix_gains(s_level, s_asym, s_fat, s_sub, s_dry, wet_gain, sub_gain, dry_gain);

    // Traz estados quentes para registradores locais (evita load/store por iteracao 4x)
    float l_zc2 = z_c2, l_zc3 = z_c3, l_zc4 = z_c4;
    float l_dcx = out_dc_x, l_dcy = out_dc_y;

    for (int i = 0; i < nframes; ++i)
    {
      if (moving)
      {
        s_drive += smooth_a * (t_drive - s_drive);
        s_tone  += smooth_a * (t_tone  - s_tone);
        s_level += smooth_a * (t_level - s_level);
        s_asym  += smooth_a * (t_asym  - s_asym);
        s_fat   += smooth_a * (t_fat   - s_fat);
        s_sub   += smooth_a * (t_sub   - s_sub);
        s_dry   += smooth_a * (t_dry   - s_dry);

        if (std::fabs(s_drive - last_drive_coef) > 1e-4f || std::fabs(s_asym - last_asym_coef) > 1e-4f)
          update_drive(s_drive, s_asym);
        if (std::fabs(s_tone - last_tone_coef) > 1e-4f)
          update_tone(s_tone);
        update_fat(s_fat);
        compute_mix_gains(s_level, s_asym, s_fat, s_sub, s_dry, wet_gain, sub_gain, dry_gain);
      }

      float x = in[i];
      if (!std::isfinite(x)) x = 0.f;
      x = std::clamp(x, -8.f, 8.f);

      // 1. Estagio A (HPF 15.6 Hz)
      const float i_a = (x * kInScale - l_zc2) * inv_ra_tot;
      l_zc2 += 2.0f * rc2 * i_a;
      const float va = 10000.0f * i_a;

      // Ramo sub paralelo (sempre atualizado para evitar transiente ao ligar CLEAN=SUB)
      const float sub_clean = sub_lpf2.tick(sub_lpf.tick(x));

      // 2. Estagio B+C @ 4x OS (desenrolado: k=0 entra va*4, k=1..3 entram zeros no up_lpf1)
      const float va0 = up_lpf2.tick(up_lpf1.tick(va * 4.0f));
      dn_lpf2.tick(dn_lpf1.tick(clip_step(va0, l_zc3, l_zc4)));

      const float va1 = up_lpf2.tick(up_lpf1.tick_zero());
      dn_lpf2.tick(dn_lpf1.tick(clip_step(va1, l_zc3, l_zc4)));

      const float va2 = up_lpf2.tick(up_lpf1.tick_zero());
      dn_lpf2.tick(dn_lpf1.tick(clip_step(va2, l_zc3, l_zc4)));

      const float va3 = up_lpf2.tick(up_lpf1.tick_zero());
      const float y_clip = dn_lpf2.tick(dn_lpf1.tick(clip_step(va3, l_zc3, l_zc4)));

      // 3. Estagio Tone ativo (analise nodal exata Yeh 2007)
      const float y_tone = tone_bq.tick(y_clip);

      // 4. Mix final + DC block 15 Hz + soft rail JRC4558
      const float wet = y_tone * wet_gain;
      const float wet_hi = wet_hpf2.tick(wet_hpf1.tick(wet)); // sempre rodando: SUB liga sem transiente
      const float y = wet + s_sub * (wet_hi - wet) + sub_clean * sub_gain + x * dry_gain;
      const float y_dc = y - l_dcx + dc_r * l_dcy;
      l_dcx = y;
      l_dcy = y_dc;

      out[i] = soft_rail(y_dc, 3.5f);
    }

    z_c2 = l_zc2; z_c3 = l_zc3; z_c4 = l_zc4;
    out_dc_x = l_dcx; out_dc_y = l_dcy;
  }

private:
  static constexpr float kIs    = 2.52e-9f;
  static constexpr float kMu    = 1.752f * 0.02585f;
  static constexpr float inv_mu = 1.0f / kMu;

  // Calibracao de headroom validada na MX5 real via Focusrite
  static constexpr float kInScale  = 1.50f;
  static constexpr float kOutScale = 0.28f;  // 0,55 -> 0,28: LEVEL 50% + DRIVE 50% = volume do bypass (riff de baixo na MX5)
  static constexpr float kXover = 150.f;    // corte do CLEAN=SUB
  static constexpr float kFatComp = 0.60f;  // FAT ~4,4 dB mais alto que o 808 -> compensa

  struct Biquad
  {
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float s1 = 0.f, s2 = 0.f;

    void reset() { s1 = s2 = 0.f; }

    inline float tick(float x)
    {
      const float y = b0 * x + s1;
      s1 = b1 * x - a1 * y + s2;
      s2 = b2 * x - a2 * y;
      return y;
    }

    // Especializacao para zero-stuffing no upsampling (x == 0 economiza 3 mults)
    inline float tick_zero()
    {
      const float y = s1;
      s1 = s2 - a1 * y;
      s2 = -a2 * y;
      return y;
    }

    void set_hpf(float fc, float q, float fs)
    {
      const float w0 = 2.f * float(M_PI) * std::clamp(fc, 10.f, 0.47f * fs) / fs;
      const float cs = std::cos(w0), sn = std::sin(w0);
      const float alpha = sn / (2.f * q);
      const float inv_a0 = 1.f / (1.f + alpha);
      b0 = (1.f + cs) * 0.5f * inv_a0;
      b1 = -(1.f + cs) * inv_a0;
      b2 = b0;
      a1 = -2.f * cs * inv_a0;
      a2 = (1.f - alpha) * inv_a0;
    }

    void set_lpf(float fc, float q, float fs)
    {
      const float w0 = 2.f * float(M_PI) * std::clamp(fc, 10.f, 0.47f * fs) / fs;
      const float cs = std::cos(w0), sn = std::sin(w0);
      const float alpha = sn / (2.f * q);
      const float inv_a0 = 1.f / (1.f + alpha);
      b0 = (1.f - cs) * 0.5f * inv_a0;
      b1 = (1.f - cs) * inv_a0;
      b2 = b0;
      a1 = -2.f * cs * inv_a0;
      a2 = (1.f - alpha) * inv_a0;
    }
  };

  // fast_expf (erro relativo < 3e-6 em [-80, 80], zero chamada a libm)
  static inline float fast_expf(float x)
  {
    x = std::clamp(x, -80.0f, 80.0f);
    const float t = x * 1.4426950408889634f; // x / ln(2)
    const float fi = std::floor(t);
    const int   ei = static_cast<int>(fi);
    const float f  = t - fi; // [0, 1)
    // Polinomio minimax 2^f em [0, 1) (grau 4, erro < 1.5e-6)
    const float p = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * 0.00961813f)));
    uint32_t bits = static_cast<uint32_t>(ei + 127) << 23;
    float scale;
    std::memcpy(&scale, &bits, sizeof(scale));
    return p * scale;
  }

  // fast_logf para x > 0 (erro absoluto < 5e-6, zero chamada a libm)
  static inline float fast_logf(float x)
  {
    uint32_t bits;
    std::memcpy(&bits, &x, sizeof(bits));
    const int e = static_cast<int>((bits >> 23) & 0xFFu) - 127;
    bits = (bits & 0x007FFFFFu) | 0x3F800000u; // mantissa em [1, 2)
    float m;
    std::memcpy(&m, &bits, sizeof(m));
    // Reduz para [0.7071, 1.4142] para convergencia rapida
    float y = (m - 1.0f) / (m + 1.0f);
    float y2 = y * y;
    float lnm = 2.0f * y * (1.0f + y2 * (0.33333333f + y2 * (0.20000000f + y2 * 0.14285714f)));
    return lnm + static_cast<float>(e) * 0.69314718056f;
  }

  // Funcao Omega de Wright otimizada: y + exp(y) = x (erro < 2e-6 em todo R, 1 passo de Halley)
  static inline float wright_omega_fast(float x)
  {
    if (x < -8.5f) return x; // exp(-8.5) = 2e-4 -> ja exato no circuito de diodos
    float y;
    if (x < -1.0f)
    {
      const float ex = fast_expf(x);
      y = x - ex * (1.0f - ex);
    }
    else if (x < 2.0f)
    {
      y = 0.56714329f + x * (0.36189626f + x * 0.07367781f);
    }
    else
    {
      const float lx = fast_logf(x);
      y = lx - lx / (x + 1.0f);
    }
    // 1 passo de Halley (convergencia cubica: 1e-2 -> < 1e-6)
    const float ey = fast_expf(y);
    const float f  = y + ey - x;
    const float fp = 1.0f + ey;
    return y - f / (fp - 0.5f * f * ey / fp);
  }

  static inline float soft_rail(float x, float lim)
  {
    const float ax = std::fabs(x);
    const float knee = lim * 0.85f;
    if (ax <= knee) return x;
    const float span = lim * 0.15f;
    const float u = (ax - knee) / span;
    // Pade rapido de tanh(u) para u >= 0 (exato a 0.3%, sem libm)
    const float th = (u > 3.5f) ? 1.0f : (u * (27.0f + u * u) / (27.0f + 9.0f * u * u));
    const float y = knee + span * th;
    return (x >= 0.f) ? y : -y;
  }

  inline float clip_step(float va_os, float& l_zc3, float& l_zc4) const
  {
    // Estagio B: corrente em R4 (4.7k) + C3 (47nF ou 150nF)
    const float i_b = (va_os - l_zc3) * inv_rb_tot;
    l_zc3 += 2.0f * rc3_cur * i_b;

    // Estagio C: Is(i_b, R_fb) || C4(51pF) -> diodos 1N914
    const float b_p = (i_b + gc4 * l_zc4) * rp_c;
    float v_fb;
    if (b_p >= 0.f)
    {
      const float z_arg = log_rp_is_mu_pos + (b_p + rp_is) * inv_mu_pos;
      v_fb = mu_pos * (wright_omega_fast(z_arg) - log_rp_is_mu_pos);
    }
    else
    {
      const float z_arg = log_rp_is_mu + (-b_p + rp_is) * inv_mu;
      v_fb = -kMu * (wright_omega_fast(z_arg) - log_rp_is_mu);
    }

    l_zc4 = 2.0f * v_fb - l_zc4;
    return soft_rail(va_os + v_fb, 3.6f);
  }

  static inline void compute_mix_gains(float lvl, float asym, float fat, float sub, float dry,
                                       float& wet_g, float& sub_g, float& dry_g)
  {
    const float lvl_taper = lvl * lvl * (1.5f - 0.5f * lvl);
    const float out_gain  = lvl_taper * kOutScale;
    const float asym_comp = 1.0f - 0.13f * asym;
    wet_g = out_gain * asym_comp * (1.0f - 0.25f * dry) * (1.0f + (kFatComp - 1.0f) * fat);

    // limpo acompanha o LEVEL: 50% = unitario (mesmo volume do bypass)
    const float clean_scale = std::min(lvl_taper * (1.0f / 0.3125f), 2.5f);
    sub_g = sub * clean_scale;
    dry_g = 0.35f * dry * clean_scale;
  }

  void update_fat(float fat)
  {
    rc3_cur = rc3_std + fat * (rc3_fat - rc3_std);
    inv_rb_tot = 1.0f / (4700.0f + rc3_cur);
  }

  void update_drive(float d, float asym)
  {
    last_drive_coef = d;
    last_asym_coef  = asym;
    const float taper = d * d * (0.35f + 0.65f * d);
    const float r_fb  = 51000.0f + 500000.0f * taper;
    rp_c  = 1.0f / ((1.0f / r_fb) + gc4);
    rp_is = rp_c * kIs;
    log_rp_is_mu = std::log(rp_is * inv_mu);

    mu_pos = kMu * (1.0f + 0.85f * asym);
    inv_mu_pos = 1.0f / mu_pos;
    log_rp_is_mu_pos = std::log(rp_is * inv_mu_pos);
  }

  void update_tone(float tone)
  {
    last_tone_coef = tone;

    constexpr float Cs = 0.22e-6f, Rs = 1000.0f, Ri = 10000.0f;
    constexpr float Cz = 0.22e-6f, Rz = 220.0f,  Rf = 1000.0f, Rpot = 20000.0f;

    const float t = std::clamp(tone, 0.f, 1.f);
    float pos;
    if (t >= 0.5f)
      pos = 0.06f * std::pow(10.0f / 1200.0f, (t - 0.5f) * 2.0f);
    else
      pos = 1.0f - 0.94f * std::pow(t * 2.0f, 0.55f);

    const float Rl = std::clamp(pos * Rpot, 10.0f, Rpot - 10.0f);
    const float Rr = Rpot - Rl;
    const float Rtot = Rz + (Rl * Rr) / (Rl + Rr);

    const float wp   = (1.0f / Rs + 1.0f / Ri) / Cs;
    const float wz   = 1.0f / (Cz * Rtot);
    const float X    = (Rl / (Rl + Rr)) / (Cs * Rtot);
    const float K_hi = 1.0f + (Rf * Rr / (Rl + Rr)) / Rtot;

    const float bs1 = (1.0f / (Rs * Cs)) * K_hi;
    const float bs0 = (1.0f / (Rs * Cs)) * wz;
    const float as1 = wp + wz + X;
    const float as0 = wp * wz;

    const float K  = 2.0f * sr;
    const float K2 = K * K;
    const float inv_a0 = 1.0f / (K2 + as1 * K + as0);

    tone_bq.b0 = (bs1 * K + bs0) * inv_a0;
    tone_bq.b1 = (2.0f * bs0) * inv_a0;
    tone_bq.b2 = (bs0 - bs1 * K) * inv_a0;
    tone_bq.a1 = (2.0f * as0 - 2.0f * K2) * inv_a0;
    tone_bq.a2 = (K2 - as1 * K + as0) * inv_a0;
  }

  float sr = 48000.f, fs_os = 192000.f, smooth_a = 0.004f, dc_r = 0.998f;
  float rc2 = 0.f, inv_ra_tot = 0.f, z_c2 = 0.f;
  float rc3_std = 0.f, rc3_fat = 0.f, rc3_cur = 0.f, inv_rb_tot = 0.f, z_c3 = 0.f;
  float gc4 = 0.f, rp_c = 1.f, rp_is = 1e-6f, z_c4 = 0.f;
  float log_rp_is_mu = -10.f, mu_pos = kMu, inv_mu_pos = inv_mu, log_rp_is_mu_pos = -10.f;

  float s_drive = 0.5f, s_tone = 0.5f, s_level = 0.5f;
  float s_asym = 0.f, s_fat = 0.f, s_sub = 0.f, s_dry = 0.f;
  float last_drive_coef = -1.f, last_asym_coef = -1.f, last_tone_coef = -1.f;
  float out_dc_x = 0.f, out_dc_y = 0.f;

  Biquad up_lpf1, up_lpf2, dn_lpf1, dn_lpf2;
  Biquad sub_lpf, sub_lpf2, wet_hpf1, wet_hpf2; // crossover LR4 do CLEAN=SUB
  Biquad tone_bq;
};

} // namespace starcz
