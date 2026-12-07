# Licensing & Credits

**REDOUTABLE** is licensed under the **GNU General Public License v3.0 only (`GPL-3.0-only`)**. See [LICENSE](LICENSE).

## Reused Components

| Component | Source / Author | License | Notes |
| :--- | :--- | :--- | :--- |
| AC7911 HAL, OTA loader, USB MIDI/UAC, LCD/GFX, Storage, Build tools | [Felucca](https://github.com/kurogedelic) — Leo Kuroshita / Hügelton Instruments & community (`fm1-base`, `X0X`, `Niagara Drift`) | GPL-3.0-only | Bare-metal BSP for the M-VAVE FM-1 (`firmware/hal/`, `firmware/loader/`, `firmware/src/{lcd,gfx,libc,usb,midi_uart,ota,storage}.c`, `tools/`) |
| `web-sim/fm1_web.wasm` & simulator frontend | `fm1-emu` WebAssembly FM-1 hardware emulator | MIT / GPL-3.0 | Browser-based FM-1 hardware simulator |
| Barlow Semi Condensed font (`assets/fonts/`) | Jeremy Tribby (Barlow) | SIL OFL 1.1 | Rendered into bitmap tables at build time via `tools/gen_font.py` |

No JieLi AC79 SDK files are committed to this repository; they are fetched separately at build time via `$AC79_SDK`.
