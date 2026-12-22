<!-- MX5 VENENO (MX5 NAM A2) - mod comunitario no oficial por @JOHNSTARCZ (Starcz), 2026. Ver AVISO_IA.md. -->
# MX5 VENENO v12 — HeadRush MX5 con 4 NAMs, 17 pedales del mod y pantallas propias

[English](README.md) | [Português](README.pt-BR.md) | **Español**

**Para bajo y guitarra.** Hecho por un bajista, pensado primero en el bajo. El NAM toca cualquier modelo `.nam`, de bajo o de guitarra, y el resto de la MX5 sigue igual.

Firmware modificado para la **HeadRush MX5 (2.7)**. Toca modelos **NAM (Neural Amp Modeler)**, hasta **4 a la vez**, y trae 17 pedales propios, pantallas propias, un afinador que lee el La grave y muchas correcciones para tocar en vivo.

<img src="docs/v12/rig.png" alt="Rig de la MX5 VENENO" width="640">

> 💚 **[Patreon](https://www.patreon.com/johnstarcz).** El mod es gratis y seguirá siendo gratis. La idea es renovar todo el sistema de la MX5 hasta 2027: pedales, pantallas y motores. Ese trabajo se hace con IAs de pago, y Patreon es lo que las paga para que la renovación no se detenga.

> **Aviso.** Firmware no oficial, sin relación con HeadRush/inMusic. Grabar firmware modificado es bajo tu propio riesgo y puede anular la garantía. Para volver al original, graba el actualizador oficial 2.7. Si la MX5 no enciende, mantén los footswitches 1+2 al encender y graba el actualizador oficial (2+3 borra tus rigs).

## Descarga

Entra en **[Releases](../../releases/latest)** y descarga **`MX5_VENENO_v12.zip`**. La v11 y la v10 siguen en Releases.

El zip solo tiene archivos del proyecto: el **instalador**, **MX-Edit** y un léeme corto. Ningún archivo de HeadRush viene en el paquete.

1. Extrae todo el zip en una carpeta.
2. Haz doble clic en **`Instalar_MX5_VENENO_v12.exe`** (deja la carpeta `_internal` al lado). Descarga el actualizador **oficial** HeadRush MX5 2.7 del sitio de inMusic y arma la v12 en tu PC (1 a 3 minutos). Si Windows avisa, haz clic en *Más información* → *Ejecutar de todas formas*.
3. Junto al instalador aparecen:
   - **`1_INSTALAR_MX5_VENENO_v12`**: el firmware, listo para grabar;
   - **`2_RESTAURAR_ORIGINAL_2.7`**: el actualizador oficial, para volver al original cuando quieras;
   - **`MX-Edit\arte`**: las portadas de los pedales para el editor.
4. Cierra Wave Link, tu DAW, MX-Edit y otros programas de audio. En la MX5: **Global Settings → … → Firmware Update**. Espera a que la pantalla de actualización aparezca completa.
5. Abre `FirmwareUpdater.exe` en `1_INSTALAR_MX5_VENENO_v12` y haz clic en **Instalar MX5 VENENO v12**. No desconectes hasta que termine.

Tus rigs y modelos NAM se quedan en la MX5. Si vienes de la v11 o la v10, puedes grabar la v12 encima. En el primer arranque la MX5 hace una copia de la base de datos y cambia los presets antiguos del Drop Starcz por los 15 nuevos. Aun así, haz tu copia de seguridad antes de actualizar.

## NAM siempre actualizado
El motor de NAM viene de [nam-a2-engine](https://github.com/tone-3000/nam-a2-engine), el código abierto de TONE3000 (licencia MIT). Cuando TONE3000 publica mejoras en GitHub, las traemos al mod y comprobamos que la MX5 siga sonando igual que el NAM oficial.

## MX5 2.7 de fábrica × MX5 VENENO v12

| | **Fábrica 2.7** | **VENENO v12** |
|---|---|---|
| Modelos NAM | ninguno | **hasta 4 por rig** (2 NAM A2 PRO + 2 NAM LITE) |
| Cambio de modelo NAM | — | sin silencio y sin clic (~25 ms) |
| Pedales del mod | — | **17** (drives, preamps, compresor, EQs, reverb, delay, drop, synth, IR) |
| Pedales de bajo | pocos | **BD DI V3** (motor nuevo), **B Dist 7000 vX**, **Tynder**, **Bass Big Muffin**, **Boo Booster** |
| Compresor | Side Comp | **Starcz Comp**: 5 compresores de estudio en uno |
| EQ | básico | **ParaEQ**, **CalQ** y **Bass EQ** (inclinación), sin clics |
| Reverb / Delay | de fábrica | **21 reverbs** y **delays de estudio** (cinta, analógico, multi-tap, reverso) |
| Drop Tune | ataque lento, agudos apagados | **Drop Starcz**: ataque rápido, afinación firme hasta el La grave, CAPO y MIX |
| IR | solo los primeros 43 ms, solo 48 kHz | **IR entero (hasta 12 s)**, acepta 44,1 kHz, nivel automático |
| Afinador | no muestra el La grave (A0) | modos **NORMAL** y **BASS**, el BASS lee desde A0 |
| Footswitch | actúa al soltar, un golpe cambia el rig | **ON PRESS** y **RIG HOLD** |
| Cabecera del rig | — | **EXP A/B y BPM** con tap tempo en pantalla |
| Arranque | más lento | app lista en **6,8 s** (antes 9,6 s) |
| Pantallas | portadas de fábrica | **portadas y pantallas propias en todos los pedales** |
| Idioma | inglés | EN, **PT**, ES y FR |

## Por qué VENENO es bueno

Todo esto se midió en la propia MX5 o se tomó del código del motor.

### NAM: el mismo sonido que el oficial, con menos procesador
![NAM: diferencia con el oficial y tiempo por bloque](docs/v12/porque/nam_es.png)

El mod se comparó con el NAM oficial usando el mismo modelo. La diferencia queda 123 a 126 dB por debajo del pico: es solo redondeo, el sonido es el mismo. Y el procesamiento baja 28% en LITE y 37% en FULL, por eso caben hasta 4 NAM en un rig.

### Cambiar de modelo en medio de la canción
![Cambio de modelo NAM: antes y ahora](docs/v12/porque/troca_es.png)

Los modelos ya están listos en la memoria. Al girar el botón, el volumen baja y vuelve en unos 25 ms, sin silencio y sin chasquido.

### El IR entero, no solo el comienzo
![IR largo: lo que toca de fábrica y lo que toca VENENO](docs/v12/porque/ir_es.png)

La MX5 de fábrica toca solo los primeros 43 ms del archivo. VENENO toca el IR entero (hasta 12 s), acepta archivos de 44,1 kHz y ajusta el volumen solo. La sala y la reverb del IR por fin aparecen.

### Gate del NAM sin matar la nota
![Gate del NAM: sustain y ruido](docs/v12/porque/gate_es.png)

Con el valor por defecto de −60 dB la nota mantiene el 95% del sustain y el ruido, con el bajo quieto, baja de −59 a −95 dBFS.

## Todos los pedales del mod
<img src="docs/v12/pedais.png" alt="Portadas de todos los pedales del mod" width="900">

La idea es llevar los pedales de la MX5 al nivel de los efectos modernos y quitarle el polvo a la MX5. Cada pedal del mod ocupa el lugar de un pedal de fábrica poco usado en el bajo. El Drop Tune y el Anxiety OD V2 de fábrica siguen ahí, sin cambios.

| Pedal | En lugar de | Qué hace |
|---|---|---|
| **NAM A2 PRO** | 8-Bit Crush | Toca modelos NAM (amps, drives, DIs) con EQ, LOW CUT, BLEND y GATE |
| **NAM LITE** | Ring Mod | NAM ligero: modelo, entrada y salida. Hasta 4 NAMs por rig |
| **BD DI V3** 🆕 motor | Pitch Delay | Preamp DI clásico de bajo: cálido, con pegada, de limpio a sucio |
| **B Dist 7000 vX** | B Dist 7000 | Distorsión de bajo de metal moderno, 12 presets |
| **Tynder** | Anxiety OD | Overdrive de bajo, TIGHT o RAW, 8 presets |
| **Bass Big Muffin** | Tri Fuzz | Fuzz gordo de bajo con NORMAL, DRY y BASS BOOST |
| **TS Starcz** | Green JRC-OD | Overdrive verde que conserva el grave del bajo |
| **Boo Booster** | White Boost | Del boost limpio al DI a válvulas en un solo knob de GAIN |
| **Starcz Comp** | Side Comp | 5 compresores de estudio en uno (VCA, Opto, FET, 3 bandas, paralelo) |
| **Starcz ParaEQ** | Para EQ | EQ paramétrico de estudio, sin clics al barrer |
| **Starcz CalQ** | Graphic EQ | EQ gráfico de 5 bandas al estilo de los amps clásicos |
| **Starcz Bass EQ** | Bass EQ | EQ de inclinación de 1 knob: más oscuro o más brillante en un movimiento |
| **Starcz Verb** | Party Verb | 21 reverbs de estudio: salas, halls, plates, muelles, shimmer, freeze |
| **Starcz Delay** | AIR Delay | Delays digital, cinta, analógico, dual, multi-tap, reverso y ambiente |
| **Drop Starcz** | Panner | Drop tune rápido con CAPO y MIX, 15 presets |
| **Synth Starcz** | Smart Harm | Synth de bajo que sigue lo que tocas, 3 bancos de sonido |
| **IR STARCZ** | IR / IR (1024) | Toca el IR entero (hasta 12 s) y ajusta el nivel solo |

En el selector de pedales, encima de Amp: los accesos **NAM A2 PRO** y **NAM LITE**, la pestaña **STARCZ** y **CUSTOM IR**. En la pantalla principal, **1 toque** enciende o apaga el pedal y **2 toques rápidos** abren su pantalla de controles.

## Novedades de la v12

### BD DI V3 con motor nuevo
El BD DI V3 tiene un motor nuevo, comparado con un plugin de preamp de bajo de referencia. En V2 500 y V2 1000 (cab encendido), la curva de EQ y la saturación siguen la referencia: error mediano de nivel de 0,07 dB, contra 1,1 dB del motor anterior. Medido en la MX5 con una interfaz de audio, la curva coincide con la del laboratorio (corte en 45 Hz, pico de presencia en 2,5 kHz). Los modos Raw y V1 siguen con el motor anterior.

### Drop Starcz
- El selector físico avanza **1 semitono por clic**, también con la pantalla del pedal abierta.
- **15 presets nuevos:** DROP −1 a −5, OCTAVA ABAJO, DJENT −2/−4, CAPO +2/+5/+7, OCTAVA ARRIBA, MIX OCTAVA ABAJO, MIX QUINTA y MIX OCTAVA ARRIBA. Reemplazan a los antiguos una sola vez, con copia de la base de datos.

### Pedales Starcz nuevos desde la v11
Boo Booster, Starcz Comp, Starcz ParaEQ, Starcz CalQ, Starcz Bass EQ, TS Starcz, Starcz Verb y Starcz Delay (ver la tabla), cada uno con pantalla, portada y presets propios.

### Correcciones
- El **selector físico** ahora mueve el control correcto en todas las pantallas de los pedales Starcz.
- **Starcz Delay:** el MODE avanza 1 modo por clic y las flechas de la pantalla ya no saltan modos.
- **Starcz CalQ, Comp y ParaEQ:** sin clic al encender y apagar.
- La **segunda copia de un pedal** ("X 2") también recibe el color de su categoría.
- El **footswitch** muestra BOO / BOO 2 para el Boo Booster.
- **Arranque más rápido** (la app abre en 6,8 s en vez de 9,6 s) y la cola del IR se mantiene entera en cada pedal.
- Pantallas nuevas de arranque y de actualización; portadas para todos los pedales, leídas de archivo.
- **MX-Edit** reconoce la v12 con los nombres Starcz.

## Lo que viene en la v13 (adelanto)
- **DARK 7000:** el B Dist 7000 vX con motor nuevo y EQ corregido.
- **AO900** en el amp "EPB II Clean": un amp de bajo basado en el Alpha Omega 900, con pantalla y presets propios.
- **Starcz Vintage** en el bloque Detune: preamp de bajo estilo Vintage Ultra, con pantalla propia.

## Historial de versiones

| Versión | Fecha | Qué llegó |
|---|---|---|
| **v12** | 21/12/2026 | Motor nuevo del BD DI V3, Drop con 1 semitono por clic y 15 presets, 8 pedales Starcz nuevos |
| **v11** | 13/12/2026 | NAM LITE (4 NAM por rig), LOW CUT, Tynder, afinador BASS, controles de escenario y pantallas nuevas |
| **v10** | 06/12/2026 | NAM A2 PRO, Drop y Synth Starcz, BD DI V3, B Dist 7000 vX, Bass Big Muffin, IR STARCZ y página 4 de Global Settings |
| **v9.1** | 20/11/2026 | Cambio de modelo sin silencio, primer Drop Starcz, IR largo, FULL y gate de −40 dB por defecto |
| **v8** | 20/11/2026 | NAM A2 Pro en su propio núcleo del procesador, presets neutros por nombre, instalador en PT, EN y ES |
| **v7** | 19/11/2026 | Menú y nombre NAM A2, pantalla de modelo con LITE/FULL, arte Starcz o de fábrica |
| **v6** | 15/11/2026 | Primera versión pública: NAM A2 Lite/Full, sincronización automática de modelos e instalador |

## Agradecimientos
Gracias a **@tianseebas** por los comentarios en los issues y por probar la versión de **Pedalboard**. Si todo sale bien, estará disponible pronto.

Gracias también a todos los que pidieron funciones en los comentarios de YouTube.

## Global Settings página 4

<img src="docs/v12/pagina4.png" alt="Global Settings página 4" width="560">

Espacio interno y papelera, **EQUAL VOLUME**, **CALIBRATE DBU**, modelos NAM listos e IRs faltantes, carga por núcleo, temperatura, tiempo encendido, tensión de la fuente, cómo entrar en recovery e **idioma** (EN, PT, ES, FR).

**Agregar modelos NAM:** en Global Settings, abre **USB Transfer**, copia los `.nam` a la carpeta `NAM` del disco de la MX5 y toca **Sync**. La app se reinicia una vez sola. No es un cuelgue: no apagues.

## MX-Edit (editor en PC)

El paquete trae **MX-Edit portátil**, sin instalar. Conecta la MX5 por USB con el **USB Audio apagado** y abre `MX-Edit.exe`. Fork del [MX-Edit de TicT4x](https://github.com/TicT4x/MX-Edit) (MIT): [pagueobaixista-afk/MX-Edit](https://github.com/pagueobaixista-afk/MX-Edit).

## Limitaciones conocidas

- **Límite de CPU:** con los 4 NAMs encendidos, los pedales pesados (**Synth Starcz**, **Drop Starcz** y **BD DI V3**) pueden entrecortar el sonido. Para usar los 4 NAMs, déjalos apagados.
- **ON PRESS** con mantener es experimental.
- **Starcz Verb:** el MODE solo cambia con las flechas de la pantalla, no con el selector físico. Algunos controles de los pedales Starcz nuevos todavía pueden no seguir el selector. Usa la pantalla; se corregirá en la v13.
- El USB Audio en Windows necesita el driver de HeadRush. Con el USB Audio encendido, MX-Edit no se comunica con la MX5.
- Con más de 150 modelos NAM, algunos no quedan listos para el cambio instantáneo.
- El **tiempo de arranque y de carga** depende de cuántos archivos hay en la memoria de la MX5 (modelos NAM e IRs) y también de cuántos presets y rigs tienes. Cuanto más guardes, más tarda la MX5 en cargar.

## Hecho con

Idea, pruebas y sonido por @JOHNSTARCZ. Código escrito junto con IAs colaboradoras: **Claude** (Anthropic), **Codex** (OpenAI) y **Antigravity** (Google).

## Fuentes y créditos

- [lolgab/headrush-nam-mod](https://github.com/lolgab/headrush-nam-mod): el mod NAM de HeadRush en el que se basa (GPLv3).
- [tone-3000/nam-a2-engine](https://github.com/tone-3000/nam-a2-engine): motores A2 Lite/Full y SIMD (MIT).
- [sdatkinson/NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore): implementación de referencia de NAM (MIT).
- [HiFi-LoFi/FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): convolución del IR largo (MIT).
- MX5 Bridge 0.7 y MX-Edit de [TicT4x](https://github.com/TicT4x/MX-Edit) (MIT).
- En las primeras versiones: [SiulGalvan/Headrush-Forge-Patcher](https://github.com/SiulGalvan/Headrush-Forge-Patcher) (GPLv3) e [iosumurillo/GIGBOARD_NAM_AMP_PNG](https://github.com/iosumurillo/GIGBOARD_NAM_AMP_PNG) (GPLv3).

HeadRush y MX5 son marcas de inMusic. Los demás nombres de productos son marcas de sus dueños y aparecen solo como referencia de estilo. Este proyecto no tiene relación con ninguno de ellos.

## Licencia

GPLv3, como derivado de headrush-nam-mod. Ver `LICENSE`. Estudia y aprovecha con crédito al autor; no copies de forma abusiva ([AVISO_IA.md](AVISO_IA.md)).

## Apoya el proyecto

El mod es gratis. Se hace en mi tiempo libre, se prueba en ensayos y en el escenario, y el código se escribe con IAs de pago. Si te ayudó y quieres que la renovación siga hasta 2027, el **[Patreon](https://www.patreon.com/johnstarcz)** paga esas IAs. ¡Gracias! 🤘