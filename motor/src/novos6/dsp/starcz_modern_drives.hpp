// Nova Firmware MX5 — @JOHNSTARCZ (2026)
// Código próprio / stack 100% permissiva (MIT/BSD/Apache-2.0).
// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno

// APEX DRIVE e HEAVY DIST: seis vozes de drive sobre o mesmo circuito
//   corta-grave > médios > ganho > saturação em 4x > filtro > 2 EQs > blend > volume
// Botões (iguais nos dois): 0 DRIVE, 1 BLEND, 2 TONE, 3 ATTACK/CLIP, 4 BRIGHT/LOW, 5 GATE/HIGH, 6 LEVEL, 7 MODE

#pragma once

#include "dsp/dynamic_power_hype.hpp" // Biquad2
#include "dsp/effect_base.hpp"
#include "dsp/fx_util.hpp"
#include "bdist_b7000_v4.h" // oversampling 4x da Starcz
#include <array>
#include <cstring>

namespace mx5 {

struct DriveVoice {
    float hp_hz = 60.0f;                                // corta-grave antes da saturação (o grave volta pelo BLEND)
    float pk_hz = 1000.0f, pk_q = 0.9f, pk_db = 0.0f;   // médios antes da saturação
    float gain = 1.0f, bw_hz = 12000.0f;                // ganho e banda do amplificador (mais ganho = menos banda)
    float kp = 1.0f, kn = 1.0f, hard = 0.0f;            // lado de cima, lado de baixo, dureza do corte
    float clean = 0.0f;                                 // som limpo somado dentro do circuito
    float lp_hz = 6000.0f;
    Biquad2 eq1{}, eq2{};
    float makeup_db = 0.0f;
    float gate = 0.0f;                                  // limiar do gate; 0 = desligado
};

class StarczDriveBase : public IEffect {
public:
    uint16_t     latency_samples() const noexcept override { return kDelay; }
    SlotCategory category() const noexcept override { return SlotCategory::Drive; }

    void prepare(uint32_t sr, uint32_t) noexcept override {
        sr_ = (sr >= 22050u && sr <= 192000u) ? static_cast<float>(sr) : 48000.0f;
        dc_r_   = std::exp(-2.0f * fxu::kPi * 10.0f / sr_);
        g_atk_  = std::exp(-1.0f / (0.0007f * sr_));
        g_rel_  = std::exp(-1.0f / (0.060f * sr_));
        g_hold_n_ = static_cast<uint32_t>(0.045f * sr_); // 45 ms: evita chattering em B0/F0
        reset();
    }

    void reset() noexcept override {
        fader_.snap(96u); // religa pelo som limpo
        fresh_ = true;
        cur_ = tgt_;
        for (auto& c : ch_) c = Channel{};
        env_ = 0.0f; gg_ = 1.0f; hold_ = 0u;
        r_stale_ = true;
        refresh();
        gain_ = v_.gain; mk_ = mk_t_; dry_ = dry_t_; wet_ = wet_t_; lvl_ = lvl_t_; clean_ = v_.clean;
    }

    void set_param(uint8_t i, float v) noexcept override {
        v = std::clamp(fxu::sanitize(v), 0.0f, 1.0f);
        if (i < 7) tgt_[i] = v;
        else if (i == 7) fader_.want = std::min(2, static_cast<int>(v * 3.0f));
    }

    void process(float* left, float* right, uint32_t n) noexcept override {
        if (!left || !right) return;
        if (n == 0u) return;
        if (fresh_) { // a espera do som limpo começa no valor atual, não em zero
            fresh_ = false;
            for (size_t k = 0; k < 2; ++k) for (size_t j = 0; j < kDelay; ++j) ch_[k].u[j] = ch_[k].d[j] = fxu::sanitize(k ? right[0] : left[0]);
        }
        const bool mono = std::memcmp(left, right, n * sizeof(float)) == 0;
        if (mono) r_stale_ = true;
        else if (r_stale_) { ch_[1] = ch_[0]; r_stale_ = false; } // o direito continua de onde o esquerdo está
        for (uint32_t pos = 0; pos < n; pos += kStep) {
            const uint32_t len = std::min(kStep, n - pos);
            bool moved = fader_.begin(len);
            if (moved) for (auto& c : ch_) c.clear_wet();
            for (size_t k = 0; k < 7; ++k) {
                const float diff = tgt_[k] - cur_[k];
                if (diff == 0.0f) continue;
                cur_[k] = std::fabs(diff) < 1.0e-4f ? tgt_[k] : cur_[k] + diff * 0.066f;
                moved = true;
            }
            if (moved) refresh();
            block(left + pos, right + pos, len, mono ? 1 : 2);
            fader_.finish();
        }
        if (mono) std::memcpy(right, left, n * sizeof(float));
    }

protected:
    virtual DriveVoice voice(int mode, const std::array<float, 7>& k) const noexcept = 0;
    static float mixf(float a, float b, float t) noexcept { return a + (b - a) * t; }
    // Três valores ligados em linha reta: botão contínuo, sem degrau
    static float tri(float a, float b, float c, float t) noexcept { return t < 0.5f ? mixf(a, b, t * 2.0f) : mixf(b, c, t * 2.0f - 1.0f); }
    static float curve(const float (&t)[5], float x) noexcept {
        const float p = std::clamp(x, 0.0f, 1.0f) * 4.0f;
        const int i = std::min(3, static_cast<int>(p));
        return mixf(t[i], t[i + 1], p - static_cast<float>(i));
    }
    float sr_ = 48000.0f;

private:
    static constexpr uint32_t kStep = 16u;
    static constexpr uint16_t kDelay = 3u; // atraso do oversampling: o limpo espera o mesmo tanto

    struct Channel {
        float hp = 0.0f, bw = 0.0f, dcx = 0.0f, dcy = 0.0f, lp = 0.0f;
        float d[kDelay]{}, u[kDelay]{};
        Biquad2 pk{}, e1{}, e2{};
        b7000v4::HalfBand4xF os{};
        void clear_wet() noexcept { hp = bw = dcx = dcy = lp = 0.0f; pk.reset(); e1.reset(); e2.reset(); os.reset(); }
    };

    static void coefs(Biquad2& to, const Biquad2& from) noexcept { to.b0 = from.b0; to.b1 = from.b1; to.b2 = from.b2; to.a1 = from.a1; to.a2 = from.a2; }
    float pole(float hz) const noexcept { return 1.0f - std::exp(-2.0f * fxu::kPi * std::min(hz, sr_ * 0.45f) / sr_); }

    void refresh() noexcept {
        v_ = voice(fader_.cur, cur_);
        Biquad2 pk{};
        pk.set_peaking(sr_, v_.pk_hz, v_.pk_q, v_.pk_db);
        for (auto& c : ch_) { coefs(c.pk, pk); coefs(c.e1, v_.eq1); coefs(c.e2, v_.eq2); }
        const float g = std::tan(fxu::kPi * v_.hp_hz / sr_);
        hp_a_ = g / (1.0f + g);
        bw_a_ = pole(v_.bw_hz);
        lp_a_ = pole(v_.lp_hz);
        neg_  = v_.kp / v_.kn;
        const float b = cur_[1];
        dry_t_ = std::min(1.0f, 2.0f - 2.0f * b); // no meio do BLEND o limpo segue inteiro: o grave não cai
        wet_t_ = std::min(1.0f, 2.0f * b) * (1.0f - 0.40f * 4.0f * b * (1.0f - b));
        lvl_t_ = fxu::db_gain((cur_[6] - 0.5f) * 24.0f - 1.6f * 4.0f * b * (1.0f - b));
        mk_t_  = fxu::db_gain(v_.makeup_db);
    }

    float clip(float x) const noexcept {
        const float k = x >= 0.0f ? v_.kp : v_.kn;
        float u = std::clamp(x * k, -6.0f, 6.0f);
        u += v_.hard * u * u * u;
        const float y = fxu::ftanh(u);
        return x >= 0.0f ? y : y * neg_;
    }

    void block(float* l, float* r, uint32_t len, int nc) noexcept {
        const float inv = 1.0f / static_cast<float>(len);
        const float ig = (v_.gain - gain_) * inv, im = (mk_t_ - mk_) * inv, id = (dry_t_ - dry_) * inv;
        const float iw = (wet_t_ - wet_) * inv, il = (lvl_t_ - lvl_) * inv, ic = (v_.clean - clean_) * inv;
        float* io[2] = {l, r};
        for (uint32_t i = 0; i < len; ++i) {
            gain_ += ig; mk_ += im; dry_ += id; wet_ += iw; lvl_ += il; clean_ += ic;
            const float fade = fader_.next();
            const float gg = gate(fxu::sanitize(l[i]), nc == 2 ? fxu::sanitize(r[i]) : 0.0f);
            for (int k = 0; k < nc; ++k) {
                Channel& c = ch_[static_cast<size_t>(k)];
                const float in = fxu::sanitize(io[k][i]);
                const float x  = in * gg;
                const float raw = c.u[0], dl = c.d[0];
                c.u[0] = c.u[1]; c.u[1] = c.u[2]; c.u[2] = in;
                c.d[0] = c.d[1]; c.d[1] = c.d[2]; c.d[2] = x;

                const float t = (x - c.hp) * hp_a_, low = c.hp + t;
                c.hp = low + t + fxu::kDenorm;
                c.bw += bw_a_ * (c.pk.process(x - low) - c.bw) + fxu::kDenorm;
                float o[4];
                c.os.upsample(c.bw * gain_, o);
                for (float& s : o) s = clip(s);
                const float y = c.os.downsample(o);
                c.dcy = y - c.dcx + dc_r_ * c.dcy + fxu::kDenorm;
                c.dcx = y;
                c.lp += lp_a_ * (c.dcy - c.lp);
                const float w = c.e2.process(c.e1.process(c.lp)) * mk_ + dl * clean_;
                const float out = fxu::soft_ceiling((dl * dry_ + w * wet_) * lvl_);
                io[k][i] = fxu::sanitize(raw + (out - raw) * fade);
            }
        }
    }

    float gate(float a, float b) noexcept {
        const float pk = std::max(std::fabs(a), std::fabs(b));
        env_ = pk > env_ ? pk : env_ * g_rel_ + fxu::kDenorm;
        float t = 1.0f;
        if (v_.gate > 0.0f) {
            if (env_ >= v_.gate) hold_ = g_hold_n_;
            else if (hold_ > 0u) --hold_;
            else t = env_ >= v_.gate * 0.6f ? gg_ : 0.0f;
        }
        gg_ = t + (gg_ - t) * (t > gg_ ? g_atk_ : g_rel_);
        return gg_;
    }

    fxu::ModeFader fader_{};
    std::array<float, 7> tgt_{0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.5f}, cur_ = tgt_;
    DriveVoice v_{};
    std::array<Channel, 2> ch_{};
    float hp_a_ = 0.0f, bw_a_ = 1.0f, lp_a_ = 1.0f, neg_ = 1.0f, dc_r_ = 0.998f;
    float gain_ = 1.0f, mk_ = 1.0f, dry_ = 1.0f, wet_ = 1.0f, lvl_ = 1.0f, clean_ = 0.0f;
    float mk_t_ = 1.0f, dry_t_ = 1.0f, wet_t_ = 1.0f, lvl_t_ = 1.0f;
    float env_ = 0.0f, gg_ = 1.0f, g_atk_ = 0.97f, g_rel_ = 0.9996f;
    uint32_t hold_ = 0u, g_hold_n_ = 720u;
    bool r_stale_ = true, fresh_ = true;
};

// Suave (limpo somado por dentro), King (aberto, do boost à distorção) e Tight (seco, para afinação baixa)
class StarczApexDrive final : public StarczDriveBase {
public:
    const char* name() const noexcept override { return "CORE DRV"; }
protected:
    DriveVoice voice(int mode, const std::array<float, 7>& k) const noexcept override {
        // Volume igual ao do som limpo em DRIVE 0, 25, 50, 75 e 100 % (medido com DI de baixo)
        static constexpr float kMk[3][5] = {{-2.6f, -6.4f, -11.8f, -14.3f, -15.4f}, {-1.8f, -6.9f, -12.5f, -15.1f, -16.3f}, {3.0f, -3.6f, -11.0f, -14.7f, -16.6f}}; //APEX_MK
        const float dr = k[0], at = k[3];
        DriveVoice v;
        v.lp_hz = 900.0f * std::pow(8.9f, k[2]);
        if (mode == 0) {
            v.hp_hz = 60.0f + 120.0f * at; v.pk_db = 1.5f + 4.5f * dr;
            v.gain = 1.4f + 24.0f * dr * dr; v.kp = 0.85f; v.kn = 1.10f;
            v.clean = 0.65f * (1.0f - dr);
        } else if (mode == 1) {
            v.hp_hz = 40.0f + 90.0f * at; v.pk_hz = 850.0f; v.pk_db = 1.2f * dr;
            v.gain = (1.8f + 26.0f * dr * dr) * tri(0.6f, 1.0f, 1.7f, at);
            v.kp = 1.0f; v.kn = tri(1.0f, 1.35f, 1.0f, at); v.hard = tri(0.0f, 0.05f, 0.35f, at);
        } else {
            v.hp_hz = 80.0f * std::pow(9.0f, at); v.pk_hz = 1350.0f; v.pk_db = 2.0f + 3.5f * at;
            v.gain = 1.6f + 30.0f * dr * dr; v.kp = v.kn = 1.2f; v.hard = 0.15f;
        }
        v.bw_hz = 15000.0f / (1.0f + v.gain * 0.03f);
        v.eq1.set_shelf(sr_, 3200.0f, (k[4] - 0.5f) * 12.0f, true);
        v.gate = k[5] > 0.02f ? fxu::db_gain(-76.0f + 48.0f * k[5]) : 0.0f;
        v.makeup_db = curve(kMk[mode], dr);
        return v;
    }
};

// Rato (três tipos de corte), Stack (jeito de amplificador) e Serrote (metal sueco)
class StarczHeavyDist final : public StarczDriveBase {
public:
    const char* name() const noexcept override { return "HEAVY DST"; }
protected:
    DriveVoice voice(int mode, const std::array<float, 7>& k) const noexcept override {
        static constexpr float kMk[3][5] = {{-4.1f, -10.4f, -14.6f, -16.0f, -16.7f}, {-1.1f, -7.7f, -13.4f, -15.6f, -16.7f}, {-16.4f, -19.9f, -22.1f, -22.8f, -23.1f}}; //HEAVY_MK
        const float dr = k[0], cl = k[3], lo = (k[4] - 0.5f) * 18.0f, hi = (k[5] - 0.5f) * 18.0f;
        DriveVoice v;
        v.lp_hz = 700.0f * std::pow(12.0f, k[2]);
        if (mode == 0) {
            v.hp_hz = 75.0f; v.gain = 2.5f + 55.0f * dr * dr;
            v.kp = tri(0.65f, 0.9f, 1.4f, cl); v.kn = tri(0.65f, 1.45f, 1.4f, cl); v.hard = tri(0.0f, 0.1f, 0.5f, cl);
            v.eq1.set_shelf(sr_, 100.0f, lo, false);
            v.eq2.set_shelf(sr_, 3200.0f, hi, true);
        } else if (mode == 1) {
            v.hp_hz = 50.0f + 80.0f * cl; v.gain = 2.0f + 42.0f * dr * dr;
            v.kp = 0.85f; v.kn = 1.15f;
            v.eq1.set_shelf(sr_, 110.0f, lo, false);
            v.eq2.set_peaking(sr_, 1900.0f, 0.7f, 3.0f * cl + 0.8f * hi);
        } else {
            v.hp_hz = 95.0f; v.gain = 4.0f + 70.0f * dr * dr;
            v.kp = v.kn = 1.25f + 0.9f * cl; v.hard = 0.2f + 0.4f * cl;
            v.eq1.set_peaking(sr_, 85.0f, 1.0f, 6.0f + 0.7f * lo);
            v.eq2.set_peaking(sr_, 1150.0f, 1.2f, 8.0f + 0.7f * hi);
        }
        v.bw_hz = 14000.0f / (1.0f + v.gain * 0.03f);
        v.makeup_db = curve(kMk[mode], dr);
        return v;
    }
};

} // namespace mx5
