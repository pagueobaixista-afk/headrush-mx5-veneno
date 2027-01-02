# Código-fonte dos binários da v13 / Source code of the v13 binaries

Licença: **GPL-3.0-or-later** (arquivo `LICENSE` na raiz). Os componentes de terceiros mantêm as próprias licenças.

## Compilar / Build

Linux x86_64 com o toolchain da Bootlin **armv7-eabihf--glibc--stable-2020.08-1** (GCC 9.3) em `/opt/toolchain`:

~~~bash
bash compilar.sh      # TC=/caminho/bin/arm-buildroot-linux-gnueabihf para outro lugar
~~~

Os arquivos saem em `build/` e são idênticos, byte a byte, aos do pacote.

## Binário × fonte / Binary × source

| Binário no pacote | SHA-1 | Fonte | Licença |
|---|---|---|---|
| `libnam_hook.so` (motor e pedais) | 7e8819ac92326e78e771bb501e166918aa637850 | `src/`, `terceiros/` | GPL-3.0 |
| `libnam_preload.so` (carregador) | 00a99bc47e6e194ca59891913bfd6b03d956df13 | `src/carregador.c` | GPL-3.0 |
| `libtunerlow.so` (afinador BASS) | 1ad6a216624e3e75fa8c560a10a775cce6675203 | `afinador/` | GPL-3.0 |
| `mx5-aplica` (aplica o idioma) | fc50612bb4ce4078e73a17a00aca58a5ec2f440f | `ferramentas/aplica.c` | GPL-3.0 |
| `mx5bridge-sqlite3` (linha de comando do SQLite, sem mudança) | de835699d712c564a69c135e7cbeefa132c5db2d | [sqlite.org](https://www.sqlite.org/download.html), source id `2026-07-24 19:02:57 bf7c7f30` | domínio público |

Os mesmos binários servem a todos os aparelhos (o `mx5-aplica`, só à MX5). O instalador do Windows é o `instalador/instalar.py` empacotado pelo `instalador/faz_instalador.py` (PyInstaller). O MX-Edit parte do [fork público](https://github.com/pagueobaixista-afk/MX-Edit) (MIT).

## Componentes de terceiros / Third-party components

| Componente | Autor | Licença | Onde |
|---|---|---|---|
| [headrush-nam-mod](https://github.com/lolgab/headrush-nam-mod) | lolgab | GPL-3.0 | base das versões até a v12 |
| [nam-a2-engine](https://github.com/tone-3000/nam-a2-engine) | TONE3000 | MIT | `terceiros/nam-a2-engine` |
| [NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore) | Steven Atkinson | MIT | `terceiros/nam_core` |
| [Eigen](https://eigen.tuxfamily.org) | vários | MPL-2.0 e outras (arquivos COPYING) | `terceiros/nam_core/Dependencies/eigen` |
| [nlohmann/json](https://github.com/nlohmann/json) | Niels Lohmann | MIT | `terceiros/nam_core/Dependencies/nlohmann` |
| [FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver) | HiFi-LoFi | MIT | `src/fftconvolver` |
| MX5 Bridge 0.7 | TicT4x | MIT | `instalador/bridge` |
| [GIGBOARD_NAM_AMP_PNG](https://github.com/iosumurillo/GIGBOARD_NAM_AMP_PNG) | iosumurillo | GPL-3.0 | capas de amplificadores e gabinetes |
