// MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
//
// Protecao do modo AIR LEGACY (v13.8). No delay de fabrica o campo que a tela da VENENO chama de DUCK e a ressonancia
// do filtro do eco: o pico do filtro vale 1 + 3*r^2. Se pico x feedback passa de 1, o eco cresce ate o limitador e nunca
// morre, mesmo com o pedal desligado e TAILS ligado (cliques em ping-pong a 0 dBFS no MM 1, 28/12/2026).
//  1) a ressonancia entregue ao delay de fabrica e limitada para o ganho do laco ficar <= kMaxLoop;
//  2) com o pedal desligado, o feedback cai a zero entre 10 s e 11 s: a cauda sempre termina.
// Os campos sao trocados so durante a chamada e devolvidos por compare-exchange (ajuste novo do usuario nunca se perde).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace delay_legacy
{
constexpr float kMaxLoop = 0.90f;
constexpr int kOffFeedback = 0x3d8, kOffReso = 0x420, kOffBypass = 0x26b;
constexpr uint32_t kHold = 48000u * 10u, kFade = 48000u;

struct State { uint32_t off = 0; };

inline float bits_f(uint32_t u) noexcept { float v; std::memcpy(&v, &u, 4); return v; }
inline uint32_t f_bits(float v) noexcept { uint32_t u; std::memcpy(&u, &v, 4); return u; }
inline bool finite_u(uint32_t u) noexcept { return (u & 0x7f800000u) != 0x7f800000u; }

inline float reso_max(float fb) noexcept
{
  if (fb * 4.0f <= kMaxLoop) return 1.0f;
  const float q = kMaxLoop / fb;
  return q <= 1.0f ? 0.0f : std::min(1.0f, std::sqrt((q - 1.0f) * (1.0f / 3.0f)));
}

struct Swap
{
  uint32_t* p; uint32_t old_, tmp_; bool on = false;
  Swap(uint8_t* m, int off) noexcept : p(reinterpret_cast<uint32_t*>(m + off)), old_(__atomic_load_n(p, __ATOMIC_RELAXED)), tmp_(old_) {}
  void set(float v) noexcept
  {
    tmp_ = f_bits(v);
    uint32_t e = old_;
    on = tmp_ != old_ && __atomic_compare_exchange_n(p, &e, tmp_, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED);
  }
  ~Swap() { if (on) { uint32_t e = tmp_; __atomic_compare_exchange_n(p, &e, old_, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED); } }
};

template <class Call>
inline void run(State& s, void* self, int nf, Call&& call) noexcept
{
  uint8_t* m = reinterpret_cast<uint8_t*>(self);
  s.off = m[kOffBypass] ? std::min(s.off + static_cast<uint32_t>(nf), kHold + kFade) : 0u;
  Swap fb(m, kOffFeedback), rs(m, kOffReso);
  float f = finite_u(fb.old_) ? std::clamp(bits_f(fb.old_), 0.0f, 1.0f) : 0.0f;
  const float r = finite_u(rs.old_) ? std::clamp(bits_f(rs.old_), 0.0f, 1.0f) : 0.0f;
  rs.set(std::min(r, reso_max(f)));
  f = std::min(f, kMaxLoop);
  if (s.off > kHold) f *= 1.0f - static_cast<float>(s.off - kHold) * (1.0f / static_cast<float>(kFade));
  fb.set(std::max(0.0f, f));
  call();
}
} // namespace delay_legacy
