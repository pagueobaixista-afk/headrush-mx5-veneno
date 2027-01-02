/* MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
 * Carregado por LD_PRELOAD junto com o Evil: abre o motor, que se liga sozinho nas tabelas dos pedais.
 * O LD_PRELOAD passa para todo programa que o Evil chama; fora do proprio Evil nao faz nada. */
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

__attribute__((constructor)) static void abre_motor(void)
{
  static const char evil[] = "/usr/Evil/Evil";
  char eu[sizeof evil + 1];
  const ssize_t n = readlink("/proc/self/exe", eu, sizeof eu);
  if (n != (ssize_t)(sizeof evil - 1) || memcmp(eu, evil, sizeof evil - 1) != 0) return;
  if (!dlopen("/usr/Evil/libnam_hook.so", RTLD_NOW | RTLD_GLOBAL))
    fprintf(stderr, "[veneno] motor nao abriu: %s\n", dlerror());
}
