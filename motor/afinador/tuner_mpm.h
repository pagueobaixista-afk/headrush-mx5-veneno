// MX5 VENENO - @JOHNSTARCZ (Starcz), 2026 | SPDX-License-Identifier: GPL-3.0-or-later
//
// Afinador LOW do MX5 VENENO: deteccao de altura pelo metodo McLeod (NSDF, McLeod & Wyvill 2005, metodo publico),
// codigo proprio. Pensado para baixo: A0 27,5 Hz ate ~1 kHz. Roda FORA da thread de audio.
//   entrada 48 kHz -> 2 passa-baixas biquad 1,6 kHz -> decimacao 4x (12 kHz) -> janela 4096 (341 ms)
//   NSDF ate lag 520 (23 Hz) -> primeiro pico >= 0,90 do maior -> refino parabolico.
#pragma once
#include <cmath>
#include <cstring>
#include <cstdint>

namespace tunerlow {

struct Biquad {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  void lowpass(float fs, float fc, float q) {
    const float w = 2.f * float(M_PI) * fc / fs, c = std::cos(w), s = std::sin(w), al = s / (2.f * q), a0 = 1.f + al;
    b0 = (1.f - c) * 0.5f / a0; b1 = (1.f - c) / a0; b2 = b0; a1 = -2.f * c / a0; a2 = (1.f - al) / a0;
  }
  inline float run(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
  void reset() { z1 = z2 = 0; }
};

struct Result { bool ok = false; float hz = 0, clarity = 0, rms_db = -200; };

class Detector {
public:
  static constexpr int kDec = 4;
  static constexpr int kN = 4096;        // amostras decimadas na janela
  static constexpr int kMaxLag = 520;    // 12000/520 = 23 Hz
  static constexpr int kMinLag = 11;     // ~1090 Hz
  float fs_dec = 12000.f;

  void init(float fs) {
    fs_dec = fs / kDec;
    lp1.lowpass(fs, 1600.f, 0.5412f); lp2.lowpass(fs, 1600.f, 1.3066f); // Butterworth 4a ordem
    lp1.reset(); lp2.reset(); phase = 0; widx = 0; filled = 0;
    std::memset(ring, 0, sizeof ring);
  }
  // recebe amostras a 48 kHz (thread do trabalhador, nunca a de audio)
  void push(const float* x, int n) {
    for (int i = 0; i < n; ++i) {
      const float y = lp2.run(lp1.run(x[i]));
      if (++phase >= kDec) { phase = 0; ring[widx] = y; widx = (widx + 1) % kN; if (filled < kN) ++filled; }
    }
  }
  Result analyse() {
    Result r;
    if (filled < kN) return r;
    for (int i = 0; i < kN; ++i) buf[i] = ring[(widx + i) % kN];
    double m = 0; for (int i = 0; i < kN; ++i) m += buf[i]; m /= kN;
    double e = 0; for (int i = 0; i < kN; ++i) { buf[i] -= float(m); e += double(buf[i]) * buf[i]; }
    r.rms_db = float(10.0 * std::log10(e / kN + 1e-20));
    if (r.rms_db < -62.f) return r;
    // NSDF n(t) = 2 r(t) / m(t)
    const int W = kN - kMaxLag;
    for (int t = 0; t <= kMaxLag; ++t) {
      float ac = 0, mm = 0;
      const float* a = buf; const float* b = buf + t;
      for (int i = 0; i < W; ++i) { ac += a[i] * b[i]; mm += a[i] * a[i] + b[i] * b[i]; }
      nsdf[t] = mm > 0.f ? 2.f * ac / mm : 0.f;
    }
    // picos-chave: maior valor de cada trecho positivo depois do primeiro cruzamento negativo
    int nk = 0; int t = 1;
    while (t < kMaxLag && nsdf[t] > 0) ++t;
    float gmax = 0;
    while (t < kMaxLag && nk < 64) {
      while (t < kMaxLag && nsdf[t] <= 0) ++t;
      int best = -1; float bv = -1;
      while (t < kMaxLag && nsdf[t] > 0) { if (nsdf[t] > bv && t >= kMinLag) { bv = nsdf[t]; best = t; } ++t; }
      if (best > 0) { keys[nk++] = best; if (bv > gmax) gmax = bv; }
    }
    if (nk == 0 || gmax < 0.55f) return r;
    int pick = keys[0];
    for (int k = 0; k < nk; ++k) if (nsdf[keys[k]] >= 0.90f * gmax) { pick = keys[k]; break; }
    // refino parabolico
    float lag = float(pick);
    if (pick > 0 && pick < kMaxLag) {
      const float a = nsdf[pick - 1], b = nsdf[pick], c = nsdf[pick + 1], d = a - 2 * b + c;
      if (d < 0) lag = pick + 0.5f * (a - c) / d;
    }
    r.hz = fs_dec / lag; r.clarity = nsdf[pick]; r.ok = true;
    return r;
  }
private:
  Biquad lp1, lp2; int phase = 0, widx = 0, filled = 0;
  float ring[kN]; float buf[kN]; float nsdf[kMaxLag + 2]; int keys[64];
};

// nota a partir de Hz e referencia (A4)
inline void nota(float hz, float ref, int& idx, int& oit, float& cents) {
  const float m = 69.f + 12.f * std::log2(hz / ref);
  const int mi = int(std::lround(m));
  cents = (m - mi) * 100.f; idx = ((mi % 12) + 12) % 12; oit = mi / 12 - 1;
}
} // namespace tunerlow
