#!/usr/bin/env python3
"""
Build web/wasm/omega-025.wasm from tools/omega_025_wasm.cpp + generated/Omega025Program.inc.

Freestanding wasm32 (NO emscripten, no wasi): raw clang --target=wasm32 -nostdlib
-Os, exported functions listed via --export.  Requires LLVM (clang, wasm-ld).
"""
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "tools" / "omega_025_wasm.cpp"
OUT = ROOT / "web" / "wasm" / "omega-025.wasm"

EXPORTS = [
    "paint_part", "has_part", "get_header_ptr", "get_rgb_ptr",
]


def build(out=OUT, src=SRC, opt="-Os", extra=()):
    clang = shutil.which("clang++")
    if not clang:
        raise SystemExit("clang++ not found on PATH")
    cmd = [clang, f"--target=wasm32", "-nostdlib", "-std=c++17", "-fno-exceptions",
           "-fno-rtti", "-fvisibility=hidden", opt, "-o", str(out), str(src),
           "-Wl,--no-entry", "-Wl,--strip-all", "-Wl,--allow-undefined"]
    for e in EXPORTS:
        cmd.append(f"-Wl,--export={e}")
    cmd += list(extra)
    print(" ".join(cmd))
    subprocess.check_call(cmd)
    print(f"wrote {out} ({Path(out).stat().st_size} bytes)")


if __name__ == "__main__":
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("out", nargs="?", default=str(OUT))
    ap.add_argument("--src", default=str(SRC))
    ap.add_argument("--opt", default="-Os")
    a = ap.parse_args()
    build(Path(a.out), Path(a.src), a.opt)
