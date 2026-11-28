# Terrain reseed — tier-2 macro seeds found (2026-10-23, part 4: empirical correction)

## What happened

Shipped seedpatch v1 (17 tier-1 sites, all verified patched in-process, hits=17,
master 0) produced **NO visible terrain change**. Timeline proved it was not a
race: patch completed 20:28:59, world entry 20:29:05 (clog character_state_ready).
Conclusion: the 12 int imm32 constants do NOT drive the visible landscape.

## The real architecture (two seed tiers in FUN_180433560)

**Tier 1 — tile DETAIL seeds (what we patched first):**
- The climate series + primary feed per-tile **variant/detail rolls**
  (e.g. `%100 < 75` edge-continuation decisions, `%5+6`/`%3+7` tile-type detail
  variants — decompile `scan-out/cachefuncs.c` L7772-7826, L4040+).
- 17 sites (12 constants + 5 shared rowsalt copies), all unique 1-hit sigs.
- Same world SHAPE, re-rolled decoration only.

**Tier 2 — MACRO noise seeds (the visible world):**
- The height/biome fields are **worley/noise samplers sampled at coordinate
  offsets**: `FUN_1800e05e0(&DAT_1805184f8, offset, coord)` — worley cell noise
  over 256-byte permutation tables (+0x620/+0x820) inside a .data descriptor.
- The offsets = `regionId*<scale> + <big double>` — the big doubles are stored
  in **.rdata** (rip-relative VADDSD operands):
  - `8411122.0` (height field, scale 0.05) — .rdata file 0x4BA758 (VA 0x1804bb758)
  - `10432.0` (offset A, scale 0.01) — file 0x4AEF60 (VA 0x1804aff60)
  - `7892.0`  (offset B, scale 0.01) — file 0x4AEF78 (VA 0x1804aff78)
  - `4394.0`  (offset C, scale 0.025) — file 0x4AEF40 (VA 0x1804aff40)
- Each is a **unique 1-hit 8-byte LE double** in the whole DLL.
- Disassembly: `scan-out/seedblock.asm` (VADDSD [rip] sites; L22/39/42/50).
- Scalars (0.05/0.01/0.025) are multipliers — never patch those.

## speedhack.c v2 (built + deployed)

- `g_seedtab` now has **21 rows / 16 slots**: 17 tier-1 imm32 rows (slots 0..11)
  + 4 tier-2 double rows (slots 12..15, immlen 8, sig = the raw LE double).
- `seed_sig` gained `immlen`; `seed_arm()` writes immlen bytes; double slots
  derive `100.0 + (seedval & 0xFFFFFF)` — fresh phase, magnitude-safe.
- `sig_patch_scan()` gained `scanData`: with it, the scan also covers small
  read-only data sections (cap 4MB; .rdata 538KB in, .tls 109MB out). The
  per-site VirtualProtect lift handles PAGE_READONLY.
- Seed scan now runs **every ~200ms tick** (not every 2s) until all 21 sites
  land — closes the module-load→first-generation window as far as polling can.
- New DLL built clean (gcc -O2 -Wall), deployed to WollayClient.Blazor payload.

## Verification expectations (v2 test)

speedhack.log should show: `seedpatch armed - master=... primary=...` then 21
`seedpatch: <name> @ <addr>` lines (17 in .text incl. 4 `macro*` in .rdata),
`hits=21`. World should be VISIBLY different (new heights/biome phase).

## Open follow-ups if still unchanged

- The worley permutation tables themselves (DAT_1805184f8+0x620/+0x820, .data
  ~file 0x516EF8+) could be patched (256-byte tables) for full field re-roll.
- Zone-builder layer seeds (0xd771d2c8 family, FUN_1802ca390) drive zone/feature
  placement — untouched so far.
