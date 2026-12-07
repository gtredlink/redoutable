# REDOUTABLE (`v0.1.0`)

> **Try it online (work in progress):** [website](https://gtredlink.github.io/) · [browser simulator](https://gtredlink.github.io/sim/?fw=redoutable) · [downloads](https://gtredlink.github.io/#firmwares) · [native simulator](https://gtredlink.github.io/#natif)


**Standalone "Live-Coding by Blocks" custom firmware for the M-VAVE FM-1** (AC7911 / pi32v2), inspired by **Strudel / TidalCycles**, **Sonic Pi**, **FoxDot**, **MusicLab**, and **Loopmaster** — fully playable without a computer keyboard using all **14 buttons**, the **4 knobs (`K1–K4`)**, and the **27-key mini-keyboard** of the FM-1.

> **AI Transparency:** This firmware (pure C++11 cycle engine, 32-voice synth + stereo delay/FX/LFO, 240×240 Canvas UI, built-in bilingual ROM help, and documentation) is **vibecoded with Gemini Neon** on top of the open-source Felucca BSP.

---

## Real Hardware Emulator Screenshots

| Boot Splashscreen (`v0.1.0`) | Global Live Code (`HOME`) | Scenes & Song Arranger (`SEQ`) |
| :---: | :---: | :---: |
| ![Boot Splash](docs/screens/splash.png) | ![Global Live Code](docs/screens/main.png) | ![Scenes & Song](docs/screens/seq-song.png) |

| Blocks & Autocomplete (`EDIT`) | Piano -> Code (`EDIT×2` / `REC`) | 32 Synth Voices & Kits (`ENV`) |
| :---: | :---: | :---: |
| ![Blocks & Autocomplete](docs/screens/edit-blocks.png) | ![Piano -> Code](docs/screens/draft-piano.png) | ![32 Synth Voices](docs/screens/env-voices.png) |

| Stereo Delay & DJ Filter (`FX`) | Cyclic Modulator (`LFO`) | Pattern Generator (`ARP`) |
| :---: | :---: | :---: |
| ![FX Delay](docs/screens/fx-delay.png) | ![LFO](docs/screens/lfo.png) | ![ARP Generator](docs/screens/arp-gen.png) |

---

## Highlights

- **Clean Blank Boot (`INIT`) & 8 Instant Genre Packs**: powers on with a silent blank canvas (`~`, zero pre-applied blocks) ready to compose from scratch, or turn `K1 PACK` / `PRESET` on `HOME` to load any of **8 complete genre packs** (`CYBER`, `ACID`, `LOFI`, `DUB`, `CHIP`, `AFRO`, `AMBI`, `DNB`).
- **8 Independent Continuous-Cycle Tracks (`T1..T8`, MIDI Ch 1–8)**:
  - **Bank 1 (`T1–T4`)**: `BAS` (Bass), `PLK` (Pluck/Keys), `LED` (Lead), `DRM` (Drums `x o - *`).
  - **Bank 2 (`T5–T8`)**: `SUB` (Sub/Acid 2), `PAD` (Chords/Pad), `SYN` (Counter-Melody), `PRC` (Top Percs `x o - *`).
  - **Juxtaposed Physical White/Black Keyboard Layout**:
    - Bottom WHITE **`1–8`**: select Track `T1–T8` (auto-switches Bank `1–4` ↔ `5–8`).
    - **`SEL` + WHITE `1–8`**: **Mute / Unmute `T1–T8`** on the exact same keys (with live Mute LED feedback while holding `SEL`!).
    - Bottom WHITE **`9–16`**: play the active track live in the global FoxDot scale (`OCT- / OCT+` shifts octave on `HOME`/`ENV`/`FX`/`DRAFT`).
    - Top BLACK **`1–4`**: Scenes `A–D` (`HOME`/`SEQ`) or Slots `SRC/B1/B2/B3` (`EDIT`) · BLACK **`9`**: Bank Shift `T1–4 ↔ T5–8` · **`OCT- / OCT+`**: hybrid **`◄ / ►`** arrows in `EDIT` (slots), `SEQ` (song steps), and `Help`.
- **Global Live Code Terminal (`HOME`)**: displays the live running Strudel/Sonic Pi code (`bas/plk/led/drm` & `sub/pad/syn/prc`) with real-time playhead highlight, global FX/Harmony chain, and quick performance knobs (`PACK`, `SCEN`, `FILT`, `DLY`).
- **Full Song Composition (`SEQ`)**: **4 Scenes (`A` Intro, `B` Groove, `C` Break, `D` Drop)** + **8-step Song Arranger** (`1/2/4/8` cycles per step) with quantized switching at cycle boundaries.
- **Sonic Pi / Strudel Autocomplete Snippets (`EDIT` + `PRESET`)**: turn `PRESET` on any block slot to scroll **13 ready-made musical recipes** (`.euc(5,8)`, `.euc(3,8)`, `.euc(7,12)`, `.ev(4,rev)`, `.ev(4,f2)`, `.fast(2)`, `.deg(30%)`, `.scl(PMIN)`, ...) with instant audition and descriptions.
- **32 Versatile Synth Voices & Drum Kits (`ENV`)**: 8 Basses (`SubFM`, `Acid3` 4-pole Ladder, `Reese`, `PlukB`, `FM80s`, `Wobbl`, `MoogB`, `808Bs`), 8 Plucks/Keys (`FMBel`, `EPian`, `Harp`, `ChrdS`, `Kalim`, `Organ`, `Sitar`, `PadWv`), 8 Leads (`DetSw`, `SqSyn`, `Chip8`, `Brass`, `Choir`, `Flute`, `Tranc`, `ZapFM`), and 8 Drum Kits (`909Cl`, `808Dp`, `DubKt`, `Elctr`, `Acous`, `LoFiD`, `AfroP`, `ChipD`).
- **Master FX (`FX`), Cyclic LFO (`LFO`), Pattern Generator (`ARP`) & Piano -> Code (`EDIT×2` / `REC`)**: cycle-synced stereo ping-pong delay (`1/8`, `3/16`, `1/4`, `1/3`) with 8 per-track sends, bipolar DJ filter (LP/HP), bitcrush/drive, cyclic LFO (`FILT/TONE/DLY/PAN`), 8-style ARP generator, and MusicLab-style visual timeline + bottom-up AST compression (`[0, _, 2, _, 4, 5, ~, ~]` → `0 2 [4 5] ~`).
- **FoxDot Global Scale & 6 Auto Chord Progressions (`GLO`)** + **Context-Aware Bilingual ROM Help (EN/FR, 8 cards, 0 B RAM)** on **`Hold SEL`**.
- **USB Audio & MIDI (`REDOUTABLE FM-1`) + TRS MIDI Out (Ch 1–8)** + **Compact Flash Save** of all 4 Scenes × 8 Tracks (`~1.9 KB`).

---

## Manuals & Docs

- 🇬🇧 **[Complete User Manual (EN)](REDOUTABLE_MANUAL_EN.md)**
- 🇫🇷 **[Manuel Utilisateur Complet (FR)](REDOUTABLE_MANUAL.md)**
- 📜 **[Changelog](CHANGELOG.md)** · **[Releasing](docs/RELEASING.md)** · **[Licensing](LICENSING.md)**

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
./build.sh --release 0.1.0
```
Automatically enforces **zero `double`**, **zero heap allocation (`malloc`/`new`)**, and **`firmware/hal/`-only MMIO isolation**.

### 4. Flash to M-VAVE FM-1 (Linux)
```bash
m-flasher flash build/redoutable-0.1.0.fwsc
```
> Hold **`OCT-` + `OCT+`** for 5 seconds on REDOUTABLE to enter `UBOOT` update mode.

## License

`GPL-3.0-only` — © 2026 `gtredlink`. See [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md).
