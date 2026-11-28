# Cube World Species Dispatch System RE

**Binary:** `cubeworld-avx2.dll` (SHA256: c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2)  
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
Extracted **203 creature models** from embedded `CreatureModels025.json` resource:
- Model number = `2 * race + lowBit`
- Species IDs 4-200 are valid for creaturegen dispatch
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
