// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Starcz Comp — compressor multi-topologia de estudio 100% Starcz em C++ RT ARMv7 NEON (slot Side Comp).
// 5 topologias reais sem clique (crossfade 20 ms):
//   0: VCA Studio      (Feedforward + Soft Knee 6 dB + Sidechain HPF 90 Hz)
//   1: Opto Dual-Stage (Release optico em 2 estagios + HF Emphasis + calor harmonico)
//   2: FET / Feedback  (Detector pos-VCA em realimentacao + ataque ultra-rapido)
//   3: 3-Band LR4      (Crossover Linkwitz-Riley 4a ordem fase-coerente @ 200 Hz / 2 kHz)
//   4: Parallel Smash  (Compressao paralela NY 55/45 + cola de bus + limitador -0.5 dBFS)
// Otimizacao ARMv7: fast_lin_to_db / fast_db_to_lin (zero powf/log10f/tanhf no loop de amostras),
// is_finite seguro com -ffast-math e anti-denormal em todos os estados.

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

enum CompMode : int
{
  kCompVcaStudio = 0,
  kCompOptoTubo = 1,
  kCompFeedbackFet = 2,
  kCompMultiband3 = 3,
  kCompParallelSmash = 4
};

class StarczComp
{
public:
  struct Params
  {
    float thresh_db = -18.0f;   // -48 .. 0 dB
    float attack_ms = 10.0f;    // 0.1 .. 200 ms
    float release_ms = 150.0f;  // 30 .. 2500 ms
    float ratio = 4.0f;         // 1.5 .. 20.0
    float mix = 1.0f;           // 0 .. 1
    float makeup_db = 0.0f;     // -12 .. +24 dB
    int mode = kCompVcaStudio;  // 0..4
    float knee_db = 6.0f;       // 0 .. 30 dB (knob Knee do Evil)
  };

  Params p;

  StarczComp() { init(48000.0f); }

  void init(float sample_rate)
  {
    sr_ = (is_finite(sample_rate) && sample_rate >= 22050.0f && sample_rate <= 192000.0f) ? sample_rate : 48000.0f;
    smooth_a_ = 1.0f - std::exp(-1.0f / (0.005f * sr_));
    xfade_step_ = 1.0f / (0.020f * sr_);

    const float w_sc = 2.0f * static_cast<float>(M_PI) * 90.0f / sr_;
    sc_hp_r_ = std::exp(-w_sc);
    sc_hp_g_ = 0.5f * (1.0f + sc_hp_r_);
    sc_emph_.set_high_shelf(1800.0f, 4.0f, sr_);

    for (int c = 0; c < 2; ++c)
    {
      lr_lo_lp1_[c].set_lpf(200.0f, 0.70710678f, sr_);
      lr_lo_lp2_[c].set_lpf(200.0f, 0.70710678f, sr_);
      lr_lo_hp1_[c].set_hpf(200.0f, 0.70710678f, sr_);
      lr_lo_hp2_[c].set_hpf(200.0f, 0.70710678f, sr_);
      lr_hi_lp1_[c].set_lpf(2000.0f, 0.70710678f, sr_);
      lr_hi_lp2_[c].set_lpf(2000.0f, 0.70710678f, sr_);
      lr_hi_hp1_[c].set_hpf(2000.0f, 0.70710678f, sr_);
      lr_hi_hp2_[c].set_hpf(2000.0f, 0.70710678f, sr_);
      lr_lo_ap_[c].set_allpass2(2000.0f, 0.70710678f, sr_);
    }

    s_thresh_ = std::clamp(p.thresh_db, -60.0f, 0.0f);
    s_ratio_ = std::clamp(p.ratio, 1.0f, 100.0f);
    s_mix_ = std::clamp(p.mix, 0.0f, 1.0f);
    s_makeup_lin_ = fast_db_to_lin(std::clamp(p.makeup_db, -12.0f, 40.0f));
    cur_mode_ = std::clamp(p.mode, 0, 4);
    prev_mode_ = cur_mode_;
    xfade_pos_ = 1.0f;
    reset();
  }

  void reset()
  {
    env_vca_ = env_opto_fast_ = env_opto_slow_ = env_fb_ = env_smash_ = 0.0f;
    fb_last_l_ = fb_last_r_ = 0.0f;
    env_mb_[0] = env_mb_[1] = env_mb_[2] = 0.0f;
    last_gr_db_ = 0.0f;
    sc_hp_x1_ = sc_hp_y1_ = 0.0f;
    sc_emph_.reset();
    for (int c = 0; c < 2; ++c)
    {
      lr_lo_lp1_[c].reset(); lr_lo_lp2_[c].reset();
      lr_lo_hp1_[c].reset(); lr_lo_hp2_[c].reset();
      lr_hi_lp1_[c].reset(); lr_hi_lp2_[c].reset();
      lr_hi_hp1_[c].reset(); lr_hi_hp2_[c].reset();
      lr_lo_ap_[c].reset();
    }
  }

  static inline int mode_from_norm(float v, int current_mode)
  {
    const float x = std::clamp(v, 0.0f, 1.0f);
    constexpr float kBounds[4] = {0.20f, 0.40f, 0.60f, 0.80f};
    constexpr float kHyst = 0.015f;
    int m = 0;
    for (int i = 0; i < 4; ++i)
    {
      const float b = kBounds[i] + ((current_mode > i) ? -kHyst : kHyst);
      if (x >= b) m = i + 1;
    }
    return m;
  }

  void process(float* const* in, float* const* out, uint32_t num_channels, int32_t num_frames)
  {
    if (!in || !out || num_frames <= 0) return;
    const uint32_t nch = std::min(num_channels, 2u);
    if (nch == 0 || !in[0] || !out[0] || (nch == 2 && (!in[1] || !out[1]))) return;

    const float tgt_thresh = std::clamp(p.thresh_db, -60.0f, 0.0f);
    const float tgt_ratio = std::clamp(p.ratio, 1.0f, 100.0f);
    const float tgt_mix = std::clamp(p.mix, 0.0f, 1.0f);
    const float tgt_makeup = fast_db_to_lin(std::clamp(p.makeup_db, -12.0f, 40.0f));
    const int tgt_mode = std::clamp(p.mode, 0, 4);

    if (tgt_mode != cur_mode_ && xfade_pos_ >= 1.0f)
    {
      prev_mode_ = cur_mode_;
      cur_mode_ = tgt_mode;
      xfade_pos_ = 0.0f;
    }

    const float atk_s = std::clamp(p.attack_ms, 0.01f, 300.0f) * 0.001f;
    const float rel_s = std::clamp(p.release_ms, 5.0f, 4000.0f) * 0.001f;
    const float a_atk = 1.0f - std::exp(-1.0f / (atk_s * sr_));
    const float a_rel = 1.0f - std::exp(-1.0f / (rel_s * sr_));
    const float a_opto_atk = 1.0f - std::exp(-1.0f / (0.010f * sr_));
    const float a_opto_fast = 1.0f - std::exp(-1.0f / (0.045f * sr_));
    const float a_opto_slow = 1.0f - std::exp(-1.0f / (std::max(0.4f, rel_s * 1.5f) * sr_));
    const float a_fet_atk = 1.0f - std::exp(-1.0f / (std::min(atk_s, 0.020f) * sr_));
    constexpr float kAD = 1.0e-24f;

    for (int32_t i = 0; i < num_frames; ++i)
    {
      s_thresh_ += smooth_a_ * (tgt_thresh - s_thresh_);
      s_ratio_ += smooth_a_ * (tgt_ratio - s_ratio_);
      s_mix_ += smooth_a_ * (tgt_mix - s_mix_);
      s_makeup_lin_ += smooth_a_ * (tgt_makeup - s_makeup_lin_);

      float xl = in[0][i];
      float xr = (nch == 2) ? in[1][i] : xl;
      if (!is_finite(xl)) xl = 0.0f;
      if (!is_finite(xr)) xr = 0.0f;

      const float mono_in = 0.5f * (xl + xr);
      const float sc_hp = (sc_hp_g_ * (mono_in - sc_hp_x1_) + sc_hp_r_ * sc_hp_y1_ + kAD) - kAD;
      sc_hp_x1_ = mono_in;
      sc_hp_y1_ = sc_hp;

      float yl = xl, yr = xr;
      process_mode(cur_mode_, xl, xr, sc_hp, a_atk, a_rel, a_opto_atk, a_opto_fast, a_opto_slow, a_fet_atk, yl, yr);

      if (xfade_pos_ < 1.0f)
      {
        float pl = xl, pr = xr;
        process_mode(prev_mode_, xl, xr, sc_hp, a_atk, a_rel, a_opto_atk, a_opto_fast, a_opto_slow, a_fet_atk, pl, pr);
        xfade_pos_ = std::min(1.0f, xfade_pos_ + xfade_step_);
        const float w = xfade_pos_;
        yl = pl + w * (yl - pl);
        yr = pr + w * (yr - pr);
      }

      yl = soft_ceiling(yl);
      yr = soft_ceiling(yr);
      out[0][i] = is_finite(yl) ? yl : 0.0f;
      if (nch == 2) out[1][i] = is_finite(yr) ? yr : 0.0f;
    }
  }

  float last_gain_reduction_db() const { return last_gr_db_; }

private:
  static inline bool is_finite(float v)
  {
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
  }

  // Fast IEEE-754 log2 / exp2 (erro < 0.01 dB, zero chamadas libc no loop de audio ARMv7)
  static inline float fast_log2(float x)
  {
    const float xc = std::max(x, 1.0e-6f);
    uint32_t bits = 0;
    std::memcpy(&bits, &xc, sizeof(bits));
    const float exp_f = static_cast<float>(static_cast<int32_t>((bits >> 23) & 0xffu) - 127);
    bits = (bits & 0x007fffffu) | 0x3f800000u;
    float m = 1.0f;
    std::memcpy(&m, &bits, sizeof(m));
    const float f = m - 1.0f;
    return exp_f + f * (1.4426950f + f * (-0.7213475f + f * (0.4808983f - 0.2022458f * f)));
  }

  static inline float fast_exp2(float p)
  {
    const float pc = std::clamp(p, -24.0f, 12.0f);
    const float fi = std::floor(pc);
    const float f = pc - fi;
    const float poly = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + 0.0111222f * f)));
    const uint32_t bits = static_cast<uint32_t>(static_cast<int32_t>(fi) + 127) << 23;
    float scale = 1.0f;
    std::memcpy(&scale, &bits, sizeof(scale));
    return scale * poly;
  }

  static inline float fast_lin_to_db(float x) { return 6.0205999f * fast_log2(x); }
  static inline float fast_db_to_lin(float db) { return fast_exp2(db * 0.16609640f); }

  static inline float fast_tanh(float x)
  {
    const float xc = std::clamp(x, -3.0f, 3.0f);
    const float x2 = xc * xc;
    return xc * (27.0f + x2) / (27.0f + 9.0f * x2);
  }

  static inline float soft_ceiling(float x)
  {
    constexpr float kKnee = 0.70794578f;
    constexpr float kCeil = 0.94406088f;
    constexpr float kHead = kCeil - kKnee;
    const float ax = std::fabs(x);
    if (ax <= kKnee) return x;
    const float shaped = kKnee + kHead * fast_tanh((ax - kKnee) / kHead);
    return (x >= 0.0f) ? shaped : -shaped;
  }

  struct Biquad
  {
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float z1 = 0.f, z2 = 0.f;
    void reset() { z1 = z2 = 0.f; }
    inline float process(float x)
    {
      constexpr float kAD = 1.0e-24f;
      const float y = b0 * x + z1;
      z1 = (b1 * x - a1 * y + z2 + kAD) - kAD;
      z2 = (b2 * x - a2 * y + kAD) - kAD;
      return y;
    }
    void set_lpf(float fc, float q, float sr)
    {
      const float w = 2.f * static_cast<float>(M_PI) * std::clamp(fc, 10.f, 0.45f * sr) / sr;
      const float cw = std::cos(w), sw = std::sin(w), alpha = sw / (2.f * q), inv = 1.f / (1.f + alpha);
      b0 = (1.f - cw) * 0.5f * inv; b1 = (1.f - cw) * inv; b2 = b0;
      a1 = (-2.f * cw) * inv; a2 = (1.f - alpha) * inv;
    }
    void set_hpf(float fc, float q, float sr)
    {
      const float w = 2.f * static_cast<float>(M_PI) * std::clamp(fc, 10.f, 0.45f * sr) / sr;
      const float cw = std::cos(w), sw = std::sin(w), alpha = sw / (2.f * q), inv = 1.f / (1.f + alpha);
      b0 = (1.f + cw) * 0.5f * inv; b1 = -(1.f + cw) * inv; b2 = b0;
      a1 = (-2.f * cw) * inv; a2 = (1.f - alpha) * inv;
    }
    void set_allpass2(float fc, float q, float sr)
    {
      const float w = 2.f * static_cast<float>(M_PI) * std::clamp(fc, 10.f, 0.45f * sr) / sr;
      const float cw = std::cos(w), sw = std::sin(w), alpha = sw / (2.f * q), inv = 1.f / (1.f + alpha);
      b0 = (1.f - alpha) * inv; b1 = (-2.f * cw) * inv; b2 = (1.f + alpha) * inv;
      a1 = b1; a2 = b0;
    }
    void set_high_shelf(float fc, float gain_db, float sr)
    {
      const float A = std::pow(10.f, gain_db / 40.f);
      const float w = 2.f * static_cast<float>(M_PI) * std::clamp(fc, 20.f, 0.45f * sr) / sr;
      const float cw = std::cos(w), sw = std::sin(w), alpha = sw * 0.5f * std::sqrt(2.f);
      const float two_sA = 2.f * std::sqrt(A) * alpha;
      const float inv = 1.f / ((A + 1.f) - (A - 1.f) * cw + two_sA);
      b0 = A * ((A + 1.f) + (A - 1.f) * cw + two_sA) * inv;
      b1 = -2.f * A * ((A - 1.f) + (A + 1.f) * cw) * inv;
      b2 = A * ((A + 1.f) + (A - 1.f) * cw - two_sA) * inv;
      a1 = 2.f * ((A - 1.f) - (A + 1.f) * cw) * inv;
      a2 = ((A + 1.f) - (A - 1.f) * cw - two_sA) * inv;
    }
  };

  static inline float compute_gr_db(float level_db, float thresh_db, float ratio, float knee_db)
  {
    const float over = level_db - thresh_db;
    const float slope = 1.0f - 1.0f / std::max(ratio, 1.0f);
    if (knee_db <= 0.01f) return (over > 0.0f) ? (over * slope) : 0.0f;
    const float half_k = 0.5f * knee_db;
    if (over <= -half_k) return 0.0f;
    if (over >= half_k) return over * slope;
    const float x = over + half_k;
    return slope * (x * x) / (2.0f * knee_db);
  }

  static inline float tube_warmth(float x)
  {
    return x + 0.035f * (x * x) - 0.02f * (x * x * x);
  }

  void process_mode(int mode, float xl, float xr, float sc_hp,
                    float a_atk, float a_rel,
                    float a_opto_atk, float a_opto_fast, float a_opto_slow,
                    float a_fet_atk, float& yl, float& yr)
  {
    constexpr float kAD = 1.0e-24f;

    if (mode == kCompVcaStudio)
    {
      const float det = std::fabs(sc_hp);
      const float a = (det > env_vca_) ? a_atk : a_rel;
      env_vca_ = (env_vca_ + a * (det - env_vca_) + kAD) - kAD;
      const float gr_db = compute_gr_db(fast_lin_to_db(env_vca_), s_thresh_, s_ratio_, std::clamp(p.knee_db, 0.0f, 30.0f));
      last_gr_db_ = gr_db;
      const float g = fast_db_to_lin(-gr_db) * s_makeup_lin_;
      yl = xl + s_mix_ * (xl * g - xl);
      yr = xr + s_mix_ * (xr * g - xr);
      return;
    }

    if (mode == kCompOptoTubo)
    {
      const float det = std::fabs(sc_emph_.process(sc_hp));
      env_opto_fast_ += ((det > env_opto_fast_) ? a_opto_atk : a_opto_fast) * (det - env_opto_fast_);
      env_opto_slow_ += ((det > env_opto_slow_) ? a_opto_atk : a_opto_slow) * (det - env_opto_slow_);
      const float env = 0.55f * env_opto_fast_ + 0.45f * env_opto_slow_;
      const float gr_db = compute_gr_db(fast_lin_to_db(env), s_thresh_, std::clamp(s_ratio_, 2.5f, 10.0f), 10.0f);
      last_gr_db_ = gr_db;
      const float g = fast_db_to_lin(-gr_db) * s_makeup_lin_;
      yl = xl + s_mix_ * (tube_warmth(xl * g) - xl);
      yr = xr + s_mix_ * (tube_warmth(xr * g) - xr);
      return;
    }

    if (mode == kCompFeedbackFet)
    {
      const float det = std::fabs(0.5f * (fb_last_l_ + fb_last_r_));
      const float a = (det > env_fb_) ? a_fet_atk : a_rel;
      env_fb_ = (env_fb_ + a * (det - env_fb_) + kAD) - kAD;
      const float gr_db = compute_gr_db(fast_lin_to_db(env_fb_), s_thresh_, s_ratio_ * 1.5f, 4.0f);
      last_gr_db_ = gr_db;
      const float g_vca = fast_db_to_lin(-gr_db);
      fb_last_l_ = xl * g_vca;
      fb_last_r_ = xr * g_vca;
      yl = xl + s_mix_ * (fb_last_l_ * s_makeup_lin_ - xl);
      yr = xr + s_mix_ * (fb_last_r_ * s_makeup_lin_ - xr);
      return;
    }

    if (mode == kCompMultiband3)
    {
      float lo[2], mid[2], hi[2];
      const float in_s[2] = {xl, xr};
      for (int c = 0; c < 2; ++c)
      {
        const float l1 = lr_lo_lp2_[c].process(lr_lo_lp1_[c].process(in_s[c]));
        const float h1 = lr_lo_hp2_[c].process(lr_lo_hp1_[c].process(in_s[c]));
        lo[c]  = lr_lo_ap_[c].process(l1);
        mid[c] = lr_hi_lp2_[c].process(lr_hi_lp1_[c].process(h1));
        hi[c]  = lr_hi_hp2_[c].process(lr_hi_hp1_[c].process(h1));
      }

      const float dets[3] = {
        0.5f * (std::fabs(lo[0])  + std::fabs(lo[1])),
        0.5f * (std::fabs(mid[0]) + std::fabs(mid[1])),
        0.5f * (std::fabs(hi[0])  + std::fabs(hi[1]))
      };
      const float th_off[3] = {-2.0f, 0.0f, +2.0f};
      float gains[3];
      float max_gr = 0.0f;

      for (int b = 0; b < 3; ++b)
      {
        const float a = (dets[b] > env_mb_[b]) ? a_atk : a_rel;
        env_mb_[b] = (env_mb_[b] + a * (dets[b] - env_mb_[b]) + kAD) - kAD;
        const float gr = compute_gr_db(fast_lin_to_db(env_mb_[b]), s_thresh_ + th_off[b], s_ratio_, 6.0f);
        if (gr > max_gr) max_gr = gr;
        gains[b] = fast_db_to_lin(-gr);
      }
      last_gr_db_ = max_gr;

      const float wl = (lo[0] * gains[0] + mid[0] * gains[1] + hi[0] * gains[2]) * s_makeup_lin_;
      const float wr = (lo[1] * gains[0] + mid[1] * gains[1] + hi[1] * gains[2]) * s_makeup_lin_;
      yl = xl + s_mix_ * (wl - xl);
      yr = xr + s_mix_ * (wr - xr);
      return;
    }

    // Mode 4: Parallel Smash
    {
      const float det = std::fabs(sc_hp);
      const float a = (det > env_smash_) ? a_fet_atk : a_rel;
      env_smash_ = (env_smash_ + a * (det - env_smash_) + kAD) - kAD;
      const float gr_db = compute_gr_db(fast_lin_to_db(env_smash_), s_thresh_ - 6.0f, std::max(s_ratio_, 8.0f), 3.0f);
      last_gr_db_ = gr_db;
      const float g = fast_db_to_lin(-gr_db) * s_makeup_lin_ * 1.4125f;
      const float ny_mix = 0.55f * s_mix_;
      yl = (1.0f - ny_mix) * xl + ny_mix * soft_ceiling(xl * g);
      yr = (1.0f - ny_mix) * xr + ny_mix * soft_ceiling(xr * g);
    }
  }

  float sr_ = 48000.0f, smooth_a_ = 0.004f, xfade_step_ = 0.001f;
  float sc_hp_r_ = 0.988f, sc_hp_g_ = 0.994f, sc_hp_x1_ = 0.0f, sc_hp_y1_ = 0.0f;
  Biquad sc_emph_;
  Biquad lr_lo_lp1_[2], lr_lo_lp2_[2], lr_lo_hp1_[2], lr_lo_hp2_[2];
  Biquad lr_hi_lp1_[2], lr_hi_lp2_[2], lr_hi_hp1_[2], lr_hi_hp2_[2];
  Biquad lr_lo_ap_[2];
  float s_thresh_ = -18.0f, s_ratio_ = 4.0f, s_mix_ = 1.0f, s_makeup_lin_ = 1.0f;
  int cur_mode_ = 0, prev_mode_ = 0;
  float xfade_pos_ = 1.0f;
  float env_vca_ = 0.0f, env_opto_fast_ = 0.0f, env_opto_slow_ = 0.0f;
  float env_fb_ = 0.0f, fb_last_l_ = 0.0f, fb_last_r_ = 0.0f;
  float env_mb_[3] = {0.0f, 0.0f, 0.0f};
  float env_smash_ = 0.0f, last_gr_db_ = 0.0f;
};

} // namespace starcz
