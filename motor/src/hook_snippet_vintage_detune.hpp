// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Starcz Vintage (vintage.hpp, weights.hpp) no bloco Detune.
//   +0x26b u8 bypass | +0x2b0 f32 SR | +0x7cc Detune1 (norm) | +0x7d8 Detune2 (norm) | +0x7f0 Mix (norm)
//   +0x804 Delay1 (ms 1..300) | +0x810 Delay2 (ms 1..300) | +0x81c LowCut (Hz 20..500) | +0x830 HighCut (Hz, 500..20000 linear)
//   +0x844 Level (norm, passos de 1/66) | +0x858 Width (norm) | +0x86c u8 Voices (1 = Two)
// Mapa: DRIVE=Detune1, MASTER=Detune2, BLEND=Mix, LEVEL=Width, BASS=(LowCut-20)/480, LOW MIDS=(Delay2-1)/299,
//   HIGH MIDS=(HighCut-500)/19500, TREBLE=Level, DIST=Voices,
//   Delay1 (ms inteiro 1..81) - 1 = LowHz + 3*HighHz + 9*Attack + 27*Grunt (indices da tela: 0/1/2; Attack/Grunt 0=CUT 1=FLAT 2=BOOST).
// A/B instantaneo: /tmp/vintage_original | kill-switch: NAM/nam_vintage_off.txt
#pragma once
#include "vintage.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace starcz_hook {

using VinEvilProcessFn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
static VinEvilProcessFn g_orig_detune_process = reinterpret_cast<VinEvilProcessFn>(0x2b7be0u);
static volatile bool g_vintage_use_legacy = false;
static std::atomic<uint32_t> g_vintage_blocks{0};

struct VintageInstance {
    void* owner = nullptr;
    vintage::DSP dsp[2];
    vintage::Controls last;
    bool have = false;
    float gain = 0.0f;
    int aquece = 0;          // amostras que o pedal roda calado antes da rampa
    uint32_t idle = 0;
    bool dual = false; uint32_t eq = 0;   // canal 2 com estado proprio; blocos seguidos com L = R
};
static VintageInstance g_vintage_pool[4];

static inline float vin_f(const void* b, size_t o) noexcept { float v; std::memcpy(&v, static_cast<const uint8_t*>(b) + o, 4); return std::isfinite(v) ? v : 0.0f; }
static inline uint8_t vin_u8(const void* b, size_t o) noexcept { return *(static_cast<const uint8_t*>(b) + o); }
static inline float vin01(float v) noexcept { return std::clamp(v, 0.0f, 1.0f); }

static void vintage_reset(VintageInstance& s) noexcept {
    s.dsp[0] = vintage::DSP(); s.dsp[1] = vintage::DSP();
    s.have = false; s.dual = false; s.eq = 0; s.gain = 0.0f; s.aquece = 480;
}
static VintageInstance* get_vintage_instance(void* this_) noexcept {
    for (auto& s : g_vintage_pool) if (s.owner == this_) return &s;
    VintageInstance* v = nullptr;
    for (auto& s : g_vintage_pool) if (!s.owner) { v = &s; break; }
    if (!v) { v = &g_vintage_pool[0]; for (auto& s : g_vintage_pool) if (s.idle > v->idle) v = &s; }
    vintage_reset(*v); v->owner = this_; return v;
}

static vintage::Controls vintage_read(const void* t) noexcept {
    vintage::Controls c;
    c.knob[0] = vin01(vin_f(t, 0x7cc));
    c.knob[1] = vin01(vin_f(t, 0x7f0));
    c.knob[2] = vin01(vin_f(t, 0x858));
    c.knob[3] = vin01(vin_f(t, 0x7d8));
    c.knob[4] = vin01((vin_f(t, 0x81c) - 20.0f) / 480.0f);
    c.knob[5] = vin01((vin_f(t, 0x810) - 1.0f) / 299.0f);
    c.knob[6] = vin01((vin_f(t, 0x830) - 500.0f) / 19500.0f);
    c.knob[7] = vin01(vin_f(t, 0x844));
    const int code = std::clamp(static_cast<int>(std::lround(vin_f(t, 0x804) - 1.0f)), 0, 80);
    static const int tela2dsp[3] = {1, 0, 2};   // tela CUT/FLAT/BOOST -> DSP cut=1 neutral=0 boost=2
    c.lo = code % 3; c.hi = code / 3 % 3;
    c.attack = tela2dsp[code / 9 % 3]; c.grunt = tela2dsp[code / 27 % 3];
    c.dist = vin_u8(t, 0x86c) ? 1 : 0;
    return c;
}
static bool vintage_same(const vintage::Controls& a, const vintage::Controls& b) noexcept {
    for (int i = 0; i < 8; ++i) if (a.knob[i] != b.knob[i]) return false;
    return a.attack == b.attack && a.grunt == b.grunt && a.lo == b.lo && a.hi == b.hi && a.dist == b.dist;
}

static void hook_detune_process(void* this_, uint32_t numIn, float** input, uint32_t numOut, float** output,
                                int32_t numFrames, uint32_t* flags, void* ctx, uint32_t aux)
{
    if (g_vintage_use_legacy || !this_ || !input || !output || numFrames <= 0 || numFrames > 256) {
        g_orig_detune_process(this_, numIn, input, numOut, output, numFrames, flags, ctx, aux);
        return;
    }
    const uint32_t nch = std::min(std::min(numIn, numOut), 2u);
    if (nch == 0 || !input[0] || !output[0] || (nch == 2 && (!input[1] || !output[1]))) {
        g_orig_detune_process(this_, numIn, input, numOut, output, numFrames, flags, ctx, aux);
        return;
    }
    g_vintage_blocks.fetch_add(1u, std::memory_order_relaxed);
    for (auto& s : g_vintage_pool) if (s.owner) ++s.idle;
    VintageInstance* s = get_vintage_instance(this_);
    s->idle = 0;
    const bool byp = vin_u8(this_, 0x26b) != 0;
    if (byp && s->gain < 1e-4f) {
        if (s->have) vintage_reset(*s);
        for (uint32_t c = 0; c < nch; ++c) if (output[c] != input[c]) std::memmove(output[c], input[c], static_cast<size_t>(numFrames) * 4);
        return;
    }
    // L = R: um canal so. Na primeira diferenca o canal 2 herda o estado do 1.
    // Volta a um canal so depois de 0,5 s de L = R (os dois estados ja sao iguais), sem salto no canal 2.
    s->eq = nch == 2 && std::memcmp(input[0], input[1], static_cast<size_t>(numFrames) * 4) == 0 ? s->eq + 1 : 0;
    const bool mono = s->eq > 0 && (!s->dual || s->eq * static_cast<uint32_t>(numFrames) > 24000u);
    if (!mono && nch == 2 && !s->dual) { s->dsp[1] = s->dsp[0]; s->dual = true; }
    if (mono) s->dual = false;
    const uint32_t npr = mono ? 1u : nch;
    const vintage::Controls cur = vintage_read(this_);
    if (!s->have || !vintage_same(cur, s->last)) {
        for (uint32_t c = 0; c < npr; ++c) s->dsp[c].set(cur);
        s->last = cur; s->have = true;
    }
    const float tgt = byp ? 0.0f : 1.0f;
    for (uint32_t c = 0; c < npr; ++c) {
        float* in = input[c]; float* out = output[c];
        float g = s->gain; int aq = s->aquece;
        for (int32_t i = 0; i < numFrames; ++i) {
            const float x = in[i];
            const float y = s->dsp[c].tick(x);
            if (aq > 0 && !byp) --aq;
            else g += std::clamp(tgt - g, -1.0f / 480.0f, 1.0f / 480.0f);
            out[i] = x + g * (y - x);
        }
        if (c + 1 == npr) { s->gain = g; s->aquece = aq; }
    }
    if (mono && output[1] != output[0]) std::memcpy(output[1], output[0], static_cast<size_t>(numFrames) * 4);
}

} // namespace starcz_hook
