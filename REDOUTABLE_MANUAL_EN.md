# User Manual — REDOUTABLE (`v0.0.1`)

**REDOUTABLE** turns the **M-VAVE FM-1** into a standalone *live-coding by blocks* groovebox (and 4-channel MIDI sequencer), blending the most productive ideas from **Strudel / TidalCycles**, **FoxDot**, **Sonic Pi**, **MusicLab**, and **Loopmaster** — with zero computer keyboard required.

---

## 1. Core Concepts: Continuous Cycles & Block Pipelines

1. **Time runs in continuous cycles `[0.0 .. 1.0)`** (default 1 bar of 4 beats, shown by the top **Sonar Phase Bar**).
   - 2 items (`0 2`) play as half-notes (`0.0`, `0.5`).
   - 3 items (`0 2 4`) naturally play as **triplets** (`0.0`, `0.333`, `0.666`).
   - 5 items play as **quintuplets** (`0.0`, `0.2`, `0.4`, `0.6`, `0.8`).
   - Square brackets `[4 5]` evenly subdivide their slice; `~` is a rest; `_` holds/extends the previous note.
2. **4 Independent Tracks**:
   - **`T1 BAS`** (Cyan): 2-op FM Bass + SVF filter · MIDI Ch 1
   - **`T2 PLK`** (Amber): 3-voice FM Pluck / Keys · MIDI Ch 2
   - **`T3 LED`** (Violet): Detuned Lead + filter envelope · MIDI Ch 3
   - **`T4 DRM`** (Green): Synthesized Drums (`x` Kick, `o` Snare, `-` Hat, `*` Perc) · MIDI Ch 4 (GM 36/38/42/47)
3. **Linear Pipeline per Track**:
   `[SRC: PatternTree] > [BLOCK 1] > [BLOCK 2] > [BLOCK 3]`

---

## 2. Main View (`HOME`)

![Main View](docs/screens/main.png) ![SRC Drums View](docs/screens/src-drums.png)

### Normal Mode Controls (`MAIN`)

| Control | Action |
| :--- | :--- |
| **`PLAY`** | Start / Stop the continuous cycle clock (from any view) |
| **`SELECT` encoder** | Switch active track (`T1`–`T4`) |
| **`ALGO` encoder** | Adjust **BPM** (`40..240`, from any view) |
| **`PRESET` encoder** | Change active block type (`OFF`, `EUC`, `SCALE`, `EVERY`, `DEGRADE`) |
| **`K1` – `K4`** | Direct edit of the 4 parameters of the active slot (`SRC` or `B1..B3`) |
| **`SEL` (short press)** | Cycle active slot (`SRC` → `B1` → `B2` → `B3`) |
| **`SEL` (long press ≥ 0.45 s)** | Open / Close **Built-in ROM Help (EN/FR)** |
| **`ARP`** | Direct toggle for **Built-in ROM Help** |
| **`ENV`** | Quick jump to `SRC` slot |
| **`FX`** | Mute / Unmute active track |
| **`EDIT`** | Enter **Step-Capture Draft Editor (Piano -> Code)** for `SRC` |
| **`REC`** | Enter **Live-Capture Draft Editor (Loop)** for `SRC` |
| **`GLO`** | Open **Global & Project** view (Global Scale, Language, Master Drive) |
| **`SAVE`** | Save full project state to **Flash** |

### 27-Key Mini-Keyboard in Normal Mode
- **Keys `1–4`**: Direct slot select (`SRC`, `B1`, `B2`, `B3`).
- **Keys `5–8`**: Direct track select (`T1`, `T2`, `T3`, `T4`).
- **Keys `9–12`**: Instant **Mute / Unmute** for `T1`–`T4`.
- **Keys `13–27`**: **Live play / audition** on the active track.

---

## 3. Transformation Blocks & `SRC` Slot

Every slot exposes exactly **4 parameters** on `K1–K4`:

| Slot / Block | `K1` | `K2` | `K3` | `K4` |
| :--- | :--- | :--- | :--- | :--- |
| **`SRC`** (Source) | **Cycles** (`0.5 / 1 / 2 / 4`) | **Transpose** (`-12..+12`) | **Tone** (`0..100%`) | **Level** (`0..100%`) |
| **`EUC`** (Euclidean) | **Pulses** (`0..16`) | **Steps** (`1..16`) | **Rotation** (`0..15`) | **Probability** (`0..100%`) |
| **`SCALE`** (Scale) | **Scale** (`MAJ`, `MIN`, `DOR`, `PHRY`, `LYD`, `MIXO`, `PMAJ`, `PMIN`, `CHRM`) | **Root** (`C..B`) | **Transpose** (`-12..+12`) | **Octave** (`-2..+2`) |
| **`EVERY`** (Conditional) | **Every N cycles** (`1..8`) | **Action** (`REV`, `FST2`, `OCT+`, `MUTE`) | **Intensity** (`0..100%`) | **Offset** (`0..7`) |
| **`DEGRADE`** (Time) | **Speed** (`0.5x`, `1x`, `2x`) | **Reverse** (`OFF / ON`) | **Drop Prob** (`0..100%`) | **Swing / Humanize** (`0..100%`) |

> **FoxDot Global Scale:** When a melodic track has no `SCALE` block of its own, relative degrees (`0 2 4...`) automatically follow the global Root & Scale configured in **`GLO`**.

---

## 4. "Piano -> Code" Draft Editor (`EDIT` / `REC`)

![Draft Editor](docs/screens/draft-piano.png)

Draft mode lets you play patterns directly on the mini-keyboard with a **MusicLab-style visual timeline** and **live bottom-up Strudel compression** (e.g., `[0, _, 2, _, 4, 5, ~, ~]` → `0 2 [4 5] ~`).

- **Step-Capture (`EDIT`)**:
  - Mini-keyboard switches to a full **27-key piano (`F3..G5`, `OCT-/+` shifts octave)** with live synth audition.
  - Pressing a key appends the note; **`SEL`** inserts a rest `~`; **`ENV`** inserts a hold `_`; **`GLO`** undoes last step; **`FX`** clears the grid.
- **Live-Capture (`REC`)**:
  - Automatically starts playback if stopped and records live notes into the raw capture buffer (`RawEvent`), quantized and compressed in real time.
  - **`GLO`** undoes the last recorded note; **`FX`** clears the take.
- **Draft Knobs `K1–K4`** (re-quantize & re-compress live):
  - **`K1` (`GRID`)**: Quantize grid (`4`, `8`, `12`, `16`).
  - **`K2` (`CYC`)**: Pattern length in cycles (`0.5`, `1`, `2`, `4`).
  - **`K3` (`MODE`)**: **`REL`** (relative scale degrees `0 2 4`) vs **`ABS`** (absolute MIDI notes `C4 E4`).
  - **`K4` (`LEG`)**: Legato / Density (`0..100%`) — converts trailing rests into holds `_` for tighter compression.
- **Commit (`SAVE`)**:
  - While playing, queues a **Sonic Pi `live_loop` quantized hot-swap** (indicated by a gold pip on the track pill) that seamlessly applies at the next cycle boundary.
  - **`HOME`** cancels without altering the live track.

---

## 5. Global (`GLO`), Built-in ROM Help & Flash Save

![Global](docs/screens/global.png) ![ROM Help EN](docs/screens/help-en.png)

- **`GLO` View**:
  - `K1` Global Root (`C..B`), `K2` Global Scale, `K3` UI & ROM Help Language (`EN / FR`), `K4` Master Drive (`0..100%`).
  - Displays live **CPU0** load, **RAM** usage, and Flash save status.
  - Press **`SAVE`** to persist all 4 tracks, blocks, BPM, global scale, and language to Flash (`OBJ_PROJ`).
- **Built-in ROM Help (`Hold SEL` or `ARP`)**:
  - 6 bilingual reference cards stored in XIP flash (`0 B` RAM). Scroll with `SELECT` or `OCT-/+`; switch `EN ↔ FR` with `K1`.
- **Firmware Update (OTA / UBOOT)**:
  - Hold **`OCT-` + `OCT+`** for 5 seconds to enter `UBOOT` update mode, then flash with `m-flasher`.
