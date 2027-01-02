// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

// SUB OCTAVER: oitavador analógico de uma nota por vez, sem atraso.
//   0 MODE Clássico / Synth  1 DIRECT  2 OITAVA -1  3 OITAVA -2  4 TONE 120 Hz..1,8 kHz
//   5 GRIT (suja só o sub)  6 SUB HPF 26..65 Hz  7 LEVEL -6..+6 dB

#pragma once

#include "dsp/effect_base.hpp"
#include "dsp/fx_util.hpp"

namespace mx5 {

class StarczSubOctaver final : public IEffect {
public:
    const char*  name() const noexcept override { return "SUB OCT"; }
    SlotCategory category() const noexcept override { return SlotCategory::Pitch; }

    void prepare(uint32_t sr, uint32_t) noexcept override {
        sr_ = (sr >= 22050u && sr <= 192000u) ? static_cast<float>(sr) : 48000.0f;
        const auto lp = [&](float hz) { return 1.0f - std::exp(-2.0f * fxu::kPi * hz / sr_); };
        const auto tc = [&](float s) { return std::exp(-1.0f / (s * sr_)); };
        trk_a_ = lp(110.0f);
        sq_a_  = lp(180.0f);
        env_atk_ = tc(0.0025f);
        env_rel_ = tc(0.065f);
        pk_slow_ = tc(0.090f);
        pk_fast_ = tc(0.012f);
        lost_ = static_cast<uint32_t>(0.050f * sr_); // mais que um ciclo de F0
        static constexpr float kDef[8] = {0.25f, 0.8f, 0.7f, 0.25f, 0.45f, 0.2f, 0.2f, 0.5f};
        for (uint8_t i = 0; i < 8; ++i) set_param(i, kDef[i]);
        reset();
    }

    void reset() noexcept override {
        lp1_ = lp2_ = env_ = pos_ = neg_ = 0.0f;
        high_ = false;
        since_ = 0;
        ff1_ = ff2_ = 1.0f;
        s1a_ = s1b_ = s2a_ = s2b_ = tone_z_ = hp_z_ = 0.0f;
        for (auto* s : {&synth_, &direct_, &sub1_, &sub2_, &tone_, &grit_, &hp_, &level_}) s->snap();
    }

    void set_param(uint8_t i, float v) noexcept override {
        v = std::clamp(fxu::sanitize(v), 0.0f, 1.0f);
        switch (i) {
            case 0: synth_.set(v >= 0.5f ? 1.0f : 0.0f); break; // os dois timbres se misturam na troca: sem estalo
            case 1: direct_.set(v); break;
            case 2: sub1_.set(v); break;
            case 3: sub2_.set(v); break;
            case 4: tone_.set(1.0f - std::exp(-2.0f * fxu::kPi * 120.0f * std::pow(15.0f, v) / sr_)); break;
            case 5: grit_.set(v); break;
            case 6: hp_.set(std::tan(fxu::kPi * (26.0f + 39.0f * v) / sr_)); break;
            case 7: level_.set(fxu::db_gain((v - 0.5f) * 12.0f)); break;
            default: break;
        }
    }

    void process(float* left, float* right, uint32_t n) noexcept override {
        if (!left || !right) return;
        for (uint32_t pos = 0; pos < n; pos += fxu::kChunk) {
            const uint32_t len = std::min(fxu::kChunk, n - pos);
            const float syn = synth_.step(len), tone = tone_.step(len), grit = grit_.step(len);
            const float g = hp_.step(len), hp_n = 1.0f / (1.0f + g);
            const float drv = 1.0f + 2.5f * grit + syn * (0.8f + 4.0f * grit);
            const float post = 1.1f / std::sqrt(drv);
            const float sat = std::max(syn, std::min(1.0f, grit * 5.0f));
            for (auto* s : {&direct_, &sub1_, &sub2_, &level_}) s->begin(len);

            for (uint32_t i = pos; i < pos + len; ++i) {
                const float l = fxu::sanitize(left[i]), r = fxu::sanitize(right[i]);
                const float mono = 0.5f * (l + r);
                track(mono);

                const float a = ff1_ * env_, b = ff2_ * env_;
                s1a_ += sq_a_ * (a - s1a_) + fxu::kDenorm;
                s1b_ += sq_a_ * (s1a_ - s1b_) + fxu::kDenorm;
                s2a_ += sq_a_ * 0.65f * (b - s2a_) + fxu::kDenorm;
                s2b_ += sq_a_ * 0.65f * (s2a_ - s2b_) + fxu::kDenorm;
                const float o1 = s1b_ * (1.35f - 0.65f * syn) + s1a_ * 0.35f * syn;
                const float o2 = s2b_ * (1.45f - 0.70f * syn) + s2a_ * 0.30f * syn;

                float sub = o1 * sub1_.next() + o2 * sub2_.next();
                sub += sat * (fxu::ftanh(sub * drv) * post - sub);
                tone_z_ += tone * (sub - tone_z_) + fxu::kDenorm;
                const float v = (tone_z_ - hp_z_) * hp_n;
                const float low = v * g + hp_z_;
                hp_z_ = low + v * g + fxu::kDenorm;
                sub = tone_z_ - low;

                const float dir = direct_.next(), level = level_.next();
                left[i]  = fxu::sanitize(fxu::soft_ceiling((l * dir + sub) * level));
                right[i] = fxu::sanitize(fxu::soft_ceiling((r * dir + sub) * level));
            }
        }
    }

private:
    // Conta um ciclo quando a onda chega perto do seu maior pico e depois do maior vale.
    // Picos menores do 2º harmônico não chegam lá, então não dobram a contagem.
    void track(float x) noexcept {
        const float mag = std::fabs(x);
        const float ec = mag > env_ ? env_atk_ : env_rel_;
        env_ = ec * env_ + (1.0f - ec) * mag + fxu::kDenorm;

        lp1_ += trk_a_ * (x - lp1_) + fxu::kDenorm;
        lp2_ += trk_a_ * (lp1_ - lp2_) + fxu::kDenorm;
        const float d = since_ > lost_ ? pk_fast_ : pk_slow_; // nota mais fraca que a anterior: acha rápido
        pos_ = std::max(lp2_, pos_ * d);
        neg_ = std::max(-lp2_, neg_ * d);
        ++since_;
        constexpr float kNear = 0.88f, kFloor = 1.0e-4f;
        if (!high_ && lp2_ > kFloor && lp2_ >= pos_ * kNear) {
            high_ = true;
            since_ = 0;
            ff1_ = -ff1_;
            if (ff1_ > 0.0f) ff2_ = -ff2_;
        } else if (high_ && lp2_ < -kFloor && -lp2_ >= neg_ * kNear) {
            high_ = false;
        }
    }

    float sr_ = 48000.0f, trk_a_ = 0.0f, sq_a_ = 0.0f, env_atk_ = 0.0f, env_rel_ = 0.0f, pk_slow_ = 0.0f, pk_fast_ = 0.0f;
    uint32_t lost_ = 2400, since_ = 0;
    float lp1_ = 0.0f, lp2_ = 0.0f, env_ = 0.0f, pos_ = 0.0f, neg_ = 0.0f;
    bool  high_ = false;
    float ff1_ = 1.0f, ff2_ = 1.0f;
    float s1a_ = 0.0f, s1b_ = 0.0f, s2a_ = 0.0f, s2b_ = 0.0f, tone_z_ = 0.0f, hp_z_ = 0.0f;
    fxu::Smooth synth_{}, direct_{}, sub1_{}, sub2_{}, tone_{}, grit_{}, hp_{}, level_{};
};

} // namespace mx5
