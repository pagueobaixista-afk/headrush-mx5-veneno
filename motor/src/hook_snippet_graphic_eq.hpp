// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Enderecos verificados no Evil 2.7 da HeadRush MX5 (inmusic,hg04):
//       +0x26b (uint8_t) : Bypass
//       +0x4e8 (float)   : LoGain    -> 80 Hz   (-13.75..+13.25 dB)
//       +0x4fc (float)   : LoMidGain -> 240 Hz  (±13.25 dB)
//       +0x510 (float)   : MidGain   -> 750 Hz  (±13.25 dB)
//       +0x524 (float)   : HiMidGain -> 2200 Hz (-9.625..+9.5 dB)
//       +0x538 (float)   : HiGain    -> 6600 Hz (-9.625..+9.5 dB)
//       +0x54c (float)   : Gain      -> Master  (-15..+15 dB)
//   - Flags A/B: /tmp/caliq_original e NAM/nam_caliq_off.txt

#pragma once

#include "starcz_caliq.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace starcz_hook
{

static constexpr uintptr_t kMx5GraphicEqTabela      = 0x17e3b08u;
static constexpr uint32_t  kMx5GraphicEqOrigProcess = 0x2c50e8u;
static constexpr uint32_t  kMx5GraphicEqSlot        = 8u;

using EvilProcessFn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
static EvilProcessFn g_orig_graphic_eq_process = reinterpret_cast<EvilProcessFn>(kMx5GraphicEqOrigProcess);

struct CaliQInstance
{ uint64_t uso = 0;
  void* owner = nullptr;
  starcz::StarczCaliQ eq;
  float bypass_gain = 1.0f;   // rampa liga/desliga
  bool initialized = false;
};

static CaliQInstance g_caliq_pool[8];
static uint64_t g_caliq_pool_seq = 0;

static CaliQInstance* get_caliq_instance(void* this_)
{ // vaga propria por bloco; cheio = reaproveita a mais parada, sempre zerada e com rampa
  const uint64_t agora = ++g_caliq_pool_seq;
  for (auto& s : g_caliq_pool) if (s.owner == this_) { s.uso = agora; return &s; }
  CaliQInstance* v = &g_caliq_pool[0];
  for (auto& s : g_caliq_pool) { if (!s.owner) { v = &s; break; } if (s.uso < v->uso) v = &s; }
  v->owner = this_; v->uso = agora; v->initialized = false; v->bypass_gain = 0.0f;
  return v;
}

static inline float cq_f32(const void* base, size_t off)
{
  float v = 0.0f;
  std::memcpy(&v, static_cast<const uint8_t*>(base) + off, sizeof(float));
  return v;
}

static inline uint8_t cq_u8(const void* base, size_t off)
{
  return *(static_cast<const uint8_t*>(base) + off);
}

static volatile bool g_caliq_use_legacy = false;

// linear -> dB com guarda (valor invalido = 0 dB)
static inline float starcz_lin_db(float v)
{
  if (!(v > 1.0e-6f) || !(v < 1.0e6f)) return 0.0f;
  return 20.0f * std::log10(v);
}

static void hook_graphic_eq_process(
    void* this_, uint32_t numInChannels, float** input,
    uint32_t numOutChannels, float** output, int32_t numFrames,
    uint32_t* flags, void* ctx, uint32_t auxFlag)
{
  if (g_caliq_use_legacy || !this_ || !input || !output || numFrames <= 0)
  {
    g_orig_graphic_eq_process(this_, numInChannels, input, numOutChannels, output, numFrames, flags, ctx, auxFlag);
    return;
  }

  const uint32_t nch = std::min(std::min(numInChannels, numOutChannels), 2u);
  if (nch == 0 || !input[0] || !output[0] || (nch == 2 && (!input[1] || !output[1]))) return;

  const bool byp_ = cq_u8(this_, 0x26b) != 0;   // desligado: so passa direto depois que a rampa chegou a zero
  if (byp_ && get_caliq_instance(this_)->bypass_gain < 1e-4f)
  {
    for (uint32_t c = 0; c < nch; ++c)
      if (output[c] != input[c])
        std::memcpy(output[c], input[c], static_cast<size_t>(numFrames) * sizeof(float));
    return;
  }

  CaliQInstance* inst = get_caliq_instance(this_);
  if (!inst->initialized)
  {
    inst->eq.init(48000.0f);
    inst->initialized = true;
  }

  // o Evil guarda ganho LINEAR (0 dB = 1.0), medido ao vivo 20/12/2026
  inst->eq.p.use_db = true;
  for (int k = 0; k < 5; ++k)
    inst->eq.p.band_db[k] = starcz_lin_db(cq_f32(this_, 0x4e8u + 0x14u * static_cast<uint32_t>(k)));
  inst->eq.p.master_db = starcz_lin_db(cq_f32(this_, 0x54cu));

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
