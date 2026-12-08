# Licensing, Credits & DSP Attributions

**REDOUTABLE** is licensed under the **GNU General Public License v3.0 only (`GPL-3.0-only`)**. See [LICENSE](LICENSE).

## Reused Open-Source Components

| Component | Source / Author | License | Notes |
| :--- | :--- | :--- | :--- |
| AC7911 HAL, OTA loader, USB MIDI/UAC, LCD/GFX, Storage, Build tools | [Felucca](https://github.com/hugelton/Felucca) — Leo Kuroshita / Hügelton Instruments & community (`fm1-base`, `zvenson/fm1-build`) | GPL-3.0-only | Bare-metal BSP for the M-VAVE FM-1 (`firmware/hal/`, `firmware/loader/`, `firmware/src/{lcd,gfx,libc,usb,midi_uart,ota,storage}.c`, `tools/`) |
| `web-sim/fm1_web.wasm` & simulator frontend | [fm1-emu](https://github.com/joakimeriksson/fm1-emu) — Joakim Eriksson & `fm1-build` community | MIT / GPL-3.0 | Browser-based WebAssembly FM-1 hardware emulator |
| Barlow Semi Condensed font (`assets/fonts/`) | Jeremy Tribby (Barlow) | SIL OFL 1.1 | Rendered into bitmap tables at build time via `tools/gen_font.py` |
| AC7911 DSP stability guardrails & SPI dirty-hash pattern | [Sillage](https://github.com/gtredlink/sillage) — `gtredlink` | GPL-3.0-only | Chamberlin SVF / 4-pole Ladder clamping, `.pool` DMA audio buffer sizing, `OBJ_PROJ` Flash safety |

## Textbook DSP Algorithms (Clean-Room C / C++11 Implementations)

All synthesis engines, pattern transformations, and stereo effects in `core/` and `firmware/src/dsp/` are clean-room single-precision `float` implementations of classic public-domain / academic DSP algorithms (zero code copied from proprietary or third-party synths):

- **Bjorklund / Bresenham Euclidean Rhythms** — Godfried Toussaint (2005), *"The Euclidean Algorithm Generates Traditional Musical Rhythms"*.
- **Schroeder / Moorer Stereo Reverb** — M. R. Schroeder (1962) / J. A. Moorer (1979): 4 parallel damped prime-length comb filters + 2 stereo allpass diffusers in `.pool`.
- **Chamberlin State-Variable Filter (SVF)** & **Huovilainen/Stilson 4-Pole Transistor Ladder Filter** — classic digital filter topologies with AC7911 stability clamps (`fc <= 0.45`, `q >= 0.72`, `g <= 0.34`, `res <= 1.60`).
- **Mathematical Synthesis Formulas (`ENV` Bank 2)** — classic textbook waveshaping and physical modeling: Chebyshev Wavefolding (West-Coast synthesis), Casio-style Phase Distortion (Ishibashi 1984), Spectral Karplus-Strong plucked harmonics, Ring Modulation, Additive Harmonic Series, Hard Oscillator Sync, VOSIM Formant Synthesis (Kaegi & Tempelaars 1978), Modal Resonators, and Algorithmic Bytebeat (Viznut 2011).
- **Stereo BBD Chorus** — dual-phase modulated delay line in `.pool`.

## Live-Coding Paradigm Inspirations

REDOUTABLE's standalone workflow and notation are conceptually inspired by (no code reused):
- **[Strudel](https://strudel.cc/)** & **[TidalCycles](https://tidalcycles.org/)** (Alex McLean, Felix Roos & contributors) — continuous `[0..1)` cycle time, mini-notation (`~`, `_`, `[...]`), `.euc()`, `.every()`, `.jux()`, `.off()`, `.ply()`, `.stut()`, `.iter()`, `.palindrome()`, `.degrade()`.
- **[Sonic Pi](https://sonic-pi.net/)** (Sam Aaron) — quantized `live_loop` hot-swapping, `with_fx` readability, autocomplete-friendly musical recipes.
- **[FoxDot](https://foxdot.org/)** (Ryan Kirkbride) — global scale-relative degree notation (`0 2 4 5`) and auto chord progressions.
- **Chrome Music Lab** & **Loopmaster** — visual piano-roll-to-code timeline and quantized 4-scene live performance.

## Build & AI Transparency

- No JieLi AC79 SDK files are committed to this repository; they are fetched separately at build time via `$AC79_SDK`.
- This firmware was **vibecoded with Gemini Neon** by `gtredlink`.
