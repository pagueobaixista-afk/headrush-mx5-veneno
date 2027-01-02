// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

// ANALOG MOD: phaser de 4 estágios, vibe, flanger e tremolo num pedal só.
//   0 MODE     Phaser / Vibe / Flanger / Tremolo
//   1 RATE     0,1..8 Hz
//   2 DEPTH    0..100 %
//   3 FEEDBACK 0..90 % (no Tremolo: 0 = volume, 100 % = harmônico, graves e agudos alternados)
//   4 STEREO   defasagem entre L e R
//   5 GRAVE    20..350 Hz: abaixo daqui o som passa intacto, em todos os modos
//   6 MIX      50 % = vale mais fundo
//   7 LEVEL    -6..+6 dB

#pragma once

#include "dsp/effect_base.hpp"
#include "dsp/fx_util.hpp"
#include <array>

namespace mx5 {

class StarczAnalogMod final : public IEffect {
public:
    const char*  name() const noexcept override { return "ANLG MOD"; }
    SlotCategory category() const noexcept override { return SlotCategory::Mod; }

    void prepare(uint32_t sr, uint32_t) noexcept override {
        sr_ = (sr >= 22050u && sr <= 192000u) ? static_cast<float>(sr) : 48000.0f;
        split_a_ = 1.0f - std::exp(-2.0f * fxu::kPi * 450.0f / sr_);
        static constexpr float kDef[8] = {0.125f, 0.35f, 0.65f, 0.35f, 0.65f, 0.15f, 0.5f, 0.5f};
        for (uint8_t i = 0; i < 8; ++i) set_param(i, kDef[i]);
        reset();
    }

    void reset() noexcept override {
        phase_ = 0.0f;
        fader_.snap(static_cast<uint32_t>(0.011f * sr_)); // o flanger só entra com a linha de atraso cheia
        for (auto& b : buf_) b.fill(0.0f);
        for (auto* s : {&rate_, &depth_, &fb_, &stereo_, &hp_, &mix_, &level_}) s->snap();
        hp_z_.fill(0.0f);
        clear_state();
    }

    void set_param(uint8_t i, float v) noexcept override {
        v = std::clamp(fxu::sanitize(v), 0.0f, 1.0f);
        switch (i) {
            case 0: fader_.want = std::min(3, static_cast<int>(v * 4.0f)); break;
            case 1: rate_.set(0.10f * std::pow(80.0f, v)); break;
            case 2: depth_.set(v); break;
            case 3: fb_.set(v); break;
            case 4: stereo_.set(v); break;
            case 5: hp_.set(std::tan(fxu::kPi * (20.0f + 330.0f * v * v) / sr_)); break;
            case 6: mix_.set(v); break;
            case 7: level_.set(fxu::db_gain((v - 0.5f) * 12.0f)); break;
            default: break;
        }
    }

    void process(float* left, float* right, uint32_t n) noexcept override {
        if (!left || !right) return;
        for (uint32_t pos = 0; pos < n; pos += fxu::kChunk) {
            const uint32_t len = std::min(fxu::kChunk, n - pos);
            if (fader_.begin(len)) clear_state();
            const int   mode = fader_.cur;
            const float depth = depth_.step(len), fb = fb_.step(len), st = stereo_.step(len);
            const float g = hp_.step(len), hp_n = 1.0f / (1.0f + g);
            phase_ += rate_.step(len) * static_cast<float>(len) / sr_;
            if (phase_ >= 1.0f) phase_ -= 1.0f;

            float inc[2][4];
            for (int c = 0; c < 2; ++c) {
                float ph = phase_ + (c ? st * (mode == 3 ? 0.5f : 0.25f) : 0.0f);
                if (ph >= 1.0f) ph -= 1.0f;
                float to[4];
                targets(mode, std::sin(2.0f * fxu::kPi * ph), depth, fb, to);
                if (!primed_) mod_[c] = {to[0], to[1], to[2], to[3]};
                for (size_t k = 0; k < 4; ++k) inc[c][k] = (to[k] - mod_[c][k]) / static_cast<float>(len);
            }
            primed_ = true;
            mix_.begin(len);
            level_.begin(len);

            float* ch[2] = {left + pos, right + pos};
            const float fb_amt = fb * (mode == 1 ? 0.43f : 0.78f);
            for (uint32_t i = 0; i < len; ++i) {
                const float mix = mix_.next(), level = level_.next(), fade = fader_.next();
                // O meio do MIX cancela frequências; isto devolve o volume percebido
                const float makeup = 1.0f + kMakeup[mode] * 4.0f * mix * (1.0f - mix);
                for (int c = 0; c < 2; ++c) {
                    auto& m = mod_[c];
                    for (size_t k = 0; k < 4; ++k) m[k] += inc[c][k];
                    const float dry = fxu::sanitize(ch[c][i]);
                    const float v = (dry - hp_z_[c]) * hp_n;
                    const float low = v * g + hp_z_[c];
                    hp_z_[c] = low + v * g + fxu::kDenorm;
                    const float hi = dry - low;

                    float wet;
                    if (mode != 2) buf_[c][wr_] = fxu::ftanh(hi); // linha sempre atual: entrar no flanger não solta som velho
                    if (mode <= 1) {
                        float y = hi + fb_z_[c] * fb_amt;
                        for (size_t s = 0; s < 4; ++s) {
                            const float a = m[mode == 0 ? 0 : s];
                            const float o = a * y + ap_z_[c][s];
                            ap_z_[c][s] = y - a * o + fxu::kDenorm;
                            y = o;
                        }
                        fb_z_[c] = fxu::ftanh(y);
                        wet = y;
                    } else if (mode == 2) {
                        wet = read(buf_[c], m[0]);
                        buf_[c][wr_] = fxu::ftanh(hi + wet * fb_amt * fade); // a realimentação entra junto com o som
                    } else {
                        split_z_[c] += split_a_ * (hi - split_z_[c]) + fxu::kDenorm;
                        wet = split_z_[c] * m[0] + (hi - split_z_[c]) * m[1];
                    }
                    const float out = (low + (hi * (1.0f - mix) + wet * mix) * makeup) * level;
                    ch[c][i] = fxu::sanitize(dry + (out - dry) * fade);
                }
                wr_ = (wr_ + 1u) & kMask;
            }
            fader_.finish();
        }
    }

private:
    static constexpr uint32_t kSize = 1024u, kMask = kSize - 1u;
    static constexpr float kMakeup[4] = {0.41f, 0.41f, 0.30f, 0.20f};

    void clear_state() noexcept {
        for (int c = 0; c < 2; ++c) {
            ap_z_[c].fill(0.0f);
            fb_z_[c] = split_z_[c] = 0.0f;
        }
        primed_ = false;
    }

    float coeff(float fc) const noexcept {
        const float t = std::tan(fxu::kPi * std::clamp(fc, 25.0f, sr_ * 0.42f) / sr_);
        return (t - 1.0f) / (t + 1.0f);
    }

    // Para onde o LFO leva cada modo no fim do trecho
    void targets(int mode, float s, float depth, float fb, float (&to)[4]) const noexcept {
        const float u = 0.5f + 0.5f * s;
        to[0] = to[1] = to[2] = to[3] = 0.0f;
        if (mode == 0) {
            to[0] = coeff(220.0f * std::pow(11.8f, u * depth));
        } else if (mode == 1) { // lâmpada: acende rápido, apaga devagar, cada estágio num ponto
            static constexpr float kBase[4] = {110.0f, 340.0f, 890.0f, 2300.0f};
            const float span = 1.0f + 5.2f * std::pow(u, 1.65f) * depth;
            for (int k = 0; k < 4; ++k) to[k] = coeff(kBase[k] * span);
        } else if (mode == 2) {
            to[0] = (0.45f + 9.5f * depth * u * u) * sr_ * 0.001f;
        } else {
            to[0] = 1.0f - depth * u;
            to[1] = 1.0f - depth * (0.5f + 0.5f * s * (1.0f - 2.0f * fb));
        }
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

    float sr_ = 48000.0f, split_a_ = 0.057f, phase_ = 0.0f;
    uint32_t wr_ = 0u;
    bool primed_ = false;
    fxu::ModeFader fader_{};
    fxu::Smooth rate_{}, depth_{}, fb_{}, stereo_{}, hp_{}, mix_{}, level_{};
    std::array<std::array<float, 4>, 2> mod_{}, ap_z_{};
    std::array<float, 2> fb_z_{}, hp_z_{}, split_z_{};
    std::array<std::array<float, kSize>, 2> buf_{};
};

} // namespace mx5
