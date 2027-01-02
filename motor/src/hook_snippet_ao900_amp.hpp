// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// AO900 (Starcz) no bloco Amp: quando o modelo e o "11 EPB II Clean" (indice 46), o AMRAmps::process roda o
// motor AO900 R2 (ao900.hpp). Os outros 52 amps seguem originais.
//   +0x48c0 u8 bypass | +0x4918 i32 modo (1 = processa) | +0x493c i32 indice do modelo
//   +0x4950 GainA  +0x4954 GainB  +0x4958 Master  +0x4960 Presence  +0x4964 Resonance
//   +0x4968 u8 Bright  +0x4969 u8 Bottom  +0x496a u8 MidBoost
//   +0x496c Intensity  +0x4970 Level  +0x4974 Treble  +0x4978 Mid  +0x497c Bass  +0x4988 TremDepth  +0x4994 JCDistortion
// Mapa AO900: GainA=Gain, GainB=Drive, Presence=Mod, Resonance=Blend, Master=Level, TremDepth=Comp,
//   Bass/Mid/Treble=80/250/500 Hz, Level/Intensity/JCDistortion=1,5k/3k/5k, Bright=Bite, Bottom=Growl.
// O 8o argumento (ctx) e o inicio do bloco dentro dos buffers (o original soma ctx*4 aos ponteiros).
// A/B instantaneo: /tmp/ao900_original | kill-switch: NAM/nam_ao900_off.txt
#pragma once
#include "ao900.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace starcz_hook {

using AmpEvilProcessFn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
static AmpEvilProcessFn g_orig_amp_process = reinterpret_cast<AmpEvilProcessFn>(0x130dd8u);
static volatile bool g_ao900_use_legacy = false;
static constexpr int32_t kAo900Model = 46;   // "11 EPB II Clean"

struct Ao900Instance {
    void* owner = nullptr;
    ao900::Engine dsp;
    float gain = 0.0f;   // rampa de liga/desliga (5 ms)
    uint32_t idle = 0;
};
static Ao900Instance g_ao900_pool[4];
static std::atomic<uint32_t> g_ao900_blocks{0};
static std::atomic<int32_t> g_ao900_dbg_model{-1};

static inline float ao_f(const void* b, size_t o) noexcept { float v; std::memcpy(&v, static_cast<const uint8_t*>(b) + o, 4); return v; }
static inline int32_t ao_i(const void* b, size_t o) noexcept { int32_t v; std::memcpy(&v, static_cast<const uint8_t*>(b) + o, 4); return v; }
static inline uint8_t ao_u8(const void* b, size_t o) noexcept { return *(static_cast<const uint8_t*>(b) + o); }

static Ao900Instance* get_ao900_instance(void* this_) noexcept {
    for (auto& s : g_ao900_pool) if (s.owner == this_) return &s;
    for (auto& s : g_ao900_pool) if (!s.owner) { s.owner = this_; s.dsp.ready = false; s.gain = 0.0f; return &s; }
    // pool cheio: reaproveita a instancia parada ha mais tempo
    Ao900Instance* v = &g_ao900_pool[0];
    for (auto& s : g_ao900_pool) if (s.idle > v->idle) v = &s;
    v->owner = this_; v->dsp.ready = false; v->gain = 0.0f; return v;
}

static AmpEvilProcessFn orig_combo=nullptr;
}
#include "epb_render.hpp"
