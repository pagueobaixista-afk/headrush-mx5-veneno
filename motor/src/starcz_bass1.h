// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Starcz Bass EQ: EQ parametrico de 1 banda no slot Bass EQ.
//  - Level = dB que a tela do Evil mostra (-20..+6). Frequency 1..10 -> 40 Hz..5 kHz (log).
//  - Q: Deep = sino estreito (Q 2.5), Shallow = sino largo (Q 0.7).
//  - Abaixo de ~60 Hz o sino vira prateleira de grave; acima de ~3 kHz, prateleira de agudo (transicao suave, os dois filtros rodam sempre).
//  - Sem passa-altas escondido: B0/Drop passam inteiros. Filtros TPT/SVF, parametros suavizados (5 ms).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace starcz
{
class StarczBass1
{
public:
  struct Params { float gain_db = 0.0f; float freq_hz = 250.0f; bool deep = false; };
  Params p;
  void init(float sr)
  {
    sr_ = (sr >= 22050.0f && sr <= 192000.0f) ? sr : 48000.0f;
    a_ = 1.0f - std::exp(-1.0f / (0.005f * sr_));
    sg_ = p.gain_db; slf_ = std::log(std::clamp(p.freq_hz, 30.0f, 8000.0f)); sq_ = p.deep ? 2.5f : 0.7f;
    for (int c = 0; c < 2; ++c) for (int k = 0; k < 3; ++k) { s1_[c][k] = s2_[c][k] = 0.0f; }
    upd();
  }
  void process(float* const* in, float* const* out, uint32_t nch, int32_t n)
  {
    const float tg = std::clamp(p.gain_db, -24.0f, 12.0f);
    const float tlf = std::log(std::clamp(p.freq_hz, 30.0f, 8000.0f));
    const float tq = p.deep ? 2.5f : 0.7f;
    for (int32_t i0 = 0; i0 < n; i0 += 16)
    {
      const int32_t m = std::min<int32_t>(16, n - i0);
      const float am = 1.0f - std::pow(1.0f - a_, static_cast<float>(m));
      sg_ += am * (tg - sg_); slf_ += am * (tlf - slf_); sq_ += am * (tq - sq_);
      upd();
      for (uint32_t c = 0; c < nch; ++c)
      {
        float* o = out[c]; const float* x = in[c];
        for (int32_t i = i0; i < i0 + m; ++i)
        {
          float v = x[i];
          if (!fin(v)) v = 0.0f;
          float y[3];
          for (int k = 0; k < 3; ++k)
          {
            const C& q = cf_[k];
            const float v3 = v - s2_[c][k];
            const float v1 = q.a1 * s1_[c][k] + q.a2 * v3;
            const float v2 = s2_[c][k] + q.a2 * s1_[c][k] + q.a3 * v3;
            s1_[c][k] = (2.0f * v1 - s1_[c][k] + 1e-24f) - 1e-24f;
            s2_[c][k] = (2.0f * v2 - s2_[c][k] + 1e-24f) - 1e-24f;
            y[k] = q.m0 * v + q.m1 * v1 + q.m2 * v2;
          }
          const float r = wl_ * y[1] + wh_ * y[2] + (1.0f - wl_ - wh_) * y[0];
          o[i] = fin(r) ? r : 0.0f;
        }
      }
    }
  }
private:
  struct C { float a1 = 0, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0; };
  static bool fin(float v) { uint32_t b; std::memcpy(&b, &v, 4); return (b & 0x7f800000u) != 0x7f800000u; }
  void svf(C& c, float f, float k, float g) { c.a1 = 1.0f / (1.0f + g * (g + k)); c.a2 = g * c.a1; c.a3 = g * c.a2; (void)f; }
  void upd()
  {
    const float f = std::exp(slf_), A = std::pow(10.0f, sg_ / 40.0f);
    const float g0 = std::tan(3.14159265f * std::min(f, 0.45f * sr_) / sr_);
    // 0: sino
    { const float k = 1.0f / (sq_ * A); svf(cf_[0], f, k, g0); cf_[0].m0 = 1; cf_[0].m1 = k * (A * A - 1.0f); cf_[0].m2 = 0; }
    // 1: prateleira de grave (Q 0.707)
    { const float k = 1.41421356f; svf(cf_[1], f, k, g0 / std::sqrt(A)); cf_[1].m0 = 1; cf_[1].m1 = k * (A - 1.0f); cf_[1].m2 = A * A - 1.0f; }
    // 2: prateleira de agudo (Q 0.707)
    { const float k = 1.41421356f; svf(cf_[2], f, k, g0 * std::sqrt(A)); cf_[2].m0 = A * A; cf_[2].m1 = k * (1.0f - A) * A; cf_[2].m2 = 1.0f - A * A; }
    // pesos: 80 -> 50 Hz vira prateleira de grave; 2,5k -> 3,5 kHz vira prateleira de agudo
    wl_ = std::clamp((std::log(80.0f) - std::log(f)) / (std::log(80.0f) - std::log(50.0f)), 0.0f, 1.0f);
    wh_ = std::clamp((std::log(f) - std::log(2500.0f)) / (std::log(3500.0f) - std::log(2500.0f)), 0.0f, 1.0f);
  }
  float sr_ = 48000.0f, a_ = 0.004f, sg_ = 0.0f, slf_ = 5.5f, sq_ = 0.7f, wl_ = 0.0f, wh_ = 0.0f;
  C cf_[3];
  float s1_[2][3] = {{0}}, s2_[2][3] = {{0}};
};
} // namespace starcz
