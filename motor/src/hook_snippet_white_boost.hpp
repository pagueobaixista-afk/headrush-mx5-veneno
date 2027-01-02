// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Autor: @JOHNSTARCZ (Starcz), 2026. Codigo 100% autoral RT ARMv7 NEON.
//   +0x26b u8 Bypass | +0x2b0 f32 SampleRate
//   +0x3b0 f32 Gain  | +0x3c4 f32 Treble | +0x3d8 f32 Bass | +0x3ec f32 Volume (normalizados 0..1; conferido ao vivo pelo Starcz 20/12)
// A/B instantaneo: /tmp/boo_original | kill-switch: NAM/nam_boo_off.txt
#pragma once

#include "starcz_boo_booster.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace starcz_hook {

static constexpr uintptr_t kMx5WhiteBoostTabela      = 0x17edbe0u;
static constexpr uint32_t  kMx5WhiteBoostOrigProcess = 0x309028u;
static constexpr uint32_t  kMx5WhiteBoostSlot        = 8u;

using BooEvilProcessFn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
static BooEvilProcessFn g_orig_white_boost_process = reinterpret_cast<BooEvilProcessFn>(kMx5WhiteBoostOrigProcess);

struct BooInstance { uint64_t uso = 0;
    void* owner = nullptr;
    starcz::StarczBooBooster dsp;
    bool initialized = false;
    float last_sr = 0.0f;
    float bypass_gain = 1.0f;
};

static BooInstance g_boo_pool[8];
static uint64_t g_boo_pool_seq = 0;
static volatile bool g_boo_use_legacy = false;
static std::atomic<uint32_t> g_boo_blocks{0};
static std::atomic<float> g_boo_dbg_gain{-1.0f};
static std::atomic<float> g_boo_dbg_treble{-1.0f};
static std::atomic<float> g_boo_dbg_bass{-1.0f};
static std::atomic<float> g_boo_dbg_vol{-1.0f};
static std::atomic<uint32_t> g_boo_dbg_byp{2u};

static BooInstance* get_boo_instance(void* this_) noexcept
{ // vaga propria por bloco; cheio = reaproveita a mais parada, sempre zerada e com rampa
  const uint64_t agora = ++g_boo_pool_seq;
  for (auto& s : g_boo_pool) if (s.owner == this_) { s.uso = agora; return &s; }
  BooInstance* v = &g_boo_pool[0];
  for (auto& s : g_boo_pool) { if (!s.owner) { v = &s; break; } if (s.uso < v->uso) v = &s; }
  v->owner = this_; v->uso = agora; v->initialized = false; v->bypass_gain = 0.0f;
  return v;
}

static inline float boo_f32(const void* b, size_t o) noexcept {
    float v = 0.0f;
    std::memcpy(&v, static_cast<const uint8_t*>(b) + o, 4);
    return v;
}

static inline uint8_t boo_u8(const void* b, size_t o) noexcept {
    return *(static_cast<const uint8_t*>(b) + o);
}

static void hook_white_boost_process(
    void* this_, uint32_t numIn, float** input,
    uint32_t numOut, float** output, int32_t numFrames,
    uint32_t* flags, void* ctx, uint32_t aux)
{
    if (g_boo_use_legacy || !this_ || !input || !output || numFrames <= 0) {
        g_orig_white_boost_process(this_, numIn, input, numOut, output, numFrames, flags, ctx, aux);
        return;
    }

    const uint32_t nch = std::min(std::min(numIn, numOut), 2u);
    if (nch == 0 || !input[0] || !output[0] || (nch == 2 && (!input[1] || !output[1]))) return;

    const uint32_t blk = g_boo_blocks.fetch_add(1u, std::memory_order_relaxed);
    (void)blk;

    BooInstance* s = get_boo_instance(this_);
    const float srr = boo_f32(this_, 0x2b0);
    const float sr = (srr >= 22050.0f && srr <= 192000.0f) ? srr : 48000.0f;

    const float p_gain   = std::clamp(boo_f32(this_, 0x3b0), 0.0f, 1.0f);
    const float p_treble = std::clamp(boo_f32(this_, 0x3c4), 0.0f, 1.0f);
    const float p_bass   = std::clamp(boo_f32(this_, 0x3d8), 0.0f, 1.0f);
    const float p_vol    = std::clamp(boo_f32(this_, 0x3ec), 0.0f, 1.0f);
    const bool byp       = boo_u8(this_, 0x26b) != 0;

    g_boo_dbg_gain.store(p_gain, std::memory_order_relaxed);
    g_boo_dbg_treble.store(p_treble, std::memory_order_relaxed);
    g_boo_dbg_bass.store(p_bass, std::memory_order_relaxed);
    g_boo_dbg_vol.store(p_vol, std::memory_order_relaxed);
    g_boo_dbg_byp.store(byp ? 1u : 0u, std::memory_order_relaxed);

    if (!s->initialized || std::fabs(sr - s->last_sr) > 1.0f) {
        s->dsp.prepare(sr);
        s->last_sr = sr;
        s->initialized = true;
    }

    starcz::BooBoosterParams bp;
    bp.gain   = p_gain;
    bp.treble = p_treble;
    bp.bass   = p_bass;
    bp.level  = p_vol;
    s->dsp.set_params(bp);

    if (byp && s->bypass_gain < 1e-4f) {
        for (uint32_t c = 0; c < nch; ++c) {
            if (output[c] != input[c]) {
                std::memcpy(output[c], input[c], static_cast<size_t>(numFrames) * 4);
            }
        }
        return;
    }

    float dry[2][256];
    const bool tr = (byp || s->bypass_gain < 0.9999f) && numFrames <= 256;
    if (tr) {
        for (uint32_t c = 0; c < nch; ++c) {
            std::memcpy(dry[c], input[c], static_cast<size_t>(numFrames) * 4);
        }
    }

    s->dsp.process(nch, input, nch, output, numFrames);

    if (tr) {
        const float tgt = byp ? 0.0f : 1.0f;
        const float a = 1.0f - std::exp(-1.0f / (0.005f * sr));
        for (int32_t i = 0; i < numFrames; ++i) {
            s->bypass_gain += a * (tgt - s->bypass_gain);
            const float g = s->bypass_gain;
            for (uint32_t c = 0; c < nch; ++c) {
                output[c][i] = dry[c][i] + g * (output[c][i] - dry[c][i]);
            }
        }
    }
}

} // namespace starcz_hook
