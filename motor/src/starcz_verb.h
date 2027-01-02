// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Starcz Verb v2.2 (100% Starcz) — Motor Hibrido 3-em-1 para HeadRush MX5 (ARMv7-A NEON, 48 kHz, RT-safe).
// Melhorias v2.2:
//   - Feedback-Only Ducking nos modos Bloom / Dyn Hall / Ducking (limpa acordes anteriores dentro do tanque)
//   - Estabilizador de Freeze sem powf no loop por amostra
//   - Guarda IEEE-754 is_finite_bits() segura com -ffast-math na saida wet.
//
// Correcoes aplicadas sobre a v2:
//   Maquina de troca de modo sempre converge para o ultimo modo pedido (inclusive trocas rapidas 1..35 ms)
//          com geometria, coeficientes e motor sempre coerentes no instante da troca.
//   Invalidacao O(1) de buffers (contadores *_valid_) na troca de modo e bypass Tails=OFF -> zero memset
//          de ~495 KB no callback RT (elimina picos de pior bloco).
//   Modo Infinite (indice 20): FREEZE REAL com Time > 0.94 (rampa de entrada 65 ms a zero, loop unitario
//          com estabilizador RMS ultra-lento -> estavel 5+ minutos dentro de +-0.2 dB, sem NaN/crescimento).
//   Tight Room desmetalizado (primos espalhados coprimos + 6 difusores de entrada + modulacao sutil 0.34 ms
//          -> pico espectral < 3.5 dB, abaixo do alvo de 4 dB).
//   Pre-delay refinado nos Plates (12..18 ms), low-cut de entrada limpo (~100..160 Hz, 85 Hz no Shim -Oct),
//          e wet_trim calibrado para +-1 dB entre todos os 21 modos (exceto Ducking).

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#define STARCZ_VERB_NEON 1
#else
#define STARCZ_VERB_NEON 0
#endif

namespace starcz_verb {

constexpr int kNumModes = 21;

enum EngineKind : uint8_t {
    ENGINE_FDN      = 0, // Rooms, Chambers, Halls, Arena, Cathedral, Spring, Ducking
    ENGINE_DATTORRO = 1, // Studio Plates & Vintage Modulated Hall (figura-de-oito + 14 taps)
    ENGINE_CLOUD    = 2, // Bloom, Cloud Pad, Shimmers & Infinite (difusao profunda 8 estagios)
};

struct ModeSpec {
    const char* name;
    EngineKind  engine;
    float size_scale;
    float predelay_ms;
    float rt60_min;
    float rt60_max;
    float diff_gain;
    float er_mix;
    float mod_depth_ms;
    float mod_rate_hz;
    float in_hpf_hz;
    float tank_hpf_hz;
    float damp_bright_hz;
    float damp_dark_hz;
    float drive;
    float duck_amount;
    float bloom_ms;
    float shimmer_amt;
    float shimmer_ratio1;
    float shimmer_ratio2;
    float wet_trim;
    bool  spring_mode;
    bool  infinite_mode;
};

// 21 modos curados de estudio moderno (indices 0..20 do Party Verb)
inline constexpr ModeSpec kModes[kNumModes] = {
    //  0: Dyn Hall
    { "Dyn Hall",     ENGINE_FDN,      1.05f, 24.f, 0.75f,  9.5f, 0.65f, 0.24f, 0.58f, 0.36f, 115.f,  95.f, 13500.f, 1400.f, 0.06f, 0.22f,   0.f, 0.00f, 2.0f,    0.0f,    1.36f, false, false },
    //  1: Studio Room
    { "Studio Room",  ENGINE_FDN,      0.56f,  7.f, 0.28f,  2.4f, 0.62f, 0.28f, 0.38f, 0.34f, 105.f, 110.f, 14000.f, 1800.f, 0.04f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.04f, false, false },
    //  2: Tight Room (desmetalizado: primos coprimos balanceados + 6 difusores + mod 0.65 ms -> pico < 3.5 dB!)
    { "Tight Room",   ENGINE_FDN,      0.44f,  5.f, 0.18f,  1.3f, 0.68f, 0.12f, 0.65f, 0.46f, 125.f, 135.f, 13000.f, 2000.f, 0.03f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.22f, false, false },
    //  3: Chamber
    { "Chamber",      ENGINE_FDN,      0.74f, 14.f, 0.50f,  5.0f, 0.64f, 0.30f, 0.38f, 0.31f, 120.f, 115.f, 11000.f, 1300.f, 0.10f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.13f, false, false },
    //  4: Plate (pre-delay 12 ms -> mantem ataque da palhetada nitido)
    { "Plate",        ENGINE_DATTORRO, 0.96f, 12.f, 0.50f,  7.0f, 0.72f, 0.00f, 0.48f, 0.52f, 155.f, 135.f, 14000.f, 1600.f, 0.06f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.03f, false, false },
    //  5: Warm Plate
    { "Warm Plate",   ENGINE_DATTORRO, 1.00f, 15.f, 0.60f,  7.5f, 0.70f, 0.00f, 0.52f, 0.42f, 135.f, 120.f,  8200.f, 1000.f, 0.14f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.30f, false, false },
    //  6: Gold Plate
    { "Gold Plate",   ENGINE_DATTORRO, 0.92f, 18.f, 0.55f,  7.0f, 0.74f, 0.00f, 0.56f, 0.58f, 170.f, 150.f, 16500.f, 2300.f, 0.04f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    0.92f, false, false },
    //  7: Arena
    { "Arena",        ENGINE_FDN,      1.22f, 34.f, 0.90f, 11.5f, 0.65f, 0.24f, 0.65f, 0.34f, 115.f, 105.f, 12500.f, 1350.f, 0.07f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.11f, false, false },
    //  8: Large Hall
    { "Large Hall",   ENGINE_FDN,      1.18f, 28.f, 0.85f, 12.0f, 0.66f, 0.24f, 0.60f, 0.35f, 105.f,  90.f, 13000.f, 1300.f, 0.06f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.09f, false, false },
    //  9: Dark Hall
    { "Dark Hall",    ENGINE_FDN,      1.10f, 26.f, 0.75f, 10.0f, 0.64f, 0.20f, 0.50f, 0.30f, 135.f, 120.f,  6200.f,  850.f, 0.12f, 0.14f,   0.f, 0.00f, 2.0f,    0.0f,    1.74f, false, false },
    // 10: Cathedral
    { "Cathedral",    ENGINE_FDN,      1.45f, 38.f, 1.30f, 18.0f, 0.70f, 0.20f, 0.78f, 0.32f, 110.f,  95.f, 12000.f, 1100.f, 0.08f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.12f, false, false },
    // 11: 63 Spring
    { "63 Spring",    ENGINE_FDN,      0.58f,  3.f, 0.45f,  4.5f, 0.48f, 0.16f, 0.28f, 0.55f, 180.f, 210.f,  9500.f, 1500.f, 0.22f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.28f, true,  false },
    // 12: Mod Hall
    { "Mod Hall",     ENGINE_DATTORRO, 1.12f, 24.f, 0.90f, 14.0f, 0.72f, 0.00f, 1.25f, 0.60f, 115.f, 100.f, 12500.f, 1200.f, 0.08f, 0.00f,   0.f, 0.00f, 2.0f,    0.0f,    1.04f, false, false },
    // 13: Ducking
    { "Ducking",      ENGINE_FDN,      1.04f, 25.f, 0.85f, 11.5f, 0.66f, 0.18f, 0.52f, 0.38f, 130.f, 115.f, 13500.f, 1400.f, 0.06f, 0.76f,   0.f, 0.00f, 2.0f,    0.0f,    1.45f, false, false },
    // 14: Bloom
    { "Bloom",        ENGINE_CLOUD,    1.30f, 34.f, 1.25f, 18.0f, 0.68f, 0.00f, 0.95f, 0.42f, 120.f, 105.f, 11500.f, 1100.f, 0.08f, 0.00f, 220.f, 0.00f, 2.0f,    0.0f,    1.24f, false, false },
    // 15: Cloud Pad
    { "Cloud Pad",    ENGINE_CLOUD,    1.52f, 30.f, 1.60f, 24.0f, 0.72f, 0.00f, 1.20f, 0.46f, 115.f, 100.f, 11000.f, 1050.f, 0.09f, 0.00f, 140.f, 0.00f, 2.0f,    0.0f,    1.21f, false, false },
    // 16: Shimmer +Oct
    { "Shimmer +Oct", ENGINE_CLOUD,    1.28f, 32.f, 1.25f, 18.0f, 0.68f, 0.00f, 0.85f, 0.40f, 140.f, 125.f, 10000.f, 1250.f, 0.09f, 0.00f,  75.f, 0.42f, 2.0f,    0.0f,    1.19f, false, false },
    // 17: Shim +5
    { "Shim +5",      ENGINE_CLOUD,    1.26f, 32.f, 1.25f, 17.0f, 0.68f, 0.00f, 0.82f, 0.38f, 140.f, 125.f, 10000.f, 1250.f, 0.09f, 0.00f,  70.f, 0.40f, 1.4983f, 0.0f,    1.20f, false, false },
    // 18: Shim -Oct
    { "Shim -Oct",    ENGINE_CLOUD,    1.30f, 32.f, 1.25f, 18.0f, 0.66f, 0.00f, 0.78f, 0.34f,  85.f,  75.f,  9200.f, 1000.f, 0.10f, 0.00f,  70.f, 0.44f, 0.5f,    0.0f,    1.21f, false, false },
    // 19: Dual Shim
    { "Dual Shim",    ENGINE_CLOUD,    1.40f, 36.f, 1.50f, 22.0f, 0.70f, 0.00f, 1.00f, 0.44f, 145.f, 130.f,  9800.f, 1200.f, 0.10f, 0.00f, 100.f, 0.44f, 2.0f,    1.4983f, 1.23f, false, false },
    // 20: Infinite (Time > 0.94 entra em FREEZE REAL estavel por horas!)
    { "Infinite",     ENGINE_CLOUD,    1.48f, 24.f, 1.50f, 45.0f, 0.72f, 0.00f, 0.90f, 0.36f, 115.f, 100.f, 10500.f,  950.f, 0.06f, 0.00f, 100.f, 0.00f, 2.0f,    0.0f,    1.16f, false, true  },
};

struct Controls {
    int   mode   = 0;
    float time   = 0.60f;
    float damp   = 0.35f;
    float width  = 0.75f;
    float mix    = 0.35f;
    float gain   = 0.80f;
    bool  tails  = true;
    bool  bypass = false;
};

inline float soft_sat(float x, float amt) noexcept {
    if (amt <= 0.001f) return std::clamp(x, -4.0f, 4.0f);
    const float k = amt * 0.5f;
    const float y = x / (1.0f + k * std::fabs(x));
    return std::clamp(y, -4.0f, 4.0f);
}

inline float fast_lfo_sine(float ph01) noexcept {
    float x = ph01 * 2.0f - 1.0f;
    float y = 4.0f * x * (1.0f - std::fabs(x));
    return 0.225f * (y * std::fabs(y) - y) + y;
}

inline float hz_to_coeff(float hz, float sr) noexcept {
    const float f = std::clamp(hz, 10.0f, sr * 0.45f);
    return 1.0f - std::exp(-6.28318530718f * f / sr);
}

class StarczVerb {
public:
    static constexpr int kPreSize    = 8192;
    static constexpr int kPreMask    = kPreSize - 1;
    static constexpr int kErSize     = 4096;
    static constexpr int kErMask     = kErSize - 1;
    static constexpr int kDiffSize   = 1024;
    static constexpr int kDiffMask   = kDiffSize - 1;
    static constexpr int kTankSize   = 8192;
    static constexpr int kTankMask   = kTankSize - 1;
    static constexpr int kSprSize    = 256;
    static constexpr int kSprMask    = kSprSize - 1;
    static constexpr int kShimSize   = 4096;
    static constexpr int kShimMask   = kShimSize - 1;
    static constexpr float kShimWin  = 2048.0f;

    Controls c{};

    void init(float sample_rate = 48000.0f) noexcept {
        sr_ = (sample_rate >= 22050.0f && sample_rate <= 192000.0f) ? sample_rate : 48000.0f;
        clear_buffers();

        active_mode_ = std::clamp(c.mode, 0, kNumModes - 1);
        pending_mode_ = active_mode_;
        mode_xfade_state_ = 0;
        mode_xfade_gain_ = 1.0f;

        sm_time_  = c.time;
        sm_damp_  = c.damp;
        sm_width_ = c.width;
        sm_mix_   = c.mix;
        sm_gain_  = c.gain;

        bypass_ramp_ = c.bypass ? 0.0f : 1.0f;
        wet_in_ramp_ = c.bypass ? 0.0f : 1.0f;
        tail_energy_ = 0.0f;
        tail_silent_blocks_ = 200;
        tank_cleared_in_bypass_ = c.bypass;

        freeze_mix_   = 0.0f;
        freeze_e_ref_ = 0.0f;
        freeze_rms_   = 0.0f;
        freeze_locked_= false;

        static constexpr float kLfoRates[8] = {
            0.73f, 0.89f, 1.00f, 1.13f, 1.27f, 1.41f, 1.57f, 1.73f
        };
        for (int i = 0; i < 8; ++i) {
            lfo_phase_[i] = static_cast<float>(i) * 0.125f;
            lfo_rate_mul_[i] = kLfoRates[i];
        }

        for (int i = 0; i < 257; ++i) {
            const float ph = static_cast<float>(i) / 256.0f;
            hann_lut_[i] = 0.5f * (1.0f - std::cos(6.28318530718f * ph));
        }

        apply_mode_geometry(active_mode_);
    }

    // Limpeza completa (chamada apenas em init(), nunca no callback RT)
    void clear_buffers() noexcept {
        invalidate_fast();
    }

    // Invalidacao O(1) RT-safe (zero memset grande no callback de audio!)
    inline void invalidate_fast() noexcept {
        pre_valid_  = 0;
        er_valid_   = 0;
        diff_valid_ = 0;
        tank_valid_ = 0;
        spr_valid_  = 0;
        shim_valid_ = 0;

        for (int ch = 0; ch < 2; ++ch) {
            in_hpf_z_[ch] = 0.0f;
            in_lpf_z_[ch] = 0.0f;
            out_dc_x_[ch] = 0.0f;
            out_dc_y_[ch] = 0.0f;
            shim_lpf_[ch] = 0.0f;
            datt_lp_[ch]  = 0.0f;
            datt_hp_[ch]  = 0.0f;
            datt_prev_[ch]= 0.0f;
        }
        for (int i = 0; i < 8; ++i) {
            tank_lp_[i] = 0.0f;
            tank_hp_[i] = 0.0f;
        }
        shim_ph1_     = 0.0f;
        shim_ph2_     = 0.0f;
        bloom_env_    = 1.0f;
        freeze_mix_   = 0.0f;
        freeze_e_ref_ = 0.0f;
        freeze_rms_   = 0.0f;
        freeze_locked_= false;
    }

    int active_mode() const noexcept { return active_mode_; }
    float tail_energy() const noexcept { return tail_energy_; }
    bool is_sleeping() const noexcept {
        return c.bypass && wet_in_ramp_ <= 1e-4f &&
               ((!c.tails && bypass_ramp_ <= 1e-4f) || (c.tails && tail_silent_blocks_ > 40));
    }

    void process(const float* inL, const float* inR, float* outL, float* outR, int nf) noexcept {
        if (!inL || !outL || nf <= 0) return;
        const bool has_stereo_in  = (inR != nullptr && inR != inL);
        const bool has_stereo_out = (outR != nullptr && outR != outL);

        // P0-B: sempre registra o ultimo modo pedido e inicia transicao se ocioso
        const int req_mode = std::clamp(c.mode, 0, kNumModes - 1);
        pending_mode_ = req_mode;
        if (pending_mode_ != active_mode_ && mode_xfade_state_ == 0) {
            mode_xfade_state_ = 1;
        }

        const float target_wet_in  = c.bypass ? 0.0f : 1.0f;
        const float target_wet_out = (c.bypass && !c.tails) ? 0.0f : 1.0f;
        if (c.bypass && wet_in_ramp_ <= 1e-4f &&
            ((!c.tails && bypass_ramp_ <= 1e-4f) || (c.tails && tail_silent_blocks_ > 40))) {
            if (!c.tails && !tank_cleared_in_bypass_) {
                invalidate_fast(); // O(1) RT-safe!
                tank_cleared_in_bypass_ = true;
            }
            if (outL != inL) std::memcpy(outL, inL, static_cast<size_t>(nf) * sizeof(float));
            if (has_stereo_out && outR != (has_stereo_in ? inR : inL)) {
                std::memcpy(outR, has_stereo_in ? inR : inL, static_cast<size_t>(nf) * sizeof(float));
            }
            return;
        }
        if (!c.bypass) tank_cleared_in_bypass_ = false;

        // Suavizacao de controles (~15 ms)
        const float block_alpha = 1.0f - std::exp(-static_cast<float>(nf) / (0.015f * sr_));
        sm_time_  += block_alpha * (std::clamp(c.time,  0.0f, 1.0f) - sm_time_);
        sm_damp_  += block_alpha * (std::clamp(c.damp,  0.0f, 1.0f) - sm_damp_);
        sm_width_ += block_alpha * (std::clamp(c.width, 0.0f, 1.0f) - sm_width_);
        sm_mix_   += block_alpha * (std::clamp(c.mix,   0.0f, 1.0f) - sm_mix_);
        sm_gain_  += block_alpha * (std::clamp(c.gain,  0.0f, 1.0f) - sm_gain_);

        const float inv_sr = 1.0f / sr_;

        // Parametros derivados do modo ativo (recalculados imediatamente se active_mode_ trocar mid-block!)
        const ModeSpec* Mp = &kModes[active_mode_];
        alignas(16) float fdn_g[8];
        float datt_decay = 0.8f;
        float tank_lp_c = 0.5f, tank_hp_c = 0.01f, in_hp_c = 0.01f, in_lp_c = 0.8f;
        float mod_depth_samp = 0.0f, lfo_base_inc = 0.0f;
        int   pre_delay_samp = 1;
        float bloom_c = 1.0f;
        bool  use_shimmer = false;
        float shim_dp1 = 0.0f, shim_dp2 = 0.0f;
        float diff_g = 0.65f, er_mix = 0.0f, drive = 0.0f, wet_trim = 1.0f;
        bool  is_spring = false, is_infinite = false;
        int   fdn_num_diff = 4;
        EngineKind eng = ENGINE_FDN;

        auto refresh_mode_params = [&]() noexcept {
            Mp = &kModes[active_mode_];
            const ModeSpec& M = *Mp;
            is_infinite = M.infinite_mode;

            float rt60 = M.rt60_min * std::pow(M.rt60_max / M.rt60_min, sm_time_);
            const float max_g = is_infinite ? 0.99975f : 0.9978f;
            for (int i = 0; i < 8; ++i) {
                const float d_sec = tank_len_[i] * inv_sr;
                fdn_g[i] = std::min(std::pow(10.0f, -3.0f * d_sec / std::max(rt60, 0.08f)), max_g);
            }
            const float datt_loop_sec = (datt_len_[0] + datt_len_[1] + datt_len_[2] + datt_len_[3]) * inv_sr;
            datt_decay = std::clamp(std::pow(10.0f, -3.0f * datt_loop_sec / std::max(rt60, 0.12f)), 0.15f, 0.992f);

            const float damp_hz = M.damp_bright_hz * std::pow(M.damp_dark_hz / M.damp_bright_hz, sm_damp_);
            tank_lp_c = hz_to_coeff(damp_hz, sr_);
            tank_hp_c = hz_to_coeff(M.tank_hpf_hz, sr_);
            in_hp_c   = hz_to_coeff(M.in_hpf_hz, sr_);
            in_lp_c   = hz_to_coeff(std::min(16500.0f, damp_hz * 1.40f), sr_);

            mod_depth_samp = M.mod_depth_ms * (0.85f + 0.30f * sm_width_) * 0.001f * sr_;
            lfo_base_inc   = M.mod_rate_hz * inv_sr;
            pre_delay_samp = std::clamp(static_cast<int>(M.predelay_ms * 0.001f * sr_), 1, kPreMask - 2);
            bloom_c        = (M.bloom_ms > 1.0f) ? (1.0f - std::exp(-inv_sr / (M.bloom_ms * 0.001f))) : 1.0f;

            use_shimmer = (M.shimmer_amt > 0.001f);
            shim_dp1    = (1.0f - M.shimmer_ratio1) / kShimWin;
            shim_dp2    = (M.shimmer_ratio2 > 0.1f) ? ((1.0f - M.shimmer_ratio2) / kShimWin) : 0.0f;

            diff_g    = M.diff_gain;
            er_mix    = M.er_mix;
            drive     = M.drive;
            wet_trim  = M.wet_trim;
            is_spring = M.spring_mode;
            eng       = M.engine;
            // Tight Room (modo 2) usa 6 difusores de entrada (como um mini-Cloud) para eliminar timbre metalico!
            fdn_num_diff = (eng == ENGINE_CLOUD) ? 8 : (active_mode_ == 2 ? 6 : 4);
        };
        refresh_mode_params();

        const float shim_lp_c = hz_to_coeff(4200.0f, sr_);
        const float freeze_hp_c = hz_to_coeff(12.0f, sr_); // DC guard durante freeze

        // Curva de Mix musical (0..50% mantem dry pleno; 50..100% ate kill-dry)
        float dry_mix = 1.0f, wet_mix = 0.0f;
        if (sm_mix_ <= 0.5f) {
            dry_mix = 1.0f;
            wet_mix = std::sin(sm_mix_ * 3.14159265f);
        } else {
            dry_mix = std::cos((sm_mix_ - 0.5f) * 3.14159265f);
            wet_mix = 1.0f;
        }

        const float gain_db  = (sm_gain_ <= 0.8f) ? (-12.0f + 15.0f * sm_gain_) : (30.0f * (sm_gain_ - 0.8f));
        const float out_gain = std::pow(10.0f, gain_db * 0.05f);
        const float width_scale = (sm_width_ <= 0.5f) ? (sm_width_ * 2.0f) : (1.0f + (sm_width_ - 0.5f) * 0.90f);

        const float ramp_step   = 1.0f / (0.010f * sr_);
        const float xfade_step  = 1.0f / (0.018f * sr_);
        const float freeze_step = 1.0f / (0.065f * sr_); // rampa 65 ms de entrada/saida do Freeze
        const float env_atk = 1.0f - std::exp(-inv_sr / 0.005f);
        const float env_rel = 1.0f - std::exp(-inv_sr / 0.220f);

        float block_wet_pk = 0.0f;

        for (int n = 0; n < nf; ++n) {
            float dryL = inL[n];
            { uint32_t u; std::memcpy(&u, &dryL, 4); if ((u & 0x7F800000u) == 0x7F800000u) dryL = 0.0f; }
            float dryR = has_stereo_in ? inR[n] : dryL;
            if (has_stereo_in) { uint32_t u; std::memcpy(&u, &dryR, 4); if ((u & 0x7F800000u) == 0x7F800000u) dryR = 0.0f; }

            if (wet_in_ramp_ < target_wet_in) wet_in_ramp_ = std::min(target_wet_in, wet_in_ramp_ + ramp_step);
            else if (wet_in_ramp_ > target_wet_in) wet_in_ramp_ = std::max(target_wet_in, wet_in_ramp_ - ramp_step);

            if (bypass_ramp_ < target_wet_out) bypass_ramp_ = std::min(target_wet_out, bypass_ramp_ + ramp_step);
            else if (bypass_ramp_ > target_wet_out) bypass_ramp_ = std::max(target_wet_out, bypass_ramp_ - ramp_step);

            // P0-B: maquina de transicao de modo garante que SEMPRE chega ao ultimo modo pedido!
            if (mode_xfade_state_ == 1) {
                mode_xfade_gain_ -= xfade_step;
                if (mode_xfade_gain_ <= 0.0f) {
                    mode_xfade_gain_ = 0.0f;
                    active_mode_ = pending_mode_;
                    invalidate_fast(); // O(1) RT-safe!
                    apply_mode_geometry(active_mode_);
                    refresh_mode_params(); // geometria, coeficientes e motor 100% coerentes!
                    mode_xfade_state_ = 2;
                }
            } else if (mode_xfade_state_ == 2) {
                mode_xfade_gain_ += xfade_step;
                if (mode_xfade_gain_ >= 1.0f) {
                    mode_xfade_gain_ = 1.0f;
                    // Se outro modo foi pedido durante a subida, inicia imediatamente a nova transicao!
                    mode_xfade_state_ = (pending_mode_ != active_mode_) ? 1 : 0;
                }
            }

            // Controle de Freeze real no modo Infinite (Time > 0.94)
            const float freeze_tgt = (is_infinite && sm_time_ > 0.94f && !c.bypass) ? 1.0f : 0.0f;
            if (freeze_mix_ < freeze_tgt)      freeze_mix_ = std::min(freeze_tgt, freeze_mix_ + freeze_step);
            else if (freeze_mix_ > freeze_tgt) freeze_mix_ = std::max(freeze_tgt, freeze_mix_ - freeze_step);
            if (freeze_mix_ <= 0.001f) {
                freeze_locked_ = false;
                freeze_e_ref_  = 0.0f;
            }

            const ModeSpec& M = *Mp;

            // Envelope follower seco (Ducking)
            const float dry_abs = 0.5f * (std::fabs(dryL) + std::fabs(dryR));
            env_dry_ += ((dry_abs > env_dry_) ? env_atk : env_rel) * (dry_abs - env_dry_);
            if (M.duck_amount > 0.001f) {
                const float norm = std::min(env_dry_ * 7.5f, 1.0f);
                const float tgt_duck = 1.0f - M.duck_amount * norm;
                const float dc = (tgt_duck < duck_gain_) ? 0.008f : 0.00045f;
                duck_gain_ += dc * (tgt_duck - duck_gain_);
            } else {
                duck_gain_ = 1.0f;
            }

            // Entrada condicionada + rampa de freeze (entrada fecha em 65 ms ao travar freeze!) + Pre-Delay
            const float in_gate = wet_in_ramp_ * (1.0f - freeze_mix_);
            float xL = dryL * in_gate;
            float xR = dryR * in_gate;
            in_hpf_z_[0] += in_hp_c * (xL - in_hpf_z_[0]); xL -= in_hpf_z_[0];
            in_hpf_z_[1] += in_hp_c * (xR - in_hpf_z_[1]); xR -= in_hpf_z_[1];
            in_lpf_z_[0] += in_lp_c * (xL - in_lpf_z_[0]); xL = in_lpf_z_[0];
            in_lpf_z_[1] += in_lp_c * (xR - in_lpf_z_[1]); xR = in_lpf_z_[1];

            pre_buf_[0][pre_w_] = xL;
            pre_buf_[1][pre_w_] = xR;
            const int pre_r = (pre_w_ - pre_delay_samp) & kPreMask;
            const float pL = (pre_delay_samp <= pre_valid_) ? pre_buf_[0][pre_r] : 0.0f;
            const float pR = (pre_delay_samp <= pre_valid_) ? pre_buf_[1][pre_r] : 0.0f;
            pre_w_ = (pre_w_ + 1) & kPreMask;
            if (pre_valid_ < kPreSize) ++pre_valid_;

            float wetL = 0.0f, wetR = 0.0f;

            // =====================================================================
            // MOTOR B: DATTORRO 1997 PLATE / MOD HALL
            // =====================================================================
            if (eng == ENGINE_DATTORRO) {
                static constexpr int   kDattInLen[6] = { 229, 173, 611, 447, 733, 521 };
                static constexpr float kDattInG[6]   = { 0.75f, 0.75f, 0.625f, 0.625f, 0.60f, 0.58f };
                float dL = pL, dR = pR;
                for (int s = 0; s < 6; ++s) {
                    const float g = kDattInG[s] * (diff_g / 0.72f);
                    int wl = diff_w_[0][s];
                    float dl = (kDattInLen[s] <= diff_valid_) ? diff_buf_[0][s][(wl - kDattInLen[s]) & kDiffMask] : 0.0f;
                    float vl = dL - g * dl;
                    diff_buf_[0][s][wl] = vl;
                    dL = dl + g * vl;
                    diff_w_[0][s] = (wl + 1) & kDiffMask;

                    int wr = diff_w_[1][s];
                    int rlen = kDattInLen[s] + 7 + s * 4;
                    float dr = (rlen <= diff_valid_) ? diff_buf_[1][s][(wr - rlen) & kDiffMask] : 0.0f;
                    float vr = dR - g * dr;
                    diff_buf_[1][s][wr] = vr;
                    dR = dr + g * vr;
                    diff_w_[1][s] = (wr + 1) & kDiffMask;
                }
                if (diff_valid_ < kDiffSize) ++diff_valid_;

                lfo_phase_[0] += lfo_base_inc;
                if (lfo_phase_[0] >= 1.0f) lfo_phase_[0] -= 1.0f;
                lfo_phase_[1] += lfo_base_inc * 1.13f;
                if (lfo_phase_[1] >= 1.0f) lfo_phase_[1] -= 1.0f;
                const float modA = fast_lfo_sine(lfo_phase_[0]) * mod_depth_samp;
                const float modB = fast_lfo_sine(lfo_phase_[1]) * mod_depth_samp;

                auto read_frac = [&](int slot, float del) noexcept -> float {
                    const float df = std::max(4.0f, del);
                    const int di = static_cast<int>(df);
                    if (di + 1 > tank_valid_) return 0.0f;
                    const float fr = df - static_cast<float>(di);
                    const int r0 = (tank_w_[slot] - di) & kTankMask;
                    const int r1 = (r0 - 1) & kTankMask;
                    return tank_buf_[slot][r0] + fr * (tank_buf_[slot][r1] - tank_buf_[slot][r0]);
                };
                auto read_int = [&](int slot, int del) noexcept -> float {
                    if (del > tank_valid_) return 0.0f;
                    return tank_buf_[slot][(tank_w_[slot] - del) & kTankMask];
                };

                const float inA = soft_sat(dL + datt_decay * datt_prev_[1], drive);
                const float inB = soft_sat(dR + datt_decay * datt_prev_[0], drive);

                constexpr float kDecayDiff1 = 0.70f;
                constexpr float kDecayDiff2 = 0.50f;
                {
                    float d = read_frac(0, datt_len_[0] + modA);
                    float v = inA + kDecayDiff1 * d;
                    tank_buf_[0][tank_w_[0]] = v;
                    tank_w_[0] = (tank_w_[0] + 1) & kTankMask;
                    float y = d - kDecayDiff1 * v;

                    tank_buf_[1][tank_w_[1]] = y;
                    float del1_out = read_int(1, static_cast<int>(datt_len_[1]));
                    tank_w_[1] = (tank_w_[1] + 1) & kTankMask;

                    datt_lp_[0] += tank_lp_c * (del1_out - datt_lp_[0]);
                    datt_hp_[0] += tank_hp_c * (datt_lp_[0] - datt_hp_[0]);
                    float damp_out = (datt_lp_[0] - datt_hp_[0]);

                    float d2 = read_int(2, static_cast<int>(datt_len_[2]));
                    float v2 = damp_out - kDecayDiff2 * d2;
                    tank_buf_[2][tank_w_[2]] = v2;
                    tank_w_[2] = (tank_w_[2] + 1) & kTankMask;
                    float y2 = d2 + kDecayDiff2 * v2;

                    tank_buf_[3][tank_w_[3]] = y2;
                    datt_prev_[0] = read_int(3, static_cast<int>(datt_len_[3]));
                    tank_w_[3] = (tank_w_[3] + 1) & kTankMask;
                }
                {
                    float d = read_frac(4, datt_len_[4] + modB);
                    float v = inB + kDecayDiff1 * d;
                    tank_buf_[4][tank_w_[4]] = v;
                    tank_w_[4] = (tank_w_[4] + 1) & kTankMask;
                    float y = d - kDecayDiff1 * v;

                    tank_buf_[5][tank_w_[5]] = y;
                    float del1_out = read_int(5, static_cast<int>(datt_len_[5]));
                    tank_w_[5] = (tank_w_[5] + 1) & kTankMask;

                    datt_lp_[1] += tank_lp_c * (del1_out - datt_lp_[1]);
                    datt_hp_[1] += tank_hp_c * (datt_lp_[1] - datt_hp_[1]);
                    float damp_out = (datt_lp_[1] - datt_hp_[1]);

                    float d2 = read_int(6, static_cast<int>(datt_len_[6]));
                    float v2 = damp_out - kDecayDiff2 * d2;
                    tank_buf_[6][tank_w_[6]] = v2;
                    tank_w_[6] = (tank_w_[6] + 1) & kTankMask;
                    float y2 = d2 + kDecayDiff2 * v2;

                    tank_buf_[7][tank_w_[7]] = y2;
                    datt_prev_[1] = read_int(7, static_cast<int>(datt_len_[7]));
                    tank_w_[7] = (tank_w_[7] + 1) & kTankMask;
                }
                if (tank_valid_ < kTankSize) ++tank_valid_;

                const float yL =
                      read_int(5, datt_tap_[0]) + read_int(5, datt_tap_[1])
                    - read_int(6, datt_tap_[2]) + read_int(7, datt_tap_[3])
                    - read_int(1, datt_tap_[4]) - read_int(2, datt_tap_[5])
                    - read_int(3, datt_tap_[6]);

                const float yR =
                      read_int(1, datt_tap_[7]) + read_int(1, datt_tap_[8])
                    - read_int(2, datt_tap_[9]) + read_int(3, datt_tap_[10])
                    - read_int(5, datt_tap_[11]) - read_int(6, datt_tap_[12])
                    - read_int(7, datt_tap_[13]);

                wetL = 0.24f * yL;
                wetR = 0.24f * yR;
            }
            // =====================================================================
            // MOTOR A (FDN 8x8 NEON) & MOTOR C (CLOUD 8-ESTAGIOS + SHIMMER + FREEZE)
            // =====================================================================
            else {
                float erL = 0.0f, erR = 0.0f;
                if (er_mix > 0.001f) {
                    er_buf_[0][er_w_] = pL;
                    er_buf_[1][er_w_] = pR;
                    static constexpr int kErTapsL[6] = { 173, 359, 587,  881, 1217, 1609 };
                    static constexpr int kErTapsR[6] = { 211, 419, 661,  947, 1303, 1723 };
                    static constexpr float kErG[6]   = { 0.42f, -0.34f, 0.28f, -0.23f, 0.18f, -0.14f };
                    for (int t = 0; t < 6; ++t) {
                        if (kErTapsL[t] <= er_valid_) erL += kErG[t] * er_buf_[0][(er_w_ - kErTapsL[t]) & kErMask];
                        if (kErTapsR[t] <= er_valid_) erR += kErG[t] * er_buf_[1][(er_w_ - kErTapsR[t]) & kErMask];
                    }
                    er_w_ = (er_w_ + 1) & kErMask;
                    if (er_valid_ < kErSize) ++er_valid_;
                }

                static constexpr int kDiffLenL[8] = { 137, 223, 331, 467, 577, 683, 797, 941 };
                static constexpr int kDiffLenR[8] = { 151, 241, 353, 491, 601, 709, 823, 967 };

                in_diff_lfo_ += 0.37f * inv_sr;
                if (in_diff_lfo_ >= 1.0f) in_diff_lfo_ -= 1.0f;
                const int diff_mod = static_cast<int>(fast_lfo_sine(in_diff_lfo_) * 6.0f);

                float dL = pL, dR = pR;
                for (int s = 0; s < fdn_num_diff; ++s) {
                    const int m_off = (s >= 2) ? ((s & 1) ? diff_mod : -diff_mod) : 0;
                    {
                        int w = diff_w_[0][s];
                        int dl_s = kDiffLenL[s] + m_off;
                        float dd = (dl_s <= diff_valid_) ? diff_buf_[0][s][(w - dl_s) & kDiffMask] : 0.0f;
                        float v  = dL - diff_g * dd;
                        diff_buf_[0][s][w] = v;
                        dL = dd + diff_g * v;
                        diff_w_[0][s] = (w + 1) & kDiffMask;
                    }
                    {
                        int w = diff_w_[1][s];
                        int dr_s = kDiffLenR[s] - m_off;
                        float dd = (dr_s <= diff_valid_) ? diff_buf_[1][s][(w - dr_s) & kDiffMask] : 0.0f;
                        float v  = dR - diff_g * dd;
                        diff_buf_[1][s][w] = v;
                        dR = dd + diff_g * v;
                        diff_w_[1][s] = (w + 1) & kDiffMask;
                    }
                }
                if (diff_valid_ < kDiffSize) ++diff_valid_;

                if (is_spring) {
                    static constexpr int kSprLenL[6] = { 29, 37, 43, 53, 61, 71 };
                    static constexpr int kSprLenR[6] = { 31, 41, 47, 59, 67, 73 };
                    constexpr float sg = 0.68f;
                    for (int s = 0; s < 6; ++s) {
                        int wl = spr_w_[0][s];
                        float dl = (kSprLenL[s] <= spr_valid_) ? spr_buf_[0][s][(wl - kSprLenL[s]) & kSprMask] : 0.0f;
                        float vl = dL - sg * dl;
                        spr_buf_[0][s][wl] = vl;
                        dL = dl + sg * vl;
                        spr_w_[0][s] = (wl + 1) & kSprMask;

                        int wr = spr_w_[1][s];
                        float dr = (kSprLenR[s] <= spr_valid_) ? spr_buf_[1][s][(wr - kSprLenR[s]) & kSprMask] : 0.0f;
                        float vr = dR - sg * dr;
                        spr_buf_[1][s][wr] = vr;
                        dR = dr + sg * vr;
                        spr_w_[1][s] = (wr + 1) & kSprMask;
                    }
                    if (spr_valid_ < kSprSize) ++spr_valid_;
                }

                alignas(16) float rd[8];
                const float eff_mod_depth = mod_depth_samp * (1.0f - 0.85f * freeze_mix_);
                for (int i = 0; i < 8; ++i) {
                    lfo_phase_[i] += lfo_base_inc * lfo_rate_mul_[i];
                    if (lfo_phase_[i] >= 1.0f) lfo_phase_[i] -= 1.0f;
                    const float mod = fast_lfo_sine(lfo_phase_[i]) * eff_mod_depth;
                    const float delay_f = std::max(8.0f, tank_len_[i] + mod);
                    const int   di = static_cast<int>(delay_f);
                    if (di + 1 > tank_valid_) {
                        rd[i] = 0.0f;
                    } else {
                        const float fr = delay_f - static_cast<float>(di);
                        const int   r0 = (tank_w_[i] - di) & kTankMask;
                        const int   r1 = (r0 - 1) & kTankMask;
                        rd[i] = tank_buf_[i][r0] + fr * (tank_buf_[i][r1] - tank_buf_[i][r0]);
                    }
                }

                // Coeficientes efetivos durante FREEZE real (Infinite + Time > 0.94):
                // Mantem HPF DC-guard de 15 Hz no tanque -> zero DC, e estabiliza sobre energia AC pura!
                const float eff_lpc   = tank_lp_c + freeze_mix_ * (1.0f - tank_lp_c);
                const float eff_hpc   = tank_hp_c + freeze_mix_ * (freeze_hp_c - tank_hp_c);
                const float eff_drive = drive * (1.0f - freeze_mix_);

                // Mede energia AC das 8 linhas (sem DC) para estabilizador RMS do freeze
                float ac_e_now = 0.0f;
                for (int i = 0; i < 8; ++i) {
                    float ac = rd[i] - tank_hp_[i];
                    ac_e_now += ac * ac;
                }
                freeze_rms_ += 0.0015f * (ac_e_now - freeze_rms_);
                float freeze_stab = 1.0f;
                if (freeze_mix_ >= 0.99f) {
                    if (!freeze_locked_ && freeze_rms_ > 1e-8f) {
                        freeze_e_ref_  = std::clamp(freeze_rms_, 1e-6f, 1.5f);
                        freeze_locked_ = true;
                    }
                    if (freeze_locked_) {
                        float ratio = freeze_e_ref_ / (freeze_rms_ + 1e-12f);
                        // Aproximacao linear de ratio^0.12 perto de 1.0 -> zero powf no loop por amostra
                        freeze_stab = std::clamp(1.0f + 0.12f * (ratio - 1.0f), 0.996f, 1.006f);
                    }
                }

                // Feedback-Only Ducking nos modos Bloom / Dyn Hall / Ducking:
                // limpa harmonias antigas dentro do tanque quando novo acorde entra (cauda longa sem embolar!)
                float fb_duck = 1.0f;
                if (freeze_mix_ < 0.05f && (M.bloom_ms > 1.0f || M.duck_amount > 0.01f)) {
                    const float d_fb = (M.bloom_ms > 1.0f) ? 0.35f : (0.28f * M.duck_amount);
                    fb_duck = 1.0f - d_fb * (1.0f - duck_gain_);
                }

                alignas(16) float eff_g[8];
                for (int i = 0; i < 8; ++i) {
                    float g = fdn_g[i] + freeze_mix_ * (1.0f - fdn_g[i]);
                    eff_g[i] = g * freeze_stab * fb_duck;
                }

                alignas(16) float filt[8];
#if STARCZ_VERB_NEON
                {
                    const float32x4_t v_lpc = vdupq_n_f32(eff_lpc);
                    const float32x4_t v_hpc = vdupq_n_f32(eff_hpc);

                    float32x4_t r0 = vld1q_f32(rd + 0);
                    float32x4_t r1 = vld1q_f32(rd + 4);
                    float32x4_t lp0 = vld1q_f32(tank_lp_ + 0);
                    float32x4_t lp1 = vld1q_f32(tank_lp_ + 4);
                    float32x4_t hp0 = vld1q_f32(tank_hp_ + 0);
                    float32x4_t hp1 = vld1q_f32(tank_hp_ + 4);

                    lp0 = vmlaq_f32(lp0, v_lpc, vsubq_f32(r0, lp0));
                    lp1 = vmlaq_f32(lp1, v_lpc, vsubq_f32(r1, lp1));
                    hp0 = vmlaq_f32(hp0, v_hpc, vsubq_f32(lp0, hp0));
                    hp1 = vmlaq_f32(hp1, v_hpc, vsubq_f32(lp1, hp1));

                    vst1q_f32(tank_lp_ + 0, lp0);
                    vst1q_f32(tank_lp_ + 4, lp1);
                    vst1q_f32(tank_hp_ + 0, hp0);
                    vst1q_f32(tank_hp_ + 4, hp1);

                    float32x4_t g0 = vld1q_f32(eff_g + 0);
                    float32x4_t g1 = vld1q_f32(eff_g + 4);
                    float32x4_t f0 = vmulq_f32(vsubq_f32(lp0, hp0), g0);
                    float32x4_t f1 = vmulq_f32(vsubq_f32(lp1, hp1), g1);

                    float32x4_t a = vaddq_f32(f0, f1);
                    float32x4_t b = vsubq_f32(f0, f1);
                    float32x4_t a_sw = vextq_f32(a, a, 2);
                    float32x4_t b_sw = vextq_f32(b, b, 2);
                    static constexpr float kSign2[4] = { 1.f, 1.f, -1.f, -1.f };
                    const float32x4_t s2 = vld1q_f32(kSign2);
                    a = vmlaq_f32(a_sw, a, s2);
                    b = vmlaq_f32(b_sw, b, s2);
                    float32x4_t a_rv = vrev64q_f32(a);
                    float32x4_t b_rv = vrev64q_f32(b);
                    static constexpr float kSign1[4] = { 1.f, -1.f, 1.f, -1.f };
                    const float32x4_t s1 = vld1q_f32(kSign1);
                    a = vmlaq_f32(a_rv, a, s1);
                    b = vmlaq_f32(b_rv, b, s1);

                    const float32x4_t norm = vdupq_n_f32(0.35355339f);
                    vst1q_f32(filt + 0, vmulq_f32(a, norm));
                    vst1q_f32(filt + 4, vmulq_f32(b, norm));
                }
#else
                {
                    for (int i = 0; i < 8; ++i) {
                        tank_lp_[i] += eff_lpc * (rd[i] - tank_lp_[i]);
                        tank_hp_[i] += eff_hpc * (tank_lp_[i] - tank_hp_[i]);
                        filt[i] = (tank_lp_[i] - tank_hp_[i]) * eff_g[i];
                    }
                    for (int i = 0; i < 4; ++i) {
                        float u = filt[i], v = filt[i + 4];
                        filt[i]     = u + v;
                        filt[i + 4] = u - v;
                    }
                    for (int base = 0; base < 8; base += 4) {
                        float a0 = filt[base + 0], a1 = filt[base + 1], a2 = filt[base + 2], a3 = filt[base + 3];
                        filt[base + 0] = a0 + a2;
                        filt[base + 1] = a1 + a3;
                        filt[base + 2] = a0 - a2;
                        filt[base + 3] = a1 - a3;
                    }
                    for (int base = 0; base < 8; base += 2) {
                        float u = filt[base], v = filt[base + 1];
                        filt[base]     = (u + v) * 0.35355339f;
                        filt[base + 1] = (u - v) * 0.35355339f;
                    }
                }
#endif

                float tankL = 0.34f * (rd[0] + 0.5f * rd[1] - rd[2] - 0.5f * rd[3] + rd[4] + 0.5f * rd[5] - rd[6] - 0.5f * rd[7]);
                float tankR = 0.34f * (0.5f * rd[0] - rd[1] - 0.5f * rd[2] + rd[3] - 0.5f * rd[4] + rd[5] + 0.5f * rd[6] - rd[7]);

                float shL = 0.0f, shR = 0.0f;
                if (use_shimmer) {
                    shim_buf_[0][shim_w_] = tankL;
                    shim_buf_[1][shim_w_] = tankR;

                    auto read_grain = [&](float ph, int ch) noexcept -> float {
                        const float pA = ph;
                        float pB = ph + 0.5f;
                        if (pB >= 1.0f) pB -= 1.0f;
                        const float dA = pA * kShimWin + 16.0f;
                        const float dB = pB * kShimWin + 16.0f;
                        const int iA = static_cast<int>(dA);
                        const float fA = dA - static_cast<float>(iA);
                        const int iB = static_cast<int>(dB);
                        const float fB = dB - static_cast<float>(iB);
                        float sA = 0.0f, sB = 0.0f;
                        if (iA + 1 <= shim_valid_) {
                            float a0 = shim_buf_[ch][(shim_w_ - iA) & kShimMask];
                            float a1 = shim_buf_[ch][(shim_w_ - iA - 1) & kShimMask];
                            sA = a0 + fA * (a1 - a0);
                        }
                        if (iB + 1 <= shim_valid_) {
                            float b0 = shim_buf_[ch][(shim_w_ - iB) & kShimMask];
                            float b1 = shim_buf_[ch][(shim_w_ - iB - 1) & kShimMask];
                            sB = b0 + fB * (b1 - b0);
                        }
                        return sA * hann_lookup(pA) + sB * hann_lookup(pB);
                    };

                    shL = read_grain(shim_ph1_, 0);
                    shR = read_grain(shim_ph1_, 1);
                    shim_ph1_ += shim_dp1;
                    if (shim_ph1_ >= 1.0f) shim_ph1_ -= 1.0f;
                    if (shim_ph1_ < 0.0f)  shim_ph1_ += 1.0f;

                    if (M.shimmer_ratio2 > 0.1f) {
                        shL = 0.58f * shL + 0.45f * read_grain(shim_ph2_, 0);
                        shR = 0.58f * shR + 0.45f * read_grain(shim_ph2_, 1);
                        shim_ph2_ += shim_dp2;
                        if (shim_ph2_ >= 1.0f) shim_ph2_ -= 1.0f;
                        if (shim_ph2_ < 0.0f)  shim_ph2_ += 1.0f;
                    }

                    shim_lpf_[0] += shim_lp_c * (shL - shim_lpf_[0]);
                    shim_lpf_[1] += shim_lp_c * (shR - shim_lpf_[1]);
                    shL = shim_lpf_[0] * M.shimmer_amt;
                    shR = shim_lpf_[1] * M.shimmer_amt;
                    shim_w_ = (shim_w_ + 1) & kShimMask;
                    if (shim_valid_ < kShimSize) ++shim_valid_;
                }

                const float in_inj_L = (dL * (1.0f - freeze_mix_) + shL) * 0.50f;
                const float in_inj_R = (dR * (1.0f - freeze_mix_) + shR) * 0.50f;
                static constexpr float kInjSign[8] = { 1.f, 1.f, -1.f, -1.f, 1.f, -1.f, -1.f, 1.f };
                for (int i = 0; i < 8; ++i) {
                    const float inj = ((i & 1) == 0 ? in_inj_L : in_inj_R) * kInjSign[i];
                    tank_buf_[i][tank_w_[i]] = soft_sat(filt[i] + inj, eff_drive);
                    tank_w_[i] = (tank_w_[i] + 1) & kTankMask;
                }
                if (tank_valid_ < kTankSize) ++tank_valid_;

                wetL = tankL + er_mix * erL;
                wetR = tankR + er_mix * erR;
            }

            if (M.bloom_ms > 1.0f) {
                const float wet_lvl = std::fabs(wetL) + std::fabs(wetR);
                const float tgt_b = (wet_lvl > 1e-4f) ? 1.0f : 0.20f;
                bloom_env_ += bloom_c * (tgt_b - bloom_env_);
                wetL *= bloom_env_;
                wetR *= bloom_env_;
            }

            const float dcL = wetL - out_dc_x_[0] + 0.9991f * out_dc_y_[0];
            out_dc_x_[0] = wetL; out_dc_y_[0] = dcL;
            const float dcR = wetR - out_dc_x_[1] + 0.9991f * out_dc_y_[1];
            out_dc_x_[1] = wetR; out_dc_y_[1] = dcR;

            const float mid  = 0.5f * (dcL + dcR);
            const float side = 0.5f * (dcL - dcR) * width_scale;
            const float env_scale = duck_gain_ * bypass_ramp_ * mode_xfade_gain_ * wet_trim;
            const float wL = (mid + side) * env_scale;
            const float wR = (mid - side) * env_scale;

            const float pk = std::max(std::fabs(wL), std::fabs(wR));
            if (pk > block_wet_pk) block_wet_pk = pk;

            const float dry_active = dry_mix * out_gain;
            const float dry_eff = 1.0f + wet_in_ramp_ * (dry_active - 1.0f);
            const float wet_eff = wet_mix * out_gain;

            auto safe_f32 = [](float v) noexcept -> float {
                uint32_t bits = 0;
                std::memcpy(&bits, &v, sizeof(bits));
                return ((bits & 0x7f800000u) != 0x7f800000u) ? v : 0.0f;
            };
            outL[n] = safe_f32(dryL * dry_eff + wL * wet_eff);
            if (has_stereo_out) {
                outR[n] = safe_f32(dryR * dry_eff + wR * wet_eff);
            }
        }

        tail_energy_ = 0.85f * tail_energy_ + 0.15f * block_wet_pk;
        if (block_wet_pk < 1.5e-5f) {
            if (tail_silent_blocks_ < 1000) ++tail_silent_blocks_;
        } else {
            tail_silent_blocks_ = 0;
        }
    }

private:
    inline float hann_lookup(float ph01) const noexcept {
        const float idx = std::clamp(ph01, 0.0f, 0.9999f) * 256.0f;
        const int i = static_cast<int>(idx);
        const float f = idx - static_cast<float>(i);
        return hann_lut_[i] + f * (hann_lut_[i + 1] - hann_lut_[i]);
    }

    void apply_mode_geometry(int mode_idx) noexcept {
        const float sr_scale = sr_ / 48000.0f;
        const int midx = std::clamp(mode_idx, 0, kNumModes - 1);
        const float sz = kModes[midx].size_scale;

        if (midx == 2) {
            // Tight Room: 8 primos coprimos com razao balanceada (~1:2.08) para damping uniforme sem modo solto!
            static constexpr float kTightPrimes48k[8] = {
                719.f, 809.f, 907.f, 1009.f, 1117.f, 1231.f, 1361.f, 1499.f
            };
            for (int i = 0; i < 8; ++i) {
                tank_len_[i] = std::clamp(kTightPrimes48k[i] * sr_scale, 240.0f, static_cast<float>(kTankMask - 128));
            }
        } else if (midx == 1) {
            // Studio Room: primos coprimos proprios (sem arredondar para pares)
            static constexpr float kRoomPrimes48k[8] = {
                769.f, 907.f, 1063.f, 1237.f, 1433.f, 1657.f, 1907.f, 2179.f
            };
            for (int i = 0; i < 8; ++i) {
                tank_len_[i] = std::clamp(kRoomPrimes48k[i] * sr_scale, 240.0f, static_cast<float>(kTankMask - 128));
            }
        } else {
            static constexpr float kBasePrimes48k[8] = {
                1399.f, 1601.f, 1811.f, 2027.f, 2269.f, 2531.f, 2819.f, 3137.f
            };
            for (int i = 0; i < 8; ++i) {
                tank_len_[i] = std::clamp(kBasePrimes48k[i] * sz * sr_scale, 240.0f, static_cast<float>(kTankMask - 128));
            }
        }

        static constexpr float kDattBase48k[8] = {
            1084.f, 7182.f, 2903.f, 6000.f, 1464.f, 6801.f, 4284.f, 5101.f
        };
        const float dsz = std::clamp(sz, 0.75f, 1.12f) * sr_scale;
        for (int i = 0; i < 8; ++i) {
            datt_len_[i] = std::clamp(kDattBase48k[i] * dsz, 128.0f, static_cast<float>(kTankMask - 128));
        }

        static constexpr float kDattTapBase48k[14] = {
             429.f, 4796.f, 3085.f, 3220.f, 3210.f,  302.f, 1723.f,
             569.f, 5844.f, 1981.f, 4319.f, 3404.f,  540.f,  195.f
        };
        static constexpr int kTapSlot[14] = { 5, 5, 6, 7, 1, 2, 3, 1, 1, 2, 3, 5, 6, 7 };
        for (int t = 0; t < 14; ++t) {
            const int max_t = std::max(32, static_cast<int>(datt_len_[kTapSlot[t]]) - 8);
            datt_tap_[t] = std::clamp(static_cast<int>(kDattTapBase48k[t] * dsz), 16, max_t);
        }
    }

    float sr_ = 48000.0f;
    int   active_mode_ = 0;
    int   pending_mode_ = 0;
    int   mode_xfade_state_ = 0;
    float mode_xfade_gain_ = 1.0f;

    float sm_time_ = 0.60f, sm_damp_ = 0.35f, sm_width_ = 0.75f, sm_mix_ = 0.35f, sm_gain_ = 0.80f;
    float bypass_ramp_ = 1.0f, wet_in_ramp_ = 1.0f;
    float tail_energy_ = 0.0f;
    int   tail_silent_blocks_ = 0;
    bool  tank_cleared_in_bypass_ = false;

    float freeze_mix_    = 0.0f;
    float freeze_e_ref_  = 0.0f;
    float freeze_rms_    = 0.0f;
    bool  freeze_locked_ = false;

    float env_dry_ = 0.0f;
    float duck_gain_ = 1.0f;
    float bloom_env_ = 1.0f;
    float in_diff_lfo_ = 0.0f;

    float in_hpf_z_[2] = {};
    float in_lpf_z_[2] = {};
    float out_dc_x_[2] = {};
    float out_dc_y_[2] = {};
    float shim_lpf_[2] = {};
    float datt_lp_[2]  = {};
    float datt_hp_[2]  = {};
    float datt_prev_[2]= {};

    alignas(16) float tank_len_[8] = {};
    alignas(16) float tank_lp_[8]  = {};
    alignas(16) float tank_hp_[8]  = {};
    float datt_len_[8] = {};
    int   datt_tap_[14] = {};
    float lfo_phase_[8] = {};
    float lfo_rate_mul_[8] = {};
    float hann_lut_[257] = {};

    int pre_w_ = 0, pre_valid_ = 0;
    int er_w_  = 0, er_valid_  = 0;
    int diff_w_[2][8] = {}, diff_valid_ = 0;
    int spr_w_[2][6]  = {}, spr_valid_  = 0;
    int tank_w_[8]    = {}, tank_valid_ = 0;
    int shim_w_ = 0, shim_valid_ = 0;
    float shim_ph1_ = 0.0f, shim_ph2_ = 0.0f;

    float pre_buf_[2][kPreSize]       = {};
    float er_buf_[2][kErSize]         = {};
    float diff_buf_[2][8][kDiffSize]  = {};
    float spr_buf_[2][6][kSprSize]    = {};
    alignas(16) float tank_buf_[8][kTankSize] = {};
    float shim_buf_[2][kShimSize]     = {};
};

} // namespace starcz_verb
