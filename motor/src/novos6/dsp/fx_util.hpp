// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

// Peças comuns dos pedais de modulação e oitava.
namespace mx5::fxu {

constexpr float    kPi     = 3.14159265358979323846f;
constexpr float    kDenorm = 1.0e-20f;
constexpr uint32_t kChunk  = 8; // LFO, envelope e botões são refeitos a cada 8 amostras e interpolados

// Pelos bits, e não com std::isfinite: a VENENO compila com -ffast-math, que apaga o isfinite
inline bool  finite(float x) noexcept { uint32_t u; std::memcpy(&u, &x, 4); return (u & 0x7F800000u) != 0x7F800000u; }
inline float sanitize(float x) noexcept { return finite(x) ? x : 0.0f; }
inline float db_gain(float db) noexcept { return std::pow(10.0f, db * 0.05f); }

// tanh aproximado: suave, limitado a +-1 e bem mais leve que std::tanh
inline float ftanh(float x) noexcept {
    x = std::clamp(x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float soft_ceiling(float x) noexcept {
    constexpr float kKnee = 0.82f, kCeil = 0.944f; // -0,5 dBFS
    const float ax = std::fabs(x);
    if (ax <= kKnee) return x;
    const float c = kKnee + (kCeil - kKnee) * std::tanh((ax - kKnee) / (kCeil - kKnee));
    return x >= 0.0f ? c : -c;
}

// Valor de botão: anda ~5 ms até o destino e em linha reta dentro de cada trecho (sem degrau)
struct Smooth {
    float tgt = 0.0f, cur = 0.0f, inc = 0.0f;
    void set(float v) noexcept { tgt = v; }
    void snap() noexcept { cur = tgt; inc = 0.0f; }
    void begin(uint32_t len) noexcept { inc = (tgt - cur) * 0.033f / static_cast<float>(len); }
    float next() noexcept { cur += inc; return cur; }
    float step(uint32_t len) noexcept { begin(len); cur += inc * static_cast<float>(len); return cur; }
};

// Troca de modo sem estalo: som do pedal desce até o som limpo (5 ms), troca com o estado limpo e volta
struct ModeFader {
    int   cur = 0, want = 0;
    float g = 1.0f, inc = 0.0f;
    uint32_t hold = 0; // amostras em som limpo antes de entrar (linha de atraso enchendo)
    void snap(uint32_t wait = 0) noexcept { cur = want; hold = wait; g = wait ? 0.0f : 1.0f; inc = 0.0f; }
    // true = o modo acabou de mudar: limpar o estado
    bool begin(uint32_t len) noexcept {
        bool changed = false;
        if (cur != want && g <= 0.0f) { cur = want; changed = true; }
        if (hold > 0) { hold -= std::min(hold, len); inc = 0.0f; end_ = g; return changed; }
        const float end = std::clamp(g + (cur != want ? -1.0f : 1.0f) * static_cast<float>(len) / 240.0f, 0.0f, 1.0f);
        inc = (end - g) / static_cast<float>(len);
        end_ = end;
        return changed;
    }
    float next() noexcept { g += inc; return g; }
    void  finish() noexcept { g = end_; }
private:
    float end_ = 1.0f;
};

} // namespace mx5::fxu
