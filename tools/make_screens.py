#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
"""Capture real 240x240 LCD screenshots from fm1-emu into docs/screens/*.png."""
import os
import subprocess
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
EMU  = Path(os.environ.get("FM1_EMU", str(Path.home() / "fm1-emu" / "fm1-emu")))
FWSC = ROOT / "web-sim" / "redoutable-current.fwsc"
OUT  = ROOT / "docs" / "screens"
WORK = ROOT / "work"

# Each scenario: (filename, keys_script, snap_ms, total_ms)
SCENES = [
    # 1. Main view (T2 active, B1=EUC 5/8, playing with sonar bar & playhead!)
    ("main.png", "150:PLAY", 520, 560),
    # 2. Main view on T4 Drums (SRC slot selected: CYC / TRNS / TONE / LVL)
    ("src-drums.png", "150:PLAY,220:n7,280:n0", 480, 520),
    # 3. Draft Editor Step-Capture (Piano -> Code with MusicLab timeline + live `0 2 [4 5] ~`!)
    # F3=53 -> n7=C4(60->deg0), ENV(_), n10=Eb4(63->deg2), ENV(_), n14=G4(67->deg4), n15=Ab4(68->deg5)
    ("draft-piano.png", "160:EDIT,210:n7,250:ENV,290:n10,330:ENV,370:n14,410:n15", 500, 540),
    # 4. Global & Project screen (FoxDot scale, CPU/RAM telemetry, Flash status)
    ("global.png", "160:GLO", 320, 360),
    # 5. Built-in ROM Help (FR)
    ("help-fr.png", "160:ARP", 320, 360),
    # 6. Built-in ROM Help (EN, page 2/6)
    ("help-en.png", "160:ARP,220:enc2:-1,260:enc0:+1", 380, 420),
]


def main():
    if not EMU.exists():
        raise SystemExit(f"fm1-emu not found at {EMU}")
    if not FWSC.exists():
        raise SystemExit(f"firmware not found at {FWSC}; run ./build.sh first")
    OUT.mkdir(parents=True, exist_ok=True)
    WORK.mkdir(parents=True, exist_ok=True)

    for fname, keys, snap_ms, total_ms in SCENES:
        bmp = WORK / f"lcd_{snap_ms}.bmp"
        if bmp.exists():
            bmp.unlink()
        cmd = [str(EMU), "--fwsc", str(FWSC), "--keys", keys,
               "--ms", str(total_ms), "--snap", str(snap_ms), "--quiet"]
        r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
        if r.returncode != 0 or not bmp.exists():
            sys.stderr.write(r.stdout + r.stderr)
            raise SystemExit(f"failed to capture {fname}")
        img = Image.open(bmp)
        dst = OUT / fname
        img.save(dst, "PNG")
        print(f"captured {dst.relative_to(ROOT)} ({img.size[0]}x{img.size[1]})")


if __name__ == "__main__":
    main()
