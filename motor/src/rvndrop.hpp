// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// RvnDrop: algoritmo do pedal RvnDrop (dois leitores com emenda Hann em multiplos do periodo, preservacao de
// ataque e corte de lama em 220 Hz), adaptado para o Drop Starcz. Mesma interface de DropTune. Diferencas para o pedal original:
//   1. atraso de cada leitor e independente: trocar de nota nao desloca mais o leitor que esta soando;
//   2. na palhetada o leitor salta para 2 ms da entrada (o original ficava ate 48 ms atras);
//   3. busca do periodo em memoria linear (NEON) e repartida entre os blocos, sem pico de CPU;
//   4. quando a corda e abafada o leitor volta para perto da entrada (o original seguia soando ~35 ms);
//   5. anti-aliasing no CAPO. O modo Poly (janela fixa) ficou de fora: desafina notas graves.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "drop_tune.h"

class RvnDrop
{
public:
  float punch = 1.f; // 1 = TCHUG 0; 1,35 = TCHUG 100 (mesma escala do hook)
  uint32_t n_at = 0; // ataques detectados (diagnostico)
  RvnDrop() { cfg(); reset(); set_semitones(-4.f); ratio = ratio_t; }
  void set_tone(float k) { tone_t = k; }
  void set_semitones(float s)
  {
    if (s == st) return;
    st = s; ratio_t = std::pow(2.f, s / 12.f); capo = s > 0.01f;
    if (capo) aa.lpf(std::min(0.42f * 48000.f / ratio_t, 0.45f * 48000.f));
  }
  void reset()
  {
    std::memset(x, 0, sizeof x); std::memset(db, 0, sizeof db);
    w = 0; dw = 0; dA = kMin; dB = dN = 0; fi = fn = 0; qi = qn = 0; ratio = ratio_t;
    for (Bq* q : {&hp, &ah, &mud, &aa, &dl, &eq[0], &eq[1], &eq[2]}) q->z1 = q->z2 = 0;
    ef = es = 0; pk = lag1 = lag2 = 0; pk_t = 0; hold = 0; ref = 0; h1 = h2 = q1 = q2 = hpk = hl1 = hl2 = hf = hs = efm = el1 = el2 = 0; hk_t = ef_t = 0; env = nl = 0; forte = 0; v1 = v2 = v3 = espera = 1920; on_t = 0; armado = false; T = 48000.f / 41.2f; tau = kEnd; hop = 0;
  }
  void process(const float* in, float* out, int n)
  {
    if (w == 0) ratio = ratio_t; // recem-ligado: ja nasce na afinacao atual
    step_tone();
    const float att = std::clamp(0.45f + (punch - 1.f) * (0.55f / 0.35f), 0.f, 1.f) * 0.85f;
    for (int i = 0; i < n; ++i)
    {
      const float s0 = limpo(in[i]);
      const float s = hp.run(s0);
      x[w & kMask] = capo ? aa.run(s) : s;
      tracker(s);
      ratio += (ratio_t - ratio) * 0.0052f;
      if (std::fabs(ratio_t - ratio) < 1e-6f) ratio = ratio_t;
      const float rate = capo && w < 2400 ? 0.f : 1.f - ratio; // CAPO recem-ligado: 50 ms no tom original ate a memoria encher (sem buraco)

      const bool at = ataque(s), ab = abafou(s);
      if (at && !capo && qn == 0 && dA > kPre + 96) { dN = kPre; qn = 72; qi = 0; }
      else if (at && capo && qn == 0 && rate < 0.f)
      {
        const float P = std::max(80.f, T), alvo = kEmCapo * P * std::max(1.f, std::ceil(576.f / P)) + kMin + 48.f;
        if (dA > alvo + 96.f) { dN = alvo; qn = 72; qi = 0; }
      }
      else if (ab && !capo && qn == 0 && dA > 144.f) { dN = 48.f; qn = 192; qi = 0; }
      if (fn == 0 && qn == 0) emenda(rate);

      float y = ler(dA);
      dA = std::max(kMin, dA + rate);
      if (fn > 0)
      {
        const float g = 0.5f - 0.5f * cosr(static_cast<float>(fi) / fn);
        y += g * (ler(dB) - y);
        dB = std::max(kMin, dB + rate);
        if (++fi >= fn) { dA = dB; fn = 0; }
      }
      if (qn > 0)
      {
        const float t = static_cast<float>(qi) / qn, g = t * t * (3.f - 2.f * t);
        y += g * (ler(dN) - y);
        dN = std::max(kMin, dN + rate);
        if (++qi >= qn) { dA = dN; qn = 0; fn = 0; }
      }
      ++w;
      y = mud.run(y);
      const float ax = std::fabs(s);
      ef += (ax - ef) * 0.01379f; es += (ax - es) * 0.000833f; // 1,5 ms e 25 ms
      y += ah.run(s) * std::clamp((ef - es) * 6.f, 0.f, 1.f) * att;
      if (tone_k != 0.f) y = eq[2].run(eq[1].run(eq[0].run(y)));
      out[i] = y;
    }
  }

private:
  using Bq = DropTune::Bq;
  static constexpr int kBuf = 8192, kMask = kBuf - 1, kD = 1024, kDM = kD - 1, kWin = 160, kLag = 293, kEnd = 1 << 20;
  static constexpr float kMin = 4.f, kPre = 96.f, kEmCapo = 0.4f; // CAPO: emenda mais curta = menos atraso
  float x[kBuf], db[kD], lin[kWin + kLag + 8], cm[kLag + 2];
  uint32_t w, dw; float dA, dB, dN; int fi, fn, qi, qn;
  float ratio, ratio_t = 1.f, st = 99.f; bool capo = false;
  Bq hp, ah, mud, aa, dl, eq[3]; float tone_k = 0, tone_t = 0;
  float ef, es, pk, lag1, lag2, ref; int pk_t, hold;
  float h1, h2, q1, q2, hpk, hl1, hl2, hf, hs, efm, el1, el2; int hk_t, ef_t;
  float env, nl; int forte, espera, v1, v2, v3, on_t; bool armado;
  float T, soma, melhor, mdip; int tau, hop, bt; bool dip;

  static inline float limpo(float v) { uint32_t b; std::memcpy(&b, &v, 4); return (b & 0x7f800000u) == 0x7f800000u ? 0.f : v; }
  static inline float cosr(float t) // cos(pi t), 0..1
  {
    const float u = t - 0.5f, v = u * 3.14159265f, v2 = v * v;
    return -v * (1.f - v2 * (1.f / 6 - v2 * (1.f / 120 - v2 * (1.f / 5040 - v2 / 362880.f))));
  }
  void cfg()
  {
    auto hpf = [](Bq& q, double fc) { const double a = 2 * M_PI * fc / 48000, c = std::cos(a), al = std::sin(a) / (2 * 0.70710678); q.set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); };
    hpf(hp, 19); hpf(ah, 1600); mud.peak(220.f, 1.4f, -2.f); dl.lpf(550.f);
  }
  void step_tone() // mesmo TIMBRE do Drop anterior
  {
    if (tone_t == tone_k) return;
    const float d = tone_t - tone_k;
    tone_k = std::fabs(d) <= 0.04f ? tone_t : tone_k + (d > 0.f ? 0.04f : -0.04f);
    eq[0].shelf(120.f, -2.0f * tone_k, false); eq[1].peak(650.f, 0.6f, 3.2f * tone_k); eq[2].shelf(2500.f, 0.5f * tone_k, true);
  }
  inline float ler(float d) const
  {
    const int k = static_cast<int>(d) + 1; const float f = static_cast<float>(k) - d; // posicao = w - k + f
    const float a = x[(w - k - 1) & kMask], b = x[(w - k) & kMask], c = x[(w - k + 1) & kMask], e = x[(w - k + 2) & kMask];
    const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.f * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - c);
    return ((c3 * f + c2) * f + c1) * f + b;
  }
  inline bool ataque(float s)
  {
    const float a = std::fabs(s);
    if ((w & 95) == 0) { lag2 = lag1; lag1 = pk; }
    ref = a > ref ? a : ref * 0.99999f;
    // agudos (> 6 kHz, 2 polos): pega a palhetada repetida que nao sobe de volume
    const float n1 = 0.822f * (h1 + s - q1); q1 = s; h1 = n1;
    const float n2 = 0.822f * (h2 + n1 - q2); q2 = n1; h2 = n2;
    const float ah2 = std::fabs(n2), lv = std::max(ref, 0.003f);
    if ((w & 95) == 0) { hl2 = hl1; hl1 = hpk; el2 = el1; el1 = efm; }
    const bool on = hold == 0 && (a > 1.8f * lag2 + 0.02f * lv
                                  || ah2 > 2.5f * hl2 + 0.04f * pk + 0.006f * lv
                                  || (hf > 3.f * el2 && hf > 3.f * hs && hf > 4e-6f * lv * lv));
    hf += 0.0138f * (ah2 * ah2 - hf); hs += 0.00035f * (ah2 * ah2 - hs);
    if (hf >= efm) { efm = hf; ef_t = 3600; } else if (ef_t > 0) --ef_t; else efm *= 0.999f;
    if (ah2 >= hpk) { hpk = ah2; hk_t = 2400; } else if (hk_t > 0) --hk_t; else hpk *= 0.999f;
    n_at += on;
    if (a >= pk) { pk = a; pk_t = 2400; } else if (a >= 0.6f * pk) pk_t = 2400; else if (pk_t > 0) --pk_t; else pk *= 0.999f;
    if (hold > 0) --hold;
    if (on) hold = 1200;
    return on;
  }
  inline bool abafou(float s) // mesma regra de vale do Drop anterior
  {
    const float a = std::fabs(s);
    env = a > env ? a : env * 0.9931f;
    nl = a > nl ? a : nl * 0.99986f;
    if (on_t < 1000000) ++on_t;
    if (hold == 1200) on_t = 0;
    ++forte;
    if (a >= 0.5f * nl)
    {
      if (forte > 144)
      {
        v3 = v2; v2 = v1; v1 = std::min(forte, 2800);
        espera = std::clamp(static_cast<int>(1.6f * std::max(v1, std::max(v2, v3))), 384, 4400);
      }
      forte = 0; armado = true;
    }
    if (!armado || forte <= espera || env >= 0.22f * nl || !(on_t < 12000 || pk < 0.4f * nl)) return false;
    armado = false;
    return true;
  }
  void emenda(float rate)
  {
    const float ar = std::fabs(rate);
    if (ar < 1e-4f) return;
    const float P = std::max(80.f, T);
    const float J = P * std::clamp(std::ceil(576.f / P), 1.f, 8.f); // >= 12 ms, multiplo do periodo
    const float F = rate > 0.f ? J : kEmCapo * J; // trecho da emenda (DROP: o periodo inteiro, como no pedal original)
    if (rate > 0.f) { if (dA < J + kMin) return; dB = dA - J; fn = std::max(96, static_cast<int>(F / ar)); }
    else { if (dA > F + kMin) return; dB = dA + J; fn = std::max(96, static_cast<int>(std::max(0.f, dA - kMin) / ar)); }
    fi = 0;
  }
  void tracker(float s)
  {
    const float v = dl.run(s);
    if ((w & 3) == 0) db[dw++ & kDM] = v;
    if (++hop >= 256 && tau >= kEnd)
    {
      hop = 0; dw0 = dw - 1;
      float e = 0;
      for (int k = 0; k < kWin + kLag + 8; ++k) lin[k] = db[(dw - 1 - 2 * k) & kDM];
      for (int k = 0; k < kWin; ++k) e += lin[k] * lin[k];
      if (e < 5e-6f) return;
      tau = 12; soma = 1e-9f; melhor = 1.f; mdip = 1.f; bt = 12; dip = false;
    }
    if (tau < kEnd && (w & 15) == 0)
      for (int r = 0; r < 20 && tau < kEnd; ++r) passo();
  }
  inline float dif(int l) const { float d = 0; const float* q = lin + l; for (int k = 0; k < kWin; ++k) { const float z = lin[k] - q[k]; d += z * z; } return d; }
  void passo()
  {
    bool fim = tau > kLag;
    if (!fim)
    {
      const float d = dif(tau); cm[tau] = d; soma += d;
      const float nn = d * static_cast<float>(tau - 11) / soma;
      if (nn < 0.18f) { if (!dip || nn < mdip) { dip = true; mdip = melhor = nn; bt = tau; } }
      else if (dip) fim = true;
      if (!dip && nn < melhor) { melhor = nn; bt = tau; }
      ++tau;
    }
    if (!fim) return;
    if (melhor < 0.40f && bt > 12 && bt + 1 <= kLag && bt + 1 < tau) fino();
    tau = kEnd;
  }
  void fino() // refino na decimacao de 4 (o dobro da resolucao da busca)
  {
    float v[7]; int b = 0;
    for (int j = 0; j < 7; ++j)
    {
      const uint32_t l = static_cast<uint32_t>(2 * bt - 3 + j); float d = 0;
      for (uint32_t k = 0; k < 320; k += 2) { const float z = lin[k / 2] - db[(ini() - k - l) & kDM]; d += z * z; }
      v[j] = d; if (d < v[b]) b = j;
    }
    float t = static_cast<float>(2 * bt - 3 + b);
    if (b > 0 && b < 6) { const float den = v[b - 1] - 2 * v[b] + v[b + 1]; if (den > 1e-9f) t += std::clamp(0.5f * (v[b - 1] - v[b + 1]) / den, -0.5f, 0.5f); }
    t *= 4.f;
    T = std::fabs(t - T) > 0.06f * T ? t : T + 0.5f * (t - T);
  }
  uint32_t ini() const { return dw0; }
  uint32_t dw0 = 0;
};
