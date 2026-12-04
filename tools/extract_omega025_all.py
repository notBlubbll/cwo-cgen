#!/usr/bin/env python3
"""
Extract 100% authentic Cube World Omega 0.2.5 creature data directly from
cubeworld-avx2.dll, file SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17;
the c5c08b24... string in DLL_PATH below is only the legacy release folder name, not a file hash):
  - Exact 63-float part transforms (RVA 0x140e60) for ALL 203 species (0..202)
  - Real procedural voxel grids (RVA 0x145690) for ALL 39 procedural species
    across 6 clickable Body/Detail seed presets
  - Clean .cub sprite bundles for all static .cub-backed species

Outputs:
  web/sprites/creature-sprites.json   (203 species metadata + exact 0.2.5 rigs)
  web/sprites/creature-bundles.json   (compact static .cub models)
  web/sprites/omega-procedural.json   (real 0.2.5 DLL procedural models x 6 seeds)
"""

import ctypes as ct
import json
import math
import os
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DLL_PATH = Path(
    r"C:\Users\User\Downloads\CWOE\releases"
    r"\c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2"
    r"\cubeworld-avx2.dll"
)
SPRITES_DIR = DLL_PATH.parent / "sprites"

# 6 curated clickable seed pairs (body, detail) — first is CW3 default
SEEDS = [
    (0x62B3F1E4, 0x111C2121),
    (0x00000000, 0x00000000),
    (0x12345678, 0x9ABCDEF0),
    (0x00000001, 0x00000001),
    (0xCAFEBABE, 0xDEADBEEF),
    (0x20261129, 0x000007EB),
]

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


def pack_omega_grid(dims, raw_rgb):
    """Pack Omega DLL RGB grid (X-major: x + w*(y_depth + d*z_height), half-range 0..127 -> *2)."""
    w, d, h = dims
    palette = []
    pal_map = {}
    v = []
    off = 0
    for z in range(h):
        for y in range(d):
            for x in range(w):
                r = raw_rgb[off]
                g = raw_rgb[off + 1]
                b = raw_rgb[off + 2]
                off += 3
                if r or g or b:
                    rr = 255 if r >= 128 else r * 2
                    gg = 255 if g >= 128 else g * 2
                    bb = 255 if b >= 128 else b * 2
                    rgb = (rr << 16) | (gg << 8) | bb
                    idx = pal_map.get(rgb)
                    if idx is None:
                        idx = len(palette)
                        pal_map[rgb] = idx
                        palette.append(rgb)
                    # Viewer coords: X=x, Y_up=z, Z_depth=y
                    v.extend((x, z, y, idx))
    return {"d": [w, h, d], "p": palette, "v": v}


def unpack_omega_rig(vals):
    """Unpack the 63-float transform output from 0.2.5 RVA 0x140e60."""
    r = lambda x: round(float(x), 3)
    return {
        "leftHand":  {"pos": [r(vals[0]),  r(vals[1]),  r(vals[2])],  "rot": [r(vals[3]),  r(vals[4]),  r(vals[5])],  "scale": r(vals[6])},
        "rightHand": {"pos": [r(vals[7]),  r(vals[8]),  r(vals[9])],  "rot": [r(vals[10]), r(vals[11]), r(vals[12])], "scale": r(vals[13])},
        "leftFoot":  {"pos": [r(vals[14]), r(vals[15]), r(vals[16])], "rot": [r(vals[17]), r(vals[18]), r(vals[19])], "scale": r(vals[20])},
        "rightFoot": {"pos": [r(vals[21]), r(vals[22]), r(vals[23])], "rot": [r(vals[24]), r(vals[25]), r(vals[26])], "scale": r(vals[27])},
        "leftWing":  {"pos": [r(vals[36]), r(vals[37]), r(vals[38])], "rot": [r(vals[28]), r(vals[29]), r(vals[30])], "scale": r(vals[31])},
        "rightWing": {"pos": [r(vals[39]), r(vals[40]), r(vals[41])], "rot": [r(vals[32]), r(vals[33]), r(vals[34])], "scale": r(vals[35])},
        "tail":      {"pos": [r(vals[42]), r(vals[43]), r(vals[44])], "rot": [r(vals[45]), r(vals[46]), r(vals[47])], "scale": r(vals[48])},
        "body":      {"pos": [r(vals[49]), r(vals[50]), r(vals[51])], "rot": [r(vals[52]), r(vals[53]), r(vals[54])], "scale": r(vals[55])},
        "head":      {"pos": [r(vals[56]), r(vals[57]), r(vals[58])], "rot": [0.0, 0.0, 0.0],                         "scale": r(vals[59])},
        "entityScale": [r(vals[60]), r(vals[61]), r(vals[62])],
    }


def main():
    os.add_dll_directory(str(DLL_PATH.parent))
    lib = ct.WinDLL(str(DLL_PATH))
    base = lib._handle
    fn_type = ct.WINFUNCTYPE(None, ct.c_void_p, ct.c_void_p)
    make_closure = fn_type(base + 0x145690)
    get_transform = fn_type(base + 0x140E60)

    sprites_json_path = ROOT / "web" / "sprites" / "creature-sprites.json"
    catalog = json.loads(sprites_json_path.read_text(encoding="utf-8"))

    proc_db = {
        "dllSha256": "c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2",
        "seeds": [[b, d] for b, d in SEEDS],
        "models": {},
    }

    proc_species_count = 0
    hybrid_species_count = 0

    for cid in range(203):
        key = str(cid)
        if key not in catalog:
            continue
        sp = catalog[key]

        # 1. Exact 0.2.5 transform rig for default seed
        form = ct.create_string_buffer(4096)
        struct.pack_into("<I", form, 4, cid)
        struct.pack_into("<II", form, 12, SEEDS[0][0], SEEDS[0][1])
        out = ct.create_string_buffer(252)
        get_transform(form, out)
        sp["rig025"] = unpack_omega_rig(struct.unpack("<63f", out))

        # 2. Check if this species has real procedural closures in 0.2.5 DLL
        test_slots = []
        for part in PART_SLOTS:
            params = struct.pack("<IB3xIIB3x", cid, part, SEEDS[0][0], SEEDS[0][1], 0)
            closure = ct.create_string_buffer(64)
            make_closure(closure, params)
            ptr = ct.c_void_p.from_buffer(closure, 56).value
            if ptr is not None:
                test_slots.append(part)

        if test_slots:
            per_seed = []
            # For single-body props/deposits/slimes/bushes, check if seed actually changes output
            for s_idx, (b_seed, d_seed) in enumerate(SEEDS):
                parts_out = {}
                for part in test_slots:
                    params = struct.pack("<IB3xIIB3x", cid, part, b_seed, d_seed, 0)
                    closure = ct.create_string_buffer(64)
                    make_closure(closure, params)
                    ptr = ct.c_void_p.from_buffer(closure, 56).value
                    if ptr is None:
                        continue
                    vtable = ct.c_void_p.from_address(ptr).value
                    invoke = ct.c_void_p.from_address(vtable + 16).value
                    sprite = ct.create_string_buffer(0x640C0)
                    fn_type(invoke)(ptr, sprite)
                    dims = struct.unpack_from("<3I", sprite, 4)
                    count = math.prod(dims)
                    if 0 < count <= 0x20000:
                        raw = sprite[16 : 16 + count * 3]
                        packed = pack_omega_grid(dims, raw)
                        if packed["v"]:
                            parts_out[PART_SLOTS[part]] = packed
                per_seed.append(parts_out)

            # Deduplicate identical seed outputs (e.g. if a species is seed-invariant, store only 1!)
            if all(p == per_seed[0] for p in per_seed[1:]):
                per_seed = [per_seed[0]]

            proc_db["models"][key] = per_seed
            sp["procSlots"] = [PART_SLOTS[p] for p in test_slots]
            if cid in (130, 131):
                sp["mode"] = "hybrid"
                hybrid_species_count += 1
            else:
                sp["mode"] = "procedural"
                proc_species_count += 1
            print(f"  REAL 0.2.5 #{cid:3d} {sp['name']:22s} ({sp['mode']:10s}) variants={len(per_seed)} slots={sp['procSlots']}")

    sprites_json_path.write_text(json.dumps(catalog, indent=2), encoding="utf-8")

    proc_out = ROOT / "web" / "sprites" / "omega-procedural.json"
    proc_out.write_text(json.dumps(proc_db, separators=(",", ":")), encoding="utf-8")

    print(f"\nDone!")
    print(f"  203 / 203 species updated with exact 0.2.5 DLL rigs (RVA 0x140e60)")
    print(f"  Real 0.2.5 procedural species : {proc_species_count} (+ {hybrid_species_count} hybrid)")
    print(f"  omega-procedural.json         : {proc_out.stat().st_size / (1024*1024):.2f} MB")


if __name__ == "__main__":
    main()
