#!/usr/bin/env python3
"""
ctypes oracle for the REAL Cube World Omega 0.2.5 creature painters.

Drives the game's own closure factory (RVA 0x145690) and per-part transform
(RVA 0x140E60) inside cubeworld-avx2.dll and returns the raw sprite grid, so
that every other generator in this repo (WASM lift, cgen.js) can be compared
against the real machine code -- not against a decompile.

    from parity_oracle import Oracle
    orc = Oracle()
    slot = orc.paint(0, 6, 0x62B3F1E4, 0x111C2121, 0)   # -> None or dict
    slot["dims"]  -> (width, depth, height)
    slot["rgb"]   -> bytes, X-major triples (x + w*(y + d*z)), half-range 0..127
    slot["sha256"]

The returned dict is JSON-ready (rgb is a base64 string) so it can be handed to
the node side of the parity harness.
"""

import base64 as b64
import ctypes as ct
import hashlib
import os
import struct

DLL_DIR = (
    r"C:\Users\User\Desktop\EXPERIMENTS\CWO\game-lib\releases"
    r"\c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2"
)
DLL_PATH = os.path.join(DLL_DIR, "cubeworld-avx2.dll")

# 0x2.5 closure part slots (param +0x04) -> name used by the viewer
PART_SLOTS = {
    0: "head",
    1: "eyes",
    2: "leftHand",
    3: "rightHand",
    4: "leftShoulder",
    5: "rightShoulder",
    6: "body",
    8: "leftFoot",
    9: "rightFoot",
    10: "leftWing",
    11: "rightWing",
    12: "tail",
}

SPRITE_BUF = 0x640C0
MAX_VOXELS = 0x20000


class Oracle:
    def __init__(self, dll_path=DLL_PATH):
        if not os.path.isfile(dll_path):
            raise FileNotFoundError(dll_path)
        self.dll_path = dll_path
        self.sha256 = hashlib.sha256(open(dll_path, "rb").read()).hexdigest()
        os.add_dll_directory(os.path.dirname(dll_path))
        lib = ct.WinDLL(dll_path)
        self.base = lib._handle
        self._fn = ct.WINFUNCTYPE(None, ct.c_void_p, ct.c_void_p)
        self.make_closure = self._fn(self.base + 0x145690)
        self.get_transform = self._fn(self.base + 0x140E60)

    def has_part(self, species, part):
        params = struct.pack("<IB3xIIB3x", species, part, 0, 0, 0)
        cl = ct.create_string_buffer(64)
        self.make_closure(cl, params)
        return ct.c_void_p.from_buffer(cl, 56).value is not None

    def slots(self, species):
        """Names of every procedural slot this species owns (per the real dispatcher)."""
        return [PART_SLOTS[p] for p in sorted(PART_SLOTS) if self.has_part(species, p)]

    def paint(self, species, part, body, detail, variant=0):
        """Invoke the real painter closure. Returns None when the species has no closure."""
        params = struct.pack("<IB3xIIB3x", species, part, body & 0xFFFFFFFF, detail & 0xFFFFFFFF, variant)
        cl = ct.create_string_buffer(64)
        self.make_closure(cl, params)
        ptr = ct.c_void_p.from_buffer(cl, 56).value
        if ptr is None:
            return None
        vtable = ct.c_void_p.from_address(ptr).value
        invoke = ct.c_void_p.from_address(vtable + 16).value
        sprite = ct.create_string_buffer(SPRITE_BUF)
        self._fn(invoke)(ptr, sprite)
        w, d, h = struct.unpack_from("<3I", sprite, 4)
        count = w * d * h
        if count == 0 or count > MAX_VOXELS:
            return {"dims": (w, d, h), "rgb": b"", "sha256": "", "empty": True}
        raw = bytes(sprite[16 : 16 + count * 3])
        return {
            "dims": (w, d, h),
            "rgb": raw,
            "sha256": hashlib.sha256(raw).hexdigest(),
            "empty": not any(raw),
        }

    def transform(self, species, body, detail, flags=0):
        """63-float per-part transform (RVA 0x140E60) for the given seeds."""
        form = ct.create_string_buffer(4096)
        struct.pack_into("<I", form, 4, species)
        struct.pack_into("<II", form, 12, body & 0xFFFFFFFF, detail & 0xFFFFFFFF)
        if flags:
            struct.pack_into("<I", form, 0x20, flags)
        out = ct.create_string_buffer(252)
        self.get_transform(form, out)
        return list(struct.unpack("<63f", out))


def to_jsonable(slot):
    if slot is None:
        return None
    return {
        "dims": list(slot["dims"]),
        "rgb": b64.b64encode(slot["rgb"]).decode("ascii"),
        "sha256": slot["sha256"],
        "empty": slot.get("empty", False),
    }


if __name__ == "__main__":
    import sys

    orc = Oracle()
    print("dll sha256:", orc.sha256)
    for sp in (0, 16, 17, 23, 24, 25, 36, 130, 202):
        print(f"#{sp:3d} slots={orc.slots(sp)}")
    s = orc.paint(0, 6, 0x62B3F1E4, 0x111C2121)
    print("elf body", s["dims"], s["sha256"][:16])
    if len(sys.argv) > 1:
        print(to_jsonable(s)["rgb"][:80])
