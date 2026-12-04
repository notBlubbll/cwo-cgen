# Cube World Species Dispatch System RE

**Binary:** `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**Image Base:** 0x180000000  
**Analysis Date:** 2026-11-28

## Summary

Reverse engineered the species dispatch system in Cube World 0.2.5's procedural creature generator (`creaturegen::plasma::generator`). Generated C++ code providing complete species enumeration and dispatch functionality.

## Key Findings

### Species Jump Table (RVA 0x4ECB14)
- **197 entries** mapping species IDs 4-200 to handler cases
- **175 unique handlers** (many species share parameter presets)
- Entry format: signed 32-bit relative offset from table base
- Target calculation: `target_va = image_base + table_rva + rel32`

### Variant Sub-dispatch Table (RVA 0x4ED138)
- **10 entries** for variant byte dispatch (0-9)
- **10 unique targets** (each variant has distinct handling)
- Used for sub-type variations within species

### Species Groups (Shared Presets)
Several species share identical rendering parameters:
- **5 species:** ORC, WATER_BUBBLE, OWL, SNOW_GOLEM, BLUE_TURTLE
- **4 species:** TURTLE, COW, MOOSE, ALPHA_DOG
- **3 species:** YELLOW_SLIME, HEDGEHOG, HORNET
- **3 species:** ROCKLING, OSTRICH, SNOW_LIONESS
- **2 species each:** GOBLIN_F/ORC_F, LIZARDMAN/ZOMBIE, GOLD_DEPOSIT/GOLEM, etc.

### CreatureModels Data
Extracted **203 creature models** (the record for this is `creaturegen/creature_models.json`; an earlier revision of this report named an embedded `CreatureModels025.json` resource, and no file of that name exists in this repository):
- Model number = `2 * race + lowBit`
- Species IDs 4-200 are valid for creaturegen dispatch *(correction 2026-12-03: the real 0.2.5 dispatcher accepts IDs **4..202** — `cmp r10d, 0xc6` after subtracting 4 — with 199 table entries and 137 handlers plus a default, at table VA `0x180506C10`. The "4-200 / 175 handlers / jump table at `0x4ECB14`" figures in this report came from the 0.2.1-era analysis and are wrong for 0.2.5. See `docs/SPECIES_TABLE.md`.)*
- Names include female variants ("(f)"), environment objects (deposits, plants), etc.

## Generated Files

### `creaturegen/species_dispatch.h`
- `SpeciesId` enum (0-202 with named constants)
- `SpeciesParams` struct for rendering parameters
- `species_to_case()` - maps species ID to handler case index
- `species_name()` - returns display name for species
- Constants: `SPECIES_MIN=4`, `SPECIES_MAX=200`, `NUM_HANDLER_CASES=175`

### `creaturegen/species_dispatch.cpp`
- Complete name table (203 entries)
- Species-to-case mapping table (197 entries)
- Handler info table with original VAs and descriptions
- Placeholder parameter values (TODO: fill from handler RE)
- Detailed handler groups in comments

### `creaturegen/creature_models.json`
- Full creature model data extracted from DLL
- Format: `{ "m": race, "g": lowBit, "n": "NAME", "c": colorOverride? }`

## Handler Analysis Notes

The species switch is at offset ~0x13A5A0 in the core generator function:
```
mov r10d, [rcx+4]    ; species id from record+0x04
add r10d, -4         ; adjust to 0-based index  
cmp r10d, 0xC4       ; check bounds (196 max index)
ja default           ; jump to default if out of range
```

Each handler case:
1. Sets up paint parameters (colors @ record+0x34..+0xD4)
2. Sets weight values (@ record+0xC0..+0xF4) 
3. Writes scale/height to record+0x60/+0x68
4. Constructs painter functor via variant sub-dispatch

## Usage Example

```cpp
#include "species_dispatch.h"

void spawn_creature(uint32_t species_id) {
    if (!creaturegen::is_valid_species(species_id)) return;
    
    const auto& params = creaturegen::get_species_params(species_id);
    int case_idx = creaturegen::species_to_case(species_id);
    
    printf("Spawning %s (case %d, scale %.2f)\n",
           creaturegen::species_name(static_cast<creaturegen::SpeciesId>(species_id)),
           case_idx, params.scale);
}
```

## References

- `C:\Users\User\Desktop\EXPERIMENTS\CWO\.opencode-findings\creaturegen-spawn-api.md` - Full generator API
- `C:\Users\User\Desktop\EXPERIMENTS\CWO\tools\species_table.py` - Original table dumper
- `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\cur\creaturegen-lambdas.c` - Decompiled painter lambdas

## TODO

- [ ] Extract actual parameter values from each handler case (scale, height, colors)
- [ ] Map handlers to specific painter function sets
- [ ] Document variant sub-dispatch logic (which variants use which painters)
- [ ] Cross-reference with race-templates.txt for spawn configuration
