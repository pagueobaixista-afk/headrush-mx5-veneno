// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Boo Booster do Starcz revisado: BASS/TREBLE com flat no meio, sem corte de grave
// escondido (guarda 10 Hz, DC 8 Hz), teto de saida ~0 dBFS. Zonas do GAIN (Line/JFET/Tube) iguais as do Starcz.
// Starcz Boo Booster - Preamp Valvulado DI & Booster de Estudio (MX5 VENENO)
// Autor: @JOHNSTARCZ (Starcz), 2026. Codigo 100% autoral RT ARMv7 NEON.
// Topologia limpa: Clean Line Driver + JFET Warm Boost + Tube DI Preamp.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace starcz {

namespace boo_detail {

static inline bool is_finite_f32(float x) noexcept {
    uint32_t u = 0;
    std::memcpy(&u, &x, sizeof(u));
    return (u & 0x7f800000u) != 0x7f800000u;
}

static inline float sanitize_f32(float x) noexcept {
    uint32_t u = 0;
    std::memcpy(&u, &x, sizeof(u));
    if ((u & 0x7f800000u) == 0x7f800000u) return 0.0f;
    if ((u & 0x7fffffffu) < 0x1e000000u) return 0.0f; // flush tiny/denormal < ~1e-20
    return x;
}

static inline float clampf(float v, float lo, float hi) noexcept {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Fast Pade [3/2] tanh approximation, accurate and monotonic on [-3, 3]
static inline float fast_tanh(float x) noexcept {
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline float db_to_lin(float db) noexcept {
    return std::pow(10.0f, db * 0.05f);
}

struct Biquad {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept { z1 = z2 = 0.0f; }

    void set_low_shelf(float fs, float f0, float gain_db, float slope = 0.72f) noexcept {
        if (std::fabs(gain_db) < 0.01f) {
            b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f;
            return;
        }
        const float A = std::pow(10.0f, gain_db * 0.025f);
        const float w0 = 6.28318530718f * (f0 / fs);
        const float cw = std::cos(w0);
        const float sw = std::sin(w0);
        const float alpha = sw * 0.5f * std::sqrt((A + 1.0f / A) * (1.0f / slope - 1.0f) + 2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt(A) * alpha;

        const float a0 = (A + 1.0f) + (A - 1.0f) * cw + twoSqrtAAlpha;
        const float inv = 1.0f / a0;
        b0 = (A * ((A + 1.0f) - (A - 1.0f) * cw + twoSqrtAAlpha)) * inv;
        b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cw)) * inv;
        b2 = (A * ((A + 1.0f) - (A - 1.0f) * cw - twoSqrtAAlpha)) * inv;
        a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cw)) * inv;
        a2 = ((A + 1.0f) + (A - 1.0f) * cw - twoSqrtAAlpha) * inv;
    }

    void set_high_shelf(float fs, float f0, float gain_db, float slope = 0.75f) noexcept {
        if (std::fabs(gain_db) < 0.01f) {
            b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f;
            return;
        }
        const float A = std::pow(10.0f, gain_db * 0.025f);
        const float w0 = 6.28318530718f * (f0 / fs);
        const float cw = std::cos(w0);
        const float sw = std::sin(w0);
        const float alpha = sw * 0.5f * std::sqrt((A + 1.0f / A) * (1.0f / slope - 1.0f) + 2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt(A) * alpha;

        const float a0 = (A + 1.0f) - (A - 1.0f) * cw + twoSqrtAAlpha;
        const float inv = 1.0f / a0;
        b0 = (A * ((A + 1.0f) + (A - 1.0f) * cw + twoSqrtAAlpha)) * inv;
        b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cw)) * inv;
        b2 = (A * ((A + 1.0f) + (A - 1.0f) * cw - twoSqrtAAlpha)) * inv;
        a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cw)) * inv;
        a2 = ((A + 1.0f) - (A - 1.0f) * cw - twoSqrtAAlpha) * inv;
    }

    inline float process(float x) noexcept {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

struct OnePoleHPF {
    float a = 0.995f;
    float x1 = 0.0f;
    float y1 = 0.0f;

    void reset() noexcept { x1 = y1 = 0.0f; }

    void set_cutoff(float fs, float fc) noexcept {
        const float w = 6.28318530718f * (fc / fs);
        a = 1.0f / (1.0f + w);
    }

    inline float process(float x) noexcept {
        const float y = a * (y1 + x - x1);
        x1 = x;
        y1 = sanitize_f32(y);
        return y1;
    }
};

struct OnePoleLPF {
    float g = 0.02f;
    float y1 = 0.0f;

    void reset() noexcept { y1 = 0.0f; }

    void set_cutoff(float fs, float fc) noexcept {
        const float w = 6.28318530718f * (fc / fs);
        g = w / (1.0f + w);
    }

    inline float process(float x) noexcept {
        y1 = sanitize_f32(y1 + g * (x - y1));
        return y1;
    }
};

} // namespace boo_detail

struct BooBoosterParams {
    // All normalized 0.0f .. 1.0f (maps 1-to-1 to White Boost 4 knobs)
    // gain:
    //   0.00..0.33 -> Clean Line Driver (0 to +9 dB transparent boost)
    //   0.33..0.67 -> Warm JFET Boost (+9 to +12 dB even-harmonic glow)
    //   0.67..1.00 -> Tube DI Preamp (warm dual-triode + transformer iron)
    float gain   = 0.25f;
    // level: 0.0 = -12 dB, 0.5 = 0 dB unity, 1.0 = +12 dB
    float level  = 0.50f;
    // bass:
    //   0.00..0.25 -> 90 Hz 6 dB/oct Low Cut (0.0 = full cut, 0.25 = flat)
    //   0.25..1.00 -> 150 Hz Tube Low Shelf (0 dB to +12 dB)
    float bass   = 0.50f;
    // treble:
    //   0.00..0.20 -> Gentle vintage dark (-3 dB to 0 dB @ 3.5 kHz)
    //   0.20..1.00 -> Silky 3.5 kHz Air Shelf (0 dB to +10 dB)
    float treble = 0.50f;
};

class StarczBooBooster {
public:
    void prepare(float sample_rate) noexcept {
        fs_ = (sample_rate > 8000.0f && sample_rate < 384000.0f) ? sample_rate : 48000.0f;
        smooth_a_ = 1.0f - std::exp(-1.0f / (0.005f * fs_)); // ~5 ms parameter smoothing
        tone_ramp_len_ = std::max(1, static_cast<int>(0.020f * fs_ + 0.5f)); // 20 ms smoothstep ramp
        for (int c = 0; c < 2; ++c) {
            ch_[c].sub_guard.set_cutoff(fs_, 10.0f);   // [Starcz v11.10] 28 -> 10 Hz: B0 (31 Hz) passa inteiro
            ch_[c].low_cut_90.set_cutoff(fs_, 90.0f);
            ch_[c].dc_post.set_cutoff(fs_, 8.0f);      // [Starcz v11.10] 18 -> 8 Hz
            ch_[c].iron_lp.set_cutoff(fs_, 160.0f);
            ch_[c].jfet_sheen.set_high_shelf(fs_, 4500.0f, 1.2f, 0.70f);
        }
        reset();
        last_bass_db_ = -999.0f;
        last_treble_db_ = -999.0f;
        update_tone_coeffs(params_.bass, params_.treble, true);
    }

    void reset() noexcept {
        for (int c = 0; c < 2; ++c) {
            ch_[c].sub_guard.reset();
            ch_[c].low_cut_90.reset();
            ch_[c].dc_post.reset();
            ch_[c].iron_lp.reset();
            ch_[c].jfet_sheen.reset();
            ch_[c].low_shelf.reset();
            ch_[c].high_shelf.reset();
        }
        s_gain_   = params_.gain;
        s_level_  = params_.level;
        s_bass_   = params_.bass;
        s_treble_ = params_.treble;
        s_low_cut_mix_ = (params_.bass < 0.5f) ? ((0.5f - params_.bass) * 2.0f) : 0.0f;
    }

    void set_params(const BooBoosterParams& p) noexcept {
        params_.gain   = boo_detail::clampf(p.gain,   0.0f, 1.0f);
        params_.level  = boo_detail::clampf(p.level,  0.0f, 1.0f);
        params_.bass   = boo_detail::clampf(p.bass,   0.0f, 1.0f);
        params_.treble = boo_detail::clampf(p.treble, 0.0f, 1.0f);
    }

    // RT audio entry point: strictly stereo-safe (numChannels <= 2), zero allocs
    void process(uint32_t num_in_ch, float* const* in,
                 uint32_t num_out_ch, float* const* out,
                 int32_t num_frames) noexcept {
        if (!in || !out || num_frames <= 0) return;
        const uint32_t n_out = std::min(num_out_ch, 2u);
        const uint32_t n_in  = std::min(num_in_ch, 2u);
        if (n_out == 0 || n_in == 0) return;

        update_tone_coeffs(params_.bass, params_.treble, false);

        const float tgt_gain  = params_.gain;
        const float tgt_level = boo_detail::db_to_lin(-12.0f + params_.level * 24.0f);
        if (!level_init_) {
            s_level_lin_ = tgt_level;
            level_init_ = true;
        }

        const float tgt_low_cut_mix = (params_.bass < 0.5f) ? ((0.5f - params_.bass) * 2.0f) : 0.0f;   // [Starcz v11.10] flat no meio

        float g_cur = s_gain_;
        float l_cur = s_level_lin_;
        float lcm_cur = s_low_cut_mix_;

        for (uint32_t c = 0; c < n_out; ++c) {
            const uint32_t src_c = (c < n_in) ? c : 0u;
            const float* src = in[src_c];
            float* dst = out[c];
            if (!src || !dst) continue;

            ChannelState& st = ch_[c];
            float g = g_cur;
            float lv = l_cur;
            float lcm = lcm_cur;
            int ls_rem = ls_rem_[c];
            int hs_rem = hs_rem_[c];
            const float inv_ramp = 1.0f / static_cast<float>(tone_ramp_len_);

            for (int32_t i = 0; i < num_frames; ++i) {
                g   += smooth_a_ * (tgt_gain  - g);
                lv  += smooth_a_ * (tgt_level - lv);
                lcm += smooth_a_ * (tgt_low_cut_mix - lcm);

                if (ls_rem > 0) {
                    --ls_rem;
                    auto& b = st.low_shelf;
                    if (ls_rem == 0) {
                        b.b0 = ls_tgt_.b0; b.b1 = ls_tgt_.b1; b.b2 = ls_tgt_.b2;
                        b.a1 = ls_tgt_.a1; b.a2 = ls_tgt_.a2;
                    } else {
                        const float t = 1.0f - static_cast<float>(ls_rem) * inv_ramp;
                        const float s = t * t * (3.0f - 2.0f * t);
                        const auto& st0 = ls_start_[c];
                        b.b0 = st0.b0 + s * (ls_tgt_.b0 - st0.b0);
                        b.b1 = st0.b1 + s * (ls_tgt_.b1 - st0.b1);
                        b.b2 = st0.b2 + s * (ls_tgt_.b2 - st0.b2);
                        b.a1 = st0.a1 + s * (ls_tgt_.a1 - st0.a1);
                        b.a2 = st0.a2 + s * (ls_tgt_.a2 - st0.a2);
                    }
                }
                if (hs_rem > 0) {
                    --hs_rem;
                    auto& b = st.high_shelf;
                    if (hs_rem == 0) {
                        b.b0 = hs_tgt_.b0; b.b1 = hs_tgt_.b1; b.b2 = hs_tgt_.b2;
                        b.a1 = hs_tgt_.a1; b.a2 = hs_tgt_.a2;
                    } else {
                        const float t = 1.0f - static_cast<float>(hs_rem) * inv_ramp;
                        const float s = t * t * (3.0f - 2.0f * t);
                        const auto& st0 = hs_start_[c];
                        b.b0 = st0.b0 + s * (hs_tgt_.b0 - st0.b0);
                        b.b1 = st0.b1 + s * (hs_tgt_.b1 - st0.b1);
                        b.b2 = st0.b2 + s * (hs_tgt_.b2 - st0.b2);
                        b.a1 = st0.a1 + s * (hs_tgt_.a1 - st0.a1);
                        b.a2 = st0.a2 + s * (hs_tgt_.a2 - st0.a2);
                    }
                }

                float x = boo_detail::sanitize_f32(src[i]);

                // 1) 28 Hz subsonic guard (keeps B0/Drop F clean & DC-free)
                x = st.sub_guard.process(x);

                // 2) Optional 90 Hz 6 dB/oct Low Cut (bass knob 0%..25%)
                if (lcm > 1e-4f) {
                    const float hp90 = st.low_cut_90.process(x);
                    x = x + lcm * (hp90 - x);
                } else {
                    st.low_cut_90.process(x);
                }

                // 3) 3-Zone Studio Preamp / Booster Topology (100% C1-continuous across 0.33 & 0.67)
                float y = x;
                if (g <= 0.33f) {
                    // Zone A: Clean Line Driver (0 to +9 dB pure linear boost)
                    const float norm = g * 3.030303f;
                    const float lin_boost = 1.0f + norm * 1.818383f;
                    y = x * lin_boost;
                    // Keep downstream filter states warm for click-free zone entry
                    st.dc_post.process(y);
                    st.jfet_sheen.process(y);
                    st.iron_lp.process(y);
                } else if (g <= 0.67f) {
                    // Zone B: Warm JFET Boost (+9 to +12 dB + 2nd-harmonic glow + subtle sheen)
                    const float t = (g - 0.33f) * 2.9411765f;
                    const float drv = 2.818383f + t * 1.162689f;
                    const float x_drv = x * drv;
                    const float ax = std::fabs(x_drv);
                    const float jfet_raw = (x_drv + (0.055f * t) * x_drv * x_drv) / (1.0f + (0.11f * t) * ax);
                    const float jfet = st.dc_post.process(jfet_raw);
                    const float sheen = st.jfet_sheen.process(jfet);
                    y = jfet + (0.35f * t) * (sheen - jfet);
                    st.iron_lp.process(jfet);
                } else {
                    // Zone C: Tube DI Preamp (dual-triode warmth + output transformer iron weight)
                    const float t = (g - 0.67f) * 3.030303f;
                    // Exact Zone B edge at t=1 for bit-exact C1 continuity at g=0.67
                    const float x_edge = x * 3.981072f;
                    const float jfet_edge_raw = (x_edge + 0.055f * x_edge * x_edge) / (1.0f + 0.11f * std::fabs(x_edge));
                    const float jfet_edge = st.dc_post.process(jfet_edge_raw);
                    const float sheen_edge = st.jfet_sheen.process(jfet_edge);
                    const float y_edge = jfet_edge + 0.35f * (sheen_edge - jfet_edge);

                    const float pre_drv = 3.981072f * (1.0f + 0.85f * t);
                    const float x_in = x * pre_drv;
                    const float bias = 0.14f * t;
                    const float triode = (boo_detail::fast_tanh(x_in * 0.55f + bias) - boo_detail::fast_tanh(bias)) * 1.82f;

                    const float lf = st.iron_lp.process(triode);
                    const float iron_sat = boo_detail::fast_tanh(lf * (1.0f + 0.45f * t)) - lf;
                    const float tube_out = triode + (0.28f * t) * iron_sat;

                    const float comp = 1.0f / (1.0f + 0.32f * t);
                    const float blend = boo_detail::clampf(t * 2.5f, 0.0f, 1.0f);
                    y = y_edge * (1.0f - blend) + (tube_out * comp) * blend;
                }

                // 4) Studio Tone Stack: 150 Hz Low Shelf + 3.5 kHz Air Shelf
                y = st.low_shelf.process(y);
                y = st.high_shelf.process(y);

                // 5) Output Level + Soft Headroom Ceiling (protects MX5 bus at ±1.8)
                y *= lv;
                if (std::fabs(y) > 0.95f) {   // [Starcz v11.10] teto suave ate ~0 dBFS (antes 1,5 + 0,3)
                    const float sgn = (y >= 0.0f) ? 1.0f : -1.0f;
                    const float over = std::fabs(y) - 0.95f;
                    y = sgn * (0.95f + 0.05f * boo_detail::fast_tanh(over * 20.0f));
                }

                dst[i] = boo_detail::sanitize_f32(y);
            }

            ls_rem_[c] = ls_rem;
            hs_rem_[c] = hs_rem;
            if (c == 0) {
                s_gain_ = g;
                s_level_lin_ = lv;
                s_low_cut_mix_ = lcm;
            }
        }
    }

private:
    struct ChannelState {
        boo_detail::OnePoleHPF sub_guard;
        boo_detail::OnePoleHPF low_cut_90;
        boo_detail::OnePoleHPF dc_post;
        boo_detail::OnePoleLPF iron_lp;
        boo_detail::Biquad     jfet_sheen;
        boo_detail::Biquad     low_shelf;
        boo_detail::Biquad     high_shelf;
    };

    void update_tone_coeffs(float bass, float treble, bool snap) noexcept {
        const float bass_db = (bass > 0.5f) ? ((bass - 0.5f) * 24.0f) : 0.0f;   // [Starcz v11.10] 50% flat, 100% +12 dB
        const float treble_db = (treble < 0.5f)   // [Starcz v11.10] 50% flat: 0% -3 dB, 100% +10 dB
            ? (-3.0f + (treble * 6.0f))
            : ((treble - 0.5f) * 20.0f);

        if (snap || std::fabs(bass_db - last_bass_db_) > 0.001f) {
            ls_tgt_.set_low_shelf(fs_, 150.0f, bass_db, 0.72f);
            for (int c = 0; c < 2; ++c) {
                if (snap) {
                    ch_[c].low_shelf.b0 = ls_tgt_.b0; ch_[c].low_shelf.b1 = ls_tgt_.b1; ch_[c].low_shelf.b2 = ls_tgt_.b2;
                    ch_[c].low_shelf.a1 = ls_tgt_.a1; ch_[c].low_shelf.a2 = ls_tgt_.a2;
                    ls_rem_[c] = 0;
                } else {
                    ls_start_[c] = ch_[c].low_shelf;
                    ls_rem_[c] = tone_ramp_len_;
                }
            }
            last_bass_db_ = bass_db;
        }
        if (snap || std::fabs(treble_db - last_treble_db_) > 0.001f) {
            hs_tgt_.set_high_shelf(fs_, 3500.0f, treble_db, 0.75f);
            for (int c = 0; c < 2; ++c) {
                if (snap) {
                    ch_[c].high_shelf.b0 = hs_tgt_.b0; ch_[c].high_shelf.b1 = hs_tgt_.b1; ch_[c].high_shelf.b2 = hs_tgt_.b2;
                    ch_[c].high_shelf.a1 = hs_tgt_.a1; ch_[c].high_shelf.a2 = hs_tgt_.a2;
                    hs_rem_[c] = 0;
                } else {
                    hs_start_[c] = ch_[c].high_shelf;
                    hs_rem_[c] = tone_ramp_len_;
                }
            }
            last_treble_db_ = treble_db;
        }
    }

    float fs_ = 48000.0f;
    float smooth_a_ = 0.00415f;
    int   tone_ramp_len_ = 960;
    BooBoosterParams params_{};
    float s_gain_ = 0.25f;
    float s_level_ = 0.50f;
    float s_level_lin_ = 1.0f;
    bool  level_init_ = false;
    float s_bass_ = 0.5f;
    float s_treble_ = 0.5f;
    float s_low_cut_mix_ = 0.0f;
    float last_bass_db_ = -999.0f;
    float last_treble_db_ = -999.0f;
    boo_detail::Biquad ls_tgt_{};
    boo_detail::Biquad hs_tgt_{};
    boo_detail::Biquad ls_start_[2]{};
    boo_detail::Biquad hs_start_[2]{};
    int ls_rem_[2]{};
    int hs_rem_[2]{};
    ChannelState ch_[2]{};
};

} // namespace starcz
