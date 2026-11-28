# Cube World Omega — seeding model (short doc + re-verification, 2026-11-15)

> Evidence-level detail lives in: `terrain-seed-re-2026-10-23.md`,
> `terrain-landscape-seeds-2026-10-23.md`,
> `terrain-seedpatch-implementation-2026-10-23.md`,
> `tls-ab-verdict-2026-10-23.md`, and `docs/mixed-world-flatpatch.md`.

---

## How the seed generators work (plain version)

Omega's world is a pure function of coordinates over a big pile of
**hardcoded constants baked into the DLL** — there is no seed variable you
can set anywhere in the game. Every generator (tile heights, biomes, climate
bands, decorations, the zone/world builder, structures, vegetation) computes
`f(x, y)` by hashing the coordinate:

1. multiply by a mixer — `0x27d4eb2f` for tiles, `0x165667b1` for regions;
2. add a per-layer salt constant — e.g. `0x96a75bf9` for the tile field, six
   salts for the climate series, four for the row scan;
3. run the result through an avalanche — `(h>>13 ^ h) * 0x4bf19f61`, then
   `h>>16 ^ h` — so adjacent coordinates land far apart.

The height/noise layers don't even use scalar seeds: they sample a **Worley
noise field** whose entire parameter state is one 256-byte permutation table
(plus its derived copies `b18 = table×2` and `d18 = table % 12` gradient
selectors) copied out of `.rdata` — that table IS the world's shape.

So "changing the seed" really means:

1. re-key the 256-byte permutation table so every per-cell hash lands on
   different gradient directions (a new world), and
2. keep every dependent copy (`d18`) consistent — otherwise you get a hybrid
   where the 3D terrain is new but the minimap still shows the old world.

Our `plus-x64.dll` master seed does all of this at launch: from one u32 it
derives 55 constants with the engine's own avalanche, patches the scalar
sites in-memory, XOR-rekeys all 15 permutation table copies with a
position-keyed keystream, and verify-then-writes the derived `d18` block —
no file on disk is ever modified.

---

## TL;DR

- **The engine has NO master seed.** Terrain is generated 100% client-side
  from *hardcoded* constants inside `cubeworld-avx2.dll` (297 seed sites
  inventoried in the 55ece build) plus a **256-byte Worley permutation
  table** (15 identical `.rdata` copies).
- **The "master seed" is OURS** — the cwo+ `seedpatch` (injected
  `plus-x64.dll`). `seedpatch.txt` holds ONE master u32; the DLL derives
  every smaller seed from it. So: yes, a master seed controls the smaller
  generators — but that is the emulator-client construct, not game logic.
- What the master seed *actually* controls (proven 2026-10-23/25): the
  **Worley permutation rekey** (+ its derived `d18` selector table). The 28
  scalar constants (tiers 1–3) are **inert for world shape** — verified by
  the TLS A/B dump (byte-identical terrain with all of them patched).

---

## 1. Engine-native seeding (no master seed)

- 297 hardcoded seed constants, one per procedural layer
  (`.opencode-findings/terrain-seed-re-2026-10-23.md`).
- Universal primitive: `coord * 0x27d4eb2f + SEED`, then avalanche
  `(h>>0xd ^ h) * 0x4bf19f61`, `h>>0x10 ^ h` (mixers are engine-wide —
  **never patch the mixers, only the seed immediates**).
- The **real world-shape input** = the 256B permutation table `a18`
  (`.rdata`, 15 copies) and the engine-derived `b18 = a18×2`,
  `d18 = a18 % 12` in the one noise-state `.data` block
  (`docs/mixed-world-flatpatch.md` §1b).

---

## 2. Our master-seed pipeline (`plus-x64.dll`, `CWO\tools\plus.c`)

```
seedpatch.txt (one hex u32, the panel's "terrain seed")
        │  seed_av(master ^ (k+1) * 0x9e3779b9)        k = 0..54
        ▼
55 derived slots
  ├─  0      primary        96a75bf9
  ├─  1..6   climate        fad18c3f f5a3187e f074a4bd eb4630fc e617bd3b e0e9497a
  ├─  7      region field   dbbad5b9
  ├─  8..11  row salts      42eeca09 79351b1a 2206e214 3b0b357e
  ├─ 12..15  macro doubles  8411122.0 / 4394 / 10432 / 7892
  ├─ 16..22  zone builder   d771d2c8 3cd4b747 0ed3c12a 8ceb769e 5712af35 1074205a d946b6d0
  └─ 23..54  perm rows      32 × 8B = 256B keystream
```

- **Tier 1–3** patch scalar `add/lea imm32` sites (17 T1 rows with shared
  salt copies + 4 macro doubles + zone rows; per-build "b" variants).
- **Tier 4** = the actual world seed: each of the 32 perm rows is XORed
  with its keystream slot → all 15 `.rdata` copies get the SAME derived
  table (one consistent world per server; `maxhits=16`).
- **Tier 4.5**: `d18` (a18 % 12, live `.data` at `D18_RVA`) is not
  sig-matchable (values 0..11), so the DLL verify-then-writes the derived
  table after boot init (`seedpatch: d18 derived-state rekeyed/consistent`).
- Delivery: **in-memory only** (AOB scan + imm rewrite), armed per launch by
  the panel for `emu`/`emuHosted`; disk never changes.
  Master `0x000007eb` in the live log == panel seed **"2027"** (decimal).
- Live log confirms the chain on 0.1.13:

  ```
  seedpatch armed - master=0x000007eb primary=0xb5448b0d permtable=rekeyed(32x15)
    → 17 T1 `@` lines → zone rows → 32×15 perm `@` lines
    → d18 derived-state consistent
  ```

---

## 3. Previous results — confirmed / corrected

| Claim | Status |
|---|---|
| Terrain fully client-side, deterministic, hardcoded constants | **confirmed** (TLS A/B, no server seed anywhere) |
| 297 seed sites; mixers `0x27d4eb2f`/`0x165667b1`/`0x4bf19f61` engine-wide | confirmed (55ece inventory) |
| Tier 1–3 (28 constants) patched, world **byte-identical** | **confirmed negative** — `tls-ab-verdict-2026-10-23.md` (0.456% diff = LRU stamps only) |
| Master seed derives all tiers from one value | confirmed (`seed_arm`, `seed_av`) |
| The world lever = perm table + d18 | confirmed (`mixed-world-flatpatch.md` §1b; minimap held STOCK d18 until fixed) |
| "Seed 0 = demo default and still a varied world" | confirmed design note (derivation salts avoid all-zero collapse) |

---

## 4. Re-verification against the CURRENT 0.2.1 build (3f902e96, 2026-11-15)

Raw byte scan of `game-lib\releases\3f902e96…\cubeworld-avx2.dll`
(5,851,672 B) — every seedpatch signature still present:

| Row | Sig found | Count |
|---|---|---|
| primary 96a75bf9 (`05`) | 0x48E03E | 1 |
| climate1..6 (`8D 88`) | 0x48E06C.. | 1 each (+2 coincidental fad18c3f) |
| regionfield dbbad5b9 (`05`) | 0x48E0B3 | 1 |
| rowsaltA (`8D 88` + `8D 82`) | 0x48F3E5 / 0x4BF9CA | 2 |
| rowsaltB (`8D 88` + `44 8D 82`) | 0x48F400 / 0x4BF9E8 | 2 |
| rowsaltC (`8D 88` + `44 8D 82` + `81 C2`) | 0x48F40D / 0x4BF9F6 / 0x4CEE40 | 3 |
| rowsaltD (`05` + `81 C1`) | 0x48F419 / 0x4CEE00 | 2 |
| macro doubles 8411122 / 4394 / 10432 / 7892 | 0x5161E8 / 0x50A850 / 0x50A870 / 0x50A888 | 1 each |
| zone1b/2b/3/4/5/6/7 (`81 C6` / `81 C1` / `05` / `81 C2` / `05` / `81 C1` / `05`) | all present | 1 each |
| perm row0 (8B) | 15 copies (0x4E3170 … 0x5179A8) | 15 |

**Notes**

- `D18_RVA 0x57FF58` for 3f902e96 (not file-verifiable — `.data` is
  runtime-materialized; the DLL's byte-verify gate covers it).
- **Stale on 0.2.1**: the current install runs `FlatWorld: true`, so the
  panel suppresses `seedpatch` (no gate file). `plus.log` today shows only
  `guardpatch … hits=0` + `flatpatch … hits=0` — both of those sig tables
  are 0.1.13-era and do NOT match 3f902e96 yet. Seedpatch itself was not
  armed in those runs, so its 0.2.1 hit count is still unlogged live
  (the static scan above says the sigs are fine).

---

## 5. Practical takeaways

- To change the world on a custom leg: set the panel's terrain seed
  (writes `run-mitm\seedpatch.txt`) — the master derives everything.
- Do NOT chase the scalar constants for shape changes; tiers 1–3 only
  affect tile decoration once the perm field already differs.
- Hosted box: `SeedOfHost["wollay.win"] = "0"`; same DLL, same pipeline.
- Flat/plotme/backrooms legs bypass all terrain noise (own sig rows) and
  need their own re-anchoring on new builds (see `mixed-world-flatpatch.md`).

---

## File map

- `CWO\tools\plus.c` — `g_seedtab`, `seed_av`, `seed_arm`, `d18_pass`.
- `GameService.cs` — seed gate arming / `SeedOfHost`.
- `docs/mixed-world-flatpatch.md` — noise-state layout + d18 fix + flatpatcher.
- `.opencode-findings\terrain-seed-re-*.md` — 297-site inventory (55ece).
- `.opencode-findings\terrain-landscape-seeds-*.md` — seed hierarchy.
- `.opencode-findings\terrain-seedpatch-implementation-*.md` — the patch build.
- `.opencode-findings\tls-ab-verdict-*.md` — the inertness proof.
