// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
// Enderecos por aparelho (Evil 2.7).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

namespace veneno {

struct TabelaTarget {
  uintptr_t tabela;
  uint32_t orig_process;
  uint32_t slot;
};

struct TargetInfo {
  const char* key;
  const char* compatible;
  const char* short_name;
  int screen_w;
  int screen_h;
  int has_encoders;
  uint32_t guard_w2;
  uint32_t guard_w13;
  uintptr_t trampoline_va;
  uintptr_t slot_va;

  TabelaTarget bitdist;
  TabelaTarget panner;
  TabelaTarget intelharmony;
  TabelaTarget irloader;
  TabelaTarget bdist7000;
  TabelaTarget pitchdelay;
  TabelaTarget trifuzz;
  TabelaTarget anxiety;
  TabelaTarget ringmodblk;
  TabelaTarget partyverb;   // Starcz Verb
  TabelaTarget airdelay;    // Starcz Delay
  TabelaTarget greenjrc;    // Green JRC-OD

  uintptr_t drop_wrapper_vt;
  uintptr_t drop_nameobj_vt;

  uintptr_t got_snd_pcm_open;
  uintptr_t got_snd_pcm_close;
  uintptr_t got_snd_pcm_start_th;
  uintptr_t got_snd_pcm_writei;
  uintptr_t got_snd_pcm_forward;
};

inline constexpr TargetInfo kTargets[3] = {
  {
    "mx5", "inmusic,hg04", "MX5",
    800, 480, 0,
    0x6e218u, 0x44073cu,
    0x3046cf4u, 0x31c3804u,
    {0x17ee3e4u, 0x30a010u, 8},
    {0x17e07f4u, 0x2c2c28u, 8},
    {0x17e56fcu, 0x2d2cc0u, 8},
    {0x15e852cu, 0x16d440u, 7},
    {0x17edcd8u, 0x303fe8u, 8},
    {0x17df854u, 0x2b8ec8u, 8},
    {0x17edc5cu, 0x306240u, 8},
    {0x17ee460u, 0x302ed0u, 8},
    {0x17e5480u, 0x2d0b38u, 8},
    {0x17ddef4u, 0x2adf48u, 8},
    {0x17e9618u, 0x2e4cc8u, 8},
    {0x17edb64u, 0x3080c8u, 8},
    // drop helpers
    0x17da344u, 0x17e0164u,
    // libasound .got.plt (usbfix)
    0x31926acu, 0x3192640u,
    0x31926f4u,
    0x3192654u, 0x3192674u
  },
  {
    "gigboard", "inmusic,hg02", "Gigboard",
    1280, 800, 0,
    0x6e34cu, 0x44a47cu,
    0x2ff5cf4u, 0x3172804u,
    {0x17f33dcu, 0x309980u, 8},
    {0x17e5b48u, 0x2c2588u, 8},
    {0x17e7aecu, 0x2d2620u, 8},
    {0x15ed41cu, 0x16d2b8u, 7},
    {0x17f2f00u, 0x303958u, 8},
    {0x17e4a90u, 0x2b8968u, 8},
    {0x17f2e84u, 0x305bb0u, 8},
    {0x17f2234u, 0x302840u, 8},
    {0x17e7970u, 0x2d0498u, 8},
    {0x17e337cu, 0x2adfd8u, 8},
    {0x17ee970u, 0x2e4638u, 8},
    {0x17f2d8cu, 0x307a38u, 8},
    // drop helpers
    0x17df244u, 0x17e5288u,
    // libasound .got.plt (usbfix)
    0x31416acu, 0x3141640u,
    0x31416f4u,
    0x3141654u, 0x3141674u
  },
  {
    "pedalboard", "inmusic,mg01", "Pedalboard",
    1280, 800, 1,
    0x7ad18u, 0x47b7c8u,
    0x3292cf4u, 0x3418484u,
    {0x1839fe0u, 0x32d220u, 8},
    {0x182c47cu, 0x2e6688u, 8},
    {0x1831588u, 0x2f5f30u, 8},
    {0x16341b8u, 0x1907e8u, 7},
    {0x1837afcu, 0x3271f8u, 8},
    {0x182b3c4u, 0x2dc698u, 8},
    {0x1839b04u, 0x329450u, 8},
    {0x1839044u, 0x3260e0u, 8},
    {0x182e250u, 0x2f4268u, 8},
    {0x18299f8u, 0x2d4e98u, 8},
    {0x18356f8u, 0x308690u, 8},
    {0x1839a0cu, 0x32b2d8u, 8},
    // drop helpers
    0x1825e48u, 0x182bcd4u,
    // libasound .got.plt (usbfix)
    0x33de6b0u, 0x33de644u,
    0x33de6f8u,
    0x33de658u, 0x33de678u
  }
};

inline bool match_tabela_mem(int mem_fd, const TargetInfo& t) {
  if (mem_fd < 0) return false;
  uint32_t w[16] = {};
  const ssize_t r = pread(mem_fd, w, sizeof(w), static_cast<off_t>(t.panner.tabela));
  return r == static_cast<ssize_t>(sizeof(w)) &&
         w[2] == t.guard_w2 &&
         w[13] == t.guard_w13 &&
         w[t.panner.slot] == t.panner.orig_process;
}

inline const TargetInfo& detect_target_once() {
  // 1. Override explicito por variavel de ambiente (util em testes QEMU/harness)
  if (const char* env = std::getenv("VENENO_TARGET")) {
    for (const auto& t : kTargets) {
      if (std::strcmp(env, t.key) == 0 || std::strcmp(env, t.compatible) == 0)
        return t;
    }
  }
  // 2. Deteccao pelo Device Tree do Linux (/proc/device-tree/compatible)
  int dt = open("/proc/device-tree/compatible", O_RDONLY);
  if (dt >= 0) {
    char buf[256] = {};
    ssize_t n = read(dt, buf, sizeof(buf) - 1);
    close(dt);
    if (n > 0) {
      for (ssize_t i = 0; i < n; ++i)
        if (buf[i] == '\0') buf[i] = ' ';
      for (const auto& t : kTargets) {
        if (std::strstr(buf, t.compatible) != nullptr)
          return t;
      }
    }
  }
  int mfd = open("/proc/self/mem", O_RDONLY);
  if (mfd >= 0) {
    for (const auto& t : kTargets) {
      if (match_tabela_mem(mfd, t)) {
        close(mfd);
        return t;
      }
    }
    close(mfd);
  }
  // Padrao seguro: MX5 (mesmos guardas w[2]/w[13] impedem mprotect errado se outro modelo)
  return kTargets[0];
}

inline const TargetInfo& target() {
  static const TargetInfo& cached = detect_target_once();
  return cached;
}

inline bool is_addr_mapped_rw(uintptr_t addr) {
  int fd = open("/proc/self/mem", O_RDONLY);
  if (fd < 0) return false;
  uint32_t tmp = 0;
  ssize_t r = pread(fd, &tmp, sizeof(tmp), static_cast<off_t>(addr));
  close(fd);
  return r == static_cast<ssize_t>(sizeof(tmp)) && tmp != 0;
}

} // namespace veneno
