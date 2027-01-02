// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

// FUNK FILTER: filtro que abre (ou fecha) com a força da mão.
//   0 MODE  Abre (grave) / Abre (médio) / Fecha
//   1 SENS  2 PEAK  3 BASE 90..900 Hz  4 RANGE  5 DECAY 35..650 ms  6 DRIVE
//   7 MIX (paralelo com o som limpo)  8 LEVEL -6..+6 dB

#pragma once

#include "dsp/effect_base.hpp"
#include "dsp/fx_util.hpp"
#include <array>
#include <cstring>

namespace mx5 {

class StarczFunkFilter final : public IEffect {
public:
    const char*  name() const noexcept override { return "FUNK FLT"; }
    SlotCategory category() const noexcept override { return SlotCategory::Mod; }

    void prepare(uint32_t sr, uint32_t) noexcept override {
        sr_ = (sr >= 22050u && sr <= 192000u) ? static_cast<float>(sr) : 48000.0f;
        atk_ = std::exp(-1.0f / (0.004f * sr_));
        det_a_ = std::exp(-2.0f * fxu::kPi * 45.0f / sr_);
        static constexpr float kDef[9] = {0.1667f, 0.6f, 0.55f, 0.25f, 0.75f, 0.35f, 0.25f, 0.85f, 0.5f};
        for (uint8_t i = 0; i < 9; ++i) set_param(i, kDef[i]);
        reset();
    }

    void reset() noexcept override {
        env_ = det_x_ = det_y_ = 0.0f;
        fader_.snap();
        for (auto* s : {&sens_, &damp_, &base_, &span_, &rel_, &drive_, &mix_, &level_}) s->snap();
        clear_state();
    }

    void set_param(uint8_t i, float v) noexcept override {
        v = std::clamp(fxu::sanitize(v), 0.0f, 1.0f);
        switch (i) {
            case 0: fader_.want = std::min(2, static_cast<int>(v * 3.0f)); break;
            case 1: sens_.set(1.5f + 12.5f * v * v); break;
            case 2: damp_.set(1.0f / (0.8f + 8.7f * v * v)); break;
            case 3: base_.set(std::log2(90.0f) + v * 3.3219281f); break; // em oitavas
            case 4: span_.set(1.2f + 4.0f * v); break;
            case 5: rel_.set(std::exp(-1.0f / ((0.035f + 0.615f * v * v) * sr_))); break;
            case 6: drive_.set(v); break;
            case 7: mix_.set(v); break;
            case 8: level_.set(fxu::db_gain((v - 0.5f) * 12.0f)); break;
            default: break;
        }
    }

    void process(float* left, float* right, uint32_t n) noexcept override {
        if (!left || !right) return;
        bool mono = true;
        for (uint32_t i = 0; i < n && mono; ++i) mono = (left[i] == right[i]);
        const int num = mono ? 1 : 2;

        for (uint32_t pos = 0; pos < n; pos += fxu::kChunk) {
            const uint32_t len = std::min(fxu::kChunk, n - pos);
            if (fader_.begin(len)) clear_state();
            float* ch[2] = {left + pos, right + pos};
            const float sens = sens_.step(len), rel = rel_.step(len), drv = drive_.step(len);

            float in[fxu::kChunk][2];
            for (uint32_t i = 0; i < len; ++i) {
                in[i][0] = fxu::sanitize(ch[0][i]);
                in[i][1] = mono ? in[i][0] : fxu::sanitize(ch[1][i]);
                const float d = 0.5f * (in[i][0] + in[i][1]);
                det_y_ = d - det_x_ + det_a_ * det_y_ + fxu::kDenorm;
                det_x_ = d;
                const float r = std::fabs(det_y_) * sens;
                const float c = r > env_ ? atk_ : rel;
                env_ = c * env_ + (1.0f - c) * r + fxu::kDenorm;
            }
            const float e = env_ / (1.0f + env_);
            const float base = base_.step(len);
            float span = span_.step(len), oct;
            if (fader_.cur == 2) { // começa aberto e desce até a BASE
                span = std::max(0.0f, std::min(span, 12.2288f - base)); // teto de 4,8 kHz
                oct = base + span * (1.0f - e);
            } else {
                oct = base + span * e;
            }
            const float g_to = std::tan(fxu::kPi * std::clamp(std::exp2(oct), 60.0f, 6500.0f) / sr_);
            if (!primed_) { g_ = g_to; primed_ = true; }
            const float g_inc = (g_to - g_) / static_cast<float>(len);
            const float k = damp_.step(len);

            const float pre = 1.0f + 4.5f * drv, post = 1.0f / std::sqrt(pre), sat = std::min(1.0f, drv * 10.0f);
            const bool  bp = fader_.cur == 1;
            mix_.begin(len);
            level_.begin(len);
            for (uint32_t i = 0; i < len; ++i) {
                g_ += g_inc;
                const float a1 = 1.0f / (1.0f + g_ * (g_ + k)), a2 = g_ * a1, a3 = g_ * a2;
                const float mix = mix_.next(), level = level_.next(), fade = fader_.next();
                for (int c = 0; c < num; ++c) {
                    const float dry = in[i][c];
                    const float x = dry + sat * (fxu::ftanh(dry * pre) * post - dry);
                    const float v3 = x - ic2_[c];
                    const float v1 = a1 * ic1_[c] + a2 * v3;
                    const float v2 = ic2_[c] + a2 * ic1_[c] + a3 * v3;
                    ic1_[c] = fxu::ftanh(2.0f * v1 - ic1_[c]) + fxu::kDenorm;
                    ic2_[c] = fxu::ftanh(2.0f * v2 - ic2_[c]) + fxu::kDenorm;
                    const float wet = bp ? v1 * kBandGain : v2;
                    const float out = fxu::soft_ceiling((dry + (wet - dry) * mix) * level);
                    ch[c][i] = fxu::sanitize(dry + (out - dry) * fade);
                }
            }
            fader_.finish();
        }
        if (mono) { // o lado direito acompanha: virar estéreo no meio da nota não estala
            ic1_[1] = ic1_[0];
            ic2_[1] = ic2_[0];
            std::memcpy(right, left, n * sizeof(float));
        }
    }

private:
    static constexpr float kBandGain = 2.2f; // iguala o volume do modo médio aos outros

    void clear_state() noexcept {
        ic1_.fill(0.0f);
        ic2_.fill(0.0f);
        primed_ = false;
    }

    float sr_ = 48000.0f, atk_ = 0.995f, det_a_ = 0.994f;
    float env_ = 0.0f, det_x_ = 0.0f, det_y_ = 0.0f, g_ = 0.01f;
    bool  primed_ = false;
    fxu::ModeFader fader_{};
    fxu::Smooth sens_{}, damp_{}, base_{}, span_{}, rel_{}, drive_{}, mix_{}, level_{};
    std::array<float, 2> ic1_{}, ic2_{};
};

} // namespace mx5
