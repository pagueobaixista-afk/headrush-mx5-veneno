// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Enderecos verificados no Evil 2.7 da HeadRush MX5 (inmusic,hg04):
//   - Bypass                   : +0x26b (uint8_t)
//   - Subobjeto SESP           : +0x2d8 (SampleRate em +0x540, 12 floats + 2 tipos a partir de +0x554, stride 0x14)
//   - Flags A/B: /tmp/paraeq_original e NAM/nam_paraeq_off.txt

#pragma once

#include "starcz_paraeq.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace starcz_hook
{

static constexpr uintptr_t kMx5ParaEqTabela      = 0x17e388cu;
static constexpr uint32_t  kMx5ParaEqOrigProcess = 0x2c6908u;
static constexpr uint32_t  kMx5ParaEqSlot        = 8u;

using EvilProcessFn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
static EvilProcessFn g_orig_para_eq_process = reinterpret_cast<EvilProcessFn>(kMx5ParaEqOrigProcess);

struct ParaEqInstance
{ uint64_t uso = 0;
  void* owner = nullptr;
  starcz::StarczParaEQ eq;
  float bypass_gain = 1.0f;   // rampa liga/desliga
  bool initialized = false;
};

static ParaEqInstance g_paraeq_pool[8];
static uint64_t g_paraeq_pool_seq = 0;

static ParaEqInstance* get_paraeq_instance(void* this_)
{ // vaga propria por bloco; cheio = reaproveita a mais parada, sempre zerada e com rampa
  const uint64_t agora = ++g_paraeq_pool_seq;
  for (auto& s : g_paraeq_pool) if (s.owner == this_) { s.uso = agora; return &s; }
  ParaEqInstance* v = &g_paraeq_pool[0];
  for (auto& s : g_paraeq_pool) { if (!s.owner) { v = &s; break; } if (s.uso < v->uso) v = &s; }
  v->owner = this_; v->uso = agora; v->initialized = false; v->bypass_gain = 0.0f;
  return v;
}

static inline float peq_f32(const void* base, size_t off)
{
  float v = 0.0f;
  std::memcpy(&v, static_cast<const uint8_t*>(base) + off, sizeof(float));
  return v;
}

static inline uint8_t peq_u8(const void* base, size_t off)
{
  return *(static_cast<const uint8_t*>(base) + off);
}

static volatile bool g_paraeq_use_legacy = false;

static void hook_para_eq_process(
    void* this_, uint32_t numInChannels, float** input,
    uint32_t numOutChannels, float** output, int32_t numFrames,
    uint32_t* flags, void* ctx, uint32_t auxFlag)
{
  if (g_paraeq_use_legacy || !this_ || !input || !output || numFrames <= 0)
  {
    g_orig_para_eq_process(this_, numInChannels, input, numOutChannels, output, numFrames, flags, ctx, auxFlag);
    return;
  }

  const uint32_t nch = std::min(std::min(numInChannels, numOutChannels), 2u);
  if (nch == 0 || !input[0] || !output[0] || (nch == 2 && (!input[1] || !output[1]))) return;

  const bool byp_ = peq_u8(this_, 0x26b) != 0;   // desligado: so passa direto depois que a rampa chegou a zero
  if (byp_ && get_paraeq_instance(this_)->bypass_gain < 1e-4f)
  {
    for (uint32_t c = 0; c < nch; ++c)
      if (output[c] != input[c])
        std::memcpy(output[c], input[c], static_cast<size_t>(numFrames) * sizeof(float));
    return;
  }

  ParaEqInstance* inst = get_paraeq_instance(this_);
  if (!inst->initialized)
  {
    inst->eq.init(48000.0f);
    inst->initialized = true;
  }

  // Leitura dos 4 conjuntos Gain/Freq/Q a partir do bloco SESP (+0x554, stride 0x14)
  // medido ao vivo na MX5 20/12/2026: ganho LINEAR, Freq em Hz, Q real
  static const uint32_t kOffQ[4] = {0x5f4u, 0x600u, 0x614u, 0x628u};
  for (int k = 0; k < 4; ++k)
  {
    const float gl = peq_f32(this_, 0x554u + k * 0x14u);
    const float fz = peq_f32(this_, 0x5a4u + k * 0x14u);
    const float qq = peq_f32(this_, kOffQ[k]);
    inst->eq.p.b[k].gain_db = (gl > 1.0e-6f && gl < 1.0e6f) ? 20.0f * std::log10(gl) : 0.0f;
    inst->eq.p.b[k].freq_hz = (fz >= 10.0f && fz <= 24000.0f) ? fz : 1000.0f;
    inst->eq.p.b[k].q       = (qq >= 0.05f && qq <= 20.0f) ? qq : 0.707f;
  }
  // Tipos do Evil (0 Shelf, 1 Peak, 2 6dB, 3 12dB, 4 24dB, 5 Notch) -> tipos do ParaEQ Pro
  static const int kT1[6] = {starcz::kB1LowShelf, starcz::kB1Bell, starcz::kB1LowCut6, starcz::kB1LowCut12, starcz::kB1LowCut24, starcz::kB1Bell};
  static const int kT4[6] = {starcz::kB4HighShelf, starcz::kB4Bell, starcz::kB4HighCut6, starcz::kB4HighCut12, starcz::kB4HighCut24, starcz::kB4Bell};
  const uint8_t t1 = peq_u8(this_, 0x54c), t4 = peq_u8(this_, 0x54f);
  inst->eq.p.type1 = kT1[t1 < 6 ? t1 : 0];
  inst->eq.p.type4 = kT4[t4 < 6 ? t4 : 0];
  // Notch = sino estreito e fundo
  if (t1 == 5) { inst->eq.p.b[0].gain_db = -30.0f; inst->eq.p.b[0].q = std::max(inst->eq.p.b[0].q, 4.0f); }
  if (t4 == 5) { inst->eq.p.b[3].gain_db = -30.0f; inst->eq.p.b[3].q = std::max(inst->eq.p.b[3].q, 4.0f); }
  inst->eq.p.dyn_amt_b2 = 0.0f;
  inst->eq.p.dyn_amt_b3 = 0.0f;

  // rampa de 5 ms entre o sinal direto e o processado (liga/desliga sem estalo)
  float dry_[2][256];
  const bool tr_ = (byp_ || inst->bypass_gain < 0.9999f) && numFrames <= 256;
  if (tr_) for (uint32_t c = 0; c < nch; ++c) std::memcpy(dry_[c], input[c], static_cast<size_t>(numFrames) * sizeof(float));
  inst->eq.process(input, output, nch, numFrames);
  if (tr_)
  {
    const float tgt = byp_ ? 0.0f : 1.0f, a = 1.0f - std::exp(-1.0f / (0.005f * 48000.0f));
    for (int32_t i = 0; i < numFrames; ++i)
    { inst->bypass_gain += a * (tgt - inst->bypass_gain); const float g = inst->bypass_gain;
      for (uint32_t c = 0; c < nch; ++c) output[c][i] = dry_[c][i] + g * (output[c][i] - dry_[c][i]); }
  }
}

} // namespace starcz_hook
