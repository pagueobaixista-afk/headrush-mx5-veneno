// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Starcz CalQ — equalizador grafico 5 bandas proporcional + calor de girador/indutor (100% Starcz, C++ RT ARMv7 NEON).
//   - 5 bandas assimetricas (80 / 240 / 750 / 2200 / 6600 Hz), Q proporcional 0.85..2.65
//   - Filtros TPT/SVF sem estalos, sub-guard 35 Hz automatico em boost de 80 Hz
//   - Otimizacao ARMv7: Pade soft-ceiling -0.5 dBFS e is_finite seguro com -ffast-math.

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

class StarczCaliQ
{
public:
  struct Params
  {
    // Faders normalizados 0..1 (0.5 = 0.00 dB flat exato)
    float fader[5] = {0.5f, 0.5f, 0.5f, 0.5f, 0.5f}; // 80, 240, 750, 2200, 6600 Hz
    float master_db = 0.0f;                          // -24 .. +15 dB
    float band_db[5] = {0.f, 0.f, 0.f, 0.f, 0.f};     // dB direto do Evil
    bool use_db = false;                              // true = usa band_db
  };

  Params p;

  static constexpr float kFreqs[5]   = {80.0f, 240.0f, 750.0f, 2200.0f, 6600.0f};
  static constexpr float kMinDb[5]   = {-13.75f, -13.25f, -13.25f, -9.625f, -9.625f};
  static constexpr float kMaxDb[5]   = {+13.25f, +13.25f, +13.25f, +9.500f, +9.500f};

  StarczCaliQ() { init(48000.0f); }

  void init(float sample_rate)
  {
    sr_ = (sample_rate >= 22050.0f && sample_rate <= 192000.0f) ? sample_rate : 48000.0f;
    smooth_a_ = 1.0f - std::exp(-1.0f / (0.012f * sr_));

    // Sub-guard 1a ordem @ 35 Hz (entra suavemente quando 80 Hz esta em boost)
    const float w_sub = 2.0f * static_cast<float>(M_PI) * 35.0f / sr_;
    sub_r_ = std::exp(-w_sub);
    sub_g_ = 0.5f * (1.0f + sub_r_);
    {
      // passa-altas 20 Hz 2a ordem Butterworth (so entra com o Lo em boost)
      const float g = std::tan(static_cast<float>(M_PI) * 20.0f / sr_);
      const float kq = 1.41421356f;
      sub_c_.a1 = 1.0f / (1.0f + g * (g + kq)); sub_c_.a2 = g * sub_c_.a1; sub_c_.a3 = g * sub_c_.a2;
      sub_c_.m0 = 1.0f; sub_c_.m1 = -kq; sub_c_.m2 = -1.0f;
    }

    for (int k = 0; k < 5; ++k)
    {
      s_db_[k] = fader_to_db(k, p.fader[k]);
      last_db_[k] = -999.0f;
      update_band(k, s_db_[k]);
    }
    s_master_lin_ = db_to_lin(std::clamp(p.master_db, -24.0f, 15.0f));
    reset();
  }

  void reset()
  {
    for (int c = 0; c < 2; ++c)
    {
      for (int k = 0; k < 5; ++k) st_[c][k].reset();
      sub_x1_[c] = sub_y1_[c] = 0.0f;
      sub_st_[c].reset();
    }
  }

  static inline float fader_to_db(int band, float norm)
  {
    const float x = std::clamp(norm, 0.0f, 1.0f);
    // Deadzone central ±1% para achar 0.00 dB exato facil
    if (std::fabs(x - 0.5f) <= 0.005f) return 0.0f;
    if (x > 0.5f)
    {
      const float t = (x - 0.505f) / 0.495f;
      return t * kMaxDb[band];
    }
    const float t = (0.495f - x) / 0.495f;
    return t * kMinDb[band];
  }

  void process(float* const* in, float* const* out, uint32_t num_channels, int32_t num_frames)
  {
    if (!in || !out || num_frames <= 0) return;
    const uint32_t nch = std::min(num_channels, 2u);
    if (nch == 0 || !in[0] || !out[0] || (nch == 2 && (!in[1] || !out[1]))) return;

    float tgt_db[5];
    for (int k = 0; k < 5; ++k) tgt_db[k] = p.use_db ? std::clamp(p.band_db[k], -18.0f, 18.0f) : fader_to_db(k, p.fader[k]);
    const float tgt_master = db_to_lin(std::clamp(p.master_db, -24.0f, 15.0f));

    for (int32_t i = 0; i < num_frames; ++i)
    {
      float boost_energy = 0.0f;
      for (int k = 0; k < 5; ++k)
      {
        s_db_[k] += smooth_a_ * (tgt_db[k] - s_db_[k]);
        if (std::fabs(tgt_db[k] - s_db_[k]) < 1e-3f) s_db_[k] = tgt_db[k];
        if (std::fabs(s_db_[k] - last_db_[k]) > 1e-4f)
        {
          update_band(k, s_db_[k]);
        }
        if (s_db_[k] > 0.0f) boost_energy += s_db_[k];
      }
      s_master_lin_ += smooth_a_ * (tgt_master - s_master_lin_);
      if (std::fabs(tgt_master - s_master_lin_) < 1e-5f * tgt_master) s_master_lin_ = tgt_master;

      // Calor de girador proporcional ao quanto as bandas estao impulsionadas (0 quando flat)
      const float gyr_amt = std::min(1.0f, boost_energy / 30.0f) * 0.03f;
      // Sub-guard 35 Hz entra proporcionalmente ao boost de 80 Hz
      const float sub_blend = std::clamp(s_db_[0] / 12.0f, 0.0f, 1.0f);

      for (uint32_t c = 0; c < nch; ++c)
      {
        float y = in[c][i];
        if (!is_finite(y)) y = 0.0f;

        for (int k = 0; k < 5; ++k)
        {
          y = st_[c][k].process(y, cf_[k]);
        }

        // Calor sutil de indutor/girador (2o + 3o harmonico musical apenas quando ha boost)
        if (gyr_amt > 1e-5f)
        {
          y = y + gyr_amt * (0.6f * y * y - 0.4f * y * y * y);
        }

        // Sub-guard 35 Hz quando 80 Hz esta boosted (mantem grave firme sem embolar)
        const float hp = sub_st_[c].process(y, sub_c_); // 20 Hz 2a ordem
        if (sub_blend > 1e-4f)
        {
          y = y + sub_blend * (hp - y);
        }

        y = soft_ceiling(y * s_master_lin_);
        out[c][i] = is_finite(y) ? y : 0.0f;
      }
    }
  }

private:
  struct SvfCoeffs
  {
    float a1 = 0.f, a2 = 0.f, a3 = 0.f;
    float m0 = 1.f, m1 = 0.f, m2 = 0.f;
  };

  struct SvfState
  {
    float ic1eq = 0.0f, ic2eq = 0.0f;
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

  void update_band(int k, float gain_db)
  {
    last_db_[k] = gain_db;
    if (k == 0 || k == 4)
    {
      // Lo = prateleira de grave (100 Hz), Hi = prateleira de agudo (3300 Hz), Q 0.707 (TPT/SVF)
      const float A = std::pow(10.0f, gain_db / 40.0f);
      const float kq = 1.41421356f;
      const float f = (k == 0) ? 100.0f : 3300.0f;
      const float g0 = std::tan(static_cast<float>(M_PI) * f / sr_);
      const float g = (k == 0) ? g0 / std::sqrt(A) : g0 * std::sqrt(A);
      cf_[k].a1 = 1.0f / (1.0f + g * (g + kq));
      cf_[k].a2 = g * cf_[k].a1;
      cf_[k].a3 = g * cf_[k].a2;
      if (k == 0) { cf_[k].m0 = 1.0f; cf_[k].m1 = kq * (A - 1.0f); cf_[k].m2 = A * A - 1.0f; }
      else { cf_[k].m0 = A * A; cf_[k].m1 = kq * (1.0f - A) * A; cf_[k].m2 = 1.0f - A * A; }
      return;
    }
    // Q Proporcional estilo Classic 5-Band: largo e musical em pequenos ajustes, focado nos extremos
    const float abs_g = std::fabs(gain_db);
    const float q_prop = 0.85f + 0.135f * abs_g; // 0.85 (@0 dB) .. ~2.65 (@13.25 dB)
    const float A = std::pow(10.0f, gain_db / 40.0f);
    const float g = std::tan(static_cast<float>(M_PI) * kFreqs[k] / sr_);
    const float kk = 1.0f / (q_prop * A);
    cf_[k].a1 = 1.0f / (1.0f + g * (g + kk));
    cf_[k].a2 = g * cf_[k].a1;
    cf_[k].a3 = g * cf_[k].a2;
    cf_[k].m0 = 1.0f;
    cf_[k].m1 = kk * (A * A - 1.0f);
    cf_[k].m2 = 0.0f;
  }

  static inline bool is_finite(float v)
  {
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
  }

  static inline float db_to_lin(float db) { return std::pow(10.0f, db * 0.05f); }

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
  float sub_r_ = 0.995f, sub_g_ = 0.997f;
  float s_db_[5] = {0.f, 0.f, 0.f, 0.f, 0.f};
  float last_db_[5] = {-999.f, -999.f, -999.f, -999.f, -999.f};
  float s_master_lin_ = 1.0f;

  SvfCoeffs cf_[5];
  SvfState st_[2][5];
  float sub_x1_[2] = {0.f, 0.f};
  float sub_y1_[2] = {0.f, 0.f};
  SvfCoeffs sub_c_;
  SvfState sub_st_[2];
};

} // namespace starcz
