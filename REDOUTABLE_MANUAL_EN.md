# User Manual — REDOUTABLE (`v0.1.0`)

**REDOUTABLE** turns the **M-VAVE FM-1** into a standalone *live-coding by blocks* groovebox (and 4-channel USB/TRS MIDI sequencer) where **all 14 physical buttons map directly to their printed labels**.

---

## 1. All 14 FM-1 Buttons at a Glance

| Button | View / Function |
| :--- | :--- |
| **`HOME`** | **Global Live Code Terminal**: shows live Strudel/Sonic Pi code across all 4 tracks + quick knobs (`PACK`, `SCEN`, `FILT`, `DLY`) |
| **`SEQ`** | **4 Scenes (`A–D`) & Song Arranger**: launch/copy scenes or chain up to 8 sections (`1/2/4/8` bars each) |
| **`EDIT`** | **Track Pipeline `[SRC > B1 > B2 > B3]`** + **Live Autocomplete Snippets** on `PRESET` · **2nd press `EDIT`** = **Piano -> Code Step-Capture** |
| **`REC`** | **Piano -> Code Live-Capture** (loop recording + MusicLab timeline + live bottom-up compression) |
| **`ENV`** | **32 Synth Voices & Drum Kits** (8 per track) + `Tone`, `Decay`, `Level` |
| **`FX`** | **Cycle-Synced Stereo Ping-Pong Delay**, **Master DJ Filter (LP/HP)**, **Crush/Drive** & per-track Sends (keys `1–4`) |
| **`LFO`** | **Cyclic LFO Modulator** (`1/4c..4c`, `SIN/TRI/SQR/S&H`, targets `FILT/TONE/DLY/PAN`) with live waveform display |
| **`ARP`** | **Instant Pattern / Arp Generator** (`UP`, `DOWN`, `UPDN`, `RND`, `BASS`, `CHRD`, `BRK`, `EUCL`) + `SAVE` hot-swap |
| **`GLO`** | **FoxDot Global Scale**, **6 Auto Chord Progressions**, **EN/FR Language**, CPU/RAM telemetry & Flash Save |
| **`SEL`** | **Hold + WHITE `1–8`**: **Mute / Unmute `T1–T8`** (Shift!) · **Short press**: `EDIT` or `~` Rest in Step-Capture · **Long press (≥ 0.45 s)**: **Context-Aware ROM Help (EN/FR)** |
| **`SAVE`** | In `DRAFT` / `ARP`: commit with **quantized hot-swap at next cycle** · Elsewhere: **save all 4 Scenes + Song + FX to Flash** |
| **`PLAY`** | Start / Stop continuous cycle clock from any view |
| **`OCT-` / `OCT+`** | **Hybrid mode**: **`◄ / ►`** in `EDIT` (slots `SRC↔B1↔B2↔B3`), `SEQ` (Song steps `1..8`), and `Help` (pages `1..8`) · **Octave (`-2..+2`)** for live keyboard (`B9–16`) and `DRAFT` (`SEL + OCT-/+` for octave inside `EDIT`/`SEQ`) · **Hold both 5 s** = `UBOOT` |

> **Global Encoders**: **`SELECT`** switches active track (`T1..T8`) everywhere · **`ALGO`** adjusts **BPM (`40..240`)** everywhere · **`PRESET`** scrolls **Autocomplete Snippets** (`EDIT`), **Genre Packs** (`HOME`), **Voices** (`ENV`), or **Arp Styles** (`ARP`).

---

## 2. `HOME` — Global Live Code & 8 Full-Track Genre Packs

![Global Live Code](docs/screens/main.png)

- Displays the live Strudel/Sonic Pi code running on all 4 tracks (`bas(...)`, `plk(...)`, `led(...)`, `drm(...)`) with live playhead highlight and global FX/Harmony chain (`fx: i-VI-III-VII .dly(3/16)`).
- **`K1` (`PACK`)** or **`PRESET`** loads any of the **8 full-track genre packs** (`CYBER`, `ACID`, `LOFI`, `DUB`, `CHIP`, `AFRO`, `AMBI`, `DNB`), updating BPM, scale, progression, 4 synth voices, FX, LFO, and 4 cohesive scenes (`A–D`).
- **Clean Blank Boot (`INIT`)**: boots after the **REDOUTABLE submarine splashscreen** onto a silent blank canvas (`~`, no pre-applied blocks), ready to write from scratch or load any of the 8 genre packs via `K1 PACK` / `PRESET`.
- **8 Independent Tracks (`T1..T8`, MIDI Ch 1–8)**: Bank 1 (`T1 BAS`, `T2 PLK`, `T3 LED`, `T4 DRM`) + Bank 2 (`T5 SUB`, `T6 PAD`, `T7 SYN`, `T8 PRC`).
- **Juxtaposed Physical White/Black Keyboard Layout (`HOME` / `SEQ` / `EDIT` / `FX`)**:
  - **Bottom WHITE `1–8` (left)**: direct Track select `T1–T8` (auto-switches Bank `1–4` ↔ `5–8`).
  - **`SEL` + WHITE `1–8`**: **Mute / Unmute `T1–T8`** on the exact same keys (with live Mute LEDs shown while holding `SEL`!).
  - **Bottom WHITE `9–16` (right)**: **play the active track live** in the global FoxDot scale!
  - **Top BLACK `1–4`**: Scenes `A–D` (`HOME`/`SEQ`) or Slots `SRC/B1/B2/B3` (`EDIT`) · **BLACK `5–8`**: Copy Scene (`SEQ`) or Delay Sends `T5–T8` (`FX`) · **BLACK `9`**: **Bank Shift `T1-4 ↔ T5-8`** · **BLACK `10`**: Audition · **BLACK `11`**: Toggle `SONG`.

---

## 3. `SEQ` — Complete Song Arrangement (4 Scenes + 8-Step Chain)

![Scenes & Song](docs/screens/seq-song.png)

- **4 Scenes (`A` Intro, `B` Groove, `C` Break, `D` Drop)** each hold independent patterns, blocks, and mutes.
- **Top BLACK keys `1–4`**: quantized Scene launch (switches cleanly on next cycle boundary). **Top BLACK keys `5–8`**: copy active Scene into `A–D`. **Bottom WHITE keys `1–8`**: select `T1–T8` (`SEL + B1–8` = Mute). **`OCT-` / `OCT+`**: move cursor left/right across the 8 Song steps.
- **Song Mode (`K1 = SONG`)**: plays through the 8-step chain (`A B B C D D B A` default), `K2` Bars per scene (`1/2/4/8`), `K3` Edit step (`1..8`), `K4` Scene (`A/B/C/D/-`).

---

## 4. `EDIT` — Block Pipeline & Autocomplete Snippets

![Blocks & Autocomplete](docs/screens/edit-blocks.png)

- Navigate **`[SRC] ↔ [B1] ↔ [B2] ↔ [B3]`** with **`OCT-` / `OCT+`** (or Top Black `1–4` / `SEL`) and turn **`PRESET`** to browse **13 live-coding autocomplete recipes** (`.euc(5,8)`, `.euc(3,8)`, `.euc(7,12)`, `.ev(4,rev)`, `.ev(4,f2)`, `.ev(2,oct)`, `.fast(2)`, `.slow(2)`, `.deg(30%)`, `.scl(PMIN)`, ...) with instant audition and descriptions, then fine-tune with **`K1–K4`**.
- Press **`EDIT` a second time** (or **`REC`** for Live-Capture) to enter the **Piano -> Code Draft Editor** with MusicLab visual timeline and live compression (`SAVE` hot-swaps on next cycle).

![Piano -> Code](docs/screens/draft-piano.png)

---

## 5. `ENV` (32 Voices), `FX`, `LFO`, `ARP` & `GLO`

![32 Voices](docs/screens/env-voices.png) ![FX Delay](docs/screens/fx-delay.png) ![LFO](docs/screens/lfo.png) ![ARP](docs/screens/arp-gen.png)

- **`ENV`**: 8 synth/drum engines per track family (white keys `1–8` pick voice, white `9–16` audition scale, black `1–8` pick track `T1–T8`) + `K2 Tone`, `K3 Decay`, `K4 Level`.
- **`FX`**: Cycle-synced stereo ping-pong delay (`K1 Mix`, `K2 Div 1/8..1/3`), `K3 Master DJ Filter` (`LP <-> HP`), `K4 Crush/Drive`, top black keys `1–8` toggle Delay Sends for all 8 tracks `T1–T8`.
- **`LFO`**: Cyclic modulation (`K1 Rate 1/4c..4c`, `K2 Wave`, `K3 Depth`, `K4 Target FILT/TONE/DLY/PAN`).
- **`ARP`**: Instant pattern generator (`K1 Style`, `K2 Density`, `K3 Range`, `K4 Seed`) + `SAVE` hot-swap.
- **`GLO`**: `K1 Root`, `K2 FoxDot Global Scale`, `K3 Auto Chord Progression (6 choices)`, `K4 EN/FR Language`.
- **Context-Aware ROM Help (`Hold SEL`)**: 8 bilingual EN/FR cards in XIP (`0 B` RAM).
