// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Enderecos verificados no Evil 2.7 da HeadRush MX5 (inmusic,hg04):
//   - Bypass                         : +0x26b (uint8_t)
//   - Flags A/B: /tmp/comp_original e NAM/nam_comp_off.txt

#pragma once

#include "starcz_comp.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace starcz_hook
{

static constexpr uintptr_t kMx5SideCompTabela      = 0x17e8448u;
static constexpr uint32_t  kMx5SideCompOrigProcess = 0x2ec888u;
static constexpr uint32_t  kMx5SideCompSlot        = 7u;

using EvilProcessFn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
static EvilProcessFn g_orig_side_comp_process = reinterpret_cast<EvilProcessFn>(kMx5SideCompOrigProcess);

struct CompInstance
{ uint64_t uso = 0;
  void* owner = nullptr;
  starcz::StarczComp comp;
  float bypass_gain = 1.0f;   // rampa liga/desliga
  bool initialized = false;
  int last_mode = 0;
};

static CompInstance g_comp_pool[8];
static uint64_t g_comp_pool_seq = 0;

static CompInstance* get_comp_instance(void* this_)
{ // vaga propria por bloco; cheio = reaproveita a mais parada, sempre zerada e com rampa
  const uint64_t agora = ++g_comp_pool_seq;
  for (auto& s : g_comp_pool) if (s.owner == this_) { s.uso = agora; return &s; }
  CompInstance* v = &g_comp_pool[0];
  for (auto& s : g_comp_pool) { if (!s.owner) { v = &s; break; } if (s.uso < v->uso) v = &s; }
  v->owner = this_; v->uso = agora; v->initialized = false; v->bypass_gain = 0.0f;
  return v;
}

static inline float comp_f32(const void* base, size_t off)
{
  float v = 0.0f;
  std::memcpy(&v, static_cast<const uint8_t*>(base) + off, sizeof(float));
  return v;
}

static inline uint8_t comp_u8(const void* base, size_t off)
{
  return *(static_cast<const uint8_t*>(base) + off);
}

static volatile bool g_comp_use_legacy = false;

// medidos ao vivo na MX5 20/12/2026 (Threshold dB, Attack/Release em SEGUNDOS, Ratio, Knee dB, Gain LINEAR)
static constexpr size_t kOffCompThresh  = 0x2f4;
static constexpr size_t kOffCompAttack  = 0x300;
static constexpr size_t kOffCompRelease = 0x30c;
static constexpr size_t kOffCompRatio   = 0x318;
static constexpr size_t kOffCompKnee    = 0x324;
static constexpr size_t kOffCompGain    = 0x330;

static inline float comp_ok(float v, float lo, float hi, float def)
{
  return (v >= lo && v <= hi) ? v : def;
}

static void hook_side_comp_process(
    void* this_, uint32_t numInChannels, float** input,
    uint32_t numOutChannels, float** output, int32_t numFrames,
    uint32_t* flags, void* ctx, uint32_t auxFlag)
{
  if (g_comp_use_legacy || !this_ || !input || !output || numFrames <= 0)
  {
    g_orig_side_comp_process(this_, numInChannels, input, numOutChannels, output, numFrames, flags, ctx, auxFlag);
    return;
  }

  const uint32_t nch = std::min(std::min(numInChannels, numOutChannels), 2u);
  if (nch == 0 || !input[0] || !output[0] || (nch == 2 && (!input[1] || !output[1]))) return;

  const bool byp_ = comp_u8(this_, 0x26b) != 0;   // desligado: so passa direto depois que a rampa chegou a zero
  if (byp_ && get_comp_instance(this_)->bypass_gain < 1e-4f)
  {
    for (uint32_t c = 0; c < nch; ++c)
      if (output[c] != input[c])
        std::memcpy(output[c], input[c], static_cast<size_t>(numFrames) * sizeof(float));
    return;
  }

  CompInstance* inst = get_comp_instance(this_);
  if (!inst->initialized)
  {
    inst->comp.init(48000.0f);
    inst->initialized = true;
  }

  const float gl = comp_ok(comp_f32(this_, kOffCompGain), 1.0e-3f, 1000.0f, 1.0f);
  inst->comp.p.thresh_db  = comp_ok(comp_f32(this_, kOffCompThresh), -60.0f, 0.0f, -30.0f);
  inst->comp.p.attack_ms  = 1000.0f * comp_ok(comp_f32(this_, kOffCompAttack), 1.0e-5f, 0.3f, 0.002f);
  inst->comp.p.release_ms = 1000.0f * comp_ok(comp_f32(this_, kOffCompRelease), 0.005f, 4.0f, 0.141f);
  inst->comp.p.ratio      = comp_ok(comp_f32(this_, kOffCompRatio), 1.0f, 100.0f, 4.0f);
  // Topologia + Knee por rig no Knee nativo (0..30 dB). 0..15 = VCA com o proprio valor (rigs ate a v13.4 continuam iguais);
  // acima de 15, quatro faixas de 3,75 dB: OPTO, FET, 3-BAND, PARALLEL, cada uma com Knee 0..12 dB.
  const float kv = comp_ok(comp_f32(this_, kOffCompKnee), 0.0f, 30.0f, 2.7f);
  const int comp_mode = kv <= 15.0f ? 0 : 1 + std::min(3, static_cast<int>((kv - 15.0f) / 3.75f));
  const float band0 = 15.0f + 3.75f * static_cast<float>(comp_mode - 1);
  inst->comp.p.mode       = comp_mode;
  inst->comp.p.knee_db    = std::clamp(comp_mode == 0 ? kv : (kv - band0 - 0.25f) * (12.0f / 3.25f), 0.0f, 12.0f);
  inst->comp.p.makeup_db  = 20.0f * std::log10(gl);
  inst->comp.p.mix        = 1.0f;

  // rampa de 5 ms entre o sinal direto e o processado (liga/desliga sem estalo)
  float dry_[2][256];
  const bool tr_ = (byp_ || inst->bypass_gain < 0.9999f) && numFrames <= 256;
  if (tr_) for (uint32_t c = 0; c < nch; ++c) std::memcpy(dry_[c], input[c], static_cast<size_t>(numFrames) * sizeof(float));
  inst->comp.process(input, output, nch, numFrames);
  if (tr_)
  {
    const float tgt = byp_ ? 0.0f : 1.0f, a = 1.0f - std::exp(-1.0f / (0.005f * 48000.0f));
    for (int32_t i = 0; i < numFrames; ++i)
    { inst->bypass_gain += a * (tgt - inst->bypass_gain); const float g = inst->bypass_gain;
      for (uint32_t c = 0; c < nch; ++c) output[c][i] = dry_[c][i] + g * (output[c][i] - dry_[c][i]); }
  }
}

} // namespace starcz_hook
