// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Bass EQ -> Starcz Bass EQ (1 banda). Substitui o Tilt EQ do Starcz (mesmos nomes de simbolo,
// para o instalador v11.9b continuar igual). Campos medidos ao vivo na MX5 20/12/2026:
//   +0x26b u8 Bypass | +0x2b0 SampleRate | +0x358 u8 Q (0 Shallow, 1 Deep) | +0x35c Frequency normalizado (tela 1..10)
//   +0x370 Level normalizado (tela -20..+6 dB). Legacy: /tmp/tilt_original; kill-switch NAM/nam_tilt_off.txt.
#pragma once
#include "starcz_bass1.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace starcz_hook
{
static constexpr uintptr_t kMx5BassEqTabela      = 0x17e3614u;
static constexpr uint32_t  kMx5BassEqOrigProcess = 0x2c7f38u;
static constexpr uint32_t  kMx5BassEqSlot        = 8u;
using EvilProcessFn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
static EvilProcessFn g_orig_bass_eq_process = reinterpret_cast<EvilProcessFn>(kMx5BassEqOrigProcess);
struct Bass1Instance { uint64_t uso = 0; void* owner = nullptr; starcz::StarczBass1 eq; bool initialized = false; float last_sr = 0.0f; float bypass_gain = 1.0f; };
static Bass1Instance g_bass1_pool[8];
static uint64_t g_bass1_pool_seq = 0;
static Bass1Instance* get_bass1_instance(void* this_)
{ // vaga propria por bloco; cheio = reaproveita a mais parada, sempre zerada e com rampa
  const uint64_t agora = ++g_bass1_pool_seq;
  for (auto& s : g_bass1_pool) if (s.owner == this_) { s.uso = agora; return &s; }
  Bass1Instance* v = &g_bass1_pool[0];
  for (auto& s : g_bass1_pool) { if (!s.owner) { v = &s; break; } if (s.uso < v->uso) v = &s; }
  v->owner = this_; v->uso = agora; v->initialized = false; v->bypass_gain = 0.0f;
  return v;
}
static inline float b1_f32(const void* b, size_t o) { float v = 0.0f; std::memcpy(&v, static_cast<const uint8_t*>(b) + o, 4); return v; }
static inline uint8_t b1_u8(const void* b, size_t o) { return *(static_cast<const uint8_t*>(b) + o); }
static volatile bool g_simple_use_legacy = false;
static void hook_bass_eq_process(void* this_, uint32_t numIn, float** input, uint32_t numOut, float** output, int32_t numFrames, uint32_t* flags, void* ctx, uint32_t aux)
{
  if (g_simple_use_legacy || !this_ || !input || !output || numFrames <= 0)
  { g_orig_bass_eq_process(this_, numIn, input, numOut, output, numFrames, flags, ctx, aux); return; }
  const uint32_t nch = std::min(std::min(numIn, numOut), 2u);
  if (nch == 0 || !input[0] || !output[0] || (nch == 2 && (!input[1] || !output[1]))) return;
  Bass1Instance* s = get_bass1_instance(this_);
  const float srr = b1_f32(this_, 0x2b0);
  const float sr = (srr >= 22050.0f && srr <= 192000.0f) ? srr : 48000.0f;
  const float ln = std::clamp(b1_f32(this_, 0x370), 0.0f, 1.0f);
  const float fn = std::clamp(b1_f32(this_, 0x35c), 0.0f, 1.0f);
  s->eq.p.gain_db = -20.0f + 26.0f * ln;                       // igual ao texto da tela
  s->eq.p.freq_hz = 40.0f * std::pow(125.0f, fn);              // 1..10 -> 40 Hz..5 kHz
  s->eq.p.deep = b1_u8(this_, 0x358) != 0;
  if (!s->initialized || std::fabs(sr - s->last_sr) > 1.0f) { s->eq.init(sr); s->last_sr = sr; s->initialized = true; }
  const bool byp = b1_u8(this_, 0x26b) != 0;
  if (byp && s->bypass_gain < 1e-4f)
  { for (uint32_t c = 0; c < nch; ++c) if (output[c] != input[c]) std::memcpy(output[c], input[c], static_cast<size_t>(numFrames) * 4); return; }
  float dry[2][256];
  const bool tr = (byp || s->bypass_gain < 0.9999f) && numFrames <= 256;
  if (tr) for (uint32_t c = 0; c < nch; ++c) std::memcpy(dry[c], input[c], static_cast<size_t>(numFrames) * 4);
  s->eq.process(input, output, nch, numFrames);
  if (tr)
  {
    const float tgt = byp ? 0.0f : 1.0f, a = 1.0f - std::exp(-1.0f / (0.005f * sr));
    for (int32_t i = 0; i < numFrames; ++i)
    { s->bypass_gain += a * (tgt - s->bypass_gain); const float g = s->bypass_gain;
      for (uint32_t c = 0; c < nch; ++c) output[c][i] = dry[c][i] + g * (output[c][i] - dry[c][i]); }
  }
}
} // namespace starcz_hook
