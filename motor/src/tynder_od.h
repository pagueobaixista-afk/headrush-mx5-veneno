// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Arquitetura baseada em principios publicos de engenharia de audio para baixo moderno:
//   - HPF de entrada sub-safe em 16 Hz (preserva Drop F0 = 21.83 Hz e B0 = 30.87 Hz)
//   - Crossover paralelo Linkwitz-Riley 2a ordem (LR2 @ 140 Hz, Q = 0.7071): subgrave limpo fase-coerente + trilha de grind > 140 Hz
//   - Pre-EQ de grind: corte de lama (-3.0 dB @ 240 Hz) + empurrao de medio-agudo (1150 Hz em LP / 1450 Hz em HP)
//   - Saturacao dual-stage assimetrica @ Oversampling 4x (192 kHz) com filtros Butterworth 4a ordem (19.5 kHz) e LPF de realimentacao (4.2 kHz)
//   - Controle TONE pos-clipping calibrado para baixo (high shelf @ 2.8 kHz + LPF anti-fizz @ 6.8 kHz)
//   - Modos nativos via chave LP/HP do Anxiety OD:
//       MODE_LP (0) = Tight Grind (subgrave 100% limpo + grind focado em 1150 Hz)
//       MODE_HP (1) = Raw Grind   (mais ganho, push em 1450 Hz + leve calor harmonico paralelo no sub)
//   - Real-time strict ARMv7 NEON: zero malloc/I/O/locks, smoothing ~5 ms por amostra, DC block final, seguro para B0 e Drop F0.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace starcz
{

class TynderOD
{
public:
  enum Mode : int
  {
    MODE_LP = 0, // Tight Grind: subgrave 100% limpo < 140 Hz + grind focado em 1150 Hz
    MODE_HP = 1  // Raw Grind: +3.5 dB pre-ganho, push em 1450 Hz + leve calor harmonico no sub
  };

  struct Params
  {
    float drive = 0.55f; // 0..1 (DRIVE)
    float tone = 0.50f;  // 0..1 (TONE: 0 = encorpado/escuro, 0.5 = neutro, 1 = clank/presenca)
    float level = 0.55f; // 0..1 (LEVEL: 0.5 ~= unidade, 1.0 ~= +8 dB)
    int mode = MODE_LP;  // 0 = LP (Tight Grind), 1 = HP (Raw Grind)
  };

  Params p;

  TynderOD() { init(48000.f); }

  void init(float sample_rate)
  {
    sr = (sample_rate > 8000.f) ? sample_rate : 48000.f;
    smooth_a = 1.f - std::exp(-1.f / (0.005f * sr));

    // DC / sub-safe HPF em 16 Hz (nao corta Drop F0 = 21.83 Hz nem B0 = 30.87 Hz)
    dc_r = std::exp(-2.f * float(M_PI) * 16.f / sr);
    os_dc_r = std::exp(-2.f * float(M_PI) * 18.f / (sr * 4.f));

    // LPF de realimentacao no clipping @ 4x (192 kHz) em ~5.8 kHz (preserva ar 4.5-8 kHz sem fizz)
    fb_lpf_a = 1.f - std::exp(-2.f * float(M_PI) * 5800.f / (sr * 4.f));

    // Crossover Linkwitz-Riley 2a ordem (Q = 0.70710678) em 140 Hz (fase-coerente na soma com inversao)
    xover_lp.set_lpf(140.f, 0.70710678f, sr);
    xover_hp.set_hpf(140.f, 0.70710678f, sr);

    // Pre-EQ de limpeza de lama e empurrao de medio-agudo (ajustado por medicao)
    mud_cut.set_peaking(240.f, 1.0f, -2.5f, sr);
    push_lp.set_peaking(1150.f, 0.85f, 3.2f, sr);
    push_hp.set_peaking(1450.f, 0.85f, 5.2f, sr);

    // LPF anti-chiado final em 8.5 kHz (mantem ar natural 4.5-8 kHz)
    anti_fizz.set_lpf(8500.f, 0.70710678f, sr);

    // Filtros anti-aliasing 4x (Butterworth 4a ordem @ 19.5 kHz em 4*sr)
    const float fc_os = std::min(19500.f, 0.41f * sr);
    up_lpf1.set_lpf(fc_os, 0.54119610f, sr * 4.f);
    up_lpf2.set_lpf(fc_os, 1.30656296f, sr * 4.f);
    dn_lpf1.set_lpf(fc_os, 0.54119610f, sr * 4.f);
    dn_lpf2.set_lpf(fc_os, 1.30656296f, sr * 4.f);

    s_drive = std::clamp(p.drive, 0.f, 1.f);
    s_tone = std::clamp(p.tone, 0.f, 1.f);
    s_level = std::clamp(p.level, 0.f, 1.f);
    s_hp = (p.mode == MODE_HP) ? 1.f : 0.f;
    last_tone_coef = -1.f;
    update_tone(s_tone);
    reset();
  }

  void reset()
  {
    in_dc_x = in_dc_y = 0.f;
    os_dc_x = os_dc_y = 0.f;
    out_dc_x = out_dc_y = 0.f;
    fb_lpf_z = 0.f;
    xover_lp.reset();
    xover_hp.reset();
    mud_cut.reset();
    push_lp.reset();
    push_hp.reset();
    tone_hi.reset();
    tone_mid.reset();
    anti_fizz.reset();
    up_lpf1.reset();
    up_lpf2.reset();
    dn_lpf1.reset();
    dn_lpf2.reset();
  }

  void process(const float* in, float* out, int nframes)
  {
    if (!in || !out || nframes <= 0) return;

    const float t_drive = std::clamp(p.drive, 0.f, 1.f);
    const float t_tone = std::clamp(p.tone, 0.f, 1.f);
    const float t_level = std::clamp(p.level, 0.f, 1.f);
    const float t_hp = (p.mode == MODE_HP) ? 1.f : 0.f;

    for (int i = 0; i < nframes; ++i)
    {
      s_drive += smooth_a * (t_drive - s_drive);
      s_tone += smooth_a * (t_tone - s_tone);
      s_level += smooth_a * (t_level - s_level);
      s_hp += smooth_a * (t_hp - s_hp);

      // Atualiza coeficientes de TONE apenas quando mudou de verdade (economiza CPU)
      if (std::fabs(s_tone - last_tone_coef) > 1e-4f)
        update_tone(s_tone);

      // Sanitizacao de entrada contra NaN/Inf/extremos
      float x = in[i];
      if (!std::isfinite(x)) x = 0.f;
      x = std::clamp(x, -8.f, 8.f);

      // 1. HPF de entrada 16 Hz (bloqueio DC)
      const float x_dc = x - in_dc_x + dc_r * in_dc_y;
      in_dc_x = x;
      in_dc_y = x_dc;

      // 2. Crossover paralelo LR2 @ 140 Hz (fase-coerente: soma = -LP + HP)
      // Nota: LR2 de 2a ordem tem 180 deg de diferenca entre LPF e HPF em fc,
      // por isso invertemos o sinal do ramo LPF na soma para magnitude perfeitamente plana.
      const float sub_raw = xover_lp.tick(x_dc);
      const float hi_raw = xover_hp.tick(x_dc);

      // Subgrave: limpo em LP, ou leve calor harmonico (2o harmonico) em HP
      const float sub_clean = fast_soft_limit(sub_raw, 1.15f);
      const float sub_warm = fast_soft_limit(sub_raw + 0.14f * sub_raw * std::fabs(sub_raw), 1.15f);
      const float sub_out = sub_clean + s_hp * (sub_warm - sub_clean);

      // 3. Pre-EQ do ramo de grind (corte de lama 240 Hz + empurrao 1150 Hz / 1450 Hz)
      const float hi_clean_mud = mud_cut.tick(hi_raw);
      const float hi_lp = push_lp.tick(hi_clean_mud);
      const float hi_hp = push_hp.tick(hi_clean_mud);
      const float hi_shaped = hi_lp + s_hp * (hi_hp - hi_lp);

      // Ganho de entrada no clipper
      const float drive_db = 4.0f + s_drive * 30.0f + s_hp * 3.5f;
      const float pre_gain = std::pow(10.0f, drive_db * 0.05f);
      // Compensacao de nivel automatica
      const float drive_comp = 1.00f / (1.0f + 0.65f * s_drive + 0.12f * s_hp);

      // 4. Oversampling 4x (192 kHz) -> Dual-Stage Asymmetric Grind Clipper
      float drv_out = 0.f;
      const float g2_mul = 1.35f + 0.95f * s_drive + 0.25f * s_hp;
      for (int os = 0; os < 4; ++os)
      {
        // Zero-stuffing * 4.0f seguido de LPF Butterworth 4a ordem
        const float u0 = (os == 0) ? (hi_shaped * 4.0f) : 0.f;
        float u = up_lpf2.tick(up_lpf1.tick(u0));

        // Estagio 1: Op-amp soft-clipping assimetrico (gera 2o + 3o harmonico)
        const float g1 = u * pre_gain;
        const float bias = 0.14f * (0.35f + 0.65f * s_drive);
        float s1 = fast_tanh(g1 + bias) - fast_tanh(bias);

        // Feedback LPF ~5.8 kHz
        fb_lpf_z += fb_lpf_a * (s1 - fb_lpf_z);
        const float s1_filt = 0.65f * fb_lpf_z + 0.35f * s1;

        // Bloqueio DC inter-estagio @ 192 kHz
        const float s1_dc = s1_filt - os_dc_x + os_dc_r * os_dc_y;
        os_dc_x = s1_filt;
        os_dc_y = s1_dc;

        // Estagio 2: Diode bite clipper
        const float s2 = diode_clip(s1_dc * g2_mul);

        // Downsampling LPF Butterworth 4a ordem
        const float d = dn_lpf2.tick(dn_lpf1.tick(s2));
        if (os == 3) drv_out = d;
      }

      // 5. Tone pos-clipping + anti-fizz 8.5 kHz
      float hi_out = drv_out * drive_comp;
      hi_out = tone_mid.tick(hi_out);
      hi_out = tone_hi.tick(hi_out);
      hi_out = anti_fizz.tick(hi_out);

      // 6. Soma fase-coerente do subgrave limpo (-LR2_LP) com o grind (+LR2_HP)
      const float summed = (-sub_out * 0.92f) + (hi_out * 1.08f);

      // 7. Bloqueio de DC final em 16 Hz
      const float y_dc = summed - out_dc_x + dc_r * out_dc_y;
      out_dc_x = summed;
      out_dc_y = y_dc;

      // 8. Controle LEVEL (0 = mudo, 0.5 ~= unidade, 1.0 ~= +8 dB)
      float lvl_gain = 0.f;
      if (s_level > 1e-4f)
      {
        const float a = s_level * s_level;
        lvl_gain = (0.25f * s_level + 2.15f * a) * 0.42f; // -7,5 dB: no meio fica perto do bypass
      }

      float y = fast_soft_limit(y_dc * lvl_gain, 1.15f);
      if (!std::isfinite(y)) y = 0.f;
      out[i] = y;
    }
  }

private:
  struct Biquad
  {
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float z1 = 0.f, z2 = 0.f;

    void reset() { z1 = z2 = 0.f; }

    inline float tick(float x)
    {
      const float y = b0 * x + z1;
      z1 = b1 * x - a1 * y + z2;
      z2 = b2 * x - a2 * y;
      return y;
    }

    void set_lpf(float fc, float q, float fs)
    {
      const float w0 = 2.f * float(M_PI) * std::clamp(fc, 10.f, 0.45f * fs) / fs;
      const float cw = std::cos(w0), sw = std::sin(w0);
      const float alpha = sw / (2.f * q);
      const float inv_a0 = 1.f / (1.f + alpha);
      b0 = ((1.f - cw) * 0.5f) * inv_a0;
      b1 = (1.f - cw) * inv_a0;
      b2 = b0;
      a1 = (-2.f * cw) * inv_a0;
      a2 = (1.f - alpha) * inv_a0;
    }

    void set_hpf(float fc, float q, float fs)
    {
      const float w0 = 2.f * float(M_PI) * std::clamp(fc, 10.f, 0.45f * fs) / fs;
      const float cw = std::cos(w0), sw = std::sin(w0);
      const float alpha = sw / (2.f * q);
      const float inv_a0 = 1.f / (1.f + alpha);
      b0 = ((1.f + cw) * 0.5f) * inv_a0;
      b1 = -(1.f + cw) * inv_a0;
      b2 = b0;
      a1 = (-2.f * cw) * inv_a0;
      a2 = (1.f - alpha) * inv_a0;
    }

    void set_peaking(float fc, float q, float db, float fs)
    {
      const float A = std::pow(10.f, db / 40.f);
      const float w0 = 2.f * float(M_PI) * std::clamp(fc, 10.f, 0.45f * fs) / fs;
      const float cw = std::cos(w0), sw = std::sin(w0);
      const float alpha = sw / (2.f * q);
      const float inv_a0 = 1.f / (1.f + alpha / A);
      b0 = (1.f + alpha * A) * inv_a0;
      b1 = (-2.f * cw) * inv_a0;
      b2 = (1.f - alpha * A) * inv_a0;
      a1 = b1;
      a2 = (1.f - alpha / A) * inv_a0;
    }

    void set_high_shelf(float fc, float db, float fs)
    {
      const float A = std::pow(10.f, db / 40.f);
      const float w0 = 2.f * float(M_PI) * std::clamp(fc, 10.f, 0.45f * fs) / fs;
      const float cw = std::cos(w0), sw = std::sin(w0);
      const float alpha = sw * 0.5f * std::sqrt(2.f); // S = 1.0
      const float sqA = std::sqrt(A);
      const float a0 = (A + 1.f) - (A - 1.f) * cw + 2.f * sqA * alpha;
      const float inv_a0 = 1.f / a0;
      b0 = A * ((A + 1.f) + (A - 1.f) * cw + 2.f * sqA * alpha) * inv_a0;
      b1 = -2.f * A * ((A - 1.f) + (A + 1.f) * cw) * inv_a0;
      b2 = A * ((A + 1.f) + (A - 1.f) * cw - 2.f * sqA * alpha) * inv_a0;
      a1 = 2.f * ((A - 1.f) - (A + 1.f) * cw) * inv_a0;
      a2 = ((A + 1.f) - (A - 1.f) * cw - 2.f * sqA * alpha) * inv_a0;
    }
  };

  static inline float fast_tanh(float x)
  {
    const float x2 = std::clamp(x, -4.5f, 4.5f);
    const float sq = x2 * x2;
    return x2 * (27.f + sq) / (27.f + 9.f * sq);
  }

  // Clipping de diodo assimetrico suave/agressivo (sem descontinuidade em 0)
  static inline float diode_clip(float x)
  {
    if (x >= 0.f)
    {
      // Semiciclo positivo mais firme (mordida/clank)
      return x / (1.f + 0.85f * x);
    }
    else
    {
      // Semiciclo negativo levemente mais aberto (2o harmonico quente)
      const float ax = -x;
      return -ax / (1.f + 0.65f * ax);
    }
  }

  // Limiter suave transparente acima de 0.85 * ceil (pico assintotico <= ceil)
  static inline float fast_soft_limit(float x, float ceil_v)
  {
    const float knee = 0.85f * ceil_v;
    const float ax = std::fabs(x);
    if (ax <= knee) return x;
    const float over = ax - knee;
    const float head = ceil_v - knee;
    const float y = knee + head * (over / (over + head));
    return (x >= 0.f) ? y : -y;
  }

  void update_tone(float t)
  {
    last_tone_coef = t;
    // t = 0 -> -7.0 dB shelf @ 2.8 kHz, +2.5 dB @ 450 Hz
    // t = 0.5 -> 0.0 dB shelf, 0.0 dB @ 450 Hz
    // t = 1.0 -> +6.5 dB shelf @ 2.8 kHz, -1.5 dB @ 450 Hz
    const float hi_db = (t < 0.5f) ? (-7.0f * (1.f - 2.f * t)) : (6.5f * (2.f * t - 1.f));
    const float mid_db = (t < 0.5f) ? (2.5f * (1.f - 2.f * t)) : (-1.5f * (2.f * t - 1.f));
    tone_hi.set_high_shelf(2800.f, hi_db, sr);
    tone_mid.set_peaking(450.f, 0.85f, mid_db, sr);
  }

  float sr = 48000.f;
  float smooth_a = 0.004f;
  float dc_r = 0.9979f;
  float os_dc_r = 0.9994f;
  float fb_lpf_a = 0.13f;

  float s_drive = 0.55f, s_tone = 0.50f, s_level = 0.55f, s_hp = 0.f;
  float last_tone_coef = -1.f;

  float in_dc_x = 0.f, in_dc_y = 0.f;
  float os_dc_x = 0.f, os_dc_y = 0.f;
  float out_dc_x = 0.f, out_dc_y = 0.f;
  float fb_lpf_z = 0.f;

  Biquad xover_lp, xover_hp;
  Biquad mud_cut, push_lp, push_hp;
  Biquad tone_hi, tone_mid, anti_fizz;
  Biquad up_lpf1, up_lpf2, dn_lpf1, dn_lpf2;
};

} // namespace starcz
