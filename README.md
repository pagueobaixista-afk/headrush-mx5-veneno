<!-- MX5 VENENO (MX5 NAM A2) - unofficial community mod by @JOHNSTARCZ (Starcz), 2026. See AVISO_IA.md. -->
# MX5 VENENO v12 — HeadRush MX5 with 4 NAMs, 17 mod pedals and its own screens

**English** | [Português](README.pt-BR.md) | [Español](README.es.md)

**For bass and guitar.** Made by a bass player, with bass first in mind. NAM plays any `.nam` model, bass or guitar, and everything else on the MX5 stays the same.

Modified firmware for the **HeadRush MX5 (2.7)**. It plays **NAM (Neural Amp Modeler)** models, up to **4 at the same time**, and adds 17 pedals of its own, its own screens, a tuner that reads low A and many fixes for playing live.

<img src="docs/v12/rig.png" alt="MX5 VENENO rig" width="640">

> 💚 **[Patreon](https://www.patreon.com/johnstarcz).** The mod is free and will stay free. The plan is to renew the whole MX5 system by 2027: pedals, screens and engines. That work is done with paid AI tools, and Patreon is what pays for them, so the renewal does not stop.

> **Warning.** Unofficial firmware, not affiliated with HeadRush/inMusic. Flashing modified firmware is at your own risk and may void your warranty. To go back to stock, flash the official 2.7 updater. If the MX5 does not boot, hold footswitches 1+2 while powering on and flash the official updater (2+3 erases your rigs).

## Download

Go to **[Releases](../../releases/latest)** and download **`MX5_VENENO_v12.zip`**. v11 and v10 are still available in Releases.

The zip contains only the project's own files: the **installer**, **MX-Edit** and a short read-me. No HeadRush file is in the package.

1. Extract the whole zip into a folder.
2. Double-click **`Instalar_MX5_VENENO_v12.exe`** (keep the `_internal` folder next to it). It downloads the **official** HeadRush MX5 2.7 updater from the inMusic website and builds v12 on your PC (1 to 3 minutes). If Windows warns you, click *More info* → *Run anyway*.
3. Next to the installer you get:
   - **`1_INSTALAR_MX5_VENENO_v12`**: the firmware, ready to flash;
   - **`2_RESTAURAR_ORIGINAL_2.7`**: the official updater, to go back to stock whenever you want;
   - **`MX-Edit\arte`**: the pedal covers for the editor.
4. Close Wave Link, your DAW, MX-Edit and other audio apps. On the MX5: **Global Settings → … → Firmware Update**. Wait for the update screen to show completely.
5. Open `FirmwareUpdater.exe` in `1_INSTALAR_MX5_VENENO_v12` and click **Instalar MX5 VENENO v12**. Do not disconnect until it finishes.

Your rigs and NAM models stay on the MX5. Coming from v11 or v10, you can flash v12 on top. On the first boot the MX5 backs up its database and replaces the old Drop Starcz presets with the 15 new ones. Keep your own backup before updating anyway.

## Always up to date with NAM
The NAM engine comes from TONE3000's open-source [nam-a2-engine](https://github.com/tone-3000/nam-a2-engine) (MIT license). When TONE3000 publishes improvements on GitHub, we bring them to the mod and check that the MX5 still sounds the same as official NAM.

## Stock MX5 2.7 × MX5 VENENO v12

| | **Stock 2.7** | **VENENO v12** |
|---|---|---|
| NAM models | none | **up to 4 per rig** (2 NAM A2 PRO + 2 NAM LITE) |
| NAM model change | — | no silence and no click (~25 ms) |
| Mod pedals | — | **17** (drives, preamps, compressor, EQs, reverb, delay, drop, synth, IR) |
| Bass pedals | few | **BD DI V3** (new engine), **B Dist 7000 vX**, **Tynder**, **Bass Big Muffin**, **Boo Booster** |
| Compressor | Side Comp | **Starcz Comp**: 5 studio compressors in one |
| EQ | basic | **ParaEQ**, **CalQ** and **Bass EQ** (tilt), no clicks |
| Reverb / Delay | stock | **21 reverbs** and **studio delays** (tape, analog, multi-tap, reverse) |
| Drop Tune | slow attack, dull highs | **Drop Starcz**: fast attack, steady pitch to low A, CAPO and MIX |
| IR | only the first 43 ms, 48 kHz only | **whole IR (up to 12 s)**, 44.1 kHz accepted, level set automatically |
| Tuner | shows nothing on low A (A0) | **NORMAL** and **BASS** modes, BASS reads from A0 |
| Footswitch | acts on release, bumps change the rig | **ON PRESS** and **RIG HOLD** |
| Rig header | — | **EXP A/B and BPM** with tap tempo on screen |
| Boot | slower | app ready in **6.8 s** (was 9.6 s) |
| Screens | stock covers | **own covers and screens for every pedal** |
| Language | English | EN, **PT**, ES and FR |

## Why VENENO is good

Everything here was measured on the MX5 itself or taken from the engine code.

### NAM: same sound as the official one, using less processor
![NAM: difference from official and time per block](docs/v12/porque/nam_en.png)

The mod was compared with the official NAM using the same model. The difference sits 123 to 126 dB below peak: rounding only, the sound is the same. Processing drops 28% on LITE and 37% on FULL, which is why up to 4 NAMs fit in one rig.

### Changing models in the middle of a song
![NAM model change: before and now](docs/v12/porque/troca_en.png)

Models are already loaded in memory. Turn the knob and the volume dips and comes back in about 25 ms, with no silence and no click.

### The whole IR, not just the start
![Long IR: what stock plays and what VENENO plays](docs/v12/porque/ir_en.png)

The stock MX5 plays only the first 43 ms of the file. VENENO plays the whole IR (up to 12 s), accepts 44.1 kHz files and sets the level by itself. The room and reverb in your IR finally show up.

### NAM gate that does not kill the note
![NAM gate: sustain kept and hiss](docs/v12/porque/gate_en.png)

At the −60 dB default the note keeps 95% of its sustain, and hiss with the bass silent drops from −59 to −95 dBFS.

## All the mod pedals
<img src="docs/v12/pedais.png" alt="All mod pedal covers" width="900">

The goal is to bring the MX5 pedals up to the level of modern effects and dust off the MX5. Each mod pedal takes the place of a stock pedal that bass players rarely use. The stock Drop Tune and Anxiety OD V2 are still there, unchanged.

| Pedal | Replaces | What it does |
|---|---|---|
| **NAM A2 PRO** | 8-Bit Crush | Plays NAM models (amps, drives, DIs) with EQ, LOW CUT, BLEND and GATE |
| **NAM LITE** | Ring Mod | Light NAM: model, input and output. Up to 4 NAMs per rig |
| **BD DI V3** 🆕 engine | Pitch Delay | Classic bass DI preamp: warm, punchy, from clean to dirty |
| **B Dist 7000 vX** | B Dist 7000 | Modern metal bass distortion, 12 presets |
| **Tynder** | Anxiety OD | Bass overdrive, TIGHT or RAW, 8 presets |
| **Bass Big Muffin** | Tri Fuzz | Thick bass fuzz with NORMAL, DRY and BASS BOOST |
| **TS Starcz** | Green JRC-OD | Green overdrive that keeps the bass low end |
| **Boo Booster** | White Boost | From clean boost to tube DI on one GAIN knob |
| **Starcz Comp** | Side Comp | 5 studio compressors in one (VCA, Opto, FET, 3-band, parallel) |
| **Starcz ParaEQ** | Para EQ | Studio parametric EQ, no clicks when sweeping |
| **Starcz CalQ** | Graphic EQ | 5-band graphic EQ in the style of the classic bass amps |
| **Starcz Bass EQ** | Bass EQ | One-knob tilt EQ: darker or brighter in one move |
| **Starcz Verb** | Party Verb | 21 studio reverbs: rooms, halls, plates, springs, shimmer, freeze |
| **Starcz Delay** | AIR Delay | Digital, tape, analog, dual, multi-tap, reverse and ambient delays |
| **Drop Starcz** | Panner | Fast drop tune with CAPO and MIX, 15 presets |
| **Synth Starcz** | Smart Harm | Bass synth that follows what you play, 3 sound banks |
| **IR STARCZ** | IR / IR (1024) | Plays the whole IR (up to 12 s) and sets the level automatically |

In the pedal selector, above Amp: the **NAM A2 PRO** and **NAM LITE** shortcuts, the **STARCZ** tab and **CUSTOM IR**. On the main screen, **1 tap** turns a pedal on or off and **2 quick taps** open its control screen.

## What's new in v12

### BD DI V3 with a new engine
The BD DI V3 got a new engine, compared with a reference bass preamp plugin. In V2 500 and V2 1000 (cab on) the EQ curve and the saturation follow the reference: median level error of 0.07 dB vs 1.1 dB for the previous engine. Measured on the MX5 through an audio interface, the curve matches the lab (notch at 45 Hz, presence peak at 2.5 kHz). The Raw and V1 modes keep the previous engine.

### Drop Starcz
- The hardware encoder moves **1 semitone per click**, also with the pedal screen open.
- **15 new presets:** DROP −1 to −5, OCTAVE DOWN, DJENT −2/−4, CAPO +2/+5/+7, OCTAVE UP, MIX OCTAVE DOWN, MIX FIFTH and MIX OCTAVE UP. They replace the old ones once, with a database backup.

### New Starcz pedals since v11
Boo Booster, Starcz Comp, Starcz ParaEQ, Starcz CalQ, Starcz Bass EQ, TS Starcz, Starcz Verb and Starcz Delay (see the table above), each with its own screen, cover and presets.

### Fixes
- **Hardware encoder** now moves the right control on every Starcz pedal screen.
- **Starcz Delay:** MODE moves 1 mode per click, and the on-screen arrows no longer skip modes.
- **Starcz CalQ, Comp and ParaEQ:** no click when switching on or off.
- **Second copy of a pedal** ("X 2") gets its category color too.
- **Footswitch** shows BOO / BOO 2 for the Boo Booster.
- **Faster boot** (the app starts in 6.8 s instead of 9.6 s) and the whole IR tail is kept per pedal.
- New boot and update screens; covers for every pedal, loaded from files.
- **MX-Edit** recognizes v12 with the Starcz names.

## Coming in v13 (preview)
- **DARK 7000:** the B Dist 7000 vX with a new engine and its EQ fixed.
- **AO900** in the "EPB II Clean" amp: a bass amp based on the Alpha Omega 900, with its own screen and presets.
- **Starcz Vintage** in the Detune block: a Vintage Ultra style bass preamp with its own screen.

## Version history

| Version | Date | What arrived |
|---|---|---|
| **v12** | 21/12/2026 | New BD DI V3 engine, Drop 1 semitone per click and 15 presets, 8 new Starcz pedals |
| **v11** | 13/12/2026 | NAM LITE (4 NAMs per rig), LOW CUT, Tynder, BASS tuner, stage controls and new screens |
| **v10** | 06/12/2026 | NAM A2 PRO, Drop and Synth Starcz, BD DI V3, B Dist 7000 vX, Bass Big Muffin, IR STARCZ and Global Settings page 4 |
| **v9.1** | 20/11/2026 | Model change without silence, first Drop Starcz, long IR, FULL and −40 dB gate by default |
| **v8** | 20/11/2026 | NAM A2 Pro on its own processor core, neutral presets by name, installer in PT, EN and ES |
| **v7** | 19/11/2026 | NAM A2 menu and name, model screen with LITE/FULL, Starcz or stock art |
| **v6** | 15/11/2026 | First public version: NAM A2 Lite/Full, automatic model sync and installer |

## Thanks
Thanks to **@tianseebas** for the feedback in the issues and for testing the **Pedalboard** version. If all goes well, the Pedalboard version will be available soon.

Thanks also to everyone who asked for features in the YouTube comments.

## Global Settings page 4

<img src="docs/v12/pagina4.png" alt="Global Settings page 4" width="560">

Internal space and trash, **EQUAL VOLUME**, **CALIBRATE DBU**, NAM models ready and missing IRs, per-core load, temperature, uptime, supply voltage, how to enter recovery and **language** (EN, PT, ES, FR).

**Adding NAM models:** in Global Settings, open **USB Transfer**, copy the `.nam` files to the `NAM` folder on the MX5 drive and tap **Sync**. The app restarts once by itself. It is not a crash: do not power off.

## MX-Edit (PC editor)

The package includes **portable MX-Edit**, no install needed. Connect the MX5 over USB with **USB Audio off** and open `MX-Edit.exe`. Fork of [TicT4x's MX-Edit](https://github.com/TicT4x/MX-Edit) (MIT): [pagueobaixista-afk/MX-Edit](https://github.com/pagueobaixista-afk/MX-Edit).

## Known limitations

- **CPU limit:** with all 4 NAMs on, the heavy pedals (**Synth Starcz**, **Drop Starcz** and **BD DI V3**) can make the sound choppy. To use all 4 NAMs, keep those off.
- **ON PRESS** with hold is experimental.
- **Starcz Verb:** MODE changes only with the on-screen arrows, not with the hardware encoder. Some controls of the new Starcz pedals may not follow the encoder yet. Use the screen; this will be fixed in v13.
- USB Audio on Windows needs the HeadRush driver. While USB Audio is on, MX-Edit cannot talk to the MX5.
- Above 150 NAM models, some models are not ready for instant switching.
- **Boot and loading time** depend on how many files are in the MX5 memory (NAM models and IRs) and also on how many presets and rigs you have. The more you keep, the longer the MX5 takes to load.

## Made with

Idea, tests and sound by @JOHNSTARCZ. Code written together with AI collaborators: **Claude** (Anthropic), **Codex** (OpenAI) and **Antigravity** (Google).

## Sources and credits

- [lolgab/headrush-nam-mod](https://github.com/lolgab/headrush-nam-mod): the HeadRush NAM mod this is based on (GPLv3).
- [tone-3000/nam-a2-engine](https://github.com/tone-3000/nam-a2-engine): A2 Lite/Full and SIMD engines (MIT).
- [sdatkinson/NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore): NAM reference implementation (MIT).
- [HiFi-LoFi/FFTConvolver](https://github.com/HiFi-LoFi/FFTConvolver): convolution for the long IR (MIT).
- MX5 Bridge 0.7 and MX-Edit by [TicT4x](https://github.com/TicT4x/MX-Edit) (MIT).
- In the first versions: [SiulGalvan/Headrush-Forge-Patcher](https://github.com/SiulGalvan/Headrush-Forge-Patcher) (GPLv3) and [iosumurillo/GIGBOARD_NAM_AMP_PNG](https://github.com/iosumurillo/GIGBOARD_NAM_AMP_PNG) (GPLv3).

HeadRush and MX5 are trademarks of inMusic. Other product names are trademarks of their owners and are mentioned only as style references. This project is not affiliated with any of them.

## License

GPLv3, as a derivative of headrush-nam-mod. See `LICENSE`. Study and build on it with credit to the author; do not copy it abusively ([AVISO_IA.md](AVISO_IA.md)).

## Support the project

The mod is free. It is made in my free time and tested at rehearsals and on stage, and the code is written with paid AI tools. If it helped you and you want the renewal to keep going until 2027, the **[Patreon](https://www.patreon.com/johnstarcz)** pays for those tools. Thank you! 🤘