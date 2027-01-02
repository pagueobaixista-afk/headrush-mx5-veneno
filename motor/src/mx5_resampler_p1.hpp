// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// ============================================================================
// MX5 VENENO - Prioridade 1: Resampler Sob Demanda (corrigido)
// ============================================================================
// - Bypass a custo zero quando modelRate == hostRate (48000 Hz em diante)
// - Filtro sinc janelado Kaiser (beta = 7) com numero de taps adaptado por taxa
//   (corte em 0.49 da Nyquist do lado mais lento; passbanda plana ate 20 kHz
//   nas taxas >= 44.1 kHz e alias/imagem >= ~57 dB)
// - Tabela polifasica de 32 fases + interpolacao linear entre fases
//   (erro de fase < -62 dB; a tabela lida com frac exato sem quantizacao grossa)
// - Fase calculada por indice global (outIdx * step), nao por acumulacao:
//   mudar o tamanho do bloco nao altera a saida (bit a bit)
// - Suporta blocos de host de 1 a 512 amostras; o modelo recebe sempre <= 128
// - FIFO de saida com indices uint32 mascarados (sem overflow de int) e
//   capacidade para acomodar um bloco de 512 + folga
// - Zero alocacao dinamica, trava, arquivo ou log no caminho do audio
// ============================================================================

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace mx5_p1 {

class OnDemandResamplerP1 {
public:
    static constexpr int kMaxModelFrames = 128;   // maximo de amostras por chamada ao modelo
    static constexpr int kMaxHostBlock   = 512;   // maximo de amostras de host por push
    static constexpr int kMaxModelOut    = kMaxHostBlock * 4 + 8; // 2056 (192 kHz: 4x + folga)
    static constexpr int kFifoCap        = 1024;
    static constexpr int kFifoMask       = kFifoCap - 1;
    static constexpr int kPreloadSamples = 4;

    static constexpr int kPhases         = 32;    // fases armazenadas (linhas 0..31)
    static constexpr int kRows           = kPhases + 1; // linha 32 = linha 0 deslocada 1 tap
    static constexpr int kMaxTapSum      = 128;   // tapsIn + tapsOut (maximo entre as 6 taxas)
    static constexpr int kMaxTapsStage   = 104;

    void configure(int hostRate, int modelRate) noexcept {
        hostRate_  = (hostRate > 0) ? hostRate : 48000;
        modelRate_ = (modelRate > 0) ? modelRate : hostRate_;
        active_    = (modelRate_ != hostRate_);

        if (!active_) {
            tapsIn_ = tapsOut_ = 0;
            stepIn_ = stepOut_ = 1.0;
            reset();
            return;
        }

        stepIn_  = static_cast<double>(hostRate_) / static_cast<double>(modelRate_);
        stepOut_ = static_cast<double>(modelRate_) / static_cast<double>(hostRate_);

        double cIn, fpIn, fsIn, cOut, fpOut, fsOut;
        stageSpec(hostRate_, modelRate_, cIn, fpIn, fsIn);
        stageSpec(modelRate_, hostRate_, cOut, fpOut, fsOut);

        tapsIn_  = calcTaps(fpIn, fsIn);
        tapsOut_ = calcTaps(fpOut, fsOut);
        while (tapsIn_ + tapsOut_ > kMaxTapSum) {
            if (tapsIn_ >= tapsOut_) tapsIn_ -= 4; else tapsOut_ -= 4;
        }

        buildStage(tapsIn_, cIn, coef_.data());
        buildStage(tapsOut_, cOut, coef_.data() + kRows * tapsIn_);

        reset();
    }

    void reset() noexcept {
        inHist_.fill(0.0f);
        outHist_.fill(0.0f);
        inStart_ = 0;
        inOutIdx_ = 0;
        outStart_ = 0;
        outOutIdx_ = 0;
        underruns_ = 0;
        overflowSkips_ = 0;
        fifo_.fill(0.0f);
        fifoRead_ = 0;
        fifoWrite_ = active_ ? static_cast<uint32_t>(kPreloadSamples) : 0u;
    }

    inline bool isActive() const noexcept { return active_; }

    // Atraso nominal em amostras de host (arredondado): preload + filtro de entrada
    // + filtro de saida convertido para o dominio do host. O atraso real e fracionario
    // e fixo para uma dada taxa (nao depende do tamanho do bloco).
    int latencySamples() const noexcept {
        if (!active_) return 0;
        const double dIn  = 0.5 * static_cast<double>(tapsIn_);
        const double dOut = 0.5 * static_cast<double>(tapsOut_) * stepIn_;
        return kPreloadSamples + static_cast<int>(std::llround(dIn + dOut));
    }

    // ---------------------------------------------------------------- estagio 1
    // Recebe bloco de host (0..512). As amostras de modelo ficam em modelOut()[0..ret).
    // O chamador deve consumir todas antes do proximo pushHostToModel.
    int pushHostToModel(const float* __restrict src, int numHostFrames) noexcept {
        if (numHostFrames <= 0) return 0;
        if (!active_) {
            const int n = std::min(numHostFrames, kMaxModelOut);
            if (modelOut_.data() != src) {
                std::memcpy(modelOut_.data(), src, static_cast<size_t>(n) * sizeof(float));
            }
            return n;
        }
        if (numHostFrames > kMaxHostBlock) numHostFrames = kMaxHostBlock;

        const int taps = tapsIn_;
        const int histLen = taps - 1;
        float buf[kMaxHostBlock + kMaxTapsStage];
        std::memcpy(buf, inHist_.data(), static_cast<size_t>(histLen) * sizeof(float));
        std::memcpy(buf + histLen, src, static_cast<size_t>(numHostFrames) * sizeof(float));

        const uint64_t blockStart = inStart_;
        const uint64_t blockEnd = blockStart + static_cast<uint64_t>(numHostFrames);
        int outCount = 0;

        while (outCount < kMaxModelOut) {
            const double pos = static_cast<double>(inOutIdx_) * stepIn_;
            if (pos >= static_cast<double>(blockEnd)) break;
            const uint64_t idxG = static_cast<uint64_t>(pos);
            if (idxG < blockStart) { ++inOutIdx_; continue; }
            const int64_t idxL = static_cast<int64_t>(idxG - blockStart);
            if (idxL >= numHostFrames) break;

            const double frac = pos - static_cast<double>(idxG);
            modelOut_[outCount++] = evalTap(buf + idxL, taps, frac, coef_.data());
            ++inOutIdx_;
        }

        std::memcpy(inHist_.data(), buf + numHostFrames,
                    static_cast<size_t>(histLen) * sizeof(float));
        inStart_ = blockEnd;
        return outCount;
    }

    const float* modelOut() const noexcept { return modelOut_.data(); }

    // ---------------------------------------------------------------- estagio 2
    // Recebe amostras de modelo ja processadas (1..128) e acrescenta a saida de host a FIFO.
    void pushModelToHost(const float* __restrict srcModel, int numModelFrames) noexcept {
        if (numModelFrames <= 0) return;
        if (!active_) {
            for (int i = 0; i < numModelFrames; ++i) pushFifo(srcModel[i]);
            return;
        }
        if (numModelFrames > kMaxModelFrames + 8) numModelFrames = kMaxModelFrames + 8;

        const int taps = tapsOut_;
        const int histLen = taps - 1;
        float buf[kMaxModelFrames + 8 + kMaxTapsStage];
        std::memcpy(buf, outHist_.data(), static_cast<size_t>(histLen) * sizeof(float));
        std::memcpy(buf + histLen, srcModel, static_cast<size_t>(numModelFrames) * sizeof(float));

        const uint64_t blockStart = outStart_;
        const uint64_t blockEnd = blockStart + static_cast<uint64_t>(numModelFrames);
        const float* tbl = coef_.data() + kRows * tapsIn_;

        while (true) {
            const double pos = static_cast<double>(outOutIdx_) * stepOut_;
            if (pos >= static_cast<double>(blockEnd)) break;
            const uint64_t idxG = static_cast<uint64_t>(pos);
            if (idxG < blockStart) { ++outOutIdx_; continue; }
            const int64_t idxL = static_cast<int64_t>(idxG - blockStart);
            if (idxL >= numModelFrames) break;

            const double frac = pos - static_cast<double>(idxG);
            pushFifo(evalTap(buf + idxL, taps, frac, tbl));
            ++outOutIdx_;
        }

        std::memcpy(outHist_.data(), buf + numModelFrames,
                    static_cast<size_t>(histLen) * sizeof(float));
        outStart_ = blockEnd;
    }

    // Retira exatamente numHostFrames da FIFO (preenche com zero se vazia; nao deve ocorrer).
    void pullHost(float* __restrict dst, int numHostFrames) noexcept {
        if (numHostFrames <= 0) return;
        for (int i = 0; i < numHostFrames; ++i) {
            if (fifoEmpty()) {
                dst[i] = 0.0f;
                ++underruns_;
            } else {
                dst[i] = fifo_[fifoRead_];
                fifoRead_ = (fifoRead_ + 1u) & static_cast<uint32_t>(kFifoMask);
            }
        }
    }

    uint32_t fifoLevel() const noexcept {
        return (fifoWrite_ - fifoRead_) & static_cast<uint32_t>(kFifoMask);
    }
    uint32_t underruns() const noexcept { return underruns_; }
    uint32_t overflowSkips() const noexcept { return overflowSkips_; }
    int tapsIn() const noexcept { return tapsIn_; }
    int tapsOut() const noexcept { return tapsOut_; }

    // Teste: posiciona os indices da FIFO logo antes da volta do wrap de 32 bits.
    void debugSetFifoNearWrap(uint32_t lead) noexcept {
        if (lead > static_cast<uint32_t>(kFifoCap - kPreloadSamples)) lead = 0;
        fifoRead_ = (static_cast<uint32_t>(kFifoMask) + 1u - lead) & static_cast<uint32_t>(kFifoMask);
        fifoWrite_ = (fifoRead_ + static_cast<uint32_t>(kPreloadSamples)) & static_cast<uint32_t>(kFifoMask);
    }
    uint32_t debugFifoRead() const noexcept { return fifoRead_; }
    uint32_t debugFifoWrite() const noexcept { return fifoWrite_; }

private:
    static constexpr double kPi = 3.14159265358979323846;
    static constexpr double kKaiserBeta = 7.0;

    static double besselI0(double x) noexcept {
        double sum = 1.0;
        double term = 1.0;
        const double y = x * x * 0.25;
        for (int k = 1; k < 60; ++k) {
            term *= y / (static_cast<double>(k) * static_cast<double>(k));
            sum += term;
            if (term < 1e-14 * sum) break;
        }
        return sum;
    }

    static void stageSpec(int rateIn, int rateOut,
                          double& cutoff, double& fp, double& fs) noexcept {
        const double rIn = static_cast<double>(rateIn);
        const double rOut = static_cast<double>(rateOut);
        const double lowRate = std::min(rIn, rOut);
        const double Fp = std::min(20000.0, 0.45 * lowRate);
        if (rIn > rOut) {
            // decimacao: corte em 0.49 da Nyquist da taxa de saida
            cutoff = 0.49 * rOut / rIn;
            const double Fs = std::min(rOut - Fp, 0.5 * rIn);
            fp = Fp / rIn;
            fs = Fs / rIn;
        } else {
            // interpolacao: corte em 0.49 da Nyquist da entrada
            cutoff = 0.49;
            const double Fs = rIn - Fp;
            fp = Fp / rIn;
            fs = Fs / rIn;
        }
    }

    static int calcTaps(double fp, double fs) noexcept {
        double df = fs - fp;
        if (df < 1e-6) df = 1e-6;
        int n = static_cast<int>(std::ceil(3.9 / df));
        n = ((n + 3) / 4) * 4;
        if (n < 20) n = 20;
        if (n > kMaxTapsStage) n = kMaxTapsStage;
        return n;
    }

    static void buildStage(int taps, double cutoff, float* base) noexcept {
        const int half = taps / 2;
        const double invI0 = 1.0 / besselI0(kKaiserBeta);
        double row0[kMaxTapsStage];
        double tmp[kMaxTapsStage];

        for (int p = 0; p < kPhases; ++p) {
            const double frac = static_cast<double>(p) / static_cast<double>(kPhases);
            double sum = 0.0;
            for (int t = 0; t < taps; ++t) {
                const double x = static_cast<double>(t - (half - 1)) - frac;
                const double s = (std::fabs(x) < 1e-12)
                    ? (2.0 * cutoff)
                    : (std::sin(2.0 * kPi * cutoff * x) / (kPi * x));
                const double u = (x + static_cast<double>(half)) / static_cast<double>(taps);
                double w = 0.0;
                if (u > 0.0 && u < 1.0) {
                    const double v = 2.0 * u - 1.0;
                    w = besselI0(kKaiserBeta * std::sqrt(std::max(0.0, 1.0 - v * v))) * invI0;
                }
                const double val = s * w;
                tmp[t] = val;
                sum += val;
            }
            const double inv = (std::fabs(sum) > 1e-12) ? (1.0 / sum) : 1.0;
            float* dst = base + p * taps;
            for (int t = 0; t < taps; ++t) {
                const double v = tmp[t] * inv;
                dst[t] = static_cast<float>(v);
                if (p == 0) row0[t] = v;
            }
        }
        // Linha kPhases corresponde a frac = 1.0: igual a linha 0 deslocada de 1 tap.
        float* last = base + kPhases * taps;
        last[0] = 0.0f;
        for (int t = 1; t < taps; ++t) last[t] = static_cast<float>(row0[t - 1]);
    }

    static inline float evalTap(const float* __restrict x, int taps,
                                double frac, const float* __restrict tbl) noexcept {
        double scaled = frac * static_cast<double>(kPhases);
        int p0 = static_cast<int>(scaled);
        float alpha = static_cast<float>(scaled - static_cast<double>(p0));
        if (p0 < 0) { p0 = 0; alpha = 0.0f; }
        if (p0 >= kPhases) { p0 = kPhases - 1; alpha = 1.0f; }
        const float* r0 = tbl + p0 * taps;
        float acc = 0.0f;
        if (alpha == 0.0f) {
            for (int t = 0; t < taps; ++t) acc += x[t] * r0[t];
        } else {
            const float* r1 = r0 + taps;
            for (int t = 0; t < taps; ++t) {
                const float w = r0[t] + alpha * (r1[t] - r0[t]);
                acc += x[t] * w;
            }
        }
        return acc;
    }

    inline bool fifoEmpty() const noexcept {
        return fifoWrite_ == fifoRead_;
    }

    inline void pushFifo(float v) noexcept {
        const uint32_t next = (fifoWrite_ + 1u) & static_cast<uint32_t>(kFifoMask);
        if (next == fifoRead_) { ++overflowSkips_; return; } // protecao; nao ocorre no uso normal
        fifo_[fifoWrite_] = v;
        fifoWrite_ = next;
    }

    int hostRate_  = 48000;
    int modelRate_ = 48000;
    bool active_   = false;
    double stepIn_  = 1.0;
    double stepOut_ = 1.0;
    int tapsIn_ = 0;
    int tapsOut_ = 0;

    uint64_t inStart_ = 0, inOutIdx_ = 0;
    uint64_t outStart_ = 0, outOutIdx_ = 0;

    alignas(16) std::array<float, kRows * kMaxTapSum> coef_{};
    std::array<float, kMaxTapsStage> inHist_{};
    std::array<float, kMaxTapsStage> outHist_{};
    std::array<float, kMaxModelOut> modelOut_{};

    std::array<float, kFifoCap> fifo_{};
    uint32_t fifoRead_ = 0;
    uint32_t fifoWrite_ = 0;
    uint32_t underruns_ = 0;
    uint32_t overflowSkips_ = 0;
};

} // namespace mx5_p1
