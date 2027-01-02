// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// NAM A2 Pro: tudo o que cerca o modelo neural (biblioteca de arquivos, reserva de modelos prontos, troca sem
// estalo, nucleo proprio, gate, EQ, blend, volume igual). Quem usa quem:
//   thread do audio  -> cuida_do_modelo(): escolhe, pede e instala; nunca monta nem libera memoria
//   fornecedor()     -> unica thread que monta modelos: primeiro os pedidos das instancias, depois a reserva
//   carrega_nams()   -> le a pasta NAM uma vez por partida e publica g_nams
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <string>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <utility>
#include <vector>

#include "NAM/dsp.h"
#include "NAM/get_dsp.h"
#include "NAM/slimmable.h"
#include "mx5_resampler_p1.hpp"

// trava de seguranca da carga (ver guard:: no nucleo proprio): 0 normal, 1 tudo LITE,
// 2 NAM LITE desligado (som direto), 3 todos os NAM desligados (som direto)
std::atomic<int> g_guard_level{0};
std::atomic<uint64_t> g_pool_pro_ms{0}; // ultima vez que um NAM PRO mexeu na reserva

// rampa de bypass comum aos pedais do mod
namespace bypfade
{
constexpr int kLen = 480; // 10 ms a 48 kHz
thread_local bool g_force_on = false;
struct Slot { std::atomic<void*> key{nullptr}; int fade = -1; int64_t last_ms = 0; int flush = 0; };
constexpr int kFlush = 12000; // 250 ms de silencio pelo NAM depois de desligar (limpa a memoria do modelo)
Slot g_slots[48];
inline int64_t agora_ms()
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline Slot* slot_for(void* k)
{
  for (auto& s : g_slots)
    if (s.key.load(std::memory_order_relaxed) == k) return &s;
  for (auto& s : g_slots)
  {
    void* e = nullptr;
    if (s.key.compare_exchange_strong(e, k)) { s.fade = -1; return &s; }
  }
  return nullptr; // cheio: sem rampa (comportamento antigo)
}
// bypass visto pelo pedal: durante a rampa o pedal roda mesmo desligado
inline bool byp(const void* t) { return reinterpret_cast<const uint8_t*>(t)[0x26b] != 0 && !g_force_on; }
template <typename F>
inline void run(void* t, float** in, uint32_t nch, float** out, int32_t nf, F&& inner)
{
  if (!t || !in || !out || nch == 0 || nf <= 0 || nf > 1024 || !in[0] || !out[0]) { inner(); return; }
  Slot* s = slot_for(t);
  if (!s) { inner(); return; }
  const bool off = reinterpret_cast<const uint8_t*>(t)[0x26b] != 0;
  const int target = off ? 0 : kLen;
  const int64_t now = agora_ms();
  if (s->fade < 0 || now - s->last_ms > 100) { s->fade = target; s->flush = 0; } // pedal novo, rig trocado ou parado: sem rampa
  s->last_ms = now;
  if (s->fade == target) { inner(); return; }
  const uint32_t n2 = nch < 2u ? nch : 2u;
  const bool r = n2 > 1 && in[1] && out[1];
  float dry[2][1024];
  std::memcpy(dry[0], in[0], sizeof(float) * nf);
  if (r) std::memcpy(dry[1], in[1], sizeof(float) * nf);
  g_force_on = true;
  inner();
  g_force_on = false;
  const int dir = off ? -1 : 1;
  const bool dois = r && out[1] != out[0];
  int f = s->fade;
  for (int32_t i = 0; i < nf; ++i)
  {
    if (f != target) f += dir;
    const float x = static_cast<float>(f) / kLen, g = x * x * (3.f - 2.f * x);
    out[0][i] = dry[0][i] + g * (out[0][i] - dry[0][i]);
    if (dois) out[1][i] = dry[1][i] + g * (out[1][i] - dry[1][i]);
  }
  s->fade = f;
  if (off && f == 0) s->flush = kFlush; // terminou de desligar: limpar a memoria (so quem chama flush_off usa)
  if (!off) s->flush = 0;
}
// [NAM] depois de desligar, passa silencio pelo modelo (saida descartada): ao religar nao sai o resto da ultima nota
template <typename G>
inline void flush_off(void* t, uint32_t nch, int32_t nf, G&& inner_io)
{
  if (!t || nch == 0 || nf <= 0 || nf > 1024) return;
  Slot* s = nullptr;
  for (auto& x : g_slots)
    if (x.key.load(std::memory_order_relaxed) == t) { s = &x; break; }
  if (!s || s->flush <= 0 || s->fade != 0 || reinterpret_cast<const uint8_t*>(t)[0x26b] == 0) return;
  static thread_local float z[2][1024], o[2][1024];
  std::memset(z[0], 0, sizeof(float) * nf);
  std::memset(z[1], 0, sizeof(float) * nf);
  float* zi[2] = {z[0], z[1]};
  float* zo[2] = {o[0], o[1]};
  g_force_on = true;
  inner_io(zi, zo, nch < 2u ? nch : 2u);
  g_force_on = false;
  s->flush -= nf;
}
// IR (bloco de fabrica + cauda): nao da para rodar o IR desligado; no instante da troca a saida nova
// comeca colada na ultima amostra da anterior e a diferenca some em ~4 ms (tira o degrau = estalo).
struct DSlot { std::atomic<void*> key{nullptr}; int st = -1; float last[2] = {0.f, 0.f}; float off[2] = {0.f, 0.f}; int64_t last_ms = 0; };
DSlot g_dslots[16];
inline void declick(void* t, bool off, float** out, uint32_t nch, int32_t nf)
{
  if (!t || !out || nch == 0 || nf <= 0 || nf > 1024 || !out[0]) return;
  DSlot* d = nullptr;
  for (auto& s : g_dslots)
    if (s.key.load(std::memory_order_relaxed) == t) { d = &s; break; }
  if (!d)
    for (auto& s : g_dslots)
    {
      void* e = nullptr;
      if (s.key.compare_exchange_strong(e, t)) { d = &s; d->st = -1; break; }
    }
  if (!d) return;
  const int64_t now = agora_ms();
  if (now - d->last_ms > 100) { d->st = -1; d->off[0] = d->off[1] = 0.f; }
  d->last_ms = now;
  const int st = off ? 1 : 0;
  const uint32_t n = (nch > 1 && out[1] && out[1] != out[0]) ? 2u : 1u;
  if (d->st >= 0 && st != d->st)
    for (uint32_t c = 0; c < n; ++c) d->off[c] += d->last[c] - out[c][0];
  d->st = st;
  for (uint32_t c = 0; c < n; ++c)
  {
    float o = d->off[c];
    if (o != 0.f)
    {
      for (int32_t i = 0; i < nf; ++i) { out[c][i] += o; o *= 0.995f; }
      if (std::fabs(o) < 1e-6f) o = 0.f;
      d->off[c] = o;
    }
    d->last[c] = out[c][nf - 1];
  }
}
} // namespace bypfade

extern "C" void nam_a2_log(const char* fmt, ...);

namespace
{
constexpr double kTaxa = 48000.0;
constexpr int kBloco = 128;     // maior bloco entregue a um modelo de uma vez
constexpr int kMaxNam = 256;    // 1 clique do botao MODEL = 1 arquivo
constexpr int kMaxInst = 64;

int64_t now_ms()
{
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return int64_t(t.tv_sec) * 1000 + t.tv_nsec / 1000000;
}

// Numeros minusculos (denormais) custam caro no ARM; o ajuste vale so para a thread que chama.
inline void sem_denormais()
{
#if defined(__arm__)
  __builtin_arm_set_fpscr(__builtin_arm_get_fpscr() | 0x01000000u);
#endif
}

// O audio do Evil mora no nucleo 1: o trabalho de fundo usa os outros tres.
bool nucleos_de_fundo(cpu_set_t& c)
{
  CPU_ZERO(&c);
  if (sysconf(_SC_NPROCESSORS_ONLN) < 4) return false;
  for (int n : {0, 2, 3}) CPU_SET(n, &c);
  return true;
}

// A thread criada a partir do audio herda prioridade de tempo real: volta ao normal e fica por ultimo na fila.
inline void thread_calma()
{
  sched_param zero{};
  pthread_setschedparam(pthread_self(), SCHED_OTHER, &zero);
  cpu_set_t c;
  if (nucleos_de_fundo(c)) pthread_setaffinity_np(pthread_self(), sizeof c, &c);
  setpriority(PRIO_PROCESS, static_cast<id_t>(syscall(SYS_gettid)), 19);
}

void prende_no_nucleo(int n)
{
  cpu_set_t c;
  CPU_ZERO(&c);
  CPU_SET(n, &c);
  pthread_setaffinity_np(pthread_self(), sizeof c, &c);
}

// Trabalho de fundo com pthread direto (a libstdc++ vai embutida na .so; std::thread nao convive com a do Evil).
struct Tarefa
{
  virtual ~Tarefa() = default;
  virtual void faz() = 0;
  static void* roda(void* p)
  {
    std::unique_ptr<Tarefa> t(static_cast<Tarefa*>(p));
    try { t->faz(); }
    catch (...) { nam_a2_log("tarefa de fundo terminou com erro"); }
    return nullptr;
  }
};
template <class F>
void em_fundo(F f)
{
  struct Com final : Tarefa
  {
    F f;
    explicit Com(F&& x) : f(std::move(x)) {}
    void faz() override { f(); }
  };
  std::unique_ptr<Tarefa> t(new Com(std::move(f)));
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  cpu_set_t c;
  if (nucleos_de_fundo(c)) pthread_attr_setaffinity_np(&a, sizeof c, &c);
  pthread_t id;
  if (pthread_create(&id, &a, &Tarefa::roda, t.get()) == 0) t.release();
  pthread_attr_destroy(&a);
}

// Pasta dos .nam (NAM_MODEL_DIR so existe para os testes no PC)
std::filesystem::path pasta_nam()
{
  const char* e = std::getenv("NAM_MODEL_DIR");
  return e && *e ? e : "/media/az01-internal/Evil/usb_mnt/NAM";
}
bool tem_na_pasta(const char* nome)
{
  return ::access((pasta_nam() / nome).c_str(), F_OK) == 0;
}

// Ajustes do usuario: <pasta NAM>/nam_config.txt, lido UMA vez junto
// com a varredura dos .nam. Linhas "chave=valor", '#' comenta.
//   quality=switch|auto|full|lite
//       switch (padrao): a chave Hi-Lo do pedal decide -- Low = A2 Lite, High = A2 Full
//       auto: maior nivel que cabe no tempo real (ignora a chave)
//       full / lite: fixo (ignora a chave)
//   margin=0.50              fracao do orcamento aceita no modo auto (0.30-0.95)
// ---------------------------------------------------------------------------
std::atomic<int> g_cfg_quality{0}; // 0 switch (chave Hi-Lo), 1 full, 2 lite, 3 auto
std::atomic<double> g_cfg_margin{-1.0}; // <0: usa 0.5

void load_user_config()
{
  std::ifstream in(pasta_nam() / "nam_config.txt");
  if (!in)
    return;
  std::string line;
  while (std::getline(in, line))
  {
    std::string t;
    for (char c : line)
    {
      if (c == '#')
        break;
      if (!std::isspace(static_cast<unsigned char>(c)))
        t.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    const auto eq = t.find('=');
    if (eq == std::string::npos)
      continue;
    const std::string key = t.substr(0, eq), val = t.substr(eq + 1);
    if (key == "quality")
      g_cfg_quality.store(val == "full" ? 1 : val == "lite" ? 2 : val == "auto" ? 3 : 0);
    else if (key == "margin")
    {
      const double m = std::strtod(val.c_str(), nullptr);
      if (m >= 0.30 && m <= 0.95)
        g_cfg_margin.store(m);
    }
  }
  nam_a2_log("config: quality=%d (0 chave Hi-Lo,1 full,2 lite,3 auto) margin=%.2f", g_cfg_quality.load(),
             g_cfg_margin.load());
}

// Estatisticas do custo real por bloco, medidas na thread de audio (so atomicos la) e
// gravadas a cada 2 s por uma thread propria em /tmp/nam_a2_stats.txt (tmpfs).
std::atomic<uint32_t> g_st_blocks{0}, g_st_sum_us{0}, g_st_max_us{0}, g_st_over{0};
std::atomic<uint32_t> g_st_mono{0}, g_st_stereo{0}, g_st_ch1{0};
std::atomic<uint32_t> g_in_peak_bits{0}, g_st_late{0};
std::atomic<int> g_off_active{0}, g_off_why{0};
std::atomic<int> g_pool_ready_count{0};
std::atomic<int> g_dbg_act{-9}, g_dbg_fade{-9}, g_dbg_idx{-9}, g_dbg_nm{-9}, g_dbg_rd{-9}, g_dbg_mode{1}, g_dbg_mono{1};
std::atomic<bool> g_a2b_on{true};
std::atomic<bool> g_cal_dbu_en{true};      // ON por padrao (desliga via Pagina 4)
std::atomic<float> g_cal_dbu_ref{10.0f}; // medido: MX5 0 dBFS ~= +9.9 dBu
std::atomic<bool> g_p1_on{true};           // resampler sob demanda (A/B: /tmp/nam_p1_off)
std::atomic<bool> g_cal_out_dbu_en{true};  // output_level_dbu ON por padrao (quando loud OFF)
std::atomic<bool> g_dc_on{false};
// LOW CUT no lugar do MID Q; offset/fase do modelo medidos na carga e aplicados ao seco do BLEND
constexpr float kLcQMin = 0.707f, kLcQMax = 10.f; // valor bruto do botao Q (0x574) no minimo e no maximo
std::atomic<int> g_ofs[256]; // 0 = nao medido, -1 = medindo, v > 0: (atraso*2 + invertido) + 1
int canais_ativos();

void start_stats_writer()
{
  em_fundo([]() {
    thread_calma();
    const char* env = std::getenv("NAM_A2_STATS");
    const std::string path = env ? env : "/tmp/nam_a2_stats.txt";
    uint32_t total_over = 0;
    for (;;)
    {
      sleep(2);
      const uint32_t blocks = g_st_blocks.exchange(0), sum = g_st_sum_us.exchange(0), mx = g_st_max_us.exchange(0);
      const uint32_t over = g_st_over.exchange(0), mono = g_st_mono.exchange(0), st = g_st_stereo.exchange(0);
      const uint32_t ch1 = g_st_ch1.exchange(0);
      const uint32_t pkb = g_in_peak_bits.exchange(0), late = g_st_late.exchange(0);
      float pk;
      std::memcpy(&pk, &pkb, 4);
      total_over += over;
      if (FILE* f = fopen(path.c_str(), "w"))
      {
        fprintf(f,
                "blocos_2s=%u media_us=%u max_us=%u acima_do_bloco_2s=%u acima_do_bloco_total=%u carga=%d "
                "mono_colapsado=%u estereo=%u um_canal=%u entrada_pico_dbfs=%.1f atrasados_2s=%u nucleo_proprio=%d motivo=%d ativo=%d fade=%d alvo=%d modelos=%d prontos=%d reserva=%d\n",
                blocks, blocks ? sum / blocks : 0, mx, over, total_over, canais_ativos(), mono, st, ch1,
                pk > 0.f ? 20.f * std::log10(pk) : -200.f, late, g_off_active.load(), g_off_why.load(), g_dbg_act.load(), g_dbg_fade.load(), g_dbg_idx.load(), g_dbg_nm.load(), g_dbg_rd.load(), g_pool_ready_count.load());
        fclose(f);
      }
    }
  });
}
// Cache binario .namb (CBOR + verificacao de tamanho/mtime/FNV-1a)
struct NambHeader
{
  uint32_t magic;
  uint32_t version;
  uint64_t src_size;
  int64_t src_mtime;
  uint32_t cbor_size;
  uint32_t fnv1a;
};
constexpr uint32_t kNambMagic = 0x424D414Eu; // "NAMB"
constexpr uint32_t kNambVersion = 1u;
constexpr uint32_t kNambMaxBytes = 16u * 1024u * 1024u;

inline uint32_t namb_fnv1a(const uint8_t* d, size_t n)
{
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < n; ++i)
  {
    h ^= d[i];
    h *= 16777619u;
  }
  return h;
}

inline bool namb_try_read(const std::string& cache_path, uint64_t src_size, int64_t src_mtime, nlohmann::json& out_j)
{
  FILE* f = std::fopen(cache_path.c_str(), "rb");
  if (!f)
    return false;
  NambHeader hdr{};
  if (std::fread(&hdr, sizeof(hdr), 1, f) != 1
      || hdr.magic != kNambMagic || hdr.version != kNambVersion
      || hdr.src_size != src_size || hdr.src_mtime != src_mtime
      || hdr.cbor_size == 0u || hdr.cbor_size > kNambMaxBytes)
  {
    std::fclose(f);
    return false;
  }
  std::vector<uint8_t> buf(hdr.cbor_size);
  const bool ok_rd = std::fread(buf.data(), 1, hdr.cbor_size, f) == hdr.cbor_size;
  std::fclose(f);
  if (!ok_rd || namb_fnv1a(buf.data(), buf.size()) != hdr.fnv1a)
    return false;
  try
  {
    out_j = nlohmann::json::from_cbor(buf);
    return out_j.is_object();
  }
  catch (...)
  {
    return false;
  }
}

inline void namb_try_write(const std::string& cache_dir, const std::string& cache_path,
                           uint64_t src_size, int64_t src_mtime, const nlohmann::json& j)
{
  try
  {
    ::mkdir(cache_dir.c_str(), 0755);
    std::vector<uint8_t> buf = nlohmann::json::to_cbor(j);
    if (buf.empty() || buf.size() > kNambMaxBytes)
      return;
    NambHeader hdr{};
    hdr.magic = kNambMagic;
    hdr.version = kNambVersion;
    hdr.src_size = src_size;
    hdr.src_mtime = src_mtime;
    hdr.cbor_size = static_cast<uint32_t>(buf.size());
    hdr.fnv1a = namb_fnv1a(buf.data(), buf.size());
    const std::string tmp_path = cache_path + ".tmp";
    FILE* f = std::fopen(tmp_path.c_str(), "wb");
    if (!f)
      return;
    const bool ok = (std::fwrite(&hdr, sizeof(hdr), 1, f) == 1)
                    && (std::fwrite(buf.data(), 1, buf.size(), f) == buf.size());
    std::fclose(f);
    if (ok)
      std::rename(tmp_path.c_str(), cache_path.c_str());
    else
      std::remove(tmp_path.c_str());
  }
  catch (...)
  {
    // Disco somente leitura ou cheio: ignora silenciosamente
  }
}
std::atomic<bool> g_loud_on{false}; // volume igual entre modelos (pagina 4)

// ---------------------------------------------------------------------------------------
// Biblioteca: a ordem alfabetica dos arquivos e a posicao do botao MODEL (os rigs guardam a posicao).
struct ArquivoNam
{
  std::string nome;
  nlohmann::json rede;
  float loud = NAN;        // metadata.loudness (dB); NAN = o .nam nao traz
  float in_dbu = NAN;      // metadata.input_level_dbu
  float out_dbu = NAN;     // metadata.output_level_dbu
  int sample_rate = 48000; // sample_rate do .nam (48000 = bypass custo zero)
  int8_t cab_tag = 0;      // 0=desconhecido, 1=AMP ONLY (sem cab), 2=CAB (cab embutido no .nam)
};
std::vector<ArquivoNam> g_nams;     // so leitura depois de g_nams_ok
std::atomic<bool> g_nams_ok{false};

// Tamanho escolhido por arquivo e nivel; so o fornecedor mexe.
struct Medida { int carga = 0; double tam = 0.0; };
std::vector<std::array<Medida, 3>> g_medidas;

std::string minusculas(std::string s)
{
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  return s;
}

void le_metadados(ArquivoNam& a)
{
  const auto num = [](const nlohmann::json& o, const char* k, float& v) {
    const auto it = o.find(k);
    if (it != o.end() && it->is_number()) v = it->get<float>();
  };
  float sr = 48000.f;
  num(a.rede, "sample_rate", sr);
  if (sr >= 22050.f && sr <= 192000.f) a.sample_rate = static_cast<int>(std::lround(sr));
  const auto md = a.rede.find("metadata");
  if (md == a.rede.end() || !md->is_object()) return;
  num(*md, "loudness", a.loud);
  num(*md, "input_level_dbu", a.in_dbu);
  num(*md, "output_level_dbu", a.out_dbu);
  const auto gt = md->find("gear_type");
  if (gt == md->end() || !gt->is_string()) return;
  const std::string t = minusculas(gt->get<std::string>());
  for (const char* k : {"cab", "ir", "full"})
    if (t.find(k) != std::string::npos) { a.cab_tag = 2; return; }
  for (const char* k : {"amp", "pedal", "amp_pedal", "drive", "distortion"})
    if (t == k) a.cab_tag = 1;
}

std::vector<std::string> lista_nams(const std::string& pasta)
{
  std::vector<std::string> v;
  if (DIR* d = ::opendir(pasta.c_str()))
  {
    while (const dirent64* e = ::readdir64(d))
    {
      std::string n = e->d_name;
      // "._nome.nam" e lixo que o macOS deixa no pendrive
      if (n.size() < 5 || n.compare(0, 2, "._") == 0 || minusculas(n.substr(n.size() - 4)) != ".nam") continue;
      struct stat64 st{};
      if (::stat64((pasta + "/" + n).c_str(), &st) == 0 && S_ISREG(st.st_mode)) v.push_back(std::move(n));
    }
    ::closedir(d);
  }
  std::sort(v.begin(), v.end());
  return v;
}

void carrega_nams()
{
  sem_denormais();
  thread_calma();
  try { load_user_config(); } catch (...) {}
  start_stats_writer();
  const std::string pasta = pasta_nam().string();
  const std::string cache = std::getenv("NAM_MODEL_DIR") ? pasta + "/.namb_cache" : "/media/az01-internal/Evil/namb_cache";
  const bool tem_cache = ::access(cache.c_str(), F_OK) == 0;
  struct Gravar { size_t i; uint64_t tam; int64_t data; };
  std::vector<Gravar> gravar;
  std::vector<ArquivoNam> lidos;
  for (const std::string& nome : lista_nams(pasta))
    try
    {
      ArquivoNam a;
      a.nome = nome;
      const std::string cam = pasta + "/" + nome;
      struct stat64 st{};
      const bool tem_st = ::stat64(cam.c_str(), &st) == 0;
      const uint64_t tam = static_cast<uint64_t>(st.st_size);
      const int64_t data = static_cast<int64_t>(st.st_mtime);
      if (!(tem_st && tem_cache && namb_try_read(cache + "/" + nome + ".namb", tam, data, a.rede)))
      {
        a.rede = nlohmann::json::parse(std::ifstream(cam));
        nam::get_dsp(a.rede); // so entra na lista (e no cache) o que monta de verdade
        if (tem_st) gravar.push_back({lidos.size(), tam, data});
      }
      le_metadados(a);
      lidos.push_back(std::move(a));
    }
    catch (...)
    {
      nam_a2_log("nam: arquivo ignorado (nao abre): %s", nome.c_str());
    }
  g_medidas.resize(lidos.size());
  g_nams = std::move(lidos);
  g_nams_ok.store(true, std::memory_order_release);
  if (gravar.empty()) return;
  sleep(3); // o primeiro modelo do rig vem antes do cache
  for (const Gravar& g : gravar)
  {
    namb_try_write(cache, cache + "/" + g_nams[g.i].nome + ".namb", g.tam, g.data, g_nams[g.i].rede);
    usleep(10000);
  }
}

// ---------------------------------------------------------------------------------------
// Modelo montado e aquecido, pronto para tocar.
struct Pacote
{
  std::unique_ptr<nam::DSP> ch[2]; // o segundo so existe com estereo ligado (nam_estereo_on.txt)
  int idx = -1, nivel = 0;         // nivel: 0 AUTO, 1 FULL, 2 LITE
  int carga = 1;                   // canais de NAM tocando quando o AUTO foi medido
  bool varia = false;              // modelo A2, com mais de um tamanho
  Pacote* seguinte = nullptr;      // pilha do lixo
};

// O audio so empilha; quem apaga e o fornecedor.
std::atomic<Pacote*> g_lixo{nullptr};
void joga_fora(Pacote* p)
{
  if (!p) return;
  p->seguinte = g_lixo.load(std::memory_order_relaxed);
  while (!g_lixo.compare_exchange_weak(p->seguinte, p, std::memory_order_release, std::memory_order_relaxed)) {}
}
void esvazia_lixo()
{
  for (Pacote* p = g_lixo.exchange(nullptr, std::memory_order_acquire); p;)
    delete std::exchange(p, p->seguinte);
}

// Reserva: uma vaga por arquivo e nivel. Quem leva a vaga para OCUPADA e dono dela ate gravar outro estado.
enum Vg : int { VAZIA, PRONTA, OCUPADA, USADA, RUIM };
struct Vaga
{
  std::atomic<int> st{VAZIA};
  Pacote* p = nullptr;
};
Vaga g_reserva[3][kMaxNam];
std::atomic<int> g_foco_nivel{-1}, g_foco_idx{0};
std::atomic<bool> g_reserva_off{false};

inline bool vale(const Pacote& p, int nivel, int carga)
{
  return p.nivel == nivel && (nivel != 0 || !p.varia || p.carga == carga);
}

Pacote* reserva_tira(int idx, int nivel, int carga)
{
  Vaga& v = g_reserva[nivel][idx];
  int e = PRONTA;
  if (!v.st.compare_exchange_strong(e, OCUPADA)) return nullptr;
  if (!vale(*v.p, nivel, carga)) { v.st.store(PRONTA); return nullptr; }
  Pacote* p = std::exchange(v.p, nullptr);
  v.st.store(VAZIA);
  return p;
}

void reserva_guarda(Pacote* p, bool tocou)
{
  if (!p) return;
  int e = VAZIA;
  if (p->ch[1] || g_reserva_off.load(std::memory_order_relaxed)
      || !g_reserva[p->nivel][p->idx].st.compare_exchange_strong(e, OCUPADA))
    return joga_fora(p);
  Vaga& v = g_reserva[p->nivel][p->idx];
  v.p = p;
  v.st.store(tocou ? USADA : PRONTA);
}

// Silencio pelo modelo ate a memoria interna assentar; a pausa deixa o barramento de memoria para o audio.
void aquece(nam::DSP& d, int amostras, int pausa_us)
{
  float zero[kBloco] = {}, sai[kBloco];
  float *i[1] = {zero}, *o[1] = {sai};
  for (int n = 0; n < amostras; n += kBloco)
  {
    d.process(i, o, kBloco);
    if (pausa_us) usleep(static_cast<useconds_t>(pausa_us));
  }
}

// Tempo tipico (mediana de 9) de um bloco de 48 amostras com o modelo no tamanho dado.
double custo_us(nam::DSP& d, nam::SlimmableModel& m, double tam)
{
  constexpr int N = 48;
  m.SetSlimmableSize(tam);
  d.Reset(kTaxa, N);
  float x[N], y[N];
  uint32_t r = 2463534242u;
  for (float& v : x)
  {
    r ^= r << 13; r ^= r >> 17; r ^= r << 5;
    v = static_cast<float>(static_cast<int32_t>(r)) * 1.2e-10f; // ruido de +-0,25
  }
  float *i[1] = {x}, *o[1] = {y};
  std::array<double, 9> t;
  for (double& v : t)
  {
    const auto a = std::chrono::steady_clock::now();
    d.process(i, o, N);
    v = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count();
  }
  std::nth_element(t.begin(), t.begin() + 4, t.end());
  return t[4];
}

// FULL = maior tamanho, LITE = menor; AUTO sobe degrau por degrau enquanto couber no tempo de cada canal.
double tamanho_para(int idx, int nivel, int carga, nam::DSP& d, nam::SlimmableModel& m)
{
  Medida& me = g_medidas[static_cast<size_t>(idx)][static_cast<size_t>(nivel)];
  if (me.carga && (nivel != 0 || me.carga == carga)) return me.tam;
  const int degraus = static_cast<int>(m.GetSlimmableSizeBreakpoints().size()) + 1;
  int fica = nivel == 1 ? degraus - 1 : 0;
  if (nivel == 0)
  {
    const double cfg = g_cfg_margin.load(), limite = 1000.0 / carga * (cfg > 0.0 ? cfg : 0.5); // 48 amostras = 1000 us
    for (int k = 0; k < degraus; ++k)
    {
      const double us = custo_us(d, m, (k + 0.5) / degraus);
      const bool cabe = us < limite;
      nam_a2_log("auto: modelo %d tamanho %d de %d = %.0f us (limite %.0f, %d canais) %s", idx, k + 1, degraus, us, limite,
                 carga, cabe ? "cabe" : "nao cabe");
      if (!cabe) break;
      fica = k;
    }
  }
  me.carga = carga;
  return me.tam = (fica + 0.5) / degraus;
}

Pacote* monta(int idx, int nivel, int carga, bool dois)
{
  std::unique_ptr<Pacote> p(new Pacote);
  p->idx = idx;
  p->nivel = nivel;
  p->carga = carga;
  for (int c = 0; c < (dois ? 2 : 1); ++c)
  {
    auto d = nam::get_dsp(g_nams[static_cast<size_t>(idx)].rede);
    d->Reset(kTaxa, kBloco);
    if (auto* m = dynamic_cast<nam::SlimmableModel*>(d.get()))
    {
      p->varia = true;
      m->SetSlimmableSize(tamanho_para(idx, nivel, carga, *d, *m));
      d->Reset(kTaxa, kBloco); // a medicao encolhe o bloco para 48
    }
    if (!d->HasFastPrewarm()) aquece(*d, 16384, 250);
    p->ch[c] = std::move(d);
  }
  return p.release();
}

// Alinhamento do seco do BLEND com o modelo (ideia da TONE3000, model-latency.md, adaptada ao baixo):
// varredura log 30 -> 300 Hz (250 ms, -20 dBFS) e correlacao normalizada nos atrasos 0..2 ms. O melhor atraso e o
// sinal da correlacao (fase invertida) valem para os graves, onde o BLEND do baixo soma ou cancela.
// Devolve (atraso*2 + invertido) + 1; 1 = sem correcao (modelo fora de 48 kHz ou sem correlacao clara).
int measure_ofs(const nlohmann::json& cfg, int sr, int idx)
{
  try
  {
    if (sr != 48000) return 1;
    std::unique_ptr<nam::DSP> d = nam::get_dsp(cfg);
    d->Reset(kTaxa, 128);
    constexpr int B = 128, N = 12000, L = 96, tot = ((N + L) / B + 2) * B;
    std::vector<float> x(static_cast<size_t>(tot), 0.f), y(static_cast<size_t>(tot), 0.f);
    {
      std::vector<float> z(B, 0.f), o(B, 0.f);
      float* zi[1] = {z.data()}; float* oo[1] = {o.data()};
      for (int k = 0; k < 16384; k += B) d->process(zi, oo, B); // estado de repouso do modelo
    }
    const double fa = 30.0, fb = 300.0, dl = N / 48000.0, K = std::log(fb / fa);
    for (int n = 0; n < N; ++n)
    {
      const double t = n / 48000.0, ph = 2.0 * M_PI * fa * dl / K * (std::exp(t / dl * K) - 1.0);
      const double e = std::min(1.0, std::min(n, N - 1 - n) / 480.0);
      x[static_cast<size_t>(n)] = static_cast<float>(0.1 * e * std::sin(ph));
    }
    for (int k = 0; k < tot; k += B)
    {
      float* xi[1] = {x.data() + k}; float* yo[1] = {y.data() + k};
      d->process(xi, yo, B);
    }
    double xx = 0;
    for (int n = 0; n < N; ++n) xx += double(x[n]) * x[n];
    int lag = 0; double r = 0;
    for (int k = 0; k <= L; ++k)
    {
      double a = 0, b = 0;
      for (int n = 0; n < N; ++n) { a += double(x[n]) * y[n + k]; b += double(y[n + k]) * y[n + k]; }
      const double rk = a / std::sqrt(xx * b + 1e-30);
      if (std::fabs(rk) > std::fabs(r)) { r = rk; lag = k; }
    }
    const bool ok = std::fabs(r) > 0.2;
    nam_a2_log("[ofs] modelo %d: graves alinham em %d amostras (%.3f ms), %s, r = %.2f%s",
               idx, lag, lag / 48.0, r < 0 ? "INVERTIDO" : "fase normal", r, ok ? "" : " -> sem correcao");
    return ok ? (lag * 2 + (r < 0 ? 1 : 0)) + 1 : 1;
  }
  catch (...) { return 1; }
}
long mem_livre_mb()
{
  long kb = -1;
  if (FILE* f = std::fopen("/proc/meminfo", "r"))
  {
    char line[128];
    while (std::fgets(line, sizeof line, f))
      if (std::sscanf(line, "MemAvailable: %ld kB", &kb) == 1)
        break;
    std::fclose(f);
  }
  return kb < 0 ? 100000 : kb / 1024;
}

} // namespace

// ---- NAM A2 Pro: botoes do 8-Bit Crush (objeto BitDist) ----
namespace pro
{
inline float f(void* o, int off) { return *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(o) + off); }
// RESAMPLE = MODEL NAM. 1 clique do botao = 0,001 = 1 modelo; o minimo do Evil e 0,003;
// passou do ultimo arquivo, fica no ultimo. -1 = pasta sem nenhum .nam.
inline int indice(void* o)
{
  if (!g_nams_ok.load(std::memory_order_acquire)) return -1;
  const int n = std::min(static_cast<int>(g_nams.size()), kMaxNam);
  return n > 0 ? std::clamp(static_cast<int>(std::lround(f(o, 0x588) * 1000.f)) - 3, 0, n - 1) : -1;
}
// INPUT (Drive guarda ganho linear 0..+12 dB): 50% = 0 dB, faixa -12..+12 dB  ->  g^2 * 10^(-12/20)
inline float in_gain(void* o) { const float g = f(o, 0x524); return g * g * 0.25118864f; }
// OUTPUT (FX Out guarda ganho linear -24..0 dB): 50% = 0 dB, faixa -12..+12 dB  ->  g * 10^(12/20)
inline float out_gain(void* o) { return f(o, 0x538) * 3.9810717f; }
inline float blend(void* o) { return std::clamp(f(o, 0x54c), 0.f, 1.f); }
inline bool f32_finite(float x)
{
  uint32_t u = 0;
  std::memcpy(&u, &x, sizeof u);
  return (u & 0x7f800000u) != 0x7f800000u;
}
inline float a2b_limit(float x, bool a2b_on)
{
  if (!f32_finite(x)) return 0.f;
  const float lim = a2b_on ? 16.0f : 1.0f;
  return x > lim ? lim : (x < -lim ? -lim : x);
}
// LITE / FULL / AUTO no Bit Mode: o MX5 guarda o padrao de bits do modo (+0x5d8, 24 bytes), nao o indice
inline int mode(void* o)
{
  // bytes do padrao do Bit Mode que o setter escreve (medidos com o desvio ativo):
  // A: +0x5dd=2 +0x5e6=2 | B: +0x5d7=3 +0x5e0=2 +0x5e3=2 +0x5e6=2 | Off/Cust: zeros
  const uint8_t* m = reinterpret_cast<uint8_t*>(o);
  if (m[0x5d7] == 3 && m[0x5e0] == 2 && m[0x5e3] == 2 && m[0x5e6] == 2) return 1; // B = FULL (POST)
  if (m[0x5dd] == 2 && m[0x5e6] == 2 && m[0x5d7] == 0 && m[0x5e0] == 0 && m[0x5e3] == 0) return 1; // A = FULL (POST)
  if (m[0x5dd] == 0 && m[0x5e6] == 2 && m[0x5d7] == 0 && m[0x5e0] == 0 && m[0x5e3] == 0 && m[0x5e9] == 0) return 1; // E = FULL (PRE)
  if (m[0x5d7] == 1 && m[0x5e0] == 3 && m[0x5e3] == 3 && m[0x5da] == 0) return 0; // C = LITE (POST)
  if (m[0x5d7] == 1 && m[0x5da] == 3 && m[0x5e0] == 3 && m[0x5e3] == 3 && m[0x5e9] == 3) return 0; // G = LITE (PRE)
  return 2; // Off (POST) / D (PRE) = AUTO
}
inline bool eq_pre(const void* t)
{
  const auto* m = reinterpret_cast<const uint8_t*>(t);
  if (m[0x5d7] == 0 && m[0x5e0] == 3 && m[0x5e3] == 0 && m[0x5e6] == 0) return true; // D = AUTO + PRE
  if (m[0x5dd] == 0 && m[0x5e6] == 2 && m[0x5d7] == 0 && m[0x5e0] == 0 && m[0x5e3] == 0 && m[0x5e9] == 0) return true; // E = FULL + PRE
  if (m[0x5d7] == 1 && m[0x5da] == 3 && m[0x5e0] == 3 && m[0x5e3] == 3 && m[0x5e9] == 3) return true; // G = LITE + PRE
  return false;
}
struct Biquad
{
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] = {0, 0}, z2[2] = {0, 0};
  inline float run(int ch, float x)
  {
    const float y = b0 * x + z1[ch];
    z1[ch] = b1 * x - a1 * y + z2[ch];
    z2[ch] = b2 * x - a2 * y;
    return y;
  }
  void set(int type, float fc, float q, float db) // 0 low shelf, 1 peak, 2 high shelf, 3 high-pass
  {
    const float fs = 48000.f, A = std::pow(10.f, db / 40.f), w = 2.f * 3.14159265f * std::clamp(fc, 10.f, 20000.f) / fs;
    const float cw = std::cos(w), sw = std::sin(w), al = sw / (2.f * std::max(q, 0.1f));
    float B0, B1, B2, A0, A1, A2;
    if (type == 1) { B0 = 1 + al * A; B1 = -2 * cw; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * cw; A2 = 1 - al / A; }
    else if (type == 3) { B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = (1 + cw) / 2; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; }
    else if (type == 4) { B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = (1 - cw) / 2; A0 = 1 + al; A1 = -2 * cw; A2 = 1 - al; }
    else
    {
      const float sa = 2 * std::sqrt(A) * al, sg = type == 0 ? 1.f : -1.f;
      B0 = A * ((A + 1) - sg * (A - 1) * cw + sa); B1 = sg * 2 * A * ((A - 1) - sg * (A + 1) * cw);
      B2 = A * ((A + 1) - sg * (A - 1) * cw - sa); A0 = (A + 1) + sg * (A - 1) * cw + sa;
      A1 = -sg * 2 * ((A - 1) + sg * (A + 1) * cw); A2 = (A + 1) + sg * (A - 1) * cw - sa;
    }
    b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
  }
};
struct Extra
{
  float last[6] = {-1, -1, -1, -1, -1, -1};
  bool eq_on = false;
  Biquad lo, mid, hi, hp, lp; // hp+lp = crossover Linkwitz-Riley 140 Hz para baixo
  float env = 0.f, gg = 1.f, lg = 1.f; // lg: ganho do volume igual
  int gate_hold = 0; // hold 40 ms para subgrave (Drop F0 = 45.8 ms)
  double dc_x1[2] = {0.0, 0.0}, dc_y1[2] = {0.0, 0.0}; // DC blocker ~5 Hz em double (zero drift em float32)
  float dry[2][512];
  // estados suavizados por amostra/bloco (evita zipper noise em knobs e expressao)
  bool sm_init = false;
  float sm_in = 1.f, sm_out = 1.f, sm_mix = 1.f, sm_eq_wet = 0.f;
  float sm_bass = 0.f, sm_treb = 0.f, sm_mid = 0.f, sm_fq = 500.f, sm_q = 0.7f;
  Biquad lc; float lc_last = -1.f; bool lc_on = false; // LOW CUT
  float dring[2][1024] = {}; int dpos = 0;              // seco atrasado para o BLEND
};
} // namespace pro

// ---------------------------------------------------------------------------------------
// Instancia: um pedal NAM do rig, reconhecido pelo endereco do objeto no Evil.
namespace
{
enum Fase : int { TOCA = 0, SAI = 1, ENTRA = 2 };
struct Inst
{
  std::atomic<void*> dono{nullptr};
  std::atomic<int> em_uso{0};         // blocos em andamento: enquanto > 0 ninguem toma a vaga
  std::atomic<int64_t> visto_ms{0};   // ultimo bloco
  std::atomic<int64_t> ativo_ms{0};   // ultimo bloco fora de bypass
  std::atomic<int> canais{1};         // canais realmente processados (1 se L == R)

  // conversa com o fornecedor
  std::atomic<uint32_t> pedido{0};    // 0 = nada; senao ver faz_pedido()
  std::atomic<Pacote*> caixa{nullptr};
  std::atomic<bool> falhou{false};

  // daqui para baixo, so a thread que processa esta instancia
  bool lite = false;                  // NAM LITE (Ring Mod): sempre LITE
  int chave = 0;                      // Bit Mode: 0 LITE, 1 FULL, 2 AUTO
  int alvo = -1, nivel = -1;          // o que o botao pede agora
  int64_t desde_ms = 0;               // ha quanto tempo pede isso
  int64_t espera_ms = 0;              // depois de uma falha, so tenta de novo a partir daqui
  uint32_t serie = 0;
  int carga_min = 0;                  // AUTO: medida minima aceita (sobe quando a carga real passa da medida)
  int conta_blocos = 0, passou = 0;
  bool dois = false;                  // ja recebeu estereo de verdade
  Pacote *atual = nullptr, *prox = nullptr;
  Fase fase = TOCA;
  float pos = 1.f;                    // rampa de troca: 0 = mudo, 1 = inteiro
  bool do_seco = false;               // o primeiro modelo entra cruzando com o som direto
  mx5_p1::OnDemandResamplerP1 rs[2];
  int rs_taxa[2] = {48000, 48000};
  pro::Extra px;
};
Inst g_inst[kMaxInst];
char g_tomando; // endereco usado como dono enquanto a vaga e limpa

// NAM LITE usa um objeto sombra; a marca fica fora da Inst porque a vaga pode mudar de dono.
std::atomic<void*> g_lites[8];
void marca_lite(void* k)
{
  for (auto& x : g_lites)
  {
    void* e = nullptr;
    if (x.compare_exchange_strong(e, k) || e == k) return;
  }
}
bool e_lite(void* k)
{
  for (auto& x : g_lites)
    if (x.load(std::memory_order_acquire) == k) return true;
  return false;
}

// Canais de NAM que tocaram fora de bypass nos ultimos 40 ms (a troca de rig sai da conta sozinha).
int canais_ativos()
{
  const int64_t corte = now_ms() - 40;
  int n = 0;
  for (auto& s : g_inst)
    if (s.dono.load(std::memory_order_relaxed) && s.ativo_ms.load(std::memory_order_relaxed) > corte)
      n += s.canais.load(std::memory_order_relaxed);
  return n;
}

void zera(Inst& s, void* k)
{
  s.pedido.store(0);
  s.falhou.store(false);
  joga_fora(s.caixa.exchange(nullptr));
  reserva_guarda(std::exchange(s.prox, nullptr), false);
  reserva_guarda(std::exchange(s.atual, nullptr), true);
  s.ativo_ms.store(0);
  s.visto_ms.store(now_ms());
  s.canais.store(1);
  s.lite = e_lite(k);
  s.chave = 0;
  s.alvo = s.nivel = -1;
  s.desde_ms = s.espera_ms = 0;
  s.carga_min = s.conta_blocos = s.passou = 0;
  s.dois = s.do_seco = false;
  s.fase = TOCA;
  s.pos = 1.f;
  s.px = pro::Extra{};
}

bool toma_vaga(Inst& s, void* de, void* k)
{
  if (!s.dono.compare_exchange_strong(de, &g_tomando)) return false;
  if (s.em_uso.load() != 0) { s.dono.store(de); return false; }
  zera(s, k);
  s.dono.store(k);
  return true;
}

// Acha (ou cria) a instancia do pedal e a segura durante o bloco. Sem vaga nova, reaproveita a parada ha mais
// tempo (minimo 10 s): trocar de rig a noite inteira nao esgota a tabela.
class Segura
{
public:
  explicit Segura(void* k)
  {
    for (int volta = 0; volta < 4 && !s_; ++volta)
    {
      for (auto& x : g_inst)
        if (x.dono.load() == k)
        {
          x.em_uso.fetch_add(1);
          if (x.dono.load() == k) { s_ = &x; x.visto_ms.store(now_ms(), std::memory_order_relaxed); return; }
          x.em_uso.fetch_sub(1);
        }
      bool criou = false;
      for (auto& x : g_inst)
        if (!x.dono.load() && toma_vaga(x, nullptr, k)) { criou = true; break; }
      if (criou) continue;
      Inst* velha = nullptr;
      int64_t menor = now_ms() - 10000;
      for (auto& x : g_inst)
        if (x.visto_ms.load(std::memory_order_relaxed) < menor) { menor = x.visto_ms.load(std::memory_order_relaxed); velha = &x; }
      if (!velha) return;
      void* de = velha->dono.load();
      if (de != &g_tomando) toma_vaga(*velha, de, k);
    }
  }
  ~Segura() { if (s_) s_->em_uso.fetch_sub(1); }
  Segura(const Segura&) = delete;
  Segura& operator=(const Segura&) = delete;
  explicit operator bool() const { return s_ != nullptr; }
  Inst& operator*() const { return *s_; }
private:
  Inst* s_ = nullptr;
};

// Nivel que vale agora: trava de seguranca e NAM LITE mandam mais que o nam_config.txt, que manda mais que a chave.
int nivel_pedido(const Inst& s)
{
  if (s.lite || g_guard_level.load(std::memory_order_relaxed) >= 1) return 2;
  switch (g_cfg_quality.load(std::memory_order_relaxed))
  {
    case 1: return 1;
    case 2: return 2;
    case 3: return 0;
    default: return s.chave == 2 ? 0 : s.chave == 1 ? 1 : 2;
  }
}

// ---------------------------------------------------------------------------------------
// Fornecedor
constexpr uint32_t kPedValido = 1u << 31;
void faz_pedido(Inst& s, int carga)
{
  s.serie = (s.serie + 1) & 0x7fff;
  s.pedido.store(kPedValido | s.serie << 16 | uint32_t(std::min(carga, 31)) << 11 | (s.dois ? 1u << 10 : 0u)
                   | uint32_t(s.nivel) << 8 | uint32_t(s.alvo),
                 std::memory_order_release);
}

bool atende_um_pedido()
{
  for (auto& s : g_inst)
  {
    uint32_t w = s.pedido.load(std::memory_order_acquire);
    if (!w) continue;
    Pacote* p = nullptr;
    try { p = monta(w & 255, w >> 8 & 3, w >> 11 & 31, w >> 10 & 1); }
    catch (...) { nam_a2_log("nam: modelo %d nao montou", int(w & 255)); }
    // entrega antes de baixar o pedido: o audio nunca ve "sem pedido e sem modelo"
    if (p) joga_fora(s.caixa.exchange(p, std::memory_order_acq_rel));
    else s.falhou.store(true);
    s.pedido.compare_exchange_strong(w, 0);
    return true;
  }
  return false;
}

// Escolhe a proxima vaga a preencher: nivel em uso primeiro, do botao para fora; depois os outros niveis.
bool procura_vaga(int nivel, int foco, int n, int carga, int& onde_nivel, int& onde_idx)
{
  for (int k = 0; k < 3; ++k)
    for (int passo = 0; passo < 2 * n; ++passo)
    {
      const int i = foco + (passo & 1 ? (passo + 1) / 2 : -passo / 2), nv = (nivel + k) % 3;
      if (i < 0 || i >= n) continue;
      Vaga& v = g_reserva[nv][i];
      int st = v.st.load();
      if (st == PRONTA)
      { // confere a etiqueta como dono da vaga
        if (!v.st.compare_exchange_strong(st, OCUPADA)) continue;
        const bool serve = vale(*v.p, nv, carga);
        v.st.store(PRONTA);
        if (serve) continue;
      }
      else if (st != VAZIA && st != USADA) continue;
      onde_nivel = nv;
      onde_idx = i;
      return true;
    }
  return false;
}

void enche_vaga(int nivel, int idx, int carga)
{
  Vaga& v = g_reserva[nivel][idx];
  int st = v.st.load();
  if (st == OCUPADA || st == RUIM || !v.st.compare_exchange_strong(st, OCUPADA)) return;
  if (v.p && vale(*v.p, nivel, carga))
  { // ja tocou: silencio por mais que a memoria do modelo deixa igual a novo
    nam::DSP& d = *v.p->ch[0];
    if (d.HasFastPrewarm()) d.prewarm();
    else aquece(d, 24064, 0);
    v.st.store(PRONTA);
    return;
  }
  delete std::exchange(v.p, nullptr);
  try { v.p = monta(idx, nivel, carga, false); }
  catch (...) {}
  v.st.store(v.p ? PRONTA : RUIM);
}

void fornecedor()
{
  sem_denormais();
  thread_calma();
  prende_no_nucleo(3);
  while (!g_nams_ok.load(std::memory_order_acquire)) usleep(5000);
  if (tem_na_pasta("nam_reserva_off.txt"))
  {
    g_reserva_off.store(true);
    nam_a2_log("reserva: desligada (nam_reserva_off.txt)");
  }
  const int n = std::min(static_cast<int>(g_nams.size()), kMaxNam);
  int carga = 1, vista = 1;
  int64_t vista_ms = 0;
  enum { ENCHENDO, COMPLETA, SEM_MEMORIA } aviso = ENCHENDO;
  for (;;)
  {
    esvazia_lixo();
    if (atende_um_pedido()) continue;
    const int nivel = g_foco_nivel.load(std::memory_order_relaxed);
    // com o pendrive da MX5 aberto no computador a reserva espera (so os pedidos andam)
    if (g_reserva_off.load() || n == 0 || nivel < 0 || ::access("/sys/kernel/config/usb_gadget/g1/functions/uac2_az01.otg0", F_OK) == 0)
    {
      usleep(20000);
      continue;
    }
    // a carga so vale depois de 3 s estavel (troca de rig)
    const int agora = canais_ativos();
    if (agora > 0 && agora != vista) { vista = agora; vista_ms = now_ms(); }
    if (now_ms() - vista_ms >= 3000) carga = vista;
    int prontas = 0;
    for (int i = 0; i < n; ++i) prontas += g_reserva[nivel][i].st.load(std::memory_order_relaxed) == PRONTA;
    g_pool_ready_count.store(prontas, std::memory_order_relaxed);
    int nv, i;
    if (!procura_vaga(nivel, std::clamp(g_foco_idx.load(std::memory_order_relaxed), 0, n - 1), n, carga, nv, i))
    {
      if (aviso != COMPLETA) nam_a2_log("reserva: completa, %d modelos x 3 niveis (carga %d, livre %ld MB)", n, carga, mem_livre_mb());
      aviso = COMPLETA;
      usleep(20000);
      continue;
    }
    if (mem_livre_mb() < 150)
    {
      if (aviso != SEM_MEMORIA) nam_a2_log("reserva: memoria baixa, parou com %d modelos no nivel em uso", prontas);
      aviso = SEM_MEMORIA;
      usleep(20000);
      continue;
    }
    aviso = ENCHENDO;
    enche_vaga(nv, i, carga);
  }
}

// ---------------------------------------------------------------------------------------
// Lado do audio
inline float suave(float x) { return x * x * (3.f - 2.f * x); }

void instala(Inst& s, bool mudo)
{
  s.do_seco = !s.atual;
  reserva_guarda(s.atual, true);
  s.atual = std::exchange(s.prox, nullptr);
  s.fase = mudo ? TOCA : ENTRA; // em bypass ninguem ouve: troca direto
  s.pos = mudo ? 1.f : 0.f;
}

void cuida_do_modelo(Inst& s, int alvo, bool mudo)
{
  static std::atomic<bool> ligado{false};
  if (!ligado.exchange(true, std::memory_order_relaxed)) { em_fundo(carrega_nams); em_fundo(fornecedor); }
  const int64_t t = now_ms();
  const int nivel = nivel_pedido(s);
  // a reserva segue o NAM PRO; sem NAM PRO tocando ha 1 s, segue o NAM LITE
  if (!s.lite) g_pool_pro_ms.store(static_cast<uint64_t>(t), std::memory_order_relaxed);
  if (!s.lite || t - static_cast<int64_t>(g_pool_pro_ms.load(std::memory_order_relaxed)) > 1000)
  {
    g_foco_nivel.store(nivel, std::memory_order_relaxed);
    if (alvo >= 0) g_foco_idx.store(alvo, std::memory_order_relaxed);
  }
  if (alvo != s.alvo || nivel != s.nivel)
  {
    s.alvo = alvo;
    s.nivel = nivel;
    s.desde_ms = t;
    s.espera_ms = 0;
    s.carga_min = 0;
  }
  const auto serve = [&s](const Pacote* p) {
    return p && p->idx == s.alvo && (!p->varia || p->nivel == s.nivel) && (!s.dois || p->ch[1])
           && (s.nivel != 0 || !p->varia || p->carga >= s.carga_min);
  };
  if (Pacote* p = s.caixa.exchange(nullptr, std::memory_order_acq_rel))
  {
    if (!s.prox) s.prox = p;
    else reserva_guarda(p, false);
  }
  if (s.prox && (!serve(s.prox) || serve(s.atual))) reserva_guarda(std::exchange(s.prox, nullptr), false);
  if (alvo < 0 || serve(s.atual))
  {
    if (s.pedido.load(std::memory_order_relaxed)) s.pedido.store(0);
    if (s.fase == SAI) s.fase = ENTRA; // o botao voltou: sobe de onde estava
    return;
  }
  const int64_t parado = t - s.desde_ms;
  const int carga = std::max(1, canais_ativos());
  s.carga_min = std::min(s.carga_min, carga);
  if (!s.prox && !s.dois && (!s.atual || parado >= 8)) s.prox = reserva_tira(alvo, nivel, carga);
  if (!s.prox)
  {
    if (s.falhou.exchange(false)) s.espera_ms = t + 3000;
    const int64_t paciencia = !s.atual ? 60 : s.dois || g_reserva_off.load(std::memory_order_relaxed) ? 150 : 250;
    if (parado >= paciencia && t >= s.espera_ms && !s.pedido.load(std::memory_order_relaxed)) faz_pedido(s, carga);
    if (s.fase == SAI) s.fase = ENTRA;
    return;
  }
  if (!s.atual || mudo || (s.fase == SAI && s.pos <= 0.f)) instala(s, mudo);
  else s.fase = SAI;
}

// Conversores ja calculados na partida: montar a tabela na thread de audio custaria um bloco inteiro.
using Conversor = mx5_p1::OnDemandResamplerP1;
struct Conversores
{
  static constexpr int kTaxas[5] = {22050, 44100, 88200, 96000, 192000};
  Conversor pronto[5];
  Conversores() { for (int i = 0; i < 5; ++i) pronto[i].configure(48000, kTaxas[i]); }
  void poe(Conversor& r, int sr) const
  {
    for (int i = 0; i < 5; ++i)
      if (kTaxas[i] == sr) { r = pronto[i]; return; }
    r.configure(48000, sr);
  }
};
const Conversores g_conversores;

// Um canal pelo modelo, no lugar. Modelo fora de 48 kHz passa pelo conversor , em qualquer tamanho de bloco.
void roda_modelo(Inst& s, uint32_t c, float* x, int32_t n)
{
  nam::DSP& d = *s.atual->ch[c];
  const int sr = g_p1_on.load(std::memory_order_relaxed) ? g_nams[static_cast<size_t>(s.atual->idx)].sample_rate : 48000;
  if (sr == 48000)
  {
    for (int32_t i = 0; i < n; i += kBloco)
    {
      float* p[1] = {x + i};
      d.process(p, p, std::min(kBloco, n - i));
    }
    return;
  }
  Conversor& r = s.rs[c];
  if (s.rs_taxa[c] != sr) g_conversores.poe(r, s.rs_taxa[c] = sr);
  for (int32_t i = 0; i < n; i += Conversor::kMaxHostBlock)
  {
    const int h = std::min<int32_t>(Conversor::kMaxHostBlock, n - i);
    const int k = r.pushHostToModel(x + i, h);
    float* m = const_cast<float*>(r.modelOut());
    for (int j = 0; j < k; j += kBloco)
    {
      float* p[1] = {m + j};
      const int q = std::min(kBloco, k - j);
      d.process(p, p, q);
      r.pushModelToHost(m + j, q);
    }
    r.pullHost(x + i, h);
  }
}

// Modelo + rampa de troca (10 ms descendo, 15 ms subindo ). x = sinal ja com o ganho de entrada.
void toca(Inst& s, float** x, uint32_t canais, int32_t n)
{
  if (s.fase == TOCA)
  {
    for (uint32_t c = 0; c < canais && c < 2; ++c)
      if (x[c] && s.atual->ch[c]) roda_modelo(s, c, x[c], n);
  }
  else
  {
    float g[512];
    const float passo = s.fase == SAI ? -1.f / 480.f : 1.f / 720.f;
    for (int32_t i = 0; i < n; ++i) g[i] = suave(s.pos = std::clamp(s.pos + passo, 0.f, 1.f));
    const bool entra = s.fase == ENTRA;
    for (uint32_t c = 0; c < canais && c < 2; ++c)
    {
      if (!x[c] || !s.atual->ch[c]) continue;
      if (entra) // o modelo novo so conhece silencio: a entrada tambem sobe devagar
        for (int32_t i = 0; i < n; ++i) x[c][i] *= g[i];
      roda_modelo(s, c, x[c], n);
      for (int32_t i = 0; i < n; ++i) x[c][i] *= g[i];
      if (entra && s.do_seco)
        for (int32_t i = 0; i < n; ++i) x[c][i] += s.px.dry[c][i] * (1.f - g[i]);
    }
    if (entra && s.pos >= 1.f) { s.fase = TOCA; s.do_seco = false; }
  }
  // o segundo canal ainda esta sendo montado: repete o primeiro
  if (canais > 1 && x[0] && x[1] && !s.atual->ch[1]) std::memcpy(x[1], x[0], sizeof(float) * static_cast<size_t>(n));
}
} // namespace

// Tudo o que o som passa dentro do pedal: gate -> ganho -> (EQ PRE) -> modelo -> (EQ POST) -> blend -> low cut -> saida
static void nam_nucleo(Inst& s, void* this_, float** input, uint32_t numChannels, float** output, int32_t numFrames)
{
  const bool mudo = bypfade::byp(this_);
  const int alvo = pro::indice(this_);
  cuida_do_modelo(s, alvo, mudo);
  if (mudo || !s.atual)
  { // desligado, ou primeiro modelo ainda montando: som direto
    for (uint32_t ch = 0; ch < numChannels; ++ch)
      if (input[ch] && output[ch]) std::memmove(output[ch], input[ch], static_cast<size_t>(numFrames) * sizeof(float));
    return;
  }
  const float in_gain = pro::in_gain(this_);
  const float out_gain = pro::out_gain(this_);
  auto& px = s.px;
  g_dbg_act.store(s.atual->idx, std::memory_order_relaxed);
  g_dbg_fade.store(static_cast<int>(s.fase), std::memory_order_relaxed);
  g_dbg_idx.store(alvo, std::memory_order_relaxed);
  g_dbg_nm.store(static_cast<int>(g_nams.size()), std::memory_order_relaxed);
  g_dbg_rd.store(g_nams_ok.load() ? 1 : 0, std::memory_order_relaxed);
  {
    // GATE (THRESH guarda o limiar linear, -60..0 dB; no minimo = desligado)
    // hold 40 ms + envelope 60 ms + histerese -6 dB + ataque 0.5 ms + release ~26 ms
    const float thr0 = pro::f(this_, 0x5b0);
    const bool gate_on = thr0 > 0.0011f;
    const float thr = thr0 * 0.0316228f; // 30 dB abaixo do valor guardado (padrao -30 -> -60 dB)
    for (int32_t i = 0; i < numFrames && i < 512; ++i)
    {
      if (!gate_on)
      {
        px.gate_hold = 0;
        if (px.gg < 0.9999f) px.gg += (1.f - px.gg) * 0.04f;
        else px.gg = 1.f;
      }
      else
      {
        float a = 0.f;
        for (uint32_t ch = 0; ch < numChannels; ++ch)
          if (input[ch]) a = std::max(a, std::fabs(input[ch][i]));
        px.env = a > px.env ? a : px.env * 0.99965f; // ~60 ms estavel para subgrave
        float target;
        if (px.env > thr) { px.gate_hold = 1920; target = 1.f; } // 40 ms hold a 48 kHz
        else if (px.gate_hold > 0) { --px.gate_hold; target = 1.f; }
        else target = px.env < thr * 0.5f ? 0.f : px.gg;
        px.gg += (target - px.gg) * (target > px.gg ? 0.04f : 0.0008f);
        if (px.gg > 0.9999f && target == 1.f) px.gg = 1.f;
      }
      for (uint32_t ch = 0; ch < numChannels && ch < 2; ++ch)
        if (input[ch]) px.dry[ch][i] = input[ch][i] * px.gg;
      for (uint32_t ch = 0; ch < 2; ++ch) px.dring[ch][(px.dpos + i) & 1023] = (ch < numChannels && input[ch]) ? px.dry[ch][i] : 0.f;
    }
    px.dpos = (px.dpos + std::min<int32_t>(numFrames, 512)) & 1023;
  }
  // NAM A2b: headroom flutuante (+-16.0f) + calibracao opt-in de input_level_dbu
  const bool a2b_on = g_a2b_on.load(std::memory_order_relaxed);
  float cal_gain = 1.f;
  if (a2b_on && g_cal_dbu_en.load(std::memory_order_relaxed) && g_nams_ok.load(std::memory_order_acquire))
  {
    const int ai_cal = s.atual->idx;
    if (ai_cal >= 0 && ai_cal < static_cast<int>(g_nams.size()))
    {
      const float md_dbu = g_nams[static_cast<size_t>(ai_cal)].in_dbu;
      if (pro::f32_finite(md_dbu) && md_dbu >= -60.f && md_dbu <= 60.f)
      {
        const float ref_dbu = g_cal_dbu_ref.load(std::memory_order_relaxed);
        cal_gain = std::pow(10.f, std::clamp(ref_dbu - md_dbu, -24.f, 24.f) / 20.f);
      }
    }
  }
  const float in_target = in_gain * cal_gain;
  // smoothing por amostra no INPUT (snap exato em repouso para manter NAM cru)
  if (!px.sm_init)
  {
    px.sm_in = in_target;
    px.sm_out = out_gain * px.lg;
    px.sm_mix = pro::blend(this_);
    px.sm_bass = (pro::f(this_, 0x5c8) - 0.5f) * 24.f;
    px.sm_treb = (pro::f(this_, 0x59c) - 0.5f) * 24.f;
    const float mg0 = pro::f(this_, 0x5bc);
    px.sm_mid = mg0 > 0.f ? ((20.f * std::log10(mg0) + 30.f) / 30.f - 0.5f) * 24.f : 0.f;
    px.sm_fq = pro::f(this_, 0x560);
    px.sm_q = 0.8f /* [mx5-v15] MID Q fixo */;
    px.sm_eq_wet = (std::fabs(px.sm_bass) > 0.05f || std::fabs(px.sm_treb) > 0.05f || std::fabs(px.sm_mid) > 0.05f) ? 1.f : 0.f;
    px.sm_init = true;
  }
  {
    constexpr float kSmCoef = 0.005f; // ~4.2 ms a 48 kHz
    float g_in = px.sm_in;
    const bool in_moving = std::fabs(in_target - g_in) > 1e-6f;
    for (int32_t i = 0; i < numFrames; ++i)
    {
      if (in_moving)
        g_in += (in_target - g_in) * kSmCoef;
      else
        g_in = in_target;
      for (uint32_t ch = 0; ch < numChannels; ++ch)
        if (input[ch] && output[ch])
          output[ch][i] = pro::a2b_limit((ch < 2 && i < 512 ? px.dry[ch][i] : input[ch][i]) * g_in, a2b_on);
    }
    px.sm_in = (std::fabs(in_target - g_in) < 1e-6f) ? in_target : g_in;
  }
  const bool eq_is_pre = pro::eq_pre(this_);
  {
    // Calcula coeficientes do Bass EQ antes do NAM para suportar EQ PRE e EQ POST
    const float bass_t = (pro::f(this_, 0x5c8) - 0.5f) * 24.f, treb_t = (pro::f(this_, 0x59c) - 0.5f) * 24.f;
    const float midg = pro::f(this_, 0x5bc);
    const float mid_t = midg > 0.f ? ((20.f * std::log10(midg) + 30.f) / 30.f - 0.5f) * 24.f : 0.f;
    const float fq_t = pro::f(this_, 0x560), q_t = 0.8f /* [mx5-v15] MID Q fixo */, mix_t = pro::blend(this_);
    auto step_blk = [](float& cur, float tgt) {
      if (std::fabs(tgt - cur) < 1e-4f) cur = tgt;
      else cur += (tgt - cur) * 0.18f;
    };
    step_blk(px.sm_bass, bass_t);
    step_blk(px.sm_treb, treb_t);
    step_blk(px.sm_mid, mid_t);
    step_blk(px.sm_fq, fq_t);
    step_blk(px.sm_q, q_t);
    const float now[6] = {px.sm_bass, px.sm_treb, px.sm_mid, px.sm_fq, px.sm_q, mix_t};
    if (std::memcmp(now, px.last, sizeof now))
    {
      px.lo.set(0, 80.f, 0.707f, px.sm_bass);
      px.hi.set(2, 2800.f, 0.707f, px.sm_treb);
      px.mid.set(1, px.sm_fq, px.sm_q, px.sm_mid);
      px.hp.set(3, 140.f, 0.5f, 0.f);
      px.lp.set(4, 140.f, 0.5f, 0.f);
      px.eq_on = std::fabs(bass_t) > 0.05f || std::fabs(treb_t) > 0.05f || std::fabs(mid_t) > 0.05f;
      std::memcpy(px.last, now, sizeof now);
    }
  }
  if (eq_is_pre)
  {
    const float eq_wet_t = px.eq_on ? 1.f : 0.f;
    const bool run_eq = px.eq_on || px.sm_eq_wet > 1e-4f;
    if (run_eq)
    {
      constexpr float kSmCoef = 0.005f;
      float cur_eq = px.sm_eq_wet;
      for (int32_t i = 0; i < numFrames && i < 512; ++i)
      {
        cur_eq = (std::fabs(eq_wet_t - cur_eq) < 1e-5f) ? eq_wet_t : (cur_eq + (eq_wet_t - cur_eq) * kSmCoef);
        for (uint32_t ch = 0; ch < numChannels && ch < 2; ++ch)
        {
          if (!input[ch] || !output[ch]) continue;
          const float w = output[ch][i];
          const float ew = px.hi.run(ch, px.mid.run(ch, px.lo.run(ch, w)));
          output[ch][i] = pro::a2b_limit(w + (ew - w) * cur_eq, a2b_on);
        }
      }
      px.sm_eq_wet = cur_eq;
    }
    else
      px.sm_eq_wet = eq_wet_t;
  }

  if (numChannels >= 2 && input[1] && output[1]) s.dois = true; // daqui em diante monta os dois canais
  {
    float* x[2] = {input[0] ? output[0] : nullptr, numChannels > 1 && input[1] ? output[1] : nullptr};
    toca(s, x, numChannels, numFrames);
  }
  {
    // DC Blocker ~5 Hz pos-NAM em double (opt-in via /tmp/nam_dc_on; OFF no NAM cru para fidelidade -131 dB)
    if (a2b_on && g_dc_on.load(std::memory_order_relaxed))
    {
      constexpr double kDcR = 0.99935; // fc ~ 5.0 Hz a 48 kHz
      for (uint32_t ch = 0; ch < numChannels && ch < 2; ++ch)
      {
        if (!input[ch] || !output[ch]) continue;
        float* o = output[ch];
        double x1 = px.dc_x1[ch], y1 = px.dc_y1[ch];
        for (int32_t i = 0; i < numFrames; ++i)
        {
          const double x = static_cast<double>(pro::a2b_limit(o[i], true));
          const double y = x - x1 + kDcR * y1;
          x1 = x;
          y1 = y;
          o[i] = static_cast<float>(y);
        }
        px.dc_x1[ch] = pro::f32_finite(static_cast<float>(x1)) ? x1 : 0.0;
        px.dc_y1[ch] = pro::f32_finite(static_cast<float>(y1)) ? y1 : 0.0;
      }
    }
    // offset/fase do modelo ativo para o seco do BLEND (-1 = sem correcao)
    int ofs_lat = -1; float ofs_sgn = 1.f;
    {
      const int ai_o = s.atual->idx;
      const int ov = (ai_o >= 0 && ai_o < 256) ? g_ofs[ai_o].load(std::memory_order_relaxed) : 0;
      if (ov > 0) { ofs_lat = std::min((ov - 1) >> 1, 96); ofs_sgn = ((ov - 1) & 1) ? -1.f : 1.f; }
    }
    // Pos-NAM: aplica EQ somente se !eq_is_pre; BLEND com crossover LR2 140 Hz sempre no final
    const float mix_t = pro::blend(this_);
    const float eq_wet_t = px.eq_on ? 1.f : 0.f;
    const bool run_eq = !eq_is_pre && (px.eq_on || px.sm_eq_wet > 1e-4f);
    const bool run_blend = mix_t < 0.995f || px.sm_mix < 0.995f;
    if (run_eq || run_blend)
    {
      constexpr float kSmCoef = 0.005f;
      float cur_eq = px.sm_eq_wet, cur_mix = px.sm_mix;
      for (int32_t i = 0; i < numFrames && i < 512; ++i)
      {
        cur_eq = (std::fabs(eq_wet_t - cur_eq) < 1e-5f) ? eq_wet_t : (cur_eq + (eq_wet_t - cur_eq) * kSmCoef);
        cur_mix = (std::fabs(mix_t - cur_mix) < 1e-5f) ? mix_t : (cur_mix + (mix_t - cur_mix) * kSmCoef);
        const float xover_amt = 1.f - std::fabs(2.f * cur_mix - 1.f); // pico 1.0 em BLEND 50%, 0.0 em 0% e 100%
        for (uint32_t ch = 0; ch < numChannels && ch < 2; ++ch)
        {
          if (!input[ch] || !output[ch]) continue;
          float w = output[ch][i];
          if (run_eq)
          {
            const float ew = px.hi.run(ch, px.mid.run(ch, px.lo.run(ch, w)));
            w = w + (ew - w) * cur_eq;
          }
          if (run_blend)
          {
            const float d = ofs_lat < 0 ? px.dry[ch][i] : ofs_sgn * px.dring[ch][(px.dpos - std::min<int32_t>(numFrames, 512) + i - ofs_lat) & 1023];
            const float xover = px.hp.run(ch, w) - px.lp.run(ch, d); // LR2 complementar (soma plana em fase)
            const float raw_mix = w * cur_mix + d * (1.f - cur_mix);
            w = raw_mix; (void)xover; (void)xover_amt; // mistura linear (o crossover cancelava o grave)
          }
          output[ch][i] = w;
        }
      }
      if (!eq_is_pre) px.sm_eq_wet = cur_eq;
      px.sm_mix = cur_mix;
    }
    else
    {
      if (!eq_is_pre) px.sm_eq_wet = eq_wet_t;
      px.sm_mix = mix_t;
    }
  }
  {
    // LOW CUT (botao do antigo MID Q): passa-altas 12 dB/oit, 20-120 Hz; no minimo = desligado
    const float nrm = std::clamp((pro::f(this_, 0x574) - kLcQMin) / (kLcQMax - kLcQMin), 0.f, 1.f);
    const float hz = nrm < 0.02f ? 0.f : 20.f * std::pow(6.f, (nrm - 0.02f) / 0.98f);
    if (std::fabs(hz - px.lc_last) > 0.05f)
    {
      if (hz > 0.f) px.lc.set(3, hz, 0.7071f, 0.f);
      if ((hz > 0.f) != px.lc_on) { px.lc.z1[0] = px.lc.z1[1] = px.lc.z2[0] = px.lc.z2[1] = 0.f; }
      px.lc_on = hz > 0.f; px.lc_last = hz;
    }
    if (px.lc_on)
      for (uint32_t ch = 0; ch < numChannels && ch < 2; ++ch)
        if (input[ch] && output[ch])
          for (int32_t i = 0; i < numFrames; ++i) output[ch][i] = px.lc.run(static_cast<int>(ch), output[ch][i]);
  }
  {
    // OUTPUT * Volume Igual suavizados por amostra (snap exato em repouso)
    float lt = 1.f;
    const int ai = s.atual->idx;
    if (g_nams_ok.load(std::memory_order_acquire) && ai >= 0
        && ai < static_cast<int>(g_nams.size()))
    {
      if (g_loud_on.load(std::memory_order_relaxed))
      {
        const float ld = g_nams[static_cast<size_t>(ai)].loud;
        if (pro::f32_finite(ld) && ld >= -100.f && ld <= 0.f)
        {
          const float llim = a2b_on ? 12.f : 24.f;
          lt = std::pow(10.f, std::clamp(-18.f - ld, -llim, llim) / 20.f);
        }
      }
      else if (g_cal_out_dbu_en.load(std::memory_order_relaxed))
      {
        const float odbu = g_nams[static_cast<size_t>(ai)].out_dbu;
        if (pro::f32_finite(odbu) && odbu >= -60.f && odbu <= 60.f)
        {
          const float ref_dbu = g_cal_dbu_ref.load(std::memory_order_relaxed);
          lt = std::pow(10.f, std::clamp(odbu - ref_dbu, -24.f, 24.f) / 20.f);
        }
      }
    }
    px.lg += (lt - px.lg) * 0.25f;
    if (std::fabs(lt - px.lg) < 1e-6f) px.lg = lt;
    const float out_t = out_gain * px.lg;
    constexpr float kSmCoef = 0.005f;
    float g_out = px.sm_out;
    const bool out_moving = std::fabs(out_t - g_out) > 1e-6f;
    for (int32_t i = 0; i < numFrames; ++i)
    {
      if (out_moving)
        g_out += (out_t - g_out) * kSmCoef;
      else
        g_out = out_t;
      for (uint32_t ch = 0; ch < numChannels; ++ch)
        if (input[ch] && output[ch])
          output[ch][i] = pro::a2b_limit(output[ch][i] * g_out, a2b_on);
    }
    px.sm_out = (std::fabs(out_t - g_out) < 1e-6f) ? out_t : g_out;
  }
}
// Um bloco de uma instancia, com a rampa de bypass: L == R (baixo mono) processa uma vez so e copia;
// confere se a carga real passou da medida pelo AUTO; mede o tempo gasto (/tmp/nam_a2_stats.txt).
static void nam_bloco_rampa(Inst& s, void* this_, float** input, uint32_t numChannels, float** output, int32_t numFrames)
{
  bypfade::run(this_, input, numChannels, output, numFrames, [&] { nam_nucleo(s, this_, input, numChannels, output, numFrames); });
  bypfade::flush_off(this_, numChannels, numFrames,
                     [&](float** zi, float** zo, uint32_t n) { nam_nucleo(s, this_, zi, n, zo, numFrames); });
}

static void nam_bloco(void* this_, float** input, uint32_t numChannels, float** output, int32_t numFrames)
{
  if (numFrames <= 0 || !input || !output || numChannels == 0 || !this_) return;
  Segura seg(this_);
  if (!seg)
  { // 64 pedais NAM em uso ao mesmo tempo: este fica direto
    for (uint32_t ch = 0; ch < numChannels; ++ch)
      if (input[ch] && output[ch]) std::memmove(output[ch], input[ch], static_cast<size_t>(numFrames) * sizeof(float));
    return;
  }
  Inst& s = *seg;
  const auto t0 = std::chrono::steady_clock::now();
  const size_t bytes = static_cast<size_t>(numFrames) * sizeof(float);
  static const bool g_allow_stereo = tem_na_pasta("nam_estereo_on.txt");
  const bool exact_same = numChannels >= 2 && input[0] && input[1] && output[0] && output[1] && input[0] != input[1]
                          && output[0] != output[1] && std::memcmp(input[0], input[1], bytes) == 0;
  const bool force_mono = !g_allow_stereo && numChannels >= 2 && input[0] && input[1] && output[0] && output[1]
                          && input[0] != input[1] && output[0] != output[1] && numFrames <= 512;
  const bool collapsed = exact_same || force_mono;
  float mono_buf[512];
  float* mono_in[2] = {mono_buf, mono_buf};
  float** proc_in = input;
  if (force_mono && !exact_same)
  {
    for (int32_t i = 0; i < numFrames; ++i)
      mono_buf[i] = 0.5f * (input[0][i] + input[1][i]);
    proc_in = mono_in;
  }
  s.canais.store(collapsed ? 1 : static_cast<int>(std::min(numChannels, 2u)), std::memory_order_relaxed);
  const bool bypassed = *(reinterpret_cast<uint8_t*>(this_) + 0x26b) != 0;
  if (!bypassed) s.ativo_ms.store(now_ms(), std::memory_order_relaxed);
  s.chave = pro::mode(this_); // 0 LITE, 1 FULL, 2 AUTO (Bit Mode)
  g_dbg_mode.store(s.chave, std::memory_order_relaxed);
  g_dbg_mono.store(numChannels <= 1u ? 1 : 0, std::memory_order_relaxed);

  nam_bloco_rampa(s, this_, proc_in, collapsed ? 1u : numChannels, output, numFrames);
  if (collapsed)
    std::memcpy(output[1], output[0], bytes);

  if (!bypassed)
  {
    // AUTO: duas conferencias seguidas (~0,5 s) com mais canais do que o medido -> pede medida nova
    if (++s.conta_blocos >= 256)
    {
      s.conta_blocos = 0;
      const int agora = canais_ativos();
      const bool acima = s.atual && s.atual->varia && s.nivel == 0 && s.fase == TOCA && agora > s.atual->carga;
      s.passou = acima ? s.passou + 1 : 0;
      if (s.passou >= 2) { s.passou = 0; s.carga_min = agora; }
    }
    const uint32_t us = static_cast<uint32_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count());
    g_st_blocks.fetch_add(1, std::memory_order_relaxed);
    g_st_sum_us.fetch_add(us, std::memory_order_relaxed);
    uint32_t mx = g_st_max_us.load(std::memory_order_relaxed);
    while (us > mx && !g_st_max_us.compare_exchange_weak(mx, us, std::memory_order_relaxed))
    {
    }
    if (us > 1000u * static_cast<uint32_t>(numFrames) / 48u)
      g_st_over.fetch_add(1, std::memory_order_relaxed);
    (collapsed ? g_st_mono : numChannels >= 2 ? g_st_stereo : g_st_ch1).fetch_add(1, std::memory_order_relaxed);
  }
}
// NAM num nucleo proprio (2 ou 3). A thread de audio do Evil (nucleo 1) entrega o bloco n e
// devolve o resultado do bloco n-1: +1 bloco de atraso, e o nucleo 1 fica livre para os outros efeitos.
// Desliga com o arquivo nam_nucleos_off.txt na pasta NAM (volta ao processamento no proprio nucleo 1).
namespace
{
constexpr int kOffMaxF = 512;
struct Offload
{
  void* key = nullptr;
  bool ok = false;
  uint32_t nch = 0;
  int32_t nf = 0;
  uint64_t last_ms = 0;
  float in[2][kOffMaxF];
  float out[2][kOffMaxF];
  float tail[2] = {0.f, 0.f}; // ultima amostra entregue
  int core = 2;               // nucleo da thread (2 ou 3)
  pthread_t th{};             // para mudar de nucleo ao reaproveitar
  bool fadein = false;        // o bloco anterior foi encoberto
  sem_t go;
  std::atomic<uint32_t> req{0}, done{0};
};
Offload g_off[kMaxInst];
std::atomic<int> g_off_next{0};

int offload_enabled()
{
  static const int v = []() {
    if (const char* e = std::getenv("NAM_OFFLOAD"))
      return std::atoi(e);
    if (sysconf(_SC_NPROCESSORS_ONLN) < 4)
      return 0;
    return tem_na_pasta("nam_nucleos_off.txt") ? 0 : 1;
  }();
  return v;
}

// trava de seguranca: a ocupacao dos nucleos 2/3 pelos NAM e medida em janelas de 250 ms.
// Acima de 80% por 2 janelas seguidas sobe um nivel (1 tudo LITE, 2 NAM LITE direto, 3 tudo direto);
// abaixo de 45% por 10 s desce um nivel. Evita o "RT throttling" do Linux, que mata o audio do Evil.
namespace guard
{
std::atomic<uint32_t> busy[2];
std::atomic<int64_t> win{0};
std::atomic<int> hot{0}, cold{0}; // so quem fecha a janela (CAS em win) mexe
void account(int core, uint32_t us)
{
  busy[core == 3 ? 1 : 0].fetch_add(us, std::memory_order_relaxed);
  const int64_t now = static_cast<int64_t>(now_ms());
  int64_t w0 = win.load(std::memory_order_relaxed);
  if (w0 == 0) { win.compare_exchange_strong(w0, now); return; }
  if (now - w0 < 250 || !win.compare_exchange_strong(w0, now)) return;
  const double span = static_cast<double>(now - w0) * 1000.0;
  const double f = std::max(busy[0].exchange(0), busy[1].exchange(0)) / span;
  int lv = g_guard_level.load(std::memory_order_relaxed);
  if (f > 0.80) { cold = 0; if (++hot >= 2 && lv < 3) { hot = 0; g_guard_level.store(++lv); nam_a2_log("trava: nucleo %.0f%% ocupado -> nivel %d", f * 100.0, lv); } }
  else if (f < 0.45) { hot = 0; if (lv > 0 && ++cold >= 40) { cold = 0; g_guard_level.store(--lv); nam_a2_log("trava: carga normal (%.0f%%) -> nivel %d", f * 100.0, lv); } }
  else { hot = 0; cold = 0; }
}
bool direct(void* key)
{
  const int lv = g_guard_level.load(std::memory_order_relaxed);
  return lv >= 3 || (lv >= 2 && e_lite(key));
}
} // namespace guard

void* off_worker(void* arg)
{
  auto* o = static_cast<Offload*>(arg);
  sem_denormais();
  for (;;)
  {
    while (sem_wait(&o->go) != 0)
    {
    }
    float* ip[2] = {o->in[0], o->in[1]};
    float* op[2] = {o->out[0], o->out[1]};
    const auto g0 = std::chrono::steady_clock::now();
    if (guard::direct(o->key)) // trava: som direto em vez de travar o audio
      for (uint32_t ch = 0; ch < o->nch && ch < 2; ++ch)
        std::memcpy(op[ch], ip[ch], static_cast<size_t>(o->nf) * sizeof(float));
    else
      nam_bloco(o->key, ip, o->nch, op, o->nf);
    guard::account(o->core, static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - g0).count()));
    o->done.store(o->req.load(std::memory_order_acquire), std::memory_order_release);
  }
  return nullptr;
}

// nucleo pelo peso: NAM PRO (pode ser FULL) pesa 6, NAM LITE pesa 1; escolhe o nucleo mais leve,
// assim dois PRO nunca dividem o mesmo nucleo por acaso da ordem dos pedais no rig
int pick_core(void* key)
{
  int wsum[2] = {0, 0};
  const uint64_t now = now_ms();
  for (auto& x : g_off)
    if (x.ok && x.key && x.key != key && x.last_ms && now - x.last_ms < 1000)
      wsum[x.core == 3 ? 1 : 0] += e_lite(x.key) ? 1 : 6;
  return wsum[1] < wsum[0] ? 3 : 2;
}
void move_core(Offload& o, int core)
{
  if (o.core == core) return;
  cpu_set_t cs;
  CPU_ZERO(&cs);
  CPU_SET(core, &cs);
  if (pthread_setaffinity_np(o.th, sizeof(cs), &cs) == 0) o.core = core;
}
Offload* off_for(void* key)
{
  for (auto& o : g_off)
    if (o.key == key)
      return o.ok ? &o : nullptr;
  // troca de rig cria instancia nova: reaproveita a thread de uma instancia parada ha mais de 1 s
  const uint64_t now = now_ms();
  for (auto& o : g_off)
    if (o.ok && o.key && o.last_ms && now - o.last_ms > 1000
        && o.req.load(std::memory_order_relaxed) == o.done.load(std::memory_order_acquire))
    {
      o.key = key;
      o.last_ms = 0;
      move_core(o, pick_core(key));
      nam_a2_log("nucleo proprio: instancia %p reaproveita a thread, nucleo %d", key, o.core);
      return &o;
    }
  for (auto& o : g_off)
  {
    if (o.key)
      continue;
    o.key = key;
    sem_init(&o.go, 0, 0);
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&a, SCHED_FIFO);
    sched_param sp{};
    sp.sched_priority = 45; // acima dos ajudantes do Evil (40), abaixo do audio (49)
    pthread_attr_setschedparam(&a, &sp);
    cpu_set_t cs;
    CPU_ZERO(&cs);
    o.core = pick_core(key); // pelo peso (antes alternava)
    g_off_next.fetch_add(1);
    CPU_SET(o.core, &cs);
    pthread_attr_setaffinity_np(&a, sizeof(cs), &cs);
    pthread_t t;
    o.ok = pthread_create(&t, &a, off_worker, &o) == 0;
    o.th = t;
    pthread_attr_destroy(&a);
    if (o.ok)
    {
      pthread_detach(t);
      g_off_active.fetch_add(1);
    }
    else
      o.key = reinterpret_cast<void*>(1); // slot inutilizavel, nao tenta de novo
    nam_a2_log("nucleo proprio: instancia %p %s nucleo %d", key, o.ok ? "ok" : "FALHOU (fica no nucleo do audio)", o.core);
    return o.ok ? &o : nullptr;
  }
  return nullptr;
}
} // namespace
// Entrada chamada pelo Evil no lugar do 8-Bit Crush (e pelo NAM LITE com o objeto sombra). O Evil passa ate 6 canais,
// mas so os dois primeiros tem ponteiro garantido.
extern "C" void veneno_process(void* this_, uint32_t, float** input, uint32_t numChannels, float** output, int32_t numFrames,
                               uint32_t*, void*)
{
  sem_denormais();
  numChannels = std::min(numChannels, 2u);
  if (numFrames > kOffMaxF)
  { // nunca visto na MX5 (blocos de ate 128); fatia para caber nos buffers
    if (!input || !output) return;
    for (int32_t i = 0; i < numFrames; i += kOffMaxF)
    {
      float *a[2] = {}, *b[2] = {};
      for (uint32_t c = 0; c < numChannels; ++c) { a[c] = input[c] ? input[c] + i : nullptr; b[c] = output[c] ? output[c] + i : nullptr; }
      veneno_process(this_, 0, a, numChannels, b, std::min<int32_t>(kOffMaxF, numFrames - i), nullptr, nullptr);
    }
    return;
  }
  if (numFrames > 0 && input && input[0])
  {
    float pk = 0.f;
    for (int32_t i = 0; i < numFrames; ++i)
      pk = std::max(pk, std::fabs(input[0][i]));
    uint32_t b;
    std::memcpy(&b, &pk, 4);
    uint32_t cur = g_in_peak_bits.load(std::memory_order_relaxed);
    while (b > cur && !g_in_peak_bits.compare_exchange_weak(cur, b, std::memory_order_relaxed))
    {
    }
  }
  bool can = offload_enabled() && this_ && input && output && numChannels >= 1 && numFrames > 0
             && numFrames <= kOffMaxF;
  for (uint32_t ch = 0; can && ch < numChannels; ++ch)
    can = input[ch] && output[ch];
  g_off_why.store(!offload_enabled() ? 1 : !can ? 10 + static_cast<int>(numChannels) * 1000 + (numFrames > kOffMaxF ? 100 : 0) : 0,
                  std::memory_order_relaxed);
  Offload* o = can ? off_for(this_) : nullptr;
  if (can && !o)
    g_off_why.store(2, std::memory_order_relaxed);
  if (!o)
  {
    nam_bloco(this_, input, numChannels, output, numFrames);
    return;
  }
  // espera o nucleo proprio terminar o bloco anterior (normalmente ja terminou)
  if (o->req.load(std::memory_order_relaxed) != o->done.load(std::memory_order_acquire))
  {
    const auto t0 = std::chrono::steady_clock::now();
    while (o->req.load(std::memory_order_relaxed) != o->done.load(std::memory_order_acquire)
           && std::chrono::steady_clock::now() - t0 < std::chrono::microseconds(600))
    {
    }
    if (o->req.load(std::memory_order_relaxed) != o->done.load(std::memory_order_acquire))
    {
      g_st_late.fetch_add(1, std::memory_order_relaxed);
      for (uint32_t ch = 0; ch < numChannels; ++ch) // desce suave em vez de cortar seco
      {
        const float t0 = ch < 2 ? o->tail[ch] : 0.f;
        for (int32_t i = 0; i < numFrames; ++i)
          output[ch][i] = t0 * 0.5f * (1.f + std::cos(3.14159265f * static_cast<float>(i + 1) / static_cast<float>(numFrames)));
      }
      o->tail[0] = o->tail[1] = 0.f;
      o->fadein = true;
      return;
    }
  }
  const uint64_t now = now_ms();
  const bool fresh = o->last_ms == 0 || now - o->last_ms > 50 || o->nch != numChannels || o->nf != numFrames;
  o->last_ms = now;
  const size_t bytes = static_cast<size_t>(numFrames) * sizeof(float);
  float res[2][kOffMaxF];
  for (uint32_t ch = 0; ch < numChannels; ++ch)
  {
    if (fresh)
      std::memset(res[ch], 0, bytes);
    else
      std::memcpy(res[ch], o->out[ch], bytes);
    std::memcpy(o->in[ch], input[ch], bytes);
  }
  o->nch = numChannels;
  o->nf = numFrames;
  o->req.fetch_add(1, std::memory_order_release);
  sem_post(&o->go);
  for (uint32_t ch = 0; ch < numChannels; ++ch)
  {
    if (o->fadein) // volta suave depois de um bloco encoberto
      for (int32_t i = 0; i < numFrames; ++i)
      {
        const float x = static_cast<float>(i + 1) / static_cast<float>(numFrames);
        res[ch][i] *= x * x * (3.f - 2.f * x);
      }
    std::memcpy(output[ch], res[ch], bytes);
    o->tail[ch] = res[ch][numFrames - 1];
  }
  o->fadein = false;
}

// ---------------------------------------------------------------------------------------
// Liga o NAM no 8-Bit Crush trocando a entrada de processo na tabela da classe (mesmo metodo dos outros pedais).
namespace namprox
{
__attribute__((constructor)) void instala_nam()
{
  const auto& bd = veneno::target().bitdist;
  const int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return;
  uint32_t w[16] = {};
  const ssize_t r = pread(fd, w, sizeof w, static_cast<off_t>(bd.tabela));
  close(fd);
  if (r != static_cast<ssize_t>(sizeof w)) return; // nao e o Evil (testes no PC)
  // aceita a tabela de fabrica e a dos Evil antigos, que ja saiam com um desvio gravado
  const uint32_t em = w[bd.slot];
  if (w[2] != veneno::target().guard_w2 || (em != bd.orig_process && em != veneno::target().trampoline_va))
  {
    nam_a2_log("nam: tabela do 8-Bit Crush diferente do esperado (%x), fica o original", em);
    return;
  }
  const uintptr_t onde = bd.tabela + bd.slot * sizeof(uint32_t);
  const uintptr_t pg = static_cast<uintptr_t>(sysconf(_SC_PAGESIZE));
  if (mprotect(reinterpret_cast<void*>(onde & ~(pg - 1)), pg, PROT_READ | PROT_WRITE) != 0) return;
  *reinterpret_cast<volatile uint32_t*>(onde) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&veneno_process));
  nam_a2_log("nam: NAM A2 Pro instalado no 8-Bit Crush");
}
} // namespace namprox
