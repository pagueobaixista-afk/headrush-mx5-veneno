// MX5 VENENO - @JOHNSTARCZ (Starcz), 2026 | SPDX-License-Identifier: GPL-3.0-or-later
//
// Afinador LOW (teste por LD_PRELOAD): intercepta snd_pcm_readi (captura ALSA da MX5: S32_LE, 2 canais, 48 amostras),
// copia a entrada para um anel (custo minimo na thread de audio) e calcula a nota (McLeod) numa thread propria,
// so enquanto existir /tmp/mx5_tuner_on (a tela do afinador cria/apaga). Nao mexe no som.
// Saida: /tmp/mx5_tuner.txt. Desliga com NAM/nam_tunerlow_off.txt.
#include "tuner_mpm.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <chrono>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <dlfcn.h>
#include <sys/stat.h>
#include <ctime>

namespace {
constexpr int kRing = 1 << 16;
float g_ring[kRing];
std::atomic<uint32_t> g_w{0};
std::atomic<uint64_t> g_calls{0};
std::atomic<int> g_nf{0};
inline int64_t agora_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

using ReadiFn = long (*)(void*, void*, unsigned long);
ReadiFn g_readi = nullptr;
std::atomic<float> g_rms[2];
std::atomic<int> g_canal{-1};
} // namespace

extern "C" __attribute__((visibility("default"))) long snd_pcm_readi(void* pcm, void* buf, unsigned long frames)
{
  if (!g_readi) g_readi = reinterpret_cast<ReadiFn>(dlsym(RTLD_NEXT, "snd_pcm_readi"));
  const long r = g_readi ? g_readi(pcm, buf, frames) : -1;
  if (r > 0 && buf && r <= 4096) {
    const int32_t* s = static_cast<const int32_t*>(buf);
    int c = g_canal.load(std::memory_order_relaxed);
    if (c < 0) c = 0;
    uint32_t w = g_w.load(std::memory_order_relaxed);
    float e0 = 0, e1 = 0;
    for (long i = 0; i < r; ++i) {
      const float a = s[2 * i] * (1.f / 2147483648.f), b = s[2 * i + 1] * (1.f / 2147483648.f);
      e0 += a * a; e1 += b * b;
      g_ring[(w + i) & (kRing - 1)] = c == 0 ? a : b;
    }
    g_w.store(w + uint32_t(r), std::memory_order_release);
    g_rms[0].store(0.99f * g_rms[0].load(std::memory_order_relaxed) + 0.01f * e0 / r, std::memory_order_relaxed);
    g_rms[1].store(0.99f * g_rms[1].load(std::memory_order_relaxed) + 0.01f * e1 / r, std::memory_order_relaxed);
    g_nf.store(int(r), std::memory_order_relaxed);
    g_calls.fetch_add(1, std::memory_order_relaxed);
  }
  return r;
}

namespace {
void worker()
{
  setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10);
  static tunerlow::Detector det; det.init(48000.f);
  static const char* NM[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
  uint32_t r = g_w.load(std::memory_order_acquire);
  static float tmp[4096];
  int seq = 0; bool vazio = true; uint64_t calls0 = 0; int64_t t_stat = agora_ms();
  float cps = 0;
  for (;;) {
    usleep(50000);
    const uint32_t w = g_w.load(std::memory_order_acquire);
    uint32_t n = w - r; if (n > kRing) { r = w - kRing; n = kRing; }
    while (n > 0) { const uint32_t k = n > 4096 ? 4096 : n; for (uint32_t i = 0; i < k; ++i) tmp[i] = g_ring[(r + i) & (kRing - 1)]; det.push(tmp, int(k)); r += k; n -= k; }
    const int64_t now = agora_ms();
    if (now - t_stat >= 1000) { const uint64_t c = g_calls.load(); cps = float(c - calls0) * 1000.f / float(now - t_stat); calls0 = c; t_stat = now; }
    bool ativo = false;
    { struct stat stt; if (stat("/tmp/mx5_tuner_on", &stt) == 0 && time(nullptr) - stt.st_mtime <= 2) { if (FILE* f = std::fopen("/tmp/mx5_tuner_on", "r")) { ativo = std::fgetc(f) == '1'; std::fclose(f); } } }
    { // canal com sinal (a entrada do instrumento); escolhe o mais forte quando um passa o outro por 10 dB
      const float a = g_rms[0].load(), bq = g_rms[1].load();
      if (a > 10.f * bq && a > 1e-9f) g_canal.store(0); else if (bq > 10.f * a && bq > 1e-9f) g_canal.store(1);
    }
    float ref = 440.f;
    if (FILE* f = std::fopen("/tmp/mx5_tuner_ref", "r")) { float v; if (std::fscanf(f, "%f", &v) == 1 && v > 400 && v < 480) ref = v; std::fclose(f); }
    char line[256];
    if (!ativo) {
      if (vazio) continue;
      std::snprintf(line, sizeof line, "ok=0 ativo=0 seq=%d chamadas_s=%.0f\n", ++seq, cps); vazio = true;
    } else {
      const auto t0 = std::chrono::steady_clock::now();
      const tunerlow::Result res = det.analyse();
      const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
      int idx = 0, oit = 0; float c = 0;
      if (res.ok) tunerlow::nota(res.hz, ref, idx, oit, c);
      std::snprintf(line, sizeof line, "ok=%d ativo=1 hz=%.3f nota=%s oit=%d cents=%+.1f clar=%.2f rms=%.1f ref=%.1f seq=%d chamadas_s=%.0f nf=%d canal=%d rms0=%.1f rms1=%.1f ms=%.2f\n",
                    res.ok ? 1 : 0, res.hz, res.ok ? NM[idx] : "-", oit, c, res.clarity, res.rms_db, ref, ++seq, cps, g_nf.load(), g_canal.load(), 10.f*std::log10(g_rms[0].load()+1e-20f), 10.f*std::log10(g_rms[1].load()+1e-20f), ms);
      vazio = false;
    }
    if (FILE* f = std::fopen("/tmp/mx5_tuner.tmp", "w")) { std::fputs(line, f); std::fclose(f); std::rename("/tmp/mx5_tuner.tmp", "/tmp/mx5_tuner.txt"); }
  }
}

__attribute__((constructor)) void install()
{
  char exe[256]; const ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
  if (n <= 0) return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0) return;
  if (access("/media/az01-internal/Evil/usb_mnt/NAM/nam_tunerlow_off.txt", F_OK) == 0) return;
  g_readi = reinterpret_cast<ReadiFn>(dlsym(RTLD_NEXT, "snd_pcm_readi"));
  std::thread(worker).detach();
  if (FILE* lg = std::fopen("/tmp/tunerlow.log", "w")) { std::fprintf(lg, "tunerlow: escutando snd_pcm_readi (%p)\n", (void*)g_readi); std::fclose(lg); }
}
} // namespace
