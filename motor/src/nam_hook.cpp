// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Motor inteiro numa unidade so: NAM A2 Pro (nam_host.hpp) e, daqui para baixo, os outros pedais, o status das telas,
// o ajuste do som USB e o registrador de travamento.
#include "veneno_targets.h"
#include "nam_host.hpp"

// ---------------------------------------------------------------------------------------
// Drop Tune proprio (ver drop_tune.h)
#include <sys/mman.h>
#include <fcntl.h>
#include "drop_tune.h"
#include "rvndrop.hpp"
namespace dropt
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
inline uintptr_t get_kTabela() { return veneno::target().panner.tabela; }
inline uint32_t get_kOrigProcess() { return veneno::target().panner.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};

// TCHUG: realce da palhetada abafada (djent 34" -> Drop F). 0 = nada (som identico ao drop puro).
// 1) ataque: envelope rapido contra lento -> ate +9 dB nos primeiros ms da nota;
// 2) aperto: quando a nota esta caindo, puxa o volume para baixo (ate -6 dB) -> palm mute mais seco;
// 3) estalo: pico em 2 kHz (ate +3 dB) + corte de lama em 220 Hz (ate -3,5 dB, Q 1,2) -> tira o "borrachudo" do pitch-shifter.
// hard (chave MODE em TCHUG): ataque ate +12 dB e aperto ate -12 dB.
struct Tchug
{
  float ef = 0.f, es = 0.f, g = 1.f, amt = 0.f, amt_t = 0.f;
  bool hard = false, eq_on = false;
  float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1 = 0.f, z2 = 0.f;
  float mb0 = 1.f, mb1 = 0.f, mb2 = 0.f, ma1 = 0.f, ma2 = 0.f, mz1 = 0.f, mz2 = 0.f; // corte 220 Hz
  void reset() { ef = es = z1 = z2 = mz1 = mz2 = 0.f; g = 1.f; amt = 0.f; amt_t = 0.f; eq_on = false; }
  void set(float t) { amt_t = std::clamp(t, 0.f, 1.f); }
  void step_coef()
  {
    if (amt_t == amt) return;
    const float d = amt_t - amt;
    amt = std::fabs(d) <= 0.05f ? amt_t : amt + (d > 0.f ? 0.05f : -0.05f);
    const float t = amt;
    {
      const float A = std::pow(10.f, 3.f * t / 40.f), w = 2.f * 3.14159265f * 2000.f / 48000.f;
      const float al = std::sin(w) / (2.f * 0.9f), c = std::cos(w), a0 = 1.f + al / A;
      b0 = (1.f + al * A) / a0; b1 = -2.f * c / a0; b2 = (1.f - al * A) / a0; a1 = -2.f * c / a0; a2 = (1.f - al / A) / a0;
    }
    {
      const float A = std::pow(10.f, -3.5f * t / 40.f), w = 2.f * 3.14159265f * 220.f / 48000.f;
      const float al = std::sin(w) / (2.f * 1.2f), c = std::cos(w), a0 = 1.f + al / A;
      mb0 = (1.f + al * A) / a0; mb1 = -2.f * c / a0; mb2 = (1.f - al * A) / a0; ma1 = -2.f * c / a0; ma2 = (1.f - al / A) / a0;
    }
  }
  void run(float* x, int n)
  {
    step_coef();
    if (amt > 0.001f) eq_on = true;
    else if (eq_on)
    {
      const float m = std::max(std::max(std::fabs(z1), std::fabs(z2)), std::max(std::fabs(mz1), std::fabs(mz2)));
      if (m < 1e-6f && std::fabs(g - 1.f) < 1e-4f) { eq_on = false; ef = es = z1 = z2 = mz1 = mz2 = 0.f; g = 1.f; return; }
    }
    else { ef = es = 0.f; g = 1.f; return; }
    const float fa = 0.0408f, fr = 0.00104f, sa = 0.00139f, sr = 0.000139f; // 0,5 / 20 ms e 15 / 150 ms
    for (int i = 0; i < n; ++i)
    {
      const float a = std::fabs(x[i]);
      ef += (a - ef) * (a > ef ? fa : fr);
      es += (a - es) * (a > es ? sa : sr);
      float r = (ef + 1e-5f) / (es + 1e-5f); // > 1 no ataque, < 1 na queda
      r = std::clamp(r, 0.25f, 4.f);
      const float db = (r >= 1.f ? (hard ? 1.f : 0.75f) : (hard ? 1.f : 0.5f)) * amt * 20.f * std::log10(r);
      const float gt = amt <= 0.001f ? 1.f : std::pow(10.f, std::clamp(db, hard ? -12.f : -6.f, hard ? 12.f : 9.f) / 20.f);
      g += (gt - g) * 0.02f;
      const float v = x[i] * g;
      const float y1 = b0 * v + z1;
      z1 = b1 * v - a1 * y1 + z2;
      z2 = b2 * v - a2 * y1;
      const float y2 = mb0 * y1 + mz1;
      mz1 = mb1 * y1 - ma1 * y2 + mz2;
      mz2 = mb2 * y1 - ma2 * y2;
      x[i] = y2;
    }
  }
};

// TIGHT: passa-altas ressonante suave (30 -> 100 Hz, Q 0,7 -> 1,4): tira o grave solto e marca o "tchug". 0 = desligado.
struct Tight
{
  float amt = 0.f, amt_t = 0.f, b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1 = 0.f, z2 = 0.f;
  bool on = false;
  void reset() { z1 = z2 = 0.f; amt = amt_t = 0.f; on = false; }
  void set(float t) { amt_t = std::clamp(t, 0.f, 1.f); }
  void step_coef()
  {
    if (std::fabs(amt_t - amt) < 0.001f) return;
    const float d = amt_t - amt;
    amt = std::fabs(d) <= 0.05f ? amt_t : amt + (d > 0.f ? 0.05f : -0.05f);
    const float w = 2.f * 3.14159265f * (30.f + 70.f * amt) / 48000.f, q = 0.7f + 0.7f * amt;
    const float al = std::sin(w) / (2.f * q), c = std::cos(w), a0 = 1.f + al;
    b0 = (1.f + c) * 0.5f / a0; b1 = -(1.f + c) / a0; b2 = b0; a1 = -2.f * c / a0; a2 = (1.f - al) / a0;
  }
  void run(float* x, int n)
  {
    step_coef();
    if (amt > 0.01f) on = true;
    else if (on)
    {
      if (std::max(std::fabs(z1), std::fabs(z2)) < 1e-6f) { on = false; z1 = z2 = 0.f; return; }
    }
    else return;
    const float wet = std::clamp(amt * 10.f, 0.f, 1.f); // crossfade suave 0..0.1 para ligar/desligar sem estalo
    for (int i = 0; i < n; ++i)
    {
      const float v = x[i], y = b0 * v + z1;
      z1 = b1 * v - a1 * y + z2;
      z2 = b2 * v - a2 * y;
      x[i] = v + wet * (y - v);
    }
  }
};

struct Inst
{
  Tchug fx[2];
  Tight tg[2];
  std::atomic<void*> key{nullptr};
  uint64_t last_use = 0;
  DropTune ch[2];
  RvnDrop rv[2];
  bool antigo = false;
  bool was_off = true;
  float gain = 1.f, mix = 1.f;
  int kind = -1; // 1 = "Drop Tune" (Drop Starcz, algoritmo novo); 0 = "Drop Tune 2" (original)
};

// O involucro do pedal fica logo antes do motor, na mesma alocacao, e aponta para ele em +0x270.
int kind_of(void* this_)
{
  const uint32_t self = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this_));
  const uint32_t* p = reinterpret_cast<const uint32_t*>(this_);
  for (int k = 1; k <= 0x100; ++k)
  {
    if (p[-k] != self)
      continue;
    const uint32_t* wr = reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(p - k) - 0x270);
    if (reinterpret_cast<const uint32_t*>(this_) - wr > 0x140 || wr[0] != veneno::target().drop_wrapper_vt)
      continue;
    const uint32_t q = wr[0x27c / 4];
    if (q < 0x2000000 || (q & 3))
      return 0;
    const uint32_t* qd = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(q));
    if (qd[0] != veneno::target().drop_nameobj_vt)
      return 0;
    const uint32_t ptr = qd[5], size = qd[6];
    if (size < 9 || size > 40 || ptr < 0x2000000)
      return 0;
    const char* name = reinterpret_cast<const char*>(static_cast<uintptr_t>(ptr));
    return name[size - 1] == '2' ? 0 : 1; // "Drop Tune" = Drop Starcz; "Drop Tune 2" = original
  }
  return 0;
}
Inst g_inst[6]; // 6 slots + reciclagem LRU (sem aumentar BSS; trocas infinitas de rig)
uint64_t g_use_seq = 0;

// Autoteste (diagnostico): com o arquivo /tmp/drop_test_in.f32 (float32 mono 48 kHz) presente, o pedal
// processa esse sinal no lugar da entrada, grava o resultado em /tmp/drop_test_out.f32 e deixa a
// saida muda enquanto isso. Serve para conferir o pedal no aparelho sem cabo de reamp.
std::atomic<int> g_test{0}; // 0 parado, 1 carregado, 2 rodando, 3 terminou
std::atomic<bool> g_antigo{false}; // true = Drop anterior (nam_drop_antigo.txt)
std::atomic<bool> g_use_orig{false}; // /tmp/drop_original existe: toca o Drop Tune original (comparacao A/B)
std::vector<float> g_tin, g_tout, g_tnat; // entrada, saida do novo, saida do original
size_t g_tpos = 0;
void test_watcher()
{
  static const std::string kAntigo = (pasta_nam() / "nam_drop_antigo.txt").string();
  g_antigo.store(access(kAntigo.c_str(), F_OK) == 0);
  em_fundo([]() {
    thread_calma();
    for (;;)
    {
      sleep(1);
      g_use_orig.store(access("/tmp/drop_original", F_OK) == 0, std::memory_order_relaxed);
      g_antigo.store(access("/tmp/drop_antigo", F_OK) == 0 || access(kAntigo.c_str(), F_OK) == 0, std::memory_order_relaxed);
      if (g_test.load() == 0 && access("/tmp/drop_test_in.f32", R_OK) == 0)
      {
        if (FILE* f = std::fopen("/tmp/drop_test_in.f32", "rb"))
        {
          std::fseek(f, 0, SEEK_END);
          const long n = std::ftell(f) / 4;
          std::fseek(f, 0, SEEK_SET);
          if (n > 0 && n < 48000 * 120)
          {
            g_tin.assign(static_cast<size_t>(n), 0.f);
            g_tout.assign(static_cast<size_t>(n), 0.f);
            g_tnat.assign(static_cast<size_t>(n), 0.f);
            if (std::fread(g_tin.data(), 4, static_cast<size_t>(n), f) == static_cast<size_t>(n))
            {
              g_tpos = 0;
              g_test.store(1);
            }
          }
          std::fclose(f);
        }
        std::remove("/tmp/drop_test_in.f32");
      }
      else if (g_test.load() == 0 && access("/tmp/drop_tap", F_OK) == 0)
      { // escuta: grava 20 s da entrada real do pedal (em drop_test_nat.f32) e da saida (drop_test_out.f32)
        std::remove("/tmp/drop_tap");
        const size_t n = 48000 * 20;
        g_tin.assign(n, 0.f);
        g_tout.assign(n, 0.f);
        g_tnat.assign(n, 0.f);
        g_tpos = 0;
        g_test.store(4);
      }
      else if (g_test.load() == 0 && access("/tmp/drop_inject.f32", R_OK) == 0)
      { // gerador: o Drop Starcz toca este arquivo como se fosse a saida dele (sinal de teste para o resto da cadeia)
        if (FILE* f = std::fopen("/tmp/drop_inject.f32", "rb"))
        {
          std::fseek(f, 0, SEEK_END);
          const long n = std::ftell(f) / 4;
          std::fseek(f, 0, SEEK_SET);
          if (n > 0 && n < 48000 * 120)
          {
            g_tin.assign(static_cast<size_t>(n), 0.f);
            if (std::fread(g_tin.data(), 4, static_cast<size_t>(n), f) == static_cast<size_t>(n))
            {
              g_tpos = 0;
              g_test.store(6);
            }
          }
          std::fclose(f);
        }
        std::remove("/tmp/drop_inject.f32");
      }
      else if (g_test.load() == 3)
      {
        if (FILE* f = std::fopen("/tmp/drop_test_out.tmp", "wb"))
        {
          std::fwrite(g_tout.data(), 4, g_tout.size(), f);
          std::fclose(f);
          if (FILE* f2 = std::fopen("/tmp/drop_test_nat.f32", "wb"))
          {
            std::fwrite(g_tnat.data(), 4, g_tnat.size(), f2);
            std::fclose(f2);
          }
          std::rename("/tmp/drop_test_out.tmp", "/tmp/drop_test_out.f32");
        }
        g_test.store(0);
      }
    }
  });
}

// TIMBRE: 0% = drop cru, 50% = corpo do som seco (neutro), 100% = +6 dB de medios (os presets de fabrica do pedal vem em 100%)
inline float tone_of(float mix) { return mix * 2.f; }

Inst* inst_for(void* key)
{
  const uint64_t now = ++g_use_seq;
  for (auto& i : g_inst)
    if (i.key.load(std::memory_order_relaxed) == key)
    {
      i.last_use = now;
      return &i;
    }
  for (auto& i : g_inst)
  {
    void* e = nullptr;
    if (i.key.compare_exchange_strong(e, key))
    {
      i.last_use = now;
      i.was_off = true;
      i.kind = -1;
      return &i;
    }
  }
  // Pool cheio: recicla o slot menos usado recentemente (LRU, mesmo fio de audio)
  Inst* victim = &g_inst[0];
  for (auto& i : g_inst)
    if (i.last_use < victim->last_use)
      victim = &i;
  victim->key.store(key, std::memory_order_relaxed);
  victim->last_use = now;
  victim->was_off = true;
  victim->kind = -1;
  return victim;
}

void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx);
void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{ // rampa ao ligar/desligar
  bypfade::run(this_, in, nch, out, nf, [&] { process_core(this_, p2, in, nch, out, nf, flags, ctx); });
}
void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  Inst* I = (this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0]) ? inst_for(this_) : nullptr;
  if (I && I->kind < 0)
  {
    I->kind = 1; // todo Panner e Drop Starcz
    nam_a2_log("drop: instancia %p = %s", this_, "Drop Starcz (Panner)");
  }
  if (!I || I->kind != 1 || bypfade::byp(this_) || (g_use_orig.load(std::memory_order_relaxed) && g_test.load(std::memory_order_relaxed) == 0))
  { // desligado ou caso inesperado: comportamento original
    if (I)
      I->was_off = true;
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }
  sem_denormais();
  // parametros do Panner: Depth -> intervalo, Shape -> TIMBRE, Delay -> LEVEL
  float depth, shape, pan;
  std::memcpy(&depth, m + 0x370, 4);
  std::memcpy(&shape, m + 0x384, 4);
  std::memcpy(&pan, m + 0x358, 4);
  const int sidx = static_cast<int>(std::clamp(depth, 0.f, 1.f) * 23.f + 0.5f); // 0..100% = 24 passos
  const float semis = static_cast<float>(sidx < 12 ? sidx - 12 : sidx - 11); // -12..-1 (DROP) e +1..+12 (CAPO)
  float mix_t = std::clamp(shape, 0.f, 1.f);
  float panv;
  std::memcpy(&panv, m + 0x344, 4);
  const float tchug = std::clamp((panv + 1.f) * 0.5f, 0.f, 1.f); // PAN: -100..100 = TCHUG 0..100 %
  float ratev;
  std::memcpy(&ratev, m + 0x364, 4);
  const bool mode_tchug = m[0x618] != 0; // chave SYNC (escondida na tela): ligada, o Rate vira andamento -> TIGHT desligado
  const float tight = mode_tchug ? 0.f : std::clamp(std::log(std::max(ratev, 0.1f) * 10.f) / 4.7875f, 0.f, 1.f); // RATE 0,1..12 Hz (log) = TIGHT 0..100 %
  const float gain_t = std::pow(10.f, std::clamp(pan / 0.03f, -1.f, 1.f) * 12.f / 20.f); // -12 .. +12 dB
  const bool ant = g_antigo.load(std::memory_order_relaxed);
  if (I->was_off || ant != I->antigo)
  {
    I->antigo = ant;
    I->ch[0].reset();
    I->ch[1].reset();
    I->rv[0].reset();
    I->rv[1].reset();
    I->fx[0].reset();
    I->fx[1].reset();
    I->tg[0].reset();
    I->tg[1].reset();
    I->gain = gain_t;
    I->mix = mix_t;
    I->was_off = false;
  }
  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  const size_t bytes = static_cast<size_t>(nf) * sizeof(float);
  const bool same = n2 == 2 && in[1] && out[1] && (in[0] == in[1] || std::memcmp(in[0], in[1], bytes) == 0);
  float wet[1024];
  int tst = g_test.load(std::memory_order_relaxed);
  // motor do Drop: RvnDrop ou o anterior, mesmos controles
  const auto drop = [&](uint32_t c, const float* x, float pun) {
    if (ant) { I->ch[c].set_semitones(semis); I->ch[c].punch = pun; I->ch[c].set_tone(tone_of(mix_t)); I->ch[c].process(x, wet, nf); }
    else { I->rv[c].set_semitones(semis); I->rv[c].punch = pun; I->rv[c].set_tone(tone_of(mix_t)); I->rv[c].process(x, wet, nf); }
  };
  if (tst == 1)
  {
    I->ch[0].reset();
    I->rv[0].reset();
    g_test.store(2);
    tst = 2;
  }
  if (tst == 6)
  {
    if (g_tpos + static_cast<size_t>(nf) > g_tin.size())
      g_test.store(0);
    else
    {
      for (uint32_t c = 0; c < n2; ++c)
        if (out[c])
        {
          if (c < 2) std::memcpy(out[c], &g_tin[g_tpos], bytes);
          else std::memset(out[c], 0, bytes);
        }
      g_tpos += static_cast<size_t>(nf);
      return;
    }
  }
  if (tst == 2)
  {
    if (g_tpos + static_cast<size_t>(nf) > g_tin.size())
      g_test.store(3);
    else
    {
      drop(0, &g_tin[g_tpos], 1.f);
      I->fx[0].hard = false;
      I->fx[0].set(tchug);
      I->fx[0].run(wet, nf);
      I->tg[0].set(tight);
      I->tg[0].run(wet, nf);
      for (int32_t i = 0; i < nf; ++i)
        g_tout[g_tpos + i] = wet[i] * gain_t;
      { // o original com o mesmo sinal, em buffers proprios
        static float tb_in[6][1024], tb_out[6][1024];
        float* ip[6];
        float* op[6];
        const uint32_t nn = n2;
        for (uint32_t c = 0; c < nn; ++c)
        {
          std::memcpy(tb_in[c], &g_tin[g_tpos], bytes);
          std::memset(tb_out[c], 0, bytes);
          ip[c] = tb_in[c];
          op[c] = tb_out[c];
        }
        g_orig(this_, p2, ip, nn, op, nf, flags, ctx);
        std::memcpy(&g_tnat[g_tpos], tb_out[0], bytes);
      }
      g_tpos += static_cast<size_t>(nf);
      for (uint32_t c = 0; c < n2; ++c)
        if (out[c])
          std::memset(out[c], 0, bytes);
      return;
    }
  }
  const float g0 = I->gain, dg = (gain_t - g0) / nf;
  for (uint32_t c = 0; c < n2; ++c)
  {
    if (!in[c] || !out[c])
      continue;
    if (c == 1 && same)
    {
      if (out[1] != out[0])
        std::memcpy(out[1], out[0], bytes);
      continue;
    }
    const bool tap = c == 0 && tst == 4 && g_tpos + static_cast<size_t>(nf) <= g_tnat.size();
    if (tap)
      std::memcpy(&g_tnat[g_tpos], in[0], bytes);
    drop(c, in[c], 1.f + 0.35f * tchug);
    I->fx[c].hard = false;
    I->fx[c].set(tchug);
    I->fx[c].run(wet, nf);
    I->tg[c].set(tight);
    I->tg[c].run(wet, nf);
    float g = g0;
    if (mode_tchug) // MIX: limpo + drop (SYNC ligado)
      for (int32_t i = 0; i < nf; ++i)
      {
        out[c][i] = (0.7071f * in[c][i] + 0.7071f * wet[i]) * g;
        g += dg;
      }
    else
      for (int32_t i = 0; i < nf; ++i)
      {
        out[c][i] = wet[i] * g;
        g += dg;
      }
    if (tap)
    {
      std::memcpy(&g_tout[g_tpos], out[0], bytes);
      g_tpos += static_cast<size_t>(nf);
      if (g_tpos + 1024 > g_tnat.size())
        g_test.store(3);
    }
  }
  I->gain = gain_t;
  I->mix = mix_t;
  // canais acima do 2 NAO sao tocados: o Evil pode informar nch = 6 com so 2 ponteiros validos
  // (travava o app ao trocar de rig: memcpy com ponteiro lixo, achado pelo registrador de travamento em 22/11)
  g_blocks.fetch_add(1, std::memory_order_relaxed);
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0)
    return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0)
    return;
  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_drop_off.txt", ec))
  {
    nam_a2_log("drop: desligado (nam_drop_off.txt), fica o original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0)
    return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("drop: tabela do Panner diferente do esperado (%x), fica o original", w[8]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0)
  {
    nam_a2_log("drop: mprotect falhou, fica o original");
    return;
  }
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC); // a pagina fica no segmento r-x do Evil
  test_watcher();
  nam_a2_log("drop: Drop Starcz instalado no Panner");
}
} // namespace dropt

// ---------------------------------------------------------------------------------------
// IR longo
#include <semaphore.h>
#include "fftconvolver/FFTConvolver.h"
#include "fftconvolver/TwoStageFFTConvolver.h"
namespace irl
{
constexpr int kR = 16384, kM = kR - 1;
constexpr const char* kIrDir = "/media/az01-internal/Evil/usb_mnt/Impulse Responses";
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
extern Fn g_orig;

struct Conv
{ // cauda curta: particao uniforme; cauda longa: dois estagios
  fftconvolver::FFTConvolver u;
  fftconvolver::TwoStageFFTConvolver t2;
  bool two = false;
  bool init(int B, const float* h, size_t n)
  {
    two = n > 48000; // era 16384: a FFT grande a cada 4096 amostras atrasava o audio na troca de rig
    return two ? t2.init(static_cast<size_t>(B), 4096, h, n) : u.init(static_cast<size_t>(B), h, n);
  }
  void run(const float* in, float* out, int n)
  {
    if (two)
      t2.process(in, out, static_cast<size_t>(n));
    else
      u.process(in, out, static_cast<size_t>(n));
  }
};

struct Tail
{
  std::atomic<void*> key{nullptr};
  std::atomic<uint64_t> last_use{0};
  float in[2][kR], out[2][kR];
  std::atomic<uint64_t> wpos{0}, done{0}, start{0};
  std::atomic<bool> ready{false};
  std::atomic<int> nch{1};
  std::mutex mx; // thread da cauda x thread que carrega
  std::unique_ptr<Conv> cv[2];
  int B = 512, N = 2048;
  uint32_t sig = 0;
  size_t tail_len = 0;
  float zl[2][4] = {{0}}, zh[2][4] = {{0}}; // estados dos filtros (so a thread de audio)
  std::atomic<uint32_t> under{0};
  // nivel automatico: 1/raiz(energia do arquivo). Com Gain em 0 dB o bloco fica com o mesmo volume medio do som sem IR.
  std::atomic<float> norm{1.f};
  float norm_cur = 1.f; // rampa suave de ~5 ms para nao estalar ao carregar IR
  // IR em uso visto pela thread de audio x IR para o qual a cauda pronta foi montada
  uint32_t aud_b = 0, aud_n = 0, aud_sig = 0;
  float aud_t[8] = {0};
  std::atomic<uint32_t> cauda_sig{0};
};
std::atomic<bool> g_ir_original{false}; // /tmp/ir_original
Tail g_tail[8]; // 8 slots + reciclagem LRU segura com try_lock (sem aumentar BSS; trocas infinitas de rig)
uint64_t g_tail_seq = 0;
sem_t g_sem;
std::atomic<bool> g_worker_on{false};
std::atomic<uint32_t> g_skip{0}; // blocos pulados porque o anel foi sobrescrito antes da convolucao

Tail* tail_for(void* key)
{
  const uint64_t now = ++g_tail_seq;
  for (auto& t : g_tail)
    if (t.key.load(std::memory_order_relaxed) == key)
    {
      t.last_use.store(now, std::memory_order_relaxed);
      return &t;
    }
  for (auto& t : g_tail)
  {
    void* e = nullptr;
    if (t.key.compare_exchange_strong(e, key))
    {
      t.last_use.store(now, std::memory_order_relaxed);
      t.norm_cur = 1.f;
      return &t;
    }
  }
  // Pool cheio: recicla o slot menos usado cujo mutex esteja livre (nunca bloqueia a thread de audio)
  Tail* victim = nullptr;
  uint64_t best = UINT64_MAX;
  for (auto& t : g_tail)
  {
    const uint64_t u = t.last_use.load(std::memory_order_relaxed);
    if (u < best)
    {
      if (t.mx.try_lock())
      {
        if (victim) victim->mx.unlock();
        victim = &t;
        best = u;
      }
    }
  }
  if (!victim)
    return nullptr;
  victim->ready.store(false, std::memory_order_release);
  victim->sig = 0;
  victim->norm.store(1.f, std::memory_order_relaxed);
  victim->norm_cur = 1.f;
  victim->aud_b = victim->aud_n = victim->aud_sig = 0;
  victim->wpos.store(0, std::memory_order_relaxed);
  victim->done.store(0, std::memory_order_relaxed);
  victim->start.store(0, std::memory_order_relaxed);
  std::memset(victim->zl, 0, sizeof(victim->zl));
  std::memset(victim->zh, 0, sizeof(victim->zh));
  victim->key.store(key, std::memory_order_release);
  victim->last_use.store(now, std::memory_order_relaxed);
  victim->mx.unlock();
  return victim;
}

struct IrFile
{
  std::string path;
  int rate = 0, ch = 0, bits = 0, fmt = 0;
  long data_off = 0, frames = 0;
  long frames48 = 0; // tamanho depois de convertido para 48 kHz
  float head[128];
};
std::vector<IrFile> g_files;

bool wav_open(const std::string& path, IrFile& f, FILE*& fp)
{
  fp = std::fopen(path.c_str(), "rb");
  if (!fp)
    return false;
  uint8_t hd[12];
  if (std::fread(hd, 1, 12, fp) != 12 || std::memcmp(hd, "RIFF", 4) || std::memcmp(hd + 8, "WAVE", 4))
    return false;
  bool have_fmt = false;
  for (;;)
  {
    uint8_t ck[8];
    if (std::fread(ck, 1, 8, fp) != 8)
      return false;
    const uint32_t len = ck[4] | (ck[5] << 8) | (ck[6] << 16) | (static_cast<uint32_t>(ck[7]) << 24);
    if (!std::memcmp(ck, "fmt ", 4))
    {
      uint8_t b[40] = {0};
      const size_t want = std::min<size_t>(len, sizeof b);
      if (std::fread(b, 1, want, fp) != want)
        return false;
      f.fmt = b[0] | (b[1] << 8);
      f.ch = b[2] | (b[3] << 8);
      f.rate = b[4] | (b[5] << 8) | (b[6] << 16) | (b[7] << 24);
      f.bits = b[14] | (b[15] << 8);
      if (f.fmt == 0xfffe && want >= 26)
        f.fmt = b[24] | (b[25] << 8);
      if (len > want)
        std::fseek(fp, static_cast<long>(len - want), SEEK_CUR);
      have_fmt = true;
    }
    else if (!std::memcmp(ck, "data", 4))
    {
      if (!have_fmt || f.ch < 1 || f.ch > 8)
        return false;
      f.data_off = std::ftell(fp);
      f.frames = static_cast<long>(len / static_cast<uint32_t>(f.ch * (f.bits / 8)));
      return (f.fmt == 1 && (f.bits == 16 || f.bits == 24 || f.bits == 32)) || (f.fmt == 3 && f.bits == 32);
    }
    else
      std::fseek(fp, static_cast<long>(len + (len & 1)), SEEK_CUR);
  }
}

// le n quadros (canal 0) a partir do quadro `from`
size_t wav_read(FILE* fp, const IrFile& f, long from, float* dst, size_t n)
{
  const int bps = f.bits / 8, fr = bps * f.ch;
  std::fseek(fp, f.data_off + from * fr, SEEK_SET);
  std::vector<uint8_t> raw(static_cast<size_t>(fr) * 4096);
  size_t got = 0;
  while (got < n)
  {
    const size_t want = std::min<size_t>(4096, n - got);
    const size_t r = std::fread(raw.data(), static_cast<size_t>(fr), want, fp);
    for (size_t i = 0; i < r; ++i)
    {
      const uint8_t* q = raw.data() + i * fr;
      float v;
      if (f.fmt == 3)
        std::memcpy(&v, q, 4);
      else if (bps == 2)
        v = static_cast<int16_t>(q[0] | (q[1] << 8)) / 32768.f;
      else if (bps == 3)
        v = static_cast<float>(static_cast<int32_t>((static_cast<uint32_t>(q[0]) << 8) | (static_cast<uint32_t>(q[1]) << 16)
                                                    | (static_cast<uint32_t>(q[2]) << 24)) >> 8) / 8388608.f;
      else
        v = static_cast<float>(static_cast<int32_t>(q[0] | (q[1] << 8) | (q[2] << 16) | (static_cast<uint32_t>(q[3]) << 24))) / 2147483648.f;
      dst[got + i] = v;
    }
    got += r;
    if (r < want)
      break;
  }
  return got;
}

// le n amostras JA EM 48 kHz a partir da posicao `from` (em 48 kHz). Arquivo em outra taxa: interpolacao linear,
// exatamente como o Evil faz ao carregar (medido: amostra i = arquivo na posicao i*taxa/48000).
size_t wav_read48(FILE* fp, const IrFile& f, long from, float* dst, size_t n)
{
  if (f.rate == 48000)
    return wav_read(fp, f, from, dst, n);
  const double ratio = static_cast<double>(f.rate) / 48000.0;
  const long s0 = static_cast<long>(std::floor(from * ratio));
  const long s1 = static_cast<long>(std::floor((from + static_cast<long>(n)) * ratio)) + 2;
  std::vector<float> src(static_cast<size_t>(s1 - s0), 0.f);
  const size_t got = wav_read(fp, f, s0, src.data(), src.size());
  size_t out = 0;
  for (; out < n; ++out)
  {
    const double pos = (from + static_cast<long>(out)) * ratio - static_cast<double>(s0);
    const size_t i0 = static_cast<size_t>(pos);
    if (i0 + 1 >= got)
    {
      if (i0 < got) { dst[out] = src[i0]; ++out; }
      break;
    }
    const float fr = static_cast<float>(pos - static_cast<double>(i0));
    dst[out] = src[i0] + (src[i0 + 1] - src[i0]) * fr;
  }
  return out;
}

void index_files()
{
  g_files.clear();
  std::error_code ec;
  for (auto it = std::filesystem::recursive_directory_iterator(kIrDir, ec);
       !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec))
  {
    if (it.depth() > 2 || !it->is_regular_file(ec))
      continue;
    std::string ext = it->path().extension().string();
    for (auto& c : ext)
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (ext != ".wav")
      continue;
    IrFile f;
    f.path = it->path().string();
    FILE* fp = nullptr;
    if (wav_open(f.path, f, fp) && f.rate >= 8000 && f.rate <= 192000 && f.frames > 1)
    {
      f.frames48 = static_cast<long>((static_cast<double>(f.frames) - 1.0) * 48000.0 / f.rate) + 1;
      std::memset(f.head, 0, sizeof f.head);
      wav_read48(fp, f, 0, f.head, static_cast<size_t>(std::min<long>(128, f.frames48)));
      g_files.push_back(f);
    }
    if (fp)
      std::fclose(fp);
  }
  nam_a2_log("ir: %zu arquivos .wav na pasta de IRs", g_files.size());
}

bool mem_read(uintptr_t addr, void* dst, size_t n)
{ // leitura segura (o Evil pode trocar o vetor enquanto olhamos)
  static const int fd = open("/proc/self/mem", O_RDONLY);
  return fd >= 0 && pread(fd, dst, n, static_cast<off_t>(addr)) == static_cast<ssize_t>(n);
}

// confere um IRLoader: se as amostras em uso mudaram, acha o arquivo e monta a cauda
void refresh(Tail& T)
{
  void* key = T.key.load();
  if (!key)
    return;
  uint32_t vec[2];
  if (!mem_read(reinterpret_cast<uintptr_t>(key) + 0x2d8, vec, 8) || vec[1] <= vec[0])
    return;
  const int N = static_cast<int>((vec[1] - vec[0]) / 4);
  if (N != 1024 && N != 2048)
    return;
  float taps[128];
  if (!mem_read(vec[0], taps, sizeof taps))
    return;
  uint32_t sig = 2166136261u ^ static_cast<uint32_t>(N);
  for (float v : taps)
  {
    uint32_t b;
    std::memcpy(&b, &v, 4);
    sig = (sig ^ b) * 16777619u;
  }
  if (sig == T.sig)
    return;
  T.ready.store(false, std::memory_order_release);
  T.sig = sig;
  if (g_files.empty())
    index_files();
  const IrFile* hit = nullptr;
  for (int pass = 0; pass < 2 && !hit; ++pass)
  {
    for (const auto& f : g_files)
    {
      float worst = 0;
      const int cmp = static_cast<int>(std::min<long>(128, f.frames48));
      for (int k = 1; k < cmp; ++k)
        worst = std::max(worst, std::fabs(f.head[k] - taps[k]));
      if (cmp >= 16 && worst < 2e-4f)
      {
        hit = &f;
        break;
      }
    }
    if (!hit && pass == 0)
      index_files(); // a pasta pode ter mudado
  }
  if (!hit)
  {
    nam_a2_log("ir: %p usa %d amostras de um arquivo que nao achei; fica so o original", key, N);
    return;
  }
  const long total = std::min<long>(hit->frames48, 48000L * 12);
  std::vector<float> all(static_cast<size_t>(total), 0.f);
  IrFile f = *hit;
  FILE* fp = nullptr;
  size_t got_all = 0;
  if (wav_open(f.path, f, fp))
    got_all = wav_read48(fp, f, 0, all.data(), all.size());
  if (fp)
    std::fclose(fp);
  double en = 0;
  for (size_t i = 0; i < got_all; ++i)
    en += static_cast<double>(all[i]) * all[i];
  const float norm = en > 1e-12 ? std::clamp(static_cast<float>(1.0 / std::sqrt(en)), 0.02f, 8.f) : 1.f;
  T.norm.store(norm, std::memory_order_relaxed);
  if (total <= N + 32 || got_all <= static_cast<size_t>(N) + 32)
  {
    nam_a2_log("ir: %p %s cabe inteiro no original (%ld amostras); nivel automatico %+.1f dB", key, hit->path.c_str(),
               hit->frames48, 20.0 * std::log10(norm));
    return;
  }
  std::vector<float> h(all.begin() + N, all.begin() + static_cast<long>(got_all));
  const size_t got = h.size();
  // corta o silencio do fim (abaixo de -100 dB do maior valor da cauda)
  float pk = 0;
  for (size_t i = 0; i < got; ++i)
    pk = std::max(pk, std::fabs(h[i]));
  size_t len = got;
  while (len > 0 && std::fabs(h[len - 1]) < pk * 1e-5f)
    --len;
  if (len < 16 || pk <= 0)
    return;
  const int B = N == 2048 ? 512 : 256;
  std::unique_ptr<Conv> c0(new Conv), c1(new Conv);
  if (!c0->init(B, h.data(), len) || !c1->init(B, h.data(), len))
  {
    nam_a2_log("ir: falha ao montar a cauda de %s", f.path.c_str());
    return;
  }
  {
    std::lock_guard<std::mutex> lk(T.mx);
    T.cv[0] = std::move(c0);
    T.cv[1] = std::move(c1);
    T.B = B;
    T.N = N;
    T.tail_len = len;
    const uint64_t w = T.wpos.load(std::memory_order_acquire);
    const uint64_t al = (w / static_cast<uint64_t>(B)) * static_cast<uint64_t>(B);
    T.done.store(al, std::memory_order_release);
    T.start.store(al, std::memory_order_release);
  }
  T.cauda_sig.store(sig, std::memory_order_relaxed);
  T.ready.store(true, std::memory_order_release);
  nam_a2_log("ir: %p cauda longa ligada: %s (%ld amostras em 48 kHz, arquivo de %d Hz; original usa %d; cauda %zu = %.2f s; bloco %d; nivel automatico %+.1f dB)", key,
             f.path.c_str(), hit->frames48, f.rate, N, len, len / 48000.0, B, 20.0 * std::log10(norm));
}

void* worker(void*)
{
  sem_denormais();
  static float ib[1024], ob[1024];
  for (;;)
  {
    timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_nsec += 50000000;
    if (ts.tv_nsec >= 1000000000)
    {
      ts.tv_nsec -= 1000000000;
      ++ts.tv_sec;
    }
    sem_timedwait(&g_sem, &ts);
    // fila por instancia: a cada bloco atende o IR mais perto do prazo (menor folga), ate nenhum ter bloco pronto
    for (uint32_t ocupado = 0;;) // ocupado: IRs que a thread de carga esta trocando nesta volta (nao esperar por eles)
    {
      Tail* best = nullptr;
      int64_t best_folga = 0;
      for (auto& T : g_tail)
      {
        if (!T.ready.load(std::memory_order_acquire) || (ocupado >> (&T - g_tail) & 1u))
          continue;
        const uint64_t d = T.done.load(std::memory_order_acquire), w = T.wpos.load(std::memory_order_acquire);
        if (w - d < static_cast<uint64_t>(T.B))
          continue;
        const int64_t folga = static_cast<int64_t>(d) + T.N + 1 - static_cast<int64_t>(w); // amostras ate a cauda faltar
        if (!best || folga < best_folga)
        {
          best = &T;
          best_folga = folga;
        }
      }
      if (!best)
        break;
      Tail& T = *best;
      if (!T.mx.try_lock())
      { // a thread que carrega esta trocando este IR: segue com os outros (sem girar em cima dela)
        ocupado |= 1u << (&T - g_tail);
        continue;
      }
      if (T.ready.load(std::memory_order_acquire))
      {
        const uint64_t B = static_cast<uint64_t>(T.B);
        const int nc = T.nch.load(std::memory_order_relaxed);
        uint64_t d = T.done.load(std::memory_order_relaxed);
        const uint64_t w = T.wpos.load(std::memory_order_acquire);
        if (w - d > static_cast<uint64_t>(kR) - 2 * B)
        { // atrasou mais que o anel: as amostras de entrada ja foram trocadas; pula e deixa a saida em silencio
          const uint64_t nd = d + ((w - d - B) / B) * B;
          for (int c = 0; c < 2; ++c)
            for (uint64_t n = d; n < nd && n - d < static_cast<uint64_t>(kR); ++n)
              T.out[c][n & kM] = 0.f;
          g_skip.fetch_add(static_cast<uint32_t>((nd - d) / B), std::memory_order_relaxed);
          d = nd;
          T.done.store(d, std::memory_order_release);
        }
        if (w - d >= B)
        {
          for (int c = 0; c < nc && c < 2; ++c)
          {
            for (uint64_t i = 0; i < B; ++i)
              ib[i] = T.in[c][(d + i) & kM];
            T.cv[c]->run(ib, ob, static_cast<int>(B));
            for (uint64_t i = 0; i < B; ++i)
              T.out[c][(d + i) & kM] = ob[i];
          }
          T.done.store(d + B, std::memory_order_release);
        }
      }
      T.mx.unlock();
    }
  }
  return nullptr;
}

void start_worker()
{
  sem_init(&g_sem, 0, 0);
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED);
  pthread_attr_setschedpolicy(&a, SCHED_FIFO);
  sched_param sp{};
  sp.sched_priority = 44; // abaixo do NAM (45) e do audio (49)
  pthread_attr_setschedparam(&a, &sp);
  cpu_set_t cs;
  CPU_ZERO(&cs);
  CPU_SET(3, &cs);
  pthread_attr_setaffinity_np(&a, sizeof(cs), &cs);
  pthread_t th;
  const bool ok = pthread_create(&th, &a, worker, nullptr) == 0;
  pthread_attr_destroy(&a);
  if (ok)
    pthread_detach(th);
  g_worker_on.store(ok);
  nam_a2_log("ir: thread da cauda %s", ok ? "ok (nucleo 3)" : "FALHOU");
}

inline float bq(const float* c, float* z, float x)
{ // c = a1, a2, b0, b1, b2 (como o Evil guarda); z = x1, x2, y1, y2
  const float y = c[2] * x + c[3] * z[0] + c[4] * z[1] - c[0] * z[2] - c[1] * z[3];
  z[1] = z[0];
  z[0] = x;
  z[3] = z[2];
  z[2] = y;
  return y;
}

// so a thread de audio: o IR deste bloco mudou? Acerta o nivel ja, pelos taps em uso (o vigia refina depois com o arquivo inteiro)
void confere_ir(Tail& T, const void* this_)
{
  uint32_t vec[2];
  std::memcpy(vec, static_cast<const uint8_t*>(this_) + 0x2d8, 8);
  if (vec[1] <= vec[0])
    return;
  const uint32_t N = (vec[1] - vec[0]) / 4;
  float t8[8];
  if ((N != 1024 && N != 2048) || !mem_read(vec[0] + 4, t8, sizeof t8))
    return;
  if (vec[0] == T.aud_b && N == T.aud_n && std::memcmp(t8, T.aud_t, sizeof t8) == 0)
    return;
  float taps[2048];
  if (!mem_read(vec[0], taps, N * 4))
    return;
  uint32_t sig = 2166136261u ^ N; // a mesma conta do refresh()
  for (int i = 0; i < 128; ++i)
  {
    uint32_t b;
    std::memcpy(&b, &taps[i], 4);
    sig = (sig ^ b) * 16777619u;
  }
  float en = 0.f;
  for (uint32_t i = 0; i < N; ++i)
    en += taps[i] * taps[i];
  T.aud_b = vec[0];
  T.aud_n = N;
  std::memcpy(T.aud_t, t8, sizeof t8);
  if (sig == T.aud_sig)
    return; // mesmo IR em outro endereco
  T.aud_sig = sig;
  T.norm.store(en > 1e-12f ? std::clamp(1.f / std::sqrt(en), 0.02f, 8.f) : 1.f, std::memory_order_relaxed);
  T.norm_cur = 0.f; // entra em rampa de ~5 ms
}

// original + cauda + nivel automatico, nos buffers dados
void core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  Tail* T = (g_worker_on.load(std::memory_order_relaxed) && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0])
              ? tail_for(this_) : nullptr;
  bool tail = T && T->ready.load(std::memory_order_acquire);
  const bool orig_ab = g_ir_original.load(std::memory_order_relaxed);
  if (T && !orig_ab)
    confere_ir(*T, this_);
  float norm = T ? T->norm.load(std::memory_order_relaxed) : 1.f;
  if (!T || (!tail && norm == 1.f && std::fabs(T->norm_cur - 1.f) < 1e-4f))
  {
    if (T) T->norm_cur = 1.f;
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  const size_t bytes = static_cast<size_t>(nf) * sizeof(float);
  const bool two = nch >= 2 && in[1] && out[1] && in[1] != in[0];
  const bool st = two && std::memcmp(in[0], in[1], bytes) != 0;
  const int nc = st ? 2 : 1;
  float dryin[2][1024]; // a entrada pode ser o mesmo buffer da saida
  std::memcpy(dryin[0], in[0], bytes);
  if (st)
    std::memcpy(dryin[1], in[1], bytes);
  const uint64_t w0 = T->wpos.load(std::memory_order_relaxed);
  if (tail)
  {
    for (int c = 0; c < nc; ++c)
      for (int32_t i = 0; i < nf; ++i)
        T->in[c][(w0 + static_cast<uint64_t>(i)) & kM] = dryin[c][i];
    T->nch.store(nc, std::memory_order_relaxed);
    T->wpos.store(w0 + static_cast<uint64_t>(nf), std::memory_order_release);
    if ((w0 / static_cast<uint64_t>(T->B)) != ((w0 + static_cast<uint64_t>(nf)) / static_cast<uint64_t>(T->B)))
      sem_post(&g_sem);
  }
  g_orig(this_, p2, in, nch, out, nf, flags, ctx);
  if (!orig_ab)
  { // o original pode ter trocado o IR neste mesmo bloco
    confere_ir(*T, this_);
    norm = T->norm.load(std::memory_order_relaxed);
    if (T->cauda_sig.load(std::memory_order_relaxed) != T->aud_sig)
      tail = false; // a cauda pronta ainda e a do IR anterior
  }
  if (m[0x2b5] != 0)
    return; // bloco desligado
  float coef[10];
  std::memcpy(coef, m + 0x304, 5 * 4);     // LoCut
  std::memcpy(coef + 5, m + 0x320, 5 * 4); // HiCut
  float g, dry, wet;
  std::memcpy(&g, m + 0x334, 4);
  std::memcpy(&dry, m + 0x338, 4);
  std::memcpy(&wet, m + 0x33c, 4);
  const float k = g * wet;
  const uint64_t done = T->done.load(std::memory_order_acquire), start = T->start.load(std::memory_order_acquire);
  const uint64_t lag = static_cast<uint64_t>(T->N) + 1; // o original atrasa 1 amostra
  bool miss = false;
  float add[1024];
  const int outs = two ? 2 : 1;
  const float norm0 = T->norm_cur;
  float norm_end = norm0;
  for (int c = 0; c < outs; ++c)
  {
    const int sc = st ? c : 0; // mono: a mesma cauda nos dois canais
    if (c == 0 || st)
      for (int32_t i = 0; i < nf; ++i)
      {
        float t = 0.f;
        if (tail)
        {
          const uint64_t n = w0 + static_cast<uint64_t>(i);
          if (n >= lag + start)
          {
            const uint64_t idx = n - lag;
            if (idx < done)
              t = T->out[sc][idx & kM];
            else
              miss = true;
          }
          t = bq(coef + 5, T->zh[sc], bq(coef, T->zl[sc], t)) * k;
        }
        add[i] = t;
      }
    float* o = out[c];
    const float* d = dryin[sc];
    float nc_s = norm0;
    if (norm == 1.f && std::fabs(norm0 - 1.f) < 1e-4f)
    {
      for (int32_t i = 0; i < nf; ++i)
        o[i] += add[i];
      nc_s = 1.f;
    }
    else
      for (int32_t i = 0; i < nf; ++i)
      { // separa o som seco (mix) do som com IR e ajusta so o som com IR com rampa suave (~5 ms)
        nc_s += 0.004f * (norm - nc_s);
        const float dp = d[i] * dry * g;
        o[i] = dp + (o[i] + add[i] - dp) * nc_s;
      }
    norm_end = nc_s;
  }
  T->norm_cur = norm_end;
  if (miss)
    T->under.fetch_add(1, std::memory_order_relaxed);
}
} // namespace irl

namespace irl
{
inline uintptr_t get_kTabela() { return veneno::target().irloader.tabela; } // multi-target (irloader)
constexpr int kSlot = 7;
inline uint32_t get_kOrigProcess() { return veneno::target().irloader.orig_process; }
Fn g_orig = nullptr;
std::atomic<void*> g_seen[8];
std::atomic<int> g_test{0}; // 0 parado, 1 carregado, 2 rodando, 3 terminou
std::vector<float> g_tin, g_tnat;
uint32_t g_tsel = 0; // canal gravado no autoteste (arquivo /tmp/ir_test_ch com o numero)
size_t g_tpos = 0;
std::atomic<void*> g_test_obj{nullptr};
double g_te[6] = {0, 0, 0, 0, 0, 0};
uint32_t g_tflags = 0, g_tnch = 0;

void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx);
void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{ // sem degrau ao ligar/desligar o IR
  process_core(this_, p2, in, nch, out, nf, flags, ctx);
  if (this_) bypfade::declick(this_, reinterpret_cast<const uint8_t*>(this_)[0x2b5] != 0, out, nch, nf);
}
void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  bool known = false;
  for (auto& k : g_seen)
    if (k.load(std::memory_order_relaxed) == this_) { known = true; break; }
  if (!known)
    for (auto& k : g_seen)
    {
      void* e = nullptr;
      if (k.compare_exchange_strong(e, this_)) { nam_a2_log("ir: instancia %p (canais %u, quadros %d)", this_, nch, nf); break; }
    }
  int tst = g_test.load(std::memory_order_relaxed);
  if (tst == 1 && in && out && nch >= 1 && nf > 0 && nf <= 1024)
  {
    void* e = nullptr;
    if (g_test_obj.compare_exchange_strong(e, this_)) { g_test.store(2); tst = 2; }
  }
  if (tst == 2 && g_test_obj.load() == this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024)
  {
    const size_t bytes = static_cast<size_t>(nf) * sizeof(float);
    if (g_tpos + static_cast<size_t>(nf) > g_tin.size())
    {
      nam_a2_log("ir: teste fim; canais %u, flags %x, energia por canal %.3g %.3g %.3g %.3g %.3g %.3g", g_tnch, g_tflags,
                 g_te[0], g_te[1], g_te[2], g_te[3], g_te[4], g_te[5]);
      for (auto& v : g_te) v = 0;
      g_test.store(3);
      g_test_obj.store(nullptr);
    }
    else
    {
      static float tb_in[6][1024], tb_out[6][1024];
      float* ip[6];
      float* op[6];
      const uint32_t nn = std::min<uint32_t>(nch, 6u);
      for (uint32_t c = 0; c < nn; ++c)
      {
        std::memcpy(tb_in[c], &g_tin[g_tpos], bytes);
        std::memset(tb_out[c], 0, bytes);
        ip[c] = tb_in[c];
        op[c] = tb_out[c];
      }
      core(this_, p2, ip, nn, op, nf, flags, ctx);
      g_tnch = nch; g_tflags = flags ? *flags : 0xffffffffu;
      for (uint32_t c = 0; c < nn; ++c)
        for (int32_t i = 0; i < nf; ++i)
          g_te[c] += static_cast<double>(tb_out[c][i]) * tb_out[c][i];
      // grava o canal com mais energia fora do instante do impulso (a convolucao), senao o canal 0
      std::memcpy(&g_tnat[g_tpos], tb_out[g_tsel < nn ? g_tsel : 0], bytes);
      g_tpos += static_cast<size_t>(nf);
      const uint32_t n2 = std::min<uint32_t>(nch, 2u);
      for (uint32_t c = 0; c < n2; ++c)
        if (out[c])
          std::memset(out[c], 0, bytes);
      return;
    }
  }
  if (tst == 4 && in && out && in[0] && out[0] && nf > 0 && nf <= 1024 && g_tpos + static_cast<size_t>(nf) <= g_tin.size())
  { // escuta: entrada e saida reais do bloco
    void* e = nullptr;
    g_test_obj.compare_exchange_strong(e, this_);
    if (g_test_obj.load() == this_)
    {
      const size_t bytes = static_cast<size_t>(nf) * sizeof(float);
      std::memcpy(&g_tin[g_tpos], in[0], bytes);
      core(this_, p2, in, nch, out, nf, flags, ctx);
      std::memcpy(&g_tnat[g_tpos], out[0], bytes);
      g_tpos += static_cast<size_t>(nf);
      if (g_tpos + 1024 > g_tin.size())
      {
        g_test.store(5);
        g_test_obj.store(nullptr);
      }
      return;
    }
  }
  core(this_, p2, in, nch, out, nf, flags, ctx);
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    for (;;)
    {
      for (int k = 0; k < 9; ++k)
      { // a cauda do IR novo entra em ~0,1 s
        usleep(100000);
        if (!g_ir_original.load())
          for (auto& T : g_tail)
            refresh(T);
      }
      usleep(100000);
      const bool ab = access("/tmp/ir_original", F_OK) == 0;
      if (!ab && g_ir_original.load())
        for (auto& T : g_tail)
          T.aud_sig = 0, T.aud_n = 0;
      g_ir_original.store(ab);
      if (ab)
      { // comparacao A/B: desliga a cauda sem reiniciar
        for (auto& T : g_tail)
        {
          T.ready.store(false);
          T.norm.store(1.f);
          T.sig = 0;
        }
      }
      else
        for (auto& T : g_tail)
          refresh(T);
      static uint32_t last_under = 0, last_skip = 0;
      uint32_t u = 0, us[8];
      for (int i = 0; i < 8; ++i)
        u += (us[i] = g_tail[i].under.load());
      const uint32_t sk = g_skip.load();
      if (u != last_under || sk != last_skip)
      { // por instancia: quem atrasou
        nam_a2_log("ir: cauda atrasada em %u blocos (total) por slot [%u %u %u %u %u %u %u %u] pulos %u", u, us[0], us[1], us[2], us[3], us[4],
                   us[5], us[6], us[7], sk);
        last_under = u;
        last_skip = sk;
      }
      if (g_test.load() == 0 && access("/tmp/ir_test_in.f32", R_OK) == 0)
      {
        if (FILE* f = std::fopen("/tmp/ir_test_in.f32", "rb"))
        {
          std::fseek(f, 0, SEEK_END);
          const long n = std::ftell(f) / 4;
          std::fseek(f, 0, SEEK_SET);
          if (n > 0 && n < 48000 * 60)
          {
            g_tin.assign(static_cast<size_t>(n), 0.f);
            g_tnat.assign(static_cast<size_t>(n), 0.f);
            if (std::fread(g_tin.data(), 4, static_cast<size_t>(n), f) == static_cast<size_t>(n))
            {
              g_tpos = 0;
              g_test.store(1);
            }
          }
          std::fclose(f);
        }
        g_tsel = 0;
        if (FILE* fc = std::fopen("/tmp/ir_test_ch", "r"))
        {
          unsigned v = 0;
          if (std::fscanf(fc, "%u", &v) == 1 && v < 6) g_tsel = v;
          std::fclose(fc);
        }
        std::remove("/tmp/ir_test_in.f32");
      }
      else if (g_test.load() == 0 && access("/tmp/ir_tap", F_OK) == 0)
      {
        std::remove("/tmp/ir_tap");
        g_tin.assign(48000 * 6, 0.f);
        g_tnat.assign(48000 * 6, 0.f);
        g_tpos = 0;
        g_test.store(4);
      }
      else if (g_test.load() == 5)
      {
        if (FILE* f = std::fopen("/tmp/ir_tap_in.f32", "wb")) { std::fwrite(g_tin.data(), 4, g_tin.size(), f); std::fclose(f); }
        if (FILE* f = std::fopen("/tmp/ir_tap_out.tmp", "wb")) { std::fwrite(g_tnat.data(), 4, g_tnat.size(), f); std::fclose(f); std::rename("/tmp/ir_tap_out.tmp", "/tmp/ir_tap_out.f32"); }
        g_test.store(0);
      }
      else if (g_test.load() == 3)
      {
        if (FILE* f = std::fopen("/tmp/ir_test_nat.tmp", "wb"))
        {
          std::fwrite(g_tnat.data(), 4, g_tnat.size(), f);
          std::fclose(f);
          std::rename("/tmp/ir_test_nat.tmp", "/tmp/ir_test_nat.f32");
        }
        g_test.store(0);
      }
    }
  });
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0)
    return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0)
    return;
  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_ir_off.txt", ec))
  {
    nam_a2_log("ir: desligado (nam_ir_off.txt), fica o original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0)
    return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[kSlot] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("ir: tabela do IRLoader diferente do esperado (%x), fica o original", w[kSlot]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0)
  {
    nam_a2_log("ir: mprotect falhou, fica o original");
    return;
  }
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[kSlot]));
  reinterpret_cast<uint32_t*>(get_kTabela())[kSlot] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  start_worker();
  watcher();
  nam_a2_log("ir: desvio do IRLoader instalado");
}
} // namespace irl

// ---------------------------------------------------------------------------------------
// Synth Starcz no Smart Harm (ver synth_starcz.h)
#include <time.h>
#include "synth_starcz.h"
namespace synthz
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
inline uintptr_t get_kTabela() { return veneno::target().intelharmony.tabela; } // multi-target (intelharmony)
inline uint32_t get_kOrigProcess() { return veneno::target().intelharmony.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
std::atomic<bool> g_use_orig{false};
std::atomic<void*> g_first{nullptr};
std::atomic<uint32_t> g_us_sum{0}, g_us_max{0}, g_us_n{0};
std::atomic<float> g_in_pk{0.f}, g_out_pk{0.f}, g_syn_pk{0.f};
// ajustes extras ao vivo (arquivo /tmp/synth_over.txt, "chave=valor" por linha): gate, bpm, instant, lowest
std::atomic<float> g_ov_gate{-90.f}, g_ov_bpm{120.f}, g_ov_lowest{22.f};
std::atomic<int> g_ov_instant{1};

struct Inst
{
  std::atomic<void*> key{nullptr};
  uint64_t last_use = 0;
  bool inited = false;
  starcz::SynthStarcz syn;
  bool was_off = true;
  float synth_g = 0.8f, dry_g = 0.f;
};
Inst g_inst[6]; // 6 slots + reciclagem LRU (antes 4 sem reciclagem -> parava apos 4 trocas de rig)
uint64_t g_use_seq = 0;

Inst* inst_for(void* key)
{
  const uint64_t now = ++g_use_seq;
  for (auto& i : g_inst)
    if (i.key.load(std::memory_order_relaxed) == key)
    {
      i.last_use = now;
      return &i;
    }
  for (auto& i : g_inst)
  {
    void* e = nullptr;
    if (i.key.compare_exchange_strong(e, key))
    {
      if (!i.inited) { i.syn.init(48000.f); i.inited = true; }
      i.last_use = now;
      i.was_off = true;
      return &i;
    }
  }
  Inst* victim = &g_inst[0];
  for (auto& i : g_inst)
    if (i.last_use < victim->last_use)
      victim = &i;
  victim->key.store(key, std::memory_order_relaxed);
  victim->syn.init(48000.f);
  victim->inited = true;
  victim->last_use = now;
  victim->was_off = true;
  return victim;
}

inline float rdf(const uint8_t* m, int off)
{
  float v;
  std::memcpy(&v, m + off, 4);
  return std::isfinite(v) ? v : 0.f;
}

void read_params(const uint8_t* m, starcz::Controls& C, float& synth_g, float& dry_g)
{
  // painel no estilo SYB-5 / Bass Mono Synth
  C.patch = std::min<int>(m[0x43f], 13);                                  // Pitch1  -> MODO
  C.bank = std::min<int>(m[0x442], 2);                                   // Pitch2 -> BANCO: 2nd CLASSIC, 3rd DUBSTEP, 4th em diante RIDDIM (um clique por banco)
  C.sens = std::min<int>(m[0x460], 3);                                    // Key    -> SENS do ataque: E MEDIA, F BAIXA, F# MINIMA, G em diante ALTA
  C.freq = std::clamp(rdf(m, 0x448), 0.f, 1.f);                           // Detune1 -> FREQ (0 na tela = do patch)
  C.res = std::clamp(rdf(m, 0x454), 0.f, 1.f);                            // Detune2 -> RES
  C.rate_ms = std::clamp(rdf(m, 0x484), 0.f, 4000.f);                     // Delay1  -> DECAY/RATE (Sync: divisoes do tempo do rig)
  C.ctrl = std::clamp(rdf(m, 0x478), 0.f, 1.f);                           // Glide   -> CTRL (o botao especial de cada modo)
  { const float ms = rdf(m, 0x490);                                       // Delay2  -> SUB (seno pesado 30-80 Hz); com Sync anda em
    C.sub = ms < 1.f ? 0.f : std::clamp(std::log2(ms / 15.6f) / 7.f, 0.05f, 1.f); }   // divisoes: 1/16 ~40 %, 1/8 ~57 %, 1/4 ~71 %, Bar = 100 %
  C.octave = std::clamp(m[0x43c] / 14.f, 0.f, 1.f);                       // Scale   -> OITAVA (camada -1 oitava; Maj = desligada)
  C.attack_ms = 0.f;                                                      // ATTACK e GLIDE: os de cada modo
  C.glide_ms = 0.f;
  C.drive = 0.f;                                                          // DRIVE extra saiu (cada modo tem o seu); o Key virou SENS
  const float g = g_ov_gate.load(std::memory_order_relaxed);
  C.gate_auto = g <= -89.f;                                               // /tmp/synth_over.txt gate=-90 (padrao) = automatico
  C.gate_db = g;
  C.bpm = g_ov_bpm.load(std::memory_order_relaxed);
  C.lowest_hz = g_ov_lowest.load(std::memory_order_relaxed);
  C.instant = g_ov_instant.load(std::memory_order_relaxed) != 0;
  synth_g = 2.f * std::clamp(rdf(m, 0x464), 0.f, 1.f);                     // Mix -> EFFECT (50 % = nivel do baixo)
  const float dg = rdf(m, 0x49c);                                          // Pitch2Vol -> DIRECT (-60 dB = desligado)
  dry_g = dg <= 0.0011f ? 0.f : std::clamp(dg, 0.f, 2.f);
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    static const int offs[] = {0x26b, 0x43f, 0x442, 0x43c, 0x460, 0x448, 0x44c, 0x454, 0x458, 0x464, 0x414, 0x49c, 0x3f4, 0x478, 0x47c, 0x484, 0x488, 0x490, 0x494};
    for (;;)
    {
      usleep(250000);
      const bool dbg = access("/tmp/synth_debug", F_OK) == 0;   // diagnostico so com /tmp/synth_debug
      g_use_orig.store(access("/tmp/synth_original", F_OK) == 0, std::memory_order_relaxed);
      if (FILE* o = std::fopen("/tmp/synth_over.txt", "r"))
      {
        char k[32];
        float v;
        while (std::fscanf(o, " %31[a-z]=%f", k, &v) == 2)
        {
          if (!std::strcmp(k, "gate")) g_ov_gate.store(std::clamp(v, -90.f, -10.f));   // -90 = automatico
          else if (!std::strcmp(k, "bpm")) g_ov_bpm.store(std::clamp(v, 40.f, 300.f));
          else if (!std::strcmp(k, "lowest")) g_ov_lowest.store(std::clamp(v, 20.f, 60.f));
          else if (!std::strcmp(k, "instant")) g_ov_instant.store(v > 0.5f ? 1 : 0);
        }
        std::fclose(o);
      }
      {
        const float ip = g_in_pk.exchange(0.f), op = g_out_pk.exchange(0.f), sp = g_syn_pk.exchange(0.f);
        auto db = [](float v) { return 20.f * std::log10(std::max(v, 1e-6f)); };
        const starcz::SynthStarcz& S = g_inst[0].syn;
        if (FILE* o = dbg ? std::fopen("/tmp/synth_live.txt", "a") : nullptr)
        {
          timespec ts;
          clock_gettime(CLOCK_REALTIME, &ts);
          std::fprintf(o, "%ld.%02ld entrada %6.1f dB | synth %6.1f dB | saida %6.1f dB | estado %d nota %6.1f Hz vca %.3f xf %.2f | ataques %u travas %u abafos %u | patch %d banco %d gate %.0f\n",
                       (long)ts.tv_sec % 1000, ts.tv_nsec / 10000000, db(ip), db(sp), db(op), S.state(), S.sounding_freq(), S.synth_gain(),
                       S.crossfade(), S.st.onsets, S.st.locks, S.st.damps, S.c.patch, S.c.bank, S.gate_level_db());
          std::fclose(o);
        }
      }
      void* f = g_first.load();
      if (f && dbg)
        if (FILE* o = std::fopen("/tmp/synth_campos.tmp", "w"))
        {
          const uint8_t* m = reinterpret_cast<const uint8_t*>(f);
          for (int off : offs)
          {
            float v;
            std::memcpy(&v, m + off, 4);
            std::fprintf(o, "+0x%x byte=%u float=%g\n", off, m[off], v);
          }
          std::fclose(o);
          std::rename("/tmp/synth_campos.tmp", "/tmp/synth_campos.txt");
        }
      const uint32_t n = g_us_n.exchange(0), sum = g_us_sum.exchange(0), mx = g_us_max.exchange(0);
      if (FILE* o = dbg ? std::fopen("/tmp/synth_cpu.txt", "w") : nullptr)
      {
        std::fprintf(o, "blocos %u media %.1f us max %u us total %u\n", n, n ? sum / (double)n : 0.0, mx, g_blocks.load());
        std::fclose(o);
      }
    }
  });
}

void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx);
void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{ // rampa ao ligar/desligar
  bypfade::run(this_, in, nch, out, nf, [&] { process_core(this_, p2, in, nch, out, nf, flags, ctx); });
}
void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  Inst* I = (this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0]) ? inst_for(this_) : nullptr;
  if (!I || bypfade::byp(this_) || g_use_orig.load(std::memory_order_relaxed))
  { // desligado ou caso inesperado: comportamento original
    if (I)
      I->was_off = true;
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }
  timespec t0, t1;
  clock_gettime(CLOCK_MONOTONIC, &t0);
  void* e = nullptr;
  g_first.compare_exchange_strong(e, this_);
  sem_denormais();
  float sg, dg;
  read_params(m, I->syn.c, sg, dg);
  if (I->was_off)
  {
    I->synth_g = sg;
    I->dry_g = dg;
    I->was_off = false;
  }
  const size_t bytes = static_cast<size_t>(nf) * sizeof(float);
  float mono[1024], wet[1024];
  if (nch >= 2 && in[1] && in[1] != in[0])
    for (int32_t i = 0; i < nf; ++i) mono[i] = 0.5f * (in[0][i] + in[1][i]);
  else
    std::memcpy(mono, in[0], bytes);
  I->syn.process(mono, wet, nf);
  if (I == &g_inst[0])
  {
    float ip = 0.f, wp = 0.f;
    for (int32_t i = 0; i < nf; ++i)
    {
      ip = std::max(ip, std::fabs(mono[i]));
      wp = std::max(wp, std::fabs(wet[i]));
    }
    if (ip > g_in_pk.load(std::memory_order_relaxed)) g_in_pk.store(ip, std::memory_order_relaxed);
    if (wp > g_syn_pk.load(std::memory_order_relaxed)) g_syn_pk.store(wp, std::memory_order_relaxed);
  }
  const float s0 = I->synth_g, ds = (sg - s0) / nf, d0 = I->dry_g, dd = (dg - d0) / nf;
  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  for (uint32_t c = 0; c < n2; ++c)
  {
    if (!in[c] || !out[c])
      continue;
    float a = s0, b = d0;
    for (int32_t i = 0; i < nf; ++i)
    {
      out[c][i] = a * wet[i] + b * in[c][i];
      a += ds;
      b += dd;
    }
  }
  if (I == &g_inst[0])
  {
    float op = 0.f;
    for (int32_t i = 0; i < nf; ++i) op = std::max(op, std::fabs(out[0][i]));
    if (op > g_out_pk.load(std::memory_order_relaxed)) g_out_pk.store(op, std::memory_order_relaxed);
  }
  I->synth_g = sg;
  I->dry_g = dg;
  // canais acima do 2 NAO sao tocados: o Evil pode informar nch = 6 com so 2 ponteiros validos
  // (travava o app ao trocar de rig: memcpy com ponteiro lixo, achado pelo registrador de travamento em 22/11)
  g_blocks.fetch_add(1, std::memory_order_relaxed);
  clock_gettime(CLOCK_MONOTONIC, &t1);
  const uint32_t us = static_cast<uint32_t>((t1.tv_sec - t0.tv_sec) * 1000000 + (t1.tv_nsec - t0.tv_nsec) / 1000);
  g_us_sum.fetch_add(us, std::memory_order_relaxed);
  g_us_n.fetch_add(1, std::memory_order_relaxed);
  uint32_t mx = g_us_max.load(std::memory_order_relaxed);
  while (us > mx && !g_us_max.compare_exchange_weak(mx, us)) {}
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0)
    return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0)
    return;
  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_synth_off.txt", ec))
  {
    nam_a2_log("synth: desligado (nam_synth_off.txt), fica o Smart Harm original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0)
    return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("synth: tabela do Smart Harm diferente do esperado (%x), fica o original", w[8]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0)
  {
    nam_a2_log("synth: mprotect falhou, fica o original");
    return;
  }
  starcz::wavetables().build();   // ~56 ms, uma vez, antes de o audio usar
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  watcher();
  nam_a2_log("synth: Synth Starcz instalado no Smart Harm");
}
} // namespace synthz

// ---------------------------------------------------------------------------------------
#include <algorithm>
#include <atomic>
#include "spreamp_v2.h"
#include "adapter.hpp"
namespace spreampz
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
inline uintptr_t get_kTabela() { return veneno::target().pitchdelay.tabela; } // multi-target (pitchdelay)
inline uint32_t get_kOrigProcess() { return veneno::target().pitchdelay.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
std::atomic<bool> g_use_orig{false};
std::atomic<bool> g_profile{false};
std::atomic<bool> g_v3d{false};
static_assert(std::atomic<uint32_t>::is_always_lock_free);
constexpr int kDebugOffsets[] = {0x26b, 0x2be, 0x7bc, 0x7c0, 0x7d8, 0x7f8, 0x80c, 0x820, 0x834, 0x848};
std::atomic<uint32_t> g_debug_values[sizeof kDebugOffsets / sizeof kDebugOffsets[0]]{};
constexpr uint32_t kProfileCapacity = 1024;
constexpr uint32_t kProfileMask = kProfileCapacity - 1;
uint32_t g_profile_us[kProfileCapacity]{};
std::atomic<uint32_t> g_profile_head{0}, g_profile_tail{0}, g_profile_dropped{0};

constexpr int kFadeFrames = 144;    // 3 ms a 48 kHz
constexpr int kScratchFrames = 48;
constexpr int kIdleFrames = 12000;  // Descarta somente estado parado por 250 ms.
constexpr uint32_t kIdleCallbacks = 256;

struct LogParam
{
  float hz = -1.f;
  float position = 0.5f;

  float read(float value, float low, float log_range)
  {
    if (value != hz)
    {
      hz = value;
      position = std::clamp(std::log(value / low) / log_range, 0.f, 1.f);
    }
    return position;
  }
};

struct Inst
{
  void* key = nullptr;
  uint32_t last_use = 0;
  bool initialized = false;
  int fade = 0;
  int idle_frames = 0;
  LogParam bass, treble;
  bool sd = false;
  bdrive::Candidate dsp;

  void invalidate()
  {
    initialized = false;
    fade = idle_frames = 0;
  }
};

// Estado confinado ao callback de audio serializado. A ABI fornece this_,
// mas nao traz uma geracao de objeto. A idade ajuda a descartar slots antigos.
Inst g_inst[24];
uint32_t g_use_seq = 0;

Inst* inst_for(void* key)
{
  const uint32_t now = ++g_use_seq;
  Inst* victim = nullptr;
  for (auto& i : g_inst)
  {
    const uint32_t age = now - i.last_use;
    if (i.key == key)
    {
      if (age > kIdleCallbacks) i.invalidate();
      i.last_use = now;
      return &i;
    }
    if (!victim || (victim->key && (!i.key || age > now - victim->last_use)))
      victim = &i;
  }
  victim->key = key;
  victim->last_use = now;
  victim->invalidate();
  victim->bass = {};
  victim->treble = {};
  return victim;
}

inline float rdf(const uint8_t* m, int off, float fallback = 0.5f)
{
  float v;
  std::memcpy(&v, m + off, 4);
  return spreamp::finite(v) ? v : fallback;
}

void read_params(const uint8_t* m, Inst& inst)
{
  spreamp::Controls& C = inst.dsp.c;
  // Level (+0x834): 0..1 do Pitch Delay (0.909091 = 0 dB de fabrica).
  // Mapeia 0..0.9091 -> -24..0 dB e 0.9091..1.0 -> 0..+12 dB (evita susto ao abrir o bloco)
  const float raw_lv = std::clamp(rdf(m, 0x834, 0.909091f), 0.f, 1.f);
  const float lv_db = (raw_lv <= 0.909091f)
      ? (raw_lv / 0.909091f * 24.f - 24.f)
      : ((raw_lv - 0.909091f) / 0.090909f * 12.f);
  C.level     = 0.5f + lv_db / (lv_db < 0.f ? 48.f : 36.f);
  C.blend     = std::clamp(rdf(m, 0x7d8), 0.f, 1.f); // Mix     -> BLEND (0..100%)
  C.drive     = std::clamp(rdf(m, 0x7f8), 0.f, 1.f); // Fdbk    -> DRIVE (0..100%)
  C.presence  = std::clamp(rdf(m, 0x7c0), 0.f, 1.f); // Detune  -> PRESENCE (0..100%)
  // LowCut (+0x80c) vem em Hz (20..500 Hz logaritmico): 100 Hz (meio da barra) = 0.5 (0 dB)
  const float lc_hz = std::clamp(rdf(m, 0x80c, 100.f), 20.f, 500.f);
  C.bass      = inst.bass.read(lc_hz, 20.f, 3.2188758f);
  C.mid       = std::clamp(rdf(m, 0x848), 0.f, 1.f); // Width   -> MID (-12..+12 dB)
  // HighCut (+0x820) vem em Hz (500..20000 Hz logaritmico): 3162 Hz (meio da barra) = 0.5 (0 dB)
  const float hc_hz = std::clamp(rdf(m, 0x820, 3162.27766f), 500.f, 20000.f);
  C.treble    = inst.treble.read(hc_hz, 500.f, 3.6888795f);
  C.bass_40hz = (m[0x2be] != 0);                     // Tails   -> BASS SHIFT (Off=80Hz, On=40Hz)
  const uint8_t raw_mode = m[0x7bc];
  C.voicing = (raw_mode <= 5) ? raw_mode : static_cast<uint8_t>((raw_mode == 13) ? 0 : (raw_mode % 6));
}

void copy_dry(float** in, float** out, uint32_t nc, int32_t offset, int32_t frames)
{
  const bool has_right = nc > 1 && in[1] && out[1];
  // Como no fade, uma saida compartilhada tem o canal direito como dono.
  const bool left = out[0] != in[0] && (!has_right || out[0] != out[1]);
  const bool right = has_right && out[1] != in[1];
  if (left && right)
  {
    for (int32_t i = offset; i < offset + frames; ++i)
    {
      // O Evil pode entregar buffers compartilhados entre os canais.
      const float l = in[0][i], r = in[1][i];
      out[0][i] = l;
      out[1][i] = r;
    }
  }
  else if (left || right)
  {
    const uint32_t ch = right ? 1u : 0u;
    std::memmove(out[ch] + offset, in[ch] + offset, sizeof(float) * frames);
  }
}

void render(Inst& inst, float** in, float** out, uint32_t nc, int32_t nf, bool bypass)
{
  const int target = bypass ? 0 : kFadeFrames;
  const int direction = bypass ? -1 : 1;
  const int32_t fade_frames = std::min(nf, std::abs(target - inst.fade));
  const bool right = nc > 1 && in[1] && out[1];
  for (int32_t pos = 0; pos < fade_frames; pos += kScratchFrames)
  {
    const int32_t count = std::min(fade_frames - pos, kScratchFrames);
    float dry[2][kScratchFrames];
    float* ips[2] = {in[0] + pos, right ? in[1] + pos : nullptr};
    float* ops[2] = {out[0] + pos, right ? out[1] + pos : nullptr};
    for (uint32_t ch = 0; ch < nc; ++ch)
      if (ips[ch]) std::memcpy(dry[ch], ips[ch], sizeof(float) * count);

    inst.dsp.process(ips, ops, nc, count);
    // Se as duas saidas forem o mesmo buffer, preserva o ultimo canal escrito.
    const uint32_t first = right && ops[0] == ops[1] ? 1u : 0u;
    for (int32_t i = 0; i < count; ++i)
    {
      inst.fade += direction;
      if (inst.fade == kFadeFrames) continue;
      const float t = static_cast<float>(inst.fade) / kFadeFrames;
      const float mix = t * t * (3.f - 2.f * t);
      for (uint32_t ch = first; ch < nc; ++ch)
      {
        if (!ops[ch]) continue;
        const float x = dry[ch][i];
        const float dry_sample = spreamp::finite(x) ? x : 0.f;
        ops[ch][i] = dry_sample + mix * (ops[ch][i] - dry_sample);
      }
    }
  }

  if (fade_frames == nf) return;
  if (bypass)
  {
    copy_dry(in, out, nc, fade_frames, nf - fade_frames);
    inst.idle_frames = nf - fade_frames;
  }
  else if (fade_frames)
  {
    float* ips[2] = {in[0] + fade_frames, right ? in[1] + fade_frames : nullptr};
    float* ops[2] = {out[0] + fade_frames, right ? out[1] + fade_frames : nullptr};
    inst.dsp.process(ips, ops, nc, nf - fade_frames);
  }
  else
  {
    inst.dsp.process(in, out, nc, nf);
  }
}

void record_profile(uint32_t us)
{
  const uint32_t head = g_profile_head.load(std::memory_order_relaxed);
  const uint32_t next = (head + 1) & kProfileMask;
  if (next == g_profile_tail.load(std::memory_order_acquire))
  {
    g_profile_dropped.fetch_add(1, std::memory_order_relaxed);
    return;
  }
  g_profile_us[head] = us;
  g_profile_head.store(next, std::memory_order_release);
}

void write_profile()
{
  uint32_t tail = g_profile_tail.load(std::memory_order_relaxed);
  const uint32_t head = g_profile_head.load(std::memory_order_acquire);
  uint32_t samples[kProfileCapacity];
  uint32_t n = 0, mx = 0;
  uint64_t sum = 0;
  while (tail != head)
  {
    const uint32_t us = g_profile_us[tail];
    samples[n++] = us;
    mx = std::max(mx, us);
    sum += us;
    tail = (tail + 1) & kProfileMask;
  }
  g_profile_tail.store(tail, std::memory_order_release);
  const uint32_t dropped = g_profile_dropped.exchange(0, std::memory_order_relaxed);
  uint32_t p99 = 0;
  if (n)
  {
    const uint32_t index = (99 * n + 99) / 100 - 1;
    std::nth_element(samples, samples + index, samples + n);
    p99 = samples[index];
  }
  if (FILE* o = std::fopen("/tmp/spreamp_cpu.txt", "w"))
  {
    std::fprintf(o, "blocos %u media %.1f us max %u us total %u p99 %u us descartados %u\n",
                 n, n ? sum / static_cast<double>(n) : 0.0, mx,
                 g_blocks.load(std::memory_order_relaxed), p99, dropped);
    std::fclose(o);
  }
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    for (;;)
    {
      usleep(250000);
      const bool dbg = access("/tmp/spreamp_debug", F_OK) == 0;
      g_profile.store(dbg, std::memory_order_relaxed);
      g_use_orig.store(access("/tmp/spreamp_original", F_OK) == 0, std::memory_order_relaxed);
      g_v3d.store(access("/tmp/bdv3_v3d", F_OK) == 0, std::memory_order_relaxed);
      if (dbg)
      {
        if (FILE* o = std::fopen("/tmp/spreamp_campos.tmp", "w"))
        {
          for (size_t i = 0; i < sizeof kDebugOffsets / sizeof kDebugOffsets[0]; ++i)
          {
            const uint32_t bits = g_debug_values[i].load(std::memory_order_relaxed);
            float value;
            std::memcpy(&value, &bits, sizeof value);
            std::fprintf(o, "+0x%x byte=%u float=%g\n", kDebugOffsets[i], bits & 0xffu,
                         value);
          }
          std::fclose(o);
          std::rename("/tmp/spreamp_campos.tmp", "/tmp/spreamp_campos.txt");
        }
        write_profile();
      }
    }
  });
}

void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  if (!this_ || !in || !out || nch == 0 || nf <= 0 || nf > 1024 || !in[0] || !out[0])
  {
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }
  const auto* m = static_cast<const uint8_t*>(this_);
  const bool profile = g_profile.load(std::memory_order_relaxed);
  timespec t0{};
  const bool timed = profile && clock_gettime(CLOCK_MONOTONIC, &t0) == 0;
  Inst& inst = *inst_for(this_);
  if (g_use_orig.load(std::memory_order_relaxed))
  {
    // Escape de diagnostico para o Pitch Delay original, nao e o bypass do BassDI.
    inst.invalidate();
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }

  // REGRA CRITICA MX5: limitar a <= 2 canais (Evil pode informar nch=6 com apenas 0..1 validos)
  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  const bool bypass = m[0x26b] != 0;
  if (bypass && inst.fade == 0)
  {
    copy_dry(in, out, n2, 0, nf);
    if (inst.initialized)
    {
      inst.idle_frames += nf;
      if (inst.idle_frames >= kIdleFrames) inst.invalidate();
    }
    return;
  }

  sem_denormais();
  read_params(m, inst);
  {
    const bool want = !g_v3d.load(std::memory_order_relaxed) && inst.dsp.c.voicing < 2;
    if (inst.initialized && want != inst.sd) inst.invalidate();
    inst.sd = want;
    inst.dsp.requestSD = want;
  }
  if (!inst.initialized)
  {
    inst.dsp.init(48000.f);
    inst.initialized = true;
  }
  if (!bypass) inst.idle_frames = 0;
  render(inst, in, out, n2, nf, bypass);

  g_blocks.fetch_add(1, std::memory_order_relaxed);
  if (!timed) return;
  timespec t1{};
  if (clock_gettime(CLOCK_MONOTONIC, &t1) != 0) return;
  const int64_t ns = static_cast<int64_t>(t1.tv_sec - t0.tv_sec) * 1000000000 + t1.tv_nsec - t0.tv_nsec;
  record_profile(static_cast<uint32_t>(ns / 1000));
  for (size_t i = 0; i < sizeof kDebugOffsets / sizeof kDebugOffsets[0]; ++i)
  {
    uint32_t bits;
    std::memcpy(&bits, m + kDebugOffsets[i], sizeof bits);
    g_debug_values[i].store(bits, std::memory_order_relaxed);
  }
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0) return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0) return;
  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_spreamp_off.txt", ec))
  {
    nam_a2_log("spreamp: desligado (nam_spreamp_off.txt), fica o Pitch Delay original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("spreamp: tabela do Pitch Delay diferente do esperado (%x), fica o original", w[8]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0)
  {
    nam_a2_log("spreamp: mprotect falhou, fica o original");
    return;
  }
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  watcher();
  nam_a2_log("spreamp: Starcz BDV3 V3C instalado no Pitch Delay");
}
}

// ---------------------------------------------------------------------------------------
// Pagina 4 do Global Settings: memoria, lixeira, CPU, temperatura, NAM, IR, volume igual
#include <sys/statvfs.h>
#include <dirent.h>
#include <map>
#include <set>
#include <vector>
namespace painel
{
constexpr const char* kUsb = "/media/az01-internal/Evil/usb_mnt";
constexpr const char* kLoudCfg = "/media/az01-internal/Evil/mx5mod_loud";
constexpr const char* kCalOffCfg = "/media/az01-internal/Evil/mx5mod_cal_off"; // ausente = ON
constexpr const char* kOnPressAll = "/media/az01-internal/Evil/mx5mod_onpress";        // FS On Press: todos
constexpr const char* kOnPressFs12 = "/media/az01-internal/Evil/mx5mod_onpress_fs12";  // FS On Press: FS1 e FS2
constexpr const char* kRigHold = "/media/az01-internal/Evil/mx5mod_rig_hold";
constexpr const char* kReq = "/tmp/mx5p4_req";
constexpr const char* kOut = "/tmp/mx5p4.txt";
constexpr const char* kLang = "/media/az01-internal/Evil/mx5mod_lang";          // idioma escolhido (vale na proxima partida)
constexpr const char* kLangOn = "/tmp/mx5_lang_ativo";                          // idioma montado pelo nam-sync nesta partida
constexpr const char* kLangTry = "/media/az01-internal/Evil/lang/tentativas";   // partidas sem confirmar (nam-sync)
const char* const kTrash[] = {"$RECYCLE.BIN", ".Trashes", ".Trash-1000", ".Trash-0"};

std::string ler(const char* p, size_t mx = 4096)
{
  std::string r;
  if (FILE* f = std::fopen(p, "r"))
  {
    r.resize(mx);
    r.resize(std::fread(&r[0], 1, mx, f));
    std::fclose(f);
  }
  return r;
}

uint64_t soma(const std::filesystem::path& d, int& nf, const char* ext = nullptr)
{
  uint64_t t = 0;
  std::error_code ec;
  if (!std::filesystem::exists(d, ec))
    return 0;
  for (auto it = std::filesystem::recursive_directory_iterator(d, std::filesystem::directory_options::skip_permission_denied, ec);
       !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec))
  {
    if (!it->is_regular_file(ec) || it->path().filename() == "desktop.ini")
      continue;
    if (ext)
    {
      std::string e = it->path().extension().string();
      std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return std::tolower(c); });
      if (e != ext)
        continue;
    }
    ++nf;
    t += it->file_size(ec);
  }
  return t;
}

// pen drive aberto no PC (ou desmontado): nao mexer nos arquivos
bool exportado()
{
  std::ifstream m("/proc/mounts");
  std::string l;
  bool montado = false;
  while (std::getline(m, l))
    if (l.find(std::string(" ") + kUsb + " ") != std::string::npos)
      montado = true;
  if (!montado)
    return true;
  std::error_code ec;
  for (auto& g : std::filesystem::directory_iterator("/sys/kernel/config/usb_gadget", ec))
  {
    std::error_code e2;
    for (auto& fn : std::filesystem::directory_iterator(g.path() / "functions", e2))
      if (fn.path().filename().string().rfind("mass_storage", 0) == 0)
        return true;
  }
  return false;
}

std::string zona_cpu()
{
  for (int z = 0; z < 6; ++z)
  {
    char p[96];
    std::snprintf(p, sizeof p, "/sys/class/thermal/thermal_zone%d/type", z);
    if (ler(p).rfind("cpu-thermal", 0) == 0)
    {
      std::snprintf(p, sizeof p, "/sys/class/thermal/thermal_zone%d/temp", z);
      return p;
    }
  }
  return "/sys/class/thermal/thermal_zone1/temp";
}

void* laco(void*)
{
  setpriority(PRIO_PROCESS, 0, 19);
  cpu_set_t cs;
  CPU_ZERO(&cs);
  CPU_SET(3, &cs);
  sched_setaffinity(0, sizeof cs, &cs);
  std::error_code ec;
  g_loud_on.store(std::filesystem::exists(kLoudCfg, ec));
  const std::string tz = zona_cpu();
  std::string ult;
  timespec t0{};
  clock_gettime(CLOCK_MONOTONIC, &t0);
  double visto = -100, ultimo_dado = -100, ultima_conta = -100;
  bool ultimo_expo = false, lang_ok = false;
  unsigned long long pa[5][2] = {};
  float suave[5] = {0, 0, 0, 0, 0}; // CPU por nucleo suavizada (~1 s)
  // os nucleos do audio ficam isolados (sem tick): o /proc/stat nao conta o tempo deles. Conta tambem pelas
  // threads do proprio Evil (tempo de cada uma no nucleo em que esta) e usa o maior dos dois.
  std::map<long, unsigned long long> th_prev;
  double t_prev = -1;
  unsigned seq = 0;
  std::string msg = "";
  uint64_t lix = 0, irb = 0;
  int lixn = 0, irn = 0, irf = 0;
  for (;;)
  {
    usleep(250000);
    timespec t{};
    clock_gettime(CLOCK_MONOTONIC, &t);
    const double agora = (t.tv_sec - t0.tv_sec) + (t.tv_nsec - t0.tv_nsec) * 1e-9;
    const std::string rq = ler(kReq, 64);
    bool forcar = false;
    if (!rq.empty() && rq != ult)
    {
      ult = rq;
      if (agora - visto > 3.0) // pagina acabou de abrir: conta lixeira e IRs uma vez
        forcar = true;
      visto = agora;
      const size_t sp = rq.find(' ');
      std::string cmd = sp == std::string::npos ? "" : rq.substr(sp + 1);
      while (!cmd.empty() && (cmd.back() == '\n' || cmd.back() == ' '))
        cmd.pop_back();
      if (cmd == "trash")
      {
        if (exportado())
          msg = "usb";
        else
        {
          int n = 0;
          for (const char* d : kTrash)
          {
            const auto dir = std::filesystem::path(kUsb) / d;
            if (!std::filesystem::exists(dir, ec))
              continue;
            for (auto& e : std::filesystem::directory_iterator(dir, ec))
            {
              const std::string nm = e.path().filename().string();
              if (nm == "desktop.ini") // a pasta da lixeira do Windows continua existindo
                continue;
              std::error_code e2;
              n += static_cast<int>(std::filesystem::remove_all(e.path(), e2));
            }
          }
          sync();
          msg = "emptied:" + std::to_string(n); // a tela monta o texto (traduzivel)
          nam_a2_log("painel: lixeira esvaziada, %d itens", n);
        }
        forcar = true;
      }
      else if (cmd == "lang_pt" || cmd == "lang_en" || cmd == "lang_es" || cmd == "lang_fr")
      {
        if (FILE* f = std::fopen(kLang, "w"))
        {
          std::fputs(cmd.c_str() + 5, f);
          std::fclose(f);
        }
        sync();
        forcar = true;
      }
      else if (cmd == "loud1" || cmd == "loud0")
      {
        const bool on = cmd == "loud1";
        if (on)
        {
          if (FILE* f = std::fopen(kLoudCfg, "w"))
            std::fclose(f);
        }
        else
          std::filesystem::remove(kLoudCfg, ec);
        sync();
        g_loud_on.store(on);
        forcar = true;
      }
      else if (cmd == "cal1" || cmd == "cal0")
      {
        const bool on = cmd == "cal1";
        if (!on)
        {
          if (FILE* f = std::fopen(kCalOffCfg, "w"))
            std::fclose(f);
        }
        else
          std::filesystem::remove(kCalOffCfg, ec);
        sync();
        g_cal_dbu_en.store(on, std::memory_order_relaxed);
        g_cal_out_dbu_en.store(on, std::memory_order_relaxed);
        forcar = true;
      }
      else if (cmd == "righold_on" || cmd == "righold_off")
      {
        if (cmd == "righold_on")
        {
          if (FILE* f = std::fopen(kRigHold, "w"))
            std::fclose(f);
        }
        else
          std::filesystem::remove(kRigHold, ec);
        forcar = true;
      }
      else if (cmd == "onpress_off" || cmd == "onpress_fs12" || cmd == "onpress_all")
      {
        std::filesystem::remove(kOnPressAll, ec);
        std::filesystem::remove(kOnPressFs12, ec);
        const char* alvo = cmd == "onpress_fs12" ? kOnPressFs12 : (cmd == "onpress_all" ? kOnPressAll : nullptr);
        if (alvo)
          if (FILE* f = std::fopen(alvo, "w"))
            std::fclose(f);
        sync();
        forcar = true;
      }
    }
    {
      // linha curta de status real do NAM A2 Pro (gravada so quando muda)
      static std::string ult_nam_st;
      char stbuf[160];
      const bool pr = g_nams_ok.load(std::memory_order_acquire);
      static int s_last_cnt = -1;
      if (pr)
      {
        const int cur_cnt = static_cast<int>(g_nams.size());
        if (cur_cnt != s_last_cnt)
        {
          if (std::FILE* cf = std::fopen("/tmp/mx5_nam_cnt.tmp", "w"))
          {
            std::fprintf(cf, "%d\n", cur_cnt);
            std::fclose(cf);
            std::rename("/tmp/mx5_nam_cnt.tmp", "/tmp/mx5_nam_cnt");
          }
          s_last_cnt = cur_cnt;
        }
      }
      const int act = g_dbg_act.load(std::memory_order_relaxed);
      const int md = g_dbg_mode.load(std::memory_order_relaxed);
      const bool mn = g_dbg_mono.load(std::memory_order_relaxed) != 0;
      static bool s_a2b_logged = false;
      const bool a2b_en = (::access("/tmp/nam_a2b_off", F_OK) != 0);
      g_a2b_on.store(a2b_en, std::memory_order_relaxed);
      const bool dc_en = (::access("/tmp/nam_dc_on", F_OK) == 0);
      g_dc_on.store(dc_en, std::memory_order_relaxed);
      if (pr && act >= 0 && act < 256 && act < static_cast<int>(g_nams.size()))
      {
        int z = 0;
        if (g_ofs[act].compare_exchange_strong(z, -1))
        { // o modelo ativo primeiro
          nlohmann::json cfg = g_nams[static_cast<size_t>(act)].rede;
          const int sr = g_nams[static_cast<size_t>(act)].sample_rate, id = act;
          em_fundo([cfg, sr, id]() { thread_calma(); g_ofs[id].store(measure_ofs(cfg, sr, id)); });
        }
        static bool s_ofs_all = false;
        if (!s_ofs_all)
        { // depois todos, um por vez, em segundo plano (a medida fica pronta antes de trocar de modelo)
          s_ofs_all = true;
          std::vector<std::pair<nlohmann::json, int>> all;
          const int n = std::min(static_cast<int>(g_nams.size()), 256);
          for (int i = 0; i < n; ++i) all.emplace_back(g_nams[static_cast<size_t>(i)].rede, g_nams[static_cast<size_t>(i)].sample_rate);
          em_fundo([all]() {
            thread_calma();
            sleep(20); // deixa a reserva de modelos encher primeiro
            for (int i = 0; i < static_cast<int>(all.size()); ++i)
            {
              int z2 = 0;
              if (g_ofs[i].compare_exchange_strong(z2, -1)) g_ofs[i].store(measure_ofs(all[static_cast<size_t>(i)].first, all[static_cast<size_t>(i)].second, i));
            }
          });
        }
      }
      if (!s_a2b_logged)
      {
        s_a2b_logged = true;
        std::fprintf(stderr, "[nam_a2b] NAM A2b pronto (headroom +-16.0, loud +-12dB, cal=/tmp/nam_cal_dbu, dc5Hz=/tmp/nam_dc_on, A/B=/tmp/nam_a2b_off)\n");
      }
      bool cal_en = (::access(kCalOffCfg, F_OK) != 0) && (::access("/tmp/nam_cal_off", F_OK) != 0);
      if (std::FILE* cf = std::fopen("/tmp/nam_cal_dbu", "r"))
      {
        float v = 12.0f;
        if (std::fscanf(cf, "%f", &v) == 1 && pro::f32_finite(v) && v >= -30.f && v <= 30.f)
          g_cal_dbu_ref.store(v, std::memory_order_relaxed);
        std::fclose(cf);
      }
      g_cal_dbu_en.store(cal_en, std::memory_order_relaxed);
      g_cal_out_dbu_en.store(cal_en, std::memory_order_relaxed);
      g_p1_on.store(::access("/tmp/nam_p1_off", F_OK) != 0, std::memory_order_relaxed);
      const char* mstr = a2b_en
          ? (md == 0 ? "A2b LITE" : md == 1 ? "A2b FULL" : "A2b AUTO")
          : (md == 0 ? "A2 LITE" : md == 1 ? "A2 FULL" : "A2 AUTO");
      if (!pr)
        std::snprintf(stbuf, sizeof stbuf, "NAM LOADING...");
      else if (act < 0 || act >= static_cast<int>(g_nams.size()))
        std::snprintf(stbuf, sizeof stbuf, "%s | 48k | EMPTY SLOT", mstr);
      else
      {
        const auto& cm = g_nams[static_cast<size_t>(act)];
        std::string nm_s = cm.nome;
        if (nm_s.size() > 4 && nm_s.substr(nm_s.size() - 4) == ".nam")
          nm_s.resize(nm_s.size() - 4);
        if (nm_s.size() > 44)
          nm_s = nm_s.substr(0, 43) + "~";
        char meta[80];
        int mp = std::snprintf(meta, sizeof meta, "%s | 48k | %s", mstr, mn ? "MONO" : "2CH");
        if (cm.cab_tag == 2 && mp < static_cast<int>(sizeof meta))
          mp += std::snprintf(meta + mp, sizeof meta - static_cast<size_t>(mp), " | CAB");
        else if (cm.cab_tag == 1 && mp < static_cast<int>(sizeof meta))
          mp += std::snprintf(meta + mp, sizeof meta - static_cast<size_t>(mp), " | AMP ONLY");
        auto f_ok = [](float x, float lo, float hi) -> bool {
          uint32_t u = 0;
          std::memcpy(&u, &x, sizeof u);
          return ((u & 0x7f800000u) != 0x7f800000u) && (x >= lo) && (x <= hi);
        };
        if (f_ok(cm.in_dbu, -60.f, 60.f) && mp < static_cast<int>(sizeof meta))
          mp += std::snprintf(meta + mp, sizeof meta - static_cast<size_t>(mp), cal_en ? " | CAL %.0fdBu" : " | %.0fdBu", cm.in_dbu);
        if (f_ok(cm.loud, -120.f, 40.f) && mp < static_cast<int>(sizeof meta))
          mp += std::snprintf(meta + mp, sizeof meta - static_cast<size_t>(mp), " | %.1fdB", cm.loud);
        { // offset medido do modelo
          const int ov = act < 256 ? g_ofs[act].load(std::memory_order_relaxed) : 0;
          if (ov > 1 && mp < static_cast<int>(sizeof meta))
            mp += std::snprintf(meta + mp, sizeof meta - static_cast<size_t>(mp), " | OFS %.2fms%s", ((ov - 1) >> 1) / 48.0, ((ov - 1) & 1) ? " INV" : "");
        }
        std::snprintf(stbuf, sizeof stbuf, "%s\n%s", meta, nm_s.c_str());
      }
      std::string cur_st(stbuf);
      if (cur_st != ult_nam_st)
      {
        if (FILE* sf = std::fopen("/tmp/mx5_nam.tmp", "w"))
        {
          std::fputs(cur_st.c_str(), sf);
          std::fclose(sf);
          std::rename("/tmp/mx5_nam.tmp", "/tmp/mx5_nam.txt");
          ult_nam_st = std::move(cur_st);
        }
      }
    }
    if (!lang_ok && agora > 60.0) // Evil rodando ha 1 min: o idioma montado nesta partida esta confirmado
    {
      lang_ok = true;
      std::filesystem::remove(kLangTry, ec);
    }
    if (agora - visto > 3.0 || (!forcar && agora - ultimo_dado < 0.45)) // pagina aberta: 2 leituras por segundo
      continue;
    ultimo_dado = agora;
    // CPU por nucleo (desde a ultima leitura)
    int pc[5] = {0, 0, 0, 0, 0};
    {
      std::ifstream st("/proc/stat");
      std::string l;
      while (std::getline(st, l) && l.rfind("cpu", 0) == 0)
      {
        int k = 0;
        if (l[3] == ' ')
          k = 4;
        else
          k = l[3] - '0';
        if (k < 0 || k > 4)
          continue;
        unsigned long long v[8] = {};
        std::sscanf(l.c_str() + 4, "%llu %llu %llu %llu %llu %llu %llu %llu", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]);
        unsigned long long tot = 0;
        for (auto x : v)
          tot += x;
        const unsigned long long ociosa = v[3] + v[4];
        const unsigned long long dt = tot - pa[k][0], di = ociosa - pa[k][1];
        const float nv = pa[k][0] && dt ? static_cast<float>(100.0 * (dt - di) / dt) : 0.f;
        suave[k] += (nv - suave[k]) * 0.4f;
        pc[k] = static_cast<int>(suave[k] + 0.5f);
        pa[k][0] = tot;
        pa[k][1] = ociosa;
      }
    }
    {
      unsigned long long por_nucleo[4] = {0, 0, 0, 0};
      std::map<long, unsigned long long> th_now;
      std::error_code e3;
      for (auto& t : std::filesystem::directory_iterator("/proc/self/task", e3))
      {
        const std::string st = ler((t.path() / "stat").c_str(), 512);
        const size_t q = st.rfind(')');
        if (q == std::string::npos)
          continue;
        // campos depois do ")": 3 estado ... 14 utime 15 stime ... 39 processador
        std::vector<std::string> f;
        size_t a = q + 2;
        while (a < st.size())
        {
          size_t b = st.find(' ', a);
          if (b == std::string::npos) b = st.size();
          f.push_back(st.substr(a, b - a));
          a = b + 1;
        }
        if (f.size() < 37)
          continue;
        const unsigned long long tt = std::strtoull(f[11].c_str(), nullptr, 10) + std::strtoull(f[12].c_str(), nullptr, 10);
        const int cpu = std::atoi(f[36].c_str());
        const long tid = std::atol(t.path().filename().c_str());
        th_now[tid] = tt;
        auto it = th_prev.find(tid);
        if (it != th_prev.end() && cpu >= 0 && cpu < 4 && tt >= it->second)
          por_nucleo[cpu] += tt - it->second;
      }
      const double dts = t_prev < 0 ? 0 : agora - t_prev;
      t_prev = agora;
      th_prev.swap(th_now);
      const double hz = static_cast<double>(sysconf(_SC_CLK_TCK));
      int soma = 0;
      for (int k = 0; k < 4; ++k)
      {
        if (dts > 0.1)
        {
          const float ev = static_cast<float>(std::min(100.0, 100.0 * por_nucleo[k] / hz / dts));
          if (ev > static_cast<float>(pc[k])) // o maior dos dois (o /proc/stat conta tambem os outros processos)
          {
            suave[k] += (ev - suave[k]) * 0.4f;
            pc[k] = static_cast<int>(suave[k] + 0.5f);
          }
        }
        soma += pc[k];
      }
      pc[4] = (soma + 2) / 4;
    }
    const int temp = std::atoi(ler(tz.c_str(), 32).c_str());
    const int mv = std::atoi(ler("/sys/class/power_supply/az01-ac-power/voltage_now", 32).c_str()) / 1000; // fonte de entrada (uV -> mV)
    struct statvfs sv{};
    const bool usb_ok = statvfs(kUsb, &sv) == 0;
    const double tot_mb = usb_ok ? double(sv.f_blocks) * sv.f_frsize / 1048576.0 : 0;
    const double livre_mb = usb_ok ? double(sv.f_bavail) * sv.f_frsize / 1048576.0 : 0;
    const bool expo = exportado();
    const bool expo_antes = ultimo_expo;
    ultimo_expo = expo;
    if (!expo && (forcar || expo_antes || agora - ultima_conta > 5.0)) // contagens: ao abrir, apos comando, ao fechar o pen drive e a cada 5 s com a pagina aberta
    {
      ultima_conta = agora;
      lix = 0;
      lixn = 0;
      for (const char* d : kTrash)
        lix += soma(std::filesystem::path(kUsb) / d, lixn);
      irn = 0;
      irb = soma(std::filesystem::path(kUsb) / "Impulse Responses", irn, ".wav");
      { // IRs usados em rigs salvos e que nao existem mais (lista feita pelo nam-sync)
        std::ifstream f("/tmp/mx5_ir_faltando");
        std::set<std::string> u;
        std::string l;
        while (std::getline(f, l))
          if (!l.empty()) u.insert(l.substr(0, l.find('	')));
        irf = static_cast<int>(u.size());
      }
    }
    (void)irb;
    double up = 0;
    std::sscanf(ler("/proc/uptime", 64).c_str(), "%lf", &up);
    const bool prontos = g_nams_ok.load(std::memory_order_acquire);
    int nm = prontos ? static_cast<int>(g_nams.size()) : g_dbg_nm.load(std::memory_order_relaxed);
    if (nm < 0) { const std::string c = ler("/tmp/mx5_nam_cnt", 16); int v = -1; if (std::sscanf(c.c_str(), "%d", &v) == 1 && v >= 0) nm = v; }
    int nl = 0;
    if (prontos)
      for (const auto& c : g_nams)
        nl += std::isfinite(c.loud) ? 1 : 0;
    std::string lg = ler(kLang, 8), lgon = ler(kLangOn, 8);
    while (!lg.empty() && std::isspace(static_cast<unsigned char>(lg.back()))) lg.pop_back();
    while (!lgon.empty() && std::isspace(static_cast<unsigned char>(lgon.back()))) lgon.pop_back();
    auto valida = [](std::string& x) { if (x != "pt" && x != "es" && x != "fr") x = "en"; };
    valida(lg);
    valida(lgon);
    char o[1280];
    std::snprintf(o, sizeof o,
                  "seq=%u\ncpu=%d\nc0=%d\nc1=%d\nc2=%d\nc3=%d\ntemp=%.1f\nmem_tot=%.0f\nmem_livre=%.0f\nlix=%.1f\nlixn=%d\nusb=%d\n"
                  "nam=%d\nres=%d\nnam_loud=%d\nir=%d\nirf=%d\nup=%.0f\nloud=%d\ncal=%d\nonpress=%s\nrighold=%d\nvolt=%.2f\nlang=%s\nlang_on=%s\nver=MX5 VENENO v13\nmsg=%s\n",
                  ++seq, pc[4], pc[0], pc[1], pc[2], pc[3], temp / 1000.0, tot_mb, livre_mb, lix / 1048576.0, lixn, expo ? 1 : 0,
                  nm, g_pool_ready_count.load(std::memory_order_relaxed), nl, irn, irf, up, g_loud_on.load() ? 1 : 0, g_cal_dbu_en.load() ? 1 : 0, (::access(kOnPressFs12, F_OK) == 0 ? "fs12" : (::access(kOnPressAll, F_OK) == 0 ? "all" : "off")), (::access(kRigHold, F_OK) == 0 ? 1 : 0), mv / 1000.0, lg.c_str(), lgon.c_str(), msg.c_str());
    if (FILE* f = std::fopen("/tmp/mx5p4.tmp", "w"))
    {
      std::fputs(o, f);
      std::fclose(f);
      std::rename("/tmp/mx5p4.tmp", kOut);
    }
  }
  return nullptr;
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0)
    return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0)
    return;
  std::error_code ec;
  g_loud_on.store(std::filesystem::exists(kLoudCfg, ec));
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setstacksize(&a, 256 * 1024);
  pthread_t th;
  const bool ok = pthread_create(&th, &a, laco, nullptr) == 0;
  pthread_attr_destroy(&a);
  if (ok)
    pthread_detach(th);
  nam_a2_log("painel: thread da pagina 4 %s", ok ? "ok" : "FALHOU");
}
} // namespace painel

// ---------------------------------------------------------------------------------------
// Estabilizador de USB Audio (GOT.PLT hook + micro-resampler linear S24_3LE)
#include <dlfcn.h>
#include <sys/mman.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <atomic>
#include <unistd.h>

namespace usbfix
{
using pcm_t = void*;
using sw_params_t = void*;
using sframes_t = long;
using uframes_t = unsigned long;

using fn_open_t = int (*)(pcm_t*, const char*, int, int);
using fn_close_t = int (*)(pcm_t);
using fn_start_th_t = int (*)(pcm_t, sw_params_t, uframes_t);
using fn_writei_t = sframes_t (*)(pcm_t, const void*, uframes_t);
using fn_forward_t = sframes_t (*)(pcm_t, uframes_t);
using fn_avail_t = sframes_t (*)(pcm_t);
using fn_f2b_t = long (*)(pcm_t, sframes_t);

static fn_open_t real_open = nullptr;
static fn_close_t real_close = nullptr;
static fn_start_th_t real_start_th = nullptr;
static fn_writei_t real_writei = nullptr;
static fn_forward_t real_forward = nullptr;
static fn_avail_t real_avail = nullptr;
static fn_f2b_t real_f2b = nullptr;

static std::atomic<pcm_t> g_usb_play{nullptr};
static std::atomic<int> g_bpf{0};
static std::atomic<bool> g_off{false};
static std::atomic<uint32_t> g_add{0}, g_drop{0}, g_fwd{0}, g_calls{0};
static std::atomic<long> g_last_avail{0};
static int32_t g_last_s24[4] = {0, 0, 0, 0};

static inline int32_t read_s24(const uint8_t* p)
{
  int32_t v = static_cast<int32_t>(p[0]) |
              (static_cast<int32_t>(p[1]) << 8) |
              (static_cast<int32_t>(p[2]) << 16);
  if (v & 0x800000) v |= static_cast<int32_t>(0xFF000000);
  return v;
}

static inline void write_s24(uint8_t* p, int32_t v)
{
  if (v > 8388607) v = 8388607;
  else if (v < -8388608) v = -8388608;
  p[0] = static_cast<uint8_t>(v & 0xFF);
  p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
  p[2] = static_cast<uint8_t>((v >> 16) & 0xFF);
}

// Reamostragem linear suave de in_n -> out_n quadros em S24_3LE 4 canais (12 B/quadro).
// Usa g_last_s24[] como amostra anterior (indice -1) para continuidade perfeita entre blocos!
static void resample_s24_4ch(const uint8_t* in, uframes_t in_n, uint8_t* out, uframes_t out_n)
{
  // Mapeia k = 0..out_n-1 -> pos = (k + 1) * in_n / out_n - 1  em [-1 .. in_n-1]
  // Assim o ultimo quadro out[out_n-1] coincide exatamente com in[in_n-1]!
  const double step = static_cast<double>(in_n) / static_cast<double>(out_n);
  for (uframes_t k = 0; k < out_n; ++k)
  {
    const double pos = (static_cast<double>(k) + 1.0) * step - 1.0;
    const int i0 = (pos < 0.0) ? -1 : static_cast<int>(pos);
    const int i1 = (i0 + 1 < static_cast<int>(in_n)) ? (i0 + 1) : static_cast<int>(in_n) - 1;
    const double frac = pos - static_cast<double>(i0);
    const int32_t f16 = static_cast<int32_t>(frac * 65536.0);
    uint8_t* dst = out + k * 12;
    for (int ch = 0; ch < 4; ++ch)
    {
      const int32_t s0 = (i0 < 0) ? g_last_s24[ch] : read_s24(in + i0 * 12 + ch * 3);
      const int32_t s1 = read_s24(in + i1 * 12 + ch * 3);
      const int64_t diff = static_cast<int64_t>(s1) - static_cast<int64_t>(s0);
      const int32_t val = s0 + static_cast<int32_t>((diff * f16) >> 16);
      write_s24(dst + ch * 3, val);
    }
  }
  const uint8_t* last = in + (in_n - 1) * 12;
  for (int ch = 0; ch < 4; ++ch)
    g_last_s24[ch] = read_s24(last + ch * 3);
}

static bool is_uac2_name(const char* name)
{
  if (!name) return false;
  return std::strstr(name, "UAC2") != nullptr ||
         std::strstr(name, "uac2") != nullptr ||
         std::strstr(name, "hw:2") != nullptr ||
         std::strstr(name, ":2,") != nullptr;
}

static void log_line(const char* msg)
{
  FILE* f = std::fopen("/tmp/usbfix.log", "a");
  if (f) { std::fputs(msg, f); std::fclose(f); }
}

static int hook_open(pcm_t* pcmp, const char* name, int stream, int mode)
{
  const int rc = real_open(pcmp, name, stream, mode);
  if (rc == 0 && pcmp && *pcmp && stream == 0 && is_uac2_name(name))
  {
    const bool off = (access("/tmp/usb_fix_off", F_OK) == 0);
    g_off.store(off, std::memory_order_relaxed);
    g_bpf.store(0, std::memory_order_relaxed);
    g_add.store(0, std::memory_order_relaxed);
    g_drop.store(0, std::memory_order_relaxed);
    g_fwd.store(0, std::memory_order_relaxed);
    g_calls.store(0, std::memory_order_relaxed);
    for (int ch = 0; ch < 4; ++ch) g_last_s24[ch] = 0;
    g_usb_play.store(*pcmp, std::memory_order_release);
    char b[160];
    std::snprintf(b, sizeof b, "open name=%s stream=%d pcm=%p off=%d (linear-s24)\n", name ? name : "?", stream, *pcmp, off ? 1 : 0);
    log_line(b);
  }
  return rc;
}

static int hook_close(pcm_t pcm)
{
  if (pcm && pcm == g_usb_play.load(std::memory_order_acquire))
  {
    char b[160];
    std::snprintf(b, sizeof b, "close pcm=%p calls=%u add=%u drop=%u fwd=%u last_avail=%ld\n",
                  pcm, g_calls.load(), g_add.load(), g_drop.load(), g_fwd.load(), g_last_avail.load());
    log_line(b);
    g_usb_play.store(nullptr, std::memory_order_release);
    g_bpf.store(0, std::memory_order_relaxed);
  }
  return real_close(pcm);
}

static int hook_start_th(pcm_t pcm, sw_params_t params, uframes_t val)
{
  if (pcm && pcm == g_usb_play.load(std::memory_order_acquire) &&
      !g_off.load(std::memory_order_relaxed) && val > 0 && val < 384)
  {
    val = 384; // 3 periodos = 384 quadros (centro do buffer de 768)
  }
  return real_start_th(pcm, params, val);
}

static sframes_t hook_writei(pcm_t pcm, const void* buffer, uframes_t size)
{
  if (!pcm || pcm != g_usb_play.load(std::memory_order_acquire) ||
      g_off.load(std::memory_order_relaxed) || !buffer || size < 16 || size > 256)
  {
    return real_writei(pcm, buffer, size);
  }

  int bpf = g_bpf.load(std::memory_order_relaxed);
  if (bpf <= 0 && real_f2b)
  {
    const long b = real_f2b(pcm, 1);
    if (b >= 4 && b <= 32)
    {
      bpf = static_cast<int>(b);
      g_bpf.store(bpf, std::memory_order_relaxed);
    }
  }
  if (bpf <= 0 || !real_avail)
    return real_writei(pcm, buffer, size);

  const long avail = real_avail(pcm);
  g_last_avail.store(avail, std::memory_order_relaxed);
  g_calls.fetch_add(1, std::memory_order_relaxed);

  const uint8_t* in = static_cast<const uint8_t*>(buffer);

  // Mantem avail centralizado (~384 antes do writei -> 256..384 preenchidos),
  // garantindo 240+ quadros (5 ms) de folga abaixo do gatilho 640 do Evil!
  uframes_t out_n = size;
  if (avail > 520 && avail < 700)
    out_n = size + 4;      // recuperacao rapida suave de stall do Windows (4x mais rapido)
  else if (avail > 420 && avail < 700)
    out_n = size + 1;      // absorve drift continuo (-48 frames/s do WDM/WaveLink) sem degrau
  else if (avail >= 0 && avail < 220)
    out_n = size - 1;      // evita encher demais se PC consumir mais devagar

  if (out_n != size && bpf == 12)
  {
    uint8_t tmp[(256 + 8) * 12];
    resample_s24_4ch(in, size, tmp, out_n);
    const long r = real_writei(pcm, tmp, out_n);
    if (r == static_cast<long>(out_n))
    {
      if (out_n > size) g_add.fetch_add(static_cast<uint32_t>(out_n - size), std::memory_order_relaxed);
      else g_drop.fetch_add(static_cast<uint32_t>(size - out_n), std::memory_order_relaxed);
      return static_cast<long>(size);
    }
    return r;
  }

  // Sem reamostragem: apenas atualiza g_last_s24 para continuidade do proximo bloco
  if (bpf == 12)
  {
    const uint8_t* last = in + (size - 1) * 12;
    for (int ch = 0; ch < 4; ++ch)
      g_last_s24[ch] = read_s24(last + ch * 3);
  }
  return real_writei(pcm, buffer, size);
}

static sframes_t hook_forward(pcm_t pcm, uframes_t frames)
{
  if (!pcm || pcm != g_usb_play.load(std::memory_order_acquire) ||
      g_off.load(std::memory_order_relaxed))
  {
    return real_forward(pcm, frames);
  }
  // Emergencia (stall extremo > 6 ms no PC): fade suave do ultimo valor ate zero (sem pico!)
  uint8_t buf[256 * 12];
  const int bpf = g_bpf.load(std::memory_order_relaxed);
  uframes_t left = frames;
  uframes_t done = 0;
  bool first = true;
  while (left > 0)
  {
    const uframes_t chunk = left > 256 ? 256 : left;
    std::memset(buf, 0, chunk * (bpf == 12 ? 12u : 12u));
    if (first && bpf == 12)
    {
      const uframes_t fn = chunk < 16 ? chunk : 16;
      for (uframes_t k = 0; k < fn; ++k)
      {
        const int32_t w = static_cast<int32_t>(fn - 1 - k);
        for (int ch = 0; ch < 4; ++ch)
          write_s24(buf + k * 12 + ch * 3, static_cast<int32_t>((static_cast<int64_t>(g_last_s24[ch]) * w) / static_cast<int32_t>(fn)));
      }
      for (int ch = 0; ch < 4; ++ch) g_last_s24[ch] = 0;
      first = false;
    }
    const long r = real_writei(pcm, buf, chunk);
    if (r <= 0) break;
    done += static_cast<uframes_t>(r);
    left -= static_cast<uframes_t>(r);
  }
  g_fwd.fetch_add(1, std::memory_order_relaxed);
  return static_cast<long>(done > 0 ? done : frames);
}

static bool patch_got(uintptr_t addr, void* fn)
{
  if (!veneno::is_addr_mapped_rw(addr)) return false;
  const uintptr_t pg = addr & ~uintptr_t(4095);
  mprotect(reinterpret_cast<void*>(pg), 4096, PROT_READ | PROT_WRITE);
  *reinterpret_cast<void**>(addr) = fn;
  return true;
}

__attribute__((constructor))
static void init_usbfix_got()
{
  char exe[64] = {};
  if (readlink("/proc/self/exe", exe, sizeof exe - 1) <= 0 || std::strcmp(exe, "/usr/Evil/Evil") != 0)
    return; // so dentro do Evil
  void* lib = dlopen("libasound.so.2", RTLD_LAZY | RTLD_NOLOAD);
  if (!lib) lib = RTLD_DEFAULT;
  real_open = reinterpret_cast<fn_open_t>(dlsym(lib, "snd_pcm_open"));
  real_close = reinterpret_cast<fn_close_t>(dlsym(lib, "snd_pcm_close"));
  real_start_th = reinterpret_cast<fn_start_th_t>(dlsym(lib, "snd_pcm_sw_params_set_start_threshold"));
  real_writei = reinterpret_cast<fn_writei_t>(dlsym(lib, "snd_pcm_writei"));
  real_forward = reinterpret_cast<fn_forward_t>(dlsym(lib, "snd_pcm_forward"));
  real_avail = reinterpret_cast<fn_avail_t>(dlsym(lib, "snd_pcm_avail"));
  real_f2b = reinterpret_cast<fn_f2b_t>(dlsym(lib, "snd_pcm_frames_to_bytes"));
  if (!real_open || !real_close || !real_start_th || !real_writei || !real_forward)
  {
    log_line("init_usbfix_got: missing libasound syms\n");
    return;
  }
  patch_got(veneno::target().got_snd_pcm_open, reinterpret_cast<void*>(&hook_open));
  patch_got(veneno::target().got_snd_pcm_close, reinterpret_cast<void*>(&hook_close));
  patch_got(veneno::target().got_snd_pcm_start_th, reinterpret_cast<void*>(&hook_start_th));
  patch_got(veneno::target().got_snd_pcm_writei, reinterpret_cast<void*>(&hook_writei));
  patch_got(veneno::target().got_snd_pcm_forward, reinterpret_cast<void*>(&hook_forward));
  log_line("init_usbfix_got: GOT.PLT patched OK (linear-s24)\n");
}
} // namespace usbfix

// ---------------------------------------------------------------------------------------
// Registrador de travamento (diagnostico)
#include <signal.h>
#include <ucontext.h>
#include <sys/prctl.h>
#include <dlfcn.h>
// assinatura gravada no binario
extern "C" __attribute__((used, visibility("default"))) const char mx5_veneno_assinatura[] =
    "MX5 VENENO by @JOHNSTARCZ (Starcz), 2026. Unofficial community mod for HeadRush MX5, Pedalboard and Gigboard. "
    "github.com/pagueobaixista-afk/headrush-mx5-veneno - Please credit the author. Third-party components keep their own licenses.";
// desligar sem religar
#include <linux/input.h>
#include <poll.h>
#include <dirent.h>
#include <time.h>
#include <sys/ioctl.h>
namespace desliga10
{
volatile uint32_t g_botao_s = 0; // CLOCK_MONOTONIC (s, sempre impar = nunca 0) do ultimo aperto do botao liga/desliga
inline uint32_t agora_s()
{
  timespec t{};
  clock_gettime(CLOCK_MONOTONIC, &t);
  return static_cast<uint32_t>(t.tv_sec) | 1u;
}
inline bool pediu_desligar()
{
  const uint32_t b = g_botao_s;
  return b != 0 && agora_s() - b < 300u;
}
inline bool pedido_app()
{
  static const char* const q[] = {"/tmp/evil-reboot-loader", "/tmp/evil-reboot", "/tmp/evil-restart",
                                  "/tmp/evil-factory-reset", "/tmp/evil-start-production-test"};
  for (const char* x : q)
    if (access(x, F_OK) == 0)
      return true;
  return false;
}
bool tem_tela()
{
  DIR* d = opendir("/proc/self/task");
  if (!d)
    return true;
  bool achou = false;
  char p[64], c[32];
  while (dirent* e = readdir(d))
  {
    if (e->d_name[0] == '.')
      continue;
    std::snprintf(p, sizeof p, "/proc/self/task/%s/comm", e->d_name);
    const int f = open(p, O_RDONLY | O_CLOEXEC);
    if (f < 0)
      continue;
    const ssize_t n = read(f, c, sizeof c - 1);
    close(f);
    if (n > 0 && std::strncmp(c, "QSGRenderThread", 15) == 0)
    {
      achou = true;
      break;
    }
  }
  closedir(d);
  return achou;
}
void anota(const char* t)
{
  const int f = open("/media/az01-internal/Evil/mx5crash.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (f >= 0)
  {
    if (write(f, t, std::strlen(t)) < 0) {}
    close(f);
  }
}
void* vigia(void*)
{
  prctl(PR_SET_NAME, "mx5desliga", 0, 0, 0);
  int fd = -1;
  for (int i = 0; i < 12 && fd < 0; ++i)
  {
    char p[32];
    std::snprintf(p, sizeof p, "/dev/input/event%d", i);
    const int f = open(p, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (f < 0)
      continue;
    constexpr int L = 8 * sizeof(unsigned long);
    unsigned long bits[KEY_MAX / L + 1] = {0};
    if (ioctl(f, EVIOCGBIT(EV_KEY, sizeof bits), bits) >= 0 && ((bits[KEY_POWER / L] >> (KEY_POWER % L)) & 1ul))
      fd = f;
    else
      close(f);
  }
  nam_a2_log(fd >= 0 ? "desliga: botao liga/desliga vigiado" : "desliga: botao nao achado (vale so o pedido do app)");
  uint32_t sem_tela_desde = 0;
  for (;;)
  {
    if (fd >= 0)
    {
      pollfd pf{fd, POLLIN, 0};
      if (poll(&pf, 1, 1000) > 0)
      {
        input_event ev[16];
        const ssize_t n = read(fd, ev, sizeof ev);
        for (ssize_t k = 0; n > 0 && k < n / static_cast<ssize_t>(sizeof(input_event)); ++k)
          if (ev[k].type == EV_KEY && ev[k].code == KEY_POWER && ev[k].value == 1)
          {
            g_botao_s = agora_s();
            nam_a2_log("desliga: botao apertado");
          }
      }
    }
    else
      sleep(1);
    if ((pediu_desligar() || pedido_app()) && !tem_tela())
    {
      const uint32_t t = agora_s();
      if (!sem_tela_desde)
        sem_tela_desde = t;
      else if (t - sem_tela_desde >= 15u)
      {
        anota("\n=== fechamento preso ha 15 s sem tela depois do pedido de desligar: saida 0 (v10)\n");
        _exit(0);
      }
    }
    else
      sem_tela_desde = 0;
  }
  return nullptr;
}
void inicia()
{
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  pthread_attr_setstacksize(&a, 65536);
  pthread_t th;
  if (pthread_create(&th, &a, vigia, nullptr) != 0)
    nam_a2_log("desliga: thread nao criada");
  pthread_attr_destroy(&a);
}
} // namespace desliga10

namespace crashlog
{
constexpr const char* kLog = "/media/az01-internal/Evil/mx5crash.log";
void escreve(int fd, const char* t) { if (write(fd, t, std::strlen(t)) < 0) {} }
void handler(int sig, siginfo_t* si, void* uc_)
{
  const int fd = open(kLog, O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd >= 0)
  {
    char b[512];
    char nome[20] = {0};
    prctl(PR_GET_NAME, nome, 0, 0, 0);
    const ucontext_t* uc = static_cast<const ucontext_t*>(uc_);
    Dl_info di{};
    const void* pc = reinterpret_cast<void*>(uc->uc_mcontext.arm_pc);
    const void* lr = reinterpret_cast<void*>(uc->uc_mcontext.arm_lr);
    dladdr(pc, &di);
    std::snprintf(b, sizeof b, "\n=== sinal %d codigo %d endereco %p thread '%s' tid %ld\npc %p lr %p sp %p\npc em %s (base %p) simbolo %s\n",
                  sig, si ? si->si_code : 0, si ? si->si_addr : nullptr, nome, static_cast<long>(gettid()), pc, lr,
                  reinterpret_cast<void*>(uc->uc_mcontext.arm_sp), di.dli_fname ? di.dli_fname : "?", di.dli_fbase,
                  di.dli_sname ? di.dli_sname : "?");
    escreve(fd, b);
    Dl_info dl{};
    if (dladdr(lr, &dl))
    {
      std::snprintf(b, sizeof b, "lr em %s (base %p) simbolo %s\n", dl.dli_fname ? dl.dli_fname : "?", dl.dli_fbase, dl.dli_sname ? dl.dli_sname : "?");
      escreve(fd, b);
    }
    // pilha crua (64 palavras) para achar enderecos de retorno
    const uint32_t* sp = reinterpret_cast<const uint32_t*>(uc->uc_mcontext.arm_sp);
    for (int i = 0; i < 64; i += 8)
    {
      std::snprintf(b, sizeof b, "sp+%03x: %08x %08x %08x %08x %08x %08x %08x %08x\n", i * 4, sp[i], sp[i + 1], sp[i + 2], sp[i + 3],
                    sp[i + 4], sp[i + 5], sp[i + 6], sp[i + 7]);
      escreve(fd, b);
    }
    close(fd);
  }
  // o app ja tinha pedido para fechar (Firmware Update, reiniciar, reset...): sair com 0, como o script espera
  static const char* const pedidos[] = {"/tmp/evil-reboot-loader", "/tmp/evil-reboot", "/tmp/evil-restart",
                                        "/tmp/evil-factory-reset", "/tmp/evil-start-production-test"};
  for (const char* q : pedidos)
    if (access(q, F_OK) == 0)
    {
      const int f2 = open(kLog, O_WRONLY | O_CREAT | O_APPEND, 0644);
      if (f2 >= 0) { escreve(f2, "travou ao fechar com pedido "); escreve(f2, q); escreve(f2, ": saida 0 (v9.6)\n"); close(f2); }
      _exit(0);
    }
  // travou depois do botao liga/desliga (ha < 300 s): o usuario pediu para desligar -> saida 0 = desligar
  if (desliga10::pediu_desligar())
  {
    const int f3 = open(kLog, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (f3 >= 0) { escreve(f3, "travou depois do botao de desligar: saida 0 (v10)\n"); close(f3); }
    _exit(0);
  }
  signal(sig, SIG_DFL);
  raise(sig);
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0)
    return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0)
    return;
  {
    const int f = open(kLog, O_RDONLY);
    if (f >= 0)
    {
      const off_t sz = lseek(f, 0, SEEK_END);
      close(f);
      if (sz > 65536)
        unlink(kLog);
    }
  }
  static char pilha[32768];
  stack_t ss{};
  ss.ss_sp = pilha;
  ss.ss_size = sizeof pilha;
  sigaltstack(&ss, nullptr);
  struct sigaction sa{};
  sa.sa_sigaction = handler;
  sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
  sigemptyset(&sa.sa_mask);
  for (int sg : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT})
    sigaction(sg, &sa, nullptr);
  desliga10::inicia();
}
} // namespace crashlog

// ---------------------------------------------------------------------------------------
// DARK 7000 (Starcz, motor v4 limpo sem codigo morto v1/v2/v3)
#include "bdist_b7000_v4.h"
namespace bdistx
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
inline uintptr_t get_kTabela() { return veneno::target().bdist7000.tabela; }
inline uint32_t get_kOrigProcess() { return veneno::target().bdist7000.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
std::atomic<uint32_t> g_us_sum{0}, g_us_n{0}, g_us_max{0};
std::atomic<bool> g_use_orig{false};

struct Inst
{
  std::atomic<void*> key{nullptr};
  uint64_t last_use = 0;
  b7000v4::Channel ch[2];
  bool mono_mode = true;
  bool was_off = true;
};

Inst g_inst[6];
uint64_t g_use_seq = 0;

inline float rf(const uint8_t* m, int off)
{
  float v = 0.f;
  std::memcpy(&v, m + off, sizeof v);
  return v;
}

Inst* inst_for(void* key)
{
  const uint64_t seq = ++g_use_seq;
  for (auto& I : g_inst)
    if (I.key.load(std::memory_order_acquire) == key)
    {
      I.last_use = seq;
      return &I;
    }
  for (auto& I : g_inst)
  {
    void* expected = nullptr;
    if (I.key.compare_exchange_strong(expected, key, std::memory_order_acq_rel))
    {
      I.ch[0].reset(48000.f);
      I.ch[1].reset(48000.f);
      I.mono_mode = true;
      I.was_off = true;
      I.last_use = seq;
      return &I;
    }
  }
  Inst* victim = &g_inst[0];
  for (auto& I : g_inst)
    if (I.last_use < victim->last_use)
      victim = &I;
  victim->ch[0].reset(48000.f);
  victim->ch[1].reset(48000.f);
  victim->mono_mode = true;
  victim->was_off = true;
  victim->last_use = seq;
  victim->key.store(key, std::memory_order_release);
  return victim;
}

inline void read_params(const uint8_t* m, b7000v4::Params& q, float& fs)
{
  const float sr = rf(m, 0x2b0);
  fs = (sr >= 22050.f && sr <= 192000.f) ? sr : 48000.f;
  q.dist_lev = std::clamp(rf(m, 0x940), 0.f, 1.f);
  q.drive    = std::clamp(rf(m, 0x954), 0.f, 1.f);
  q.blend    = std::clamp(rf(m, 0x960), 0.f, 1.f);
  q.master   = std::clamp(rf(m, 0x974), 0.f, 1.f);
  q.bass_db  = (std::clamp(rf(m, 0x988), 0.f, 1.f) - 0.5f) * 24.f;
  q.lomid_db = (std::clamp(rf(m, 0x99c), 0.f, 1.f) - 0.5f) * 24.f;
  q.himid_db = (std::clamp(rf(m, 0x9b0), 0.f, 1.f) - 0.5f) * 24.f;
  q.treb_db  = (std::clamp(rf(m, 0x9c4), 0.f, 1.f) - 0.5f) * 40.f;
  const float lfq = rf(m, 0x9d8);
  const float hfq = rf(m, 0x9ec);
  q.lomid_hz = (lfq <= 1.5f) ? (250.f + 750.f * std::clamp(lfq, 0.f, 1.f)) : std::clamp(lfq, 250.f, 1000.f);
  q.himid_hz = (hfq <= 1.5f) ? (750.f + 2250.f * std::clamp(hfq, 0.f, 1.f)) : std::clamp(hfq, 750.f, 3000.f);
  q.bite     = static_cast<int>(m[0xa00]);
  q.growl    = static_cast<int>(m[0xa03]);
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    for (;;)
    {
      sleep(1);
      g_use_orig.store(access("/tmp/bdist_original", F_OK) == 0, std::memory_order_relaxed);
      const uint32_t n = g_us_n.exchange(0), sum = g_us_sum.exchange(0), mx = g_us_max.exchange(0);
      if (access("/tmp/bdist_dbg", F_OK) == 0)
      {
        if (FILE* o = std::fopen("/tmp/bdist_cpu.txt", "w"))
        {
          std::fprintf(o, "blocos %u media %.1f us max %u us total %u\n", n, n ? sum / (double)n : 0.0, mx, g_blocks.load());
          std::fclose(o);
        }
      }
    }
  });
}

void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx);
void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  bypfade::run(this_, in, nch, out, nf, [&] { process_core(this_, p2, in, nch, out, nf, flags, ctx); });
}
void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  Inst* I = (this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0]) ? inst_for(this_) : nullptr;
  if (!I || bypfade::byp(this_) || g_use_orig.load(std::memory_order_relaxed))
  {
    if (I) I->was_off = true;
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }
  timespec t0, t1;
  clock_gettime(CLOCK_MONOTONIC, &t0);
  sem_denormais();

  b7000v4::Params q;
  float fs = 48000.f;
  read_params(m, q, fs);

  if (I->was_off || I->ch[0].fs != fs)
  {
    I->ch[0].reset(fs);
    I->ch[1].reset(fs);
    I->mono_mode = true;
    I->was_off = false;
  }

  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  const bool two = n2 == 2 && in[1] && out[1];
  const bool mono = !two || std::memcmp(in[0], in[1], static_cast<size_t>(nf) * sizeof(float)) == 0;
  if (mono)
  {
    I->ch[0].process_block(in[0], out[0], nf, q);
    if (two && out[1] != out[0])
      std::memcpy(out[1], out[0], static_cast<size_t>(nf) * sizeof(float));
    I->mono_mode = true;
  }
  else
  {
    if (I->mono_mode) I->ch[1] = I->ch[0];
    I->ch[0].process_block(in[0], out[0], nf, q);
    I->ch[1].process_block(in[1], out[1], nf, q);
    I->mono_mode = false;
  }

  g_blocks.fetch_add(1, std::memory_order_relaxed);
  clock_gettime(CLOCK_MONOTONIC, &t1);
  const uint32_t us = static_cast<uint32_t>((t1.tv_sec - t0.tv_sec) * 1000000 + (t1.tv_nsec - t0.tv_nsec) / 1000);
  g_us_sum.fetch_add(us, std::memory_order_relaxed);
  g_us_n.fetch_add(1, std::memory_order_relaxed);
  uint32_t mx = g_us_max.load(std::memory_order_relaxed);
  while (us > mx && !g_us_max.compare_exchange_weak(mx, us)) {}
}

void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0)
    return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0)
    return;
  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_bdist_off.txt", ec))
  {
    nam_a2_log("bdist: desligado (nam_bdist_off.txt), fica o B Dist 7000 original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0)
    return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("bdist: tabela do B Dist 7000 diferente do esperado (%x), fica o original", w[8]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0)
  {
    nam_a2_log("bdist: mprotect falhou, fica o original");
    return;
  }
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  watcher();
}
} // namespace bdistx

// ---------------------------------------------------------------------------------------
// Tri Fuzz -> Bass Muffin Starcz (bass_big_muff.h)
#include "bass_big_muff.h"
namespace bbmx
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
inline uintptr_t get_kTabela() { return veneno::target().trifuzz.tabela; } // multi-target (trifuzz)
inline uint32_t get_kOrigProcess() { return veneno::target().trifuzz.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
std::atomic<bool> g_use_orig{false};
std::atomic<int> g_mode{starcz::BassBigMuff::MODE_DRY};

struct Inst
{
  std::atomic<void*> key{nullptr};
  uint64_t last_use = 0;
  starcz::BassBigMuff ch[2];
  float fs = 48000.f;
  bool was_off = true;
};

Inst g_inst[6];
uint64_t g_use_seq = 0;

inline float rf(const uint8_t* m, int off)
{
  float v = 0.f;
  std::memcpy(&v, m + off, sizeof v);
  return v;
}

Inst* inst_for(void* key)
{
  const uint64_t seq = ++g_use_seq;
  for (auto& I : g_inst)
    if (I.key.load(std::memory_order_acquire) == key) { I.last_use = seq; return &I; }
  for (auto& I : g_inst)
  {
    void* expected = nullptr;
    if (I.key.compare_exchange_strong(expected, key, std::memory_order_acq_rel))
    {
      I.ch[0].init(48000.f); I.ch[1].init(48000.f);
      I.fs = 48000.f; I.was_off = true; I.last_use = seq;
      return &I;
    }
  }
  Inst* victim = &g_inst[0];
  for (auto& I : g_inst) if (I.last_use < victim->last_use) victim = &I;
  victim->ch[0].init(48000.f); victim->ch[1].init(48000.f);
  victim->fs = 48000.f; victim->was_off = true; victim->last_use = seq;
  victim->key.store(key, std::memory_order_release);
  return victim;
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    for (;;)
    {
      sleep(1);
      g_use_orig.store(access("/tmp/bbm_original", F_OK) == 0, std::memory_order_relaxed);
      if (FILE* f = std::fopen("/media/az01-internal/Evil/mx5mod_bbm_mode", "r"))
      {
        int m = starcz::BassBigMuff::MODE_DRY;
        if (std::fscanf(f, "%d", &m) == 1 && m >= 0 && m <= 2)
          g_mode.store(m, std::memory_order_relaxed);
        std::fclose(f);
      }
    }
  });
}

void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx);
void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{ // rampa ao ligar/desligar
  bypfade::run(this_, in, nch, out, nf, [&] { process_core(this_, p2, in, nch, out, nf, flags, ctx); });
}
void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  Inst* I = (this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0]) ? inst_for(this_) : nullptr;
  if (!I || bypfade::byp(this_) || g_use_orig.load(std::memory_order_relaxed))
  {
    if (I) I->was_off = true;
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }

  sem_denormais();
  const float sr = rf(m, 0x2b0);
  const float fs = (sr >= 22050.f && sr <= 192000.f) ? sr : 48000.f;
  if (I->was_off || I->fs != fs)
  {
    I->ch[0].init(fs); I->ch[1].init(fs);
    I->fs = fs; I->was_off = false;
  }

  const float vol = std::clamp(rf(m, 0x350), 0.f, 1.f);
  const float sus = std::clamp(rf(m, 0x364), 0.f, 1.f);
  const float ton = std::clamp(rf(m, 0x370), 0.f, 1.f);
  const int mode = g_mode.load(std::memory_order_relaxed);

  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  for (uint32_t c = 0; c < n2; ++c)
  {
    if (!in[c] || !out[c]) continue;
    I->ch[c].p.volume = vol;
    I->ch[c].p.sustain = sus;
    I->ch[c].p.tone = ton;
    I->ch[c].p.mode = mode;
    I->ch[c].p.dry_blend = 0.45f;
    I->ch[c].process(in[c], out[c], nf);
  }
  g_blocks.fetch_add(1, std::memory_order_relaxed);
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0) return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0) return;
  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_bbm_off.txt", ec))
  {
    nam_a2_log("bbm: desligado (nam_bbm_off.txt), fica o Tri Fuzz original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("bbm: tabela do Tri Fuzz diferente do esperado (%x), fica o original", w[8]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0) return;
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  watcher();
  nam_a2_log("bbm: Bass Big Muff Starcz instalado no Tri Fuzz");
}
} // namespace bbmx

// ---------------------------------------------------------------------------------------
// Anxiety OD -> Tynder Starcz (tynder_od.h)
#include "tynder_od.h"
namespace grinderx
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
inline uintptr_t get_kTabela() { return veneno::target().anxiety.tabela; } // multi-target (anxiety)
inline uint32_t get_kOrigProcess() { return veneno::target().anxiety.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
std::atomic<bool> g_use_orig{false};

struct Inst
{
  std::atomic<void*> key{nullptr};
  uint64_t last_use = 0;
  starcz::TynderOD ch[2];
  float fs = 48000.f;
  bool was_off = true;
};

Inst g_inst[6];
uint64_t g_use_seq = 0;

inline float rf(const uint8_t* m, int off)
{
  float v = 0.f;
  std::memcpy(&v, m + off, sizeof v);
  return v;
}

Inst* inst_for(void* key)
{
  const uint64_t seq = ++g_use_seq;
  for (auto& I : g_inst)
    if (I.key.load(std::memory_order_acquire) == key) { I.last_use = seq; return &I; }
  for (auto& I : g_inst)
  {
    void* expected = nullptr;
    if (I.key.compare_exchange_strong(expected, key, std::memory_order_acq_rel))
    {
      I.ch[0].init(48000.f); I.ch[1].init(48000.f);
      I.fs = 48000.f; I.was_off = true; I.last_use = seq;
      return &I;
    }
  }
  Inst* victim = &g_inst[0];
  for (auto& I : g_inst) if (I.last_use < victim->last_use) victim = &I;
  victim->ch[0].init(48000.f); victim->ch[1].init(48000.f);
  victim->fs = 48000.f; victim->was_off = true; victim->last_use = seq;
  victim->key.store(key, std::memory_order_release);
  return victim;
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    for (;;)
    {
      sleep(1);
      g_use_orig.store(access("/tmp/grinder_original", F_OK) == 0, std::memory_order_relaxed);
    }
  });
}

void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx);
void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{ // rampa ao ligar/desligar
  bypfade::run(this_, in, nch, out, nf, [&] { process_core(this_, p2, in, nch, out, nf, flags, ctx); });
}
void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  Inst* I = (this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0]) ? inst_for(this_) : nullptr;
  if (!I || bypfade::byp(this_) || g_use_orig.load(std::memory_order_relaxed))
  {
    if (I) I->was_off = true;
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }

  sem_denormais();
  const float sr = rf(m, 0x2b0);
  const float fs = (sr >= 22050.f && sr <= 192000.f) ? sr : 48000.f;
  if (I->was_off || I->fs != fs)
  {
    I->ch[0].init(fs); I->ch[1].init(fs);
    I->fs = fs; I->was_off = false;
  }

  // Offsets exatos dos 4 controles nativos do AnxietyOD (verificados ao vivo na MX5)
  const float tone = std::clamp(rf(m, 0x520), 0.f, 1.f);
  const float drive = std::clamp(rf(m, 0x534), 0.f, 1.f);
  const float level = std::clamp(rf(m, 0x548), 0.f, 1.f);
  const int mode = (m[0x554] != 0) ? starcz::TynderOD::MODE_HP : starcz::TynderOD::MODE_LP;

  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  // Otimizacao mono L==R (igual b7000v4): economiza 50% de CPU no Core 1 quando sinal e mono
  const bool mono_dup = (n2 == 2 && in[1] && out[1] &&
                         in[0][0] == in[1][0] && in[0][nf >> 1] == in[1][nf >> 1] && in[0][nf - 1] == in[1][nf - 1]);
  if (mono_dup)
  {
    I->ch[0].p.tone = tone;
    I->ch[0].p.drive = drive;
    I->ch[0].p.level = level;
    I->ch[0].p.mode = mode;
    I->ch[0].process(in[0], out[0], nf);
    std::memcpy(out[1], out[0], static_cast<size_t>(nf) * sizeof(float));
  }
  else
  {
    for (uint32_t c = 0; c < n2; ++c)
    {
      if (!in[c] || !out[c]) continue;
      I->ch[c].p.tone = tone;
      I->ch[c].p.drive = drive;
      I->ch[c].p.level = level;
      I->ch[c].p.mode = mode;
      I->ch[c].process(in[c], out[c], nf);
    }
  }
  g_blocks.fetch_add(1, std::memory_order_relaxed);
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0) return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0) return;
  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_grinder_off.txt", ec))
  {
    nam_a2_log("grinder: desligado (nam_grinder_off.txt), fica o Anxiety OD original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("grinder: tabela do Anxiety OD diferente do esperado (%x), fica o original", w[8]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0) return;
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  watcher();
  nam_a2_log("grinder: Tynder Starcz instalado no Anxiety OD");
}
} // namespace grinderx

// ---------------------------------------------------------------------------------------
// Green JRC-OD -> TS Starcz (ts_starcz.h)
#include "ts_starcz.h"
namespace ts_starczx
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
inline uintptr_t get_kTabela() { return veneno::target().greenjrc.tabela; }
inline uint32_t get_kOrigProcess() { return veneno::target().greenjrc.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
std::atomic<bool> g_use_orig{false};
std::atomic<int> g_mode{starcz::TSStarcz::MODE_808};
std::atomic<int> g_clean{starcz::TSStarcz::CLEAN_OFF};

struct Inst
{
  std::atomic<void*> key{nullptr};
  uint64_t last_use = 0;
  starcz::TSStarcz ch[2];
  float fs = 48000.f;
  bool was_off = true;
};

Inst g_inst[6];
uint64_t g_use_seq = 0;

inline float rf(const uint8_t* m, int off)
{
  float v = 0.f;
  std::memcpy(&v, m + off, sizeof v);
  return v;
}

Inst* inst_for(void* key)
{
  const uint64_t seq = ++g_use_seq;
  for (auto& I : g_inst)
    if (I.key.load(std::memory_order_acquire) == key) { I.last_use = seq; return &I; }
  for (auto& I : g_inst)
  {
    void* expected = nullptr;
    if (I.key.compare_exchange_strong(expected, key, std::memory_order_acq_rel))
    {
      I.ch[0].init(48000.f); I.ch[1].init(48000.f);
      I.fs = 48000.f; I.was_off = true; I.last_use = seq;
      return &I;
    }
  }
  Inst* victim = &g_inst[0];
  for (auto& I : g_inst) if (I.last_use < victim->last_use) victim = &I;
  victim->ch[0].init(48000.f); victim->ch[1].init(48000.f);
  victim->fs = 48000.f; victim->was_off = true; victim->last_use = seq;
  victim->key.store(key, std::memory_order_release);
  return victim;
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    for (;;)
    {
      usleep(250000);
      const bool orig = (access("/tmp/ts_original", F_OK) == 0) || (access("/tmp/green_original", F_OK) == 0);
      g_use_orig.store(orig, std::memory_order_relaxed);
      if (FILE* f = std::fopen("/media/az01-internal/Evil/mx5mod_ts_cfg", "r"))
      {
        int md = 0, cl = 0;
        const int nr = std::fscanf(f, "%d %d", &md, &cl);
        if (nr >= 1 && md >= 0 && md <= 3) g_mode.store(md, std::memory_order_relaxed);
        if (nr >= 2 && cl >= 0 && cl <= 2) g_clean.store(cl, std::memory_order_relaxed);
        std::fclose(f);
      }
    }
  });
}

void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx);
void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  bypfade::run(this_, in, nch, out, nf, [&] { process_core(this_, p2, in, nch, out, nf, flags, ctx); });
}
void process_core(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx)
{
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  Inst* I = (this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0]) ? inst_for(this_) : nullptr;
  if (!I || bypfade::byp(this_) || g_use_orig.load(std::memory_order_relaxed) || g_mode.load(std::memory_order_relaxed) == 3) // 3 = GREEN (Legacy)
  {
    if (I) I->was_off = true;
    g_orig(this_, p2, in, nch, out, nf, flags, ctx);
    return;
  }

  sem_denormais();
  const float sr = rf(m, 0x2b0);
  const float fs = (sr >= 22050.f && sr <= 192000.f) ? sr : 48000.f;
  if (I->was_off || I->fs != fs)
  {
    I->ch[0].init(fs); I->ch[1].init(fs);
    I->fs = fs; I->was_off = false;
  }

  const float drive = std::clamp(rf(m, 0x3a8), 0.f, 1.f);
  const float tone  = std::clamp(rf(m, 0x3bc), 0.f, 1.f);
  const float level = std::clamp(rf(m, 0x3d0), 0.f, 1.f);
  const int   mode  = g_mode.load(std::memory_order_relaxed);
  const int   clean = g_clean.load(std::memory_order_relaxed);

  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  const bool mono_dup = (n2 == 2 && in[1] && out[1] &&
                         in[0][0] == in[1][0] && in[0][nf >> 1] == in[1][nf >> 1] && in[0][nf - 1] == in[1][nf - 1]);
  if (mono_dup)
  {
    auto& P = I->ch[0].p;
    P.drive = drive; P.tone = tone; P.level = level; P.mode = mode; P.clean = clean;
    I->ch[0].process(in[0], out[0], nf);
    std::memcpy(out[1], out[0], static_cast<size_t>(nf) * sizeof(float));
  }
  else
  {
    for (uint32_t c = 0; c < n2; ++c)
    {
      if (!in[c] || !out[c]) continue;
      auto& P = I->ch[c].p;
      P.drive = drive; P.tone = tone; P.level = level; P.mode = mode; P.clean = clean;
      I->ch[c].process(in[c], out[c], nf);
    }
  }
  g_blocks.fetch_add(1, std::memory_order_relaxed);
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0) return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0) return;
  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_ts_off.txt", ec) ||
      std::filesystem::exists(pasta_nam() / "nam_green_off.txt", ec))
  {
    nam_a2_log("ts_starcz: desligado por kill-switch, fica o Green JRC-OD original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("ts_starcz: tabela do Green JRC-OD diferente do esperado (%x), fica o original", w[8]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0) return;
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  watcher();
  nam_a2_log("ts_starcz: TS Starcz v2 instalado no Green JRC-OD (MODE 3 = Green original)");
}
} // namespace ts_starczx

// ---------------------------------------------------------------------------------------
// 4 blocos Starcz do Starcz (MX5 + Pedalboard): CalQ, Comp, ParaEQ Pro, Tilt EQ
#include "hook_snippet_graphic_eq.hpp"
#include "hook_snippet_side_comp.hpp"
#include "hook_snippet_para_eq.hpp"
#include "hook_snippet_bass_eq.hpp"
#include "hook_snippet_white_boost.hpp"
#include "hook_snippet_ao900_amp.hpp"
#include "hook_snippet_vintage_detune.hpp"
#include "hook_snippet_novos6.hpp"
namespace starcz5x
{
struct Cand { uintptr_t vt; uint32_t orig; uint32_t w2, w13; };
struct Alvo { const char* nome; const char* flag; const char* kill; uint32_t slot; Cand c[3]; void* fn; void* origvar; volatile bool* legacy; };
// c[0] = MX5 (hg04), c[1] = Pedalboard (mg01)
Alvo g_alvos[] = {
  {"Graphic EQ -> Starcz Cali Q", "/tmp/caliq_original", "nam_caliq_off.txt", 8, {{0x17e3b08u, 0x2c50e8u, 0x6e218u, 0x44073cu}, {0x182f9a8u, 0x2e89e0u, 0x7ad18u, 0x47b7c8u}, {0x17e8fb0u, 0x2c4a48u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_hook::hook_graphic_eq_process), reinterpret_cast<void*>(&starcz_hook::g_orig_graphic_eq_process), &starcz_hook::g_caliq_use_legacy},
  {"Side Comp -> Starcz Comp",       "/tmp/comp_original",  "nam_comp_off.txt",  7, {{0x17e8448u, 0x2ec888u, 0x6e218u, 0x44073cu}, {0x18345a8u, 0x3105b0u, 0x7ad18u, 0x47b7c8u}, {0x17ed938u, 0x2ec1f8u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_hook::hook_side_comp_process), reinterpret_cast<void*>(&starcz_hook::g_orig_side_comp_process), &starcz_hook::g_comp_use_legacy},
  {"Para EQ -> Starcz ParaEQ Pro",   "/tmp/paraeq_original","nam_paraeq_off.txt",8, {{0x17e388cu, 0x2c6908u, 0x6e218u, 0x44073cu}, {0x182f72cu, 0x2ea920u, 0x7ad18u, 0x47b7c8u}, {0x17e8db4u, 0x2c6268u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_hook::hook_para_eq_process), reinterpret_cast<void*>(&starcz_hook::g_orig_para_eq_process), &starcz_hook::g_paraeq_use_legacy},
  {"Bass EQ -> Starcz Simple EQ",    "/tmp/simple_original","nam_simple_off.txt",  8, {{0x17e3614u, 0x2c7f38u, 0x6e218u, 0x44073cu}, {0x182f4b4u, 0x2ec0e8u, 0x7ad18u, 0x47b7c8u}, {0x17e8b3cu, 0x2c7898u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_hook::hook_bass_eq_process), reinterpret_cast<void*>(&starcz_hook::g_orig_bass_eq_process), &starcz_hook::g_simple_use_legacy},
  {"White Boost -> Starcz Boo Booster", "/tmp/boo_original", "nam_boo_off.txt", 8, {{0x17edbe0u, 0x309028u, 0x6e218u, 0x44073cu}, {0x1839a88u, 0x32c238u, 0x7ad18u, 0x47b7c8u}, {0x17f2e08u, 0x308998u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_hook::hook_white_boost_process), reinterpret_cast<void*>(&starcz_hook::g_orig_white_boost_process), &starcz_hook::g_boo_use_legacy},
  {"EPB combo", "/tmp/ao900_original", "nam_ao900_off.txt", 7, {{0x15e737cu,0x139538u,0x6e218u,0x44073cu}, {0x1632e7cu, 0x15bf28u, 0x7ad18u, 0x47b7c8u}, {0x15ec3d8u, 0x13a0a0u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_hook::lab_process),reinterpret_cast<void*>(&starcz_hook::orig_combo),&starcz_hook::g_ao900_use_legacy},
  {"Detune -> Starcz Vintage", "/tmp/vintage_original", "nam_vintage_off.txt", 8, {{0x17e0774u, 0x2b7be0u, 0x6e218u, 0x44073cu}, {0x182c3fcu, 0x2db3b0u, 0x7ad18u, 0x47b7c8u}, {0x17e5ac8u, 0x2b7680u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_hook::hook_detune_process), reinterpret_cast<void*>(&starcz_hook::g_orig_detune_process), &starcz_hook::g_vintage_use_legacy},
  {"Ten Freq EQ -> Core Drive", "/tmp/coredrive_original", "nam_coredrive_off.txt", 8, {{0x17e242cu, 0x2c4018u, 0x6e218u, 0x44073cu}, {0x182e2ccu, 0x2e7910u, 0x7ad18u, 0x47b7c8u}, {0x17e79ecu, 0x2c3978u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::CoreDrive>::process), reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::CoreDrive>::orig), &starcz_novos6::Bloco<starcz_novos6::CoreDrive>::legacy},
  {"AIR Filter -> Heavy Dist", "/tmp/heavy_original", "nam_heavy_off.txt", 8, {{0x17e3a0cu, 0x2bff28u, 0x6e218u, 0x44073cu}, {0x182f8acu, 0x2e36f8u, 0x7ad18u, 0x47b7c8u}, {0x17e5e48u, 0x2bf888u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::Heavy>::process), reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::Heavy>::orig), &starcz_novos6::Bloco<starcz_novos6::Heavy>::legacy},
  {"Shimmer -> Chorus Pro", "/tmp/choruspro_original", "nam_choruspro_off.txt", 8, {{0x17e0970u, 0x2bed98u, 0x6e218u, 0x44073cu}, {0x182c5f8u, 0x2e2bc0u, 0x7ad18u, 0x47b7c8u}, {0x17e5c48u, 0x2be838u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::Chorus>::process), reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::Chorus>::orig), &starcz_novos6::Bloco<starcz_novos6::Chorus>::legacy},
  {"Multi Chorus -> Sub Octaver", "/tmp/suboct_original", "nam_suboct_off.txt", 8, {{0x17e55fcu, 0x2de4a0u, 0x6e218u, 0x44073cu}, {0x1831488u, 0x3015c8u, 0x7ad18u, 0x47b7c8u}, {0x17ea904u, 0x2de5f8u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::SubOct>::process), reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::SubOct>::orig), &starcz_novos6::Bloco<starcz_novos6::SubOct>::legacy},
  {"Reso Delay -> Analog Mod", "/tmp/analogmod_original", "nam_analogmod_off.txt", 8, {{0x17e68acu, 0x2d6a88u, 0x6e218u, 0x44073cu}, {0x18328d0u, 0x2fa4d8u, 0x7ad18u, 0x47b7c8u}, {0x17ebcccu, 0x2d63e8u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::Analog>::process), reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::Analog>::orig), &starcz_novos6::Bloco<starcz_novos6::Analog>::legacy},
  {"Dyn Delay -> Funk Filter", "/tmp/funk_original", "nam_funk_off.txt", 8, {{0x17e9718u, 0x2e5e90u, 0x6e218u, 0x44073cu}, {0x1835878u, 0x3095c8u, 0x7ad18u, 0x47b7c8u}, {0x17eeaf0u, 0x2e5800u, 0x6e34cu, 0x44a47cu}},
   reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::Funk>::process), reinterpret_cast<void*>(&starcz_novos6::Bloco<starcz_novos6::Funk>::orig), &starcz_novos6::Bloco<starcz_novos6::Funk>::legacy},
};
bool g_ok[13] = {};
static_assert(sizeof(g_alvos) / sizeof(g_alvos[0]) == 13);

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0) return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0) return;
  starcz_novos6::prepara_todos();
  const long pg = sysconf(_SC_PAGESIZE);
  bool algum = false;
  for (int i = 0; i < 13; ++i)
  {
    Alvo& A = g_alvos[i];
    std::error_code ec;
    if (std::filesystem::exists(pasta_nam() / A.kill, ec)) { nam_a2_log("starcz5: %s desligado por kill-switch", A.nome); continue; }
    uintptr_t vt = 0;
    uint32_t w[16] = {0};
    const int fd = open("/proc/self/mem", O_RDONLY);
    if (fd < 0) continue;
    for (int k = 0; k < 3 && !vt; ++k)   // MX5, Pedalboard, Gigboard
    {
      const Cand& C = A.c[k];
      std::memset(w, 0, sizeof w);
      const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(C.vt));
      if (r == static_cast<ssize_t>(sizeof w) && w[A.slot] == C.orig && w[2] == C.w2 && w[13] == C.w13) vt = C.vt;
    }
    close(fd);
    if (!vt) { nam_a2_log("starcz5: %s tabela diferente, fica o original", A.nome); continue; }
    std::memcpy(A.origvar, &w[A.slot], sizeof(uint32_t)); // original desta maquina (Legacy chama este)
    void* page = reinterpret_cast<void*>(vt & ~static_cast<uintptr_t>(pg - 1));
    if (mprotect(page, static_cast<size_t>(pg) * 2, PROT_READ | PROT_WRITE) != 0) continue;
    reinterpret_cast<uint32_t*>(vt)[A.slot] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(A.fn));
    mprotect(page, static_cast<size_t>(pg) * 2, PROT_READ | PROT_EXEC);
    g_ok[i] = true; algum = true;
    nam_a2_log("starcz5: %s instalado", A.nome);
  }
  if (!algum) return;
  em_fundo([]() {
    thread_calma();
    for (;;)
    {
      usleep(250000);
      for (int i = 0; i < 13; ++i) if (g_ok[i]) *g_alvos[i].legacy = (access(g_alvos[i].flag, F_OK) == 0);
    }
  });
}
} // namespace starcz5x

// Ring Mod -> NAM LITE: Rate = MODELO, Mix = ENTRADA, Tone = SAIDA; sem blend/gate/EQ/low cut
namespace namlitex
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*);
inline uintptr_t get_kTabela() { return veneno::target().ringmodblk.tabela; }
inline uint32_t get_kOrigProcess() { return veneno::target().ringmodblk.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
struct Sh
{
  std::atomic<void*> key{nullptr};
  int64_t uso = 0; // so a thread de audio le e escreve
  alignas(16) uint8_t buf[0x680];
};
Sh g_sh[8];
// vaga sem audio ha mais de 10 s volta a ficar livre (antes a 9a instancia virava Ring Mod ate reiniciar)
inline int64_t agora_s() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec; }
inline void put(uint8_t* b, int off, float v) { std::memcpy(b + off, &v, sizeof v); }
inline float get(const void* o, int off) { float v; std::memcpy(&v, static_cast<const uint8_t*>(o) + off, sizeof v); return v; }
uint8_t* shadow_for(void* t)
{
  const int64_t ag = agora_s();
  for (auto& x : g_sh)
    if (x.key.load(std::memory_order_acquire) == t) { x.uso = ag; return x.buf; }
  for (int volta = 0; volta < 2; ++volta) // primeiro as vazias, depois as paradas
  for (auto& x : g_sh)
  {
    void* e = volta ? x.key.load(std::memory_order_acquire) : nullptr;
    if (volta && ag - x.uso <= 10) continue;
    if (x.key.compare_exchange_strong(e, t))
    {
      x.uso = ag;
      std::memset(x.buf, 0, sizeof x.buf);
      x.buf[0x5d7] = 1; x.buf[0x5e0] = 3; x.buf[0x5e3] = 3; // padrao C do Bit Mode = LITE (POST)
      put(x.buf, 0x54c, 1.f);       // BLEND 100%
      put(x.buf, 0x5b0, 0.f);       // GATE desligado
      put(x.buf, 0x5c8, 0.5f);      // BASS 0 dB
      put(x.buf, 0x59c, 0.5f);      // TREBLE 0 dB
      put(x.buf, 0x5bc, 0.f);       // MID 0 dB
      put(x.buf, 0x560, 800.f);
      put(x.buf, 0x574, kLcQMin);   // LOW CUT desligado
      marca_lite(x.buf);
      return x.buf;
    }
  }
  return nullptr;
}
void process(void* t, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* fl, void* ctx)
{
  uint8_t* b = t ? shadow_for(t) : nullptr;
  if (!b)
  {
    if (g_orig) g_orig(t, p2, in, nch, out, nf, fl, ctx);
    return;
  }
  g_blocks.fetch_add(1, std::memory_order_relaxed);
  const uint8_t* m = static_cast<const uint8_t*>(t);
  b[0x26a] = m[0x26a];
  b[0x26b] = m[0x26b];
  // Rate (200..2000 Hz, o encoder anda 1 Hz por clique): 1 Hz = 1 modelo (200 Hz = modelo 0); preso no ultimo
  const int n = std::max(1, std::min(static_cast<int>(g_nams.size()), 256));
  const float hz = get(t, 0x314);
  const int idx = std::clamp(static_cast<int>(std::lround(hz - 200.f)), 0, n - 1);
  put(b, 0x588, static_cast<float>(idx + 3) / 1000.f);
  // Mix -> ENTRADA e Tone -> SAIDA: 50% = 0 dB, faixa -12..+12 dB
  const float in_db = (std::clamp(get(t, 0x320), 0.f, 1.f) - 0.5f) * 24.f;
  const float out_db = (std::clamp(get(t, 0x334), 0.f, 1.f) - 0.5f) * 24.f;
  put(b, 0x524, std::sqrt(std::pow(10.f, in_db / 20.f) / 0.25118864f));
  put(b, 0x538, std::pow(10.f, out_db / 20.f) / 3.9810717f);
  veneno_process(b, p2, in, nch, out, nf, fl, ctx);
}
__attribute__((constructor)) void install()
{
  if (access("/media/az01-internal/Evil/NAM/nam_lite_off.txt", F_OK) == 0)
  {
    nam_a2_log("namlite: desligado (nam_lite_off.txt), fica o Ring Mod original");
    return;
  }
  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2)
  {
    nam_a2_log("namlite: tabela do Ring Mod diferente do esperado (%x), fica o original", w[8]);
    return;
  }
  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0) return;
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  nam_a2_log("namlite: NAM LITE instalado no Ring Mod");
}
} // namespace namlitex

// ---------------------------------------------------------------------------------------
#include <time.h>
#include "starcz_verb.h"
namespace starczverb
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
inline uintptr_t get_kTabela() { return veneno::target().partyverb.tabela; } // multi-target (partyverb)
inline uint32_t get_kOrigProcess() { return veneno::target().partyverb.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
std::atomic<bool> g_use_orig{false};
std::atomic<void*> g_first{nullptr};
std::atomic<uint32_t> g_us_sum{0}, g_us_max{0}, g_us_n{0};

struct Inst
{
  std::atomic<void*> key{nullptr};
  uint64_t last_use = 0;
  bool inited = false;
  starcz_verb::StarczVerb verb;
};

// 4 slots com reciclagem LRU (~1,7 MB BSS estatico total; cobre Party Verb + Party Verb 2 + trocas de rig)
Inst g_inst[4];
uint64_t g_use_seq = 0;

Inst* inst_for(void* key) noexcept
{
  const uint64_t now = ++g_use_seq;
  for (auto& i : g_inst)
    if (i.key.load(std::memory_order_relaxed) == key)
    {
      i.last_use = now;
      return &i;
    }
  for (auto& i : g_inst)
  {
    void* e = nullptr;
    if (i.key.compare_exchange_strong(e, key))
    {
      if (!i.inited)
      {
        i.verb.init(48000.f);
        i.inited = true;
      }
      else
      {
        i.verb.clear_buffers();
      }
      i.last_use = now;
      return &i;
    }
  }
  Inst* victim = &g_inst[0];
  for (auto& i : g_inst)
    if (i.last_use < victim->last_use)
      victim = &i;
  victim->key.store(key, std::memory_order_relaxed);
  victim->verb.init(48000.f);
  victim->inited = true;
  victim->last_use = now;
  return victim;
}

inline float rdf(const uint8_t* m, int off) noexcept
{
  float v;
  std::memcpy(&v, m + off, 4);
  return std::isfinite(v) ? v : 0.f;
}

inline void read_params(const uint8_t* m, starcz_verb::Controls& C) noexcept
{
  C.bypass = (m[0x26b] != 0);
  C.tails  = (m[0x2be] != 0);
  C.mode   = std::min<int>(m[0x5a4], starcz_verb::kNumModes - 1);
  C.time   = std::clamp(rdf(m, 0x590), 0.f, 1.f);
  C.gain   = std::clamp(rdf(m, 0x5ac), 0.f, 1.f);
  C.width  = std::clamp(rdf(m, 0x5c0), 0.f, 1.f);
  C.mix    = std::clamp(rdf(m, 0x5d4), 0.f, 1.f);

  const float dv = rdf(m, 0x680);
  if (dv > 1.5f)
    C.damp = std::clamp((10500.f - dv) / 9000.f, 0.f, 1.f);
  else
    C.damp = std::clamp(dv, 0.f, 1.f);
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    static const int offs[] = {0x26b, 0x2be, 0x590, 0x5a4, 0x5ac, 0x5c0, 0x5d4, 0x680};
    for (;;)
    {
      usleep(250000);
      const bool dbg = access("/tmp/reverb_debug", F_OK) == 0;
      g_use_orig.store(access("/tmp/reverb_original", F_OK) == 0, std::memory_order_relaxed);
      void* f = g_first.load(std::memory_order_relaxed);
      if (f && dbg)
      {
        if (FILE* o = std::fopen("/tmp/reverb_campos.tmp", "w"))
        {
          const uint8_t* m = reinterpret_cast<const uint8_t*>(f);
          for (int off : offs)
          {
            float v = 0.f;
            std::memcpy(&v, m + off, 4);
            std::fprintf(o, "+0x%x byte=%u float=%g\n", off, m[off], v);
          }
          const auto& V = g_inst[0].verb;
          std::fprintf(o, "mode=%d (%s) time=%.3f damp=%.3f width=%.3f mix=%.3f gain=%.3f tails=%d bypass=%d sleep=%d tail=%.5f\n",
                       V.active_mode(), starcz_verb::kModes[V.active_mode()].name,
                       V.c.time, V.c.damp, V.c.width, V.c.mix, V.c.gain,
                       V.c.tails ? 1 : 0, V.c.bypass ? 1 : 0, V.is_sleeping() ? 1 : 0, V.tail_energy());
          std::fclose(o);
          std::rename("/tmp/reverb_campos.tmp", "/tmp/reverb_campos.txt");
        }
      }
      const uint32_t n = g_us_n.exchange(0, std::memory_order_relaxed);
      const uint32_t sum = g_us_sum.exchange(0, std::memory_order_relaxed);
      const uint32_t mx = g_us_max.exchange(0, std::memory_order_relaxed);
      if (dbg)
      {
        if (FILE* o = std::fopen("/tmp/reverb_cpu.txt", "w"))
        {
          std::fprintf(o, "blocos %u media %.1f us max %u us total %u\n",
                       n, n ? sum / (double)n : 0.0, mx, g_blocks.load(std::memory_order_relaxed));
          std::fclose(o);
        }
      }
    }
  });
}

void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx, uint32_t auxFlag)
{
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  Inst* I = (this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0]) ? inst_for(this_) : nullptr;
  if (!I || g_use_orig.load(std::memory_order_relaxed))
  {
    if (g_orig) g_orig(this_, p2, in, nch, out, nf, flags, ctx, auxFlag);
    return;
  }

  timespec t0, t1;
  clock_gettime(CLOCK_MONOTONIC, &t0);
  void* e = nullptr;
  g_first.compare_exchange_strong(e, this_);
  sem_denormais();

  read_params(m, I->verb.c);

  // REGRA CRITICA MX5: Evil pode passar nch=6, mas apenas canais 0 e 1 possuem ponteiros validos
  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  const float* inL = in[0];
  const float* inR = (n2 >= 2 && in[1]) ? in[1] : in[0];
  float* outL = out[0];
  float* outR = (n2 >= 2 && out[1]) ? out[1] : nullptr;

  I->verb.process(inL, inR, outL, outR, nf);

  g_blocks.fetch_add(1, std::memory_order_relaxed);
  clock_gettime(CLOCK_MONOTONIC, &t1);
  const uint32_t us = static_cast<uint32_t>((t1.tv_sec - t0.tv_sec) * 1000000 + (t1.tv_nsec - t0.tv_nsec) / 1000);
  g_us_sum.fetch_add(us, std::memory_order_relaxed);
  g_us_n.fetch_add(1, std::memory_order_relaxed);
  uint32_t mx = g_us_max.load(std::memory_order_relaxed);
  while (us > mx && !g_us_max.compare_exchange_weak(mx, us)) {}
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0) return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0) return;

  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_reverb_off.txt", ec))
  {
    nam_a2_log("starczverb: desligado (nam_reverb_off.txt), fica o Party Verb original");
    return;
  }

  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("starczverb: tabela do Party Verb diferente do esperado (%x), fica o original", w[8]);
    return;
  }

  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0)
  {
    nam_a2_log("starczverb: mprotect falhou, fica o original");
    return;
  }
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  watcher();
  nam_a2_log("starczverb: Starcz Verb (21 modos) instalado no Party Verb");
}
} // namespace starczverb

// ---------------------------------------------------------------------------------------
#include <time.h>
#include "starcz_delay.h"
#include "delay_legacy_guard.h"
namespace starczdelay
{
using Fn = void (*)(void*, uint32_t, float**, uint32_t, float**, int32_t, uint32_t*, void*, uint32_t);
inline uintptr_t get_kTabela() { return veneno::target().airdelay.tabela; } // multi-target (airdelay)
inline uint32_t get_kOrigProcess() { return veneno::target().airdelay.orig_process; }
Fn g_orig = nullptr;
std::atomic<uint32_t> g_blocks{0};
std::atomic<bool> g_use_orig{false};
std::atomic<void*> g_first{nullptr};
std::atomic<uint32_t> g_us_sum{0}, g_us_max{0}, g_us_n{0};

struct Inst
{
  std::atomic<void*> key{nullptr};
  uint64_t last_use = 0;
  bool inited = false;
  float legacy_mix = 0.0f; // 0.0 = Starcz Delay, 1.0 = AIR Delay Legacy (rampa suave 20 ms!)
  delay_legacy::State leg;
  float tmp_l[1024] = {};
  float tmp_r[1024] = {};
  starcz_delay::Params last_p;
  starcz_delay::StarczDelay dly;
};

Inst g_inst[4];
uint64_t g_use_seq = 0;

Inst* inst_for(void* key) noexcept
{
  const uint64_t now = ++g_use_seq;
  for (auto& i : g_inst)
    if (i.key.load(std::memory_order_relaxed) == key)
    {
      i.last_use = now;
      return &i;
    }
  for (auto& i : g_inst)
  {
    void* e = nullptr;
    if (i.key.compare_exchange_strong(e, key))
    {
      if (!i.inited) { i.dly.init(48000.f); i.inited = true; }
      else { i.dly.reset(); }
      i.legacy_mix = 0.0f;
      i.last_use = now;
      return &i;
    }
  }
  Inst* victim = &g_inst[0];
  for (auto& i : g_inst)
    if (i.last_use < victim->last_use) victim = &i;
  victim->key.store(key, std::memory_order_relaxed);
  victim->dly.init(48000.f);
  victim->inited = true;
  victim->legacy_mix = 0.0f;
  victim->last_use = now;
  return victim;
}

inline float rdf(const uint8_t* m, int off) noexcept
{
  float v;
  std::memcpy(&v, m + off, 4);
  return std::isfinite(v) ? v : 0.f;
}

inline void read_params(const uint8_t* m, starcz_delay::Params& P) noexcept
{
  P.bypass    = (m[0x26b] != 0);
  P.tails     = (m[0x2be] != 0);

  const float ms = rdf(m, 0x3cc);
  P.delay_ms  = (ms > 0.5f) ? std::clamp(ms, 10.f, 2500.f) : 350.f;

  P.feedback  = std::clamp(rdf(m, 0x3d8), 0.f, 1.f);
  P.ratio     = std::clamp(rdf(m, 0x3ec), 0.f, 1.f);

  const float hc = rdf(m, 0x3f8);
  P.hi_cut_hz = (hc >= 100.f) ? std::clamp(hc, 800.f, 18000.f) : 8000.f;

  const float mf = rdf(m, 0x40c);
  P.mode_hz   = (mf >= 50.f) ? std::clamp(mf, 100.f, 10000.f) : 1000.f;

  P.duck      = std::clamp(rdf(m, 0x420), 0.f, 1.f);
  P.width     = std::clamp(rdf(m, 0x434), 0.f, 1.f);

  const float lc = rdf(m, 0x448);
  P.lo_cut_hz = (lc >= 10.f) ? std::clamp(lc, 20.f, 1000.f) : 100.f;

  P.mix       = std::clamp(rdf(m, 0x45c), 0.f, 1.f);
}

void watcher()
{
  em_fundo([]() {
    thread_calma();
    static const int offs[] = {0x26b, 0x2be, 0x3cc, 0x3d8, 0x3ec, 0x3f8, 0x40c, 0x420, 0x434, 0x448, 0x45c};
    for (;;)
    {
      usleep(250000);
      const bool dbg = access("/tmp/delay_debug", F_OK) == 0;
      g_use_orig.store(access("/tmp/delay_original", F_OK) == 0, std::memory_order_relaxed);
      void* f = g_first.load(std::memory_order_relaxed);
      if (f && dbg)
      {
        if (FILE* o = std::fopen("/tmp/delay_campos.tmp", "w"))
        {
          const uint8_t* m = reinterpret_cast<const uint8_t*>(f);
          for (int off : offs)
          {
            float v = 0.f;
            std::memcpy(&v, m + off, 4);
            std::fprintf(o, "+0x%x byte=%u float=%g\n", off, m[off], v);
          }
          const auto& D = g_inst[0].dly;
          const auto& P = g_inst[0].last_p;
          const bool leg = starcz_delay::is_legacy_hz(P.mode_hz);
          std::fprintf(o, "mode=%d (%s) ms=%.1f fb=%.3f ratio=%.3f hicut=%.0f locut=%.0f duck=%.3f width=%.3f mix=%.3f tails=%d bypass=%d sleep=%d\n",
                       leg ? 8 : D.current_mode(), leg ? "AIR Delay Legacy" : starcz_delay::mode_name(D.current_mode()),
                       P.delay_ms, P.feedback, P.ratio, P.hi_cut_hz, P.lo_cut_hz,
                       P.duck, P.width, P.mix, P.tails ? 1 : 0, P.bypass ? 1 : 0,
                       D.is_sleeping() ? 1 : 0);
          std::fclose(o);
          std::rename("/tmp/delay_campos.tmp", "/tmp/delay_campos.txt");
        }
      }
      const uint32_t n = g_us_n.exchange(0, std::memory_order_relaxed);
      const uint32_t sum = g_us_sum.exchange(0, std::memory_order_relaxed);
      const uint32_t mx = g_us_max.exchange(0, std::memory_order_relaxed);
      if (dbg)
      {
        if (FILE* o = std::fopen("/tmp/delay_cpu.txt", "w"))
        {
          std::fprintf(o, "blocos %u media %.1f us max %u us total %u\n",
                       n, n ? sum / (double)n : 0.0, mx, g_blocks.load(std::memory_order_relaxed));
          std::fclose(o);
        }
      }
    }
  });
}

void process(void* this_, uint32_t p2, float** in, uint32_t nch, float** out, int32_t nf, uint32_t* flags, void* ctx, uint32_t auxFlag)
{
  const uint8_t* m = reinterpret_cast<const uint8_t*>(this_);
  Inst* I = (this_ && in && out && nch >= 1 && nf > 0 && nf <= 1024 && in[0] && out[0]) ? inst_for(this_) : nullptr;
  if (!I || g_use_orig.load(std::memory_order_relaxed))
  {
    if (g_orig) g_orig(this_, p2, in, nch, out, nf, flags, ctx, auxFlag);
    return;
  }

  timespec t0, t1;
  clock_gettime(CLOCK_MONOTONIC, &t0);
  void* e = nullptr;
  g_first.compare_exchange_strong(e, this_);
  starcz_delay::flush_denormals_to_zero();

  read_params(m, I->last_p);

  const uint32_t n2 = std::min<uint32_t>(nch, 2u);
  const float* inL = in[0];
  const float* inR = (n2 >= 2 && in[1]) ? in[1] : in[0];
  float* outL = out[0];
  float* outR = (n2 >= 2 && out[1]) ? out[1] : nullptr;

  // Modo AIR Delay Legacy (9200..10000 Hz): chama g_orig com rampa suave de 20 ms!
  const bool want_legacy = starcz_delay::is_legacy_hz(I->last_p.mode_hz) && (g_orig != nullptr);
  const float leg_tgt = want_legacy ? 1.0f : 0.0f;
  // o delay de fabrica so roda pela protecao: eco e cauda sempre terminam (delay_legacy_guard.h)
  const auto legado = [&] { delay_legacy::run(I->leg, this_, nf, [&] { g_orig(this_, p2, in, nch, out, nf, flags, ctx, auxFlag); }); };
  if (want_legacy && I->legacy_mix >= 0.999f)
  {
    legado();
  }
  else if (!want_legacy && I->legacy_mix <= 0.001f)
  {
    I->dly.process(inL, inR, outL, outR, nf, I->last_p);
  }
  else
  {
    // Crossfade suave de 20 ms entre Starcz Delay e AIR Delay Legacy
    I->dly.process(inL, inR, I->tmp_l, outR ? I->tmp_r : nullptr, nf, I->last_p);
    legado();
    const float step = 1.0f / (0.020f * 48000.0f);
    for (int i = 0; i < nf; ++i)
    {
      if (I->legacy_mix < leg_tgt) I->legacy_mix = std::min(leg_tgt, I->legacy_mix + step);
      else if (I->legacy_mix > leg_tgt) I->legacy_mix = std::max(leg_tgt, I->legacy_mix - step);
      const float g = I->legacy_mix;
      outL[i] = I->tmp_l[i] + g * (outL[i] - I->tmp_l[i]);
      if (outR) outR[i] = I->tmp_r[i] + g * (outR[i] - I->tmp_r[i]);
    }
  }

  g_blocks.fetch_add(1, std::memory_order_relaxed);
  clock_gettime(CLOCK_MONOTONIC, &t1);
  const uint32_t us = static_cast<uint32_t>((t1.tv_sec - t0.tv_sec) * 1000000 + (t1.tv_nsec - t0.tv_nsec) / 1000);
  g_us_sum.fetch_add(us, std::memory_order_relaxed);
  g_us_n.fetch_add(1, std::memory_order_relaxed);
  uint32_t mx = g_us_max.load(std::memory_order_relaxed);
  while (us > mx && !g_us_max.compare_exchange_weak(mx, us)) {}
}

__attribute__((constructor)) void install()
{
  char exe[256];
  const ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n <= 0) return;
  exe[n] = 0;
  if (std::strcmp(exe, "/usr/Evil/Evil") != 0) return;

  std::error_code ec;
  if (std::filesystem::exists(pasta_nam() / "nam_delay_off.txt", ec))
  {
    nam_a2_log("starczdelay: desligado (nam_delay_off.txt), fica o AIR Delay original");
    return;
  }

  uint32_t w[16] = {0};
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return;
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(get_kTabela()));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w) || w[8] != get_kOrigProcess() || w[2] != veneno::target().guard_w2 || w[13] != veneno::target().guard_w13)
  {
    nam_a2_log("starczdelay: tabela do AIR Delay diferente do esperado (%x), fica o original", w[8]);
    return;
  }

  const long pg = sysconf(_SC_PAGESIZE);
  void* page = reinterpret_cast<void*>(get_kTabela() & ~static_cast<uintptr_t>(pg - 1));
  if (mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_WRITE) != 0)
  {
    nam_a2_log("starczdelay: mprotect falhou, fica o original");
    return;
  }
  g_orig = reinterpret_cast<Fn>(static_cast<uintptr_t>(w[8]));
  reinterpret_cast<uint32_t*>(get_kTabela())[8] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&process));
  mprotect(page, static_cast<size_t>(pg), PROT_READ | PROT_EXEC);
  watcher();
  nam_a2_log("starczdelay: Starcz Delay v2 (8 modos + AIR Legacy) instalado no AIR Delay");
}
} // namespace starczdelay
