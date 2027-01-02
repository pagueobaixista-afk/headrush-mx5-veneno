// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Starcz ParaEQ Pro — equalizador parametrico de estudio TPT/SVF + Dynamic EQ (100% Starcz, C++ RT ARMv7 NEON).
//   - Filtros TPT/SVF Zero-Delay Feedback (zero estalos ao varrer frequencia/Q)
//   - Band 1 (Low):  Bell | Low Shelf | Low Cut 6 / 12 / 18 / 24 dB/oct Butterworth
//   - Band 2/3 (Mid): Bell 20 Hz..20 kHz, ±24 dB, Q 0.1..20.0 + Dynamic EQ Auto-Tame
//   - Band 4 (High): Bell | High Shelf | High Cut 6 / 12 / 18 / 24 dB/oct Butterworth
//   - Otimizacao ARMv7: fast_lin_to_db, Pade soft-ceiling -0.5 dBFS e is_finite seguro com -ffast-math.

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

enum Band1Type : int
{
  kB1Bell = 0,
  kB1LowShelf = 1,
  kB1LowCut6 = 2,
  kB1LowCut12 = 3,
  kB1LowCut18 = 4,
  kB1LowCut24 = 5
};

enum Band4Type : int
{
  kB4Bell = 0,
  kB4HighShelf = 1,
  kB4HighCut6 = 2,
  kB4HighCut12 = 3,
  kB4HighCut18 = 4,
  kB4HighCut24 = 5
};

class StarczParaEQ
{
public:
  struct BandParams
  {
    float freq_hz = 1000.0f; // 20 .. 20000 Hz
    float gain_db = 0.0f;    // -24 .. +24 dB
    float q = 0.707f;        // 0.1 .. 20.0
  };

  struct Params
  {
    int type1 = kB1LowShelf;
    int type4 = kB4HighShelf;
    BandParams b[4] = {
      {80.0f,    0.0f, 0.707f},
      {250.0f,   0.0f, 1.0f},
      {2000.0f,  0.0f, 1.0f},
      {8000.0f,  0.0f, 0.707f}
    };
    // Dynamic EQ nas bandas Mid (b[1] e b[2]): 0 = estatico puro, 0..1 = profundidade dinamica (ate -12 dB extras)
    float dyn_amt_b2 = 0.0f;
    float dyn_amt_b3 = 0.0f;
    float dyn_thresh_db = -24.0f;
    float output_db = 0.0f; // -24 .. +12 dB
  };

  Params p;

  StarczParaEQ() { init(48000.0f); }

  void init(float sample_rate)
  {
    sr_ = (sample_rate >= 22050.0f && sample_rate <= 192000.0f) ? sample_rate : 48000.0f;
    smooth_a_ = 1.0f - std::exp(-1.0f / (0.012f * sr_));
    dyn_atk_ = 1.0f - std::exp(-1.0f / (0.008f * sr_));
    dyn_rel_ = 1.0f - std::exp(-1.0f / (0.120f * sr_));

    for (int i = 0; i < 4; ++i)
    {
      sf_[i] = std::clamp(p.b[i].freq_hz, 20.0f, 0.45f * sr_);
      sg_[i] = std::clamp(p.b[i].gain_db, -24.0f, 24.0f);
      sq_[i] = std::clamp(p.b[i].q, 0.1f, 20.0f);
    }
    s_out_lin_ = db_to_lin(std::clamp(p.output_db, -24.0f, 12.0f));
    coeffs_init_ = false;
    reset();
  }

  void reset()
  {
    for (int c = 0; c < 2; ++c)
    {
      b1_s1_[c].reset();
      b1_s2_[c].reset();
      b1_1p_[c].reset();
      b2_svf_[c].reset();
      b3_svf_[c].reset();
      b4_s1_[c].reset();
      b4_s2_[c].reset();
      b4_1p_[c].reset();
    }
    dyn_det2_.reset();
    dyn_det3_.reset();
    dyn_env2_ = 0.0f;
    dyn_env3_ = 0.0f;
    last_dyn_cut2_db_ = 0.0f;
    last_dyn_cut3_db_ = 0.0f;
  }

  void process(float* const* in, float* const* out, uint32_t num_channels, int32_t num_frames)
  {
    if (!in || !out || num_frames <= 0) return;
    const uint32_t nch = std::min(num_channels, 2u);
    if (nch == 0 || !in[0] || !out[0] || (nch == 2 && (!in[1] || !out[1]))) return;

    const float tgt_out = db_to_lin(std::clamp(p.output_db, -24.0f, 12.0f));
    const float f_max = 0.45f * sr_;
    float tf[4], tg[4], tq[4];
    for (int k = 0; k < 4; ++k)
    {
      tf[k] = std::clamp(p.b[k].freq_hz, 20.0f, f_max);
      tg[k] = std::clamp(p.b[k].gain_db, -24.0f, 24.0f);
      tq[k] = std::clamp(p.b[k].q, 0.1f, 20.0f);
    }

    const int type1 = std::clamp(p.type1, 0, 5);
    const int type4 = std::clamp(p.type4, 0, 5);

    // Atualiza coeficientes alvo a cada sub-bloco de 8 amostras e interpola linearmente por amostra
    constexpr float kInvSub = 1.0f / 8.0f;
    auto calc_coeffs = [&](SvfCoeffs& b1_1, SvfCoeffs& b1_2, SvfCoeffs& b2,
                           SvfCoeffs& b3, SvfCoeffs& b4_1, SvfCoeffs& b4_2,
                           float& hp1, float& lp1) {
      hp1 = 0.0f; lp1 = 0.0f;
      if (type1 == kB1Bell)
        b1_1.set_bell(sf_[0], sq_[0], sg_[0], sr_);
      else if (type1 == kB1LowShelf)
        b1_1.set_low_shelf(sf_[0], sq_[0], sg_[0], sr_);
      else if (type1 == kB1LowCut6)
        hp1 = std::tan(static_cast<float>(M_PI) * sf_[0] / sr_);
      else if (type1 == kB1LowCut12)
        b1_1.set_hpf(sf_[0], 0.70710678f, sr_);
      else if (type1 == kB1LowCut18)
      {
        hp1 = std::tan(static_cast<float>(M_PI) * sf_[0] / sr_);
        b1_1.set_hpf(sf_[0], 1.0f, sr_);
      }
      else
      {
        b1_1.set_hpf(sf_[0], 0.54119610f, sr_);
        b1_2.set_hpf(sf_[0], 1.30656296f, sr_);
      }

      b2.set_bell(sf_[1], sq_[1], std::clamp(sg_[1], -24.0f, 24.0f), sr_);
      b3.set_bell(sf_[2], sq_[2], std::clamp(sg_[2], -24.0f, 24.0f), sr_);

      if (type4 == kB4Bell)
        b4_1.set_bell(sf_[3], sq_[3], sg_[3], sr_);
      else if (type4 == kB4HighShelf)
        b4_1.set_high_shelf(sf_[3], sq_[3], sg_[3], sr_);
      else if (type4 == kB4HighCut6)
        lp1 = std::tan(static_cast<float>(M_PI) * sf_[3] / sr_);
      else if (type4 == kB4HighCut12)
        b4_1.set_lpf(sf_[3], 0.70710678f, sr_);
      else if (type4 == kB4HighCut18)
      {
        lp1 = std::tan(static_cast<float>(M_PI) * sf_[3] / sr_);
        b4_1.set_lpf(sf_[3], 1.0f, sr_);
      }
      else
      {
        b4_1.set_lpf(sf_[3], 0.54119610f, sr_);
        b4_2.set_lpf(sf_[3], 1.30656296f, sr_);
      }
    };

    if (!coeffs_init_ || type1 != last_type1_ || type4 != last_type4_)
    {
      calc_coeffs(c_b1_1_, c_b1_2_, c_b2_, c_b3_, c_b4_1_, c_b4_2_, hp1_g_, lp1_g_);
      last_type1_ = type1;
      last_type4_ = type4;
      coeffs_init_ = true;
    }

    SvfCoeffs t_b1_1{}, t_b1_2{}, t_b2{}, t_b3{}, t_b4_1{}, t_b4_2{};
    SvfCoeffs d_b1_1{}, d_b1_2{}, d_b2{}, d_b3{}, d_b4_1{}, d_b4_2{};
    float t_hp1 = 0.0f, t_lp1 = 0.0f;
    float d_hp1 = 0.0f, d_lp1 = 0.0f;
    bool interp_active = false;
    int sub_cnt = 0;
    int sub_len = 8;

    for (int32_t i = 0; i < num_frames; ++i)
    {
      if (sub_cnt == 0)
      {
        const int32_t step_n = std::min<int32_t>(8, num_frames - i);
        sub_len = step_n;
        const float inv_n = (step_n == 8) ? kInvSub : (1.0f / static_cast<float>(step_n));
        // Avanca suavizadores ate o fim do sub-bloco para calcular coeficientes alvo
        float step_a = 1.0f - std::pow(1.0f - smooth_a_, static_cast<float>(step_n));
        bool any_change = false;
        for (int k = 0; k < 4; ++k)
        {
          if (sf_[k] != tf[k] || sg_[k] != tg[k] || sq_[k] != tq[k])
          {
            any_change = true;
            sf_[k] += step_a * (tf[k] - sf_[k]);
            sg_[k] += step_a * (tg[k] - sg_[k]);
            sq_[k] += step_a * (tq[k] - sq_[k]);
            if (std::fabs(tf[k] - sf_[k]) < 1e-3f) sf_[k] = tf[k];
            if (std::fabs(tg[k] - sg_[k]) < 1e-3f) sg_[k] = tg[k];
            if (std::fabs(tq[k] - sq_[k]) < 1e-3f) sq_[k] = tq[k];
          }
        }
        if (any_change)
        {
          calc_coeffs(t_b1_1, t_b1_2, t_b2, t_b3, t_b4_1, t_b4_2, t_hp1, t_lp1);
          auto make_d = [inv_n](const SvfCoeffs& a, const SvfCoeffs& b) {
            return SvfCoeffs{
              (b.a1 - a.a1) * inv_n, (b.a2 - a.a2) * inv_n, (b.a3 - a.a3) * inv_n,
              (b.m0 - a.m0) * inv_n, (b.m1 - a.m1) * inv_n, (b.m2 - a.m2) * inv_n
            };
          };
          d_b1_1 = make_d(c_b1_1_, t_b1_1);
          d_b1_2 = make_d(c_b1_2_, t_b1_2);
          d_b2   = make_d(c_b2_,   t_b2);
          d_b3   = make_d(c_b3_,   t_b3);
          d_b4_1 = make_d(c_b4_1_, t_b4_1);
          d_b4_2 = make_d(c_b4_2_, t_b4_2);
          d_hp1  = (t_hp1 - hp1_g_) * inv_n;
          d_lp1  = (t_lp1 - lp1_g_) * inv_n;
          interp_active = true;
        }
        else
        {
          interp_active = false;
        }
      }
      if (interp_active)
      {
        if (sub_cnt == sub_len - 1)
        {
          c_b1_1_ = t_b1_1; c_b1_2_ = t_b1_2;
          c_b2_   = t_b2;   c_b3_   = t_b3;
          c_b4_1_ = t_b4_1; c_b4_2_ = t_b4_2;
          hp1_g_  = t_hp1;  lp1_g_  = t_lp1;
        }
        else
        {
          auto add_d = [](SvfCoeffs& c, const SvfCoeffs& d) {
            c.a1 += d.a1; c.a2 += d.a2; c.a3 += d.a3;
            c.m0 += d.m0; c.m1 += d.m1; c.m2 += d.m2;
          };
          add_d(c_b1_1_, d_b1_1); add_d(c_b1_2_, d_b1_2);
          add_d(c_b2_,   d_b2);   add_d(c_b3_,   d_b3);
          add_d(c_b4_1_, d_b4_1); add_d(c_b4_2_, d_b4_2);
          hp1_g_ += d_hp1;
          lp1_g_ += d_lp1;
        }
      }
      s_out_lin_ += smooth_a_ * (tgt_out - s_out_lin_);
      if (std::fabs(tgt_out - s_out_lin_) < 1e-5f * tgt_out) s_out_lin_ = tgt_out;
      sub_cnt = (sub_cnt + 1) & 7;

      float xl = in[0][i];
      float xr = (nch == 2) ? in[1][i] : xl;
      if (!is_finite(xl)) xl = 0.0f;
      if (!is_finite(xr)) xr = 0.0f;

      float ch_s[2] = {xl, xr};
      for (uint32_t c = 0; c < nch; ++c)
      {
        float y = ch_s[c];

        // Stage 1: Band 1
        if (type1 == kB1LowCut6)
          y = b1_1p_[c].process_hpf(y, hp1_g_);
        else if (type1 == kB1LowCut18)
          y = b1_s1_[c].process(b1_1p_[c].process_hpf(y, hp1_g_), c_b1_1_);
        else if (type1 == kB1LowCut24)
          y = b1_s2_[c].process(b1_s1_[c].process(y, c_b1_1_), c_b1_2_);
        else
          y = b1_s1_[c].process(y, c_b1_1_);

        // Stage 2 & 3: Mid Bells (with optional Dynamic EQ)
        y = b2_svf_[c].process(y, c_b2_);
        y = b3_svf_[c].process(y, c_b3_);

        // Stage 4: Band 4
        if (type4 == kB4HighCut6)
          y = b4_1p_[c].process_lpf(y, lp1_g_);
        else if (type4 == kB4HighCut18)
          y = b4_s1_[c].process(b4_1p_[c].process_lpf(y, lp1_g_), c_b4_1_);
        else if (type4 == kB4HighCut24)
          y = b4_s2_[c].process(b4_s1_[c].process(y, c_b4_1_), c_b4_2_);
        else
          y = b4_s1_[c].process(y, c_b4_1_);

        y = soft_ceiling(y * s_out_lin_);
        out[c][i] = is_finite(y) ? y : 0.0f;
      }
    }
  }

  float last_dyn_cut_b2_db() const { return last_dyn_cut2_db_; }
  float last_dyn_cut_b3_db() const { return last_dyn_cut3_db_; }

private:
  // TPT 1-pole (Zero-Delay Feedback) para cortes 6 dB/oct e 18 dB/oct
  struct OnePoleTpt
  {
    float s = 0.0f;
    void reset() { s = 0.0f; }
    inline float process_lpf(float x, float g)
    {
      constexpr float kAD = 1.0e-24f;
      const float v = (x - s) * (g / (1.0f + g));
      const float y = v + s;
      s = (y + v + kAD) - kAD;
      return y;
    }
    inline float process_hpf(float x, float g)
    {
      return x - process_lpf(x, g);
    }
  };

  // Cytomic / TPT 2-pole State-Variable Filter (sem clique em modulacao)
  struct SvfCoeffs
  {
    float a1 = 0.f, a2 = 0.f, a3 = 0.f;
    float m0 = 1.f, m1 = 0.f, m2 = 0.f;

    void set_lpf(float fc, float q, float sr)
    {
      const float g = std::tan(static_cast<float>(M_PI) * std::clamp(fc, 15.f, 0.45f * sr) / sr);
      const float k = 1.0f / std::max(q, 0.05f);
      a1 = 1.0f / (1.0f + g * (g + k));
      a2 = g * a1;
      a3 = g * a2;
      m0 = 0.0f; m1 = 0.0f; m2 = 1.0f;
    }

    void set_hpf(float fc, float q, float sr)
    {
      const float g = std::tan(static_cast<float>(M_PI) * std::clamp(fc, 15.f, 0.45f * sr) / sr);
      const float k = 1.0f / std::max(q, 0.05f);
      a1 = 1.0f / (1.0f + g * (g + k));
      a2 = g * a1;
      a3 = g * a2;
      m0 = 1.0f; m1 = -k; m2 = -1.0f;
    }

    void set_bandpass(float fc, float q, float sr)
    {
      const float g = std::tan(static_cast<float>(M_PI) * std::clamp(fc, 15.f, 0.45f * sr) / sr);
      const float k = 1.0f / std::max(q, 0.05f);
      a1 = 1.0f / (1.0f + g * (g + k));
      a2 = g * a1;
      a3 = g * a2;
      m0 = 0.0f; m1 = k; m2 = 0.0f; // pico 0 dB em fc
    }

    void set_bell(float fc, float q, float gain_db, float sr)
    {
      const float A = std::pow(10.0f, gain_db / 40.0f);
      const float g = std::tan(static_cast<float>(M_PI) * std::clamp(fc, 15.f, 0.45f * sr) / sr);
      const float k = 1.0f / (std::max(q, 0.1f) * A);
      a1 = 1.0f / (1.0f + g * (g + k));
      a2 = g * a1;
      a3 = g * a2;
      m0 = 1.0f;
      m1 = k * (A * A - 1.0f);
      m2 = 0.0f;
    }

    void set_low_shelf(float fc, float q, float gain_db, float sr)
    {
      const float A = std::pow(10.0f, gain_db / 40.0f);
      const float g = std::tan(static_cast<float>(M_PI) * std::clamp(fc, 15.f, 0.45f * sr) / sr) / std::sqrt(A);
      const float k = 1.0f / std::clamp(q, 0.3f, 2.0f);
      a1 = 1.0f / (1.0f + g * (g + k));
      a2 = g * a1;
      a3 = g * a2;
      m0 = 1.0f;
      m1 = k * (A - 1.0f);
      m2 = A * A - 1.0f;
    }

    void set_high_shelf(float fc, float q, float gain_db, float sr)
    {
      const float A = std::pow(10.0f, gain_db / 40.0f);
      const float g = std::tan(static_cast<float>(M_PI) * std::clamp(fc, 15.f, 0.45f * sr) / sr) * std::sqrt(A);
      const float k = 1.0f / std::clamp(q, 0.3f, 2.0f);
      a1 = 1.0f / (1.0f + g * (g + k));
      a2 = g * a1;
      a3 = g * a2;
      m0 = A * A;
      m1 = k * (1.0f - A) * A;
      m2 = 1.0f - A * A;
    }
  };

  struct SvfState
  {
    float ic1eq = 0.0f;
    float ic2eq = 0.0f;
    void reset() { ic1eq = ic2eq = 0.0f; }
    inline float process(float v0, const SvfCoeffs& c)
    {
      constexpr float kAD = 1.0e-24f;
      const float v3 = v0 - ic2eq;
      const float v1 = c.a1 * ic1eq + c.a2 * v3;
      const float v2 = ic2eq + c.a2 * ic1eq + c.a3 * v3;
      ic1eq = (2.0f * v1 - ic1eq + kAD) - kAD;
      ic2eq = (2.0f * v2 - ic2eq + kAD) - kAD;
      return c.m0 * v0 + c.m1 * v1 + c.m2 * v2;
    }
  };

  static inline bool is_finite(float v)
  {
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
  }

  static inline float db_to_lin(float db) { return std::pow(10.0f, db * 0.05f); }

  static inline float lin_to_db(float x)
  {
    const float xc = std::max(x, 1.0e-6f);
    uint32_t bits = 0;
    std::memcpy(&bits, &xc, sizeof(bits));
    const float exp_f = static_cast<float>(static_cast<int32_t>((bits >> 23) & 0xffu) - 127);
    bits = (bits & 0x007fffffu) | 0x3f800000u;
    float m = 1.0f;
    std::memcpy(&m, &bits, sizeof(m));
    const float f = m - 1.0f;
    return 6.0205999f * (exp_f + f * (1.4426950f + f * (-0.7213475f + f * (0.4808983f - 0.2022458f * f))));
  }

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

  float sr_ = 48000.0f;
  float smooth_a_ = 0.004f;
  float dyn_atk_ = 0.002f;
  float dyn_rel_ = 0.0002f;

  float sf_[4] = {80.f, 250.f, 2000.f, 8000.f};
  float sg_[4] = {0.f, 0.f, 0.f, 0.f};
  float sq_[4] = {0.707f, 1.f, 1.f, 0.707f};
  float s_out_lin_ = 1.0f;

  SvfState b1_s1_[2], b1_s2_[2], b2_svf_[2], b3_svf_[2], b4_s1_[2], b4_s2_[2];
  OnePoleTpt b1_1p_[2], b4_1p_[2];
  SvfCoeffs c_b1_1_, c_b1_2_, c_b2_, c_b3_, c_b4_1_, c_b4_2_;
  float hp1_g_ = 0.0f, lp1_g_ = 0.0f;
  int last_type1_ = -1, last_type4_ = -1;
  bool coeffs_init_ = false;

  SvfState dyn_det2_, dyn_det3_;
  float dyn_env2_ = 0.0f, dyn_env3_ = 0.0f;
  float last_dyn_cut2_db_ = 0.0f, last_dyn_cut3_db_ = 0.0f;
};

} // namespace starcz
