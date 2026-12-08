# Changelog

All notable changes to **REDOUTABLE** follow [Semantic Versioning](https://semver.org/) starting at `v0.0.1`.

## [0.2.0] — 2026-12-08

### Added
- **8 Independent Scenes (`A..H`) & 16-Step Song Arranger (`SEQ`)**:
  - Doubled from 4 to **8 full scenes** (`A` Intro, `B` Groove, `C` Break, `D` Drop, `E` Rhythm, `F` Melo, `G` Peak, `H` Outro), each retaining its own per-track mute mask, patterns, cycle lengths, and 6-block pipelines.
  - Launch any scene `A..H` directly via **`TOP 1..8`** on `HOME` & `SEQ`, copy the active scene to `A..H` via **`SEL` + `TOP 1..8`**, and sequence up to **16 song steps** (`1 / 2 / 4 / 8 / 16` bars per step) in a scrolling `SEQ` view.
- **Expanded Parameter Ranges Across All Blocks, FX, LFO & ARP**:
  - **`DEGRADE`**: 11 musical speeds (`0.25x, 0.33x, 0.5x, 0.75x, 1x, 1.5x, 2x, 3x, 4x, 6x, 8x`) formatted as `.slow(4..1.3)` / `.fast(1.5..8)`.
  - **`EUC`**: `0..32` pulses, `1..32` steps, `0..31` rotation · **`SCALE`**: `-24..+24` transpose, `-3..+3` octaves · **`SRC`**: 6 cycle lengths (`0.25..8`) & `-24..+24` transpose.
  - **`EVERY`**: `1..16` cycles, 10 actions (`REV, FST2, FST3, FST4, SLOW, OCT+, OCT-, MUTE, PAL, ITER`), `0..15` offset.
  - **`JUX / OFF`**: 10 parallel actions (`OCT+, OCT-, 5TH, 3RD, 7TH, 2OCT, REV, FST2, FST3, SLOW`) & 9 canon offsets (`0..1/2`).
  - **`PLY / STUT`**: 8 repeat multipliers (`2x, 3x, 4x, 5x, 6x, 8x, 12x, 16x`), decay `0..95%`, pitch ramp `-7..+7`.
  - **`CHORD`**: 9 voicings (`5TH, TRI, 7TH, 9TH, 11TH, SUS2, SUS4, OCT2, DROP`), 4 inversions (`0..3`), 7 strum speeds (`OFF..1/8`).
  - **`ITER / PALIN`**: 5 modes (`ITER, PALN, SHUF, MIRR, BACK`) & 8 step counts (`2..16`).
  - **`FX` / `LFO` / `ARP`**: 8 delay divisions (`1/16..1/2`), 8 LFO rates (`1/8c..8c`), ARP density `1..16` (auto-expands to 16-step grid above 8), range `1..3` octaves, `64` deterministic seeds.
- **6 Chainable Strudel Blocks per Track (`[SRC] > [B1..B6]`) & 4 New Iconic Strudel/TidalCycles Functions (`EDIT 1/3`)**:
  - Expanded from 3 to **6 chainable blocks per track** (scrolling 4-slot window with `OCT- / OCT+` left/right navigation).
  - Added **`JUX / OFF`**, **`PLY / STUT`**, **`CHORD`**, and **`ITER / PALIN`**.
  - Mapped Strudel Function Autocomplete directly to the physical **`ALGO`** encoder on `EDIT 1/3` (with `PRESET` alias), expanded to **24 recipes across 6 Categories** (`RHYTHM`, `TIME`, `HARMONY`, `JUX/OFF`, `GLITCH`, `EVOLVE`) jumpable via **`SEL` + `ALGO`**.
- **In-Place Step-by-Step Note Editor (`EDIT 2/3`)**:
  - Pressing `EDIT` now cycles **`1/3 Blocs` → `2/3 Notes` → `3/3 Piano -> Code`**.
  - Unpacks any existing preset's `SRC` pattern into an editable 8-step grid (`OCT-/+` or `K1` moves step cursor `◄ / ►`, `K2` tweaks note with live audition, `K3` toggles `NOTE / ~ / _`, `K4` sets velocity, `BOT 9..16` writes scale notes directly).
- **Dedicated `TEST` Solo Audition Key (`TOP 10`) & Auto-Seed on Empty Tracks**:
  - Pressing **`TOP 10` (`TEST`)** plays a **1-cycle (or 2-cycle for `EVERY`) solo audition** of the active track + pipeline **even when global `PLAY` is stopped**, with live playhead animation and `TST` header badge (also previews `ARP` before committing).
  - Applying a function/block in `EDIT 1/3` on an empty `INIT` track automatically seeds a musical starter motif (`AUTO+ .euc(5,8)`) so it plays immediately.
- **64 Synth & Drum Engines (`ENV 1/2` + `ENV 2/2` Mathematical Formula Sound Lab)**:
  - Kept all **32 Classic Voices** (`Bank 1: 1..8`) and added **32 Pure Mathematical Synthesis Formulas** (`Bank 2: 9..16`, accessed via **`SEL` Shift**): Melodic (`WaveF` Chebyshev wavefolder, `Phase` distortion, `Karpl` Karplus-Strong, `RingM` ring mod, `AddHv` additive, `SyncS` hard sync, `Formt` VOSIM vocal formant, `ByteB` bytebeat) + Percussive (`FMDrM`, `Modal`, `Glitc`, `ZapDr`, `Sub8M`, `Metal`, `WoodM`, `Noise`).
  - Added **`ENV 2/2: MATH SCULPT`** displaying the live mathematical equation + 4 sculptable per-track parameters (`MOD`, `FOLD`, `P-ENV`, `NOISE/SUB`) persisted in Flash `v5`.
- **24 Full-Track Categorized Genre Packs (+ `INIT` Blank Boot = 25 total)**:
  - Organized into **6 Big Categories** (`CLUB`, `CHILL`, `BASS`, `RETRO`, `WORLD`, `IDM` × 4 packs each): `CYBER, ACID, TECHNO, HOUSE · LOFI, AMBI, CHILL, DRONE · DUB, DNB, TRAP, GARAGE · CHIP, SYNTHW, ELECTR, DISCO · AFRO, ORIENT, LATIN, ZEN · IDM, GLITCH, MINIML, CINEMA`.
  - **`SEL` + `PRESET`** (or `ALGO` on `HOME`) jumps directly between Big Categories; `PRESET`/`K1` scrolls individual packs.
- **Stereo Lush Reverb, Stereo BBD Chorus & Analog Punch (`FX 2/2`) + 6-Target LFO**:
  - Pressing `FX` toggles **`FX 1/2: Delay / DJ Filter / Crush`** ↔ **`FX 2/2: Stereo Schroeder Reverb / Size / BBD Chorus / Analog Punch`** (all buffers in `.pool`).
  - Expanded LFO to **6 targets** (`FILT`, `TONE`, `DLY`, `PAN`, `REV`, `CHOR`).
- **Tempo in `GLO 1/2`, Pure `SEL` Shift, `Long-press GLO` ROM Help, Informative Toasts & Dual-Object `v5` Flash Save**:
  - **`GLO 1/2`** (`K1 BPM`, `K2 ROOT`, `K3 SCALE`, `K4 PROG`) & **`GLO 2/2`** (`K1 LANG`, `K2 BPM`, `K3 BANK`, `K4 PANIC`).
  - Moved Context-Aware Bilingual ROM Help to **`Long-press GLO`** so **`SEL`** is a 100% pure Shift key.
  - Added informative header toast notifications for every validated/applied action (block applied, auto-seed, voice, pack/category, scene, mute, send, TEST, ARP, Piano->Code, progression).
  - Dual-object `v5` Flash persistence (`RED5` across `OBJ_PROJ` + `OBJ_BANKB`, `7,680 B` total capacity) saving all 8 tracks × 8 scenes `A..H` × 6 blocks + 16-step Song + Math Sculpt + Reverb/Chorus/Punch.
- **Native WebAssembly Browser Simulator (`host/` + `web/emu/`)**:
  - Same C/C++11 UI, cycle engine, and 64-voice synth compiled natively to standalone WASM with AudioWorklet & multi-slot `localStorage` Flash persistence.

### Fixed
- **Hardware LED Shimmer / Flicker**: replaced low-duty-cycle PWM values (`10..45`) with strictly `0` (OFF), `128` (solid 50%), and `255` (solid 100%) to eliminate subtle rapid keypad flicker on physical FM-1 units.
- **Toast Dirty-Hash Refresh**: mixed `toast_msg` contents into the header FNV-1a dirty hash so consecutive notifications always redraw immediately.

## [0.1.0] — 2026-12-07

### Added
- **Clean Blank Boot (`INIT`) & Procedural Submarine Splashscreen**:
  - Boots with a procedural **SNLE submarine + sonar radar splashscreen**, `REDOUTABLE` logo, and `v0.1.0` badge (~1.1 s, skippable on any button) onto a clean silent canvas (`~`, no pre-applied blocks).
- **8 Independent Tracks (`T1..T8`, MIDI Ch 1–8) & Juxtaposed Physical FM-1 Keyboard Mapping**:
  - Doubled from 4 to **8 independent tracks** across 2 banks: Bank 1 (`T1 BAS`, `T2 PLK`, `T3 LED`, `T4 DRM`) + Bank 2 (`T5 SUB`, `T6 PAD`, `T7 SYN`, `T8 PRC`), all 8 playing simultaneously on Scene D (Drop) and switchable anytime via `BOT 1..8`, `TOP 9` Bank Shift, or `SELECT`.
  - **100% Juxtaposed Physical White/Black Keys + `SEL`-Shift Mutes**: bottom 16 WHITE keys = `BOT 1..8` Track Select `T1..T8` (**`SEL` + `BOT 1..8`** = Mute/Unmute on the exact same keys with live Mute LEDs while holding `SEL`) + `BOT 9..16` live playable scale on the active track; top 11 BLACK keys = `TOP 1..4` Scenes `A–D` / Slots, `TOP 5..8` Copy Scene / Sends `T5–T8`, `TOP 9` Bank Shift `1-4 ↔ 5-8`, `TOP 10` Audition, `TOP 11` Song Toggle.
  - **Hybrid `OCT-` / `OCT+` Navigation**: acts as **`◄ / ►`** cursor arrows in `EDIT` (`[SRC ↔ B1 ↔ B2 ↔ B3]`), `SEQ` (Song steps `1..8`), and `Help` (pages `1..8`), and controls **live keyboard & `DRAFT` octave (`-2..+2`)** on `HOME` / `ENV` / `FX` / `DRAFT` (`SEL + OCT-/+` shifts octave from `EDIT`/`SEQ`).
- **Full 14-Button Ergonomics & Global Live Code Terminal (`HOME`)**:
  - Every single printed button on the M-VAVE FM-1 now has an intuitive, direct 1-click role (`HOME`, `SEQ`, `EDIT`, `REC`, `ENV`, `FX`, `LFO`, `ARP`, `SEL`, `GLO`, `SAVE`, `PLAY`, `OCT-`, `OCT+`).
  - **`HOME` Live Code Terminal**: displays the live running Strudel/Sonic Pi code across all 4 tracks (`bas(...)`, `plk(...)`, `led(...)`, `drm(...)`) with real-time playhead highlight + global FX/Harmony chain + quick live performance knobs (`PACK`, `SCEN`, `FILT`, `DLY`).
- **Complete Song Composition (`SEQ` — 4 Scenes `A..D` & 8-Step Song Arranger)**:
  - 4 independent scenes (`A` Intro, `B` Groove, `C` Break, `D` Drop) with quantized switching at the next cycle boundary and 1-click scene copy.
  - 8-step Song Chain (`A B B C D D B A`, `1/2/4/8` cycles per section) to arrange a full song from start to finish.
- **Sonic Pi / Strudel Autocomplete Snippet Picker (`EDIT` + `PRESET`)**:
  - Turning `PRESET` on any block slot scrolls through **13 ready-made live-coding recipes** (`.euc(5,8)`, `.euc(3,8)`, `.euc(7,12)`, `.ev(4,rev)`, `.ev(4,f2)`, `.ev(2,oct)`, `.fast(2)`, `.slow(2)`, `.deg(30%)`, `.scl(PMIN)`, ...) with bilingual descriptions and immediate audition.
- **32 Versatile Synth Voices & Drum Kits (`ENV`) + 8 Full-Track Genre Packs**:
  - 8 distinct synth/drum engines per track (32 total): Bass (`SubFM`, `Acid3` 4-pole Ladder, `Reese`, `PlukB`, `FM80s`, `Wobbl` tempo-synced, `MoogB`, `808Bs`), Pluck/Keys (`FMBel`, `EPian`, `Harp`, `ChrdS` 3-osc minor chord stab, `Kalim`, `Organ`, `Sitar`, `PadWv`), Lead (`DetSw`, `SqSyn`, `Chip8`, `Brass`, `Choir`, `Flute`, `Tranc`, `ZapFM`), Drums (`909Cl`, `808Dp`, `DubKt`, `Elctr`, `Acous`, `LoFiD`, `AfroP`, `ChipD`).
  - **8 Full-Track Genre Sound Packs** (`CYBER`, `ACID`, `LOFI`, `DUB`, `CHIP`, `AFRO`, `AMBI`, `DNB`) switching BPM, scale, progression, 4 voices, FX, LFO, and 4 cohesive scenes in one turn.
- **Master FX (`FX`), Cyclic LFO (`LFO`), Pattern Generator (`ARP`) & Auto Chord Progressions (`GLO`)**:
  - Cycle-synced **Stereo Ping-Pong Delay** in `.pool` (`1/8`, `3/16`, `1/4`, `1/3`) + per-track Sends + **Master DJ Filter (LP/HP)** + **Bitcrush/Drive**.
  - **Cyclic LFO** (`1/4c..4c`, `SIN/TRI/SQR/S&H`) targeting `FILT`, `TONE`, `DLY`, or `PAN` with live waveform display.
  - **Instant Pattern / Arp Generator (`ARP`)** with 8 styles (`UP`, `DOWN`, `UPDN`, `RND`, `BASS`, `CHRD`, `BRK`, `EUCL`) and 32 deterministic seeds.
  - **6 Global Chord Progressions** (`OFF`, `i-VI-III-VII`, `i-iv-v-i`, `I-V-vi-IV`, `ii-V-I-vi`, `i-VII-VI-V`).
- **Compact `v3` Flash Persistence**: saves all 8 tracks × 4 Scenes, Song chain, 32-voice settings, FX, LFO, and global harmony in `1,894 B / 3,840 B` (`OBJ_PROJ`).
- **8-Card Context-Aware Bilingual ROM Help (EN/FR)**: `Hold SEL` opens directly on the help card matching the active view (`0 B` RAM).

### Fixed
- **USB Device Descriptor (`firmware/src/usb.c`)**: corrected USB product string from `"Sillage FM-1"` to **`"REDOUTABLE FM-1"`** (manufacturer `gtredlink`).

## [0.0.1] — 2026-12-07

### Added
- Initial continuous-cycle `PatternTree` C++11 core (`quantizeToGrid`, `compressSlice`), 4-track pipeline (`EUC`, `SCALE`, `EVERY`, `DEGRADE`), 4-track synth + MIDI Out (Ch 1–4), 240×240 Canvas UI, Piano -> Code editor, bilingual ROM help, Flash persistence, and GitHub Actions CI/CD.
