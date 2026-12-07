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

SCENES = [
    ("splash.png",       "", 450, 500),
    ("init-blank.png",   "260:HOME", 440, 480),
    ("main.png",         "260:HOME,320:enc2:+1,380:PLAY", 640, 680),
    ("seq-song.png",     "260:HOME,320:enc2:+1,380:PLAY,440:SEQ", 620, 660),
    ("edit-blocks.png",  "260:HOME,320:enc2:+1,380:PLAY,440:EDIT,500:enc6:+1", 660, 700),
    ("draft-piano.png",  "260:HOME,310:EDIT,360:EDIT,400:n7,440:ENV,480:n10,520:ENV,560:n14,600:n15", 680, 720),
    ("env-voices.png",   "260:HOME,320:ENV", 460, 500),
    ("fx-delay.png",     "260:HOME,320:enc2:+1,380:FX", 500, 540),
    ("lfo.png",          "260:HOME,320:PLAY,380:LFO,440:enc4:+8", 600, 640),
    ("arp-gen.png",      "260:HOME,320:ARP,380:enc2:+2", 520, 560),
    ("global.png",       "260:HOME,320:GLO", 460, 500),
    ("help-fr.png",      "260:HOME,310-860:SCL", 920, 960),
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
