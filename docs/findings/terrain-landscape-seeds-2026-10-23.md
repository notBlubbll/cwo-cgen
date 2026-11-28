# Terrain landscape generator — complete seed hierarchy (2026-10-23, part 2)

**The hunt is complete.** The heightmap/tile generator is `FUN_180433560`
(57 KB, VA 0x180433560, 55ece build). It derives per-region seeds, hashes
every tile inside a 64×64-tile region, applies climate bands, and publishes
tiles into the 0x180C0-byte region blocks of the LRU cache that
`FUN_180462030` (terrain orchestrator) and ~13 consumers sample
(`FUN_18010c280` height sampler etc.).

## The seed hierarchy (all verified unique 1-hit imm32s in cubeworld-avx2.dll, 55ece)

```
regionId*0x165667b1 + 0x96a75bf9        ← PRIMARY region/tile seed (file 0x435a7e)
(regionId>>4)*0x165667b1 + K_i           ← 6 climate-field seeds + 1 extra:
    0xfad18c3f @0x435aac  0xf5a3187e @0x435ab8  0xf074a4bd @0x435ac4
    0xeb4630fc @0x435ad0  0xe617bd3b @0x435adc  0xe0e9497a @0x435ae8
    0xdbbad5b9 @0x435af3
row*0x165667b1 + S_j                     ← per-row field salts:
    0x42eeca09 @0x436e25/0x46674a   0x79351b1a @0x436e40/0x466768
    0x2206e214 @0x436e4d/0x466776/0x475120
    0x3b0b357e @0x436e59/0x4750e0
tile: tileX*0x27d4eb2f + regionSeed → (h^h>>13)*0x4bf19f61 → ^h>>16 → rolls
```

Decompile evidence (`scan-out\cachefuncs.c`, FUN_180433560 section):
- L3209: `local_3e4 = local_400 * 0x165667b1 + -0x6958a407;` (= +0x96a75bf9)
- L3213-3219: the six-member series `- 0x52e73c1 … - 0x1f16b686` and
  `+ 0xdbbad5b9`
- L4065-4070: row salts `+ 0x42eeca09 / +0x79351b1a / +0x2206e214 / +0x3b0b357e`
- L4051-4053: `uVar89 = tileX * 0x27d4eb2f + local_3e4; avalanche`
- L4040-4050: climate bands (`fVar121 + fVar122 * 110.0 / 80.0 / 40.0`) →
  biome classification thresholds
- L4081: neighbor-region consultation (`lVar4 + 0x840036 + idx*0x18`) —
  biome continuity across region borders
- L4085+: tile type 0x0e special-cased with per-tile detail rolls (%6, %7+10)

## Layer classification (seed families)

| Layer | Seed(s) | Where |
|---|---|---|
| **Landscape (heights/biomes/climate)** | 0x96a75bf9 (primary) + 6-series + 0xdbbad5b9 + 4 row salts | FUN_180433560 (0x435a7e-0x436e59), salts shared with FUN_180462030 + VA 0x475c-0x475d consumer |
| Zone details/instances (world builder) | 0xd771d2c8, 0x3cd4b747, 0x0ed3c12a, 0x8ceb769e, 0x5712af35, 0x1074205a, 0xd946b6d0 | FUN_1802ca390 + FUN_180462030 |
| Structures/dungeons (footprints + interiors) | 0x391b52f4 (shared) | FUN_180319900 roller, FUN_18010ad80 interiors + family |
| Vegetation/sprite-details mega-roller | 0x6fb00675, 0x86066e26, 0xf5b6749b, 0x0c0cdc4c, 0xb2b33d88, 0xc909a539 (dense single function) | VA ~0x18038e922-0x180390562 |

Full 297-site inventory from the mixer-chain scan (see part 1 findings);
mixers 0x27d4eb2f/0x165667b1/finalizer 0x4bf19f61 are engine-wide — never patch those.

## What a reseed actually means (patch menu)

- **Minimal visible change**: patch `0x96a75bf9` only → every region's tile
  rolls shift (per-tile variation), climate series unchanged.
- **Full new map**: patch the primary + 6 climate series + 0xdbbad5b9 +
  4 row salts = 12 imm32s (two contiguous byte clusters 0x435a7e..0x435af3
  and 0x436e25..0x436e59) → heights, biomes, climate bands, region
  derivation all change coherently. All are `add/lea imm32` — instruction
  length preserved, value-swappable AOB rows in the speedhack guard table
  (same delivery as the kick-guard patch, runtime-only, no disk change).
- Optionally also the zone-details layer (7 imm32s) and the structure seed
  0x391b52f4 for a complete world re-roll.

## Cache/architecture map (for future sessions)

- Region block: 4096 tiles × 0x18 B payload (+0x0e/+0x1e floats, +0x0b/+0x0f
  type bytes, +0x04 ushort), metadata at +0x18014/18 (state 0/2, user count),
  SRWLock at +0x18028, LRU prev/next at +0x1801c/+0x18020; stride 0x180C0.
- FUN_1801a45b0 = LRU acquire/release manager; FUN_1802fe570 = block
  init/reset; FUN_1802d1a10 = 24-byte std::function thunk → terrain build
  task (scheduled via plasma::scheduler::schedule(world, sprite_manager,
  thread_pool, vec3<ufixed64> pos, bool) — async on the thread pool).
- FUN_1802c97c0 = tile-window area analyzer; FUN_1802c9bb0 = per-column roll
  sampler; FUN_18010c280/FUN_180471fa0 = 6×6 tile-window bilinear samplers
  (height + second field) with ~13 consumers (physics/minimap/spawn).
- `terrain_generation_rejected` (reason=invalid_height/invalid_column/
  coordinate_overflow) = client-side sanity checks only.
- 0xfad18c3f also appears at file 0xea568/0xea58c (unrelated small function,
  likely coincidental lea displacement) — AOB rows must include imul/lea
  context to disambiguate.

## Emu pairing (unchanged from part 1)

A client reseed desyncs replayed content (ladder018 fixed positions,
0x588C landmark pairs, warps.json, sheep/ladder). The custom world pusher
can re-roll creature placement for the new terrain; warps/ladder/sheep
need re-tuning once the new map shape is known.
