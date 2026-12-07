# Changelog

All notable changes to **REDOUTABLE** follow [Semantic Versioning](https://semver.org/) starting at `v0.0.1`.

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
