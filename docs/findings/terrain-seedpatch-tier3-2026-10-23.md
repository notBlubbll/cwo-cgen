# Terrain reseed — tier-3 zone-builder seeds (2026-10-23, part 5)

## Status

Tier-1 (17 int sites, tile detail) and tier-2 (4 .rdata noise-offset doubles)
both VERIFIED PATCHED in-process before world entry (hits=21, session 20:40,
PID 16700) and the world remained identical. Server-fed terrain eliminated
(WollayEmu has zero terrain/chunk code). Remaining known seed family: the
ZONE BUILDER.

## Tier-3 (implemented in speedhack.c, DLL built + deployed, exe republishing)

`FUN_1802ca390` (world/zone builder, 252KB decompile `scan-out/zonebuilder.c`)
is called by the tile-cache orchestrator `FUN_180462030` (the writer of tile
heights). Its 7 coordinate-seeded imm32 constants are now patch rows
(slots 16..22), each verified unique 1-hit `add imm32`:

| slot | constant | instruction | file offset |
|---|---|---|---|
| 16 | 0xd771d2c8 | add esi,imm32 (81 C6) | 0x2ca10f |
| 17 | 0x3cd4b747 | add edx,imm32 (81 C2) | 0x2ca81c |
| 18 | 0x0ed3c12a | add ebp,imm32 (81 C5) | 0x2cde93 |
| 19 | 0x8ceb769e | add edx,imm32 (81 C2) | 0x2cdffa |
| 20 | 0x5712af35 | add eax,imm32 (05) | 0x2ce33e |
| 21 | 0x1074205a | add ecx,imm32 (81 C1) | 0x2ce564 |
| 22 | 0xd946b6d0 | add eax,imm32 (05) | 0x467c32 (in FUN_180462030) |

g_seedtab now = 28 rows / 23 slots. Expected log: hits=28.

## Zone-builder decompile notes (scan-out/zonebuilder.c)

- L795: `local_178 * 0x27d4eb2f + uVar53 * 0x165667b1 + 0xd771d2c8` —
  coordinate-seeded hash driving a build loop.
- L3820-3854: iterates a spatial entry table (stride 0x90d18, grid dims at
  +0x240/+0x244), entries carry x/y/z; placement rolls seeded by
  `0x8ceb769e` (`hash % 100 == 0` style), table lookups at DAT_1804b072c.
- DAT_1805184f8 (param of the worley core) is a POINTER-TABLE structure
  (triples of sorted range pointers), NOT a byte permutation table —
  the earlier "permutation tables at +0x620/+0x820" reading was wrong
  (decompiler read pointer fragments as bytes).

## If tier-3 also fails

Next hypotheses, in order:
1. The mesh heightmap comes from yet another function (find the mesh
   builder's height source directly - trace the render path, not the
   generation path).
2. The macro world is a baked database inside the DLL (the zone builder
   iterates static entries at stride 0x90d18 - if those are file-baked,
   the world layout cannot change via seeds; would need data patching).
3. Dynamic approach: runtime breakpoint/profiling on the generator during
   world load to see which functions actually execute.
