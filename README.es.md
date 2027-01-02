# MX5 VENENO v13: firmware no oficial con NAM para HeadRush MX5 y Gigboard

[English](README.md) | [Português](README.pt-BR.md) | **Español**

**Para bajo y guitarra.** Hecho por un bajista, pensado primero en el bajo. El NAM toca cualquier modelo `.nam`, de bajo o de guitarra, y el resto del equipo sigue igual.

Firmware modificado para la **HeadRush MX5** y la **HeadRush Gigboard** (2.7 oficial). Versión actual: **v13**. Toca modelos **NAM (Neural Amp Modeler)**, hasta **4 a la vez**, y trae 24 pedales propios, pantallas propias, un afinador que lee el La grave y muchas correcciones para tocar en vivo.

<img src="docs/v13/rig.png" alt="Rig de la MX5 VENENO" width="640">

> **La v13 es la versión final de VENENO.** De aquí en adelante, solo correcciones si aparece algo serio. La versión de Pedalboard sigue en pruebas.

> 💚 **[Buy Me a Coffee](https://buymeacoffee.com/johnstarcz).** El mod es gratis y seguirá siendo gratis. Si te ayuda, así puedes apoyar el proyecto.

> **Aviso.** Proyecto comunitario independiente y no oficial, sin vínculo con inMusic/HeadRush. Grabar firmware modificado es bajo tu propio riesgo y puede anular la garantía. Para volver al original, graba el actualizador oficial 2.7. **La Gigboard no tiene modo de recuperación con los footswitches: nunca interrumpas la grabación.** Si la MX5 no enciende, mantén los footswitches 1+2 al encender y graba el actualizador oficial (2+3 borra tus rigs).

## Descarga

Entra en **[Releases](../../releases/latest)** y descarga el zip de **tu** equipo:

| Equipo | Archivo |
|---|---|
| HeadRush MX5 | **`MX5_VENENO_v13.zip`** (incluye MX-Edit) |
| HeadRush Gigboard | **`GIGBOARD_VENENO_v13.zip`** (incluye MX-Edit, beta) |
| HeadRush Pedalboard | todavía no publicada, en pruebas |

El zip contiene solo archivos del proyecto: el **instalador**, **MX-Edit**, un léeme corto y las licencias. Ningún archivo de HeadRush viene en el paquete. Los nombres de abajo son los de la MX5; en la Gigboard, lee `GIGBOARD` donde dice `MX5`.

1. Extrae todo el zip en una carpeta.
2. Haz doble clic en **`Instalar_MX5_VENENO_v13.exe`** (deja la carpeta `_internal` al lado). Descarga el actualizador **oficial** HeadRush MX5 2.7 del sitio de inMusic y arma la v13 en tu PC (1 a 3 minutos). Si Windows avisa, haz clic en *Más información* → *Ejecutar de todas formas*. Los programas no tienen firma digital, por eso algunos antivirus pueden marcarlos; el SHA-256 de cada zip está en la página de la Release y el código del instalador está en `instalador/`. Si la descarga falla, el instalador muestra el enlace oficial: descárgalo con el navegador y arrastra ese zip encima del instalador.
3. Junto al instalador aparecen:
   - **`1_INSTALAR_MX5_VENENO_v13`**: el firmware, listo para grabar;
   - **`2_RESTAURAR_ORIGINAL_2.7`**: el actualizador oficial, para volver al original cuando quieras;
   - **`MX-Edit\arte`**: las portadas de los pedales para el editor.
4. Cierra Wave Link, tu DAW, MX-Edit y otros programas de audio. En la MX5: **Global Settings → … → Firmware Update**. Espera a que la pantalla de actualización aparezca completa.
5. Abre `FirmwareUpdater.exe` en `1_INSTALAR_MX5_VENENO_v13` y haz clic en **Instalar MX5 VENENO v13**. No desconectes hasta que termine.

Tus rigs y modelos NAM se quedan en el equipo. Si vienes de la v12, la v11 o la v10, puedes grabar la v13 encima. En el primer arranque hace una copia de la base de datos y actualiza los presets del mod; los presets que editaste quedan como están. Aun así, haz tu copia de seguridad antes de actualizar.

**Revisa tus rigs antiguos:** la v13 usa 8 pedales de fábrica más (Detune, Ten Freq EQ, AIR Filter, Shimmer, Multi Chorus, Reso Delay, Dyn Delay y el amp "EPB II Clean"). Los rigs que los usaban sonarán distinto.

## Motor de NAM de TONE3000
El motor de NAM viene de [nam-a2-engine](https://github.com/tone-3000/nam-a2-engine), el código abierto de TONE3000 (licencia MIT). La v13 usa la versión 2.1.0, la más reciente de TONE3000 en la fecha de publicación (02/01/2027), y comprobamos que la MX5 suena igual que el NAM oficial.

## 2.7 de fábrica × VENENO v13

| | **Fábrica 2.7** | **VENENO v13** |
|---|---|---|
| Modelos NAM | ninguno | **hasta 4 por rig** (2 NAM A2 PRO + 2 NAM LITE) |
| Cambio de modelo NAM | — | sin silencio y sin clic (~25 ms) |
| Pedales del mod | — | **24** + IR largo (drives, preamps, amp de bajo, compresor, EQs, modulación, reverb, delay, drop, synth) |
| Pedales de bajo | pocos | **BD DI V3** (motor nuevo), **DARK 7000**, **Starcz Vintage**, **AO900**, **Core Drive**, **Heavy Dist**, **Sub Octaver**, **Funk Filter**, **Tynder**, **Bass Big Muffin**, **Boo Booster** |
| Compresor | Side Comp | **Starcz Comp**: 5 compresores de estudio en uno |
| EQ | básico | **ParaEQ**, **CalQ** y **Simple EQ**, sin clics |
| Reverb / Delay | de fábrica | **21 reverbs** y **delays de estudio** (cinta, analógico, multi-tap, reverso) |
| Drop Tune | ataque lento, agudos apagados | **Drop Starcz**: ataque rápido, afinación firme hasta el La grave, CAPO y MIX |
| IR | solo los primeros 43 ms, solo 48 kHz | **IR entero (hasta 12 s)**, acepta 44,1 kHz, nivel automático |
| Afinador | no muestra el La grave (A0) | modos **NORMAL** y **BASS**, el BASS lee desde A0 |
| Footswitch | actúa al soltar, un golpe cambia el rig | **ON PRESS** y **RIG HOLD** |
| Cabecera del rig | — | **EXP A/B y BPM** con tap tempo, y aviso grande de EXP A / EXP B al cambiar |
| Niveles en la pantalla del rig | — | **entrada y salida (L y R) siempre visibles** |
| Pantalla de bloqueo | logo de HeadRush | **arte de VENENO** (tu imagen se mantiene) |
| Arranque | más lento | app lista en **6,8 s** (antes 9,6 s) |
| Pantallas | portadas de fábrica | **portadas y pantallas propias en todos los pedales** |
| Idioma | inglés | EN, **PT**, ES y FR |

Los tiempos y medidas son de la MX5. En la Gigboard las pantallas están solo en inglés.

## Qué cambia en la práctica

Todo esto se midió en la propia MX5 o se tomó del código del motor.

### NAM: el mismo sonido que el oficial, con menos procesador
![NAM: diferencia con el oficial y tiempo por bloque](docs/v13/porque/nam_es.png)

El mod se comparó con el NAM oficial usando el mismo modelo. La diferencia queda 123 a 126 dB por debajo del pico: es solo redondeo, el sonido es el mismo. Y el procesamiento baja 28% en LITE y 37% en FULL, por eso caben hasta 4 NAM en un rig.

### Cambiar de modelo en medio de la canción
![Cambio de modelo NAM: antes y ahora](docs/v13/porque/troca_es.png)

Los modelos ya están listos en la memoria. Al girar el botón, el volumen baja y vuelve en unos 25 ms, sin silencio y sin chasquido.

### El IR entero, no solo el comienzo
![IR largo: lo que toca de fábrica y lo que toca VENENO](docs/v13/porque/ir_es.png)

La MX5 de fábrica toca solo los primeros 43 ms del archivo. VENENO toca el IR entero (hasta 12 s), acepta archivos de 44,1 kHz y ajusta el volumen solo. La sala y la reverb del IR por fin aparecen.

### Gate del NAM sin matar la nota
![Gate del NAM: sustain y ruido](docs/v13/porque/gate_es.png)

Con el valor por defecto de −60 dB la nota mantiene el 95% del sustain y el ruido, con el bajo quieto, baja de −59 a −95 dBFS.

## Todos los pedales del mod
<img src="docs/v13/pedais.png" alt="Portadas de todos los pedales del mod" width="900">

Cada pedal del mod ocupa el lugar de un pedal de fábrica poco usado en el bajo. El Drop Tune y el Anxiety OD V2 de fábrica siguen ahí, sin cambios.

| Pedal | En lugar de | Qué hace |
|---|---|---|
| **NAM A2 PRO** | 8-Bit Crush | Toca modelos NAM (amps, drives, DIs) con EQ, LOW CUT, BLEND y GATE |
| **NAM LITE** | Ring Mod | NAM ligero: modelo, entrada y salida. Hasta 4 NAMs por rig |
| **BD DI V3** 🆕 motor | Pitch Delay | Preamp DI clásico de bajo: cálido, con pegada, de limpio a sucio |
| **DARK 7000** 🆕 motor | B Dist 7000 | Distorsión de bajo de metal moderno con EQ de 4 bandas corregido, ATTACK y GRUNT |
| **Starcz Vintage** 🆕 | Detune | Preamp de bajo de timbre cálido y vintage: EQ de 4 bandas con medios seleccionables y drive propio |
| **AO900** 🆕 | Amp "EPB II Clean" | Amp de bajo de alta ganancia que mezcla dos drives (ALPHA y OMEGA), con compresor y EQ de 6 bandas. 10 presets |
| **Core Drive** 🆕 | Ten Freq EQ | Drive moderno de bajo con gate: SMOOTH, KING y TIGHT |
| **Heavy Dist** 🆕 | AIR Filter | Distorsión pesada con mezcla del sonido limpio: RAT, STACK y SAW |
| **Chorus Pro** 🆕 | Shimmer | Chorus de estudio que mantiene limpio el grave: 70s, STUDIO, TRI 80 y BASS |
| **Sub Octaver** 🆕 | Multi Chorus | Una y dos octavas abajo, CLASSIC o SYNTH, con suciedad |
| **Analog Mod** 🆕 | Reso Delay | PHASER, VIBE, FLANGER y TREMOLO con el grave preservado |
| **Funk Filter** 🆕 | Dyn Delay | Filtro de envolvente (auto-wah) para bajo, con drive |
| **Tynder** | Anxiety OD | Overdrive de bajo, TIGHT o RAW, 8 presets |
| **Bass Big Muffin** | Tri Fuzz | Fuzz gordo de bajo con NORMAL, DRY y BASS BOOST |
| **TS Starcz** | Green JRC-OD | Overdrive verde que conserva el grave del bajo |
| **Boo Booster** | White Boost | Del boost limpio al DI a válvulas en un solo knob de GAIN |
| **Starcz Comp** | Side Comp | 5 compresores de estudio en uno (VCA, Opto, FET, 3 bandas, paralelo). KNEE también guarda el TIPO: ajusta los dos en la pantalla del pedal |
| **Starcz ParaEQ** | Para EQ | EQ paramétrico de estudio, sin clics al barrer |
| **Starcz CalQ** | Graphic EQ | EQ gráfico de 5 bandas al estilo de los amps clásicos |
| **Starcz Simple EQ** | Bass EQ | EQ de una banda, de 40 Hz a 5 kHz; se vuelve shelf en los dos extremos |
| **Starcz Verb** | Party Verb | 21 reverbs de estudio: salas, halls, plates, muelles, shimmer, freeze |
| **Starcz Delay** | AIR Delay | Delays digital, ping-pong, cinta, analógico, dual, multi-tap, reverso y ambiente, más el AIR Delay original |
| **Drop Starcz** | Panner | Drop tune rápido con CAPO y MIX, 15 presets |
| **Synth Starcz** | Smart Harm | Synth de bajo que sigue lo que tocas, 3 bancos de sonido |
| **IR STARCZ** | IR / IR (1024) | Toca el IR entero (hasta 12 s) y ajusta el nivel solo |

En el selector de pedales, encima de Amp: los accesos **NAM A2 PRO** y **NAM LITE**, la pestaña **STARCZ** y **CUSTOM IR**. En la pantalla principal, **1 toque** enciende o apaga el pedal y **2 toques rápidos** abren su pantalla de controles.

## Novedades de la v13

### 8 pedales nuevos
Starcz Vintage, AO900, Core Drive, Heavy Dist, Chorus Pro, Sub Octaver, Analog Mod y Funk Filter (ver la tabla), cada uno con pantalla, portada y presets propios. La distorsión del bloque B Dist 7000 tiene motor nuevo, EQ corregido y nombre nuevo: **DARK 7000**.

### En el escenario
<img src="docs/v13/exp.png" alt="Aviso grande de EXP A y EXP B" width="640">

- **Niveles siempre visibles:** barra verde en el borde izquierdo (entrada) y dos barras finas naranjas en el derecho (salida, L y R). Por encima de −3 dB se ponen rojas.
- **Aviso grande de EXP A / EXP B:** al cambiar el pedal de expresión, la pantalla lo muestra durante 1 segundo, amarillo en A y rojo en B. Con EXP / BPM en OFF, no aparece.
- **Pantalla de bloqueo** con el arte de VENENO. Si ya usas una imagen tuya, se mantiene.

### NAM
- **Cambio de modelo más suave:** la rampa de volumen sigue desde donde estaba, y el primer modelo entra cruzándose con el sonido directo.
- **Modelos que no son de 48 kHz** (44,1, 88,2, 96 y 192 kHz) ahora suenan con los agudos correctos.
- **Espacios reutilizados:** quitar y poner pedales NAM ya no agota los espacios.
- En los modelos de 48 kHz el sonido es idéntico: comparado con 6 modelos, antes y después.

### Pedales Starcz
- **Starcz Delay:** AIR LEGACY ya no se repite para siempre con FEEDBACK y DUCK altos, y MODE abre en el modo que guardaste.
- **Starcz Comp:** los rigs hechos hasta la v12 mantienen el mismo sonido; KNEE por encima de 15 elige OPTO, FET, 3-BAND y PARALLEL.
- **Sub Octaver:** presets nivelados y el nuevo **Clean Sub**.
- **Menos chasquidos** al girar los botones.

### Gigboard
Primera versión pública para la **Gigboard**, con el mismo motor y los mismos pedales que la MX5, adaptados a su pantalla. La versión de prueba fue aprobada en una Gigboard real.

### Instalador y MX-Edit
Un instalador por equipo, en español, inglés y portugués, con los pasos por si falla la descarga oficial. **MX-Edit** reconoce la v13 y muestra los nombres de los 24 pedales.

## Lo que llegó en la v12

### BD DI V3 con motor nuevo
El BD DI V3 tiene un motor nuevo, con EQ y saturación más precisos. En V2 500 y V2 1000 (cab encendido), el error mediano de nivel respecto a las mediciones de referencia bajó de 1,1 dB a 0,07 dB. Medido en la MX5 con una interfaz de audio, la curva coincide con la del laboratorio (corte en 45 Hz, pico de presencia en 2,5 kHz). Los modos Raw y V1 siguen con el motor anterior.

### Drop Starcz
- El selector físico avanza **1 semitono por clic**, también con la pantalla del pedal abierta.
- **15 presets nuevos:** DROP −1 a −5, OCTAVA ABAJO, DJENT −2/−4, CAPO +2/+5/+7, OCTAVA ARRIBA, MIX OCTAVA ABAJO, MIX QUINTA y MIX OCTAVA ARRIBA. Reemplazan a los antiguos una sola vez, con copia de la base de datos.

### Pedales Starcz nuevos desde la v11
Boo Booster, Starcz Comp, Starcz ParaEQ, Starcz CalQ, Starcz Simple EQ, TS Starcz, Starcz Verb y Starcz Delay (ver la tabla), cada uno con pantalla, portada y presets propios.

### Correcciones
- El **selector físico** ahora mueve el control correcto en todas las pantallas de los pedales Starcz.
- **Starcz Delay:** el MODE avanza 1 modo por clic y las flechas de la pantalla ya no saltan modos.
- **Starcz CalQ, Comp y ParaEQ:** sin clic al encender y apagar.
- La **segunda copia de un pedal** ("X 2") también recibe el color de su categoría.
- El **footswitch** muestra BOO / BOO 2 para el Boo Booster.
- **Arranque más rápido** (la app abre en 6,8 s en vez de 9,6 s) y la cola del IR se mantiene entera en cada pedal.
- Pantallas nuevas de arranque y de actualización; portadas para todos los pedales, leídas de archivo.
- **MX-Edit** reconoce la v12 con los nombres Starcz.

## Historial de versiones

| Versión | Fecha | Qué llegó |
|---|---|---|
| **v13** | 01/2027 | Versión final: 8 pedales nuevos, DARK 7000, barras de nivel, aviso de EXP A/B, pantalla de bloqueo, Gigboard |
| **v12** | 21/12/2026 | Motor nuevo del BD DI V3, Drop con 1 semitono por clic y 15 presets, 8 pedales Starcz nuevos |
| **v11** | 13/12/2026 | NAM LITE (4 NAM por rig), LOW CUT, Tynder, afinador BASS, controles de escenario y pantallas nuevas |
| **v10** | 06/12/2026 | NAM A2 PRO, Drop y Synth Starcz, BD DI V3, B Dist 7000 vX, Bass Big Muffin, IR STARCZ y página 4 de Global Settings |
| **v9.1** | 20/11/2026 | Cambio de modelo sin silencio, primer Drop Starcz, IR largo, FULL y gate de −40 dB por defecto |
| **v8** | 20/11/2026 | NAM A2 Pro en su propio núcleo del procesador, presets neutros por nombre, instalador en PT, EN y ES |
| **v7** | 19/11/2026 | Menú y nombre NAM A2, pantalla de modelo con LITE/FULL, arte Starcz o de fábrica |
| **v6** | 15/11/2026 | Primera versión pública: NAM A2 Lite/Full, sincronización automática de modelos e instalador |

## Agradecimientos
Gracias a **@artfulhedge**, que probó la versión de **Gigboard** en un equipo real con informes detallados, y a **@tianseebas** por los comentarios en los issues y por probar la versión de **Pedalboard**, que saldrá cuando terminen esas pruebas.

Gracias también a todos los que pidieron funciones en los comentarios de YouTube.

## Global Settings página 4

<img src="docs/v13/pagina4.png" alt="Global Settings página 4" width="560">

Espacio interno y papelera, **EQUAL VOLUME**, **CALIBRATE DBU**, modelos NAM listos e IRs faltantes, carga por núcleo, temperatura, tiempo encendido, tensión de la fuente, cómo entrar en recovery e **idioma** (EN, PT, ES, FR). En la Gigboard esta página es propia, en inglés.

**Agregar modelos NAM:** en Global Settings, abre **USB Transfer**, copia los `.nam` a la carpeta `NAM` del disco de la MX5 y toca **Sync**. La app se reinicia una vez sola. No es un cuelgue: no apagues.

## MX-Edit (editor en PC)

Todos los paquetes traen **MX-Edit portátil**, sin instalar. Ejecuta antes el instalador: crea las portadas de los pedales, iguales a las del equipo. Después conecta el equipo por USB con el **USB Audio apagado** y abre `MX-Edit.exe`. En la Gigboard es una **beta** que todavía no se probó en un equipo real: haz antes una copia de tus rigs. Usa el que viene en el zip de la v13: los más antiguos no conocen los pedales nuevos. Fork del [MX-Edit de TicT4x](https://github.com/TicT4x/MX-Edit) (MIT): [pagueobaixista-afk/MX-Edit](https://github.com/pagueobaixista-afk/MX-Edit).

## Limitaciones conocidas

- **Límite de CPU:** con los 4 NAMs encendidos, los pedales pesados (**Synth Starcz**, **Drop Starcz** y **BD DI V3**) pueden entrecortar el sonido. Para usar los 4 NAMs, déjalos apagados.
- **ON PRESS** con mantener es experimental.
- **Starcz Verb:** el MODE solo cambia con las flechas de la pantalla, no con el selector físico. Usa la pantalla.
- El USB Audio en Windows necesita el driver de HeadRush. Con el USB Audio encendido, MX-Edit no se comunica con la MX5.
- Con más de 150 modelos NAM, algunos no quedan listos para el cambio instantáneo.
- El **tiempo de arranque y de carga** depende de cuántos archivos hay en la memoria de la MX5 (modelos NAM e IRs) y también de cuántos presets y rigs tienes. Cuanto más guardes, más tarda la MX5 en cargar.

## Fuentes y créditos

- [lolgab/headrush-nam-mod](https://github.com/lolgab/headrush-nam-mod): el mod NAM de HeadRush que fue la base de las versiones hasta la v12 (GPLv3).
- [tone-3000/nam-a2-engine](https://github.com/tone-3000/nam-a2-engine): motores A2 Lite/Full y SIMD (MIT).
- [sdatkinson/NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore): implementación de referencia de NAM (MIT).
- [HiFi-LoFi/FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): convolución del IR largo (MIT).
- MX5 Bridge 0.7 y MX-Edit de [TicT4x](https://github.com/TicT4x/MX-Edit) (MIT).
- En las primeras versiones: [SiulGalvan/Headrush-Forge-Patcher](https://github.com/SiulGalvan/Headrush-Forge-Patcher) (GPLv3) e [iosumurillo/GIGBOARD_NAM_AMP_PNG](https://github.com/iosumurillo/GIGBOARD_NAM_AMP_PNG) (GPLv3).

Proyecto comunitario independiente y no oficial, sin vínculo con inMusic/HeadRush. HeadRush, MX5, Gigboard y Pedalboard son marcas de inMusic y aparecen solo para identificar el equipo en el que funciona el proyecto.

## Licencia

GPLv3. Ver `LICENSE`. El código fuente de los binarios de la v13 está en [`motor/`](motor/LEIA-ME.md).

## Apoya el proyecto

El mod es gratis, hecho en mi tiempo libre y probado en ensayos y en el escenario. Si te ayudó, puedes apoyarlo en **[Buy Me a Coffee](https://buymeacoffee.com/johnstarcz)**. ¡Gracias! 🤘
