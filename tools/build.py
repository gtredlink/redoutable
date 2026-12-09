#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
# Build system adapted from Felucca (Leo Kuroshita / Hugelton Instruments).
"""Build REDOUTABLE: app (C + C++11 core), OTA update loader, and installable .fwsc package.

  tools/build.py [--release X.Y[.Z]]
"""
import argparse
import hashlib
import os
import platform
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
FW  = SRC / "firmware"
CORE = SRC / "core"
OUT = SRC / "build"
GEN = OUT / "gen"
LDR = OUT / "loader"
sys.path.insert(0, str(SRC / "tools"))
import fm1pkg_make  # noqa: E402
import lz4blk       # noqa: E402

APP_XIP     = 0x02000120
APP_SLOT    = fm1pkg_make.APP_SLOT
LOADER_LOAD = 0x01C0A800
LOADER_NAME = b"usb_hid_ota.bin"

CFLAGS = ["-Os", "-ffunction-sections", "-fno-builtin", "-Wall", "-Wno-unused-function"]
FPU    = ["-mcpu=r3", "-mfprev1", "-ffp-contract=off"]
IR_FILES = []

SDK_SHA256 = {
    "uboot.boot": "4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4",
    "cfg_tool.bin": "276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b",
    "cfg/eq_cfg_hw.bin": "41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d",
}

# Stable identity: the Hub requires one card per FM-1_ number, so new versions
# keep the same identity instead of deriving it from the version digits.
PRODUCT = "FM-1_4700402"
VERSION = "0.4.2"


def toolchain():
    tc = os.environ.get("JIELI_TOOLCHAIN")
    if not tc or not (Path(tc) / "pi32v2" / "bin" / "clang").exists():
        raise SystemExit("JIELI_TOOLCHAIN must point at the JieLi Linux toolchain (~/.jieli/toolchain)")
    return Path(tc).resolve()


def tc(tool, *args):
    rel = [str(Path(a).resolve().relative_to(SRC)) if isinstance(a, Path) else a for a in args]
    if tool == "cc":
        tool, rel = "pi32v2/bin/clang", ["-target", "pi32v2", *rel]
    elif tool == "cxx":
        tool, rel = "pi32v2/bin/clang++", ["-target", "pi32v2", *rel]
    cmd = [str(toolchain() / tool), *rel]
    r = subprocess.run(cmd, cwd=SRC, capture_output=True, text=True)
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr)
        raise SystemExit(f"build: {tool} failed")
    if r.stderr.strip():
        sys.stderr.write(r.stderr)
    return r.stdout


def tc_all(*cmds):
    with ThreadPoolExecutor(min(len(cmds), int(os.environ.get("RED_JOBS", "4")))) as ex:
        return list(ex.map(lambda c: tc(*c), cmds))


def generate():
    GEN.mkdir(parents=True, exist_ok=True)
    cmd = [sys.executable, str(SRC / "tools" / "gen_font.py"), str(GEN / "felucca_font.h")]
    r = subprocess.run(cmd, capture_output=True, text=True)
    sys.stdout.write(r.stdout)
    if r.returncode:
        sys.stderr.write(r.stderr)
        raise SystemExit("build: gen_font.py failed")


# ---- update loader

def crc16(d, c=0):
    for b in d:
        c ^= b << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021) if c & 0x8000 else c << 1
        c &= 0xFFFF
    return c


def ldr_head(dcrc, a, b, attr, name):
    body = struct.pack("<HIIBBH16s", dcrc, a, b, attr, 0, 0, name)
    return struct.pack("<H", crc16(body)) + body


def ldr_wrap(image):
    blocks = bytearray()
    for i in range(0, len(image), 4096):
        raw = image[i:i + 4096]
        c = lz4blk.compress(raw)
        if len(c) > 4096 or lz4blk.decompress(c) != raw:
            raise SystemExit(f"loader: block {i // 4096} does not compress below 4096 B")
        blocks += struct.pack("<II", len(c), len(raw)) + c
    inner = ldr_head(crc16(image), len(image), LOADER_LOAD, 0, LOADER_NAME)
    body = inner + bytes(blocks)
    return ldr_head(crc16(body), 0x20, len(body), 0x41, LOADER_NAME) + body


def build_loader():
    LDR.mkdir(parents=True, exist_ok=True)
    src = FW / "loader"
    flags = [*CFLAGS, "-Ifirmware/hal", "-Ifirmware/src"]
    tc_all(("cc", "-c", src / "crt0_ldr.S", "-o", LDR / "crt0_ldr.o"),
           ("cc", *flags, "-c", src / "loader.c", "-o", LDR / "loader.o"))
    elf = LDR / "loader.elf"
    tc("pi32v2/bin/ld", "--gc-sections", "-e", "_start", "-T", src / "loader.ld",
       LDR / "crt0_ldr.o", LDR / "loader.o", "-o", elf)
    _, dis, hdr, syms = tc_all(("common/bin/objcopy", "-O", "binary", "-j", ".text", elf, LDR / "loader.bin"),
                               ("common/bin/objdump", "-d", elf),
                               ("common/bin/objdump", "-h", elf),
                               ("common/bin/objdump", "-t", elf))
    (LDR / "loader.dis").write_text(dis)
    for ln in hdr.splitlines():
        p = ln.split()
        if len(p) > 4 and p[1].startswith(".") and int(p[3], 16) >= 0x02000000 and int(p[2], 16):
            raise SystemExit(f"loader: section {p[1]} at {p[3]} is outside RAM")
    image = (LDR / "loader.bin").read_bytes()
    if not image or len(image) > 0x14000:
        raise SystemExit("loader: image empty or too big")
    ota = ldr_wrap(image)
    (LDR / "ota.bin").write_bytes(ota)
    print(f"loader: image {len(image)} B, ota.bin {len(ota)} B")
    return ota


# ---- app

def build_app():
    flags = [*CFLAGS, *FPU, "-Ifirmware/hal", "-Ifirmware/src", "-Icore", "-Ibuild/gen"]
    flags.append(f'-DFELUCCA_ID="{PRODUCT}"')
    if VERSION:
        flags.append(f'-DRED_VERSION="{VERSION}"')

    o2 = [f if f != "-Os" else "-O2" for f in flags]
    cxx_flags = [*o2, "-fdata-sections", "-std=c++11", "-fno-exceptions", "-fno-rtti",
                 "-fno-threadsafe-statics", "-Icore"]

    units = [
        ("cc", "-c", FW / "crt0.S", "-o", OUT / "crt0.o"),
        ("cc", "-c", FW / "hal" / "fm1_vec.S", "-o", OUT / "fm1_vec.o"),
        ("cc", "-c", FW / "hal" / "fm1_isr.S", "-o", OUT / "fm1_isr.o"),
        ("cc", *flags, "-c", FW / "src" / "main.c", "-o", OUT / "main.o"),
    ]
    objs = [OUT / "crt0.o", OUT / "fm1_vec.o", OUT / "fm1_isr.o", OUT / "main.o"]

    # Compile all C++11 core/*.cc units
    (OUT / "core").mkdir(parents=True, exist_ok=True)
    for f in sorted(CORE.glob("*.cc")):
        o = OUT / "core" / (f.stem + ".o")
        units.append(("cxx", *cxx_flags, "-c", f, "-o", o))
        objs.append(o)

    # Compile any extra DSP .c units (except header-only)
    dsp_units = sorted((FW / "src" / "dsp").glob("*.c"))
    if dsp_units:
        (OUT / "dsp").mkdir(parents=True, exist_ok=True)
        for f in dsp_units:
            o = OUT / "dsp" / (f.stem + ".o")
            units.append(("cc", *o2, "-c", f, "-o", o))
            objs.append(o)

    tc_all(*units)
    elf = OUT / "redoutable.elf"
    tc("pi32v2/bin/ld", "--gc-sections", "-e", "_start", "-T", FW / "app.ld", *objs, "-o", elf)

    for sect in ("text.bin", "data.bin", "ramtext.bin"):
        (OUT / sect).unlink(missing_ok=True)
    *_, syms, dis = tc_all(
        ("common/bin/objcopy", "-O", "binary", "-j", ".text", elf, OUT / "text.bin"),
        ("common/bin/objcopy", "-O", "binary", "-j", ".data", elf, OUT / "data.bin"),
        ("common/bin/objcopy", "-O", "binary", "-j", ".ram_text", elf, OUT / "ramtext.bin"),
        ("common/bin/objdump", "-t", elf),
        ("common/bin/objdump", "-d", elf),
    )
    (OUT / "redoutable.dis").write_text(dis)

    def symv(name):
        return int(re.search(r"^([0-9a-f]+) .*\s" + name + r"$", syms, re.M).group(1), 16)

    img = bytearray((OUT / "text.bin").read_bytes())
    for sect, lname in (("ramtext.bin", "_rt_load"), ("data.bin", "_data_load")):
        load = symv(lname)
        if load % 4:
            raise SystemExit(f"{lname} {load:#x} is not word aligned")
        blob = (OUT / sect).read_bytes() if (OUT / sect).exists() else b""
        if blob:
            if load - APP_XIP < len(img):
                raise SystemExit(f"{lname} overlaps the image")
            img += b"\xff" * (load - APP_XIP - len(img))
            img += blob
    img += b"\xff" * (-len(img) % 4)
    (OUT / "redoutable.bin").write_bytes(img)
    return bytes(img), syms


def check(img, syms):
    errors, notes = [], []
    m = re.search(r"^([0-9a-f]+) .*\s_start$", syms, re.M)
    if not m or int(m.group(1), 16) != APP_XIP:
        errors.append(f"_start is not at {APP_XIP:#x}")
    if img[:4] != bytes.fromhex("04818000"):
        errors.append(f"image starts with {img[:4].hex()}, not the entry stub")

    # Strict float-only check: forbid soft-double routines
    soft_dbl = sorted(set(re.findall(r"\b__(?:add|sub|mul|div|fix|float|extend|trunc|eq|ne|lt|le|gt|ge)df\w*\b", syms)))
    if soft_dbl:
        errors.append(f"soft-double routines linked (double crept in!): {', '.join(soft_dbl[:8])}")
    else:
        notes.append("float-only: zero soft-double routines")

    # Heap check: forbid malloc/free/new/delete
    heap_syms = sorted(set(re.findall(r"\b(?:malloc|calloc|realloc|free|_Znwj|_ZdlPv)\b", syms)))
    if heap_syms:
        errors.append(f"heap allocation symbols linked: {', '.join(heap_syms)}")
    else:
        notes.append("zero-heap: no malloc/new linked")

    def sym(name):
        mm = re.search(r"^([0-9a-f]+) .*\s" + name + r"$", syms, re.M)
        return int(mm.group(1), 16) if mm else 0

    ram_used = sym("_bss_end") - sym("_data_start")
    pool_used = sym("_pool_end") - sym("_pool_start")
    notes.append(f"XIP: {len(img):,} B | RAM: {ram_used:,} B / 100,352 B | POOL: {pool_used:,} B / 349,440 B")
    return errors, notes


MMIO_LIT  = re.compile(r"\b0x0*(1[0-3][0-9a-f]{3}|4[0-3][0-9a-f]{3}|5[01][0-9a-f]{3}|1ee[0-9a-f]{4}|"
                       r"1c7f[0-9a-f]{3}|20[0-9a-f]{5})u?l?\b", re.I)
MMIO_CAST = re.compile(r"\(\s*(?:const\s+)?volatile\b[^()]*\*\s*\)(?!\s*&)")
MMIO_ASM  = re.compile(r"\b(?:__asm__|asm)\b(?!\s+volatile\s*\(\s*\"\"\s*:::\s*\"memory\"\s*\))")


def mmio_check():
    def strip(s):
        s = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), s, flags=re.S)
        return re.sub(r"//[^\n]*", "", s)
    defs = {}
    for h in sorted((FW / "hal").glob("*.h")):
        for m in re.finditer(r"^#define\s+(\w+)(?:\([^)]*\))?\s+(.*)$", strip(h.read_text()), re.M):
            defs[m.group(1)] = m.group(2)
    regs = {n for n, b in defs.items() if re.search(r"\bvolatile\b", b)}
    while True:
        more = {n for n, b in defs.items() if n not in regs and set(re.findall(r"\w+", b)) & regs}
        if not more:
            break
        regs |= more
    errors = []
    for f in sorted([*(FW / "src").rglob("*.[ch]"), *(FW / "loader").glob("*.c"), *CORE.glob("*.[ch]*")]):
        for no, ln in enumerate(strip(f.read_text()).splitlines(), 1):
            where = f"{f.relative_to(SRC)}:{no}"
            for rx, what in ((MMIO_LIT, "register/window address"), (MMIO_CAST, "volatile pointer cast"),
                             (MMIO_ASM, "inline asm")):
                m = rx.search(ln)
                if m:
                    errors.append(f"{where}: {what} outside hal/ ({m.group(0).strip()})")
            used = set(re.findall(r"\b[A-Z_][A-Z0-9_]*\b", ln)) & regs
            if used:
                errors.append(f"{where}: HAL register macro {sorted(used)[0]} outside hal/")
    return errors


def main():
    global PRODUCT, VERSION
    ap = argparse.ArgumentParser()
    ap.add_argument("--release", metavar="X.Y[.Z]", help="release build")
    ap.add_argument("--sdk", type=Path, help="JieLi AC79 SDK checkout")
    a = ap.parse_args()
    name = "redoutable.fwsc"
    if a.release:
        m = re.fullmatch(r"(\d{1,2})\.(\d{1,2})(?:\.(\d{1,2}))?(-[A-Za-z0-9]+)?", a.release)
        if not m:
            raise SystemExit(f"--release {a.release}: use X.Y[.Z][-suffix]")
        VERSION = a.release.upper().replace("-", " ")
        name = f"redoutable-{a.release}.fwsc"

    fm1pkg_make.SDK = a.sdk
    OUT.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(2) as ex:
        gen, ldr = ex.submit(generate), ex.submit(build_loader)
        gen.result()
        ota = ldr.result()

    img, syms = build_app()
    errors, notes = check(img, syms)
    hal_err = mmio_check()
    errors += hal_err
    if not hal_err:
        notes.append("register access: hal/ only (src/, core/, loader/ clean)")
    for n in notes:
        print("  ok   ", n)
    for e in errors:
        print("  FAIL ", e)
    if errors:
        raise SystemExit("build: checks failed")

    pkg = fm1pkg_make.ufw(fm1pkg_make.flash_image(img, fm1pkg_make.KEY), ota, PRODUCT)
    (OUT / name).write_bytes(pkg)
    # Sync to web-sim WASM emulator
    (SRC / "web-sim" / "redoutable-current.fwsc").write_bytes(pkg)
    print(f"app      {OUT / 'redoutable.bin'}  {len(img)} B")
    print(f"package  {OUT / name}  {len(pkg)} B, identity {PRODUCT}")
    print(f"web-sim  {SRC / 'web-sim' / 'redoutable-current.fwsc'} updated")
    return 0


if __name__ == "__main__":
    sys.exit(main())
