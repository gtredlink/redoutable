# REDOUTABLE (`v0.4.2`) — Complete User Manual (EN)

**REDOUTABLE** is a standalone **"Live-Coding by Blocks" & Mathematical Synthesis** custom firmware for the **M-VAVE FM-1**, inspired by **Strudel / TidalCycles**, **Sonic Pi**, **FoxDot**, **MusicLab**, and **Loopmaster** — completely playable on the hardware with no computer keyboard.

---

## 1. Multi-Page Navigation & 14-Button Ergonomics

Every top-level button opens its view; **pressing it again** cycles through its numbered pages (`1/2`, `2/2` or `1/3`, `2/3`, `3/3`). Every confirmed action pops an informative **toast notification** in the header.

| Button | Role (1-Click / Multi-Page / Shift) |
| :--- | :--- |
| **`HOME`** | **Global Live Code Terminal** (8 tracks `T1..T8`, **72 Packs across 12 Styles × 6**, quick FX) |
| **`SEQ`** | **8 Scenes (`A–H`) & 16-Step Song Arranger** for complete track arrangement (each scene stores its own mutes, patterns & blocks) |
| **`EDIT`** | **Cycles 3 pages**: **`1/3 Blocks`** (**dynamic `[SRC > B1..B12 +]`**, **16 block types** + `ALGO` **48 recipes in 12 categories**) → **`2/3 Notes`** → **`3/3 Piano -> Code`** |
| **`REC`** | **Live Loop Capture** (`Piano -> Code` directly over the running cycle) |
| **`ENV`** | **Cycles 2 pages**: **`1/2 Voices & Math`** (32 Classic + **32 Math Formulas** via `SEL` Shift) ↔ **`2/2 Math Sculpt`** (`MOD / FOLD / P-ENV / NOISE`, saved in Flash) |
| **`FX`** | **Cycles 2 pages**: **`1/2 Delay & DJ Filter`** (Ping-Pong, LP/HP, Crush) ↔ **`2/2 Reverb & Chorus`** (Stereo Reverb, Size, BBD Chorus, Punch) |
| **`LFO`** | **Cyclic LFO Modulator** (`1/8c..8c`, 8 rates, 4 waveforms, **6 targets**: `FILT/TONE/DLY/PAN/REV/CHOR`) |
| **`ARP`** | **Instant Pattern Generator** (8 styles, density `1..16`, `1..3` oct, **64 seeds**) + **`TOP 10` (`TEST`)** before committing with `SAVE` |
| **`GLO`** | **Short press**: **`1/2 Tempo/Scale/Chords`** (`K1 BPM`, `K2 Root`, `K3 Scale`, `K4 Prog`) ↔ **`2/2 System/Lang/Flash`** · **Long press (≥ 0.45 s)**: **Bilingual ROM Help for the current page** (`K1` prev/next page, `K4` EN/FR); from GLO it opens the general Notation and Quick Start cards |
| **`SEL`** | **Pure `SHIFT` key**: `SEL + B1–8` Mute · `SEL + ALGO` Strudel categories / BPM, `SEL + K1` Math bank · `SEL + OCT-/+` Octave · `SEL + T11` Clear Block |
| **`SAVE`** | **Short press**: quick-save the whole project to the **selected slot** (8 tracks × 8 Scenes `A–H` × 12 dynamic blocks + Math Sculpt + FX + song) · **Long press (≥ 0.45 s)**: **8-slot save/load menu** (`K1` / White `1–8` pick, `SAVE` write, `PLAY` load) · In `DRAFT` / `ARP`: **quantized hot-swap at next cycle** |
| **`PLAY`** | Start / Stop the continuous cycle clock from any view |
| **`OCT-` / `OCT+`** | **Hybrid mode**: **`◄ / ►`** in `EDIT 1/3` (slots `SRC..B6`), `EDIT 2/3` (steps `1..8`), `SEQ` (Song steps `1..16`), and `Help` · **Octave (`-2..+2`)** for live keyboard (`B9–16`) and `DRAFT` · **Hold both 5 s** = `UBOOT` |

> **Encoders**: **`SELECT`** = Track `T1..T8` everywhere · **`ALGO`** = **48 Strudel Functions** in `EDIT 1/3` (`SEL + ALGO` = **12 categories**) or **all 72 Packs in order** on `HOME` (continues into the next Style) (`SEL + ALGO` = quick BPM) · **`PRESET`** = **12 Styles** on `HOME`, **Voices/Math** on `ENV`, **Styles** on `ARP`.

### Physical FM-1 Keyboard Mapping (Zero-Flicker LEDs)
- **Bottom WHITE `1–8` (left)**: Select Track `T1–T8` (`ENV 1/2`: pick Voice `1–8`; **`SEL + B1–8`**: **Mute / Unmute `T1–T8`** with live Mute LEDs!).
- **Bottom WHITE `9–16` (right)**: **Play the active track live** in the global FoxDot scale (and in `EDIT 2/3`: write notes directly into the active step!).
- **Top BLACK `1–8`**: **Scenes `A–H`** (`HOME`/`SEQ` — in `SEQ`, **`K4`** sets the scene letter of each song step), Slots `SRC..B6` (`EDIT 1/3`), Steps `1–8` (`EDIT 2/3`), FX Sends `T1–T8` (`FX`).
- **BLACK `9`**: **Bank Shift `T1–4 ↔ T5–8`** (`SEL + T9` = Next Scene) · **BLACK `10`**: **`TEST` (1–2 cycle solo audition even when stopped!)** · **BLACK `11`**: Toggle `SONG` (`SEL + T11` in `EDIT 1/3` = Clear Block).

---

## 2. `HOME` — Global Live Code & 72 Packs Across 12 Styles (6 per Style)

![Global Live Code](docs/screens/main.png)

- **Clean Blank Boot (`INIT`)**: boots silent after the **SNLE submarine splashscreen**, zero pre-applied blocks.
- **12 Styles (`PRESET`) × 6 Presets (`ALGO` or `K1`) = 72 Full-Track 8-Track Packs**:
  - **`CLUB`**: `CYBER, ACID, TECHNO, HOUSE, TRANCE, HARDTC` · **`CHILL`**: `LOFI, AMBI, CHILL, DRONE, DOWNTP, SLEEP`
  - **`BASS`**: `DUB, DNB, TRAP, GARAGE, JUNGLE, HALFTM` · **`RETRO`**: `CHIP, SYNTHW, ELECTR, DISCO, ITLDSC, VAPOR`
  - **`WORLD`**: `AFRO, ORIENT, LATIN, ZEN, BALKAN, REGGAE` · **`IDM`**: `IDM, GLITCH, MINIML, CINEMA, BREAKC, MICRO`
  - **`ACID`**: `303RAW, SQUELC, ACIDHS, ACIDTK, DETRT, RAVE` · **`MODUL`**: `TURING, WESTC, BUCHLA, KARPL, FORMNT, BYTEBT`
  - **`GROOV`**: `FUNK, NEOSUL, JAZHOP, BOOMB, NUJAZ, AFROBT` · **`DARK`**: `EBM, INDUS, DARKWV, WITCH, PHONK, CYBDK`
  - **`SPACE`**: `BERLIN, KOSMIK, PSYCHL, GOA, ORBIT, NEBULA` · **`LIVE`**: `STRUDL, ALGORV, TIDAL, SONCPI, POLYRY, CANON`

---

## 3. `EDIT` (`1/3`, `2/3`, `3/3`) — 12-Block Pipeline, Step Note Editor & Piano -> Code

![12-Block Pipeline 1/3](docs/screens/edit-blocks.png) ![Step Note Editor 2/3](docs/screens/edit-notes.png) ![Piano -> Code 3/3](docs/screens/draft-piano.png)

- **`EDIT 1/3` — Dynamic 12-Block Pipeline (`[SRC] > [B1..B12 +]`) — 16 Block Types & 48 `ALGO` Recipes**:
  - **Dynamic chain**: shows only active blocks plus one `+` slot at the end (`N/12` counter) — add a block on `+` and the next `+` appears automatically up to **12 chained blocks**!
  - **Core 8 blocks**: **`EUC`** (`0..32`), **`SCALE`** (`±24` transp, `±3` oct), **`EVERY`** (`1..16` cyc, 10 actions), **`DEGRADE`** (11 speeds `0.25x..8x`, rev, drop, swing), **`JUX / OFF`** (10 parallel actions & 9 canon offsets), **`PLY / STUT`** (`2x..16x` ratchets, `-7..+7` ramp), **`CHORD`** (9 voicings + inversions + 7 strums), **`ITER / PALIN`** (5 modes, `2..16` steps, accent & humanize).
  - **8 New Advanced Blocks (`v0.3.0`)**: **`CHUNK`** (TidalCycles moving slice `2..16` × 8 transforms), **`FILL`** (end-of-phrase rolls/snare bursts/pre-drop silences/risers), **`ECHO`** (rhythmic note/MIDI echo `1..8x` with feedback & per-bounce `±12` shift), **`ARP`** (live arpeggiator `UP/DOWN/UPDN/CONV/DIV/RND/OCT` — chains directly after `CHORD`!), **`MASK`** (12 binary rhythm gates + rotate & invert), **`ADD`** (12 per-track harmonic progressions), **`WALK`** (lockable Turing Machine random walk), and **`GATE`** (`0.15x..3.0x` duration + 6 dynamic velocity curves).
  - Turn **`ALGO`** for **48 ready-made recipes**, **`SEL + ALGO`** to jump the **12 categories** (`RHYTHM`, `TIME`, `HARMONY`, `JUX/OFF`, `GLITCH`, `EVOLVE`, `CHUNK`, `FILL`, `ECHO`, `ARP/MSK`, `MELODY`, `GROOVE`).
  - **Auto-seed on empty tracks**: applying a function on a blank `~` track seeds a starter motif automatically (`AUTO+`).
  - **`TEST` key (`TOP 10`)**: auditions the active track + pipeline solo for 1–2 cycles **even when `PLAY` is stopped**!
- **`EDIT 2/3` — Step-by-Step Note Editor**: edits the active track's existing `SRC` notes (`OCT-/+` / `K1` step cursor, `K2` note + audition, `K3` `NOTE / ~ / _`, `K4` velocity, `B9–16` write notes).
- **`EDIT 3/3` / `REC` — Piano -> Code**: 27-key step or live loop capture with AST compression (`SAVE` hot-swaps on next cycle).

---

## 4. `ENV` (`1/2`, `2/2`) — 64 Voices & Mathematical Formula Lab

![64 Voices 1/2](docs/screens/env-voices.png) ![Math Sculpt 2/2](docs/screens/env-math.png)

- **`ENV 1/2`**: **Bank 1 (`1..8`)** = 32 Classic Synth & Drum engines; **`SEL` Shift → Bank 2 (`9..16`)** = **32 Pure Mathematical Formulas** (`WaveF`, `Phase`, `Karpl`, `RingM`, `AddHv`, `SyncS`, `Formt`, `ByteB` + `FMDrM`, `Modal`, `Glitc`, `ZapDr`, `Sub8M`, `Metal`, `WoodM`, `Noise`).
- **`ENV 2/2` (`MATH SCULPT`)**: live formula equation + 4 sculptable per-track parameters (`K1 MOD`, `K2 FOLD`, `K3 P-ENV`, `K4 NOISE/SUB`) saved in Flash `v5`.

---

## 5. `FX` (`1/2`, `2/2`), `LFO`, `SEQ`, `ARP` & `GLO` (`1/2`, `2/2`)

![FX Delay 1/2](docs/screens/fx-delay.png) ![FX Reverb 2/2](docs/screens/fx-reverb.png) ![LFO](docs/screens/lfo.png) ![GLO Tempo 1/2](docs/screens/global.png)

- **`FX 1/2`**: Stereo Ping-Pong Delay (`DLY`, `TIME 1/16..1/2`, 8 divisions), `DJ Filter`, `Crush/Drive` + `TOP 1–8` Sends.
- **`FX 2/2`**: **Stereo Schroeder Reverb** (`REV`, `SIZE`), **Stereo BBD Chorus** (`CHOR`), **Analog Punch** (`PNCH`).
- **`LFO`**: `1/8c..8c` (8 rates), `SIN/TRI/SQR/S&H`, 6 targets (`FILT/TONE/DLY/PAN/REV/CHOR`).
- **`SEQ`**: **8 Scenes `A–H`** (`TOP 1–8` launch; `K4` sets each song step’s scene letter) + **16-step Song** (`1..16` bars per step, `OCT-/+` scrolls `1–8 / 9–16`). The **16-step song chain sits at the top**, with scenes A–H below; each scene remembers its own per-track mutes, patterns & blocks.
- **`GLO 1/2`**: **`K1 BPM (40..240)`**, `K2 Root`, `K3 Scale`, `K4 Auto Chord Prog`. **`GLO 2/2`**: `K1 Lang (default EN)`, `K2 BPM`, `K3 Bank`, `K4 Panic` + telemetry. **`Hold GLO`**: ROM Help for the current page; from GLO, general Notation/Quick Start. `K1` pages, `K4` language.

![ROM Help — Notation](docs/screens/help-en.png)

---

## 6. `SAVE` — 8 Project Slots & Quick Save

![Save & Load Slots](docs/screens/save-slots.png)

- **Quick save:** a short `SAVE` press writes the complete project (8 tracks × 8 scenes × 12 blocks, Math Sculpt, FX, song chain and language) to the **currently selected slot**, then refreshes the boot copy. The toast shows `SLOT n SAVED`.
- **Slot menu:** hold `SAVE` for ≥ 0.45 s to open the 8-slot browser. Empty slots show `EMPTY`; used slots show their pack, scene and BPM.
- **Pick a slot:** turn `K1` (wrap-around) or press White `1–8` (`SLOT 1..8`).
- **Write:** press `SAVE`. Overwriting a used slot asks for confirmation (`OVERWRITE SLOT n`), then a second `SAVE` within 2.5 s writes it.
- **Delete:** inside the slot menu only, press `SEL` + `SAVE` on a used slot. After `DELETE SLOT n?`, a second `SEL` + `SAVE` within 2.5 s erases it; the live project and the boot copy are untouched.
- **Load:** press `PLAY`. The slot is restored immediately and also becomes the boot state.
- **Close:** `HOME`, `GLO`, or any top-level page button (`SEQ`, `EDIT`, `ENV`, `FX`, `LFO`, `ARP`, `REC`).
- A factory-fresh REDOUTABLE starts on `SLOT 1`; after that the last saved/loaded slot is remembered.
- In `DRAFT` and `ARP`, a **short** `SAVE` keeps its original role (commit the draft / apply the generated pattern at the next cycle); a long press still opens the slot menu.

---

## 7. Practical Use Cases

1. **Zero-to-Groove (`INIT`)**: Pick `T4` (`B4`) → `EDIT` → turn `ALGO` to `.euc(5,8)` (auto-seeds `x - o *`) → `OCT+` (`B2`) → `SEL + ALGO` → `GLITCH` → `.ply(3)` → hit **`TOP 10` (`TEST`)** to hear solo → switch to `T1` → `ARP` (`BASS`) → `SAVE` → `PLAY`!
2. **Edit Preset Melodies Note-by-Note**: Load **`RETRO / SYNTHW`** (`PRESET` then `ALGO`) → pick `T3` → press `EDIT` twice (`2/3 Notes`) → move with `OCT-/+`, tweak `K2 NOTE` or play `B9–16` to rewrite steps live!
3. **Design & Save a Custom Math Synth**: Open `ENV 1/2` → `SEL + B1` (`WaveF`) or `SEL + B7` (`Formt`) → press `ENV` (`2/2 Sculpt`) → shape `MOD / FOLD / PENV / NOIS` → open `FX 2/2` and raise `REV` & `CHOR` → press **`SAVE`**!
4. **Arrange a Complete Song**: Open `SEQ`, trigger all 8 Scenes `A–H` (`TOP 1–8`), set each song step’s scene letter with `K4`, enable `K1 = SONG` (`TOP 11`), set `K2 BARS` (`1..16`), and edit the 16-step chain with `OCT-/+` + `K4`.
5. **External MIDI Live-Coding Brain**: Connect USB (`REDOUTABLE FM-1`) or TRS MIDI Out — all 8 tracks output MIDI Ch 1–8 with `.jux()`, `.chd()`, `.ply()`, `.euc()`, and `.iter()` live!
