# Releasing REDOUTABLE

REDOUTABLE follows the same disciplined Gitflow as Sillage: **work on `develop`, release on `main`, tag `vX.Y.Z` on `main`**.

## Branches

| Branch | Purpose | CI |
| :--- | :--- | :--- |
| `develop` | Day-to-day features, DSP/UI work and fixes | `tests.yml` on every push and PR |
| `main` | Released history; only merges from `develop` | `tests.yml` on every push |
| Tag `vX.Y.Z` (on `main`) | Annotated release tag | `release.yml` builds, attests (`zvenson/fm1-build`) and publishes `redoutable-X.Y.Z.fwsc` |

## SemVer Policy (starting at `v0.0.1`)

- **Patch (`0.0.1` → `0.0.2` → `0.0.3` ...)**: Bug fixes, DSP/UI tweaks, small incremental improvements (most frequent).
- **Minor (`0.0.x` → `0.1.0`)**: New transformation block, major new view, or significant new audio/MIDI capability.
- **Major (`0.x.y` → `1.0.0`)**: Feature-complete, hardware-validated milestone.

## Release Checklist

1. **Work on a clean `develop` branch.**
2. **Run tests & build the release package:**
   ```bash
   ./tests/run_tests.sh
   ./build.sh --release X.Y.Z
   ```
   Verify `float-only`, `zero-heap`, `hal/`-only MMIO, and RAM/POOL/XIP budgets.
3. **Audit audio & screenshots** when sound or UI changed (`python3 tools/make_screens.py` + `fm1-emu --wav`).
4. **Sync docs & metadata in the same commit:**
   - `CHANGELOG.md`, `README.md`, `REDOUTABLE_MANUAL.md`, `REDOUTABLE_MANUAL_EN.md`, `web-sim/firmwares.json`, `tools/build.py` default `VERSION`.
   - Copy `build/redoutable-X.Y.Z.fwsc` and updated manuals to the local ROM collection (`~/Documents/m-wave-fm1-firmware/`).
5. **Commit & push `develop`**, then merge into `main` and tag:
   ```bash
   git push origin develop
   git switch main && git pull --ff-only
   git merge --no-ff develop -m "release: vX.Y.Z"
   git push origin main
   git tag -a vX.Y.Z -m "REDOUTABLE X.Y.Z"
   git push origin vX.Y.Z
   git switch develop
   ```
