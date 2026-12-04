# Cube World Omega 0.2.5 — Real Binary Creature Generator Reference

**Target binary:** `cubeworld-avx2.dll` (SHA256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17`; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)

This document records the exact, live-verified entry points, 63-float transform structure, and all 74 procedural voxel closures extracted directly from the 0.2.5 binary.

## 1. Entry Points (0.2.5 AVX2 RVAs)

| Function | RVA | Signature | Role |
|----------|-----|-----------|------|
| `get_transform` | `0x140E60` | `void(const Form* form, float out[63])` | Computes exact per-part positions, rotations, scales, and entity scale for **all 203 species (`0..202`)** |
| `make_closure` | `0x145690` | `void(Closure* out, const Params* p)` | Returns a `std::function<void(Sprite*)>` voxel painter closure for **39 procedural/hybrid species** (null for static `.cub` species) |
| `invalidGrid` | `0x13AE60` | `[[noreturn]] void()` | Voxel buffer overflow trap (`index >= 0x20000`) |
| `finishMesh` | `0x3A62B0` | `void(Sprite*)` | Converts completed RGB grid + occupancy bitmap to GPU mesh |

### `Params` Layout (passed to `0x145690`)
```c
struct Params {
    uint32_t species_id;   // +0x00 (0..202)
    uint8_t  part_slot;    // +0x04 (0..12)
    uint8_t  pad0[3];
    uint32_t body_seed;    // +0x08 (wire 0x44)
    uint32_t detail_seed;  // +0x0C (wire 0x48)
    uint8_t  head_variant; // +0x10 (0 for neutral)
    uint8_t  pad1[3];
};
```

## 2. 63-Float Transform Table (`RVA 0x140E60`)

Applies to **every** creature (`0..202`), including static `.cub` models (such as `#39 OLD MAN`, `#41 SHEPHERD DOG`, `#60 WIZARD`, `#112 MAMMOTH`).

| Floats | Slot | Fields |
|--------|------|--------|
| `0..6` | `leftHand` | `pos[3], rot[3], scale` |
| `7..13` | `rightHand` | `pos[3], rot[3], scale` |
| `14..20` | `leftFoot` | `pos[3], rot[3], scale` |
| `21..27` | `rightFoot` | `pos[3], rot[3], scale` |
| `28..35` | `leftWing / rightWing` | `leftRot[3], leftScale, rightRot[3], rightScale` |
| `36..41` | `wingPos` | `leftWingPos[3], rightWingPos[3]` |
| `42..48` | `tail` | `pos[3], rot[3], scale` |
| `49..55` | `body` | `pos[3], rot[3], scale` |
| `56..59` | `head` | `pos[3], scale` |
| `60..62` | `entityScale` | `scaleX, scaleY, scaleZ` |

### Universal Seed-Driven Per-Part Scale Modulation
Every species' `handScale`, `footScale`, `bodyScale`, and `headScale` is multiplied by:
```cpp
float scale_mod(uint32_t body_seed, uint32_t salt) {
    return 0.95f + (float)(appearance_hash(body_seed + salt) % 1000) / 999.0f * 0.1f;
}
```
with the four salts:
- `0x01656A09` — hands (`leftHand`, `rightHand`)
- `0x0000C3AE` — feet (`leftFoot`, `rightFoot`)
- `0x0003A0D2` — torso/body
- `0x00002655` — head

This is why static `.cub` creatures like `#39 OLD MAN` visibly vary in head/body/limb scale across different `body_seed` values.

## 3. Complete 0.2.5 Procedural Species Table (39 Species, 74 Closures)

All other species (`163` `.cub`-backed + `#36` Water Bubble) return `nullptr` from `0x145690` and load `.cub` files from `sprites/` instead.

| Species IDs | Name | Procedural Slots | Closure RVAs |
|-------------|------|------------------|--------------|
| `0..3` | Elf / Human (M/F) | `head`, `L/R hand`, `body`, `L/R foot` | `0x146220`, `0x146450`, `0x146660`, `0x1466F0` |
| `4..5` | Dwarf (M/F) | `head`, `L/R hand`, `body`, `L/R foot` | `0x1471E0`, `0x147410`, `0x147620`, `0x1476B0` |
| `6..7` | Goblin (M/F) | `head`, `L/R hand`, `body`, `L/R foot` | `0x146860`, `0x146A50`, `0x146C00`, `0x146C90` |
| `8..9` | Lizardman (M/F) | `head`, `L/R hand`, `body`, `L/R foot` | `0x1481E0`, `0x148410`, `0x148600`, `0x148690` |
| `10..11` | Undead (M/F) | `head`, `L/R hand`, `body`, `L/R foot` | `0x147740`, `0x147970`, `0x147B80`, `0x147C10` |
| `12..13` | Frogman (M/F) | `head`, `L/R hand`, `body`, `L/R foot` | `0x147CA0`, `0x147ED0`, `0x1480C0`, `0x148150` |
| `14..15` | Orc (M/F) | `head`, `L/R hand`, `body`, `L/R foot` | `0x146D20`, `0x146F10`, `0x1470C0`, `0x147150` |
| `16` | Zombie | `head`, `L/R hand`, `body`, `L/R foot` | `0x148720`, `0x148930`, `0x148B50`, `0x148D70`, `0x148E00` |
| `17..20` | Green/Blue/Pink/Yellow Slime | `body` (`12x12x8`) | `0x14B500`, `0x14B3C0`, `0x14B750`, `0x14B640` |
| `21` | Hedgehog | `L/R hand`, `body`, `L/R foot` | `0x14B290`, `0x14B340` |
| `22` | Hornet | `head`, `body`, `L/R foot`, `L/R wing` | `0x14A810`, `0x14AA30`, `0x14ABC0`, `0x14A9A0` |
| `23` | Crab | `head`, `L/R hand`, `body`, `L/R foot` | `0x14AC50`, `0x14AD90`, `0x14AED0`, `0x14B010`, `0x14B150` |
| `24` | Bat | `head`, `body`, `L/R foot`, `L/R wing` | `0x149ED0`, `0x14A450`, `0x14A630`, `0x14A190` |
| `25` | Troll | `head`, `L/R hand`, `L/R shoulder`, `body`, `L/R foot` | `0x1496E0`, `0x149770`, `0x149800`, `0x1499B0`, `0x149890`, `0x149920` |
| `26` | Ogre | `head`, `L/R hand`, `body`, `L/R foot` | `0x148E90`, `0x149020`, `0x1491B0`, `0x149340`, `0x1494D0` |
| `27..28` | Bush / Snow Bush | `body` (`28x20x21`) | `0x149A30`, `0x149AC0` |
| `29..35` | Iron/Silver/Gold/Emerald/Sapphire/Ruby/Diamond Deposit | `body` (`23x15x21`) | `0x149B50` .. `0x149E50` (stride `0x80`) |
| `130..131` | Mermaid / Merman (hybrid) | `head` (procedural) + `.cub` body/hand | `0x146780` |
| `202` | Dark Troll | `head`, `eyes`, `L/R hand`, `L/R shoulder`, `body`, `L/R foot` | `0x1496E0`, `0x149640`, `0x149770`, `0x149800`, `0x1499B0`, `0x149890`, `0x149920` |

## 4. Real 0.2.5 Actor Size Rules (`creaturegen/creature_size.h`)

Verified 16,240/16,240 zero-diff against both stock 0.2.5 AVX2 (`0x140EF7..0x1454D1`, table `0x506C10`) and baseline (`0x4D4640`) backends:

- **Base dimensions:** 203-entry `FIXED_WIDTH` and `FIXED_SIZE_Z` tables.
- **4 seed-dependent species** (using `v = (appearance_hash(body_seed + 0x12DAF) % 1000) / 999.0f`):
  - `#127` Blue Fish, `#128` Yellow Fish: `width = height = (1.2 + 0.5 * v) * 0.8`
  - `#140` Elephant: `width = 6.0 + v`, `height = width * 1.12`
  - `#142` Rhino: `width = 4.0 + 0.5 * v`, `height = width * 1.12`
- **Native form scale flags** (applied in order, capping `width <= 8.0` after **each** stage while preserving aspect ratio):
  - `FLAG_ENHANCED` (`0x04000000`) → `×1.5` (default for `#26` Ogre, `#88` Minotaur, `#168` Pirate Captain, `#197` Monstrosity)
  - `FLAG_ELITE` (`0x40100000`) → `×1.25` (applied once if either bit is set)
  - `FLAG_LARGE` (`0x08000000`) → `×7.0` (default for `#25` Troll, `#106..112` Hell Demon/Golems/Yeti/Cyclops/Mammoth, `#202` Dark Troll)
- **Floor center offset:** `centerAboveFloor = height * 0.5 + 0x028F5C28 / 2^32`.

## 5. Reproducible Extraction Pipeline

```bash
python tools/build_web_assets.py       # Pack clean static .cub models
python tools/extract_release_poses.py  # Attach quadruped/flying flags
python tools/extract_omega025_all.py   # Invoke real 0.2.5 DLL for all 203 rigs + 39 procedural models
```
