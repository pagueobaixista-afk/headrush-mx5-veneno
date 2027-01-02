// MX5 VENENO - @JOHNSTARCZ (Starcz), 2026 | SPDX-License-Identifier: GPL-3.0-or-later
/* aplica <arquivo> <patch> : grava no arquivo os trechos [u32 posicao][u32 tamanho][bytes] do patch */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(int argc, char** argv)
{
  FILE* f = fopen(argv[1], "r+b"); FILE* p = fopen(argv[2], "rb"); if (!f || !p) return 1;
  uint32_t h[2]; long n = 0, tot = 0; static unsigned char buf[1 << 20];
  while (fread(h, 4, 2, p) == 2)
  {
    if (h[1] > sizeof buf || fread(buf, 1, h[1], p) != h[1]) return 2;
    fseek(f, (long)h[0], SEEK_SET); if (fwrite(buf, 1, h[1], f) != h[1]) return 3;
    n++; tot += h[1];
  }
  fclose(f); printf("%ld trechos, %ld bytes\n", n, tot); return 0;
}
