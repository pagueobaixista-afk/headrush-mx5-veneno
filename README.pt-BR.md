<!-- MX5 VENENO (MX5 NAM A2) - mod comunitário não oficial por @JOHNSTARCZ (Starcz), 2026. Ver AVISO_IA.md. -->
# MX5 VENENO v12 — HeadRush MX5 com 4 NAMs, 17 pedais do mod e telas próprias

[English](README.md) | **Português** | [Español](README.es.md)

**Para baixo e guitarra.** Feito por um baixista, pensado primeiro no baixo. O NAM toca qualquer modelo `.nam`, de baixo ou de guitarra, e o resto da MX5 continua igual.

Firmware modificado para a **HeadRush MX5 (2.7)**. Toca modelos **NAM (Neural Amp Modeler)**, até **4 ao mesmo tempo**, e traz 17 pedais próprios, telas próprias, afinador que lê o Lá grave e várias correções para tocar ao vivo.

<img src="docs/v12/rig.png" alt="Rig da MX5 VENENO" width="640">

> 💚 **[Patreon](https://www.patreon.com/johnstarcz).** O mod é gratuito e vai continuar gratuito. A ideia é renovar todo o sistema da MX5 até 2027: pedais, telas e motores. Esse trabalho é feito com IAs pagas, e é o Patreon que banca essas IAs para a renovação não parar.

> **Aviso.** Firmware não oficial, sem ligação com a HeadRush/inMusic. Gravar firmware modificado é por sua conta e risco e pode anular a garantia. Para voltar ao original, grave o atualizador oficial 2.7. Se a MX5 não ligar, segure os footswitches 1+2 ao ligar e grave o atualizador oficial (2+3 apaga seus rigs).

## Download

Entre em **[Releases](../../releases/latest)** e baixe **`MX5_VENENO_v12.zip`**. A v11 e a v10 continuam em Releases.

O zip tem só arquivos do projeto: o **instalador**, o **MX-Edit** e um leia-me curto. Nenhum arquivo da HeadRush vem no pacote.

1. Extraia o zip inteiro numa pasta.
2. Dê dois cliques em **`Instalar_MX5_VENENO_v12.exe`** (deixe a pasta `_internal` ao lado). Ele baixa o atualizador **oficial** HeadRush MX5 2.7 do site da inMusic e monta a v12 no seu PC (1 a 3 minutos). Se o Windows avisar, clique em *Mais informações* → *Executar assim mesmo*.
3. Ao lado do instalador aparecem:
   - **`1_INSTALAR_MX5_VENENO_v12`**: o firmware, pronto para gravar;
   - **`2_RESTAURAR_ORIGINAL_2.7`**: o atualizador oficial, para voltar ao original quando quiser;
   - **`MX-Edit\arte`**: as capas dos pedais para o editor.
4. Feche Wave Link, DAW, MX-Edit e outros programas de áudio. Na MX5: **Global Settings → … → Firmware Update**. Espere a tela de atualização aparecer inteira.
5. Abra o `FirmwareUpdater.exe` da pasta `1_INSTALAR_MX5_VENENO_v12` e clique em **Instalar MX5 VENENO v12**. Não desconecte até terminar.

Seus rigs e modelos NAM continuam na MX5. Quem vem da v11 ou da v10 pode gravar a v12 por cima. Na primeira partida a MX5 faz uma cópia do banco e troca os presets antigos do Drop Starcz pelos 15 novos. Mesmo assim, faça seu backup antes de atualizar.

## NAM sempre atualizado
O motor do NAM vem do [nam-a2-engine](https://github.com/tone-3000/nam-a2-engine), o código aberto da TONE3000 (licença MIT). Quando a TONE3000 publica melhorias no GitHub, a gente traz para o mod e confere se a MX5 continua soando igual ao NAM oficial.

## MX5 2.7 de fábrica × MX5 VENENO v12

| | **Fábrica 2.7** | **VENENO v12** |
|---|---|---|
| Modelos NAM | nenhum | **até 4 por rig** (2 NAM A2 PRO + 2 NAM LITE) |
| Troca de modelo NAM | — | sem silêncio e sem estalo (~25 ms) |
| Pedais do mod | — | **17** (drives, prés, compressor, EQs, reverb, delay, drop, synth, IR) |
| Pedais de baixo | poucos | **BD DI V3** (motor novo), **B Dist 7000 vX**, **Tynder**, **Bass Big Muffin**, **Boo Booster** |
| Compressor | Side Comp | **Starcz Comp**: 5 compressores de estúdio em um |
| EQ | básico | **ParaEQ**, **CalQ** e **Bass EQ** (inclinação), sem estalo |
| Reverb / Delay | de fábrica | **21 reverbs** e **delays de estúdio** (fita, analógico, multi-tap, reverso) |
| Drop Tune | ataque lento, agudo abafado | **Drop Starcz**: ataque rápido, afinação firme até o Lá grave, CAPO e MIX |
| IR | só os primeiros 43 ms, só 48 kHz | **IR inteiro (até 12 s)**, aceita 44,1 kHz, nível automático |
| Afinador | não mostra o Lá grave (A0) | modos **NORMAL** e **BASS**, o BASS lê a partir do A0 |
| Footswitch | age ao soltar, esbarrão troca o rig | **ON PRESS** e **RIG HOLD** |
| Cabeçalho do rig | — | **EXP A/B e BPM** com tap tempo na tela |
| Partida | mais lenta | app pronto em **6,8 s** (era 9,6 s) |
| Telas | capas de fábrica | **capas e telas próprias em todos os pedais** |
| Idioma | inglês | EN, **PT**, ES e FR |

## Por que o VENENO é bom

Tudo aqui foi medido na própria MX5 ou tirado do código do motor.

### NAM: o mesmo som do oficial, gastando menos processador
![NAM: diferença para o oficial e tempo por bloco](docs/v12/porque/nam_pt.png)

O mod foi comparado com o NAM oficial usando o mesmo modelo. A diferença fica 123 a 126 dB abaixo do pico: é só arredondamento, o som é o mesmo. E o processamento cai 28% no LITE e 37% no FULL, por isso cabem até 4 NAMs no mesmo rig.

### Troca de modelo no meio da música
![Troca de modelo NAM: antes e agora](docs/v12/porque/troca_pt.png)

Os modelos já ficam prontos na memória. Ao girar o botão, o volume baixa e volta em cerca de 25 ms, sem silêncio e sem estalo.

### IR inteiro, e não só o começo
![IR longo: o que a fábrica toca e o que o VENENO toca](docs/v12/porque/ir_pt.png)

A MX5 de fábrica toca apenas os primeiros 43 ms do arquivo. O VENENO toca o IR inteiro (até 12 s), aceita arquivos de 44,1 kHz e acerta o volume sozinho. Sala e reverb do IR finalmente aparecem.

### Gate do NAM sem matar a nota
![Gate do NAM: sustain mantido e chiado](docs/v12/porque/gate_pt.png)

No padrão de −60 dB a nota mantém 95% do sustain e o chiado, com o baixo parado, cai de −59 para −95 dBFS.

## Todos os pedais do mod
<img src="docs/v12/pedais.png" alt="Capas de todos os pedais do mod" width="900">

A ideia é levar os pedais da MX5 ao nível dos efeitos modernos e tirar a poeira da MX5. Cada pedal do mod ocupa o lugar de um pedal de fábrica pouco usado no baixo. O Drop Tune e o Anxiety OD V2 de fábrica continuam lá, sem mudança.

| Pedal | No lugar de | O que faz |
|---|---|---|
| **NAM A2 PRO** | 8-Bit Crush | Toca modelos NAM (amps, drives, DIs) com EQ, LOW CUT, BLEND e GATE |
| **NAM LITE** | Ring Mod | NAM leve: modelo, entrada e saída. Até 4 NAMs por rig |
| **BD DI V3** 🆕 motor | Pitch Delay | Pré DI clássico de baixo: quente, com punch, do limpo ao sujo |
| **B Dist 7000 vX** | B Dist 7000 | Distorção de baixo de metal moderno, 12 presets |
| **Tynder** | Anxiety OD | Overdrive de baixo, TIGHT ou RAW, 8 presets |
| **Bass Big Muffin** | Tri Fuzz | Fuzz encorpado de baixo com NORMAL, DRY e BASS BOOST |
| **TS Starcz** | Green JRC-OD | Overdrive verde que mantém o grave do baixo |
| **Boo Booster** | White Boost | Do boost limpo ao DI valvulado num só knob de GAIN |
| **Starcz Comp** | Side Comp | 5 compressores de estúdio em um (VCA, Opto, FET, 3 bandas, paralelo) |
| **Starcz ParaEQ** | Para EQ | EQ paramétrico de estúdio, sem clique ao varrer |
| **Starcz CalQ** | Graphic EQ | EQ gráfico de 5 bandas no estilo dos amps clássicos |
| **Starcz Bass EQ** | Bass EQ | EQ de inclinação de 1 knob: mais escuro ou mais brilhante num movimento |
| **Starcz Verb** | Party Verb | 21 reverbs de estúdio: salas, halls, plates, molas, shimmer, freeze |
| **Starcz Delay** | AIR Delay | Delays digital, fita, analógico, dual, multi-tap, reverso e ambiente |
| **Drop Starcz** | Panner | Drop tune rápido com CAPO e MIX, 15 presets |
| **Synth Starcz** | Smart Harm | Synth de baixo que segue o que você toca, 3 bancos de som |
| **IR STARCZ** | IR / IR (1024) | Toca o IR inteiro (até 12 s) e acerta o nível sozinho |

No seletor de pedais, acima de Amp: os atalhos **NAM A2 PRO** e **NAM LITE**, a aba **STARCZ** e **CUSTOM IR**. Na tela principal, **1 toque** liga ou desliga o pedal e **2 toques rápidos** abrem a tela de controles.

## Novidades da v12

### BD DI V3 com motor novo
O BD DI V3 ganhou um motor novo, comparado com um plugin de pré de baixo de referência. Em V2 500 e V2 1000 (cab ligado), a curva de EQ e a saturação seguem a referência: erro mediano de nível de 0,07 dB, contra 1,1 dB do motor anterior. Medido na MX5 por uma interface de áudio, a curva bate com a do laboratório (corte em 45 Hz, pico de presença em 2,5 kHz). Os modos Raw e V1 continuam no motor anterior.

### Drop Starcz
- O seletor físico anda **1 semitom por clique**, também com a tela do pedal aberta.
- **15 presets novos:** DROP −1 a −5, OITAVA ABAIXO, DJENT −2/−4, CAPO +2/+5/+7, OITAVA ACIMA, MIX OITAVA ABAIXO, MIX QUINTA e MIX OITAVA ACIMA. Eles entram no lugar dos antigos uma vez só, com backup do banco.

### Pedais Starcz novos desde a v11
Boo Booster, Starcz Comp, Starcz ParaEQ, Starcz CalQ, Starcz Bass EQ, TS Starcz, Starcz Verb e Starcz Delay (veja a tabela acima), cada um com tela, capa e presets próprios.

### Correções
- O **seletor físico** agora mexe no controle certo em todas as telas dos pedais Starcz.
- **Starcz Delay:** o MODE anda 1 modo por clique e as setas da tela não pulam mais modos.
- **Starcz CalQ, Comp e ParaEQ:** sem estalo ao ligar e desligar.
- A **segunda cópia de um pedal** ("X 2") também ganha a cor da categoria.
- O **footswitch** mostra BOO / BOO 2 para o Boo Booster.
- **Partida mais rápida** (o app abre em 6,8 s em vez de 9,6 s) e a cauda do IR fica inteira em cada pedal.
- Telas novas de abertura e de atualização; capas para todos os pedais, lidas de arquivo.
- O **MX-Edit** reconhece a v12 com os nomes Starcz.

## O que vem na v13 (prévia)
- **DARK 7000:** o B Dist 7000 vX com motor novo e EQ corrigido.
- **AO900** no amp "EPB II Clean": um amp de baixo baseado no Alpha Omega 900, com tela e presets próprios.
- **Starcz Vintage** no bloco Detune: pré de baixo no estilo Vintage Ultra, com tela própria.

## Histórico de versões

| Versão | Data | O que chegou |
|---|---|---|
| **v12** | 21/12/2026 | Motor do BD DI V3 novo, Drop com 1 semitom por clique e 15 presets, 8 pedais Starcz novos |
| **v11** | 13/12/2026 | NAM LITE (4 NAMs por rig), LOW CUT, Tynder, afinador BASS, controles de palco e telas novas |
| **v10** | 06/12/2026 | NAM A2 PRO, Drop e Synth Starcz, BD DI V3, B Dist 7000 vX, Bass Big Muffin, IR STARCZ e página 4 do Global Settings |
| **v9.1** | 20/11/2026 | Troca de modelo sem silêncio, primeiro Drop Starcz, IR longo, FULL e gate de −40 dB por padrão |
| **v8** | 20/11/2026 | NAM A2 Pro em núcleo próprio do processador, presets neutros pelo nome, instalador em PT, EN e ES |
| **v7** | 19/11/2026 | Menu e nome NAM A2, tela de modelo com LITE/FULL, escolha entre arte Starcz e de fábrica |
| **v6** | 15/11/2026 | Primeira versão pública: NAM A2 Lite/Full, sincronização automática de modelos e instalador |

## Agradecimentos
Obrigado a **@tianseebas** pelos feedbacks nas issues e por testar a versão de **Pedalboard**. Se tudo der certo, ela estará disponível em breve.

Obrigado também a todos que pediram recursos nos comentários do YouTube.

## Global Settings página 4

<img src="docs/v12/pagina4.png" alt="Global Settings página 4" width="560">

Espaço interno e lixeira, **EQUAL VOLUME**, **CALIBRATE DBU**, modelos NAM prontos e IRs faltando, carga por núcleo, temperatura, tempo ligado, tensão da fonte, como entrar no recovery e **idioma** (EN, PT, ES, FR).

**Adicionar modelos NAM:** em Global Settings, abra **USB Transfer**, copie os `.nam` para a pasta `NAM` do disco da MX5 e toque em **Sync**. O app reinicia uma vez sozinho. Não é travamento: não desligue.

## MX-Edit (editor no PC)

O pacote traz o **MX-Edit portátil**, sem instalar. Ligue a MX5 pelo USB com o **USB Audio desligado** e abra o `MX-Edit.exe`. Fork do [MX-Edit do TicT4x](https://github.com/TicT4x/MX-Edit) (MIT): [pagueobaixista-afk/MX-Edit](https://github.com/pagueobaixista-afk/MX-Edit).

## Limitações conhecidas

- **Limite de CPU:** com os 4 NAMs ligados, os pedais pesados (**Synth Starcz**, **Drop Starcz** e **BD DI V3**) podem picotar o som. Para usar os 4 NAMs, deixe esses desligados.
- O **ON PRESS** com segurar é experimental.
- **Starcz Verb:** o MODE só muda pelas setas da tela, não pelo seletor físico. Alguns controles dos pedais Starcz novos ainda podem não seguir o seletor. Use a tela; isso será corrigido na v13.
- O USB Audio no Windows precisa do driver da HeadRush. Com o USB Audio ligado, o MX-Edit não conversa com a MX5.
- Acima de 150 modelos NAM, alguns modelos não ficam prontos para troca instantânea.
- O **tempo de partida e de carregamento** depende de quantos arquivos há na memória da MX5 (modelos NAM e IRs) e também de quantos presets e rigs você tem. Quanto mais coisa guardada, mais a MX5 demora para carregar.

## Feito com

Ideia, testes e som por @JOHNSTARCZ. Código escrito junto com IAs colaboradoras: **Claude** (Anthropic), **Codex** (OpenAI) e **Antigravity** (Google).

## Fontes e créditos

- [lolgab/headrush-nam-mod](https://github.com/lolgab/headrush-nam-mod): o mod NAM da HeadRush em que este se baseia (GPLv3).
- [tone-3000/nam-a2-engine](https://github.com/tone-3000/nam-a2-engine): motores A2 Lite/Full e SIMD (MIT).
- [sdatkinson/NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore): implementação de referência do NAM (MIT).
- [HiFi-LoFi/FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): convolução do IR longo (MIT).
- MX5 Bridge 0.7 e MX-Edit do [TicT4x](https://github.com/TicT4x/MX-Edit) (MIT).
- Nas primeiras versões: [SiulGalvan/Headrush-Forge-Patcher](https://github.com/SiulGalvan/Headrush-Forge-Patcher) (GPLv3) e [iosumurillo/GIGBOARD_NAM_AMP_PNG](https://github.com/iosumurillo/GIGBOARD_NAM_AMP_PNG) (GPLv3).

HeadRush e MX5 são marcas da inMusic. Os outros nomes de produtos são marcas dos seus donos e aparecem só como referência de estilo. Este projeto não tem ligação com nenhum deles.

## Licença

GPLv3, como derivado do headrush-nam-mod. Veja `LICENSE`. Estude e aproveite com crédito ao autor; não copie de forma abusiva ([AVISO_IA.md](AVISO_IA.md)).

## Apoie o projeto

O mod é gratuito. É feito no meu tempo livre, testado em ensaio e no palco, e o código é escrito com IAs pagas. Se ele te ajudou e você quer que a renovação siga até 2027, o **[Patreon](https://www.patreon.com/johnstarcz)** banca essas IAs. Valeu! 🤘