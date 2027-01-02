// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

#pragma once

#include "dsp/effect_base.hpp"
#include <algorithm>
#include <cmath>

namespace mx5 {

// Biquad DF-II transposta leve para filtros de voz/ressonância/HYPE
struct Biquad2 {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    inline void reset() noexcept { z1 = z2 = 0.0f; }

    inline float process(float x) noexcept {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void set_peaking(float sr, float freq, float q, float gain_db) noexcept {
        constexpr float kTwoPi = 6.28318530717958647692f;
        const float a  = std::pow(10.0f, gain_db / 40.0f);
        const float w0 = kTwoPi * std::clamp(freq, 20.0f, sr * 0.45f) / sr;
        const float cw = std::cos(w0);
        const float sw = std::sin(w0);
        const float alpha = sw / (2.0f * std::max(0.1f, q));
        const float norm = 1.0f / (1.0f + alpha / a);
        b0 = (1.0f + alpha * a) * norm;
        b1 = (-2.0f * cw) * norm;
        b2 = (1.0f - alpha * a) * norm;
        a1 = (-2.0f * cw) * norm;
        a2 = (1.0f - alpha / a) * norm;
    }

    void set_shelf(float sr, float freq, float gain_db, bool high) noexcept {
        const float a  = std::pow(10.0f, gain_db / 40.0f);
        const float w0 = 6.28318530717958647692f * std::clamp(freq, 20.0f, sr * 0.45f) / sr;
        const float cw = std::cos(w0), k = std::sin(w0) * 0.70710678f * 2.0f * std::sqrt(a);
        const float s  = high ? -1.0f : 1.0f; // o de agudos é o espelho do de graves
        const float n  = 1.0f / ((a + 1.0f) + s * (a - 1.0f) * cw + k);
        b0 = a * ((a + 1.0f) - s * (a - 1.0f) * cw + k) * n;
        b1 = s * 2.0f * a * ((a - 1.0f) - s * (a + 1.0f) * cw) * n;
        b2 = a * ((a + 1.0f) - s * (a - 1.0f) * cw - k) * n;
        a1 = -s * 2.0f * ((a - 1.0f) + s * (a + 1.0f) * cw) * n;
        a2 = ((a + 1.0f) + s * (a - 1.0f) * cw - k) * n;
    }

    void set_lowpass(float sr, float freq, float q = 0.7071f) noexcept {
        constexpr float kTwoPi = 6.28318530717958647692f;
        const float w0 = kTwoPi * std::clamp(freq, 20.0f, sr * 0.45f) / sr;
        const float cw = std::cos(w0);
        const float sw = std::sin(w0);
        const float alpha = sw / (2.0f * std::max(0.1f, q));
        const float norm = 1.0f / (1.0f + alpha);
        b0 = ((1.0f - cw) * 0.5f) * norm;
        b1 = (1.0f - cw) * norm;
        b2 = b0;
        a1 = (-2.0f * cw) * norm;
        a2 = (1.0f - alpha) * norm;
    }

    void set_highpass(float sr, float freq, float q = 0.7071f) noexcept {
        constexpr float kTwoPi = 6.28318530717958647692f;
        const float w0 = kTwoPi * std::clamp(freq, 15.0f, sr * 0.45f) / sr;
        const float cw = std::cos(w0);
        const float sw = std::sin(w0);
        const float alpha = sw / (2.0f * std::max(0.1f, q));
        const float norm = 1.0f / (1.0f + alpha);
        b0 = ((1.0f + cw) * 0.5f) * norm;
        b1 = -(1.0f + cw) * norm;
        b2 = b0;
        a1 = (-2.0f * cw) * norm;
        a2 = (1.0f - alpha) * norm;
    }
};

// Bloco Dynamic Power + HYPE (inspirado na filosofia moderna de modelagem dinâmica):
// - Sag (queda dinâmica da fonte sob ataque forte)
// - Bias Shift (assimetria dinâmica com o envelope -> harmônicos pares orgânicos)
// - ADAA 1a ordem em tanh (log(cosh(x))) -> agudos limpos sem fizz digital
// - Speaker Resonance (ressonância de falante)
// - Macro HYPE (0..100%) com voicing duplo: Modo Baixo vs Modo Guitarra
class DynamicPowerHype final : public IEffect {
public:
    const char*  name() const noexcept override { return "PWR+HYPE"; }
    SlotCategory category() const noexcept override { return SlotCategory::Amp; }

    void prepare(uint32_t sr, uint32_t) noexcept override {
        sr_ = static_cast<float>(sr);
        sag_atk_ = std::exp(-1.0f / (0.015f * sr_));
        sag_rel_ = std::exp(-1.0f / (0.180f * sr_));
        update_filters();
        reset();
    }

    void reset() noexcept override {
        sag_env_ = 0.0f;
        x_prev_l_ = x_prev_r_ = 0.0f;
        f_prev_l_ = f_prev_r_ = 0.0f;
        dc_x_l_ = dc_y_l_ = dc_x_r_ = dc_y_r_ = 0.0f;
        for (int c = 0; c < 2; ++c) {
            mud_eq_[c].reset();
            pres_eq_[c].reset();
            res_eq_[c].reset();
            hpf_[c].reset();
            lpf_[c].reset();
        }
    }

    void set_instrument_mode(InstrumentMode m) noexcept override {
        if (inst_mode_ != m) {
            inst_mode_ = m;
            update_filters();
        }
    }

    // 0: HYPE (0..1), 1: SAG (0..1), 2: BIAS (0..1), 3: RESONANCE (0..1), 4: DRIVE (0..1), 5: LEVEL (0..1)
    void set_param(uint8_t index, float v) noexcept override {
        v = std::clamp(v, 0.0f, 1.0f);
        switch (index) {
            case 0: hype_  = v; update_filters(); break;
            case 1: sag_   = v; break;
            case 2: bias_  = v; break;
            case 3: reson_ = v; update_filters(); break;
            case 4: drive_ = 1.0f + 4.0f * v; break;
            case 5: level_ = 2.0f * v; break;
            default: break;
        }
    }

    void process(float* left, float* right, uint32_t n) noexcept override {
        for (uint32_t i = 0; i < n; ++i) {
            float xl = hpf_[0].process(left[i]);
            float xr = hpf_[1].process(right[i]);

            // Envelope de Sag (fonte de alimentação dinâmica)
            const float pk = std::max(std::fabs(xl), std::fabs(xr));
            const float sc = (pk > sag_env_) ? sag_atk_ : sag_rel_;
            sag_env_ = sc * sag_env_ + (1.0f - sc) * pk;

            const float supply = 1.0f / (1.0f + sag_ * 1.4f * sag_env_);
            const float bias_off = bias_ * 0.28f * sag_env_;
            const float g = drive_ * supply;

            // Oversampling 2x no estágio não-linear ADAA (96 kHz efetivo -> zero fizz em high-gain!)
            const float ul_mid = 0.5f * (os_prev_l_ + xl);
            const float ur_mid = 0.5f * (os_prev_r_ + xr);
            os_prev_l_ = xl;
            os_prev_r_ = xr;

            const float yl0 = adaa_tanh(ul_mid * g + bias_off, x_prev_l_, f_prev_l_);
            const float yl1 = adaa_tanh(xl     * g + bias_off, x_prev_l_, f_prev_l_);
            const float yr0 = adaa_tanh(ur_mid * g + bias_off, x_prev_r_, f_prev_r_);
            const float yr1 = adaa_tanh(xr     * g + bias_off, x_prev_r_, f_prev_r_);
            xl = 0.5f * (yl0 + yl1);
            xr = 0.5f * (yr0 + yr1);

            // DC blocker após bias assimétrico
            const float dcl = xl - dc_x_l_ + 0.996f * dc_y_l_;
            dc_x_l_ = xl; dc_y_l_ = dcl; xl = dcl;
            const float dcr = xr - dc_x_r_ + 0.996f * dc_y_r_;
            dc_x_r_ = xr; dc_y_r_ = dcr; xr = dcr;

            // Speaker Resonance + Macro HYPE (mud cut + presença/clank + controle de topo)
            xl = lpf_[0].process(pres_eq_[0].process(mud_eq_[0].process(res_eq_[0].process(xl))));
            xr = lpf_[1].process(pres_eq_[1].process(mud_eq_[1].process(res_eq_[1].process(xr))));

            left[i]  = xl * level_;
            right[i] = xr * level_;
        }
    }

private:
    // Antiderivada F(x) = log(cosh(x)) numericamente estável para qualquer |x|
    static inline float adaa_F(float x) noexcept {
        const float ax = std::fabs(x);
        if (ax > 10.0f) return ax - 0.69314718f; // |x| - ln(2)
        return std::log(std::cosh(x));
    }

    static inline float adaa_tanh(float x, float& x_prev, float& f_prev) noexcept {
        const float fx = adaa_F(x);
        const float dx = x - x_prev;
        float y = 0.0f;
        if (std::fabs(dx) < 1e-4f) {
            y = std::tanh(0.5f * (x + x_prev));
        } else {
            y = (fx - f_prev) / dx;
        }
        x_prev = x;
        f_prev = fx;
        return y;
    }

    void update_filters() noexcept {
        const bool is_bass = (inst_mode_ == InstrumentMode::Bass);
        const float hpf_hz  = is_bass ? (24.0f + 12.0f * hype_) : (65.0f + 25.0f * hype_);
        const float res_hz  = is_bass ? 82.0f : 108.0f;
        const float res_db  = reson_ * (is_bass ? 4.5f : 3.5f);
        const float mud_hz  = is_bass ? 250.0f : 185.0f;
        const float mud_db  = -hype_ * (is_bass ? 3.8f : 3.2f);
        const float pres_hz = is_bass ? 2600.0f : 2200.0f;
        const float pres_db = hype_ * (is_bass ? 4.2f : 3.5f);
        const float lpf_hz  = is_bass ? (14000.0f - 4500.0f * hype_) : (12000.0f - 4500.0f * hype_);

        for (int c = 0; c < 2; ++c) {
            hpf_[c].set_highpass(sr_, hpf_hz, 0.707f);
            res_eq_[c].set_peaking(sr_, res_hz, 2.2f, res_db);
            mud_eq_[c].set_peaking(sr_, mud_hz, 1.4f, mud_db);
            pres_eq_[c].set_peaking(sr_, pres_hz, 1.1f, pres_db);
            lpf_[c].set_lowpass(sr_, lpf_hz, 0.707f);
        }
    }

    float          sr_        = 48000.0f;
    InstrumentMode inst_mode_ = InstrumentMode::Bass;
    float          hype_      = 0.45f;
    float          sag_       = 0.30f;
    float          bias_      = 0.25f;
    float          reson_     = 0.40f;
    float          drive_     = 1.8f;
    float          level_     = 1.0f;

    float sag_atk_ = 0.998f;
    float sag_rel_ = 0.9998f;
    float sag_env_ = 0.0f;

    float x_prev_l_ = 0.0f, x_prev_r_ = 0.0f;
    float f_prev_l_ = 0.0f, f_prev_r_ = 0.0f;
    float os_prev_l_ = 0.0f, os_prev_r_ = 0.0f;
    float dc_x_l_ = 0.0f, dc_y_l_ = 0.0f, dc_x_r_ = 0.0f, dc_y_r_ = 0.0f;

    Biquad2 hpf_[2]{};
    Biquad2 res_eq_[2]{};
    Biquad2 mud_eq_[2]{};
    Biquad2 pres_eq_[2]{};
    Biquad2 lpf_[2]{};
};

} // namespace mx5
