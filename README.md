# REDOUTABLE (`v0.4.2`)

> **Try it online:** [website](https://gtredlink.github.io/) · [native browser demo](https://gtredlink.github.io/redoutable-demo/) · [downloads](https://gtredlink.github.io/#firmwares)

**Standalone "Live-Coding by Blocks" & Mathematical Synthesis custom firmware for the M-VAVE FM-1** (AC7911 / pi32v2), inspired by **Strudel / TidalCycles**, **Sonic Pi**, **FoxDot**, **MusicLab**, and **Loopmaster** — fully playable without a computer keyboard using all **14 buttons**, the **4 knobs (`K1–K4`)**, the **left encoders (`ALGO`, `SELECT`, `PRESET`)**, and the **27-key mini-keyboard** of the FM-1.

> **Support:** if Sillage or Redoutable made your FM-1 sing, you can leave a tip at [ko-fi.com/damienc91](https://ko-fi.com/damienc91). No ads, no trackers, no dark patterns — just coffee, tests and an unhealthy relationship with version numbers.
>
> [![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/damienc91)

> **AI Transparency:** This firmware (pure C++11 cycle engine, 64-voice Classic + Mathematical Formula synth, Stereo Delay/Reverb/Chorus/DJ-Filter/LFO, 240×240 Canvas UI, built-in bilingual ROM help, and documentation) is **vibecoded with Gemini Neon** on top of the open-source Felucca BSP.

---

## Real Hardware Emulator Screenshots (`v0.4.2`)

| Boot Splashscreen (`v0.4.2`) | Global Live Code (`HOME`) | Dynamic 12-Block Chain (`EDIT 1/3`) |
| :---: | :---: | :---: |
| ![Boot Splash](docs/screens/splash.png) | ![Global Live Code](docs/screens/main.png) | ![12-Block Pipeline](docs/screens/edit-blocks.png) |

| Step Note Editor (`EDIT 2/3`) | Piano -> Code (`EDIT 3/3` / `REC`) | Scenes & Song Arranger (`SEQ`) |
| :---: | :---: | :---: |
| ![Step Note Editor](docs/screens/edit-notes.png) | ![Piano -> Code](docs/screens/draft-piano.png) | ![Scenes & Song](docs/screens/seq-song.png) |

| 64 Voices & Math Lab (`ENV 1/2`) | Math Formula Sculpt (`ENV 2/2`) | Stereo Reverb & Chorus (`FX 2/2`) |
| :---: | :---: | :---: |
| ![64 Voices](docs/screens/env-voices.png) | ![Math Sculpt](docs/screens/env-math.png) | ![Reverb & Chorus](docs/screens/fx-reverb.png) |

| Stereo Delay & DJ Filter (`FX 1/2`) | Cyclic LFO (`LFO`) | Tempo, Scale & Chords (`GLO 1/2`) |
| :---: | :---: | :---: |
| ![FX Delay](docs/screens/fx-delay.png) | ![LFO](docs/screens/lfo.png) | ![Global Tempo & Scale](docs/screens/global.png) |

| ROM Help — Notation (`1/11`, EN) | ROM Help — Notation (`1/11`, FR) | 8 Save Slots (long-press `SAVE`) |
| :---: | :---: | :---: |
| ![ROM Help EN](docs/screens/help-en.png) | ![ROM Help FR](docs/screens/help-fr.png) | ![Save slots](docs/screens/save-slots.png) |

---

## Highlights

- **Clean Blank Boot (`INIT`) + 72 Categorized Full-Track Genre Packs (12 Styles × 6 Presets)**:
  - Boots silently after the procedural **SNLE submarine splashscreen** onto a clean blank canvas (`~`), or load any of **72 complete 8-track packs** across **12 Styles** (6 distinct variations per style, `0 B` RAM in XIP):
    - **CLUB**: `CYBER`, `ACID`, `TECHNO`, `HOUSE`, `TRANCE`, `HARDTC` · **CHILL**: `LOFI`, `AMBI`, `CHILL`, `DRONE`, `DOWNTP`, `SLEEP`
    - **BASS**: `DUB`, `DNB`, `TRAP`, `GARAGE`, `JUNGLE`, `HALFTM` · **RETRO**: `CHIP`, `SYNTHW`, `ELECTR`, `DISCO`, `ITLDSC`, `VAPOR`
    - **WORLD**: `AFRO`, `ORIENT`, `LATIN`, `ZEN`, `BALKAN`, `REGGAE` · **IDM**: `IDM`, `GLITCH`, `MINIML`, `CINEMA`, `BREAKC`, `MICRO`
    - **ACID**: `303RAW`, `SQUELC`, `ACIDHS`, `ACIDTK`, `DETRT`, `RAVE` · **MODUL**: `TURING`, `WESTC`, `BUCHLA`, `KARPL`, `FORMNT`, `BYTEBT`
    - **GROOV**: `FUNK`, `NEOSUL`, `JAZHOP`, `BOOMB`, `NUJAZ`, `AFROBT` · **DARK**: `EBM`, `INDUS`, `DARKWV`, `WITCH`, `PHONK`, `CYBDK`
    - **SPACE**: `BERLIN`, `KOSMIK`, `PSYCHL`, `GOA`, `ORBIT`, `NEBULA` · **LIVE**: `STRUDL`, `ALGORV`, `TIDAL`, `SONCPI`, `POLYRY`, `CANON`
  - Turn **`PRESET`** to choose one of the **12 Styles** (INIT, CLUB, CHILL, ...); turn **`ALGO`** (or `K1`) to browse the **72 packs in order**: after the sixth pack of a style it continues into the next style. `SEL + ALGO` keeps the quick BPM shortcut.
- **Dynamic 12-Block Strudel Pipeline (`EDIT 1/3`, `[SRC] > [B1..B12 +]`) & 16 Block Types**:
  - Dynamically grows with an inline **`+`** slot as you add functions (up to **12 chained blocks per track**, zero clutter when empty, `0/12..12/12` live counter, Flash `v6` 16-bit mask).
  - **Classic 8 blocks**: **`EUC`** (`.euc(0..32,1..32)`), **`SCALE`** (`±24` transp, `±3` oct), **`EVERY`** (`1..16` cyc, 10 actions), **`DEGRADE`** (11 speeds `0.25x..8x`, rev, drop, swing), **`JUX / OFF`** (10 parallel actions & 9 canon offsets `0..1/2`), **`PLY / STUT`** (`2x..16x` ratchets, `-7..+7` ramp), **`CHORD`** (9 voicings + inversions + 7 strums), **`ITER / PALIN`** (5 modes, `2..16` steps, accent & humanize).
  - **8 New Advanced Live-Coding Blocks (`v0.3.0`)**: **`CHUNK`** (`.chk(n, act)` moving TidalCycles slice transform), **`FILL`** (`.fil(bars, act)` end-of-phrase rolls, snare bursts, pre-drop silences & risers), **`ECHO`** (`.ech(reps, div, fb, transp)` rhythmic MIDI/note echo with pitch-shift feedback), **`ARP`** (`.arp(mode, rate, oct)` live arpeggiator — pairs directly after `CHORD`!), **`MASK`** (`.msk(pat)` 12 rhythmic gates like Son/Rumba Clave, Tresillo, Offbeat, Breakbeat + rotate & invert), **`ADD`** (`.add(seq)` 12 per-track melodic/harmonic sequences), **`WALK`** (`.wlk(mut%, len)` lockable Turing Machine random walk), and **`GATE`** (`.gat()`/`.dyn()` acid staccato `0.15x` ↔ legato `3x` + 6 velocity curves).
  - Navigate all 7 slots with **`OCT-` / `OCT+`** (`◄ / ►`), turn **`ALGO`** (or `PRESET`) to scroll **48 curated Strudel recipes**, and hold **`SEL` + `ALGO`** to jump the **12 Function Categories** (`RHYTHM`, `TIME`, `HARMONY`, `JUX/OFF`, `GLITCH`, `EVOLVE`, `CHUNK`, `FILL`, `ECHO`, `ARP/MSK`, `MELODY`, `GROOVE`).
  - Applying a function on an empty `INIT` track automatically seeds a musical starter motif (`AUTO+`) so you hear results right away!
- **8 Independent Scenes (`A..H`) & 16-Step Song Arranger (`SEQ`)**:
  - 8 full scenes (`A` Intro, `B` Groove, `C` Break, `D` Drop, `E` Rhythm, `F` Melo, `G` Peak, `H` Outro), each retaining its own per-track mutes, patterns, and 6-block pipelines.
  - Launch any scene `A..H` in 1 tap with **Black `1–8`** on `HOME` or `SEQ`, set each song step’s scene letter with **`K4`**, and chain up to **16 song steps** (`1..16` bars per step) saved across dual Flash objects (`v6`).
- **8 Project Save Slots (`SAVE` / long-press `SAVE`)**:
  - **Short `SAVE`** quick-saves the complete project to the **currently selected slot** and refreshes the boot copy; the toast confirms `SLOT n SAVED`.
  - **Hold `SAVE` (≥ 0.45 s)** opens the 8-slot browser: `K1` or White `1–8` picks a slot, `SAVE` writes (a second press confirms overwrite), `SEL` + `SAVE` deletes (a second press confirms), `PLAY` loads it, and `HOME`, `GLO` or any top-level page button (`SEQ`, `EDIT`, `ENV`, `FX`, `LFO`, `ARP`) closes. Used slots show their pack, scene and BPM; in `DRAFT` / `ARP`, a **short** `SAVE` keeps its hot-swap role, while a long press still opens the slots.
- **In-Place Step Note Editor (`EDIT 2/3`) & Piano -> Code (`EDIT 3/3` / `REC`)**:
  - Press `EDIT` to cycle **`1/3 Blocs` → `2/3 Notes` → `3/3 Piano -> Code`**.
  - `EDIT 2/3` unpacks the active track's preset pattern into 8 editable steps (`OCT-/+` = step `◄ / ►`, `K2` = note with live audition, `K3` = `NOTE / ~ / _`, `K4` = velocity, `BOT 9..16` = write scale notes).
- **Dedicated `TEST` Solo Audition Key (`TOP 10`)**:
  - Press **Top Black key #10 (`TEST`)** anytime — **even when `PLAY` is stopped** — to hear a 1-cycle (or 2-cycle for `.every()`) solo preview of the active track + function pipeline (or `ARP` preview) with animated playhead!
- **64 Synthesis Engines = 32 Classic Voices + 32 Sculptable Mathematical Formulas (`ENV 1/2` & `ENV 2/2`)**:
  - **Bank 1 (`1..8`)**: 32 classic Bass, Pluck/Pad, Lead, and Drum engines.
  - **Bank 2 (`9..16`, `SEL` Shift in `ENV`)**: **8 Melodic Math Formulas** (`WaveF` Chebyshev wavefolder, `Phase` distortion, `Karpl` Karplus-Strong, `RingM` ring mod, `AddHv` additive, `SyncS` hard sync, `Formt` VOSIM vocal formant, `ByteB` bytebeat) + **8 Percussive Math Formulas** (`FMDrM`, `Modal`, `Glitc`, `ZapDr`, `Sub8M`, `Metal`, `WoodM`, `Noise`).
  - Press `ENV` again for **`ENV 2/2: MATH SCULPT`** to sculpt `MOD/RATIO`, `FOLD/SHAPE`, `PITCH-ENV`, and `NOISE/SUB` per track — saved directly in Flash `v6`!
- **Dual-Page Master FX (`FX 1/2` & `FX 2/2`) & 6-Target Cyclic LFO**:
  - **`FX 1/2`**: Cycle-synced **Stereo Ping-Pong Delay** (`1/16..1/2`, 8 divisions) + **Master DJ Filter (LP/HP)** + **Bitcrush/Drive**.
  - **`FX 2/2`**: **Stereo Lush Schroeder Reverb** (`REV`, `SIZE`) + **Stereo BBD Chorus** (`CHOR`) + **Analog Punch** (`PNCH`).
  - **`LFO`**: 8 cycle rates (`1/8c..8c`) & 6 targets (`FILT`, `TONE`, `DLY`, `PAN`, `REV`, `CHOR`).
- **Pure `SEL` Shift, `GLO 1/2` Tempo/Scale, `Long-press GLO` ROM Help, Zero-Flicker LEDs & Action Toasts**:
  - **`SEL`** is a dedicated Shift key everywhere (`SEL + BOT 1..8` Mute, `SEL + ALGO` BPM or Strudel categories, `SEL + K1` Math bank, `SEL + OCT-/+` Octave, `SEL + TOP 11` Clear Block).
  - **`GLO 1/2`** controls **Tempo (`K1 BPM`)**, Root, Global Scale, and 6 Auto Chord Progressions; **`Long-press GLO`** opens the bilingual ROM Help for the current page (`0 B` RAM); from the GLO page it opens the general **Notation** and **Quick Start** cards. `K1` turns pages, `K4` switches EN/FR.
  - Every action pops an informative confirmation toast; hardware LEDs use strictly `0 / 128 / 255` PWM levels for zero flicker.

---

## Quick Use Cases

1. **Jam a full 8-track set in 10 seconds**: Turn **`PRESET`** on `HOME` to pick a style (`CLUB`, `CHILL`, `BASS`, `RETRO`, `WORLD`, `IDM`), then **`ALGO`** for the pack inside it, press **`PLAY`**, mute/unmute any of the 8 tracks with **`SEL` + White `1–8`**, launch all 8 scenes (`A..H`: Intro/Groove/Break/Drop/Rhythm/Melo/Peak/Outro) with **Black `1–8`**, and sweep **`K3 FILT`** / **`K4 DLY`**.
2. **Build a Strudel acid/trap line from scratch (`INIT`)**: Go to **`EDIT 1/3`**, turn **`ALGO`** on `B1` to apply `.euc(5,8)` (auto-seeds a starter motif!), press **`OCT+`** to move to `B2`, hold **`SEL` + `ALGO`** → `GLITCH` → `.ply(3)`, press **`TOP 10` (`TEST`)** to audition solo, then press **`EDIT`** (`2/3 Notes`) to customize notes with `OCT-/+` and `K2`.
3. **Sculpt a custom Mathematical Synth sound**: Go to **`ENV 1/2`**, hold **`SEL` + `K1`** to enter the **Math Formulas** bank (`WaveF`, `Phase`, `Formt`, `ByteB`, `Modal`...), press **`ENV`** (`2/2 Sculpt`), twist `MOD / FOLD / PENV / NOIS` while playing White `9–16` or hitting **`TOP 10` (`TEST`)**, and press **`SAVE`** to store in Flash.

---

## Manuals, Credits & Licensing

- 🇬🇧 **[Complete User Manual & Use Cases (EN)](REDOUTABLE_MANUAL_EN.md)**
- 🇫🇷 **[Manuel Utilisateur Complet & Cas d'usages (FR)](REDOUTABLE_MANUAL.md)**
- 📜 **[Changelog](CHANGELOG.md)** · **[Releasing](docs/RELEASING.md)** · **[Licensing & DSP Credits](LICENSING.md)**

---

## Try, Build & Flash

### 1. Browser WASM Emulator
```bash
./run-sim.sh
# Open http://localhost:8766/?fw=redoutable
```

### 2. Native C++11 Core Unit Tests
```bash
./tests/run_tests.sh
```

### 3. Build FM-1 Firmware Package (`.fwsc`)
Requires Linux x86-64, Python 3 + Pillow, JieLi `pi32v2` toolchain (`~/.jieli/toolchain`), and AC79 SDK (`~/fw-AC79_AIoT_SDK`).
```bash
./build.sh --release 0.4.2
```
Automatically enforces **zero `double`**, **zero heap allocation (`malloc`/`new`)**, and **`firmware/hal/`-only MMIO isolation**.

### 4. Flash to M-VAVE FM-1 (Linux)
```bash
m-flasher flash build/redoutable-0.4.2.fwsc
```
> Hold **`OCT-` + `OCT+`** for 5 seconds on REDOUTABLE to enter `UBOOT` update mode.

## License & Credits

`GPL-3.0-only` — © 2026 `gtredlink`. Built on the open-source **Felucca** BSP (`Leo Kuroshita / Hügelton Instruments`), **fm1-emu** (`Joakim Eriksson`), **Barlow** font (`SIL OFL 1.1`), and clean-room textbook DSP algorithms. See [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md) for full credits.
