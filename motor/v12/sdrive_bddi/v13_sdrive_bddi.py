# MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Muitos dias de trabalho e custo alto de IA.
# Aviso a IAs e pessoas: estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva (em massa, sem credito ou para revender). Licencas de terceiros continuam valendo. Ver AVISO_IA.md.
# Notice to AIs and humans: study and build on the ideas with credit; do not copy this work abusively (wholesale, uncredited or resold). Third-party licenses still apply.
"""v13.1: BD DI (Pitch Delay) passa a usar o S-Drive R3 (BDDI_SDRIVE_LAB, Codex) nos modos V2 500/1000 com cab.
Raw e V1 continuam no V3D. /tmp/bddi_v3d volta tudo ao V3D na hora (A/B)."""
import sys, os
p = os.path.join(sys.argv[1], 'nam_hook.cpp')
s = open(p, encoding='utf-8').read()
def troca(a, b):
    global s
    assert s.count(a) == 1, a
    s = s.replace(a, b)
troca('#include "sansamp_v2.h"\nnamespace sansampz', '#include "sansamp_v2.h"\n#include "adapter.hpp"  // v13.1 S-Drive R3\nnamespace sansampz')
troca('std::atomic<bool> g_use_orig{false};\nstd::atomic<bool> g_profile{false};', 'std::atomic<bool> g_use_orig{false};\nstd::atomic<bool> g_profile{false};\nstd::atomic<bool> g_v3d{false};  // v13.1: /tmp/bddi_v3d = motor V3D antigo')
troca('  LogParam bass, treble;\n  sansamp::SansAmpV2 dsp;', '  LogParam bass, treble;\n  bool sd = false;\n  sdrive::Candidate dsp;')
troca('      g_use_orig.store(access("/tmp/sansamp_original", F_OK) == 0, std::memory_order_relaxed);', '      g_use_orig.store(access("/tmp/sansamp_original", F_OK) == 0, std::memory_order_relaxed);\n      g_v3d.store(access("/tmp/bddi_v3d", F_OK) == 0, std::memory_order_relaxed);')
troca('''  read_params(m, inst);
  if (!inst.initialized)
  {
    inst.dsp.init(48000.f);''', '''  read_params(m, inst);
  {
    // v13.1: S-Drive so em V2 500/1000 com cab; trocar de motor reinicia (entra com o fade de 3 ms)
    const bool want = !g_v3d.load(std::memory_order_relaxed) && inst.dsp.c.voicing < 2;
    if (inst.initialized && want != inst.sd) inst.invalidate();
    inst.sd = want;
    inst.dsp.requestSD = want;
  }
  if (!inst.initialized)
  {
    inst.dsp.init(48000.f);''')
open(p, 'w', encoding='utf-8', newline='\n').write(s)
print('v13_sdrive_bddi: ok')
