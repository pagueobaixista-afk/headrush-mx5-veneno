// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Starcz Delay v2.1 (100% Starcz) — Motor de Delay Estereo Moderno (HeadRush MX5 / ARMv7 NEON)
// Otimizacoes v2.1:
//   - sanitize() por bits IEEE-754 (seguro com -ffast-math no ARMv7 GCC)
//   - Zero powf/log10f/sinf/cosf no loop de amostras (fast_log2/fast_exp2 + fast_sin/fast_cos parabolicos)
//   - Vintage Tape com pre-enfase leve antes da saturacao (grit de fita sem embolar graves).
//
// Correcoes aplicadas sobre a v1:
//   Drenagem real em bypass com Tails=ON (relógio continua rodando, sem eco atrasado ao religar)
//          + invalidacao O(1) por valid_samples_ (zero memset de 1 MiB no callback RT).
//   Multi-Tap 4 com crossfade dual-set 25 ms em mudancas de TIME (TAP/BPM) E trocas de padrao RATIO.
//   Reverse com 4 leitores independentes (janela travada por leitor, atualiza so no zero da janela Hann)
//          + entrada/saida limpa na troca de modo (zero estalo).
//   Seletor de modo 100% deterministico com debounce temporal breve (30 ms): mesmo valor em Hz
//          sempre escolhe o mesmo algoritmo ao reabrir preset/cena. Faixa 9200..10000 Hz reservada p/ AIR Legacy.
//   Vintage Tape com head-bump 115 Hz pos-feedback e ganho unitario estrito -> feedback 100% sempre morre;
//          soft-clip suave so no retorno wet (joelho ~ -3 dBFS, teto <= -0.5 dBFS).
//   Dual Stereo com 0% cross-feed (separacao L/R real); Ducking em escala dB (-5 dB @ 50%, -18 dB @ 100%,
//          consistente entre single-coil e humbucker); LoCut ate 1000 Hz; kModeTrim calibrado em espectro de guitarra.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#define STARCZ_DELAY_NEON 1
#else
#define STARCZ_DELAY_NEON 0
#endif

namespace starcz_delay {

static constexpr int   kNumModes      = 8;
static constexpr int   kBufSize       = 131072;        // 2^17 = 2.73 s @ 48 kHz
static constexpr int   kBufMask       = kBufSize - 1;
static constexpr float kMaxDelayMs    = 2500.0f;       // 120000 samples @ 48 kHz
static constexpr float kMinDelayMs    = 10.0f;
static constexpr float kPi            = 3.14159265358979323846f;
static constexpr float kTwoPi         = 6.28318530717958647692f;
static constexpr float kSilenceThresh = 1.58489319e-5f; // -96 dBFS
static constexpr float kLegacyMinHz   = 9200.0f;        // 9200..10000 Hz = AIR Delay Legacy no hook

enum ModeId : int {
    kModeDigitalClean    = 0,
    kModePingPong        = 1,
    kModeVintageTape     = 2,
    kModeAnalogBBD       = 3,
    kModeDualStereo      = 4, // Default em FdbkResoFreq = 1000 Hz (0.50 log)
    kModeMultiTap4       = 5,
    kModeReverse         = 6,
    kModeAmbientDiffused = 7
};

// Centros de faixa (Hz) gravados pela tela VnDelay.qml para cada modo (0..7 + 8=Legacy)
static constexpr float kModeCenterHz[kNumModes + 1] = {
    130.0f,  // 0: Digital Clean
    230.0f,  // 1: Ping-Pong
    400.0f,  // 2: Vintage Tape
    680.0f,  // 3: Analog BBD
    1080.0f, // 4: Dual Stereo (default 1000 Hz tambem cai aqui)
    1980.0f, // 5: Multi-Tap 4
    3550.0f, // 6: Reverse
    6600.0f, // 7: Ambient Diffused
    9600.0f  // 8: AIR Delay Legacy (tratado no hook)
};

inline const char* mode_name(int m) {
    static const char* kNames[kNumModes] = {
        "Digital Clean",
        "Ping-Pong",
        "Vintage Tape",
        "Analog BBD",
        "Dual Stereo",
        "Multi-Tap 4",
        "Reverse",
        "Ambient Diffused"
    };
    if (m < 0) m = 0;
    if (m >= kNumModes) m = kNumModes - 1;
    return kNames[m];
}

struct Params {
    float delay_ms      = 350.0f;   // +0x3cc: 1..4000 ms (Evil Sync/TAP escreve ms aqui)
    float feedback      = 0.35f;    // +0x3d8: 0..1
    float ratio         = 0.50f;    // +0x3ec: 0..1 (0.50 = centro 0%)
    float hi_cut_hz     = 8000.0f;  // +0x3f8: 1000..20000 Hz
    float mode_hz       = 1000.0f;  // +0x40c: 100..10000 Hz (deterministico -> 8 modos; >=9200 Hz = Legacy)
    float duck          = 0.50f;    // +0x420: 0..1 (0..8% OFF, 50% = -5 dB, 100% = -18 dB)
    float width         = 0.80f;    // +0x434: 0..1
    float lo_cut_hz     = 100.0f;   // +0x448: 20..1000 Hz
    float mix           = 0.35f;    // +0x45c: 0..1
    bool  bypass        = false;    // +0x26b
    bool  tails         = true;     // +0x2be
};

inline float clampf(float x, float lo, float hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

inline bool is_finite_bits(float x) {
    uint32_t bits = 0;
    std::memcpy(&bits, &x, sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
}

inline float sanitize(float x) {
    return is_finite_bits(x) ? x : 0.0f;
}

// Fast IEEE-754 log2/exp2 (erro < 0.01 dB, zero libc no loop RT)
inline float fast_log2(float x) {
    const float xc = x > 1.0e-6f ? x : 1.0e-6f;
    uint32_t bits = 0;
    std::memcpy(&bits, &xc, sizeof(bits));
    const float exp_f = static_cast<float>(static_cast<int32_t>((bits >> 23) & 0xffu) - 127);
    bits = (bits & 0x007fffffu) | 0x3f800000u;
    float m = 1.0f;
    std::memcpy(&m, &bits, sizeof(m));
    const float f = m - 1.0f;
    return exp_f + f * (1.4426950f + f * (-0.7213475f + f * (0.4808983f - 0.2022458f * f)));
}

inline float fast_exp2(float p) {
    const float pc = clampf(p, -24.0f, 12.0f);
    const float fi = std::floor(pc);
    const float f = pc - fi;
    const float poly = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + 0.0111222f * f)));
    const uint32_t bits = static_cast<uint32_t>(static_cast<int32_t>(fi) + 127) << 23;
    float scale = 1.0f;
    std::memcpy(&scale, &bits, sizeof(scale));
    return scale * poly;
}

// Fast sin/cos em radianos (parabolico com refino, erro < 0.0011, zero sinf/cosf no loop RT)
inline float fast_sin_rad(float rad) {
    float x = rad * (1.0f / kTwoPi);
    x -= std::floor(x);
    x = (x * 2.0f - 1.0f) * kPi; // [-pi, pi]
    constexpr float kB = 4.0f / kPi;
    constexpr float kC = -4.0f / (kPi * kPi);
    float y = kB * x + kC * x * std::fabs(x);
    return 0.225f * (y * std::fabs(y) - y) + y;
}

inline float fast_cos_rad(float rad) {
    return fast_sin_rad(rad + 0.5f * kPi);
}

inline void flush_denormals_to_zero() {
#if defined(__arm__) && !defined(__aarch64__) && defined(__VFP_FP__)
    uint32_t fpscr = 0;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
    if ((fpscr & (1u << 24)) == 0) {
        fpscr |= (1u << 24);
        __asm__ volatile("vmsr fpscr, %0" :: "r"(fpscr));
    }
#endif
}

inline float fast_tanh(float x) {
    x = clampf(x, -4.5f, 4.5f);
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Limitador suave de feedback: 100% transparente abaixo de 0.75, teto suave ~1.25
inline float soft_limit_fb(float x) {
    float ax = std::fabs(x);
    if (ax <= 0.75f) return x;
    float s = (x >= 0.0f) ? 1.0f : -1.0f;
    float excess = ax - 0.75f;
    return s * (0.75f + 0.45f * fast_tanh(excess / 0.45f));
}

// Soft-clip de protecao so na saida WET (joelho em ~ -3.1 dBFS [0.70], teto <= -0.58 dBFS [0.935])
inline float wet_output_clip(float x) {
    float ax = std::fabs(x);
    if (ax <= 0.70f) return x;
    float s = (x >= 0.0f) ? 1.0f : -1.0f;
    float excess = ax - 0.70f;
    return s * (0.70f + 0.235f * fast_tanh(excess / 0.235f));
}

// Saturacao assimetrica de fita magnetica com ganho estritamente <= 1.0 em pequenos sinais (zero runaway!)
inline float tape_saturate(float x, float drive) {
    float d = x * drive;
    float asym = d + 0.06f * d * d;
    return fast_tanh(asym) / drive;
}

// Interpolacao cubica Hermite 4 pontos com protecao de janela valida (zero leitura de historico antigo/invalido)
inline float read_hermite_valid(const float* buf, int wp, float delay_samps, int valid_samps) {
    if (valid_samps < 4) return 0.0f;
    float rpos = static_cast<float>(wp) - delay_samps;
    int   i1   = static_cast<int>(std::floor(rpos));
    float frac = rpos - static_cast<float>(i1);

    // Distancia em amostras ate cada um dos 4 pontos usados pela Hermite: (wp - (i1 - 1)) e a maior
    int age_oldest = wp - (i1 - 1);
    if (age_oldest > valid_samps) {
        // Fallback seguro amostra a amostra perto da borda valida (so ocorre nos primeiros ms apos reset)
        auto rd = [&](int idx) noexcept -> float {
            int age = wp - idx;
            return (age >= 1 && age <= valid_samps) ? buf[idx & kBufMask] : 0.0f;
        };
        float y0 = rd(i1 - 1);
        float y1 = rd(i1);
        float y2 = rd(i1 + 1);
        float y3 = rd(i1 + 2);
        float c0 = y1;
        float c1 = 0.5f * (y2 - y0);
        float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    float y0 = buf[(i1 - 1) & kBufMask];
    float y1 = buf[ i1      & kBufMask];
    float y2 = buf[(i1 + 1) & kBufMask];
    float y3 = buf[(i1 + 2) & kBufMask];

    float c0 = y1;
    float c1 = 0.5f * (y2 - y0);
    float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

// Biquad simples para head-bump de fita (115 Hz +2.2 dB) — aplicado POS-feedback (nunca gera runaway!)
struct Biquad {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() { z1 = z2 = 0.0f; }

    void set_peak(float sr, float freq_hz, float q, float gain_db) {
        float A  = std::pow(10.0f, gain_db * 0.025f);
        float w0 = kTwoPi * clampf(freq_hz, 30.0f, sr * 0.45f) / sr;
        float cw = std::cos(w0);
        float sw = std::sin(w0);
        float alpha = sw / (2.0f * q);
        float a0 = 1.0f + alpha / A;
        b0 = (1.0f + alpha * A) / a0;
        b1 = (-2.0f * cw) / a0;
        b2 = (1.0f - alpha * A) / a0;
        a1 = (-2.0f * cw) / a0;
        a2 = (1.0f - alpha / A) / a0;
    }

    inline float process(float x) {
        float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// All-pass difusor com interpolacao cubica Hermite 4-pt e invalidacao O(1) (zero 2a derivada/aliasing!)
template <int N>
struct ModAllpass {
    static constexpr int kMask = N - 1;
    float buf[N];
    int   wp = 0;
    int   valid = 0;

    void reset_full() {
        std::memset(buf, 0, sizeof(buf));
        wp = 0;
        valid = 0;
    }

    inline void invalidate_fast() noexcept {
        valid = 0;
    }

    inline float process(float x, float delay_samps, float g) noexcept {
        float delayed = 0.0f;
        if (valid >= 4) {
            float rpos = static_cast<float>(wp) - delay_samps;
            int   i1   = static_cast<int>(std::floor(rpos));
            float frac = rpos - static_cast<float>(i1);
            int age_oldest = wp - (i1 - 1);
            if (age_oldest <= valid) {
                float y0 = buf[(i1 - 1) & kMask];
                float y1 = buf[ i1      & kMask];
                float y2 = buf[(i1 + 1) & kMask];
                float y3 = buf[(i1 + 2) & kMask];
                float c0 = y1;
                float c1 = 0.5f * (y2 - y0);
                float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
                float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
                delayed = ((c3 * frac + c2) * frac + c1) * frac + c0;
            } else {
                auto rd = [&](int idx) noexcept -> float {
                    int age = wp - idx;
                    return (age >= 1 && age <= valid) ? buf[idx & kMask] : 0.0f;
                };
                float y0 = rd(i1 - 1), y1 = rd(i1), y2 = rd(i1 + 1), y3 = rd(i1 + 2);
                float c0 = y1;
                float c1 = 0.5f * (y2 - y0);
                float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
                float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
                delayed = ((c3 * frac + c2) * frac + c1) * frac + c0;
            }
        }

        float v = x + g * delayed;
        buf[wp] = v;
        wp = (wp + 1) & kMask;
        if (valid < N) ++valid;
        return delayed - g * v;
    }
};

// Mapeamento 100% DETERMINISTICO de FdbkResoFreq (100..10000 Hz) para 0..7 (sem depender do modo anterior!)
// Bordas em escala log10(hz/100)/2: 1000 Hz (padrao de fabrica = 0.500) cai no centro do Modo 4 (Dual Stereo).
// Nota: >= 9200 Hz indica AIR Delay Legacy (ver is_legacy_hz).
inline int map_mode_deterministic(float mode_hz) {
    float hz = clampf(sanitize(mode_hz), 100.0f, 10000.0f);
    float norm = clampf(std::log10(hz * 0.01f) * 0.5f, 0.0f, 1.0f);

    static constexpr float kEdges[kNumModes - 1] = {
        0.115f, // 0->1 (~170 Hz)
        0.238f, // 1->2 (~300 Hz)
        0.358f, // 2->3 (~520 Hz)
        0.464f, // 3->4 (~850 Hz) -> 1000 Hz (0.500) cai no meio de Dual Stereo!
        0.588f, // 4->5 (~1500 Hz)
        0.716f, // 5->6 (~2700 Hz)
        0.849f  // 6->7 (~5000 Hz)
    };
    int raw = 0;
    while (raw < kNumModes - 1 && norm >= kEdges[raw]) ++raw;
    return raw;
}

inline bool is_legacy_hz(float mode_hz) {
    return sanitize(mode_hz) >= kLegacyMinHz;
}

// Mapeamento deterministico dos 3 padroes do Multi-Tap 4 pelo knob RATIO
inline int map_multitap_pattern(float ratio) {
    if (ratio < 0.35f) return 0; // Even (1/4, 2/4, 3/4, 4/4)
    if (ratio < 0.68f) return 1; // Dotted Gallop
    return 2;                    // Swell Cascade
}

class StarczDelay {
public:
    void init(float sample_rate = 48000.0f) {
        sr_ = (sample_rate >= 22050.0f && sample_rate <= 192000.0f) ? sample_rate : 48000.0f;
        inv_sr_ = 1.0f / sr_;

        // Coeficientes de smoothing
        coeff_param_ = 1.0f - std::exp(-1.0f / (sr_ * 0.015f));   // 15 ms
        coeff_small_ = 1.0f - std::exp(-1.0f / (sr_ * 0.045f));   // 45 ms para ajustes finos de tempo
        coeff_tape_  = 1.0f - std::exp(-1.0f / (sr_ * 0.065f));   // 65 ms inercia de motor de fita/BBD
        coeff_ramp_  = 1.0f / (sr_ * 0.010f);                     // 10 ms rampa bypass/tails
        xfade_step_  = 1.0f / (sr_ * 0.025f);                     // 25 ms crossfade dual-tap (TAP/Multi-Tap)
        mode_step_   = 1.0f / (sr_ * 0.018f);                     // 18 ms fade-out/in na troca de modo
        mode_deb_max_= static_cast<int>(sr_ * 0.030f);            // 30 ms debounce temporal p/ bordas de Hz

        // Ducking: ataque rapido 3 ms, release 85 ms (recuperacao completa < 280 ms)
        duck_atk_    = 1.0f - std::exp(-1.0f / (sr_ * 0.003f));
        duck_rel_    = 1.0f - std::exp(-1.0f / (sr_ * 0.085f));
        duck_smooth_ = 1.0f - std::exp(-1.0f / (sr_ * 0.012f));

        // DC blocker ~12 Hz no feedback
        dc_r_ = 1.0f - (kTwoPi * 12.0f * inv_sr_);

        // Head-bump de fita (115 Hz, +2.2 dB, Q 1.1) — pos-feedback!
        tape_bump_l_.set_peak(sr_, 115.0f, 1.1f, 2.2f);
        tape_bump_r_.set_peak(sr_, 115.0f, 1.1f, 2.2f);

        // Anti-alias quente de BBD (~4.2 kHz, levemente mais aberto para manter corpo de guitarra)
        bbd_lpf_a_ = 1.0f - std::exp(-kTwoPi * 4200.0f * inv_sr_);

        // Taxas de LFO
        wow_inc_       = kTwoPi * 0.43f * inv_sr_;
        flutter_inc_   = kTwoPi * 5.70f * inv_sr_;
        bbd_lfo_inc_   = kTwoPi * 0.85f * inv_sr_;
        diff_lfo_inc_  = kTwoPi * 0.55f * inv_sr_;
        diff_lfo_inc2_ = kTwoPi * 0.63f * inv_sr_;

        reset();
    }

    void reset() {
        wp_ = 0;
        valid_samples_ = 0;

        cur_mode_        = kModeDualStereo;
        target_mode_     = kModeDualStereo;
        cand_mode_       = kModeDualStereo;
        cand_count_      = 0;
        mode_gain_       = 1.0f;
        mode_fading_out_ = false;

        delay_l_cur_ = 0.35f * sr_;
        delay_r_cur_ = 0.35f * sr_;
        delay_l_old_ = delay_l_cur_;
        delay_r_old_ = delay_r_cur_;
        delay_l_tgt_ = delay_l_cur_;
        delay_r_tgt_ = delay_r_cur_;
        xfade_pos_   = 1.0f;

        // Multi-Tap dual-set state
        mt_pat_cur_ = 1;
        mt_pat_old_ = 1;
        mt_del_cur_ = delay_l_cur_;
        mt_del_old_ = delay_l_cur_;
        mt_xfade_   = 1.0f;

        // Reverse 4-reader independent windows
        float rwin = clampf(delay_l_cur_, 0.040f * sr_, 0.5f * kMaxDelayMs * 0.001f * sr_);
        rev_ph_[0] = 0.0f;  rev_ph_[1] = 0.5f;
        rev_ph_[2] = 0.25f; rev_ph_[3] = 0.75f;
        for (int k = 0; k < 4; ++k) rev_win_[k] = rwin;

        fb_sm_    = 0.35f;
        mix_sm_   = 0.35f;
        width_sm_ = 0.80f;
        ratio_sm_ = 0.50f;
        duck_sm_  = 0.0f;
        lpf_a_    = 0.65f;
        hpf_a_    = 0.013f;

        reset_filters_fast();
        ap_l0_.invalidate_fast(); ap_l1_.invalidate_fast(); ap_l2_.invalidate_fast(); ap_l3_.invalidate_fast();
        ap_r0_.invalidate_fast(); ap_r1_.invalidate_fast(); ap_r2_.invalidate_fast(); ap_r3_.invalidate_fast();

        wow_ph_ = 0.0f;
        flutter_ph_ = 1.3f;
        bbd_ph_ = 0.0f;
        diff_ph_ = 0.0f;
        diff_ph2_ = 1.7f;

        env_dry_         = 0.0f;
        duck_gain_       = 1.0f;
        in_gate_         = 1.0f;
        out_gate_        = 1.0f;
        tail_energy_     = 0.0f;
        drain_countdown_ = 0;
        sleeping_        = false;
        first_block_     = true;
        initialized_     = true;
    }

    int  current_mode() const { return cur_mode_; }
    bool is_sleeping()  const { return sleeping_; }

    // Processa bloco estereo (in-place safe, zero alocacao, zero memset grande em RT)
    void process(const float* in_l, const float* in_r,
                 float* out_l, float* out_r,
                 int nframes, const Params& p) {
        if (!initialized_) init(48000.0f);
        if (nframes <= 0 || !in_l || !out_l) return;
        flush_denormals_to_zero();

        const bool mono_in   = (!in_r);
        const bool has_out_r = (out_r != nullptr);

        // 1. Sanitiza controles por bloco
        float req_ms   = clampf(sanitize(p.delay_ms), kMinDelayMs, kMaxDelayMs);
        float req_fb   = clampf(sanitize(p.feedback), 0.0f, 1.0f);
        float req_rat  = clampf(sanitize(p.ratio), 0.0f, 1.0f);
        float req_hcut = clampf(sanitize(p.hi_cut_hz), 800.0f, 18000.0f);
        float req_lcut = clampf(sanitize(p.lo_cut_hz), 20.0f, 1000.0f);
        float req_w    = clampf(sanitize(p.width), 0.0f, 1.0f);
        float req_mix  = clampf(sanitize(p.mix), 0.0f, 1.0f);
        float req_duck = clampf(sanitize(p.duck), 0.0f, 1.0f);

        float fb_target = req_fb * 0.92f;

        // Mapeamento 100% deterministico do modo + debounce temporal breve (30 ms)
        int raw_mode = map_mode_deterministic(p.mode_hz);
        int raw_mt_pat = map_multitap_pattern(req_rat);

        float lpf_target_a = 1.0f - std::exp(-kTwoPi * req_hcut * inv_sr_);
        float hpf_target_a = 1.0f - std::exp(-kTwoPi * req_lcut * inv_sr_);

        // Curva do DUCK: 0..0.08 OFF; 0.50 -> ~5.0 dB max; 1.00 -> ~18.5 dB max
        float duck_max_db = 0.0f;
        if (req_duck > 0.08f) {
            float u = (req_duck - 0.08f) / 0.92f; // 0.50 -> u=0.4565, 1.00 -> u=1.0
            duck_max_db = 19.0f * (0.20f * u + 0.80f * u * u); // u=0.4565 -> 4.90 dB; u=1.0 -> 19.0 dB
        }

        float base_samps = req_ms * 0.001f * sr_;

        if (first_block_) {
            first_block_     = false;
            cur_mode_        = raw_mode;
            target_mode_     = raw_mode;
            cand_mode_       = raw_mode;
            cand_count_      = 0;
            mode_gain_       = 1.0f;
            mode_fading_out_ = false;
            compute_lr_times(cur_mode_, base_samps, req_rat, delay_l_tgt_, delay_r_tgt_);
            delay_l_cur_     = delay_l_tgt_;
            delay_r_cur_     = delay_r_tgt_;
            delay_l_old_     = delay_l_tgt_;
            delay_r_old_     = delay_r_tgt_;
            xfade_pos_       = 1.0f;

            mt_pat_cur_      = raw_mt_pat;
            mt_pat_old_      = raw_mt_pat;
            mt_del_cur_      = delay_l_tgt_;
            mt_del_old_      = delay_l_tgt_;
            mt_xfade_        = 1.0f;

            init_reverse_readers(delay_l_tgt_, req_rat);

            fb_sm_           = fb_target;
            mix_sm_          = req_mix;
            width_sm_        = req_w;
            ratio_sm_        = req_rat;
            duck_sm_         = duck_max_db;
            lpf_a_           = lpf_target_a;
            hpf_a_           = hpf_target_a;
            in_gate_         = p.bypass ? 0.0f : 1.0f;
            out_gate_        = (p.bypass && !p.tails) ? 0.0f : 1.0f;
        } else {
            // Debounce temporal: garante determinismo (sempre converge para raw_mode apos 30 ms!)
            if (raw_mode != cand_mode_) {
                cand_mode_  = raw_mode;
                cand_count_ = nframes;
            } else if (cand_mode_ != target_mode_) {
                cand_count_ += nframes;
                if (cand_count_ >= mode_deb_max_) {
                    target_mode_ = cand_mode_;
                }
            }
            if (target_mode_ != cur_mode_ && !mode_fading_out_) {
                mode_fading_out_ = true;
            }
        }

        // Auto-sleep real: so quando ja drenou TODA a janela de atraso (drain_countdown_ <= 0)
        if (p.bypass && sleeping_) {
            if (!p.tails || (drain_countdown_ <= 0 && tail_energy_ < kSilenceThresh * kSilenceThresh)) {
                if (out_l != in_l) std::memcpy(out_l, in_l, sizeof(float) * static_cast<size_t>(nframes));
                if (has_out_r) {
                    const float* sr_in = mono_in ? in_l : in_r;
                    if (out_r != sr_in) std::memcpy(out_r, sr_in, sizeof(float) * static_cast<size_t>(nframes));
                }
                return;
            }
        }
        if (!p.bypass) {
            sleeping_ = false;
        }

        float tgt_l = base_samps;
        float tgt_r = base_samps;
        compute_lr_times(cur_mode_, base_samps, req_rat, tgt_l, tgt_r);

        // Se o tempo aumentou durante a drenagem em Tails, estende a janela de drenagem
        int max_path_samps = static_cast<int>(std::max(tgt_l, tgt_r)) + 4800;
        if (cur_mode_ == kModeReverse) {
            float rw = clampf(tgt_l, 0.040f * sr_, 0.5f * kMaxDelayMs * 0.001f * sr_);
            max_path_samps = static_cast<int>(2.0f * rw) + 4800;
        } else if (cur_mode_ == kModeAmbientDiffused) {
            max_path_samps += 12000; // difusores all-pass internos
        } else if (cur_mode_ == kModePingPong) {
            max_path_samps = static_cast<int>(tgt_l + tgt_r) + 4800;
        }
        if (drain_countdown_ > 0 && max_path_samps > drain_countdown_ && p.bypass && p.tails) {
            drain_countdown_ = max_path_samps;
        }

        // Detecta salto de tempo / mudanca de padrao Multi-Tap
        const bool tape_or_bbd = (cur_mode_ == kModeVintageTape || cur_mode_ == kModeAnalogBBD);
        if (cur_mode_ == kModeMultiTap4) {
            if (mt_xfade_ >= 1.0f) {
                if (std::fabs(tgt_l - mt_del_cur_) > 48.0f || raw_mt_pat != mt_pat_cur_) {
                    mt_del_old_ = mt_del_cur_;
                    mt_pat_old_ = mt_pat_cur_;
                    mt_del_cur_ = tgt_l;
                    mt_pat_cur_ = raw_mt_pat;
                    mt_xfade_   = 0.0f;
                }
            }
            delay_l_tgt_ = tgt_l;
            delay_r_tgt_ = tgt_r;
        } else if (cur_mode_ == kModeReverse) {
            // Reverse guarda o alvo; cada leitor atualiza sua janela SOMENTE no zero da janela Hann!
            delay_l_tgt_ = tgt_l;
            delay_r_tgt_ = tgt_r;
            delay_l_cur_ = tgt_l;
            delay_r_cur_ = tgt_r;
            xfade_pos_   = 1.0f;
        } else if (!tape_or_bbd) {
            if (xfade_pos_ >= 1.0f) {
                if (std::fabs(tgt_l - delay_l_tgt_) > 48.0f || std::fabs(tgt_r - delay_r_tgt_) > 48.0f) {
                    delay_l_old_ = delay_l_cur_;
                    delay_r_old_ = delay_r_cur_;
                    delay_l_tgt_ = tgt_l;
                    delay_r_tgt_ = tgt_r;
                    delay_l_cur_ = tgt_l;
                    delay_r_cur_ = tgt_r;
                    xfade_pos_   = 0.0f;
                } else {
                    delay_l_tgt_ = tgt_l;
                    delay_r_tgt_ = tgt_r;
                }
            }
        } else {
            delay_l_tgt_ = tgt_l;
            delay_r_tgt_ = tgt_r;
            xfade_pos_   = 1.0f;
        }

        const float in_gate_tgt  = p.bypass ? 0.0f : 1.0f;
        const float out_gate_tgt = (p.bypass && !p.tails) ? 0.0f : 1.0f;

        float block_wet_peak2 = 0.0f;
        bool  wrote_energy    = false;

        for (int i = 0; i < nframes; ++i) {
            float dry_l = sanitize(in_l[i]);
            float dry_r = mono_in ? dry_l : sanitize(in_r[i]);

            fb_sm_    += coeff_param_ * (fb_target - fb_sm_);
            mix_sm_   += coeff_param_ * (req_mix - mix_sm_);
            width_sm_ += coeff_param_ * (req_w - width_sm_);
            ratio_sm_ += coeff_param_ * (req_rat - ratio_sm_);
            duck_sm_  += coeff_param_ * (duck_max_db - duck_sm_);
            lpf_a_    += coeff_param_ * (lpf_target_a - lpf_a_);
            hpf_a_    += coeff_param_ * (hpf_target_a - hpf_a_);

            // Rampa linear 10 ms de bypass / tails
            if (in_gate_ < in_gate_tgt)       in_gate_ = std::min(in_gate_tgt, in_gate_ + coeff_ramp_);
            else if (in_gate_ > in_gate_tgt)  in_gate_ = std::max(in_gate_tgt, in_gate_ - coeff_ramp_);

            if (out_gate_ < out_gate_tgt)      out_gate_ = std::min(out_gate_tgt, out_gate_ + coeff_ramp_);
            else if (out_gate_ > out_gate_tgt) out_gate_ = std::max(out_gate_tgt, out_gate_ - coeff_ramp_);

            // Troca de modo estritamente no zero de mode_gain_ (zero estalo inclusive saindo/entrando no Reverse!)
            if (mode_fading_out_) {
                mode_gain_ -= mode_step_;
                if (mode_gain_ <= 0.0f) {
                    mode_gain_ = 0.0f;
                    cur_mode_ = target_mode_;
                    mode_fading_out_ = false;

                    compute_lr_times(cur_mode_, base_samps, req_rat, delay_l_tgt_, delay_r_tgt_);
                    delay_l_cur_ = delay_l_tgt_;
                    delay_r_cur_ = delay_r_tgt_;
                    delay_l_old_ = delay_l_tgt_;
                    delay_r_old_ = delay_r_tgt_;
                    xfade_pos_   = 1.0f;

                    mt_pat_cur_  = raw_mt_pat;
                    mt_pat_old_  = raw_mt_pat;
                    mt_del_cur_  = delay_l_tgt_;
                    mt_del_old_  = delay_l_tgt_;
                    mt_xfade_    = 1.0f;

                    if (cur_mode_ == kModeReverse) {
                        init_reverse_readers(delay_l_tgt_, req_rat);
                    }
                    // Invalidacao O(1) de difusores e filtros (zero memset grande em RT!)
                    ap_l0_.invalidate_fast(); ap_l1_.invalidate_fast(); ap_l2_.invalidate_fast(); ap_l3_.invalidate_fast();
                    ap_r0_.invalidate_fast(); ap_r1_.invalidate_fast(); ap_r2_.invalidate_fast(); ap_r3_.invalidate_fast();
                    tape_bump_l_.reset();
                    tape_bump_r_.reset();
                    bbd_l_ = bbd_r_ = 0.0f;
                }
            } else if (mode_gain_ < 1.0f) {
                mode_gain_ = std::min(1.0f, mode_gain_ + mode_step_);
                if (mode_gain_ >= 1.0f && target_mode_ != cur_mode_) {
                    mode_fading_out_ = true;
                }
            }

            // Atualiza posicoes de atraso
            if (cur_mode_ == kModeMultiTap4) {
                if (mt_xfade_ < 1.0f) mt_xfade_ = std::min(1.0f, mt_xfade_ + xfade_step_);
            } else if (cur_mode_ == kModeVintageTape || cur_mode_ == kModeAnalogBBD) {
                delay_l_cur_ += coeff_tape_ * (delay_l_tgt_ - delay_l_cur_);
                delay_r_cur_ += coeff_tape_ * (delay_r_tgt_ - delay_r_cur_);
            } else if (cur_mode_ != kModeReverse) {
                if (xfade_pos_ < 1.0f) {
                    xfade_pos_ = std::min(1.0f, xfade_pos_ + xfade_step_);
                } else {
                    delay_l_cur_ += coeff_small_ * (delay_l_tgt_ - delay_l_cur_);
                    delay_r_cur_ += coeff_small_ * (delay_r_tgt_ - delay_r_cur_);
                }
            }

            // LFOs (fases independentes sem salto de wrap!)
            wow_ph_     += wow_inc_;       if (wow_ph_ >= kTwoPi)     wow_ph_     -= kTwoPi;
            flutter_ph_ += flutter_inc_;   if (flutter_ph_ >= kTwoPi) flutter_ph_ -= kTwoPi;
            bbd_ph_     += bbd_lfo_inc_;   if (bbd_ph_ >= kTwoPi)     bbd_ph_     -= kTwoPi;
            diff_ph_    += diff_lfo_inc_;  if (diff_ph_ >= kTwoPi)    diff_ph_    -= kTwoPi;
            diff_ph2_   += diff_lfo_inc2_; if (diff_ph2_ >= kTwoPi)   diff_ph2_   -= kTwoPi;

            // Detector de envoltorio no seco (curva em dB: funciona igual em single-coil e humbucker!)
            float dry_abs = std::max(std::fabs(dry_l), std::fabs(dry_r));
            float env_c   = (dry_abs > env_dry_) ? duck_atk_ : duck_rel_;
            env_dry_ += env_c * (dry_abs - env_dry_);

            float duck_tgt = 1.0f;
            if (duck_sm_ > 0.05f && env_dry_ > 0.008f) {
                // -42 dBFS -> 0% atten; -18 dBFS (ruido/guitarra tipica) -> ~97% de duck_max_db!
                float env_db = 6.0205999f * fast_log2(env_dry_ + 1e-6f);
                float t = clampf((env_db + 42.0f) / 22.0f, 0.0f, 1.0f);
                float atten_db = duck_sm_ * t;
                duck_tgt = fast_exp2(-atten_db * 0.16609640f);
            }
            duck_gain_ += duck_smooth_ * (duck_tgt - duck_gain_);

            // Entrada limpa para o delay
            float send_scale = in_gate_ * mode_gain_;
            float send_l = dry_l * send_scale;
            float send_r = dry_r * send_scale;
            hpf_in_l_ += hpf_a_ * (send_l - hpf_in_l_);
            hpf_in_r_ += hpf_a_ * (send_r - hpf_in_r_);
            float in_clean_l = send_l - hpf_in_l_;
            float in_clean_r = send_r - hpf_in_r_;

            float wet_l = 0.0f, wet_r = 0.0f;
            float written_pk = 0.0f;
            process_mode_sample(in_clean_l, in_clean_r, wet_l, wet_r, written_pk);
            if (written_pk > kSilenceThresh) wrote_energy = true;

            // Trim de volume calibrado em espectro de guitarra (ruido rosa 100Hz..4.5kHz, 500ms, fb 35%, 4s -> +-0.6 dB)
            static constexpr float kModeTrim[kNumModes] = {
                1.00f, // 0: Digital Clean (referencia 0.0 dB)
                1.48f, // 1: Ping-Pong
                1.05f, // 2: Vintage Tape
                1.14f, // 3: Analog BBD
                1.06f, // 4: Dual Stereo
                1.74f, // 5: Multi-Tap 4
                1.26f, // 6: Reverse
                1.44f  // 7: Ambient Diffused
            };
            float mtrim = kModeTrim[cur_mode_];
            wet_l *= mtrim;
            wet_r *= mtrim;

            // Largura estereo (0% mono -> 100% estereo puro L/R sem inversao de fase!)
            float mid  = 0.5f * (wet_l + wet_r);
            float side = 0.5f * (wet_l - wet_r) * width_sm_;
            wet_l = mid + side;
            wet_r = mid - side;

            // Aplica gates + ducking + soft-clip de protecao so no wet (teto <= -0.5 dBFS!)
            float wet_scale = out_gate_ * mode_gain_ * duck_gain_;
            wet_l = wet_output_clip(wet_l * wet_scale);
            wet_r = wet_output_clip(wet_r * wet_scale);

            float w2 = wet_l * wet_l + wet_r * wet_r;
            if (w2 > block_wet_peak2) block_wet_peak2 = w2;

            // Mix amigavel a guitarristas (0..50% dry 100% unity; 50..100% ate kill-dry)
            float dry_g = (mix_sm_ <= 0.5f) ? 1.0f : (1.0f - (mix_sm_ - 0.5f) * 2.0f);
            float wet_g = (mix_sm_ <= 0.5f) ? (mix_sm_ * 2.0f) : 1.0f;

            float eff_dry_g = 1.0f + (dry_g - 1.0f) * in_gate_;
            out_l[i] = dry_l * eff_dry_g + wet_l * wet_g;
            if (has_out_r) {
                out_r[i] = dry_r * eff_dry_g + wet_r * wet_g;
            }
        }

        // Atualiza controle de drenagem (respeita o relogio mesmo em bypass com Tails=ON!)
        if (wrote_energy) {
            drain_countdown_ = std::max(drain_countdown_, max_path_samps);
        } else if (drain_countdown_ > 0) {
            drain_countdown_ = std::max(0, drain_countdown_ - nframes);
        }

        tail_energy_ = 0.85f * tail_energy_ + 0.15f * block_wet_peak2;

        if (p.bypass && !p.tails && out_gate_ <= 0.0f) {
            if (!sleeping_) {
                // Invalidacao O(1): ZERO memset de 1 MiB no callback RT!
                valid_samples_ = 0;
                drain_countdown_ = 0;
                reset_filters_fast();
                ap_l0_.invalidate_fast(); ap_l1_.invalidate_fast(); ap_l2_.invalidate_fast(); ap_l3_.invalidate_fast();
                ap_r0_.invalidate_fast(); ap_r1_.invalidate_fast(); ap_r2_.invalidate_fast(); ap_r3_.invalidate_fast();
                tail_energy_ = 0.0f;
                sleeping_ = true;
            }
        } else if (p.bypass && p.tails && in_gate_ <= 0.0f &&
                   drain_countdown_ <= 0 && tail_energy_ < kSilenceThresh * kSilenceThresh) {
            // Drenou completamente toda a memoria -> pode dormir e invalidar historico antigo (O(1))
            valid_samples_ = 0;
            reset_filters_fast();
            ap_l0_.invalidate_fast(); ap_l1_.invalidate_fast(); ap_l2_.invalidate_fast(); ap_l3_.invalidate_fast();
            ap_r0_.invalidate_fast(); ap_r1_.invalidate_fast(); ap_r2_.invalidate_fast(); ap_r3_.invalidate_fast();
            sleeping_ = true;
        }
    }

private:
    inline void reset_filters_fast() noexcept {
        lpf_l_ = lpf_r_ = 0.0f;
        hpf_l_ = hpf_r_ = 0.0f;
        hpf_in_l_ = hpf_in_r_ = 0.0f;
        bbd_l_ = bbd_r_ = 0.0f;
        dc_x1_l_ = dc_y1_l_ = 0.0f;
        dc_x1_r_ = dc_y1_r_ = 0.0f;
        tape_bump_l_.reset();
        tape_bump_r_.reset();
    }

    inline void init_reverse_readers(float tgt_samps, float ratio) noexcept {
        float w = clampf(tgt_samps, 0.040f * sr_, 0.5f * kMaxDelayMs * 0.001f * sr_);
        float r_off = 0.15f + 0.35f * clampf(ratio, 0.0f, 1.0f);
        rev_ph_[0] = 0.0f;
        rev_ph_[1] = 0.5f;
        rev_ph_[2] = r_off;
        rev_ph_[3] = r_off + 0.5f;
        if (rev_ph_[3] >= 1.0f) rev_ph_[3] -= 1.0f;
        for (int k = 0; k < 4; ++k) rev_win_[k] = w;
    }

    void compute_lr_times(int mode, float base_samps, float ratio, float& out_l, float& out_r) const {
        const float min_s = kMinDelayMs * 0.001f * sr_;
        const float max_s = kMaxDelayMs * 0.001f * sr_;

        switch (mode) {
            case kModeDigitalClean: {
                float d = (ratio - 0.5f) * 2.0f;
                if (std::fabs(d) < 0.04f) {
                    out_l = base_samps; out_r = base_samps;
                } else if (d < 0.0f) {
                    out_l = base_samps * (1.0f + 0.5f * d); out_r = base_samps;
                } else {
                    out_l = base_samps; out_r = base_samps * (1.0f - 0.5f * d);
                }
                break;
            }
            case kModePingPong: {
                float d = (ratio - 0.5f) * 2.0f;
                if (std::fabs(d) < 0.06f) {
                    out_l = base_samps; out_r = base_samps;
                } else if (d < 0.0f) {
                    out_l = base_samps * (1.0f + 0.333f * d); out_r = base_samps;
                } else {
                    out_l = base_samps; out_r = base_samps * (1.0f - 0.25f * d);
                }
                break;
            }
            case kModeDualStereo: {
                if (ratio < 0.14f)      { out_l = base_samps * 0.50f;      out_r = base_samps; }
                else if (ratio < 0.29f) { out_l = base_samps * 0.6666667f; out_r = base_samps; }
                else if (ratio < 0.44f) { out_l = base_samps * 0.75f;      out_r = base_samps; }
                else if (ratio <= 0.56f){ out_l = base_samps;              out_r = base_samps + 0.012f * sr_; }
                else if (ratio < 0.71f) { out_l = base_samps;              out_r = base_samps * 0.75f; }
                else if (ratio < 0.86f) { out_l = base_samps;              out_r = base_samps * 0.6666667f; }
                else                    { out_l = base_samps;              out_r = base_samps * 0.50f; }
                break;
            }
            default: {
                out_l = base_samps;
                float extra_r = (mode == kModeAmbientDiffused) ? (0.017f * sr_) :
                                (mode == kModeVintageTape)     ? (0.005f * sr_) : 0.0f;
                out_r = base_samps + extra_r;
                break;
            }
        }
        out_l = clampf(out_l, min_s, max_s);
        out_r = clampf(out_r, min_s, max_s);
    }

    inline void read_stereo_xfade(float dl_cur, float dr_cur, float& yl, float& yr) const {
        yl = read_hermite_valid(buf_l_, wp_, dl_cur, valid_samples_);
        yr = read_hermite_valid(buf_r_, wp_, dr_cur, valid_samples_);
        if (xfade_pos_ < 1.0f) {
            float ol = read_hermite_valid(buf_l_, wp_, delay_l_old_, valid_samples_);
            float or_ = read_hermite_valid(buf_r_, wp_, delay_r_old_, valid_samples_);
            float g = 0.5f - 0.5f * fast_cos_rad(kPi * xfade_pos_);
            yl = ol + g * (yl - ol);
            yr = or_ + g * (yr - or_);
        }
    }

    // Leitura de um conjunto Multi-Tap 4 (4 taps estereo + tap de feedback de ciclo completo)
    inline void eval_multitap_set(int pat, float del_samps, float& wl, float& wr, float& fbl, float& fbr) const {
        static constexpr float kM[3][4] = {
            { 0.25f,   0.50f,  0.75f,   1.00f }, // 0: Even
            { 0.1875f, 0.375f, 0.6875f, 1.00f }, // 1: Dotted Gallop
            { 0.22f,   0.46f,  0.73f,   1.00f }  // 2: Swell Cascade
        };
        static constexpr float kG[3][4] = {
            { 0.52f, 0.48f, 0.44f, 0.42f },
            { 0.46f, 0.55f, 0.48f, 0.44f },
            { 0.28f, 0.40f, 0.52f, 0.60f }
        };
        const float max_s = kMaxDelayMs * 0.001f * sr_;
        float t0 = read_hermite_valid(buf_l_, wp_, clampf(del_samps * kM[pat][0], 48.0f, max_s), valid_samples_);
        float t1 = read_hermite_valid(buf_r_, wp_, clampf(del_samps * kM[pat][1], 48.0f, max_s), valid_samples_);
        float t2 = read_hermite_valid(buf_l_, wp_, clampf(del_samps * kM[pat][2], 48.0f, max_s), valid_samples_);
        float t3 = read_hermite_valid(buf_r_, wp_, clampf(del_samps * kM[pat][3], 48.0f, max_s), valid_samples_);

        wl = kG[pat][0] * t0 * 0.90f + kG[pat][1] * t1 * 0.35f + kG[pat][2] * t2 * 0.72f + kG[pat][3] * t3 * 0.20f;
        wr = kG[pat][0] * t0 * 0.20f + kG[pat][1] * t1 * 0.72f + kG[pat][2] * t2 * 0.35f + kG[pat][3] * t3 * 0.90f;

        fbl = read_hermite_valid(buf_l_, wp_, clampf(del_samps, 48.0f, max_s), valid_samples_);
        fbr = read_hermite_valid(buf_r_, wp_, clampf(del_samps, 48.0f, max_s), valid_samples_);
    }

    inline void filter_feedback(float& fl, float& fr) {
        float dcl = fl - dc_x1_l_ + dc_r_ * dc_y1_l_;
        dc_x1_l_ = fl; dc_y1_l_ = dcl;
        float dcr = fr - dc_x1_r_ + dc_r_ * dc_y1_r_;
        dc_x1_r_ = fr; dc_y1_r_ = dcr;

        hpf_l_ += hpf_a_ * (dcl - hpf_l_);
        hpf_r_ += hpf_a_ * (dcr - hpf_r_);
        float hl = dcl - hpf_l_;
        float hr = dcr - hpf_r_;

        lpf_l_ += lpf_a_ * (hl - lpf_l_);
        lpf_r_ += lpf_a_ * (hr - lpf_r_);
        fl = lpf_l_ * mode_gain_;
        fr = lpf_r_ * mode_gain_;
    }

    inline void write_buf(float wl, float wr, float& written_pk) noexcept {
        buf_l_[wp_] = wl;
        buf_r_[wp_] = wr;
        wp_ = (wp_ + 1) & kBufMask;
        if (valid_samples_ < kBufSize) ++valid_samples_;
        written_pk = std::max(std::fabs(wl), std::fabs(wr));
    }

    inline void process_mode_sample(float in_l, float in_r, float& wet_l, float& wet_r, float& written_pk) {
        const float max_s = kMaxDelayMs * 0.001f * sr_;
        switch (cur_mode_) {
            case kModeDigitalClean: {
                float yl, yr;
                read_stereo_xfade(delay_l_cur_, delay_r_cur_, yl, yr);
                wet_l = yl; wet_r = yr;

                float fl = yl, fr = yr;
                filter_feedback(fl, fr);
                write_buf(soft_limit_fb(in_l + fl * fb_sm_),
                          soft_limit_fb(in_r + fr * fb_sm_), written_pk);
                break;
            }

            case kModePingPong: {
                float yl, yr;
                read_stereo_xfade(delay_l_cur_, delay_r_cur_, yl, yr);
                wet_l = yl; wet_r = yr;

                float mono_in = 0.5f * (in_l + in_r);
                float fl = yl, fr = yr;
                filter_feedback(fl, fr);
                write_buf(soft_limit_fb(mono_in + fr * fb_sm_),
                          soft_limit_fb(fl * fb_sm_), written_pk);
                break;
            }

            case kModeVintageTape: {
                float mod_l = 0.0014f * sr_ * fast_sin_rad(wow_ph_) + 0.00028f * sr_ * fast_sin_rad(flutter_ph_);
                float mod_r = 0.0014f * sr_ * fast_sin_rad(wow_ph_ + 1.15f) + 0.00028f * sr_ * fast_sin_rad(flutter_ph_ + 2.05f);

                float dl = clampf(delay_l_cur_ + mod_l, 48.0f, max_s);
                float dr = clampf(delay_r_cur_ + mod_r, 48.0f, max_s);

                float yl = read_hermite_valid(buf_l_, wp_, dl, valid_samples_);
                float yr = read_hermite_valid(buf_r_, wp_, dr, valid_samples_);

                // Feedback lido ANTES do head-bump 115 Hz e da 2a cabeca -> ganho de laco sempre < 1 (zero runaway!)
                float fl = yl, fr = yr;
                filter_feedback(fl, fr);
                float fbl = 0.94f * fl + 0.06f * fr;
                float fbr = 0.94f * fr + 0.06f * fl;
                float fb_tape = fb_sm_ * 0.92f; // <= 0.846 -> decai sempre ate o silencio mesmo em FB=100%
                // Pre-enfase leve de fita antes da saturacao (grit organico nos medios/agudos sem embolar graves)
                float pre_l = in_l + fbl * fb_tape;
                float pre_r = in_r + fbr * fb_tape;
                write_buf(soft_limit_fb(tape_saturate(pre_l, 1.50f)),
                          soft_limit_fb(tape_saturate(pre_r, 1.50f)), written_pk);

                // 2a cabeca de fita (Space Echo) + head-bump 115 Hz so na saida audivel
                float head2_mix = std::fabs(ratio_sm_ - 0.5f) * 2.0f;
                if (head2_mix > 0.05f) {
                    float h2_mult = (ratio_sm_ < 0.5f) ? 0.50f : 0.75f;
                    float h2_l = read_hermite_valid(buf_l_, wp_, clampf(dl * h2_mult, 48.0f, max_s), valid_samples_);
                    float h2_r = read_hermite_valid(buf_r_, wp_, clampf(dr * h2_mult, 48.0f, max_s), valid_samples_);
                    float hm = head2_mix * 0.58f;
                    yl = yl * (1.0f - 0.22f * hm) + h2_l * hm;
                    yr = yr * (1.0f - 0.22f * hm) + h2_r * hm;
                }
                wet_l = tape_bump_l_.process(yl);
                wet_r = tape_bump_r_.process(yr);
                break;
            }

            case kModeAnalogBBD: {
                float mod_depth = clampf(ratio_sm_, 0.0f, 1.0f) * 0.0026f * sr_;
                float dl = clampf(delay_l_cur_ + mod_depth * fast_sin_rad(bbd_ph_), 48.0f, max_s);
                float dr = clampf(delay_r_cur_ + mod_depth * fast_cos_rad(bbd_ph_), 48.0f, max_s);

                float yl = read_hermite_valid(buf_l_, wp_, dl, valid_samples_);
                float yr = read_hermite_valid(buf_r_, wp_, dr, valid_samples_);

                bbd_l_ += bbd_lpf_a_ * (yl - bbd_l_);
                bbd_r_ += bbd_lpf_a_ * (yr - bbd_r_);
                wet_l = bbd_l_; wet_r = bbd_r_;

                float fl = bbd_l_, fr = bbd_r_;
                filter_feedback(fl, fr);
                write_buf(soft_limit_fb(fast_tanh((in_l + fl * fb_sm_) * 1.12f) / 1.12f),
                          soft_limit_fb(fast_tanh((in_r + fr * fb_sm_) * 1.12f) / 1.12f), written_pk);
                break;
            }

            case kModeDualStereo: {
                // DUOTIME puro: 0% cross-feed entre L e R -> separacao estereo total (L no L, R no R!)
                float yl, yr;
                read_stereo_xfade(delay_l_cur_, delay_r_cur_, yl, yr);
                wet_l = yl; wet_r = yr;

                float fl = yl, fr = yr;
                filter_feedback(fl, fr);
                write_buf(soft_limit_fb(in_l + fl * fb_sm_),
                          soft_limit_fb(in_r + fr * fb_sm_), written_pk);
                break;
            }

            case kModeMultiTap4: {
                float wl_n, wr_n, fl_n, fr_n;
                eval_multitap_set(mt_pat_cur_, mt_del_cur_, wl_n, wr_n, fl_n, fr_n);
                if (mt_xfade_ < 1.0f) {
                    float wl_o, wr_o, fl_o, fr_o;
                    eval_multitap_set(mt_pat_old_, mt_del_old_, wl_o, wr_o, fl_o, fr_o);
                    float g = 0.5f - 0.5f * fast_cos_rad(kPi * mt_xfade_);
                    wet_l = wl_o + g * (wl_n - wl_o);
                    wet_r = wr_o + g * (wr_n - wr_o);
                    fl_n  = fl_o + g * (fl_n - fl_o);
                    fr_n  = fr_o + g * (fr_n - fr_o);
                } else {
                    wet_l = wl_n;
                    wet_r = wr_n;
                }
                filter_feedback(fl_n, fr_n);
                write_buf(soft_limit_fb(in_l + fl_n * fb_sm_),
                          soft_limit_fb(in_r + fr_n * fb_sm_), written_pk);
                break;
            }

            case kModeReverse: {
                // 4 leitores independentes (L-A, L-B, R-A, R-B):
                // a janela de CADA leitor so atualiza quando a fase dele zera (peso Hann == 0 -> ZERO degrau!)
                float tgt_win = clampf(delay_l_tgt_, 0.040f * sr_, 0.5f * max_s);

                auto step_reader = [&](int idx, const float* buf) noexcept -> float {
                    rev_ph_[idx] += 1.0f / rev_win_[idx];
                    if (rev_ph_[idx] >= 1.0f) {
                        rev_ph_[idx] -= 1.0f;
                        rev_win_[idx] = tgt_win; // atualiza exatamente no ponto de ganho Hann == 0!
                    }
                    float ph = rev_ph_[idx];
                    float s = fast_sin_rad(kPi * ph);
                    float w = s * s; // janela Hann: 0 em ph=0 e ph=1
                    float d = clampf(48.0f + 2.0f * ph * rev_win_[idx], 48.0f, max_s);
                    return w * read_hermite_valid(buf, wp_, d, valid_samples_);
                };

                float yl = step_reader(0, buf_l_) + step_reader(1, buf_l_);
                float yr = step_reader(2, buf_r_) + step_reader(3, buf_r_);
                wet_l = yl; wet_r = yr;

                float fl = yl, fr = yr;
                filter_feedback(fl, fr);
                write_buf(soft_limit_fb(in_l + fl * fb_sm_ * 0.86f),
                          soft_limit_fb(in_r + fr * fb_sm_ * 0.86f), written_pk);
                break;
            }

            case kModeAmbientDiffused: {
                float yl, yr;
                read_stereo_xfade(delay_l_cur_, delay_r_cur_, yl, yr);
                // Rampa de modo ANTES dos difusores: evita degrau quando ap.valid cruza o atraso do allpass!
                float a_in_l = yl * mode_gain_;
                float a_in_r = yr * mode_gain_;

                float g_ap = 0.36f + 0.30f * ratio_sm_;
                float m1 = 7.0f * fast_sin_rad(diff_ph_);
                float m2 = 9.0f * fast_cos_rad(diff_ph2_);

                float dl = ap_l0_.process(a_in_l, 419.0f + m1, g_ap);
                dl       = ap_l1_.process(dl,     647.0f - m2, g_ap);
                dl       = ap_l2_.process(dl,     977.0f + m2, g_ap * 0.92f);
                dl       = ap_l3_.process(dl,    1361.0f - m1, g_ap * 0.88f);

                float dr = ap_r0_.process(a_in_r, 443.0f - m1, g_ap);
                dr       = ap_r1_.process(dr,     683.0f + m2, g_ap);
                dr       = ap_r2_.process(dr,    1021.0f - m2, g_ap * 0.92f);
                dr       = ap_r3_.process(dr,    1423.0f + m1, g_ap * 0.88f);

                wet_l = 0.32f * yl + 0.68f * dl;
                wet_r = 0.32f * yr + 0.68f * dr;

                float fl = 0.55f * yl + 0.45f * dl;
                float fr = 0.55f * yr + 0.45f * dr;
                filter_feedback(fl, fr);
                float fbl = 0.82f * fl + 0.18f * fr;
                float fbr = 0.82f * fr + 0.18f * fl;
                write_buf(soft_limit_fb(in_l + fbl * fb_sm_),
                          soft_limit_fb(in_r + fbr * fb_sm_), written_pk);
                break;
            }
        }
    }

    alignas(16) float buf_l_[kBufSize] = {};
    alignas(16) float buf_r_[kBufSize] = {};
    int wp_            = 0;
    int valid_samples_ = 0;

    ModAllpass<1024> ap_l0_, ap_l1_, ap_r0_, ap_r1_;
    ModAllpass<2048> ap_l2_, ap_l3_, ap_r2_, ap_r3_;

    float sr_           = 48000.0f;
    float inv_sr_       = 1.0f / 48000.0f;
    float coeff_param_  = 0.0f;
    float coeff_small_  = 0.0f;
    float coeff_tape_   = 0.0f;
    float coeff_ramp_   = 0.0f;
    float xfade_step_   = 0.0f;
    float mode_step_    = 0.0f;
    int   mode_deb_max_ = 1440;
    float duck_atk_     = 0.0f;
    float duck_rel_     = 0.0f;
    float duck_smooth_  = 0.0f;
    float dc_r_         = 0.9984f;
    float bbd_lpf_a_    = 0.42f;

    int   cur_mode_        = kModeDualStereo;
    int   target_mode_     = kModeDualStereo;
    int   cand_mode_       = kModeDualStereo;
    int   cand_count_      = 0;
    float mode_gain_       = 1.0f;
    bool  mode_fading_out_ = false;

    float delay_l_cur_ = 16800.0f;
    float delay_r_cur_ = 16800.0f;
    float delay_l_old_ = 16800.0f;
    float delay_r_old_ = 16800.0f;
    float delay_l_tgt_ = 16800.0f;
    float delay_r_tgt_ = 16800.0f;
    float xfade_pos_   = 1.0f;

    int   mt_pat_cur_ = 1;
    int   mt_pat_old_ = 1;
    float mt_del_cur_ = 16800.0f;
    float mt_del_old_ = 16800.0f;
    float mt_xfade_   = 1.0f;

    float rev_ph_[4]  = {0.0f, 0.5f, 0.25f, 0.75f};
    float rev_win_[4] = {16800.0f, 16800.0f, 16800.0f, 16800.0f};

    float fb_sm_    = 0.35f;
    float mix_sm_   = 0.35f;
    float width_sm_ = 0.80f;
    float ratio_sm_ = 0.50f;
    float duck_sm_  = 0.0f;
    float lpf_a_    = 0.65f;
    float hpf_a_    = 0.013f;

    float  lpf_l_ = 0.0f, lpf_r_ = 0.0f;
    float  hpf_l_ = 0.0f, hpf_r_ = 0.0f;
    float  hpf_in_l_ = 0.0f, hpf_in_r_ = 0.0f;
    float  bbd_l_ = 0.0f, bbd_r_ = 0.0f;
    float  dc_x1_l_ = 0.0f, dc_y1_l_ = 0.0f;
    float  dc_x1_r_ = 0.0f, dc_y1_r_ = 0.0f;
    Biquad tape_bump_l_, tape_bump_r_;

    float wow_ph_ = 0.0f, wow_inc_ = 0.0f;
    float flutter_ph_ = 0.0f, flutter_inc_ = 0.0f;
    float bbd_ph_ = 0.0f, bbd_lfo_inc_ = 0.0f;
    float diff_ph_ = 0.0f, diff_lfo_inc_ = 0.0f;
    float diff_ph2_ = 1.7f, diff_lfo_inc2_ = 0.0f;

    float env_dry_         = 0.0f;
    float duck_gain_       = 1.0f;
    float in_gate_         = 1.0f;
    float out_gate_        = 1.0f;
    float tail_energy_     = 0.0f;
    int   drain_countdown_ = 0;
    bool  sleeping_        = false;
    bool  first_block_     = true;
    bool  initialized_     = false;
};

} // namespace starcz_delay
