// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

// CHORUS PRO: quatro chorus estéreo num pedal só.
//   0 MODE   Anos 70 / Estúdio / Tri 80 / Baixo
//   1 RATE   0,1..6 Hz
//   2 DEPTH  0..100 % (a desafinação máxima é limitada: rápido não enjoa)
//   3 TONE   1,5..14 kHz no som do chorus
//   4 GRAVE  40..400 Hz: abaixo daqui o som passa intacto, no centro
//   5 WIDTH  abertura estéreo
//   6 MIX
//   7 LEVEL  -6..+6 dB

#pragma once

#include "dsp/effect_base.hpp"
#include "dsp/fx_util.hpp"
#include <array>

namespace mx5 {

class StarczChorusPro final : public IEffect {
public:
    const char*  name() const noexcept override { return "CHOR PRO"; }
    SlotCategory category() const noexcept override { return SlotCategory::Mod; }

    void prepare(uint32_t sr, uint32_t) noexcept override {
        sr_ = (sr >= 22050u && sr <= 192000u) ? static_cast<float>(sr) : 48000.0f;
        static constexpr float kDef[8] = {0.125f, 0.40f, 0.55f, 0.65f, 0.40f, 0.85f, 0.5f, 0.5f};
        for (uint8_t i = 0; i < 8; ++i) set_param(i, kDef[i]);
        reset();
    }

    void reset() noexcept override {
        phase_ = 0.0f;
        fader_.snap(static_cast<uint32_t>(0.015f * sr_)); // só entra com a linha de atraso cheia
        for (auto& b : buf_) b.fill(0.0f);
        for (auto* s : {&rate_, &depth_, &tone_, &hp_, &width_, &mix_, &level_}) s->snap();
        hp_z_.fill(0.0f);
        lp_z_.fill(0.0f);
        primed_ = false;
    }

    void set_param(uint8_t i, float v) noexcept override {
        v = std::clamp(fxu::sanitize(v), 0.0f, 1.0f);
        switch (i) {
            case 0: fader_.want = std::min(3, static_cast<int>(v * 4.0f)); break;
            case 1: rate_.set(0.10f * std::pow(60.0f, v)); break;
            case 2: depth_.set(v); break;
            case 3: tone_.set(1.0f - std::exp(-2.0f * fxu::kPi * 1500.0f * std::pow(9.33f, v) / sr_)); break;
            case 4: { const float g = std::tan(fxu::kPi * (40.0f + 360.0f * v * v) / sr_); hp_.set(g / (1.0f + g)); break; }
            case 5: width_.set(v); break;
            case 6: mix_.set(v); break;
            case 7: level_.set(fxu::db_gain((v - 0.5f) * 12.0f)); break;
            default: break;
        }
    }

    void process(float* left, float* right, uint32_t n) noexcept override {
        if (!left || !right) return;
        for (uint32_t pos = 0; pos < n; pos += fxu::kChunk) {
            const uint32_t len = std::min(fxu::kChunk, n - pos);
            if (fader_.begin(len)) { primed_ = false; lp_z_.fill(0.0f); } // a linha é a mesma em todos os modos
            const int   mode = fader_.cur;
            const float rate = rate_.step(len) * (mode == 1 ? 0.5f : 1.0f);
            const float tone = std::min(tone_.step(len), mode == 0 ? 0.6f : 1.0f), hp = hp_.step(len);
            phase_ += rate * static_cast<float>(len) / sr_;
            if (phase_ >= 1.0f) phase_ -= 1.0f;
            float to[3], inc[3];
            targets(mode, rate, depth_.step(len), to);
            for (size_t k = 0; k < 3; ++k) {
                if (!primed_) d_[k] = to[k];
                inc[k] = (to[k] - d_[k]) / static_cast<float>(len);
            }
            primed_ = true;
            width_.begin(len); mix_.begin(len); level_.begin(len);

            for (uint32_t i = 0; i < len; ++i) {
                const float width = width_.next(), mix = mix_.next(), level = level_.next(), fade = fader_.next();
                const float in[2] = {fxu::sanitize(left[pos + i]), fxu::sanitize(right[pos + i])};
                float low[2], hi[2];
                for (size_t c = 0; c < 2; ++c) {
                    const float t = (in[c] - hp_z_[c]) * hp;
                    low[c] = hp_z_[c] + t;
                    hp_z_[c] = low[c] + t + fxu::kDenorm;
                    hi[c] = in[c] - low[c];
                    buf_[c][wr_] = hi[c];
                }
                for (size_t k = 0; k < 3; ++k) d_[k] += inc[k];
                const float a = read(buf_[0], d_[0]), b = read(buf_[1], d_[1]);
                float wl = a, wr = b;
                if (mode == 1) { // cada lado recebe um pouco do outro invertido: abre sem balançar
                    wl = 0.90f * a - 0.44f * b;
                    wr = 0.90f * b - 0.44f * a;
                } else if (mode == 2) {
                    const float m = read(buf_[0], d_[2]) * 0.5f + read(buf_[1], d_[2]) * 0.5f;
                    wl = 0.75f * a + 0.50f * m;
                    wr = 0.75f * b + 0.50f * m;
                }
                lp_z_[0] += tone * (wl - lp_z_[0]) + fxu::kDenorm;
                lp_z_[1] += tone * (wr - lp_z_[1]) + fxu::kDenorm;
                const float mid = 0.5f * (lp_z_[0] + lp_z_[1]), side = 0.5f * (lp_z_[0] - lp_z_[1]) * width;
                const float mk = 1.0f + kMakeup[mode] * 4.0f * mix * (1.0f - mix); // o meio do MIX cancela frequências
                const float ol = (low[0] + (hi[0] * (1.0f - mix) + (mid + side) * mix) * mk) * level;
                const float orr = (low[1] + (hi[1] * (1.0f - mix) + (mid - side) * mix) * mk) * level;
                left[pos + i]  = fxu::sanitize(in[0] + (ol - in[0]) * fade);
                right[pos + i] = fxu::sanitize(in[1] + (orr - in[1]) * fade);
                wr_ = (wr_ + 1u) & kMask;
            }
            fader_.finish();
        }
    }

private:
    static constexpr uint32_t kSize = 1024u, kMask = kSize - 1u;
    static constexpr float kMakeup[4] = {0.40f, 0.40f, 0.40f, 0.40f};

    void targets(int mode, float rate, float depth, float (&to)[3]) const noexcept {
        static constexpr float kBase[4] = {7.2f, 5.4f, 8.5f, 6.0f}, kMod[4] = {3.2f, 1.6f, 3.8f, 2.4f};
        // limite de ~30 cents: atraso x velocidade
        const float ms = std::min(kMod[mode], 0.0175f / (2.0f * fxu::kPi * rate) * 1000.0f) * depth;
        const auto lfo = [&](float off) { float p = phase_ + off; if (p >= 1.0f) p -= 1.0f; return std::sin(2.0f * fxu::kPi * p); };
        const float off1 = mode == 1 ? 0.5f : (mode == 2 ? 0.3333f : 0.25f);
        const float k = sr_ * 0.001f;
        to[0] = (kBase[mode] + ms * lfo(0.0f)) * k;
        to[1] = (kBase[mode] * (mode == 2 ? 0.92f : 1.0f) + ms * lfo(off1)) * k;
        to[2] = mode == 2 ? (kBase[2] * 1.12f + ms * lfo(0.6667f)) * k : to[0];
    }

    float read(const std::array<float, kSize>& b, float d) const noexcept {
        d = std::clamp(d, 2.0f, static_cast<float>(kSize - 4u));
        const uint32_t di = static_cast<uint32_t>(d);
        const float f = d - static_cast<float>(di);
        const uint32_t i0 = wr_ - di;
        const float y0 = b[(i0 + 1u) & kMask], y1 = b[i0 & kMask], y2 = b[(i0 - 1u) & kMask], y3 = b[(i0 - 2u) & kMask];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    float sr_ = 48000.0f, phase_ = 0.0f;
    uint32_t wr_ = 0u;
    bool primed_ = false;
    fxu::ModeFader fader_{};
    fxu::Smooth rate_{}, depth_{}, tone_{}, hp_{}, width_{}, mix_{}, level_{};
    std::array<float, 3> d_{};
    std::array<float, 2> hp_z_{}, lp_z_{};
    std::array<std::array<float, kSize>, 2> buf_{};
};

} // namespace mx5
