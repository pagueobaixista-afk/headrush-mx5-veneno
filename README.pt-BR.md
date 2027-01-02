# MX5 VENENO v13: firmware não oficial com NAM para HeadRush MX5 e Gigboard

[English](README.md) | **Português** | [Español](README.es.md)

**Para baixo e guitarra.** Feito por um baixista, pensado primeiro no baixo. O NAM toca qualquer modelo `.nam`, de baixo ou de guitarra, e o resto do aparelho continua igual.

Firmware modificado para a **HeadRush MX5** e a **HeadRush Gigboard** (2.7 oficial). Versão atual: **v13**. Toca modelos **NAM (Neural Amp Modeler)**, até **4 ao mesmo tempo**, e traz 24 pedais próprios, telas próprias, afinador que lê o Lá grave e várias correções para tocar ao vivo.

<img src="docs/v13/rig.png" alt="Rig da MX5 VENENO" width="640">

> **A v13 é a versão final da VENENO.** Daqui para frente, só correções, se aparecer algo sério. A versão da Pedalboard ainda está em teste.

> 💚 **[Buy Me a Coffee](https://buymeacoffee.com/johnstarcz).** O mod é gratuito e vai continuar gratuito. Se ele te ajuda, é por aqui que você apoia o projeto.

> **Aviso.** Projeto comunitário independente e não oficial, sem vínculo com inMusic/HeadRush. Gravar firmware modificado é por sua conta e risco e pode anular a garantia. Para voltar ao original, grave o atualizador oficial 2.7. **A Gigboard não tem modo de recuperação pelos footswitches: nunca interrompa a gravação.** Se a MX5 não ligar, segure os footswitches 1+2 ao ligar e grave o atualizador oficial (2+3 apaga seus rigs).

## Download

Entre em **[Releases](../../releases/latest)** e baixe o zip do **seu** aparelho:

| Aparelho | Arquivo |
|---|---|
| HeadRush MX5 | **`MX5_VENENO_v13.zip`** (com o MX-Edit) |
| HeadRush Gigboard | **`GIGBOARD_VENENO_v13.zip`** (com o MX-Edit, beta) |
| HeadRush Pedalboard | ainda não lançada, em teste |

O zip tem só arquivos do projeto: o **instalador**, o **MX-Edit**, um leia-me curto e as licenças. Nenhum arquivo da HeadRush vem no pacote. Os nomes abaixo são os da MX5; na Gigboard, leia `GIGBOARD` onde está `MX5`.

1. Extraia o zip inteiro numa pasta.
2. Dê dois cliques em **`Instalar_MX5_VENENO_v13.exe`** (deixe a pasta `_internal` ao lado). Ele baixa o atualizador **oficial** HeadRush MX5 2.7 do site da inMusic e monta a v13 no seu PC (1 a 3 minutos). Se o Windows avisar, clique em *Mais informações* → *Executar assim mesmo*. Os programas não têm assinatura digital, por isso alguns antivírus podem acusar; o SHA-256 de cada zip está na página da Release e o código do instalador está em `instalador/`. Se o download falhar, o instalador mostra o link oficial: baixe pelo navegador e arraste esse zip para cima do instalador.
3. Ao lado do instalador aparecem:
   - **`1_INSTALAR_MX5_VENENO_v13`**: o firmware, pronto para gravar;
   - **`2_RESTAURAR_ORIGINAL_2.7`**: o atualizador oficial, para voltar ao original quando quiser;
   - **`MX-Edit\arte`**: as capas dos pedais para o editor.
4. Feche Wave Link, DAW, MX-Edit e outros programas de áudio. Na MX5: **Global Settings → … → Firmware Update**. Espere a tela de atualização aparecer inteira.
5. Abra o `FirmwareUpdater.exe` da pasta `1_INSTALAR_MX5_VENENO_v13` e clique em **Instalar MX5 VENENO v13**. Não desconecte até terminar.

Seus rigs e modelos NAM continuam no aparelho. Quem vem da v12, da v11 ou da v10 pode gravar a v13 por cima. Na primeira partida ele faz uma cópia do banco e atualiza os presets do mod; preset que você editou fica como está. Mesmo assim, faça seu backup antes de atualizar.

**Confira seus rigs antigos:** a v13 usa mais 8 pedais de fábrica (Detune, Ten Freq EQ, AIR Filter, Shimmer, Multi Chorus, Reso Delay, Dyn Delay e o amp "EPB II Clean"). Rigs que usavam esses pedais vão soar diferente.

## Motor do NAM da TONE3000
O motor do NAM vem do [nam-a2-engine](https://github.com/tone-3000/nam-a2-engine), o código aberto da TONE3000 (licença MIT). A v13 usa a versão 2.1.0, a mais recente da TONE3000 na data da publicação (02/01/2027), e conferimos que a MX5 soa igual ao NAM oficial.

## 2.7 de fábrica × VENENO v13

| | **Fábrica 2.7** | **VENENO v13** |
|---|---|---|
| Modelos NAM | nenhum | **até 4 por rig** (2 NAM A2 PRO + 2 NAM LITE) |
| Troca de modelo NAM | — | sem silêncio e sem estalo (~25 ms) |
| Pedais do mod | — | **24** + IR longo (drives, prés, amp de baixo, compressor, EQs, modulação, reverb, delay, drop, synth) |
| Pedais de baixo | poucos | **BD DI V3** (motor novo), **DARK 7000**, **Starcz Vintage**, **AO900**, **Core Drive**, **Heavy Dist**, **Sub Octaver**, **Funk Filter**, **Tynder**, **Bass Big Muffin**, **Boo Booster** |
| Compressor | Side Comp | **Starcz Comp**: 5 compressores de estúdio em um |
| EQ | básico | **ParaEQ**, **CalQ** e **Simple EQ**, sem estalo |
| Reverb / Delay | de fábrica | **21 reverbs** e **delays de estúdio** (fita, analógico, multi-tap, reverso) |
| Drop Tune | ataque lento, agudo abafado | **Drop Starcz**: ataque rápido, afinação firme até o Lá grave, CAPO e MIX |
| IR | só os primeiros 43 ms, só 48 kHz | **IR inteiro (até 12 s)**, aceita 44,1 kHz, nível automático |
| Afinador | não mostra o Lá grave (A0) | modos **NORMAL** e **BASS**, o BASS lê a partir do A0 |
| Footswitch | age ao soltar, esbarrão troca o rig | **ON PRESS** e **RIG HOLD** |
| Cabeçalho do rig | — | **EXP A/B e BPM** com tap tempo, e aviso grande de EXP A / EXP B ao trocar |
| Níveis na tela do rig | — | **entrada e saída (L e R) sempre visíveis** |
| Tela de bloqueio | logo da HeadRush | **arte da VENENO** (a sua imagem fica) |
| Partida | mais lenta | app pronto em **6,8 s** (era 9,6 s) |
| Telas | capas de fábrica | **capas e telas próprias em todos os pedais** |
| Idioma | inglês | EN, **PT**, ES e FR |

Os tempos e medidas são da MX5. Na Gigboard as telas são só em inglês.

## O que muda na prática

Tudo aqui foi medido na própria MX5 ou tirado do código do motor.

### NAM: o mesmo som do oficial, gastando menos processador
![NAM: diferença para o oficial e tempo por bloco](docs/v13/porque/nam_pt.png)

O mod foi comparado com o NAM oficial usando o mesmo modelo. A diferença fica 123 a 126 dB abaixo do pico: é só arredondamento, o som é o mesmo. E o processamento cai 28% no LITE e 37% no FULL, por isso cabem até 4 NAMs no mesmo rig.

### Troca de modelo no meio da música
![Troca de modelo NAM: antes e agora](docs/v13/porque/troca_pt.png)

Os modelos já ficam prontos na memória. Ao girar o botão, o volume baixa e volta em cerca de 25 ms, sem silêncio e sem estalo.

### IR inteiro, e não só o começo
![IR longo: o que a fábrica toca e o que o VENENO toca](docs/v13/porque/ir_pt.png)

A MX5 de fábrica toca apenas os primeiros 43 ms do arquivo. O VENENO toca o IR inteiro (até 12 s), aceita arquivos de 44,1 kHz e acerta o volume sozinho. Sala e reverb do IR finalmente aparecem.

### Gate do NAM sem matar a nota
![Gate do NAM: sustain mantido e chiado](docs/v13/porque/gate_pt.png)

No padrão de −60 dB a nota mantém 95% do sustain e o chiado, com o baixo parado, cai de −59 para −95 dBFS.

## Todos os pedais do mod
<img src="docs/v13/pedais.png" alt="Capas de todos os pedais do mod" width="900">

Cada pedal do mod ocupa o lugar de um pedal de fábrica pouco usado no baixo. O Drop Tune e o Anxiety OD V2 de fábrica continuam lá, sem mudança.

| Pedal | No lugar de | O que faz |
|---|---|---|
| **NAM A2 PRO** | 8-Bit Crush | Toca modelos NAM (amps, drives, DIs) com EQ, LOW CUT, BLEND e GATE |
| **NAM LITE** | Ring Mod | NAM leve: modelo, entrada e saída. Até 4 NAMs por rig |
| **BD DI V3** 🆕 motor | Pitch Delay | Pré DI clássico de baixo: quente, com punch, do limpo ao sujo |
| **DARK 7000** 🆕 motor | B Dist 7000 | Distorção de baixo de metal moderno com EQ de 4 bandas corrigido, ATTACK e GRUNT |
| **Starcz Vintage** 🆕 | Detune | Pré de baixo de timbre quente e vintage: EQ de 4 bandas com médios selecionáveis e drive próprio |
| **AO900** 🆕 | Amp "EPB II Clean" | Amp de baixo de alto ganho que mistura dois drives (ALPHA e OMEGA), com compressor e EQ de 6 bandas. 10 presets |
| **Core Drive** 🆕 | Ten Freq EQ | Drive moderno de baixo com gate: SMOOTH, KING e TIGHT |
| **Heavy Dist** 🆕 | AIR Filter | Distorção pesada com mistura do som limpo: RAT, STACK e SAW |
| **Chorus Pro** 🆕 | Shimmer | Chorus de estúdio que mantém o grave limpo: 70s, STUDIO, TRI 80 e BASS |
| **Sub Octaver** 🆕 | Multi Chorus | Uma e duas oitavas abaixo, CLASSIC ou SYNTH, com sujeira |
| **Analog Mod** 🆕 | Reso Delay | PHASER, VIBE, FLANGER e TREMOLO com o grave preservado |
| **Funk Filter** 🆕 | Dyn Delay | Filtro de envelope (auto-wah) para baixo, com drive |
| **Tynder** | Anxiety OD | Overdrive de baixo, TIGHT ou RAW, 8 presets |
| **Bass Big Muffin** | Tri Fuzz | Fuzz encorpado de baixo com NORMAL, DRY e BASS BOOST |
| **TS Starcz** | Green JRC-OD | Overdrive verde que mantém o grave do baixo |
| **Boo Booster** | White Boost | Do boost limpo ao DI valvulado num só knob de GAIN |
| **Starcz Comp** | Side Comp | 5 compressores de estúdio em um (VCA, Opto, FET, 3 bandas, paralelo). O KNEE também guarda o TIPO: ajuste os dois na tela do pedal |
| **Starcz ParaEQ** | Para EQ | EQ paramétrico de estúdio, sem clique ao varrer |
| **Starcz CalQ** | Graphic EQ | EQ gráfico de 5 bandas no estilo dos amps clássicos |
| **Starcz Simple EQ** | Bass EQ | EQ de uma banda, de 40 Hz a 5 kHz; vira shelf nas duas pontas |
| **Starcz Verb** | Party Verb | 21 reverbs de estúdio: salas, halls, plates, molas, shimmer, freeze |
| **Starcz Delay** | AIR Delay | Delays digital, ping-pong, fita, analógico, dual, multi-tap, reverso e ambiente, mais o AIR Delay original |
| **Drop Starcz** | Panner | Drop tune rápido com CAPO e MIX, 15 presets |
| **Synth Starcz** | Smart Harm | Synth de baixo que segue o que você toca, 3 bancos de som |
| **IR STARCZ** | IR / IR (1024) | Toca o IR inteiro (até 12 s) e acerta o nível sozinho |

No seletor de pedais, acima de Amp: os atalhos **NAM A2 PRO** e **NAM LITE**, a aba **STARCZ** e **CUSTOM IR**. Na tela principal, **1 toque** liga ou desliga o pedal e **2 toques rápidos** abrem a tela de controles.

## Novidades da v13

### 8 pedais novos
Starcz Vintage, AO900, Core Drive, Heavy Dist, Chorus Pro, Sub Octaver, Analog Mod e Funk Filter (veja a tabela acima), cada um com tela, capa e presets próprios. A distorção do bloco B Dist 7000 ganhou motor novo, EQ corrigido e nome novo: **DARK 7000**.

### No palco
<img src="docs/v13/exp.png" alt="Aviso grande de EXP A e EXP B" width="640">

- **Níveis sempre visíveis:** barra verde na borda esquerda (entrada) e duas barras finas laranja na direita (saída, L e R). Acima de −3 dB ficam vermelhas.
- **Aviso grande de EXP A / EXP B:** ao trocar o pedal de expressão, a tela mostra por 1 segundo, amarelo no A e vermelho no B. Com EXP / BPM em OFF, não aparece.
- **Tela de bloqueio** com a arte da VENENO. Se você já usa uma imagem sua, ela fica.

### NAM
- **Troca de modelo mais suave:** a rampa de volume continua de onde estava, e o primeiro modelo entra cruzando com o som direto.
- **Modelos fora de 48 kHz** (44,1, 88,2, 96 e 192 kHz) agora tocam com o agudo certo.
- **Vagas reaproveitadas:** tirar e pôr pedais NAM não esgota mais as vagas.
- Nos modelos de 48 kHz o som é idêntico: comparado com 6 modelos, antes e depois.

### Pedais Starcz
- **Starcz Delay:** o AIR LEGACY não fica mais repetindo para sempre com FEEDBACK e DUCK altos, e o MODE abre no modo que você salvou.
- **Starcz Comp:** rigs feitos até a v12 mantêm o mesmo som; KNEE acima de 15 escolhe OPTO, FET, 3-BAND e PARALLEL.
- **Sub Octaver:** presets nivelados e o novo **Clean Sub**.
- **Menos estalos** ao girar os botões.

### Gigboard
Primeira versão pública para a **Gigboard**, com o mesmo motor e os mesmos pedais da MX5, adaptados à tela dela. A versão de teste foi aprovada numa Gigboard real.

### Instalador e MX-Edit
Um instalador por aparelho, em português, inglês e espanhol, com o passo a passo caso o download oficial falhe. O **MX-Edit** reconhece a v13 e mostra os nomes dos 24 pedais.

## O que chegou na v12

### BD DI V3 com motor novo
O BD DI V3 ganhou um motor novo, com EQ e saturação mais precisos. Em V2 500 e V2 1000 (cab ligado), o erro mediano de nível em relação às medições de referência caiu de 1,1 dB para 0,07 dB. Medido na MX5 por uma interface de áudio, a curva bate com a do laboratório (corte em 45 Hz, pico de presença em 2,5 kHz). Os modos Raw e V1 continuam no motor anterior.

### Drop Starcz
- O seletor físico anda **1 semitom por clique**, também com a tela do pedal aberta.
- **15 presets novos:** DROP −1 a −5, OITAVA ABAIXO, DJENT −2/−4, CAPO +2/+5/+7, OITAVA ACIMA, MIX OITAVA ABAIXO, MIX QUINTA e MIX OITAVA ACIMA. Eles entram no lugar dos antigos uma vez só, com backup do banco.

### Pedais Starcz novos desde a v11
Boo Booster, Starcz Comp, Starcz ParaEQ, Starcz CalQ, Starcz Simple EQ, TS Starcz, Starcz Verb e Starcz Delay (veja a tabela acima), cada um com tela, capa e presets próprios.

### Correções
- O **seletor físico** agora mexe no controle certo em todas as telas dos pedais Starcz.
- **Starcz Delay:** o MODE anda 1 modo por clique e as setas da tela não pulam mais modos.
- **Starcz CalQ, Comp e ParaEQ:** sem estalo ao ligar e desligar.
- A **segunda cópia de um pedal** ("X 2") também ganha a cor da categoria.
- O **footswitch** mostra BOO / BOO 2 para o Boo Booster.
- **Partida mais rápida** (o app abre em 6,8 s em vez de 9,6 s) e a cauda do IR fica inteira em cada pedal.
- Telas novas de abertura e de atualização; capas para todos os pedais, lidas de arquivo.
- O **MX-Edit** reconhece a v12 com os nomes Starcz.

## Histórico de versões

| Versão | Data | O que chegou |
|---|---|---|
| **v13** | 01/2027 | Versão final: 8 pedais novos, DARK 7000, barras de nível, aviso de EXP A/B, tela de bloqueio, Gigboard |
| **v12** | 21/12/2026 | Motor do BD DI V3 novo, Drop com 1 semitom por clique e 15 presets, 8 pedais Starcz novos |
| **v11** | 13/12/2026 | NAM LITE (4 NAMs por rig), LOW CUT, Tynder, afinador BASS, controles de palco e telas novas |
| **v10** | 06/12/2026 | NAM A2 PRO, Drop e Synth Starcz, BD DI V3, B Dist 7000 vX, Bass Big Muffin, IR STARCZ e página 4 do Global Settings |
| **v9.1** | 20/11/2026 | Troca de modelo sem silêncio, primeiro Drop Starcz, IR longo, FULL e gate de −40 dB por padrão |
| **v8** | 20/11/2026 | NAM A2 Pro em núcleo próprio do processador, presets neutros pelo nome, instalador em PT, EN e ES |
| **v7** | 19/11/2026 | Menu e nome NAM A2, tela de modelo com LITE/FULL, escolha entre arte Starcz e de fábrica |
| **v6** | 15/11/2026 | Primeira versão pública: NAM A2 Lite/Full, sincronização automática de modelos e instalador |

## Agradecimentos
Obrigado a **@artfulhedge**, que testou a versão da **Gigboard** em aparelho real com relatórios detalhados, e a **@tianseebas** pelo retorno nas issues e pelos testes da versão da **Pedalboard**, que sai quando esses testes terminarem.

Obrigado também a todos que pediram recursos nos comentários do YouTube.

## Global Settings página 4

<img src="docs/v13/pagina4.png" alt="Global Settings página 4" width="560">

Espaço interno e lixeira, **EQUAL VOLUME**, **CALIBRATE DBU**, modelos NAM prontos e IRs faltando, carga por núcleo, temperatura, tempo ligado, tensão da fonte, como entrar no recovery e **idioma** (EN, PT, ES, FR). Na Gigboard essa página é própria, em inglês.

**Adicionar modelos NAM:** em Global Settings, abra **USB Transfer**, copie os `.nam` para a pasta `NAM` do disco da MX5 e toque em **Sync**. O app reinicia uma vez sozinho. Não é travamento: não desligue.

## MX-Edit (editor no PC)

Todos os pacotes trazem o **MX-Edit portátil**, sem instalar. Rode o instalador antes: ele cria as capas dos pedais, iguais às do aparelho. Depois ligue o aparelho pelo USB com o **USB Audio desligado** e abra o `MX-Edit.exe`. Na Gigboard ele é **beta** e ainda não foi testado em aparelho real: faça backup dos rigs antes. Use o que vem no zip da v13: os mais antigos não conhecem os pedais novos. Fork do [MX-Edit do TicT4x](https://github.com/TicT4x/MX-Edit) (MIT): [pagueobaixista-afk/MX-Edit](https://github.com/pagueobaixista-afk/MX-Edit).

## Limitações conhecidas

- **Limite de CPU:** com os 4 NAMs ligados, os pedais pesados (**Synth Starcz**, **Drop Starcz** e **BD DI V3**) podem picotar o som. Para usar os 4 NAMs, deixe esses desligados.
- O **ON PRESS** com segurar é experimental.
- **Starcz Verb:** o MODE só muda pelas setas da tela, não pelo seletor físico. Use a tela.
- O USB Audio no Windows precisa do driver da HeadRush. Com o USB Audio ligado, o MX-Edit não conversa com a MX5.
- Acima de 150 modelos NAM, alguns modelos não ficam prontos para troca instantânea.
- O **tempo de partida e de carregamento** depende de quantos arquivos há na memória da MX5 (modelos NAM e IRs) e também de quantos presets e rigs você tem. Quanto mais coisa guardada, mais a MX5 demora para carregar.

## Fontes e créditos

- [lolgab/headrush-nam-mod](https://github.com/lolgab/headrush-nam-mod): o mod NAM da HeadRush que foi a base das versões até a v12 (GPLv3).
- [tone-3000/nam-a2-engine](https://github.com/tone-3000/nam-a2-engine): motores A2 Lite/Full e SIMD (MIT).
- [sdatkinson/NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore): implementação de referência do NAM (MIT).
- [HiFi-LoFi/FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): convolução do IR longo (MIT).
- MX5 Bridge 0.7 e MX-Edit do [TicT4x](https://github.com/TicT4x/MX-Edit) (MIT).
- Nas primeiras versões: [SiulGalvan/Headrush-Forge-Patcher](https://github.com/SiulGalvan/Headrush-Forge-Patcher) (GPLv3) e [iosumurillo/GIGBOARD_NAM_AMP_PNG](https://github.com/iosumurillo/GIGBOARD_NAM_AMP_PNG) (GPLv3).

Projeto comunitário independente e não oficial, sem vínculo com inMusic/HeadRush. HeadRush, MX5, Gigboard e Pedalboard são marcas da inMusic e aparecem só para identificar o aparelho em que o projeto funciona.

## Licença

GPLv3. Veja `LICENSE`. O código-fonte dos binários da v13 está em [`motor/`](motor/LEIA-ME.md).

## Apoie o projeto

O mod é gratuito, feito no meu tempo livre e testado em ensaio e no palco. Se ele te ajudou, você pode apoiar pelo **[Buy Me a Coffee](https://buymeacoffee.com/johnstarcz)**. Valeu! 🤘
