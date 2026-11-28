# Terrain seed RE — can we modify the terrain-gen seed? (2026-10-23)

**Verdict: YES.** Terrain generation in Cube World Omega 0.1.8 is 100% client-side,
deterministic, coordinate-hash based, seeded by **hardcoded per-layer imm32
constants inside cubeworld-avx2.dll**. There is no master seed variable, no
server-sent seed, and no server validation of terrain. Changing the right
constants (runtime AOB patch via the existing speedhack scanner) changes the
generated world.

## 1. The emu does NOT own any terrain seed

- The CWOE emu replays the recorded `ladder018` world tape; no seed field
  exists in its packet construction. All "seed" hits in `CWO\` C# source are
  login-challenge (`SeedChallengeHex`, f002) or teleport-position anchors
  (`_tpSeed` in `GameService.cs`).
- The leftover knob proves the prior open question — `CWO\WollayEmu\Program.cs:1049`:
  > `// realm_override.txt: force a different realm (map-seed experiment:`
  > `// if terrain is realm-seeded client-side, this yields a fresh map).`
- **The realm hypothesis is disproven**: the client's terrain hash inputs are
  coordinates + hardcoded constants only (see §3). The realm string never
  enters the generator.

## 2. Client terrain subsystem map (55ece build, Ghidra CWO55)

From anchor strings (`scan-out\terrain-xref.txt`, script
`C:\Tools\ghidra-work\scripts\TerrainXrefScan.java`):

| Function | Role |
|---|---|
| `FUN_180128d50` | terrain diagnostics log writer (`terrain-*.txt`, "Cube World Omega terrain diagnostics v1") |
| `FUN_1802ca390` (25 KB) | zone/mesh generator: `WHAT? generating_zone`, `WHAT? generating_meshes`, `too many detail_instances in zone`, windmill-wheel instance |
| `FUN_180462030` (33 KB) | zone orchestrator: 34×34 chunk height/biome build, `terrain_generation_rejected` (3 sites) |
| `FUN_18010c280` | map-tile sampler (6×6 tile window, bilinear, fixed-point coords; prints `min_tile_x/min_tile_y`) |
| `FUN_180471fa0` | second tile field sampler (climate/biome) |
| `FUN_18010ccf0` | sampler state init |

Decompiles: `C:\Tools\ghidra-work\scan-out\terrain.c` (522,839 chars),
`scan-out\heightnoise.c` (27,230 chars).

## 3. The generation primitive + seed inventory

The universal pattern (evidence `terrain.c:1780`):

```
uVar53 = (int)local_178 * 0x27d4eb2f + uVar53 * 0x165667b1 + 0xd771d2c8;
// then per-site: uVar53 = (uVar53 + K >> 0xd ^ uVar53 + K) * 0x4bf19f61;  (PRNG advance)
// and:          uVar53 = (uVar53 >> 4 ^ uVar53) * 0x27d4eb2d;            (lowbias32 finalizer)
```

Machine-code form (unique 1-hit imm32s, 55ece file offsets):

```
69 C3 2F EB D4 27   imul eax, ebx, 0x27d4eb2f     ; coord * mixerA
05 35 AF 12 57      add  eax, 0x5712af35          ; THE SEED (imm32)
```

**Full-inventory scan** (imul-by-mixer followed by add/lea imm32) found
**297 seed sites** — every procedural layer in the engine (terrain details,
zone streams, landmark placement, vegetation, etc.) has its own hardcoded
seed constant. Notable terrain-side sites (55ece):

| file offset | seed | owner (from decompile) |
|---|---|---|
| 0x2ca10f | 0xd771d2c8 | FUN_1802ca390 zone-details stream (`terrain.c:1780`) |
| 0x2ca81c | 0x3cd4b747 | FUN_1802ca390 (`terrain.c:2021`) |
| 0x2cde93 | 0x0ed3c12a | FUN_1802ca390 zone-blob iteration (`terrain.c:4786`) |
| 0x2cdffa | 0x8ceb769e | FUN_1802ca390 (`terrain.c:5024`) |
| 0x2ce33e | 0x5712af35 | FUN_1802ca390 (`terrain.c:4190`) |
| 0x2ce564 | 0x1074205a | FUN_1802ca390 |
| 0x467c32 | 0xd946b6d0 | FUN_180462030 (`terrain.c:9038`) |

Mixers themselves are engine-wide (`0x27d4eb2f` ×444, `0x165667b1` ×687
sites) — DO NOT patch those; only per-layer seed imm32s are safe targets.

Zone/world struct fields (NOT seeds): `param_1+0x240` = zone→world scale,
`+0x244` = zone window diameter (view range), `+0x188/+0x18c` = player zone
coords (`terrain.c:1700-1708`).

## 4. Landscape data flow (macro heights/biomes)

- FUN_180462030 builds 34×34 chunk heights by calling the tile samplers
  (`terrain.c:6375-6382`); results sanity-checked:
  > `FUN_1804722c0("terrain_generation_rejected"," reason=invalid_height chunk_x=",...)`
  (`terrain.c:6388`) — **CLIENT-SIDE sanity check (NaN/range), not server
  validation.** A seed change cannot be "rejected" by anyone.
- Tiles (0x18 B each) come from a **global 64×64-tile region cache**
  (`terrain.c:6155-6164`: tile idx = `(y & 0xfc0) | (x & 0x3f)`, entries
  copied from `piVar33 + idx*0x18 + 0xe/+0x1e`), LRU-linked
  (+0x1801c/+0x18020, head at +0x301904/+0x301908), region block 0x180C0 B.
- **The tile-cache WRITER (the true landscape generator) is the one
  unidentified piece** — "terrain instance publication incomplete"
  (`terrain-xref.txt:9-10`, what-string) = generated tiles published to this
  cache. Finding it = XREF writes to the cache global / the publication path;
  its seed imm32s are THE "terrain seed" in the classic sense.

## 5. Caveats for the CWOE demo (must pair with emu work)

- The emu replays recorded creature snapshots at FIXED positions
  (monster-spawn findings) and streams `0x588C` region/landmark pairs; the
  demo's warps.json/ladder/sheep content assumes stock terrain. A client-side
  reseed alone ⇒ creatures/landmarks floating or buried, warps landing in
  oceans/rock.
- The custom world pusher already SYNTHESIZES creature spawns
  (monster-spawn findings §6) — emu-side placement can be re-rolled to fit the
  new terrain (ideally reusing the same client hash math so placement is
  deterministic and always on valid ground).
- No server/offline mode change needed: same DLL generates same world
  everywhere; only the demo's replayed content needs re-tuning.

## 6. Patch plan (when we implement)

1. **Finish the hunt**: find the tile-cache writer in CWO55 (XREF cache
   global writes; the `terrain instance publication` event region;
   decompile → extract its seed imm32s). This identifies the macro-landscape
   seed set.
2. **AOB rows** in `CWO\tools\speedhack.c` guard table (same delivery as the
   kick guard): each seed site = `imul/mixer context` AOB; replacement
   rewrites only the imm32 (instruction length unchanged). Since seeds are
   unique 1-hit immediates, the imm32 itself anchors the AOB
   (e.g. `05 35 AF 12 57` → `05 <newseed>`).
3. **Configurable value**: extend the `guardpatch.txt` arming pattern
   (e.g. `seedpatch.txt` with `offset=hexvalue` lines, default = identity)
   so the map seed is user-selectable at runtime.
4. **Emu re-tuning**: re-roll custom-pusher creature placement for the new
   terrain; re-tune warps.json, sheep/ladder content.
5. **Verify**: terrain diagnostics log (`terrain-*.txt`, F9/F10 manual logs)
   + in-game map comparison; clog stays clean of new rejects.

## Tooling notes

- Ghidra recipe per `docs\client-desync-guard-patching.md` §2; new script
  `TerrainXrefScan.java` added to `C:\Tools\ghidra-work\scripts\`.
- Byte scans with node (PowerShell too slow on the 33MB DLL).
- The 0x0ed3c12a decompile constant at `terrain.c:4786` IS in the binary at
  file 0x2cde93 (imm32 in an `add r8, imm32`); earlier zero-hit scans were a
  script bug (LE byte order / opcode offset).
