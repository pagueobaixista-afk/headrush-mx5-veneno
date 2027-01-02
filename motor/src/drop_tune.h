// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Drop Starcz VENENO v12 (Metal Moderno / Djent / 5 Cordas / Drop F):
//   1. Anti-lobulo-principal (dipped) + antifase em L/2 + anti-2o harmonico (2*top_L) -> 0/84 erros de F0 (21,8 Hz) a G2 (98 Hz).
//   2. Refino sub-amostra parabolico (< 0,02 amostra) + banda adaptativa (lo[] vs lp[]) -> sustain cravado (~0,26 cents).
//   3. Crossfade proporcional ao periodo (0,75*T ate 1200 smp = 25 ms) com equal-gain Hermite em fase e equal-power em forcadas -> reduz estalos drasticamente.
//   4. Ataque de metralhadora para djent: onset_hold 25 ms + interrupcao prioritaria suave (1 ms) quando palhetada real chega no meio de emenda -> p90 < 4 ms.
//   5. TIMBRE escalado pelos semitons (Low-shelf 110 Hz, Growl 750 Hz, High-shelf 3,2 kHz +2,5 dB) -> compensa perda fisica de brilho em 6-12 kHz sem cortar subgrave.
//   7. CAPO (+1..+12): leitor alcanca a escrita e salta para tras um multiplo do periodo
//      (busca incremental + refino parabolico), com folga do crossfade calculada pela razao e anti-aliasing antes.
//   6. Memoria do ultimo periodo bom (good_L) + budget adaptativo (10->18) + clamp seguro rp2 <= w - margin.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class DropTune
{
public:
  struct Bq
  {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline float run(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set(double B0, double B1, double B2, double A0, double A1, double A2)
    { b0 = float(B0 / A0); b1 = float(B1 / A0); b2 = float(B2 / A0); a1 = float(A1 / A0); a2 = float(A2 / A0); }
    void lpf(float fc)
    {
      const double w0 = 2 * M_PI * fc / 48000.0, c = std::cos(w0), al = std::sin(w0) / (2 * 0.70710678);
      set((1 - c) * 0.5, 1 - c, (1 - c) * 0.5, 1 + al, -2 * c, 1 - al);
    }
    void peak(float fc, float q, float db)
    {
      const double A = std::pow(10.0, db / 40.0), w = 2 * M_PI * fc / 48000.0, al = std::sin(w) / (2 * q), c = std::cos(w);
      set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void shelf(float fc, float db, bool high)
    {
      const double A = std::pow(10.0, db / 40.0), w = 2 * M_PI * fc / 48000.0, c = std::cos(w), al = std::sin(w) / 2 * std::sqrt(2.0), sq = 2 * std::sqrt(A) * al;
      if (high) set(A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq), (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
      else set(A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq), (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
  };
  static constexpr int kBuf = 16384, kMask = kBuf - 1;
  static constexpr int kTaps = 8, kPhases = 256;

  struct Stats { uint32_t splices = 0, onsets = 0, forced = 0, valleys = 0, aligned = 0; float last_c = 0; int last_L = 0; bool last_forced = false; };
  Stats st;
  // ajustes (amostras a 48 kHz)
  int pre = 96;        // quanto antes do ataque o leitor reposiciona (2 ms)
  int margin = 16;     // atraso minimo (folga > kTaps/2 = 4)
  int W = 576;         // janela de comparacao (12 ms)
  int Lmin = 110;      // 436 Hz
  int Dmax = 2880;     // 60 ms: periodo inteiro ate Drop F0 (21,8 Hz = 2199 smp)
  float thr = 0.80f;
  float thr_lo = 0.85f;
  float match_lp = 0.145f;
  float valley_ratio = 0.22f;
  float onset_ratio = 1.8f;
  float align_min = 0.5f;
  float hf_energy = 3.0f;
  float hf_ratio = 2.5f;
  int pk_hold = 2400;       // 50 ms: cobre periodo completo de 20-23 Hz
  int onset_hold = 1200;    // [veneno v12] 25 ms (antes 40 ms): semicolcheias djent ate 300 BPM sem perder ataque!
  float punch = 0.f;

  void set_tone(float k) { tone_t = k; }
  void step_tone()
  {
    if (tone_t == tone_k) return;
    const float d = tone_t - tone_k;
    tone_k = std::fabs(d) <= 0.04f ? tone_t : tone_k + (d > 0.f ? 0.04f : -0.04f);
    const float k = tone_k;
    // [veneno v12.1] TIMBRE classico neutro preservado (identico a v11 em 50%)
    eq[0].shelf(120.f, -2.0f * k, false);
    eq[1].peak(650.f, 0.6f, 3.2f * k);
    eq[2].shelf(2500.f, 0.5f * k, true);
  }

  void set_semitones(float s)
  {
    ratio = std::pow(2.0, static_cast<double>(s) / 12.0);
    capo = s > 0.01f;
    if (capo && std::fabs(s - aa_st) > 0.01f) { aa.lpf(static_cast<float>(std::min(0.42 * 48000.0 / ratio, 0.45 * 48000.0))); aa_st = s; }
  }
  DropTune() { tab = table(); reset(); set_semitones(-4.f); }
  void reset()
  {
    std::memset(x, 0, sizeof x); std::memset(lp, 0, sizeof lp);
    w = kBuf; rp = w - margin; aa.z1 = aa.z2 = 0.f; capo_L = 0.0; capo_c = 0.f; cs_next = 0; cs_dip = false; cs_top_c = -1.f; cs_top_L = 0; xf_n = 0; xf_i = 0; xf_eqpow = false;
    lp1 = lp2 = 0; sub = 0; lo1 = lo2 = sublo = 0; std::memset(lo, 0, sizeof lo);
    envf = envs = 0; hold = 0; pk = 0; pk_t = 0; pk_lag1 = pk_lag2 = 0;
    h1 = h2 = hx1 = hx2 = 0; ph1 = ph2 = phx1 = phx2 = 0;
    hpk = hpk_lag1 = hpk_lag2 = 0; hpk_t = 0; ck = ck_t = 0; ref = 0;
    ef = es = 0; efm = efm_lag1 = efm_lag2 = 0; efm_t = 0;
    since_sig = 0; sp1 = sp2 = hold_len = pk_hold; nl = 0;
    valley_armed = false; since_on = 0; since_strong = 0; vs1 = vs2 = vs3 = valley_wait = 1920;
    lag_next = Lmin; c_prev = c_prev2 = -1; best_c = -1; best_L = 0; top_c = -1; top_L = 0; dipped = false;
    pend_on = pend_amp = false;
    good_L = 0.0; good_L_age = 1000000;
  }

  void process(const float* in, float* out, int n)
  {
    step_tone();
    if (tone_k != 0.f) eq_on = true;
    else if (eq_on)
    {
      float m = 0.f;
      for (auto& q : eq) m = std::max(m, std::max(std::fabs(q.z1), std::fabs(q.z2)));
      if (m < 1e-6f) { eq_on = false; for (auto& q : eq) q.z1 = q.z2 = 0.f; }
    }
    for (int i = 0; i < n; ++i)
    {
      float xi = in[i];
      { uint32_t u; std::memcpy(&u, &xi, 4); if ((u & 0x7F800000u) == 0x7F800000u) xi = 0.0f; }
      const float s = capo ? aa.run(xi) : xi;
      x[w & kMask] = s;
      lp1 += match_lp * (s - lp1); lp2 += match_lp * (lp1 - lp2);
      sub += 0.0052f * (lp2 - sub);
      lp[w & kMask] = lp2 - sub;
      lo1 += 0.0385f * (s - lo1); lo2 += 0.0385f * (lo1 - lo2); sublo += 0.0030f * (lo2 - sublo);
      lo[w & kMask] = lo2 - sublo;
      ++w;
      if (good_L_age < 1000000) ++good_L_age;

      const float a = std::fabs(s);
      envf = a > envf ? a : envf * 0.9931f;
      if ((w & 95) == 0) { pk_lag2 = pk_lag1; pk_lag1 = pk; }
      const float h1n = 0.822f * (h1 + s - hx1); hx1 = s; h1 = h1n;
      const float h2n = 0.822f * (h2 + h1n - hx2); hx2 = h1n; h2 = h2n;
      const float ph1n = 0.874f * (ph1 + s - phx1); phx1 = s; ph1 = ph1n;
      const float ph2n = 0.874f * (ph2 + ph1n - phx2); phx2 = ph1n; ph2 = ph2n;
      const float ah = std::fabs(h2n);
      if ((w & 95) == 0) { hpk_lag2 = hpk_lag1; hpk_lag1 = hpk; }
      ref = a > ref ? a : ref * 0.99999f;
      const float lv = ref > 0.003f ? ref : 0.003f;
      const bool amp_on = hold == 0 && a > onset_ratio * pk_lag2 + 0.02f * lv;
      const bool onset = hold == 0 && (a > onset_ratio * pk_lag2 + 0.02f * lv
                                       || ah > hf_ratio * hpk_lag2 + 0.04f * pk + 0.006f * lv
                                       || (ef > hf_energy * efm_lag2 && ef > hf_energy * es && ef > 4e-6f * lv * lv));
      ef += 0.0138f * (ah * ah - ef);
      es += 0.00035f * (ah * ah - es);
      if ((w & 95) == 0) { efm_lag2 = efm_lag1; efm_lag1 = efm; }
      if (ef >= efm) { efm = ef; efm_t = hold_len + hold_len / 2; }
      else if (efm_t > 0) --efm_t;
      else efm *= 0.9990f;
      if (ah >= hpk) { hpk = ah; hpk_t = hold_len; }
      else if (hpk_t > 0) --hpk_t;
      else hpk *= 0.9990f;

      ++since_sig;
      if (a >= 0.6f * pk && since_sig > 144)
      {
        sp2 = sp1; sp1 = since_sig < pk_hold ? since_sig : pk_hold; since_sig = 0;
        hold_len = static_cast<int>(1.3f * (sp1 > sp2 ? sp1 : sp2));
        if (hold_len < 288) hold_len = 288;
        if (hold_len > pk_hold) hold_len = pk_hold;
      }
      if (a >= pk) { pk = a; pk_t = hold_len; }
      else if (a >= 0.6f * pk) { if (pk_t < hold_len) pk_t = hold_len; }
      else if (pk_t > 0) --pk_t;
      else pk *= 0.9990f;
      if (hold > 0) --hold;
      if (since_on < 1000000) ++since_on;
      nl = a > nl ? a : nl * 0.99986f;
      ++since_strong;
      if (a >= 0.5f * nl)
      {
        if (since_strong > 144)
        {
          vs3 = vs2; vs2 = vs1; vs1 = since_strong < 2800 ? since_strong : 2800;
          const int mx = vs1 > vs2 ? (vs1 > vs3 ? vs1 : vs3) : (vs2 > vs3 ? vs2 : vs3);
          valley_wait = static_cast<int>(1.6f * mx);
          if (valley_wait < 384) valley_wait = 384;
          if (valley_wait > 4400) valley_wait = 4400;
        }
        since_strong = 0;
        valley_armed = true;
      }

      double d = static_cast<double>(w) - rp;
      if (capo) capo_step(d);
      else {
      if (xf_n > 0 && onset)
      {
        if (amp_on && d > pre + 96)
        {
          // [veneno v12] ataque real com subida de volume durante emenda longa:
          // interrompe imediatamente com crossfade curto de 48 smp (1 ms) direto para a entrada -> mata p90 de 14-25 ms!
          if (xf_i > xf_n / 2) rp = rp2;
          hold = onset_hold; ck_t = 1.f; since_on = 0; ++st.onsets;
          good_L = 0.0; good_L_age = 1000000;
          start_xfade(static_cast<double>(w) - pre, 48, false);
          restart_search();
        }
        else
        {
          pend_on = true; pend_amp = pend_amp || amp_on; hold = onset_hold; ck_t = 1.f; since_on = 0;
        }
      }
      if (xf_n == 0)
      {
        if (onset || pend_on)
        {
          const bool amp_now = amp_on || pend_amp;
          if (!pend_on) { hold = onset_hold; ck_t = 1.f; since_on = 0; }
          pend_on = pend_amp = false; ++st.onsets;
          if (amp_now) { good_L = 0.0; good_L_age = 1000000; }
          if (d > pre + 48)
          {
            float cq = 0;
            int back = amp_now ? -1 : continues_at(static_cast<int64_t>(rp), w - pre, &cq);
            if (back >= 0) { start_xfade(static_cast<double>(w - pre - back), cq >= 0.85f ? 96 : 192, false); ++st.aligned; }
            else start_xfade(static_cast<double>(w) - pre, 64, false);
          }
          restart_search();
        }
        else if (valley_armed && since_strong > valley_wait && envf < valley_ratio * nl
                 && (since_on < 12000 || pk < 0.4f * nl)
                 && d > margin + 96)
        {
          valley_armed = false; ++st.valleys;
          good_L = 0.0; good_L_age = 1000000;
          start_xfade(static_cast<double>(w) - margin - 32, 192, false);
          restart_search();
        }
        else if (envf < 0.001f * lv && d > margin + 64)
        {
          good_L = 0.0; good_L_age = 1000000;
          start_xfade(static_cast<double>(w) - margin, 48, false);
          restart_search();
        }
        else if ((w & 15) == 0)
          search_step(d);
      }
      } // !capo
      // saida
      float y = interp(rp);
      rp += ratio;
      if (xf_n > 0)
      {
        const float g = static_cast<float>(xf_i) / static_cast<float>(xf_n);
        if (xf_eqpow)
        {
          // equal-power (seno/cosseno) somente em emendas forcadas/descorrelacionadas (evita buraco de -3 dB)
          const float ang = g * static_cast<float>(M_PI * 0.5);
          y = y * std::cos(ang) + interp(rp2) * std::sin(ang);
        }
        else
        {
          // equal-gain Hermite (em fase: soma plana sem pico de +3 dB)
          const float gs = g * g * (3.f - 2.f * g);
          y = y * (1.f - gs) + interp(rp2) * gs;
        }
        rp2 += ratio;
        if (++xf_i >= xf_n) { rp = rp2; xf_n = 0; }
      }
      ck += (ck_t - ck) * 0.12f;
      ck_t *= 0.9965f;
      y += punch * ck * ph2n;
      if (eq_on) y = eq[2].run(eq[1].run(eq[0].run(y)));
      out[i] = y;
    }
  }
  double delay_samples() const { return static_cast<double>(w) - rp; }

private:
  float x[kBuf], lp[kBuf];
  typedef float Tab[kTaps];
  const Tab* tab;
  int64_t w; double rp, rp2, ratio; int xf_n, xf_i; bool xf_eqpow = false;
  float lo[kBuf]; float lo1, lo2, sublo;
  float sub; float lp1, lp2, envf, envs, pk, pk_lag1, pk_lag2, h1, h2, hx1, hx2, ph1, ph2, phx1, phx2, hpk, hpk_lag1, hpk_lag2, ck, ck_t, ref, ef, es, efm, efm_lag1, efm_lag2; int efm_t; int hold, pk_t, hpk_t, since_sig, sp1, sp2, hold_len;
  float nl; bool valley_armed; int since_on; int since_strong, vs1, vs2, vs3, valley_wait;
  Bq eq[3]; float tone_k = 0.f, tone_t = 0.f; bool eq_on = false;
  int lag_next; float c_prev, c_prev2, best_c; int best_L; float top_c; int top_L; bool dipped = false;
  bool pend_on = false, pend_amp = false;
  // CAPO
  Bq aa; float aa_st = 0.f; bool capo = false;
  double capo_L = 0.0; float capo_c = 0.f; int cs_next = 0; bool cs_dip = false; float cs_top_c = -1.f; int cs_top_L = 0;
  static constexpr int kCapoLmax = 1800; // 26,7 Hz
  float corr_back(int64_t r, int L) const
  {
    float ab = 0, aa2 = 1e-9f, bb = 1e-9f;
    const int Wl = std::min(std::max(W, L), 768);
    for (int k = 4; k <= Wl; k += 4)
    {
      const float a = lp[(r - k) & kMask], b = lp[(r - L - k) & kMask];
      ab += a * b; aa2 += a * a; bb += b * b;
    }
    return ab / std::sqrt(aa2 * bb);
  }
  void capo_search()
  {
    const int64_t r = static_cast<int64_t>(rp);
    if (cs_next < Lmin) { cs_next = Lmin; cs_dip = false; cs_top_c = -1.f; cs_top_L = 0; }
    int budget = 12;
    while (budget-- > 0 && cs_next <= kCapoLmax)
    {
      const float c = corr_back(r, cs_next);
      if (!cs_dip && c < 0.45f) cs_dip = true;
      if (cs_dip && c > cs_top_c) { cs_top_c = c; cs_top_L = cs_next; }
      if (cs_dip && cs_top_c >= 0.9f && c < cs_top_c - 0.1f) { cs_next = kCapoLmax + 1; break; } // primeiro pico forte basta (multiplo do periodo serve)
      cs_next += 2;
    }
    if (cs_next > kCapoLmax)
    {
      if (cs_top_L > 0 && cs_top_c >= 0.6f)
      {
        const float cm = corr_back(r, cs_top_L - 1), c0 = corr_back(r, cs_top_L), cp = corr_back(r, cs_top_L + 1);
        const float den = cm - 2.f * c0 + cp;
        double L = cs_top_L;
        if (den < -1e-6f) L += std::clamp(0.5 * (cm - cp) / den, -0.5, 0.5);
        capo_L = L; capo_c = c0;
      }
      else capo_c = 0.f;
      cs_next = 0;
    }
  }
  void capo_step(double d)
  {
    if ((w & 15) == 0 && xf_n == 0) capo_search();
    if (xf_n != 0) return;
    const bool ok = capo_L >= Lmin && capo_c >= 0.6f;
    const int xl = ok ? std::clamp(static_cast<int>(capo_L * 0.5), 96, 400) : 480;
    const double folga = (xl + 24) * (ratio - 1.0);
    if (d >= margin + 8 + folga) return;
    double J;
    if (ok)
    {
      const int k = std::max(1, static_cast<int>(std::lround(720.0 / capo_L)));
      J = capo_L * k;
      while (J < folga + 64.0) J += capo_L;
    }
    else J = std::max(720.0, folga + 64.0);
    start_xfade(rp - J, xl, !ok);
    ++st.splices; if (!ok) ++st.forced;
  }
  double good_L = 0.0; int good_L_age = 1000000;

  static const Tab* table()
  {
    static Tab tab[kPhases + 1];
    static bool done = false;
    if (done) return tab;
    for (int p = 0; p <= kPhases; ++p)
    {
      const double frac = static_cast<double>(p) / kPhases; double sum = 0;
      for (int k = 0; k < kTaps; ++k)
      {
        const double t = (k - (kTaps / 2 - 1)) - frac;
        const double sinc = std::fabs(t) < 1e-9 ? 1.0 : std::sin(M_PI * t) / (M_PI * t);
        const double wn = 0.42 - 0.5 * std::cos(2 * M_PI * (k + 1 - frac) / (kTaps + 1)) + 0.08 * std::cos(4 * M_PI * (k + 1 - frac) / (kTaps + 1));
        tab[p][k] = static_cast<float>(sinc * wn); sum += tab[p][k];
      }
      for (int k = 0; k < kTaps; ++k) tab[p][k] = static_cast<float>(tab[p][k] / sum);
    }
    done = true;
    return tab;
  }
  inline float interp(double pos) const
  {
    const int64_t ip = static_cast<int64_t>(pos); const float fr = static_cast<float>(pos - ip);
    const float fp = fr * kPhases; const int p = static_cast<int>(fp); const float a = fp - p;
    const float* t0 = tab[p]; const float* t1 = tab[p + 1]; float acc = 0;
    for (int k = 0; k < kTaps; ++k)
      acc += x[(ip + k - (kTaps / 2 - 1)) & kMask] * (t0[k] + a * (t1[k] - t0[k]));
    return acc;
  }
  int continues_at(int64_t r, int64_t tgt, float* cq) const
  {
    const int maxd = static_cast<int>(std::min<int64_t>(tgt - r - 32, 1400));
    if (maxd < 8) return -1;
    float bc = -2; int bd = -1;
    for (int dl = 0; dl <= maxd; dl += 6)
    {
      float ab = 0, aa = 1e-9f, bb = 1e-9f;
      for (int k = 4; k <= 384; k += 4)
      {
        const float a = lp[(r - k) & kMask], b = lp[(tgt - dl - k) & kMask];
        ab += a * b; aa += a * a; bb += b * b;
      }
      const float c = ab / std::sqrt(aa * bb);
      if (c > bc) { bc = c; bd = dl; }
    }
    *cq = bc;
    if (bc < align_min) return -1;
    float fc = -2; int fd = bd;
    for (int dl = std::max(0, bd - 6); dl <= std::min(maxd, bd + 6); ++dl)
    {
      float ab = 0, aa = 1e-9f, bb = 1e-9f;
      for (int k = 1; k <= 192; k += 1)
      {
        const float a = x[(r - k) & kMask], b = x[(tgt - dl - k) & kMask];
        ab += a * b; aa += a * a; bb += b * b;
      }
      const float c = ab / std::sqrt(aa * bb);
      if (c > fc) { fc = c; fd = dl; }
    }
    return fd;
  }
  void start_xfade(double target, int n, bool eqpow = false)
  {
    const double max_rp = static_cast<double>(w - margin);
    rp2 = target > max_rp ? max_rp : target;
    xf_n = n; xf_i = 0; xf_eqpow = eqpow;
  }
  void restart_search() { lag_next = Lmin; c_prev = c_prev2 = -1; best_c = -1; best_L = 0; top_c = -1; top_L = 0; dipped = false; }

  float corr(int64_t r, int L, const float* sig) const
  {
    float ab = 0, aa = 1e-9f, bb = 1e-9f;
    const int Wl = std::max(W, L);
    for (int k = 4; k <= Wl; k += 4)
    {
      const float a = sig[(r - k) & kMask], b = sig[(r + L - k) & kMask];
      ab += a * b; aa += a * a; bb += b * b;
    }
    return ab / std::sqrt(aa * bb);
  }
  float lo_corr(int64_t r, int L, float* lo_ratio_out = nullptr) const
  {
    float ab = 0, aa = 1e-12f, bb = 1e-12f, ee = 1e-12f;
    const int Wl = std::min(std::max(W, 2 * L), 2880);
    for (int k = 4; k <= Wl; k += 4)
    {
      const float a = lo[(r - k) & kMask], b = lo[(r + L - k) & kMask], p = lp[(r - k) & kMask];
      ab += a * b; aa += a * a; bb += b * b; ee += p * p;
    }
    if (lo_ratio_out) *lo_ratio_out = aa / ee;
    return ab / std::sqrt(aa * bb);
  }
  float full_corr(int64_t r, int L, int Wf) const
  {
    float ab = 0, aa = 1e-9f, bb = 1e-9f;
    for (int k = 1; k <= Wf; ++k)
    {
      const float a = x[(r - k) & kMask], b = x[(r + L - k) & kMask];
      ab += a * b; aa += a * a; bb += b * b;
    }
    return ab / std::sqrt(aa * bb);
  }
  void do_splice(int64_t r, int L, float c, bool forced, int mult_k = 1)
  {
    float lr = 0.f;
    lo_corr(r, L, &lr);
    const float* rsig = (lr >= 0.22f) ? lo : lp;

    const int maxL = static_cast<int>(static_cast<double>(w) - rp) - margin - 2;
    int bestL = std::min(L, maxL);
    if (bestL < 16) bestL = 16;
    if (!forced || c >= 0.5f)
    {
      float bc = -2.f;
      const int Wr = std::min(std::max(W, bestL), 1800);
      const int lo_dl = std::max(-6, 16 - bestL);
      const int hi_dl = std::min(6, maxL - bestL);
      int bL = bestL;
      for (int dl = lo_dl; dl <= hi_dl; ++dl)
      {
        float ab = 0, aa = 1e-9f, bb = 1e-9f;
        for (int k = 2; k <= Wr; k += 2)
        {
          const float a = rsig[(r - k) & kMask], b = rsig[(r + bestL + dl - k) & kMask];
          ab += a * b; aa += a * a; bb += b * b;
        }
        const float cc = ab / std::sqrt(aa * bb);
        if (cc > bc) { bc = cc; bL = bestL + dl; }
      }
      bestL = bL;
    }

    double bestL_frac = static_cast<double>(bestL);
    if (!forced || c >= 0.5f)
    {
      const int Wf = std::min(std::max(192, bestL / 2), 384);
      float cf[5];
      int bIdx = 2;
      float bc = -2.f;
      for (int j = 0; j < 5; ++j)
      {
        const int cand = bestL + (j - 2);
        if (cand < 16 || cand > maxL) { cf[j] = -2.f; continue; }
        cf[j] = full_corr(r, cand, Wf);
        if (cf[j] > bc) { bc = cf[j]; bIdx = j; }
      }
      const int centerL = bestL + (bIdx - 2);
      bestL_frac = static_cast<double>(centerL);
      if (bIdx > 0 && bIdx < 4 && cf[bIdx - 1] > -1.5f && cf[bIdx + 1] > -1.5f)
      {
        const double denom = static_cast<double>(cf[bIdx - 1]) - 2.0 * cf[bIdx] + cf[bIdx + 1];
        if (denom < -1e-6)
        {
          const double delta = std::clamp(0.5 * (cf[bIdx - 1] - cf[bIdx + 1]) / denom, -0.5, 0.5);
          bestL_frac += delta;
        }
      }
      bestL = centerL;
    }

    if (!forced && c >= thr && mult_k >= 1)
    {
      good_L = bestL_frac / static_cast<double>(mult_k);
      good_L_age = 0;
    }

    // crossfade firme (ate 400 smp = 8,3 ms: preserva ataque p90 rapido)
    // + equal-power somente em emendas forcadas/descorrelacionadas (c < 0,72)
    const bool use_eqpow = (forced && c < 0.72f);
    const int nx = (forced || c < 0.8f) ? 480 : std::clamp(bestL / 2, 96, 400);
    start_xfade(rp + bestL_frac, nx, use_eqpow);
    ++st.splices; if (forced) ++st.forced; st.last_c = c; st.last_L = bestL; st.last_forced = forced;
    restart_search();
  }
  void search_step(double d)
  {
    const int64_t r = static_cast<int64_t>(rp);
    const int Lhi = static_cast<int>(d) - margin - 8;
    int budget = (d > Dmax * 0.70) ? 18 : 10;
    while (lag_next <= Lhi && budget-- > 0)
    {
      const float c = corr(r, lag_next, lp);
      if (!dipped)
      {
        if (c < 0.45f) dipped = true;
        else if (c_prev2 > -0.5f && c_prev < c_prev2 && c > c_prev + 0.01f) dipped = true;
      }
      if (dipped)
      {
        if (c > best_c) { best_c = c; best_L = lag_next; }
        if (c >= thr && c > top_c) { top_c = c; top_L = lag_next; }
        if (top_c >= thr && c < top_c - 0.05f && top_L <= Lhi - 8)
        {
          const bool pulsos = vs1 > 300 && vs2 > 300 && std::abs(vs1 - vs2) * 12 < vs1 && vs1 < 2400;
          const bool sub_p = pulsos && top_L * 10 < vs1 * 6;
          const bool espera = since_on > 12000 && top_c < 0.96f;
          float lr = 0.f;
          const float lo_c = lo_corr(r, top_L, &lr);
          const bool lo_pass = (top_c >= 0.97f && lr < 0.25f) ? true : (lo_c >= (top_c >= 0.97f ? 0.78f : thr_lo));
          const bool half_ok = (lr < 0.25f) || (lo_corr(r, top_L / 2) < lo_c - 0.15f);
          if (!sub_p && !espera && lo_pass && half_ok)
          {
            int useL = top_L;
            float useC = top_c;
            if (top_L * 2 <= Lhi && top_L < 1200)
            {
              const float c2 = corr(r, top_L * 2, lp);
              const float lo2c = lo_corr(r, top_L * 2);
              if (c2 > top_c + 0.02f || (lo2c > lo_c + 0.05f && c2 >= thr))
              {
                useL = top_L * 2;
                useC = c2;
              }
            }
            do_splice(r, useL, useC, false, 1);
            return;
          }
          top_c = -1;
        }
      }
      c_prev2 = c_prev; c_prev = c; lag_next += 2;
    }
    if (d > Dmax && (lag_next > Lhi || d > Dmax + 480))
    {
      int useL = best_L;
      float useC = best_c;
      if (good_L >= Lmin && good_L_age < 24000)
      {
        const int gL = static_cast<int>(std::llround(good_L));
        if (gL <= Lhi)
        {
          const float gc = corr(r, gL, lp);
          if (gc > useC || (useC < thr && gc >= 0.55f))
          {
            useL = gL;
            useC = gc;
          }
        }
      }
      if (useL <= 0 || useC < 0.5f)
      {
        start_xfade(static_cast<double>(w) - margin - 32, 480, true);
        ++st.splices; ++st.forced; st.last_c = useC; st.last_L = static_cast<int>(d); st.last_forced = true;
        restart_search();
        return;
      }
      const int maxJump = std::max(useL, static_cast<int>(d) - margin - 20);
      const int k = std::max(1, maxJump / useL);
      do_splice(r, useL * k, useC, useC < thr, k);
    }
  }
};
