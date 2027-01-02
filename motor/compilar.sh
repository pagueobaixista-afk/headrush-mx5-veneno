#!/usr/bin/env bash
# MX5 VENENO - @JOHNSTARCZ (Starcz), 2026 | SPDX-License-Identifier: GPL-3.0-or-later
# Compila todos os binarios proprios da v13 a partir deste fonte. Uso (Linux x86_64): bash compilar.sh
# Toolchain: Bootlin armv7-eabihf--glibc--stable-2020.08-1 (GCC 9.3), em /opt/toolchain ou na variavel TC.
set -euo pipefail
cd "$(dirname "$0")"; OUT="$PWD/build"; mkdir -p "$OUT/obj"
TC="${TC:-/opt/toolchain/bin/arm-buildroot-linux-gnueabihf}"
ARM="-march=armv7-a -mfpu=neon-vfpv4 -mfloat-abi=hard -fmacro-prefix-map=terceiros/= -fmacro-prefix-map=src/=patch/"; N=terceiros/nam_core; A2=terceiros/nam-a2-engine; O="$OUT/obj"
for v in fma mla; do d=0; if [ $v = mla ]; then d=1; fi
  for m in a2lite a2full; do
    "$TC-gcc" -std=gnu11 -O3 -ffast-math -fPIC $ARM -mtune=cortex-a17 -DNAM_V7_MLA=$d -I$A2/armv7 -c $A2/armv7/nam_$m.c -o "$O/${v}_$m.o"
    "$TC-nm" --defined-only -g "$O/${v}_$m.o" | awk -v p=${v}_ '{print $3" "p$3}' > "$O/${v}_$m.syms"
    "$TC-objcopy" --redefine-syms="$O/${v}_$m.syms" "$O/${v}_$m.o"
  done
done
for m in a2lite a2full; do "$TC-gcc" -O3 -ffast-math -fPIC $ARM -c $A2/simd/$m/nam_$m.c -o "$O/simd_$m.o"; done
INC="-I$N -I$N/Dependencies/eigen -I$N/Dependencies/nlohmann"
"$TC-g++" -std=c++2a -O3 -ffast-math -fPIC $ARM -DNAM_SAMPLE_FLOAT $INC -I$A2/simd/a2lite -I$A2/simd/a2full -c src/a2_engine_dsp.cpp -o "$O/simd_adapter.o"
"$TC-g++" -std=c++2a -O3 -ffast-math -fPIC -shared $ARM -DNAM_ENABLE_A2_FAST -DNAM_SAMPLE_FLOAT -DNAM_T3K_A2 \
  -static-libstdc++ -static-libgcc -I$N -I$N/NAM $INC -I$A2/armv7 -Isrc -Isrc/novos6 src/nam_hook.cpp src/fftconvolver/*.cpp src/t3k_a2.cpp \
  $N/NAM/*.cpp $N/NAM/wavenet/*.cpp "$O"/*.o -lpthread -ldl -o "$OUT/libnam_hook.so" > "$OUT/build.log" 2>&1 || { tail -40 "$OUT/build.log"; exit 1; }
"$TC-gcc" -O2 -Wall -fPIC -shared $ARM src/carregador.c -ldl -o "$OUT/libnam_preload.so"
"$TC-g++" -std=c++17 -O3 -ffast-math -fPIC -shared $ARM -static-libstdc++ -static-libgcc afinador/tunerlow_preload.cpp -ldl -lpthread -o "$OUT/libtunerlow.so"
"$TC-gcc" -O2 -static ferramentas/aplica.c -o "$OUT/mx5-aplica"
cd "$OUT"
for f in libnam_hook.so libnam_preload.so libtunerlow.so mx5-aplica; do "$TC-strip" --strip-unneeded "$f"; done
sha1sum libnam_hook.so libnam_preload.so libtunerlow.so mx5-aplica
