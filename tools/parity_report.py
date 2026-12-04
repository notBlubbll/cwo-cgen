#!/usr/bin/env python3
"""
Parity report: viewer output vs the REAL 0.2.5 DLL, for every species the viewer can show.

For each of the 203 species this reproduces the viewer's own source selection
(web/js/app.js loadCreature): WASM (omega-025.wasm) when has_part() is true for any
slot, else cgen.js when mode == "procedural", else the static .cub bundle.

Classes
  (a) WASM-lifted  : machine code lifted from the real DLL.  Verified here by comparing
                    the WASM raw RGB grid to the ctypes oracle for N seeds per slot.
  (b) cgen.js     : hand-ported JS.  Compared to the oracle (voxel + color match rate).
  (c) static .cub : a file from the game's sprites/ dir -- nothing procedural to compare;
                    we verify the bundle bytes equal the on-disk .cub (minus marker voxels).
  (d) approximated: cgen.js fallback shapes with NO real painter behind them (36, 114, 201...)

Outputs a markdown table + JSON summary.  Usage:  python tools/parity_report.py [--seeds N] [--wasm PATH]
"""
import argparse
import base64 as b64
import hashlib
import json
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from parity_oracle import Oracle, PART_SLOTS, to_jsonable  # noqa: E402

SEEDS = [
    (0x62B3F1E4, 0x111C2121),
    (0x00000000, 0x00000000),
    (0x12345678, 0x9ABCDEF0),
    (0x00000001, 0x00000001),
    (0xCAFEBABE, 0xDEADBEEF),
    (0x20261129, 0x000007EB),
    (0x62B3F109, 0x111C3121),   # reference screen seeds (reversed-hex of 901F3B26/1213C111)
    (0x40000000, 0x00000000),
    (0x0BADF00D, 0xC0FFEE00),
    (0xFFFFFFFF, 0x00000001),
    (0x13579BDF, 0x2468ACE0),
    (0x00000007, 0x00000007),
]
# Deterministic rand() painters: the real CRT state is process-global.  We pin it to the
# MSVC default (srand(1)) right before every oracle call so that the comparison is
# reproducible; the WASM must mirror that baseline (see omega_025_wasm.cpp msvc_rand).
RAND_SPECIES = {17, 18, 19, 20, 23, 24}


def sha(b):
    return hashlib.sha256(b).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seeds", type=int, default=8)
    ap.add_argument("--wasm", default=str(ROOT / "web" / "wasm" / "omega-025.wasm"))
    ap.add_argument("--json", default=str(ROOT / "tools" / "generated" / "parity_report.json"))
    ap.add_argument("--out", default=str(ROOT / "tools" / "generated" / "parity_report.md"))
    ap.add_argument("--quick", action="store_true", help="skip static .cub byte verification")
    args = ap.parse_args()
    seeds = SEEDS[: args.seeds]
    tmp = Path(tempfile.mkdtemp(prefix="cgen-parity-", dir=os.environ.get("TEMP")))

    orc = Oracle()
    catalog = json.loads((ROOT / "web" / "sprites" / "creature-sprites.json").read_text(encoding="utf-8"))
    bundles = json.loads((ROOT / "web" / "sprites" / "creature-bundles.json").read_text(encoding="utf-8"))
    sprites_dir = Path(orc.dll_path).parent / "sprites"

    # 1. dispatch ground truth from the REAL dll
    real_slots = {cid: orc.slots(cid) for cid in range(203)}

    # 2. WASM: has_part map + paint every (race, slot, seed)
    jobs = []
    index = {}
    for cid in range(203):
        for p, name in PART_SLOTS.items():
            for si, (b, d) in enumerate(seeds):
                index[(cid, p, si)] = len(jobs)
                jobs.append({"race": cid, "part": p, "body": b, "detail": d, "variant": 0})
    jobs_path = tmp / "jobs.json"
    wasm_out = tmp / "wasm.json"
    jobs_path.write_text(json.dumps(jobs))
    subprocess.check_call(["node", str(ROOT / "tools" / "parity_wasm_probe.js"), args.wasm, str(jobs_path), str(wasm_out)])
    wasm = json.loads(wasm_out.read_text())

    # 3. cgen.js outputs for every species whose mode is procedural and has no wasm part
    cgen_jobs = []
    for cid in range(203):
        sp = catalog[str(cid)]
        has_wasm = any(wasm[index[(cid, p, 0)]]["rc"] == 0 for p in PART_SLOTS)
        if not has_wasm and sp["mode"] == "procedural":
            for b, d in seeds:
                cgen_jobs.append({"race": cid, "body": b, "detail": d})
    cgen_out = tmp / "cgen.json"
    (tmp / "cgen.json.jobs.json").write_text(json.dumps(cgen_jobs))
    if cgen_jobs:
        subprocess.check_call(["node", str(ROOT / "tools" / "parity_wasm_probe.js"), args.wasm, str(jobs_path), str(wasm_out), str(cgen_out)])
    cgen = json.loads(cgen_out.read_text()) if cgen_jobs else []

    # 4. oracle + compare
    ucrt = None
    try:
        import ctypes as ct
        ucrt = ct.CDLL("ucrtbase")
        ucrt.rand.restype = ct.c_int
        ucrt.srand.argtypes = [ct.c_uint]
    except OSError:
        pass

    rows = []
    for cid in range(203):
        sp = catalog[str(cid)]
        slots = real_slots[cid]
        wasm_slots = [PART_SLOTS[p] for p in PART_SLOTS if wasm[index[(cid, p, 0)]]["rc"] == 0]
        row = {"id": cid, "name": sp["name"], "mode": sp["mode"], "real_slots": slots, "wasm_slots": wasm_slots}
        has_wasm = bool(wasm_slots)

        if has_wasm:
            row["class"] = "a-wasm"
            exact = 0
            total = 0
            mism = []
            per_slot = {}
            for p, name in PART_SLOTS.items():
                if name not in wasm_slots:
                    continue
                se = st = 0
                for si, (b, d) in enumerate(seeds):
                    if cid in RAND_SPECIES:
                        if ucrt:
                            ucrt.srand(1)
                    real = orc.paint(cid, p, b, d, 0)
                    w = wasm[index[(cid, p, si)]]
                    st += 1
                    real_rgb = real["rgb"] if real else b""
                    w_rgb = b64.b64decode(w["rgb"]) if w["rc"] == 0 else b""
                    if real and tuple(real["dims"]) == tuple(w.get("dims", ())) and real_rgb == w_rgb:
                        se += 1
                    else:
                        dvox, dcol, n = voxel_diff(real_rgb, w_rgb, real["dims"] if real else None, w.get("dims"))
                        mism.append({"slot": name, "seed": si, "voxel_diff": dvox, "color_diff": dcol, "voxels": n,
                                     "real_dims": list(real["dims"]) if real else None, "wasm_dims": w.get("dims")})
                per_slot[name] = [se, st]
                exact += se
                total += st
            row.update(seeds=len(seeds), exact=exact, total=total, per_slot=per_slot, mismatches=mism)
        elif sp["mode"] == "procedural":
            approx = cid in (36, 114, 201) or not slots
            row["class"] = "d-approx" if approx else "b-cgen"
            mine = [c for c in cgen if c["race"] == cid]
            exact = 0
            total = 0
            rates = []
            for c in mine:
                b, d = c["body"], c["detail"]
                if cid in RAND_SPECIES and ucrt:
                    ucrt.srand(1)
                # real parts for this species (may be empty -> approximated)
                ok = True
                rate_sum = 0.0
                n_parts = 0
                for name in slots:
                    p = [k for k, v in PART_SLOTS.items() if v == name][0]
                    real = orc.paint(cid, p, b, d, 0)
                    js = pick_js_part(c["parts"], name)
                    n_parts += 1
                    if js is None:
                        rate_sum += 0.0
                        ok = False
                        continue
                    rate = part_match(real, js)
                    rate_sum += rate["voxel_match"]
                    if rate["exact"]:
                        continue
                    ok = False
                total += 1
                if ok and n_parts:
                    exact += 1
                if n_parts:
                    rates.append(rate_sum / n_parts)
            row.update(seeds=len(seeds), exact=exact, total=total,
                       avg_voxel_match=(sum(rates) / len(rates)) if rates else None)
        else:
            row["class"] = "c-cub"
            if not args.quick:
                ok, missing, extra = verify_cub_bundle(cid, sp, bundles, sprites_dir)
                row.update(bundle_bytes_equal=ok, missing=missing, extra=extra)
        rows.append(row)

    # 5. summary
    classes = {}
    for r in rows:
        classes.setdefault(r["class"], []).append(r)
    summary = {k: len(v) for k, v in classes.items()}
    wasm_rows = classes.get("a-wasm", [])
    cgen_rows = classes.get("b-cgen", [])
    tot_exact = sum(r["exact"] for r in wasm_rows + cgen_rows)
    tot_tests = sum(r["total"] for r in wasm_rows + cgen_rows)
    species_all_exact = sum(1 for r in wasm_rows + cgen_rows if r["exact"] == r["total"] and r["total"])

    md = []
    md.append("# cwo-cgen viewer parity report (re-measured)\n")
    md.append(f"Oracle: `cubeworld-avx2.dll` sha256 `{orc.sha256}`  ")
    md.append(f"WASM: `{args.wasm}` sha256 `{sha(Path(args.wasm).read_bytes())}`  ")
    md.append(f"Seeds per (species, slot): {len(seeds)}  `{', '.join('%08X/%08X' % s for s in seeds)}`\n")
    md.append("Headline (procedural comparisons only; static .cub has nothing to compare):")
    md.append(f"- WASM-lifted species: {len(wasm_rows)}; (species,slot,seed) tests: {sum(r['total'] for r in wasm_rows)}; exact: {sum(r['exact'] for r in wasm_rows)}")
    md.append(f"- hand-ported cgen.js species: {len(cgen_rows)}; tests: {sum(r['total'] for r in cgen_rows)}; exact: {sum(r['exact'] for r in cgen_rows)}")
    md.append(f"- species with every test exact: {species_all_exact} / {len(wasm_rows) + len(cgen_rows)}")
    md.append(f"- static .cub species: {len(classes.get('c-cub', []))}; approximated (no real painter): {len(classes.get('d-approx', []))}")
    md.append(f"- classes: {summary}\n")
    md.append("| # | species | class | seeds | exact/tests | mismatch summary |")
    md.append("|---|---|---|---|---|---|")
    for r in rows:
        if r["class"] == "a-wasm":
            ms = r["mismatches"]
            if ms:
                by_slot = {}
                for m in ms:
                    by_slot.setdefault(m["slot"], []).append(m)
                txt = "; ".join(f"{s}: {len(v)}/{r['per_slot'][s][1]} differ (vox Δ {max(x['voxel_diff'] for x in v)}, col Δ {max(x['color_diff'] for x in v)})" for s, v in by_slot.items())
            else:
                txt = "all slots byte-identical"
            md.append(f"| {r['id']} | {r['name']} | WASM | {r['seeds']} | {r['exact']}/{r['total']} | {txt} |")
        elif r["class"] in ("b-cgen", "d-approx"):
            md.append(f"| {r['id']} | {r['name']} | {'cgen.js' if r['class']=='b-cgen' else 'APPROX'} | {r['seeds']} | {r['exact']}/{r['total']} | avg voxel match {r['avg_voxel_match']*100:.1f}% |" if r["avg_voxel_match"] is not None else f"| {r['id']} | {r['name']} | {r['class']} | 0 | - | no real painter |")
        else:
            ok = r.get("bundle_bytes_equal")
            md.append(f"| {r['id']} | {r['name']} | .cub | 0 | - | {'bundle == game .cub files' if ok else 'DIFFERS: ' + str(r.get('missing')) + str(r.get('extra'))} |")
    Path(args.out).write_text("\n".join(md) + "\n", encoding="utf-8")
    Path(args.json).write_text(json.dumps({"summary": summary, "headline": {"exact": tot_exact, "tests": tot_tests, "species_all_exact": species_all_exact}, "rows": rows}, indent=1))
    print("\n".join(md[:20]))
    print("...")
    print("wrote", args.out, "and", args.json)


def voxel_diff(real, wasm, real_dims, wasm_dims):
    if real_dims is None or wasm_dims is None or tuple(real_dims) != tuple(wasm_dims):
        return 10 ** 6, 0, 0
    w, d, h = real_dims
    n = w * d * h
    dv = dc = 0
    for i in range(n):
        a = real[3 * i : 3 * i + 3]
        b = wasm[3 * i : 3 * i + 3]
        if a == b:
            continue
        if not any(a) or not any(b):
            dv += 1
        else:
            dc += 1
    return dv, dc, n


def pick_js_part(parts, name):
    """Map a real slot name to the cgen.js output dict key (cgen uses hand/foot/main)."""
    if name in parts:
        return parts[name]
    if name in ("leftHand", "rightHand") and "hand" in parts:
        return parts["hand"]
    if name in ("leftFoot", "rightFoot") and "foot" in parts:
        return parts["foot"]
    if name == "body" and "main" in parts:
        return parts["main"]
    return None


def part_match(real, js):
    """Compare oracle raw half-range grid against a cgen.js compact part -> voxel/color match rate."""
    if real is None or not js or not js.get("v"):
        return {"exact": False, "voxel_match": 0.0}
    dims = real["dims"]
    w, d, h = dims
    # js compact: d = [sx, sy, sz] (viewer: x, y-up=z, z-depth=y); v = x,y,z,idx
    sx, sy, sz = js["d"]
    if [sx, sy, sz] != [w, h, d]:
        return {"exact": False, "voxel_match": 0.0}
    pal = js["p"]
    grid = [None] * (w * d * h)
    for i in range(0, len(js["v"]), 4):
        x, y, z, idx = js["v"][i : i + 4]
        c = pal[idx]
        grid[x + w * (z + d * y)] = ((c >> 16) & 255, (c >> 8) & 255, c & 255)
    real_rgb = real["rgb"]
    n = w * d * h
    occ_match = col_match = 0
    occ_total = 0
    exact = True
    for i in range(n):
        a = real_rgb[3 * i : 3 * i + 3]
        ra, ga, ba = (a[0] * 2 if a[0] < 128 else 255, a[1] * 2 if a[1] < 128 else 255, a[2] * 2 if a[2] < 128 else 255)
        occ_a = any(a)
        occ_b = grid[i] is not None
        if occ_a or occ_b:
            occ_total += 1
        if occ_a != occ_b:
            exact = False
            continue
        occ_match += 1
        if occ_a:
            if grid[i] == (ra, ga, ba):
                col_match += 1
            else:
                exact = False
        # raw byte comparison for exactness
        if occ_a:
            gr = grid[i]
            raw_b = (min(127, gr[0] // 2), min(127, gr[1] // 2), min(127, gr[2] // 2))
            if (a[0], a[1], a[2]) != raw_b:
                exact = False
    rate = (occ_match + col_match) / (2 * occ_total) if occ_total else 0.0
    return {"exact": exact, "voxel_match": rate, "occ_match": occ_match, "col_match": col_match, "occ_total": occ_total}


def verify_cub_bundle(cid, sp, bundles, sprites_dir):
    """The bundle must be exactly the on-disk .cub voxels minus pure-R/G/B marker voxels."""
    b = bundles.get(str(cid), {})
    bad = []
    for slot, fname in (sp.get("parts") or {}).items():
        f = sprites_dir / fname
        if not f.is_file():
            bad.append(f"{slot}:{fname} missing")
            continue
        data = f.read_bytes()
        sx, sz, sy = struct.unpack_from("<III", data, 0)
        off = 12
        expect = []
        for y in range(sy):
            for z in range(sz):
                for x in range(sx):
                    r, g, bb = data[off : off + 3]
                    off += 3
                    if (r or g or bb) and (r, g, bb) not in ((255, 0, 0), (0, 255, 0), (0, 0, 255)):
                        expect.append((x, y, z, (r << 16) | (g << 8) | bb))
        part = b.get(slot)
        if not part:
            bad.append(f"{slot} not in bundle")
            continue
        got = []
        for i in range(0, len(part["v"]), 4):
            x, y, z, idx = part["v"][i : i + 4]
            got.append((x, y, z, part["p"][idx]))
        if got != expect:
            bad.append(f"{slot} voxels differ ({len(got)} vs {len(expect)})")
    return not bad, bad, []


if __name__ == "__main__":
    main()
