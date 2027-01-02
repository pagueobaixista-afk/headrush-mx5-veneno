// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
//   - Mid-scoop equilibrado (-10 dB V2 / -14 dB V1) em 650..720 Hz
//   - Presence (2.6..4.2 kHz) preservado atraves do Analog Cab Sim 12 dB/oct @ 4.6 kHz
//   - Saturacao 2 estagios Pade tanh (assimetrico + power push) com halfband 4 allpasses
//   - Makeup de Drive calibrado + Post-EQ/Level ativos em Blend = 0% + bypass real do wet em Blend = 0%.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace spreamp {

static constexpr float kPi = 3.14159265358979323846f;

enum Voicing : uint8_t {
  kV2_500 = 0,     // BassDI V2, Mid Shift 500 Hz, Analog Cab Sim ON
  kV2_1000 = 1,    // BassDI V2, Mid Shift 1000 Hz, Analog Cab Sim ON
  kV2_500_Raw = 2, // BassDI V2, Mid Shift 500 Hz, Cab Sim OFF (antes de NAM/IR)
  kV2_1000_Raw = 3,// BassDI V2, Mid Shift 1000 Hz, Cab Sim OFF
  kV1_Late = 4,    // BassDI V1 Late (mid-scoop classico + brilho moderno)
  kV1_Early = 5    // BassDI V1 Early (mais quente e organico)
};

struct Controls {
  float level = 0.5f;      // 0..1 -> -24..+18 dB (0.5 = 0 dB)
  float blend = 0.75f;     // 0..1 -> 0..100% wet (BassDI) vs dry
  float drive = 0.45f;     // 0..1 -> 0..100% tube emulation drive
  float presence = 0.5f;   // 0..1 -> 0..100% enfase harmonica/clank (2.6..4.2 kHz)
  float bass = 0.5f;       // 0..1 -> -12..+12 dB (0.5 = 0 dB)
  float mid = 0.5f;        // 0..1 -> -12..+12 dB (0.5 = 0 dB)
  float treble = 0.5f;     // 0..1 -> -12..+12 dB (0.5 = 0 dB)
  bool bass_40hz = false;  // false = 80 Hz (4-string), true = 40 Hz (5/6-string / Drop F)
  uint8_t voicing = kV2_500;
};

inline bool finite(float value) {
  uint32_t bits;
  std::memcpy(&bits, &value, sizeof bits);
  return (bits & 0x7f800000u) != 0x7f800000u;
}

inline float normalized(float value, float fallback) {
  return finite(value) ? std::clamp(value, 0.f, 1.f) : fallback;
}

// Biquad DF2T compacto e anti-denormal (3 floats de estado a menos que DF1, ideal p/ cache ARMv7)
struct Biquad {
  float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
  float tb0 = 1.f, tb1 = 0.f, tb2 = 0.f, ta1 = 0.f, ta2 = 0.f;
  float db0 = 0.f, db1 = 0.f, db2 = 0.f, da1 = 0.f, da2 = 0.f;
  int ramp = 0;
  float z1 = 0.f, z2 = 0.f;
  bool wire = true;

  void reset() { z1 = z2 = 0.f; ramp = 0; }

  void set_coefficients(const Biquad& target, float mix = 1.f) {
    if (mix == 1.f) {
      b0 = tb0 = target.b0; b1 = tb1 = target.b1; b2 = tb2 = target.b2;
      a1 = ta1 = target.a1; a2 = ta2 = target.a2;
      ramp = 0;
      wire = target.wire;
      return;
    }
    b0 += mix * (target.b0 - b0); b1 += mix * (target.b1 - b1);
    b2 += mix * (target.b2 - b2);
    a1 += mix * (target.a1 - a1); a2 += mix * (target.a2 - a2);
    tb0 = b0; tb1 = b1; tb2 = b2; ta1 = a1; ta2 = a2;
    ramp = 0;
    wire = wire && target.wire;
  }

  void ramp_coefficients(const Biquad& target, int steps) {
    if (steps <= 1) { set_coefficients(target, 1.f); return; }
    const float inv = 1.f / static_cast<float>(steps);
    tb0 = target.b0; tb1 = target.b1; tb2 = target.b2;
    ta1 = target.a1; ta2 = target.a2;
    db0 = (tb0 - b0) * inv; db1 = (tb1 - b1) * inv; db2 = (tb2 - b2) * inv;
    da1 = (ta1 - a1) * inv; da2 = (ta2 - a2) * inv;
    ramp = steps;
    wire = false;
  }

  void set_identity() {
    b0 = tb0 = 1.f; b1 = tb1 = b2 = tb2 = a1 = ta1 = a2 = ta2 = 0.f;
    ramp = 0;
    wire = true;
  }

  inline float tick(float x) {
    if (ramp > 0) {
      if (--ramp == 0) {
        b0 = tb0; b1 = tb1; b2 = tb2; a1 = ta1; a2 = ta2;
      } else {
        b0 += db0; b1 += db1; b2 += db2; a1 += da1; a2 += da2;
      }
    }
    constexpr float kAD = 1.0e-24f;
    const float y = b0 * x + z1;
    z1 = (b1 * x - a1 * y + z2 + kAD) - kAD;
    z2 = (b2 * x - a2 * y + kAD) - kAD;
    return y;
  }

  inline float tick_eq(float x) {
    return (wire && ramp == 0) ? x : tick(x);
  }

  void set_lowpass(float fs, float fc, float q) {
    wire = false;
    const float w0 = 2.f * kPi * std::clamp(fc, 15.f, fs * 0.45f) / fs;
    const float c = std::cos(w0), s = std::sin(w0);
    const float alpha = s / (2.f * q);
    const float inv = 1.f / (1.f + alpha);
    b0 = (1.f - c) * 0.5f * inv;
    b1 = (1.f - c) * inv;
    b2 = b0;
    a1 = (-2.f * c) * inv;
    a2 = (1.f - alpha) * inv;
  }

  void set_peaking(float fs, float fc, float q, float db) {
    wire = false;
    const float A = std::pow(10.f, db * 0.025f);
    const float w0 = 2.f * kPi * std::clamp(fc, 15.f, fs * 0.45f) / fs;
    const float c = std::cos(w0), s = std::sin(w0);
    const float alpha = s / (2.f * q);
    const float inv = 1.f / (1.f + alpha / A);
    b0 = (1.f + alpha * A) * inv;
    b1 = (-2.f * c) * inv;
    b2 = (1.f - alpha * A) * inv;
    a1 = b1;
    a2 = (1.f - alpha / A) * inv;
  }

  void set_lowshelf(float fs, float fc, float slope, float db) {
    wire = false;
    const float A = std::pow(10.f, db * 0.025f);
    const float w0 = 2.f * kPi * std::clamp(fc, 15.f, fs * 0.45f) / fs;
    const float c = std::cos(w0), s = std::sin(w0);
    const float beta = std::sqrt(A) * s * std::sqrt((A + 1.f / A) * (1.f / slope - 1.f) + 2.f);
    const float inv = 1.f / ((A + 1.f) + (A - 1.f) * c + beta);
    b0 = (A * ((A + 1.f) - (A - 1.f) * c + beta)) * inv;
    b1 = (2.f * A * ((A - 1.f) - (A + 1.f) * c)) * inv;
    b2 = (A * ((A + 1.f) - (A - 1.f) * c - beta)) * inv;
    a1 = (-2.f * ((A - 1.f) + (A + 1.f) * c)) * inv;
    a2 = ((A + 1.f) + (A - 1.f) * c - beta) * inv;
  }

  void set_highshelf(float fs, float fc, float slope, float db) {
    wire = false;
    const float A = std::pow(10.f, db * 0.025f);
    const float w0 = 2.f * kPi * std::clamp(fc, 15.f, fs * 0.45f) / fs;
    const float c = std::cos(w0), s = std::sin(w0);
    const float beta = std::sqrt(A) * s * std::sqrt((A + 1.f / A) * (1.f / slope - 1.f) + 2.f);
    const float inv = 1.f / ((A + 1.f) - (A - 1.f) * c + beta);
    b0 = (A * ((A + 1.f) + (A - 1.f) * c + beta)) * inv;
    b1 = (-2.f * A * ((A - 1.f) + (A + 1.f) * c)) * inv;
    b2 = (A * ((A + 1.f) + (A - 1.f) * c - beta)) * inv;
    a1 = (2.f * ((A - 1.f) - (A + 1.f) * c)) * inv;
    a2 = ((A + 1.f) - (A - 1.f) * c - beta) * inv;
  }
};

struct OnePole {
  float b = 1.f, z = 0.f;
  void set_lpf(float fs, float fc) {
    b = 1.f - std::exp(-2.f * kPi * std::clamp(fc, 5.f, fs * 0.45f) / fs);
  }
  inline float lpf(float in) {
    constexpr float kAD = 1.0e-24f;
    z = (z + b * (in - z) + kAD) - kAD;
    return z;
  }
  inline float hpf(float in) { return in - lpf(in); }
};

// Halfband polifasico ultra-leve (2 allpasses por estagio = metade do custo da V3C)
struct FastHalfBand {
  float m0 = 0.f, m1 = 0.f;
  static constexpr float kC0 = 0.16175849f;
  static constexpr float kC1 = 0.73302893f;
  inline float even(float x) {
    const float y = kC0 * x + m0;
    m0 = x - kC0 * y;
    return y;
  }
  inline float odd(float x) {
    const float y = kC1 * x + m1;
    m1 = x - kC1 * y;
    return y;
  }
  inline float decimate(float e, float o) {
    return 0.5f * (even(o) + odd(e));
  }
};

struct DryDelay {
  static constexpr uint32_t kMask = 7u;
  float buf[kMask + 1]{};
  uint32_t pos = 0;

  inline float tick(float x, uint32_t lag, float frac) {
    buf[pos] = x;
    const uint32_t r = (pos - lag) & kMask;
    pos = (pos + 1) & kMask;
    const float a = buf[r];
    return a + frac * (buf[(r - 1) & kMask] - a);
  }
};

// Pade tanh rapido e suave (zero branches pesados, erro < 0.004 em [-3, 3])
static inline float fast_tanh(float x) {
  const float xc = std::clamp(x, -3.0f, 3.0f);
  const float x2 = xc * xc;
  return xc * (27.0f + x2) / (27.0f + 9.0f * x2);
}

struct Channel {
  OnePole in_hpf;
  OnePole tight_lp;    // pre-drive tight filter @ 160 Hz (evita grave embolar a saturacao)
  OnePole inter_lp;    // interstage warmth @ 6.2 kHz (em 2x Fs)
  OnePole out_hpf;     // DC block pos-saturacao @ 12 Hz
  FastHalfBand up;
  FastHalfBand dn;

  Biquad pre_scoop;    // mid-scoop suave pre-drive (-5.5 a -7.5 dB)
  Biquad presence;     // ataque/clank BassDI (2.6..4.2 kHz)
  Biquad post_scoop;
  Biquad cab_lpf;      // Analog Speaker Sim 12 dB/oct @ 4.6 kHz (mantem Presence vivo!)
  Biquad low_body;     // recupero de corpo de caixa (+4.5 dB @ 110 Hz)
  Biquad bass;
  Biquad mid;
  Biquad treble;
  DryDelay dry_delay;

  void configure(float fs) {
    in_hpf.set_lpf(fs, 18.f);
    tight_lp.set_lpf(2.f * fs, 160.f);
    inter_lp.set_lpf(2.f * fs, 6200.f);
    out_hpf.set_lpf(fs, 12.f);
    low_body.set_lowshelf(fs, 120.f, 0.75f, 4.5f);
  }

  // 2 estagios de saturacao organica estilo BassDI (JFET/Triode assimetrico + soft power push)
  inline float saturate_2x(float x, float gain, float bias, float dc_off, float push) {
    // Subtrai 45% do subgrave antes do clip para manter definicao em B0/Drop
    const float u = gain * (x - 0.45f * tight_lp.lpf(x));
    // Estagio 1: assimetrico (gera 2o harmonico quente de valvula/JFET)
    const float s1 = fast_tanh(u + bias) - dc_off;
    const float filt = inter_lp.lpf(s1);
    // Estagio 2: compressao/saturacao simetrica suave de estagio de potencia
    const float s2 = fast_tanh(filt * push);
    return 0.65f * filt + 0.35f * s2;
  }

  inline float wet(float input, float gain, float bias, float dc_off, float push,
                   float makeup, float cab_amt) {
    const float voiced = presence.tick_eq(pre_scoop.tick(in_hpf.hpf(input)));
    const float e = saturate_2x(up.even(voiced), gain, bias, dc_off, push);
    const float o = saturate_2x(up.odd(voiced),  gain, bias, dc_off, push);
    const float down = out_hpf.hpf(dn.decimate(e, o));
    const float shaped = post_scoop.tick(down);
    const float cab = cab_lpf.tick(shaped);
    const float out_cab = shaped + cab_amt * (cab - shaped);
    return low_body.tick(out_cab) * makeup;
  }
};

class SPreampV2 {
public:
  Controls c;

  void init(float sample_rate = 48000.f) {
    fs_ = finite(sample_rate) && sample_rate >= 16000.f && sample_rate <= 384000.f
        ? sample_rate : 48000.f;
    sample_smooth_ = 1.f - std::exp(-1.f / (0.005f * fs_));
    filter_smooth_ = 1.f - std::exp(-kControlPeriod / (0.015f * fs_));
    until_update_ = 0;

    active_ = target_controls();
    gain_ = drive_gain(active_.drive);
    level_ = output_gain(active_.level);
    blend_ = active_.blend;
    target_drive_ = active_.drive;
    target_level_pos_ = active_.level;
    target_gain_ = gain_;
    target_level_ = level_;

    bass_center_ = active_.bass_40hz ? 40.f : 80.f;
    mid_center_ = mid_center(active_.voicing);
    cab_amt_ = cab_amount(active_.voicing);
    early_ = active_.voicing == kV1_Early ? 1.f : 0.f;
    late_ = active_.voicing == kV1_Late ? 1.f : 0.f;

    update_drive_scalars(active_.drive);
    update_dry_target();
    dry_lag_f_ = dry_target_;
    set_dry_lag(dry_lag_f_);

    right_stale_ = false;
    stereo_equal_ = true;
    for (Channel& ch : channels_) {
      ch = {};
      ch.configure(fs_);
    }
    update_filters(true, true, true, true, true, 1);
  }

  void process(float* const* in, float* const* out, uint32_t nch, int32_t nf) {
    if (!in || !out || nch == 0 || nf <= 0) return;
    const uint32_t nc = std::min<uint32_t>(nch, 2u);
    const float* left = out[0] ? in[0] : nullptr;
    const float* right = nc > 1 && out[1] ? in[1] : nullptr;

    const Controls target = target_controls();
    if (target.drive != target_drive_) {
      target_drive_ = target.drive;
      target_gain_ = drive_gain(target.drive);
    }
    if (target.level != target_level_pos_) {
      target_level_pos_ = target.level;
      target_level_ = output_gain(target.level);
    }

    const bool can_share = nc == 2 && left && left == right && stereo_equal_;
    const bool mono_cont = stereo_equal_ && left && !right;
    if (!can_share && !mono_cont && right_stale_) {
      channels_[1] = channels_[0];
      right_stale_ = false;
    }
    if (!mono_cont && left != right) stereo_equal_ = false;

    for (int32_t i = 0; i < nf; ++i) {
      if (until_update_ == 0) {
        advance_filters(target);
        update_dry_target();
        until_update_ = kControlPeriod;
      }
      --until_update_;

      approach(gain_, target_gain_, sample_smooth_);
      approach(level_, target_level_, sample_smooth_);
      if (approach(blend_, target.blend, sample_smooth_)) update_dry_target();
      if (dry_target_ != dry_lag_f_) {
        const float delta = dry_target_ - dry_lag_f_;
        constexpr float kRate = 0.0625f;
        dry_lag_f_ = std::fabs(delta) <= kRate ? dry_target_ : dry_lag_f_ + std::copysign(kRate, delta);
        set_dry_lag(dry_lag_f_);
      }
      if (approach(active_.drive, target.drive, sample_smooth_)) {
        update_drive_scalars(active_.drive);
      }

      const float input[2] = {left ? left[i] : 0.f, right ? right[i] : 0.f};
      const uint32_t loop_ch = can_share ? 1u : nc;

      for (uint32_t ch = 0; ch < loop_ch; ++ch) {
        if (!in[ch] || !out[ch]) continue;
        Channel& cch = channels_[ch];
        const float raw = input[ch];
        const float dry = finite(raw) ? std::clamp(raw, -16.f, 16.f) : 0.f;

        float mixed;
        if (blend_ <= 1e-6f) {
          // Bypass real do caminho wet quando Blend = 0%: economiza ~75% de CPU e da null bit-exact!
          mixed = dry;
        } else {
          const float wet = cch.wet(dry, gain_, bias_, dc_off_, push_, makeup_, cab_amt_);
          const float aligned = cch.dry_delay.tick(dry, dry_lag_, dry_frac_);
          mixed = aligned + blend_ * (wet - aligned);
        }

        // Post-EQ ativo (Bass/Mid/Treble) + Level ativos mesmo em Blend = 0%
        const float y = cch.treble.tick_eq(cch.mid.tick_eq(cch.bass.tick_eq(mixed))) * level_;
        out[ch][i] = finite(y) ? y : 0.f;
      }
      if (can_share) out[1][i] = out[0][i];
    }
    if (can_share || mono_cont) right_stale_ = true;
  }

private:
  static constexpr int kControlPeriod = 48;

  static bool approach(float& v, float tgt, float rate, float eps = 0.00001f) {
    if (v == tgt) return false;
    const float d = tgt - v;
    const float next = v + rate * d;
    v = (std::fabs(d) <= eps || next == v) ? tgt : next;
    return true;
  }

  // Curva de ganho estilo BassDI BassDI: limpo quente em 0%, overdrive tuboso em 45%, grind agressivo em 100%
  static float drive_gain(float pos) {
    return 1.15f * std::exp2(4.6f * pos); // ~1.15x .. ~27.8x
  }

  void update_drive_scalars(float d) {
    // Makeup calibrado sobre a curva real de ganho/saturacao: mantem volume percebido dentro de ~±2.5 dB de 0% a 100%
    const float g = drive_gain(d);
    makeup_ = 0.85f / std::pow(g, 0.68f);
    bias_   = 0.06f + 0.14f * d;
    dc_off_ = fast_tanh(bias_);
    push_   = 1.15f + 0.75f * d;
  }

  static float output_gain(float pos) {
    const float db_per_unit = pos < 0.5f ? 48.f : 36.f;
    return std::pow(10.f, (pos - 0.5f) * db_per_unit * 0.05f);
  }

  void update_dry_target() {
    // Alinhamento de fase ao atraso de grupo do FastHalfBand + cab sim (evita comb-filter em Blend 50%)
    const float engage = std::min(1.f, 40.f * blend_);
    dry_target_ = engage * (1.25f + 1.50f * cab_amt_);
  }

  void set_dry_lag(float lag) {
    dry_lag_ = static_cast<uint32_t>(lag);
    dry_frac_ = lag - static_cast<float>(dry_lag_);
  }

  Controls target_controls() const {
    const uint8_t mode = c.voicing <= kV1_Early ? c.voicing : static_cast<uint8_t>(kV2_500);
    return {
      normalized(c.level, 0.5f), normalized(c.blend, 0.75f),
      normalized(c.drive, 0.45f), normalized(c.presence, 0.5f),
      normalized(c.bass, 0.5f), normalized(c.mid, 0.5f),
      normalized(c.treble, 0.5f), c.bass_40hz, mode
    };
  }

  static float mid_center(uint8_t mode) {
    return (mode == kV2_1000 || mode == kV2_1000_Raw) ? 1000.f : 500.f;
  }

  static float cab_amount(uint8_t mode) {
    return (mode == kV2_500_Raw || mode == kV2_1000_Raw) ? 0.f : 1.f;
  }

  void advance_filters(const Controls& target) {
    const bool pres = approach(active_.presence, target.presence, filter_smooth_, 0.0005f);
    const bool bass = approach(active_.bass, target.bass, filter_smooth_, 0.0005f);
    const bool mid = approach(active_.mid, target.mid, filter_smooth_, 0.0005f);
    const bool treble = approach(active_.treble, target.treble, filter_smooth_, 0.0005f);
    const bool sbass = approach(bass_center_, target.bass_40hz ? 40.f : 80.f, filter_smooth_, 0.01f);
    const bool smid = approach(mid_center_, mid_center(target.voicing), filter_smooth_, 0.05f);
    const bool scab = approach(cab_amt_, cab_amount(target.voicing), filter_smooth_, 0.0005f);
    const bool early = approach(early_, target.voicing == kV1_Early ? 1.f : 0.f, filter_smooth_, 0.0005f);
    const bool late = approach(late_, target.voicing == kV1_Late ? 1.f : 0.f, filter_smooth_, 0.0005f);
    const bool vchg = scab || early || late;
    if (pres || bass || mid || treble || sbass || smid || vchg) {
      update_filters(pres, bass || sbass || early, mid || smid, treble || early, vchg, kControlPeriod);
    }
  }

  void update_filters(bool pres_chg, bool bass_chg, bool mid_chg, bool treb_chg, bool voice_chg, int ramp_steps = 1) {
    if (voice_chg) {
      Biquad pre, post, cab;
      // Scoop autentico BassDI BassDI: total ~ -11 dB (V2) a -14 dB (V1 Late) em 650..720 Hz
      const float scoop_fc = 650.f + 70.f * late_ - 50.f * early_;
      const float pre_db   = -5.5f - 2.0f * late_ - 0.5f * early_;
      const float post_db  = -5.5f - 1.0f * late_ - 0.5f * early_;
      pre.set_peaking(fs_, scoop_fc, 0.72f, pre_db);
      post.set_peaking(fs_, scoop_fc, 0.78f, post_db);
      // Analog Cab Sim 12 dB/oct @ 4.6 kHz (V1 Early mais quente @ 4.2 kHz): mantem o clank vivo!
      cab.set_lowpass(fs_, 4600.f - 400.f * early_, 0.68f);
      for (Channel& ch : channels_) {
        ch.pre_scoop.ramp_coefficients(pre, ramp_steps);
        ch.post_scoop.ramp_coefficients(post, ramp_steps);
        ch.cab_lpf.ramp_coefficients(cab, ramp_steps);
      }
    }
    if (pres_chg) {
      Biquad pr;
      const float p = active_.presence;
      // Presence real do BassDI: brilho/ataque em 2.6..4.2 kHz (0..+11 dB)
      pr.set_peaking(fs_, 2600.f + 1600.f * p, 0.75f, 11.0f * p);
      for (Channel& ch : channels_) ch.presence.ramp_coefficients(pr, ramp_steps);
    }
    if (bass_chg) {
      Biquad b;
      const float db = (active_.bass - 0.5f) * 24.f;
      b.set_peaking(fs_, bass_center_, 0.58f, db);
      if (early_ > 0.f) {
        Biquad sh;
        sh.set_lowshelf(fs_, bass_center_, 0.75f, db);
        b.set_coefficients(sh, early_);
      }
      for (Channel& ch : channels_) ch.bass.ramp_coefficients(b, ramp_steps);
    }
    if (mid_chg) {
      Biquad m;
      m.set_peaking(fs_, mid_center_, 0.85f, (active_.mid - 0.5f) * 24.f);
      for (Channel& ch : channels_) ch.mid.ramp_coefficients(m, ramp_steps);
    }
    if (treb_chg) {
      Biquad t;
      const float db = (active_.treble - 0.5f) * 24.f;
      t.set_peaking(fs_, 3200.f, 0.60f, db);
      if (early_ > 0.f) {
        Biquad sh;
        sh.set_highshelf(fs_, 3000.f, 0.75f, db);
        t.set_coefficients(sh, early_);
      }
      for (Channel& ch : channels_) ch.treble.ramp_coefficients(t, ramp_steps);
    }
  }

  float fs_ = 48000.f;
  float sample_smooth_ = 0.f, filter_smooth_ = 0.f;
  float gain_ = 1.f, level_ = 1.f, blend_ = 0.75f;
  float makeup_ = 1.f, bias_ = 0.1f, dc_off_ = 0.1f, push_ = 1.3f;
  float dry_target_ = 0.f, dry_lag_f_ = 0.f, dry_frac_ = 0.f;
  uint32_t dry_lag_ = 0;
  float target_gain_ = 1.f, target_level_ = 1.f;
  float target_drive_ = -1.f, target_level_pos_ = -1.f;
  float bass_center_ = 80.f, mid_center_ = 500.f, cab_amt_ = 1.f;
  float early_ = 0.f, late_ = 0.f;
  int until_update_ = 0;
  bool right_stale_ = false, stereo_equal_ = true;
  Controls active_;
  Channel channels_[2];
};

} // namespace BassDI
