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

# Note: fm1-emu holds single-timestamp button presses ~100 ms, and splashscreen skips at >200 ms.
# Space consecutive button presses by >= 180 ms starting at 440 ms after 260:HOME!
SCENES = [
    ("splash.png",       "", 450, 500),
    ("init-blank.png",   "260:HOME", 460, 500),
    ("main.png",         "260:HOME,440:enc2:+1,520:PLAY", 760, 800),
    ("seq-song.png",     "260:HOME,440:enc2:+1,520:PLAY,640:SEQ", 820, 860),
    ("edit-blocks.png",  "260:HOME,440:enc2:+1,520:PLAY,640:EDIT,820:enc1:+1", 960, 1000),
    ("edit-notes.png",   "260:HOME,440:enc2:+1,520:EDIT,720:EDIT", 900, 940),
    ("draft-piano.png",  "260:HOME,440:EDIT,640:EDIT,840:EDIT,1040:n7,1140:ENV,1240:n10,1340:n14", 1500, 1540),
    ("env-voices.png",   "260:HOME,440:ENV", 620, 660),
    ("env-math.png",     "260:HOME,440:ENV,640-760:SCL,680:n0,880:ENV", 1040, 1080),
    ("fx-delay.png",     "260:HOME,440:enc2:+1,540:FX", 720, 760),
    ("fx-reverb.png",    "260:HOME,440:enc2:+6,540:FX,740:FX", 920, 960),
    ("lfo.png",          "260:HOME,440:PLAY,560:LFO,720:enc4:+8", 880, 920),
    ("arp-gen.png",      "260:HOME,440:ARP,640:enc2:+2", 800, 840),
    ("global.png",       "260:HOME,440-490:GLO", 660, 700),
    ("help-en.png",      "260:HOME,440:GLO,700-1200:GLO", 1240, 1280),
    ("help-fr.png",      "260:HOME,440:GLO,700-1200:GLO,1240:K4:+1", 1320, 1360),
    ("save-slots.png",   "260:HOME,440:enc2:+1,620:SAVE,840-1340:SAVE,1520:enc2:+1,1720:SAVE,1980:HOME,"
                         "2180:enc2:+1,2380-2880:SAVE,3040:enc2:+1,3240:SAVE,3480:HOME,3680:enc2:+1,"
                         "3880-4380:SAVE", 4450, 4550),
]


def main():
    if not EMU.exists():
        raise SystemExit(f"fm1-emu not found at {EMU}")
    if not FWSC.exists():
        raise SystemExit(f"firmware not found at {FWSC}; run ./build.sh first")
    OUT.mkdir(parents=True, exist_ok=True)
    WORK.mkdir(parents=True, exist_ok=True)

    only = set(sys.argv[1:])
    for fname, keys, snap_ms, total_ms in SCENES:
        if only and fname not in only:
            continue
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
