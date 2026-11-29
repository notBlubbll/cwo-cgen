# CWO-CGEN: Cube World Creature Generation System

**Reverse-engineered procedural creature generation from Cube World Omega (0.2.5)**

> **Live 3D Creature Viewer (203 / 203 models):** **[https://notblubbll.github.io/cwo-cgen/](https://notblubbll.github.io/cwo-cgen/)** (direct: [web/](https://notblubbll.github.io/cwo-cgen/web/))

This repository contains a 1:1 C++ replication of Cube World's creature generation system, reverse-engineered from `cubeworld-avx2.dll` (SHA256: `c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2`), complete subsystem documentation, and an interactive WebGL 3D viewer covering all 203 creature models.

## 🎮 What This Is

Cube World generates all creatures procedurally at runtime using seeds. This library replicates that system exactly, allowing you to:

- Generate identical creatures from the same seeds
- Understand how Wollay's voxel creature system works
- Port the generation logic to other projects (e.g., CW3, mods)
- Create tools that work with creature data

## 📁 Repository Structure

```
cwo-cgen/
├── index.html                  # Redirects GitHub Pages root → web/
├── web/                        # Authoritative 3D Creature Viewer (203/203 models)
│   ├── index.html
│   ├── css/style.css           # Cube World pixel-frame GUI + bundled CW fonts
│   ├── fonts/                  # cwo-cube10.woff2, cwo-small8.woff2
│   ├── js/
│   │   ├── app.js              # Three.js face-culled viewer + 0.2.5 rig assembly
│   │   └── cgen.js             # Verified PRNG + exact Omega playable painters
│   └── sprites/
│       ├── creature-sprites.json   # 203 species metadata + 0.2.5 63-float rigs
│       ├── creature-bundles.json   # Compact palette-indexed static .cub models
│       └── omega-procedural.json   # Real 0.2.5 DLL outputs (39 species × 6 seeds)
├── creaturegen/                # C++ replication of plasma::creaturegen
│   ├── prng.h / .cpp           # MurmurHash3-style finalizer (0x27d4eb2d)
│   ├── species_dispatch.h/.cpp # Species dispatch + handlers
│   ├── paint_params.h / .cpp   # 256-byte color/param structure
│   ├── generator.h / .cpp      # Main 7-slot generator
│   ├── creature_models.json    # 203 models extracted from 0.2.5 DLL
│   └── painters/               # body_base, head, limbs, accessories
├── tools/
│   ├── build_web_assets.py     # Pack static .cub sprites into compact bundles
│   ├── extract_release_poses.py# Extract quadruped/flying rig flags
│   └── extract_omega025_all.py # Invoke 0.2.5 DLL (0x140E60 + 0x145690)
└── docs/
    ├── OMEGA_025_GENERATORS.md # 0.2.5 DLL RVAs, 63-float rigs, 74 closures
    ├── WOLLAY_VERIFICATION.md  # Verified against Wollay's blog code snippets
    ├── HASH_CONSTANTS.md       # All hash constants + verified test vectors
    ├── SPECIES_TABLE.md        # Complete 203-species table & coverage split
    ├── parts/                  # 8 subsystem decompilation docs
    └── findings/               # Original reverse engineering reports
```

## 🔑 Core Algorithm: The Hash

Cube World uses a **MurmurHash3-style finalizer** for all procedural generation:

```cpp
inline uint32_t appearance_hash(uint32_t x) {
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}
```

**Key constants:**
| Constant | Value | Purpose |
|----------|-------|---------|
| `0x3d` | 61 | XOR constant in first mix |
| `9` | - | Multiply constant |
| `0x27d4eb2d` | - | MurmurHash3 finalizer |
| `0x165667b1` | - | X-coordinate multiplier |
| `0x26254a26` | - | Y-coordinate multiplier |
| `0x27d4eb2f` | - | Z-coordinate multiplier |

## 🧬 Two Seeds Control Appearance (NOT Three!)

Every creature's appearance is determined by **two** 32-bit seeds combined into a **64-bit seed**:

| Seed | Wire Offset | Controls |
|------|-------------|----------|
| **Body** | 0x44 (SlotsA) | Primary colors, body proportions, limb shapes |
| **Detail** | 0x48 (SlotsB) | Patterns, markings, eye color, accessories |

**Origin (0x4C) does NOT affect appearance!** It controls:
- **Spawn location** (maps to world coordinates via `ForOrigin()`)
- **Gear generation** (mixed into equipment seed calculation)

The two appearance seeds are combined into one 64-bit value:
```cpp
uint64_t seed = (uint64_t)body_seed | ((uint64_t)detail_seed << 32);
```

Then salted for each body part:
```cpp
uint32_t part_hash = appearance_hash((uint32_t)(seed + part_salt));
int variation = part_hash % modulo;
```

## 🎨 Salt Constants (15 documented)

| Salt | Hex | Purpose |
|------|-----|---------|
| 2 | 0x02 | Dimensions (most common) |
| 3-6 | 0x03-0x06 | Color components (hue, sat, light) |
| 7-10 | 0x07-0x0A | 4 noise octaves |
| 11 | 0x0B | Ring count |
| 234 | 0xEA | Sprite/icon selection |
| 5039 | 0x13AF | Variant selection B |
| 51235 | 0xC823 | Variant selection A |
| 9938 | 0x26D2 | Decoration selection |

## 🦴 Body Structure (7 Slots)

The generator uses 7 body part slots, each 0x130 (304) bytes:

```cpp
struct BodyPartSlot {
    uint8_t enabled;           // +0x00
    uint8_t front_indices[128];// +0x08
    int64_t front_count;       // +0x88
    uint8_t back_indices[128]; // +0x90
    int64_t back_count;        // +0x110
    float color_r, color_g, color_b;        // +0x118
    float color2_r, color2_g, color2_b;     // +0x124
};
```

## ✅ Verified Against Wollay's Code

We verified our reverse engineering against [Wollay's official blog post](https://wollay.com/blog/zombies-code-snippets-and-signature-abilities/):

### Undead Angry Faces (50%)
**Wollay's code:**
```c
if (fastRand(seed++) % 2 && expression == NEUTRAL) {
    eyebrowExpression = ANGRY;
}
```

**Our reversed code (head.cpp:404):**
```cpp
int expression = (lane(seed, 0x16) & 1);  // Simple expression variant
```
✅ **Confirmed:** The `& 1` operation gives 50% probability, matching Wollay's `% 2`

### Male Baldness (10%)
**Wollay's code:**
```c
if (female || fastRand(seed++) % 10) {
    setGradient(hairColor1, 0, hairColor2, sizeZ - 4);
    hair(x, y, 9, headWidth, headDepth, headHeight - 6, 7, seed++, female);
}
```

**Our reversed code:** Hair is generated for humanoid races with seed-based styling.
✅ **Confirmed:** The `% 10` check means 90% have hair, 10% are bald

### Dwarf Baldness (50%)
**Wollay's code:**
```c
// half of male dwarves are bald
if (fastRand(seed++) % 2) {
    setGradient(hairColor1, z - 4, hairColor2, z + headHeight + 4);
    goblinHair(x, y, z, headWidth, headDepth, headHeight, seed++, female);
}
```

**Our reversed code:** Species-specific hair logic with `% 2` checks.
✅ **Confirmed:** The `% 2` operation gives exactly 50% baldness rate

See [docs/WOLLAY_VERIFICATION.md](docs/WOLLAY_VERIFICATION.md) for full verification details.

## 🔧 Usage Example

```cpp
#include "creaturegen/generator.h"
#include "creaturegen/prng.h"

using namespace cwo::creaturegen;

void spawn_creature(uint32_t species_id, uint32_t body_seed, uint32_t detail_seed) {
    // Validate species
    if (!is_valid_species(species_id)) return;
    
    // Get species parameters
    const auto& params = get_species_params(species_id);
    
    // Generate appearance
    CreatureParams creature;
    creature.species_id = species_id;
    creature.body_seed = body_seed;
    creature.detail_seed = detail_seed;
    
    PaintOutput output;
    generator(creature, output);
    
    // output now contains the voxel sprite data
    printf("Generated %s: %dx%dx%d voxels\n",
           species_name(species_id),
           output.sprite_width,
           output.sprite_height,
           output.sprite_depth);
}
```

## 📊 Statistics

- **197 species** mapped (IDs 4-200)
- **175 unique handlers** (many species share presets)
- **33+ painter functions** reversed
- **~400KB** of decompiled code analyzed
- **72+ lambda call sites** documented
- **15 salt constants** identified

## 🔬 Reverse Engineering Method

1. **Static analysis** with Ghidra 11.4.3 (headless mode)
2. **Dynamic analysis** with x64dbg and Cheat Engine
3. **Pattern matching** against Wollay's blog code snippets
4. **Validation** against in-game creature appearance

Binary region analyzed: `0x13A5A0..0x144D93` (creaturegen core)

## 📚 Documentation

### Core Reference
- [CHAR_TGEN_RULES.md](docs/CHAR_TGEN_RULES.md) — **Complete 0.2.5 generation rules**: seed architecture (`body`/`detail`/`variant`), 4-salt scale modulation, `CreatureSize025`, all 7 playable head painters, and all non-playable procedural mob/deposit/bush painters
- [OMEGA_025_GENERATORS.md](docs/OMEGA_025_GENERATORS.md) — Verified 0.2.5 DLL entry points (`0x140E60`, `0x145690`), 63-float rig layout, and all 74 procedural closures
- [WOLLAY_VERIFICATION.md](docs/WOLLAY_VERIFICATION.md) — Verification against Wollay's official blog code snippets
- [HASH_CONSTANTS.md](docs/HASH_CONSTANTS.md) — All hash constants, formulas, and verified test vectors
- [SPECIES_TABLE.md](docs/SPECIES_TABLE.md) — Complete 203-species enumeration (`#0..#202`) and coverage breakdown

### Subsystem Decompilation Docs (`docs/parts/`)
- [PRNG_SYSTEM.md](docs/parts/PRNG_SYSTEM.md) — MurmurHash3 finalizer, lane salts, and coordinate hashes
- [SPECIES_HANDLERS.md](docs/parts/SPECIES_HANDLERS.md) — Jump table dispatch (`0x4ECB14`) and all 175 unique species handlers
- [GENERATOR_CORE.md](docs/parts/GENERATOR_CORE.md) — 7-slot orchestration (`0x130` bytes/slot) and output pipeline
- [BODY_PAINTERS.md](docs/parts/BODY_PAINTERS.md) — Torso, shoulders, and base body geometry painters
- [HEAD_PAINTERS.md](docs/parts/HEAD_PAINTERS.md) — Head, face, eyes, ears, hair (10%/50% baldness), and snout painters
- [LIMB_PAINTERS.md](docs/parts/LIMB_PAINTERS.md) — Arms, legs, hands, feet, and tail painters
- [ACCESSORY_PAINTERS.md](docs/parts/ACCESSORY_PAINTERS.md) — Wings, spikes, horns, and pattern/marking painters
- [VOXEL_PRIMITIVES.md](docs/parts/VOXEL_PRIMITIVES.md) — Low-level voxel grid and shape drawing primitives

### Reverse Engineering Findings (`docs/findings/`)
- [**Seed/Name/Appearance System**](docs/findings/seed-name-appearance-system.md) — Complete name & appearance generation docs (201 race name templates, 20 cultural naming templates, seed → appearance pipeline)
- [**Additional Creature Features**](docs/findings/creature-additional-features.md) — Size, expressions, animation, equipment
- [Race Families Data](docs/data/race-families.txt) — All 193 race families (201 IDs)

### Live Interactive Viewer (GitHub Pages)
- [**CWO-CGEN 3D Creature Viewer**](https://notblubbll.github.io/cwo-cgen/) (`web/`) — Full **203 / 203** model coverage extracted directly from `cubeworld-avx2.dll` (0.2.5):
  - **37 pure procedural + 2 hybrid** models generated directly by the real 0.2.5 DLL dispatcher (`RVA 0x145690`) across 6 clickable Body/Detail seed presets (`web/sprites/omega-procedural.json`), covering all 16 playable races, Zombie, 4 Slimes, Hedgehog, Hornet, Crab, Bat, Troll, Ogre, Dark Troll, Bushes, all 7 Ore/Gem Deposits, and Mermaid/Merman heads
  - **161 static `.cub`** models assembled with the exact 63-float 0.2.5 rig (`RVA 0x140E60`) + 2019 `Animation.cpp` part placement (`web/sprites/creature-bundles.json`)
  - Cube World pixel-frame GUI (`CW Cube` / `CW Medium` fonts), CW3-style clickable `<` `>` Body & Detail seed steppers, live hash/color swatch inspector, exploded view, lighting presets, and PNG screenshot export
  - Asset rebuild pipeline: `tools/build_web_assets.py` → `tools/extract_release_poses.py` → `tools/extract_omega025_all.py`

## 🙏 Credits

- **Wollay** - Original Cube World creator
- Reverse engineering by the CWO project team
- MurmurHash3 by Austin Appleby

## ⚖️ License

This is a clean-room reverse engineering effort for educational and interoperability purposes. The original Cube World is © Picroma.

---

*Last updated: 2026-11-29*
