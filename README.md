# CWO-CGEN: Cube World Creature Generation System

**Reverse-engineered procedural creature generation from Cube World Omega (0.2.5)**

> **Live 3D Creature Viewer (203 / 203 models):** **[https://notblubbll.github.io/cwo-cgen/](https://notblubbll.github.io/cwo-cgen/)** (direct: [web/](https://notblubbll.github.io/cwo-cgen/web/))

This repository contains a C++ replication of Cube World's creature generation system, reverse-engineered from `cubeworld-avx2.dll` (SHA256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17`; the `c5c08b24…` string seen elsewhere is only the legacy `game-lib\releases\` folder label, not a file hash), complete subsystem documentation, and an interactive WebGL 3D viewer covering all 203 creature models. See [Coverage status](#-coverage-status-how-exact-is-this-repo) for what is oracle-exact and what is approximate.

## 🎮 What This Is

Cube World generates most creatures procedurally at runtime using seeds; the rest are static `.cub` voxel models. This repository reverse-engineers that system. It has two implementations, and they do **not** have the same fidelity:

- **`web/wasm/omega-025.wasm`** is a lift of the real 0.2.5 painter machine code. It reproduces the game's output byte for byte on the species it covers (see the coverage section below).
- It is a reconstruction from decompiled code, not a byte-exact replica. Wollay's three published gates (human/elf baldness, dwarf baldness, undead angry brows) are implemented, and the undead port now draws the real brow voxels too; its other seed offsets come mainly from the 0.2.1 build. See [docs/WOLLAY_VERIFICATION.md](docs/WOLLAY_VERIFICATION.md).

It allows you to:

- Generate creatures from the same seeds (byte-identical for the 39 WASM-lifted species; the hand port in `creaturegen/` does not reproduce the game's shapes - see "Coverage status")
- Understand how Wollay's voxel creature system works
- Port the generation logic to other projects (e.g., CW3, mods)
- Create tools that work with creature data

## 📊 Coverage status: how exact is this repo

All 203 species (`#0..#202`) are shown in the viewer. "203 / 203" means every species has a model, **not** that every model is generated exactly. Measured against the real 0.2.5 DLL (`SHA256 574fe21b…`, dispatcher `RVA 0x145690`), on 2026-12-03:

| Class | Species | Count | What the viewer shows | Evidence |
|-------|---------|------:|------------------------|----------|
| **Procedural, lifted from the DLL** | `#0..#35`, `#202` | 37 | Voxel grids computed live by `omega-025.wasm` from the DLL's own painter code | byte-identical to the DLL for every (species, slot, seed) tested |
| **Hybrid** | `#130` Mermaid, `#131` Merman | 2 | DLL-lifted procedural head on a static `.cub` body | head byte-identical; body is the game's `.cub` |
| **Static `.cub`** | all others except `#36` | 163 | The game's own `.cub` files plus the 63-float rig from `RVA 0x140E60` | bundle bytes equal the game files |
| **Approximated** | `#36` Water Bubble | 1 | A stand-in: the DLL exposes no painter closure and there is no `.cub` | none — this one is a guess |
| **Total** | | **203** | | |

- The lifted painters are 39 species (37 + 2 hybrid), made up of **74 distinct closure functions** used in 163 (species, slot) places.
- The parity measurement is in `tools/generated/parity_report.md`: 1304 of 1304 (species, slot, seed) tests byte-identical over 8 seed pairs, 39 of 39 species. A later re-run with 12 seed pairs reports 1956 of 1956 (`cwo-cgen-viewer-parity-2026-12-03.md`), and 163 of 163 `.cub` bundles equal to the game's files.
- The **hand port in `creaturegen/`** is not covered by that measurement, and it does **not** match the game. It was compared output-for-output with the real DLL on 2026-12-04 (`cwo-cgen-painters-verify-2026-12-03.md`): every painter scored **0 % voxel-exact and 0 % colour-exact**, and the grid dimensions differed on 100 % of the seeds tested (for example the port draws an `18x18x12` arm where the game has a `5x6x4` hand). 34 of the 39 function addresses cited in its sources are 0.2.1 addresses that are not function entries in 0.2.5, and several of its painters (arms, legs, tails, spikes, shells, stripes) have no counterpart in the game's dispatch at all. Its hash, size tables and the elf/human baldness gate are verified against the binary; its *geometry and colours* are a re-imagining, not a port. `docs/parts/*.md` record the known differences.

## 📁 Repository Structure

```
cwo-cgen/
├── index.html                  # Redirects GitHub Pages root → web/
├── web/                        # 3D Creature Viewer (203/203 models; see "Coverage status")
│   ├── index.html
│   ├── css/style.css           # Cube World pixel-frame GUI + bundled CW fonts
│   ├── fonts/                  # cwo-cube10.woff2, cwo-small8.woff2
│   ├── js/
│   │   ├── app.js              # Three.js viewer + 0.2.5 rig assembly
│   │   └── cgen.js             # Hand-written PRNG + painters (stand-in for #36 only; shapes do not match the game)
│   ├── wasm/
│   │   └── omega-025.wasm      # 39 species lifted from the real 0.2.5 DLL painters
│   └── sprites/
│       ├── creature-sprites.json   # 203 species metadata + 0.2.5 63-float rigs
│       └── creature-bundles.json   # Compact palette-indexed static .cub models
├── creaturegen/                # Hand-written C++ port (verified hash/size rules; painter geometry is NOT the game's)
│   ├── prng.h / .cpp           # appearance_hash (0x27d4eb2d finalizer)
│   ├── species_dispatch.h/.cpp # Species dispatch + handlers
│   ├── paint_params.h / .cpp   # 256-byte color/param structure
│   ├── generator.h / .cpp      # Main 7-slot generator
│   ├── creature_size.h         # Actor size rules (ported from CreatureSize025.cs)
│   ├── creature_models.json    # 203 model records
│   └── painters/               # body_base, head, limbs, accessories
├── tools/
│   ├── build_web_assets.py     # Pack static .cub sprites into compact bundles
│   ├── extract_release_poses.py# Extract quadruped/flying rig flags
│   ├── extract_omega025_all.py # Invoke 0.2.5 DLL (0x140E60 + 0x145690)
│   ├── extract_omega025_wasm.py # Lift the 0.2.5 painters into omega-025.wasm
│   └── generated/parity_report.md  # WASM-vs-DLL parity measurement
└── docs/
    ├── CHAR_TGEN_RULES.md      # 0.2.5 generation rules
    ├── OMEGA_025_GENERATORS.md # 0.2.5 DLL RVAs, 63-float rigs, 74 closures
    ├── WOLLAY_VERIFICATION.md  # Wollay's blog snippets vs. the binary and vs. the port
    ├── HASH_CONSTANTS.md       # Hash constants + test vectors
    ├── SPECIES_TABLE.md        # 203-species table & coverage split
    ├── parts/                  # 8 decompilation notes (mostly from the 0.2.1 build)
    └── findings/               # Reverse engineering reports
```

## 🔑 Core Algorithm: The Hash

Cube World uses a custom integer hash for procedural generation. It is built from xxHash32's prime constants rather than MurmurHash3's (earlier versions of this file called it a "MurmurHash3 finalizer", which is not accurate: MurmurHash3's finalizer uses `0xff51afd7` and `0xc4ceb9fe1`):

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
| `0x27d4eb2d` | - | Finalizer multiply (`0x27d4eb2f` minus 2) |
| `0x165667b1` | - | X-coordinate multiplier (xxHash32 `PRIME32_5`) |
| `0x26254a26` | - | Y-coordinate multiplier |
| `0x27d4eb2f` | - | Z-coordinate multiplier (xxHash32 `PRIME32_4`) |

## 🧬 Two Seeds Control Appearance (NOT Three!)

Every creature's appearance is determined by **two** 32-bit seeds. In the real 0.2.5 painters each seed is hashed **separately**, as a 32-bit lane: a feature's random value is `appearance_hash(seed + salt)` of either the body seed or the detail seed.

| Seed | Wire Offset | Controls (from the 0.2.5 painters) |
|------|-------------|--------------------------------------|
| **Body** | 0x44 (SlotsA) | Skin colour, hand/foot/body geometry, per-part scales, non-detail mob geometry |
| **Detail** | 0x48 (SlotsB) | Hair, the baldness gates, eyes/expression, slimes, crab and bat heads |

Examples confirmed against the DLL: skin colour uses `lane(body_seed, 0..3)`; elf/human male baldness uses `lane(detail_seed, 7) % 10 == 0`; dwarf male baldness uses `lane(detail_seed, 9) & 3` and `lane(detail_seed, 10) & 1`. The undead angry-eyebrow gate is `lane(body_seed, 4) & 1 == 1`, and only in a neutral expression — confirmed, see [docs/WOLLAY_VERIFICATION.md](docs/WOLLAY_VERIFICATION.md).

**Origin (0x4C) does NOT affect appearance!** It controls:
- **Spawn location** (maps to world coordinates via `ForOrigin()`)
- **Gear generation** (mixed into equipment seed calculation)

The hand port in `creaturegen/` documents a 64-bit combined seed in some of its interfaces:
```cpp
uint64_t seed = (uint64_t)body_seed | ((uint64_t)detail_seed << 32);
uint32_t part_hash = appearance_hash((uint32_t)(seed + part_salt));
int variation = part_hash % modulo;
```
A hash written exactly this way would depend only on `body_seed`, because the cast keeps the low 32 bits. The painters in `creaturegen/painters/head.cpp` do not use this form: they call `lane(body, …)` and `lane(detail, …)` on the two seeds separately, as the binary does. Which parts of the port still rely on the combined form was not audited.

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

## 🔍 Checked Against Wollay's Published Code

Wollay published three creature-generation snippets on his [blog](https://wollay.com/blog/zombies-code-snippets-and-signature-abilities/). Each was checked against the real 0.2.5 DLL and against the hand-written port in `creaturegen/`. The snippets are real rules of the binary. The port implements all three gates (human/elf baldness, dwarf baldness, undead angry brows) and also draws the undead brow voxels.

### Undead Angry Faces (50%)
**Wollay's code:**
```c
if (fastRand(seed++) % 2 && expression == NEUTRAL) {
    eyebrowExpression = ANGRY;
}
```

**In the 0.2.5 binary:** present, in the Undead head painter (`RVA 0x3CDCB0`). At `0x1803d484d`, in the neutral expression the eyebrows are drawn angry when `appearance_hash(body_seed + 4) & 1 == 1`. A non-neutral expression always wins. Confirmed against the running DLL: symmetric difference 0 on race 10 (220 seeds) and on every race-11 seed whose brow voxel was still visible. Stepping the detail seed never flips it. An earlier claim that the bit was `lane(detail_seed, 8) & 1` is withdrawn. (The bit is `== 1`, not `== 0` — `cmove` keeps the requested expression when the bit is clear.)
**In the port (`undeadAngryBrows_025` in `head.h`, called from `HeadPainter::paint`):** the same rule, applied only to races 10–11 and only when the requested expression is neutral, plus the brow voxels in `paintUndeadBrows025` (four voxels per brow, both sides, the binary's blend/solid formulas). **Matches** (the formulas are verified; the placement is a documented box-relative adaptation to the port's own head box).

### Male Baldness (10%)
**Wollay's code:**
```c
if (female || fastRand(seed++) % 10) {
    setGradient(hairColor1, 0, hairColor2, sizeZ - 4);
    hair(x, y, 9, headWidth, headDepth, headHeight - 6, 7, seed++, female);
}
```

**In the 0.2.5 binary:** present. Males are bald exactly when `lane(detail_seed, 7) % 10 == 0` (42 of 400 detail seeds in the oracle run; females never). Male Elves share the rule.
**In the port (`head.cpp` step 5, `head.h` `HairPainter::paint025`):** elf/human males (races 0–3) now run the **real 0.2.5 painter `FUN_1803c4670`** — ported byte-exact and oracle-verified against the live DLL: **80/80 full-set (20 detail seeds × both sexes × flat/real ctx), zero missing/extra voxels** (`re/hair_oracle025.py`; details in `.opencode-findings/cwo-cgen-hair-painter-port-2026-12-05.md` §§1–10). Races 4+ still use the 0.2.1-derived approximation, whose colour/seed is UNVERIFIED for 0.2.5.

### Dwarf Baldness (50%)
**Wollay's code:**
```c
// half of male dwarves are bald
if (fastRand(seed++) % 2) {
    setGradient(hairColor1, z - 4, hairColor2, z + headHeight + 4);
    goblinHair(x, y, z, headWidth, headDepth, headHeight, seed++, female);
}
```

**In the 0.2.5 binary:** the gate exists (188 of 400 detail seeds bald for males; females never). The exact hash the binary uses is **not identified**.
**In the port:** `hasHair_025` returns true for dwarves, so hair is always drawn. **Not implemented.**

See [docs/WOLLAY_VERIFICATION.md](docs/WOLLAY_VERIFICATION.md) for the decompiled code, the oracle method and the open questions.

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

Figures marked ✔ were re-checked against the real 0.2.5 binary on 2026-12-03; the rest are counts from the earlier decompilation notes and have not been re-checked.

- ✔ **203 species** have a rig from `RVA 0x140E60`; the species jump table covers **199 ids (`4..202`)**
- ✔ **137 distinct paint-parameter handlers + 1 default** (138 distinct jump targets at `VA 0x180506C10`)
- ✔ **74 distinct procedural closure functions**, used in 163 (species, slot) places across 39 species
- **33+ painter functions** described in `docs/parts/` (count from the 0.2.1-era decompilation notes)
- **72+ lambda call sites** documented (same source)
- **15 salt constants** identified (same source; the 0.2.5 oracle shows some differ — see `WOLLAY_VERIFICATION.md`)

Earlier versions of this file stated "175 unique handlers" and "197 species (IDs 4-200)". Both came from a misread of code bytes as a jump table at `0x4ECB14`; see `SPECIES_TABLE.md`.

## 🔬 Reverse Engineering Method

1. **Static analysis** with Ghidra (11.4.3 for the 0.2.5 binary; the earlier `docs/parts/` notes come from the 0.2.1 build)
2. **Calling the real DLL**: the painter dispatcher (`RVA 0x145690`) and rig function (`RVA 0x140E60`) are invoked directly and their output compared with the port and the WASM lift
3. **Decompiling and disassembling** specific functions to confirm rules found by probing
4. **Comparison with Wollay's published code snippets** (see `docs/WOLLAY_VERIFICATION.md`)

The hand-written port in `creaturegen/` was reconstructed from the 0.2.1 decompilation of the creature-generator region `0x13A5A0..0x144D93` (0.2.1 addresses). It was compared output-for-output with the real 0.2.5 DLL on 2026-12-04: **0 % voxel- and colour-exact on every painter**, with different grid dimensions on every seed tested. Use the WASM lift for output that matches the game; the hand port is useful for reading the verified *rules* (hash, size tables, baldness gate), not for its shapes.

## 📚 Documentation

### Core Reference
- [CHAR_TGEN_RULES.md](docs/CHAR_TGEN_RULES.md) — 0.2.5 generation rules: seed architecture (`body`/`detail`/`variant`), 4-salt scale modulation, `CreatureSize025`, the 7 playable head painters, and the non-playable procedural mob/deposit/bush painters
- [OMEGA_025_GENERATORS.md](docs/OMEGA_025_GENERATORS.md) — 0.2.5 DLL entry points (`0x140E60`, `0x145690`), 63-float rig layout, and the 74 procedural closures
- [WOLLAY_VERIFICATION.md](docs/WOLLAY_VERIFICATION.md) — Wollay's blog snippets checked against the binary and against the port
- [HASH_CONSTANTS.md](docs/HASH_CONSTANTS.md) — Hash constants, formulas, and test vectors (the test vectors were re-computed and are correct)
- [SPECIES_TABLE.md](docs/SPECIES_TABLE.md) — 203-species enumeration (`#0..#202`) and coverage breakdown

### Subsystem Decompilation Docs (`docs/parts/`)

These are notes from the decompilation of the **0.2.1** build (`re\v021`), unless a document says otherwise. Function addresses in them (`0x18042xxxx`–`0x18048xxxx`) are 0.2.1 addresses and do not hold for 0.2.5. The salts and call sites they record are the source of the hand port's seed offsets and have not been re-checked on 0.2.5.

- [PRNG_SYSTEM.md](docs/parts/PRNG_SYSTEM.md) — the appearance hash, lane salts, and coordinate hashes
- [SPECIES_HANDLERS.md](docs/parts/SPECIES_HANDLERS.md) — species dispatch; **its "175 handlers at `0x4ECB14`" table is superseded** — see the note at the top of that file
- [GENERATOR_CORE.md](docs/parts/GENERATOR_CORE.md) — 7-slot orchestration (`0x130` bytes/slot) and output pipeline
- [BODY_PAINTERS.md](docs/parts/BODY_PAINTERS.md) — Torso, shoulders, and base body geometry painters
- [HEAD_PAINTERS.md](docs/parts/HEAD_PAINTERS.md) — Head, face, eyes, ears, hair, and snout painters (0.2.1 addresses)
- [LIMB_PAINTERS.md](docs/parts/LIMB_PAINTERS.md) — Arms, legs, hands, feet, and tail painters
- [ACCESSORY_PAINTERS.md](docs/parts/ACCESSORY_PAINTERS.md) — Wings, spikes, horns, and pattern/marking painters
- [VOXEL_PRIMITIVES.md](docs/parts/VOXEL_PRIMITIVES.md) — Low-level voxel grid and shape drawing primitives

### Reverse Engineering Findings (`docs/findings/`)
- [**Seed/Name/Appearance System**](docs/findings/seed-name-appearance-system.md) — Complete name & appearance generation docs (201 race name templates, 20 cultural naming templates, seed → appearance pipeline)
- [**Additional Creature Features**](docs/findings/creature-additional-features.md) — Size, expressions, animation, equipment
- [Race Families Data](docs/data/race-families.txt) — All 193 race families (201 IDs)

### Live Interactive Viewer (GitHub Pages)
- [**CWO-CGEN 3D Creature Viewer**](https://notblubbll.github.io/cwo-cgen/) (`web/`) — shows all **203 / 203** species of `cubeworld-avx2.dll` (0.2.5). Fidelity differs by species; see [Coverage status](#-coverage-status-how-exact-is-this-repo):
  - **37 procedural + 2 hybrid** species are computed live by `web/wasm/omega-025.wasm`, a lift of the real 0.2.5 painter code (dispatcher `RVA 0x145690`), for any Body/Detail seed pair you pick. This covers the 16 playable races, Zombie, 4 Slimes, Hedgehog, Hornet, Crab, Bat, Troll, Ogre, Dark Troll, Bushes, the 7 Ore/Gem Deposits, and the Mermaid/Merman heads.
  - **163 static `.cub`** models (the game's own files) assembled with the 63-float 0.2.5 rig (`RVA 0x140E60`) (`web/sprites/creature-bundles.json`)
  - **1 approximated** model: `#36` Water Bubble has no painter and no `.cub` in the game
  - Cube World pixel-frame GUI (`CW Cube` / `CW Medium` fonts), clickable `<` `>` Body & Detail seed steppers, hash/color swatch inspector (the inspector's "baldness" label is a guess and does not match the binary — see `WOLLAY_VERIFICATION.md`), exploded view, lighting presets, and PNG screenshot export
  - Asset rebuild pipeline: `tools/build_web_assets.py` → `tools/extract_release_poses.py` → `tools/extract_omega025_all.py`; the WASM lift is `tools/extract_omega025_wasm.py`

## 🙏 Credits

- **Wollay** - Original Cube World creator
- Reverse engineering by the CWO project team
- xxHash by Yann Collet (the game's hash reuses xxHash32's prime constants)

## ⚖️ License

This is a clean-room reverse engineering effort for educational and interoperability purposes. The original Cube World is © Picroma.

---

*Last updated: 2026-11-29*
