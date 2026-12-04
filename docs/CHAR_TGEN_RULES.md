# Cube World Omega 0.2.5 — Complete Character & Creature Generation Rules

**Binary:** `cubeworld-avx2.dll` (SHA256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17`; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)  
**Sources:** Live binary probing (`RVA 0x140E60`, `RVA 0x145690`) + Ghidra 11.4.3 decompilation (`re/fresh025/cwo025`).

---

## 1. Seed Architecture (Body vs Detail vs Variant vs Origin)

Every character/creature form carries two appearance seeds (`uint32_t`):
- **`body_seed`** (wire `0x44`, params `+0x08`) — Primary seed: skin color, torso/clothing, hands, feet, per-part scales, and all non-detail mob geometry.
- **`detail_seed`** (wire `0x48`, params `+0x0C`) — Secondary seed: playable head hair/face/eyes, Mermaid/Merman heads, Slimes, Crab, Bat head.
- **`head_variant`** (params `+0x10`, low byte of `form+0x114`) — Expression / mood variant (`0` = neutral). Affects playable heads, Mermaid/Merman heads, Slimes, Crab, and Bat head.
- **`origin`** (wire `0x4C`) — **Never** passed to the voxel painters or rig table. Controls spawn location and gear generation only.

### Exact PRNG (`prng.h`)
```cpp
inline constexpr uint32_t appearance_hash(uint32_t x) noexcept {
    x = ((x >> 16) ^ x ^ 0x3du) * 9u;
    x = ((x >> 4) ^ x) * 0x27d4eb2du;
    return (x >> 15) ^ x;
}
inline constexpr uint32_t lane(uint32_t seed, uint32_t offset) noexcept {
    return appearance_hash(seed + offset);
}
```
Verified test vectors: `appearance_hash(0) = 0xC0A9496A`, `appearance_hash(1) = 0x27922C9D`, `appearance_hash(0x12345678) = 0x45ADCDD4`, `appearance_hash(0x3D) = 0x00000000`.

---

## 2. Universal Per-Part Scale Rules (All 203 Species — `RVA 0x140E60`)

Every species (`#0..#202`, **including static `.cub` models** like `#39 OLD MAN`, `#41 SHEPHERD DOG`, `#60 WIZARD`, `#112 MAMMOTH`) has its four part scales modulated by `body_seed`:

```cpp
float scale_mod(uint32_t body_seed, uint32_t salt) {
    return 0.95f + (float)(lane(body_seed, salt) % 1000u) / 999.0f * 0.1f; // [0.95, 1.05]
}
```

| Part | Salt | Base (Playable) | Formula |
|------|------|-----------------|---------|
| `leftHand`, `rightHand` | `0x01656A09` | `1.00` | `base * scale_mod(body, 0x01656A09)` |
| `leftFoot`, `rightFoot` | `0x0000C3AE` | `0.98` | `base * scale_mod(body, 0x0000C3AE)` |
| `body` (torso) | `0x0003A0D2` | `1.00` | `base * scale_mod(body, 0x0003A0D2)` |
| `head` | `0x00002655` | `1.01` (`0.90` for Orc) | `base * scale_mod(body, 0x00002655)` |

### Playable Race Head & Vertical Offsets (`0..15`)
- **Elf, Human, Dwarf, Goblin (`0..7`):** `headPos = (0, 0.5, 5.0)`, `verticalScale = 1.0`
- **Lizardman (`8..9`):** `headPos = (0, 2.0, 2.5)` (male) / `(0, 2.0, 2.0)` (female)
- **Undead (`10..11`):** `headPos = (0, 2.0, 2.5)`
- **Frogman (`12..13`):** `headPos = (0, 2.0, 1.5)`
- **Orc (`14..15`):** `headPos = (0, 0.5, 3.5)`, `headScale base = 0.90`, `verticalScale = 1.2`

---

## 3. Actor Size & Native Form Flag Rules (`creaturegen/creature_size.h`)

Verified 16,240/16,240 zero-diff against both stock 0.2.5 AVX2 (`0x140EF7..0x1454D1`, `.rdata` table `0x506C10`) and baseline (`0x4D4640`) DLLs:

1. **Base `(width, height)`** comes from the 203-entry `FIXED_WIDTH` and `FIXED_SIZE_Z` tables, except for **4 seed-dependent species** using `v = (lane(body_seed, 0x12DAF) % 1000) / 999.0f`:
   - `#127` Blue Fish, `#128` Yellow Fish: `width = height = (1.2 + 0.5 * v) * 0.8`
   - `#140` Elephant: `width = 6.0 + v`, `height = width * 1.12`
   - `#142` Rhino: `width = 4.0 + 0.5 * v`, `height = width * 1.12`
2. **Form Scale Flags** (wire locomotion/form flags) multiply `(width, height)` in strict order, capping `width <= 8.0` after **each** stage while preserving aspect ratio (`fit = 8.0 / width`):
   - `ENHANCED` (`0x04000000`) → `×1.5` (species default: `#26` Ogre, `#88` Minotaur, `#168` Pirate Captain, `#197` Monstrosity)
   - `ELITE` (`0x40100000`) → `×1.25` (applied once if either bit is set)
   - `LARGE` (`0x08000000`) → `×7.0` (species default: `#25` Troll, `#106..112` Hell Demon/Golems/Yeti/Cyclops/Mammoth, `#202` Dark Troll)
3. **Ground center height:** `centerAboveFloor = height * 0.5 + 0x028F5C28 / 2^32`.

---

## 4. Playable Character Painters (`#0..#15`)

### Skin Color (`body_seed` only — shared by Head + Hands)
```cpp
r = lane(body, 0); g = lane(body, 1); b = lane(body, 2); light = lane(body, 3);
// Elf, Human, Dwarf: R = 200 + r%50, G = 150 + g%50, B = 150 + b%30
// Goblin, Orc:       R =  10 + r%200, G = 255,       B =  10 + g%200, light = b
// Lizard, Frogman:   R = 100 + r%150, G = 150 + g%100, B = b%250
// Undead:            R = 220 + r%30,  G = 220 + g%30,  B = 220 + b%30
intensity = 0.5f + (light % 999) / 1000.0f * 0.7f;
// Stored half-range (×0.5) in the sprite RGB buffer (0..127 -> ×2 on display).
```

### Hands (`0x451A40`, `5×6×4`, `[B]` only)
- Bevelled box (`edges < 2` solid) painted in `skinColour(race, body) * 0.5`.

### Feet (`0x451B50`, `5×8×4`, `[B]` only)
- Top Z plane (`z == 3`) empty; `z == 2` inset by 1 on Y; corners bevelled.
- `upper` color: `(80 + lane(body, 0xC823 + 0..2) % 80) / 2`
- `sole` color (`z == 0`): `(80 + lane(body, 0xC823 + 3..5) % 80) / 2`

### Torso (`0x466240` → `0x466260`, `10×8×10`, `[B]` only)
- Seeded with `s = body_seed + 0xEA`:
  - `cloth`: `(10 + lane(s, 0..2) % 240) * 0.5`
  - `panel`: `(10 + lane(s, 3..5) % 240) * 0.5` (bevelled chest panel `z>=5, x=2..7, y=2..5`)
  - `belt`: `10 + lane(s, 10..12) % 100`, height `1 + lane(s, 9) % 3` (base `z=3` if height 3 else `z=4`), vertical 0.9→1.0 gradient
  - `buckle`: `160 + lane(s, 14..16) % 20`, `buckleInset = 4 - (lane(s, 17) & 1)`, optional center hole when `buckleInset == 3 && beltHeight == 3 && (lane(s, 18) & 1)`
  - `backInset = 3 - (lane(s, 6) & 1)`, `neckInset = 4 - (lane(s, 7) & 1)`, `neckBase = 9 - (lane(s, 8) % 3)`

### Heads (`[B + D + V]`, 7 Dedicated 0.2.5 Sub-Painters — lifted into `web/wasm/omega-025.wasm`)
| Races | 0.2.5 RVA | Grid (`W×D×H`) | Key Decompiled Rules |
|-------|-----------|----------------|----------------------|
| Elf, Human, Mermaid, Merman | `0x3C86B0` | `18×20×16` | Male 10% bald (`lane(detail, 7) % 10 == 0` — confirmed exactly on 400 detail seeds), female always has hair + 4 dark `(1,1,1)` eyelash voxels + skin-tinted brows; outer ear = `skin*255 + (120,75,50)`, inner ear/cheek = `skin*255 + (110,60,40)` |
| Undead | `0x3CDCB0` | `18x20x16` | 50% angry eyebrows in neutral mood - rule found at instruction level (`0x1803d484d`: brow forced to ANGRY when `appearance_hash(x + 4) & 1 == 0`, neutral-only); **`x` is the head painter's `param_2`, i.e. the body seed per the closure, but this has NOT been confirmed against the running DLL** - see `WOLLAY_VERIFICATION.md` ss1 |
| Goblin | `0x3DA010` | `18×22×18` | Wide pointed ears, spiky/mohawk hair variants |
| Orc | `0x3EC1B0` | `18×20×16` | Tusks, heavy brow, large ears |
| Dwarf | `0x400400` | `18×18×24` | Male ~50% bald (188 of 400 detail seeds bald; **the exact hash is not identified** — `lane(detail, 7) % 2 == 0` does *not* match the binary), beard geometry, goblin-style hair |
| Frogman | `0x40C3B0` | `14×16×16` | Top-mounted bulbous eyes, wide mouth, no hair |
| Lizardman | `0x420870` | `12×20×18` | Forward snout, dorsal crest/horns, no hair |

Notes on this table (2026-12-03):
- The baldness and angry-eyebrow facts above were measured by painting heads through the real dispatcher (`RVA 0x145690`) and reading the decompiled painters; details and the open question about the Dwarf hash are in [`WOLLAY_VERIFICATION.md`](WOLLAY_VERIFICATION.md). The Elf rule applies to male Elves as well as male Humans (same painter).
- The hand-written C++ port in `creaturegen/painters/` implements the human/elf baldness gate (`hasHair_025`, added 2026-12-03, same rule as the binary). It does **not** implement the dwarf baldness gate or the undead angry-eyebrow rule.
- The painter RVAs and grid sizes come from the WASM lift; the colour/ear rules in the "Key Decompiled Rules" column were taken from the lift and have not each been re-checked against the DLL.

### Facial Expressions (`head_variant` `0..6` — Decompiled from `0x3CB370` Eyes & `0x3CC960` Eyebrows)
| `head_variant` | Name | Eyes (`0x3CB370`) | Eyebrows (`0x3CC960`) | Cheeks (`0x3CCE30`) |
|:-:|------|-------------------|----------------------|---------------------|
| `0` | Neutral | Open | Flat neutral | Base cheek (`skin*255 + (110,60,40)`) |
| `1` | Happy | Happy arc (`param_7 == 1`) | Raised (`param_6 == 1`) | Pink blush: `lerp(cheek, (240,100,100), 0.25)` |
| `2` | Angry | Open | Slanted inward (`param_6 == 2`) | Base cheek |
| `3` | Sad | Open | Slanted outward (`param_6 == 3`) | Base cheek |
| `4` | Surprised | Open | Raised (`param_6 == 4`) | Base cheek |
| `5` | Blink / Sleep | Closed (`param_7 == 5`) | Low/flat | Base cheek |
| `6` | Special (Undead) | Undead-only 7th state (`>=6` falls back to `0` on other races) | — | — |

---

## 5. Non-Playable Procedural Mob & Prop Painters (0.2.5 Decompiled)

| Species | 0.2.5 Sub-Painters | Seeds Used | Grid & Rules |
|---------|--------------------|------------|--------------|
| **Zombie (`#16`)** | `0x440B40` (head), `0x4468E0` (hands), `0x469B20` (body), `0x451B50` (feet) | `[B]` only | Body (`0x469B20`) calls the playable torso painter `0x466260` then applies a rotting/tattered voxel post-pass |
| **Slimes (`#17..#20`)** | `0x4526D0` (shared across Green/Blue/Pink/Yellow) | `[B+D+V]` | `12×12×8` gelatinous dome with per-species base RGB passed into `0x4526D0` |
| **Hedgehog (`#21`)** | `0x457230` (body), `0x450C90` (4 paws) | `[B]` only | `11×15×14` spiny body + shared `5×7×6` paw painter `0x450C90` |
| **Hornet (`#22`)** | `0x462BB0` (head), `0x461670` (body), `0x461B20` (wings), `0x461E80` (feet) | `[B]` only | Striped `11×13×17` abdomen, `7×14×1` thin wings, `45°` wing tilt in `0x140E60` |
| **Crab (`#23`)** | `0x453EF0` (head), `0x453D20` (body), `0x4553B0` (claws), `0x456510` (feet) | `[B+D+V]` | Shell width `((hash(seed) & 1) * 2) + 12` (`12` or `14`); asymmetric `8×10×6` / `8×9×6` claws angled `(90°, ±30°, 0°)` |
| **Bat (`#24`)** | `0x459EA0` (head `[BDV]`), `0x460140` (body), `0x460A90` (wings), `0x461400` (feet) | Head `[BDV]`, rest `[B]` | `11×17×1` wings, `-45°` chest pitch |
| **Troll (`#25`) & Dark Troll (`#202`)** | `0x42C720` (head), `0x42C6A0` (Dark Troll glowing eyes), `0x438A80` (body), `0x437B30` (hands), `0x4389C0` (shoulders), `0x43FD90` (feet) | `[B]` only (eyes constant) | `16×10×20` torso + `8×8×8` shoulders; `LARGE` flag (`×7`) gives `5.60 × 12.60` actor size |
| **Ogre (`#26`)** | `0x448700` (head), `0x44FE00` (body), `0x437B30` (hands, shared with Troll), `0x450C90` (feet, shared with Hedgehog) | `[B]` only | `14×13×13` torso; `ENHANCED` flag (`×1.5`) gives `2.40 × 5.40` actor size |
| **Bush & Snow Bush (`#27..#28`)** | `0x464C10(sprite, seed, isSnow)` | `[B]` only | `28×20×21` foliage cluster; single boolean parameter switches green vs snow palette |
| **Ore & Gem Deposits (`#29..#35`)** | `0x465620`, `0x466060`, `0x466000`, `0x4660C0`, `0x466120`, `0x466180`, `0x4661E0` → shared `0x465680(sprite, seed, rockRGB, oreRGB)` | `[B]` only | `23×15×21` boulder with procedurally placed ore/crystal veins; each deposit wrapper is ~83 bytes passing its `(rockRGB, oreRGB)` pair to `0x465680` |
| **Mermaid / Merman (`#130..#131`)** | `0x3C86B0` (procedural head) + `.cub` body/hand | Head `[BDV]` | Hybrid: real 0.2.5 procedural human head on `mermaid-body.cub` / `merman-body.cub` |

All remaining **163 species** load static `.cub` voxel sprites from `sprites/` and still receive live `body_seed` scale modulation from `RVA 0x140E60` + actor sizing from `CreatureSize025`.
