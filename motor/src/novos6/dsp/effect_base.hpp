// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

#pragma once

#include "core/types.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace mx5 {

class IEffect {
public:
    virtual ~IEffect() = default;
    virtual const char* name() const noexcept = 0;
    virtual SlotCategory category() const noexcept = 0;
    virtual void prepare(uint32_t sample_rate, uint32_t block_size) noexcept = 0;
    virtual void reset() noexcept = 0;
    virtual void set_param(uint8_t index, float normalized_0_1) noexcept = 0;
    virtual void process(float* left, float* right, uint32_t n) noexcept = 0;
    // Suporte nativo a Tails (caudas naturais de Delay/Reverb ao dar bypass ou trocar Snapshot)
    virtual bool supports_tails() const noexcept { return false; }
    virtual void set_tails_send(bool /*enabled*/) noexcept {}
    // Latência reportada em amostras para PDC automático entre Path A e Path B
    virtual uint16_t latency_samples() const noexcept { return 0; }
    virtual void set_instrument_mode(InstrumentMode) noexcept {}
};

// Gate otimizado para subgrave (evita chattering em B0/Drop F via hold + release suave)
class BassNoiseGate final : public IEffect {
public:
    const char*  name() const noexcept override { return "GATE"; }
    SlotCategory category() const noexcept override { return SlotCategory::Gate; }

    void prepare(uint32_t sr, uint32_t) noexcept override {
        sr_ = static_cast<float>(sr);
        atk_coeff_ = std::exp(-1.0f / (0.0008f * sr_)); // 0.8 ms
        rel_coeff_ = std::exp(-1.0f / (0.090f  * sr_)); // 90 ms
        hold_samples_ = static_cast<uint32_t>(0.025f * sr_); // 25 ms hold
        reset();
    }

    void reset() noexcept override {
        env_ = 0.0f;
        gain_ = 1.0f;
        hold_cnt_ = 0;
    }

    // param 0 = threshold (-80 dB .. -20 dB)
    void set_param(uint8_t index, float v) noexcept override {
        v = std::clamp(v, 0.0f, 1.0f);
        if (index == 0) {
            const float db = -80.0f + 60.0f * v;
            thresh_open_  = std::pow(10.0f, db / 20.0f);
            thresh_close_ = thresh_open_ * 0.707f; // 3 dB histerese
        }
    }

    void process(float* left, float* right, uint32_t n) noexcept override {
        for (uint32_t i = 0; i < n; ++i) {
            const float peak = std::max(std::fabs(left[i]), std::fabs(right[i]));
            const float c = (peak > env_) ? atk_coeff_ : rel_coeff_;
            env_ = c * env_ + (1.0f - c) * peak;

            float target = 0.0f;
            if (env_ >= thresh_open_) {
                hold_cnt_ = hold_samples_;
                target = 1.0f;
            } else if (hold_cnt_ > 0) {
                --hold_cnt_;
                target = 1.0f;
            } else if (env_ >= thresh_close_) {
                target = gain_;
            }

            const float gc = (target > gain_) ? atk_coeff_ : rel_coeff_;
            gain_ = gc * gain_ + (1.0f - gc) * target;
            left[i]  *= gain_;
            right[i] *= gain_;
        }
    }

private:
    float    sr_           = 48000.0f;
    float    atk_coeff_    = 0.97f;
    float    rel_coeff_    = 0.999f;
    float    thresh_open_  = 0.001f; // -60 dBFS
    float    thresh_close_ = 0.0007f;
    float    env_          = 0.0f;
    float    gain_         = 1.0f;
    uint32_t hold_samples_ = 1200;
    uint32_t hold_cnt_     = 0;
};

// Drive paralelo fase-simples (preserva subgrave limpo abaixo de ~140 Hz + saturação acima)
class ParallelBassDrive final : public IEffect {
public:
    const char*  name() const noexcept override { return "DRIVE"; }
    SlotCategory category() const noexcept override { return SlotCategory::Drive; }

    void prepare(uint32_t sr, uint32_t) noexcept override {
        constexpr float kPi = 3.14159265358979323846f;
        const float fc = 140.0f;
        lp_a_ = std::exp(-2.0f * kPi * fc / static_cast<float>(sr));
        reset();
    }

    void reset() noexcept override {
        lp_l_ = 0.0f;
        lp_r_ = 0.0f;
    }

    // 0: drive (1..25x), 1: blend (0..1), 2: level (0..2)
    void set_param(uint8_t index, float v) noexcept override {
        v = std::clamp(v, 0.0f, 1.0f);
        if (index == 0) drive_ = 1.0f + 24.0f * v * v;
        if (index == 1) blend_ = v;
        if (index == 2) level_ = 2.0f * v;
    }

    void process(float* left, float* right, uint32_t n) noexcept override {
        const float b = 1.0f - lp_a_;
        for (uint32_t i = 0; i < n; ++i) {
            const float xl = left[i];
            const float xr = right[i];

            lp_l_ = lp_a_ * lp_l_ + b * xl;
            lp_r_ = lp_a_ * lp_r_ + b * xr;

            const float hi_l = xl - lp_l_;
            const float hi_r = xr - lp_r_;

            const float sat_l = std::tanh(hi_l * drive_);
            const float sat_r = std::tanh(hi_r * drive_);

            const float wet_l = lp_l_ + sat_l;
            const float wet_r = lp_r_ + sat_r;

            left[i]  = ((1.0f - blend_) * xl + blend_ * wet_l) * level_;
            right[i] = ((1.0f - blend_) * xr + blend_ * wet_r) * level_;
        }
    }

private:
    float lp_a_  = 0.98f;
    float lp_l_  = 0.0f;
    float lp_r_  = 0.0f;
    float drive_ = 6.0f;
    float blend_ = 0.5f;
    float level_ = 1.0f;
};

} // namespace mx5
