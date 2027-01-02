# MX5 VENENO v13: unofficial NAM firmware for HeadRush MX5 and Gigboard

**English** | [Português](README.pt-BR.md) | [Español](README.es.md)

**For bass and guitar.** Made by a bass player, with bass first in mind. NAM plays any `.nam` model, bass or guitar, and everything else on your HeadRush stays the same.

Modified firmware for the **HeadRush MX5** and **HeadRush Gigboard** (official 2.7). Current release: **v13**. It plays **NAM (Neural Amp Modeler)** models, up to **4 at the same time**, and adds 24 pedals of its own, its own screens, a tuner that reads low A and many fixes for playing live.

<img src="docs/v13/rig.png" alt="MX5 VENENO rig" width="640">

> **v13 is the final VENENO.** From here on only fixes, if something serious shows up. The Pedalboard version is still being tested.

> 💚 **[Buy Me a Coffee](https://buymeacoffee.com/johnstarcz).** The mod is free and will stay free. If it helps you, this is the way to support the project.

> **Warning.** Independent, unofficial community project, not affiliated with inMusic/HeadRush. Flashing modified firmware is at your own risk and may void your warranty. To go back to stock, flash the official 2.7 updater. **The Gigboard has no footswitch recovery mode: never interrupt an update.** If the MX5 does not boot, hold footswitches 1+2 while powering on and flash the official updater (2+3 erases your rigs).

## Download

Go to **[Releases](../../releases/latest)** and download the zip for **your** device:

| Device | File |
|---|---|
| HeadRush MX5 | **`MX5_VENENO_v13.zip`** (includes MX-Edit) |
| HeadRush Gigboard | **`GIGBOARD_VENENO_v13.zip`** (includes MX-Edit, beta) |
| HeadRush Pedalboard | not released yet, still in testing |

The zip contains only the project's own files: the **installer**, **MX-Edit**, a short read-me and the licenses. No HeadRush file is in the package. The names below are for the MX5; on the Gigboard, read `GIGBOARD` where it says `MX5`.

1. Extract the whole zip into a folder.
2. Double-click **`Instalar_MX5_VENENO_v13.exe`** (keep the `_internal` folder next to it). It downloads the **official** HeadRush MX5 2.7 updater from the inMusic website and builds v13 on your PC (1 to 3 minutes). If Windows warns you, click *More info* → *Run anyway*. The programs are not digitally signed, so some antivirus software may flag them; the SHA-256 of each zip is on the release page and the installer source is in `instalador/`. If the download fails, the installer shows the official link: download it with your browser and drag that zip onto the installer.
3. Next to the installer you get:
   - **`1_INSTALAR_MX5_VENENO_v13`**: the firmware, ready to flash;
   - **`2_RESTAURAR_ORIGINAL_2.7`**: the official updater, to go back to stock whenever you want;
   - **`MX-Edit\arte`**: the pedal covers for the editor.
4. Close Wave Link, your DAW, MX-Edit and other audio apps. On the MX5: **Global Settings → … → Firmware Update**. Wait for the update screen to show completely.
5. Open `FirmwareUpdater.exe` in `1_INSTALAR_MX5_VENENO_v13` and click **Instalar MX5 VENENO v13**. Do not disconnect until it finishes.

Your rigs and NAM models stay on the device. Coming from v12, v11 or v10, you can flash v13 on top. On the first boot it backs up its database and updates the mod presets; presets you edited stay as they are. Keep your own backup before updating anyway.

**Check your old rigs:** v13 uses 8 more factory pedals (Detune, Ten Freq EQ, AIR Filter, Shimmer, Multi Chorus, Reso Delay, Dyn Delay and the "EPB II Clean" amp). Rigs that used them will sound different.

## NAM engine from TONE3000
The NAM engine comes from TONE3000's open-source [nam-a2-engine](https://github.com/tone-3000/nam-a2-engine) (MIT license). v13 uses version 2.1.0, TONE3000's latest when this was published (January 2, 2027), and we checked that the MX5 sounds the same as official NAM.

## Stock 2.7 × VENENO v13

| | **Stock 2.7** | **VENENO v13** |
|---|---|---|
| NAM models | none | **up to 4 per rig** (2 NAM A2 PRO + 2 NAM LITE) |
| NAM model change | — | no silence and no click (~25 ms) |
| Mod pedals | — | **24** + long IR (drives, preamps, bass amp, compressor, EQs, modulation, reverb, delay, drop, synth) |
| Bass pedals | few | **BD DI V3** (new engine), **DARK 7000**, **Starcz Vintage**, **AO900**, **Core Drive**, **Heavy Dist**, **Sub Octaver**, **Funk Filter**, **Tynder**, **Bass Big Muffin**, **Boo Booster** |
| Compressor | Side Comp | **Starcz Comp**: 5 studio compressors in one |
| EQ | basic | **ParaEQ**, **CalQ** and **Simple EQ**, no clicks |
| Reverb / Delay | stock | **21 reverbs** and **studio delays** (tape, analog, multi-tap, reverse) |
| Drop Tune | slow attack, dull highs | **Drop Starcz**: fast attack, steady pitch to low A, CAPO and MIX |
| IR | only the first 43 ms, 48 kHz only | **whole IR (up to 12 s)**, 44.1 kHz accepted, level set automatically |
| Tuner | shows nothing on low A (A0) | **NORMAL** and **BASS** modes, BASS reads from A0 |
| Footswitch | acts on release, bumps change the rig | **ON PRESS** and **RIG HOLD** |
| Rig header | — | **EXP A/B and BPM** with tap tempo, and a large EXP A / EXP B notice when you switch |
| Levels on the rig screen | — | **input and output (L and R) always visible** |
| Lock screen | HeadRush logo | **VENENO art** (your own picture stays) |
| Boot | slower | app ready in **6.8 s** (was 9.6 s) |
| Screens | stock covers | **own covers and screens for every pedal** |
| Language | English | EN, **PT**, ES and FR |

The times and measurements are from the MX5. On the Gigboard the screens are in English only.

## What changes in practice

Everything here was measured on the MX5 itself or taken from the engine code.

### NAM: same sound as the official one, using less processor
![NAM: difference from official and time per block](docs/v13/porque/nam_en.png)

The mod was compared with the official NAM using the same model. The difference sits 123 to 126 dB below peak: rounding only, the sound is the same. Processing drops 28% on LITE and 37% on FULL, which is why up to 4 NAMs fit in one rig.

### Changing models in the middle of a song
![NAM model change: before and now](docs/v13/porque/troca_en.png)

Models are already loaded in memory. Turn the knob and the volume dips and comes back in about 25 ms, with no silence and no click.

### The whole IR, not just the start
![Long IR: what stock plays and what VENENO plays](docs/v13/porque/ir_en.png)

The stock MX5 plays only the first 43 ms of the file. VENENO plays the whole IR (up to 12 s), accepts 44.1 kHz files and sets the level by itself. The room and reverb in your IR finally show up.

### NAM gate that does not kill the note
![NAM gate: sustain kept and hiss](docs/v13/porque/gate_en.png)

At the −60 dB default the note keeps 95% of its sustain, and hiss with the bass silent drops from −59 to −95 dBFS.

## All the mod pedals
<img src="docs/v13/pedais.png" alt="All mod pedal covers" width="900">

Each mod pedal takes the place of a stock pedal that bass players rarely use. The stock Drop Tune and Anxiety OD V2 are still there, unchanged.

| Pedal | Replaces | What it does |
|---|---|---|
| **NAM A2 PRO** | 8-Bit Crush | Plays NAM models (amps, drives, DIs) with EQ, LOW CUT, BLEND and GATE |
| **NAM LITE** | Ring Mod | Light NAM: model, input and output. Up to 4 NAMs per rig |
| **BD DI V3** 🆕 engine | Pitch Delay | Classic bass DI preamp: warm, punchy, from clean to dirty |
| **DARK 7000** 🆕 engine | B Dist 7000 | Modern metal bass distortion with fixed 4-band EQ, ATTACK and GRUNT |
| **Starcz Vintage** 🆕 | Detune | Warm, vintage-voiced bass preamp: 4-band EQ with selectable mids and its own drive |
| **AO900** 🆕 | Amp "EPB II Clean" | High-gain bass amp that blends two drives (ALPHA and OMEGA), with compressor and 6-band EQ. 10 presets |
| **Core Drive** 🆕 | Ten Freq EQ | Modern bass drive with gate: SMOOTH, KING and TIGHT |
| **Heavy Dist** 🆕 | AIR Filter | Heavy distortion with clean blend: RAT, STACK and SAW |
| **Chorus Pro** 🆕 | Shimmer | Studio chorus that keeps the low end clean: 70s, STUDIO, TRI 80 and BASS |
| **Sub Octaver** 🆕 | Multi Chorus | One and two octaves down, CLASSIC or SYNTH, with dirt |
| **Analog Mod** 🆕 | Reso Delay | PHASER, VIBE, FLANGER and TREMOLO with the low end preserved |
| **Funk Filter** 🆕 | Dyn Delay | Envelope filter (auto-wah) for bass with drive |
| **Tynder** | Anxiety OD | Bass overdrive, TIGHT or RAW, 8 presets |
| **Bass Big Muffin** | Tri Fuzz | Thick bass fuzz with NORMAL, DRY and BASS BOOST |
| **TS Starcz** | Green JRC-OD | Green overdrive that keeps the bass low end |
| **Boo Booster** | White Boost | From clean boost to tube DI on one GAIN knob |
| **Starcz Comp** | Side Comp | 5 studio compressors in one (VCA, Opto, FET, 3-band, parallel). KNEE also stores the TYPE: adjust both on the pedal screen |
| **Starcz ParaEQ** | Para EQ | Studio parametric EQ, no clicks when sweeping |
| **Starcz CalQ** | Graphic EQ | 5-band graphic EQ in the style of the classic bass amps |
| **Starcz Simple EQ** | Bass EQ | One-band EQ from 40 Hz to 5 kHz; becomes a shelf at both ends |
| **Starcz Verb** | Party Verb | 21 studio reverbs: rooms, halls, plates, springs, shimmer, freeze |
| **Starcz Delay** | AIR Delay | Digital, ping-pong, tape, analog, dual, multi-tap, reverse and ambient delays, plus the original AIR Delay |
| **Drop Starcz** | Panner | Fast drop tune with CAPO and MIX, 15 presets |
| **Synth Starcz** | Smart Harm | Bass synth that follows what you play, 3 sound banks |
| **IR STARCZ** | IR / IR (1024) | Plays the whole IR (up to 12 s) and sets the level automatically |

In the pedal selector, above Amp: the **NAM A2 PRO** and **NAM LITE** shortcuts, the **STARCZ** tab and **CUSTOM IR**. On the main screen, **1 tap** turns a pedal on or off and **2 quick taps** open its control screen.

## What's new in v13

### 8 new pedals
Starcz Vintage, AO900, Core Drive, Heavy Dist, Chorus Pro, Sub Octaver, Analog Mod and Funk Filter (see the table above), each with its own screen, cover and presets. The distortion in the B Dist 7000 block got a new engine, a fixed EQ and a new name: **DARK 7000**.

### On stage
<img src="docs/v13/exp.png" alt="Large EXP A and EXP B notice" width="640">

- **Levels always visible:** green bar on the left edge (input), two thin orange bars on the right edge (output, L and R). Above −3 dB they turn red.
- **Large EXP A / EXP B notice:** switch the expression pedal and the screen shows it for 1 second, yellow for A and red for B. With EXP / BPM set to OFF it does not appear.
- **Lock screen** with the VENENO art. If you already use your own picture, it stays.

### NAM
- **Smoother model change:** the volume ramp picks up from where it was, and the first model fades in over the direct sound.
- **Models that are not 48 kHz** (44.1, 88.2, 96 and 192 kHz) now play with the correct highs.
- **Reused slots:** removing and adding NAM pedals no longer runs out of slots.
- For 48 kHz models the sound is identical: compared with 6 models, before and after.

### Starcz pedals
- **Starcz Delay:** AIR LEGACY no longer repeats forever with FEEDBACK and DUCK high, and MODE opens on the mode you saved.
- **Starcz Comp:** rigs made up to v12 keep the same sound; KNEE above 15 selects OPTO, FET, 3-BAND and PARALLEL.
- **Sub Octaver:** presets leveled, plus the new **Clean Sub**.
- **Fewer pops** when turning knobs.

### Gigboard
First public release for the **Gigboard**, with the same engine and pedals as the MX5, adapted to its screen. The test version was approved on a real Gigboard.

### Installer and MX-Edit
One installer per device, in English, Portuguese and Spanish, with clear steps if the official download fails. **MX-Edit** recognizes v13 and shows all 24 pedal names.

## What came in v12

### BD DI V3 with a new engine
The BD DI V3 got a new engine, with more accurate EQ and saturation. In V2 500 and V2 1000 (cab on), the median level error against the reference measurements fell from 1.1 dB to 0.07 dB. Measured on the MX5 through an audio interface, the curve matches the lab (notch at 45 Hz, presence peak at 2.5 kHz). The Raw and V1 modes keep the previous engine.

### Drop Starcz
- The hardware encoder moves **1 semitone per click**, also with the pedal screen open.
- **15 new presets:** DROP −1 to −5, OCTAVE DOWN, DJENT −2/−4, CAPO +2/+5/+7, OCTAVE UP, MIX OCTAVE DOWN, MIX FIFTH and MIX OCTAVE UP. They replace the old ones once, with a database backup.

### New Starcz pedals since v11
Boo Booster, Starcz Comp, Starcz ParaEQ, Starcz CalQ, Starcz Simple EQ, TS Starcz, Starcz Verb and Starcz Delay (see the table above), each with its own screen, cover and presets.

### Fixes
- **Hardware encoder** now moves the right control on every Starcz pedal screen.
- **Starcz Delay:** MODE moves 1 mode per click, and the on-screen arrows no longer skip modes.
- **Starcz CalQ, Comp and ParaEQ:** no click when switching on or off.
- **Second copy of a pedal** ("X 2") gets its category color too.
- **Footswitch** shows BOO / BOO 2 for the Boo Booster.
- **Faster boot** (the app starts in 6.8 s instead of 9.6 s) and the whole IR tail is kept per pedal.
- New boot and update screens; covers for every pedal, loaded from files.
- **MX-Edit** recognizes v12 with the Starcz names.

## Version history

| Version | Date | What arrived |
|---|---|---|
| **v13** | 01/2027 | Final version: 8 new pedals, DARK 7000, level bars, EXP A/B notice, lock screen, Gigboard |
| **v12** | 21/12/2026 | New BD DI V3 engine, Drop 1 semitone per click and 15 presets, 8 new Starcz pedals |
| **v11** | 13/12/2026 | NAM LITE (4 NAMs per rig), LOW CUT, Tynder, BASS tuner, stage controls and new screens |
| **v10** | 06/12/2026 | NAM A2 PRO, Drop and Synth Starcz, BD DI V3, B Dist 7000 vX, Bass Big Muffin, IR STARCZ and Global Settings page 4 |
| **v9.1** | 20/11/2026 | Model change without silence, first Drop Starcz, long IR, FULL and −40 dB gate by default |
| **v8** | 20/11/2026 | NAM A2 Pro on its own processor core, neutral presets by name, installer in PT, EN and ES |
| **v7** | 19/11/2026 | NAM A2 menu and name, model screen with LITE/FULL, Starcz or stock art |
| **v6** | 15/11/2026 | First public version: NAM A2 Lite/Full, automatic model sync and installer |

## Thanks
Thanks to **@artfulhedge**, who tested the **Gigboard** version on real hardware with detailed reports, and to **@tianseebas** for the feedback in the issues and for testing the **Pedalboard** version, which comes out when those tests are done.

Thanks also to everyone who asked for features in the YouTube comments.

## Global Settings page 4

<img src="docs/v13/pagina4.png" alt="Global Settings page 4" width="560">

Internal space and trash, **EQUAL VOLUME**, **CALIBRATE DBU**, NAM models ready and missing IRs, per-core load, temperature, uptime, supply voltage, how to enter recovery and **language** (EN, PT, ES, FR). The Gigboard has its own version of this page, in English.

**Adding NAM models:** in Global Settings, open **USB Transfer**, copy the `.nam` files to the `NAM` folder on the MX5 drive and tap **Sync**. The app restarts once by itself. It is not a crash: do not power off.

## MX-Edit (PC editor)

Every package includes **portable MX-Edit**, no install needed. Run the installer first: it creates the pedal covers, the same ones the device shows. Then connect the device over USB with **USB Audio off** and open `MX-Edit.exe`. On the Gigboard it is a **beta** that has not been tried on real hardware yet: back up your rigs first. Use the one in the v13 zip: older builds do not know the new pedals. Fork of [TicT4x's MX-Edit](https://github.com/TicT4x/MX-Edit) (MIT): [pagueobaixista-afk/MX-Edit](https://github.com/pagueobaixista-afk/MX-Edit).

## Known limitations

- **CPU limit:** with all 4 NAMs on, the heavy pedals (**Synth Starcz**, **Drop Starcz** and **BD DI V3**) can make the sound choppy. To use all 4 NAMs, keep those off.
- **ON PRESS** with hold is experimental.
- **Starcz Verb:** MODE changes only with the on-screen arrows, not with the hardware encoder. Use the screen.
- USB Audio on Windows needs the HeadRush driver. While USB Audio is on, MX-Edit cannot talk to the MX5.
- Above 150 NAM models, some models are not ready for instant switching.
- **Boot and loading time** depend on how many files are in the MX5 memory (NAM models and IRs) and also on how many presets and rigs you have. The more you keep, the longer the MX5 takes to load.

## Sources and credits

- [lolgab/headrush-nam-mod](https://github.com/lolgab/headrush-nam-mod): the HeadRush NAM mod that versions up to v12 were based on (GPLv3).
- [tone-3000/nam-a2-engine](https://github.com/tone-3000/nam-a2-engine): A2 Lite/Full and SIMD engines (MIT).
- [sdatkinson/NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore): NAM reference implementation (MIT).
- [HiFi-LoFi/FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): convolution for the long IR (MIT).
- MX5 Bridge 0.7 and MX-Edit by [TicT4x](https://github.com/TicT4x/MX-Edit) (MIT).
- In the first versions: [SiulGalvan/Headrush-Forge-Patcher](https://github.com/SiulGalvan/Headrush-Forge-Patcher) (GPLv3) and [iosumurillo/GIGBOARD_NAM_AMP_PNG](https://github.com/iosumurillo/GIGBOARD_NAM_AMP_PNG) (GPLv3).

Independent, unofficial community project, not affiliated with inMusic/HeadRush. HeadRush, MX5, Gigboard and Pedalboard are trademarks of inMusic and are mentioned only to identify the hardware this project works with.

## License

GPLv3. See `LICENSE`. The source code of the v13 binaries is in [`motor/`](motor/LEIA-ME.md).

## Support the project

The mod is free, made in my free time and tested at rehearsals and on stage. If it helped you, you can support it at **[Buy Me a Coffee](https://buymeacoffee.com/johnstarcz)**. Thank you! 🤘
