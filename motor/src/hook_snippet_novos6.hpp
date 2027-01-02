// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// 6 pedais Starcz em blocos de fabrica. Offsets lidos no Evil 2.7 da Gigboard emulado (23/12/2026): montagem_gig_v13/testes/emulador.
//   +0x26b u8 bypass. Cada botao vem do campo-alvo do parametro nativo, desfeito para 0..1.
//   Ten Freq EQ -> Apex Drive | AIR Filter -> Heavy Dist | Shimmer -> Chorus Pro | Multi Chorus -> Sub Octaver
//   Reso Delay -> Analog Mod | Dyn Delay -> Funk Filter.   Kill-switch: NAM/nam_<pedal>_off.txt
#pragma once
#include "dsp/starcz_modern_drives.hpp"
#include "dsp/starcz_chorus_pro.hpp"
#include "dsp/starcz_sub_octaver.hpp"
#include "dsp/starcz_analog_mod.hpp"
#include "dsp/starcz_funk_filter.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace starcz_novos6 {

using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);

static inline float f32(const void* b, size_t o) noexcept { float v; std::memcpy(&v, static_cast<const uint8_t*>(b) + o, 4); return mx5::fxu::sanitize(v); }
static inline int   u8(const void* b, size_t o) noexcept { return *(static_cast<const uint8_t*>(b) + o); }
static inline float c01(float v) noexcept { return std::clamp(v, 0.0f, 1.0f); }
static inline float lin(float v, float a, float b) noexcept { return c01((v - a) / (b - a)); }
static inline float lg(float v, float a, float b) noexcept { return c01(std::log(std::max(v, a) / a) / std::log(b / a)); }
static inline float db(float amp, float a, float b) noexcept { return lin(20.0f * std::log10(std::max(amp, 1.0e-6f)), a, b); }
static inline float qd24(float v) noexcept { return c01(std::sqrt(std::max(v, 0.0f) / 24.0f)); }
static inline float pos(int i, int n) noexcept { return (static_cast<float>(std::clamp(i, 0, n - 1)) + 0.5f) / static_cast<float>(n); }

struct CoreDrive { // Ten Freq EQ: +-12 dB em ganho linear
    using DSP = mx5::StarczApexDrive; static constexpr int N = 8;
    static void ler(const void* t, float* k) noexcept { for (int i = 0; i < N; ++i) k[i] = db(f32(t, 0x6dc + 0x14 * i), -12.0f, 12.0f); }
};
struct Heavy { // AIR Filter
    using DSP = mx5::StarczHeavyDist; static constexpr int N = 8;
    static void ler(const void* t, float* k) noexcept {
        k[0] = c01(f32(t, 0x38c)); k[1] = c01(f32(t, 0x3d4)); k[2] = lg(f32(t, 0x364), 20.0f, 20000.0f); k[3] = c01(f32(t, 0x378));
        k[4] = c01(f32(t, 0x3c0)); k[5] = db(f32(t, 0x3a0), -36.0f, 0.0f); k[6] = lg(f32(t, 0x3b4), 0.1f, 10.0f); k[7] = pos(u8(t, 0x3e8), 3);
    }
};
struct Chorus { // Shimmer (o volume fica em 0 dB: o bloco so tem 6 botoes continuos)
    using DSP = mx5::StarczChorusPro; static constexpr int N = 8;
    static void ler(const void* t, float* k) noexcept {
        k[0] = pos(u8(t, 0x820), 4); k[1] = lin(f32(t, 0x830), 0.4f, 1.0f); k[2] = c01(f32(t, 0x850)); k[3] = lin(f32(t, 0x878), 500.0f, 2000.0f);
        k[4] = lin(f32(t, 0x824), 0.0f, 4000.0f); k[5] = c01(f32(t, 0x864)); k[6] = c01(f32(t, 0x83c)); k[7] = 0.5f;
    }
};
struct SubOct { // Multi Chorus
    using DSP = mx5::StarczSubOctaver; static constexpr int N = 8;
    static void ler(const void* t, float* k) noexcept {
        static const float kCut[3] = {0.0f, 0.2f, 0.87f}; // 26, 34 e 60 Hz
        k[0] = pos(u8(t, 0x3c4), 2); k[1] = c01(f32(t, 0x370)); k[2] = qd24(f32(t, 0x35c)); k[3] = qd24(f32(t, 0x384));
        k[4] = lin(f32(t, 0x39c), 20.0f, 1000.0f); k[5] = c01(f32(t, 0x3b0)); k[6] = kCut[std::clamp(u8(t, 0x398), 0, 2)]; k[7] = lg(f32(t, 0x350), 0.1f, 10.0f);
    }
};
struct Analog { // Reso Delay (volume em 0 dB, como no Chorus Pro)
    using DSP = mx5::StarczAnalogMod; static constexpr int N = 8;
    static void ler(const void* t, float* k) noexcept {
        k[0] = pos(u8(t, 0x378), 4); k[1] = c01(1.0f - f32(t, 0x2f8)); k[2] = c01(f32(t, 0x340)); k[3] = c01(f32(t, 0x364));
        k[4] = c01(f32(t, 0x34c)); k[5] = lin(f32(t, 0x310), 5.0f, 2000.0f); k[6] = c01(f32(t, 0x358)); k[7] = 0.5f;
    }
};
struct Funk { // Dyn Delay
    using DSP = mx5::StarczFunkFilter; static constexpr int N = 9;
    static void ler(const void* t, float* k) noexcept {
        k[0] = lin(f32(t, 0x3c0), -1.0f, 1.0f); k[1] = c01(f32(t, 0x378)); k[2] = c01(f32(t, 0x384)); k[3] = lin(f32(t, 0x39c), 20.0f, 1000.0f);
        k[4] = lin(f32(t, 0x3a8), 1000.0f, 20000.0f); k[5] = c01(f32(t, 0x3cc)); k[6] = lin(f32(t, 0x3b4), -1.0f, 1.0f); k[7] = c01(f32(t, 0x3d8)); k[8] = c01(f32(t, 0x390));
    }
};

template <class P> struct Bloco {
    struct Inst { typename P::DSP dsp{}; void* dono = nullptr; float k[P::N]{}; float g = 0.0f; uint32_t parado = 0; bool vivo = false; };
    static constexpr int kInst = 4;
    static inline Inst* pool = nullptr; // criado no install(), fora do audio
    static inline Fn orig = nullptr;
    static inline volatile bool legacy = false;

    static void prepara() { if (pool) return; Inst* p = new Inst[kInst]; for (int i = 0; i < kInst; ++i) p[i].dsp.prepare(48000u, 64u); pool = p; }

    static Inst* pega(void* t) noexcept {
        Inst* v = nullptr;
        for (int i = 0; i < kInst; ++i) { ++pool[i].parado; if (pool[i].dono == t) v = &pool[i]; }
        if (!v) {
            for (int i = 0; i < kInst && !v; ++i) if (!pool[i].dono) v = &pool[i];
            if (!v) { v = pool; for (int i = 1; i < kInst; ++i) if (pool[i].parado > v->parado) v = &pool[i]; }
            v->dono = t; v->vivo = false; v->g = 0.0f;
        }
        v->parado = 0;
        return v;
    }

    static void process(void* t, uint32_t numIn, float** in, uint32_t numOut, float** out, int32_t n, uint32_t* flags, void* ctx, uint32_t aux) {
        if (legacy || !pool || !t || !in || !out || n <= 0 || n > 256 || !numIn || !numOut || !in[0] || !out[0] || (numIn > 1 && !in[1]) || (numOut > 1 && !out[1])) {
            if (orig) orig(t, numIn, in, numOut, out, n, flags, ctx, aux);
            return;
        }
        const size_t by = static_cast<size_t>(n) * sizeof(float);
        float dl[256], dr[256], l[256], r[256];
        std::memcpy(dl, in[0], by); std::memcpy(dr, numIn > 1 ? in[1] : in[0], by);
        Inst& s = *pega(t);
        const bool byp = u8(t, 0x26b) != 0;
        if (byp && s.g <= 0.0f) {
            s.vivo = false;
            std::memcpy(out[0], dl, by); if (numOut > 1) std::memcpy(out[1], dr, by);
            return;
        }
        float k[P::N]; P::ler(t, k);
        for (int i = 0; i < P::N; ++i) if (!s.vivo || k[i] != s.k[i]) { s.dsp.set_param(static_cast<uint8_t>(i), k[i]); s.k[i] = k[i]; }
        if (!s.vivo) { s.dsp.reset(); s.vivo = true; }
        std::memcpy(l, dl, by); std::memcpy(r, dr, by);
        s.dsp.process(l, r, static_cast<uint32_t>(n));
        const float passo = (byp ? -1.0f : 1.0f) / 240.0f;
        float g = s.g;
        for (int32_t i = 0; i < n; ++i) {
            g = c01(g + passo);
            out[0][i] = dl[i] + g * (l[i] - dl[i]);
            if (numOut > 1) out[1][i] = dr[i] + g * (r[i] - dr[i]);
        }
        s.g = g;
    }
};

static void prepara_todos() {
    Bloco<CoreDrive>::prepara(); Bloco<Heavy>::prepara(); Bloco<Chorus>::prepara();
    Bloco<SubOct>::prepara(); Bloco<Analog>::prepara(); Bloco<Funk>::prepara();
}

} // namespace starcz_novos6
