# Changelog

All notable changes to **REDOUTABLE** follow [Semantic Versioning](https://semver.org/) starting at `v0.0.1`.

## [0.0.1] — 2026-12-07

### Added
- **Pure C++11 Continuous-Cycle Core (`core/`)**:
  - Zero-allocation `PatternTree` AST (`MAX_TREE_NODES = 64`), supporting `REST` (`~`), `HOLD` (`_`), `NOTE` (MIDI absolute or relative scale degree `-12..+24`), and arbitrary `SUBGROUP` (`[ ... ]`) nesting (triplets, quintuplets, polyrhythms).
  - Deterministic continuous-phase evaluator `[0.0f, 1.0f)` with cycle wrap-around protection and live AST leaf tracking.
  - Bottom-up recursive compression (`quantizeToGrid` + `compressSlice`) turning `[0, _, 2, _, 4, 5, ~, ~]` into canonical `0 2 [4 5] ~`, plus FoxDot-inspired drum glyphs (`x o - *`).
- **4-Track Linear Block Pipeline**:
  - 4 independent tracks (`T1 Bass`, `T2 Pluck`, `T3 Lead`, `T4 Drums`), each `[SRC] -> [B1] -> [B2] -> [B3]`.
  - 4 transformation blocks mapped 1:1 to `K1..K4`: **`EUC`** (Euclidean Pulses/Steps/Rotation/Prob), **`SCALE`** (9 scales, Root, Transpose, Octave), **`EVERY`** (`REV`, `FAST 2`, `OCT+`, `MUTE` every N cycles + Offset), and **`DEGRADE`** (`0.5x/1x/2x`, Reverse, Drop Prob, Swing/Humanize).
  - **FoxDot Global Scale** shared across melodic tracks + **Sonic Pi `live_loop` hot-swap** applying edited patterns cleanly at the next cycle boundary.
- **Internal 4-Track Synth & MIDI Out**:
  - Lightweight pure-`float` 4-track synth (FM Bass, 3-voice FM Pluck, Detuned Lead, Synthesized Drums `x o - *`) obeying AC7911 SVF stability guardrails (`~8%` CPU0 in emulation), paired with simultaneous **USB MIDI & TRS MIDI Out (Channels 1–4)** with automatic Note Off gating.
- **Submarine Terminal 240×240 Canvas UI & Piano -> Code Editor**:
  - 3-band Canvas renderer with per-track color coding, continuous Sonar phase bar, live AST playhead highlight, and dirty-hash SPI throttling.
  - **Piano -> Code Draft Editor** (`EDIT` Step-Capture & `REC` Live-Capture) featuring a **MusicLab-inspired visual timeline**, live compressed one-liner preview, immediate audio audition, and `K1–K4` live re-compression (`Grid`, `Cycles`, `Rel/Abs`, `Legato`).
  - **Built-in Bilingual On-Device Help in ROM (EN & FR)**: 6 cards stored strictly in XIP flash (`0 B` RAM), accessible anytime via `Hold SEL` or `ARP`.
  - **Safe Flash Persistence (`OBJ_PROJ` at `0xFC000`)** with FNV-1a dirty guard to avoid unnecessary Flash erases.
- **Build, Tests & WASM Simulator**:
  - Automated `pi32v2` build (`./build.sh --release 0.0.1`) enforcing zero soft-double, zero heap, and `hal/`-only MMIO isolation.
  - Native C++11 unit test suite (`./tests/run_tests.sh`) and browser WASM simulator (`./run-sim.sh` via `web-sim/fm1_web.wasm`).
