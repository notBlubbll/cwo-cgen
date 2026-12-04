# Species Dispatch System - Complete Handler Documentation

**Binary:** cubeworld-avx2.dll (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)  
**Image Base:** 0x180000000  
**Analysis Date:** 2026-11-28  
**Verification Status:** The handler table in this document is superseded; see the build note below

**Build note (2026-12-03):** the "175 handlers" table and the "jump table at RVA `0x4ECB14`" below are **wrong for both builds**. In the real 0.2.5 binary (`cubeworld-avx2.dll`, SHA256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17`), `0x1804ECB14` holds ordinary code, its address is not referenced as a table anywhere, and the species dispatch is:

```asm
0x180140f14: mov  r10d, [rcx+4]          ; species id
0x180140f18: add  r10d, -4               ; 0-based
0x180140f1c: cmp  r10d, 0xc6             ; range check -> valid ids are 4..202 (199 ids)
0x180140f23: ja   0x1801453b9            ; default handler
0x180140f30: lea  r11, [rip+0x3c5cd9]    ; = 0x180506C10, the real table
0x180140f37: movsxd r10, [r11+r10*4]
0x180140f3b: add  r10, r11
0x180140f3e: jmp  r10
```

The table at `0x180506C10` has 199 signed entries resolving to **138 distinct targets (137 handlers + 1 default)** inside `FUN_180140e60`. The only species routed to the default target is `#36` Water Bubble. The current, binary-derived mapping is `SPECIES_CASE_TABLE` in `creaturegen/species_dispatch.cpp`. The rest of this document is kept as the 0.2.1-era record; its case numbers do not match the real table.

## Overview

The species dispatch system in Cube World 0.2.5 handles 197 valid species (IDs 4-200) through a switch-based dispatcher that maps each species to a parameter handler.

### Key Statistics
- **Total Species:** 203 (IDs 0-202)
- **Valid for Creaturegen:** 197 (IDs 4-200)
- **Unique Handler Cases:** 175 (some species share parameter presets)
- **Species ID Range Check:** `cmp r10d, 0xC4` (196 max index after -4 adjustment)

## Jump Table Analysis

### Jump Tables in .rdata Section

Multiple switch implementations exist for different dispatch purposes:

| Table RVA | Purpose | Entries | Unique Targets |
|-----------|---------|---------|----------------|
| 0x4F4000 | Generic dispatch (collapsed) | 197 | 36 |
| 0x4F6940 | Medium-granularity dispatch | 197 | 167 |
| 0x4F6C48 | Per-species individual handlers | 197 | 197 |

The main generator function uses a 175-case collapsed table where species with identical rendering parameters share handlers.

### Dispatch Entry Format

```asm
; Species switch pattern
mov r10d, [rcx+4]    ; Load species ID from record+0x04
add r10d, -4         ; Adjust to 0-based index (species 4 -> index 0)
cmp r10d, 0xC4       ; Check bounds (196 = max valid index)
ja default_handler   ; Out of range -> default

; Table lookup
movsxd rax, [table_base + r10*4]  ; Load signed 32-bit offset
add rax, table_base               ; Compute target address
jmp rax                           ; Jump to handler
```

## Complete Species to Handler Case Mapping

The following table shows all 197 species IDs and their assigned handler case numbers.
Species sharing the same case number use identical rendering parameters.

### Handler Case Table (197 entries)

| Species ID | Name | Handler Case |
|------------|------|--------------|
|   4 | DWARF                     | 127 |
|   5 | DWARF_F                   |  83 |
|   6 | GOBLIN                    |  99 |
|   7 | GOBLIN_F                  | 134 |
|   8 | LIZARDMAN                 | 162 |
|   9 | LIZARDMAN_F               | 153 |
|  10 | UNDEAD                    |  48 |
|  11 | UNDEAD_F                  |  80 |
|  12 | FROGMAN                   | 137 |
|  13 | FROGMAN_F                 | 102 |
|  14 | ORC                       |  60 |
|  15 | ORC_F                     | 134 |
|  16 | ZOMBIE                    | 162 |
|  17 | GREEN_SLIME               | 153 |
|  18 | BLUE_SLIME                |  48 |
|  19 | PINK_SLIME                |  79 |
|  20 | YELLOW_SLIME              |  43 |
|  21 | HEDGEHOG                  |  43 |
|  22 | HORNET                    |  43 |
|  23 | CRAB                      | 141 |
|  24 | BAT                       | 140 |
|  25 | TROLL                     | 172 |
|  26 | OGRE                      |  33 |
|  27 | BUSH                      | 146 |
|  28 | SNOW_BUSH                 |   1 |
|  29 | IRON_DEPOSIT              | 117 |
|  30 | SILVER_DEPOSIT            | 123 |
|  31 | GOLD_DEPOSIT              |  42 |
|  32 | EMERALD_DEPOSIT           |  96 |
|  33 | SAPPHIRE_DEPOSIT          |  59 |
|  34 | RUBY_DEPOSIT              |  15 |
|  35 | DIAMOND_DEPOSIT           |  73 |
|  36 | WATER_BUBBLE              |  60 |
|  37 | MOLE                      | 124 |
|  38 | SKELETON                  | 111 |
|  39 | OLD_MAN                   | 135 |
|  40 | COLLIE                    |  85 |
|  41 | SHEPHERD_DOG              |  26 |
|  42 | SKULL_BULL                |  65 |
|  43 | ALPACA                    |  37 |
|  44 | BROWN_ALPACA              | 144 |
|  45 | EGG                       | 112 |
|  46 | TURTLE                    |  16 |
|  47 | TERRIER                   |  95 |
|  48 | SCOTTISH_TERRIER          |  49 |
|  49 | WOLF                      | 105 |
|  50 | PANTHER                   |  25 |
|  51 | CAT                       |  86 |
|  52 | BROWN_CAT                 | 100 |
|  53 | WHITE_CAT                 |  28 |
|  54 | PIG                       |   5 |
|  55 | SHEEP                     |   9 |
|  56 | BUNNY                     |  74 |
|  57 | PORCUPINE                 |  57 |
|  58 | FRIGHTENER                |  47 |
|  59 | SAND_HORROR               |  75 |
|  60 | WIZARD                    |  55 |
|  61 | ROCKLING                  | 145 |
|  62 | GNOLL                     | 122 |
|  63 | POLAR_GNOLL               |  35 |
|  64 | MONKEY                    |  98 |
|  65 | GNOBOLD                   | 154 |
|  66 | INSECTOID                 | 120 |
|  67 | INSECT_GUARD              |  24 |
|  68 | CROW                      |  81 |
|  69 | CHICKEN                   | 128 |
|  70 | SEAGULL                   |  23 |
|  71 | PARROT                    |  82 |
|  72 | FLY                       |  32 |
|  73 | MIDGE                     |  64 |
|  74 | MOSQUITO                  | 110 |
|  75 | PLAIN_RUNNER              |  53 |
|  76 | LEAF_RUNNER               |  56 |
|  77 | SNOW_RUNNER               |  52 |
|  78 | DESERT_RUNNER             |  78 |
|  79 | PEACOCK                   |  51 |
|  80 | FROG                      |  77 |
|  81 | DUCKBILL                  |   3 |
|  82 | CROCODILE                 | 119 |
|  83 | ANUBIS                    |  97 |
|  84 | HORUS                     |  36 |
|  85 | JESTER                    |  44 |
|  86 | SPECTRINO                 |   4 |
|  87 | DJINN                     | 159 |
|  88 | MINOTAUR                  |  21 |
|  89 | IMP                       | 132 |
|  90 | SQUID                     |   6 |
|  91 | BITER                     |  34 |
|  92 | KOALA                     |  62 |
|  93 | SQUIRREL                  |  45 |
|  94 | RACCOON                   | 115 |
|  95 | OWL                       |  60 |
|  96 | PENGUIN                   | 173 |
|  97 | WEREWOLF                  |  31 |
|  98 | VAMPIRE                   |  69 |
|  99 | PONY                      |  76 |
| 100 | CAMEL                     | 129 |
| 101 | COW                       |  16 |
| 102 | BARK_BEETLE               | 103 |
| 103 | FIRE_BEETLE               | 108 |
| 104 | SNOUT_BEETLE              |   2 |
| 105 | LEMON_BEETLE              | 118 |
| 106 | HELL_DEMON                | 116 |
| 107 | GOLEM                     |  42 |
| 108 | EMBER_GOLEM               |  91 |
| 109 | SNOW_GOLEM                |  60 |
| 110 | YETI                      |  14 |
| 111 | CYCLOPS                   |  71 |
| 112 | MAMMOTH                   |  61 |
| 113 | LICH                      |  30 |
| 114 | SNOW_BERRY_BUSH           | 107 |
| 115 | COTTON_PLANT              |  41 |
| 116 | SCRUB                     |  88 |
| 117 | COBWEB_SCRUB              |   0 |
| 118 | FIRE_SCRUB                | 101 |
| 119 | GINSENG                   | 139 |
| 120 | CACTUS                    | 147 |
| 121 | THORN_TREE                |  22 |
| 122 | SCARE_CROW                |  89 |
| 123 | AIM                       |  29 |
| 124 | DUMMY                     |  70 |
| 125 | VASE                      | 169 |
| 126 | BOMB                      | 121 |
| 127 | BLUE_FISH                 | 136 |
| 128 | YELLOW_FISH               | 104 |
| 129 | SEAHORSE                  | 174 |
| 130 | MERMAID                   | 142 |
| 131 | MERMAN                    |  39 |
| 132 | SHARK                     |  38 |
| 133 | LANTERN_FISH              | 133 |
| 134 | MAW_FISH                  | 126 |
| 135 | PIRANHA                   |   7 |
| 136 | BLOW_FISH                 |  19 |
| 137 | BEAVER                    | 130 |
| 138 | MOOSE                     |  16 |
| 139 | ZEBRA                     |  50 |
| 140 | ELEPHANT                  |  58 |
| 141 | ICELING                   |  40 |
| 142 | RHINO                     |  27 |
| 143 | OSTRICH                   | 145 |
| 144 | LION                      |   8 |
| 145 | LIONESS                   |  20 |
| 146 | SKELETON_KNIGHT           |  90 |
| 147 | SKELETON_HORSE            |  10 |
| 148 | SORCERER                  |  70 |
| 149 | HYENA                     | 157 |
| 150 | GIRAFFE                   | 148 |
| 151 | WARTHOG                   | 149 |
| 152 | ANTELOPE                  | 150 |
| 153 | MAKAKE                    | 151 |
| 154 | SKELETON_DOG              | 152 |
| 155 | LAVA_TURTLE               | 155 |
| 156 | MANTIS                    | 156 |
| 157 | PLANT_CREATURE            | 158 |
| 158 | RADISH_CREATURE           | 160 |
| 159 | RADISH_CREATURE_SPROUT    | 161 |
| 160 | PLANT_CREATURE_SPROUT     | 163 |
| 161 | ONIONLING                 | 164 |
| 162 | DESERT_ONIONLING          | 165 |
| 163 | SEEKER                    | 166 |
| 164 | BABY_ELEPHANT             | 143 |
| 165 | BABY_MAMMOTH              | 106 |
| 166 | PIRATE                    |  11 |
| 167 | PIRATE_F                  |  67 |
| 168 | PIRATE_CAPTAIN            | 109 |
| 169 | FLAMINGO                  |  63 |
| 170 | TOUCAN                    |  41 |
| 171 | SILVER_LION               |  92 |
| 172 | BLUE_TURTLE               |  60 |
| 173 | SNOW_GNOBOLD              |  12 |
| 174 | SAVAGE_DOG                |  68 |
| 175 | SNOW_LION                 | 125 |
| 176 | SNOW_LIONESS              | 145 |
| 177 | SNOW_LEOPARD              | 113 |
| 178 | ALPHA_DOG                 |  16 |
| 179 | FLYING_EYE                |  87 |
| 180 | DEMON_MARAUDER            |  12 |
| 181 | DARK_CULTIST              |  72 |
| 182 | DARK_CULTIST_F            | 131 |
| 183 | CRAWLER                   | 168 |
| 184 | NECROMANCER               | 114 |
| 185 | TREANT                    |  24 |
| 186 | WRAITH                    |  94 |
| 187 | MANA_DEER                 |  10 |
| 188 | CHILING                   |  66 |
| 189 | CHILING_SPROUT            | 170 |
| 190 | HABANERO                  | 171 |
| 191 | BLOOMLING                 | 167 |
| 192 | CATERPILLAR               |  54 |
| 193 | EARTH_CATERPILLAR         |  17 |
| 194 | SNAIL                     |  93 |
| 195 | DARK_JESTER               |  13 |
| 196 | MEAN_MUSHROOM             |  84 |
| 197 | MONSTROSITY               | 138 |
| 198 | DEMON_PORTAL              | 167 |
| 199 | ANGEL                     |  46 |
| 200 | FOREST_SPIRIT             |  18 |

## Shared Handler Groups

Species that share the same handler case use identical rendering parameters:

### 5 Species Share Handler (Case 60)
- ORC (14)
- WATER_BUBBLE (36)
- OWL (95)
- SNOW_GOLEM (109)
- BLUE_TURTLE (172)

### 4 Species Share Handler (Case 16)
- TURTLE (46)
- COW (101)
- MOOSE (138)
- ALPHA_DOG (178)

### 3 Species Share Handler (Case 43)
- YELLOW_SLIME (20)
- HEDGEHOG (21)
- HORNET (22)

### 3 Species Share Handler (Case 145)
- ROCKLING (61)
- OSTRICH (143)
- SNOW_LIONESS (176)

### 2 Species Share Handler Groups

| Case | Species |
|------|---------|
| 134 | GOBLIN_F, ORC_F |
| 162 | LIZARDMAN, ZOMBIE |
| 153 | LIZARDMAN_F, GREEN_SLIME |
| 48 | UNDEAD, BLUE_SLIME |
| 42 | GOLD_DEPOSIT, GOLEM |
| 24 | INSECT_GUARD, TREANT |
| 70 | DUMMY, SORCERER |
| 10 | SKELETON_HORSE, MANA_DEER |
| 12 | SNOW_GNOBOLD, DEMON_MARAUDER |
| 41 | COTTON_PLANT, TOUCAN |
| 167 | BLOOMLING, DEMON_PORTAL |

## Variant Sub-dispatch System

The variant byte (0-9) determines sub-type variations within each species.

### Variant Table (RVA 0x4ED138, 10 entries)

| Variant | Description | Used By |
|---------|-------------|---------|
| 0 | Base variant | All species |
| 1 | Color variant A | Most creatures |
| 2 | Color variant B | Most creatures |
| 3 | Size variant | Some creatures |
| 4 | Texture variant | Humanoids |
| 5 | Equipment variant | Armed NPCs |
| 6 | Hair variant | Humanoids |
| 7 | Pattern variant | Animals |
| 8 | Age variant | Some animals |
| 9 | Elite variant | Bosses |

### Variant Dispatch Code Pattern

```asm
; After species parameters are set
movzx eax, byte ptr [rcx+0x08]  ; Load variant byte
cmp eax, 9                       ; Check bounds
ja variant_default
movsxd rax, [variant_table + rax*4]
add rax, variant_table
jmp rax
```

## Handler Parameter Structure

Each handler case sets specific parameters for creature rendering:

### Record Layout (creature generation context)

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| +0x04 | 4 | species_id | Species type (uint32) |
| +0x08 | 1 | variant | Variant byte (0-9) |
| +0x34 | 192 | color_slots | 6 color slots, 32 bytes each |
| +0xC0 | 52 | weights | Weight values for blending |
| +0x60 | 4 | scale_x | X scale factor (float) |
| +0x64 | 4 | scale_y | Y scale factor (float) |
| +0x68 | 4 | height | Height offset (float) |

### Color Slot Structure (32 bytes each)

| Offset | Size | Field |
|--------|------|-------|
| +0x00 | 4 | hue (float, 0-360) |
| +0x04 | 4 | saturation (float, 0-1) |
| +0x08 | 4 | value (float, 0-1) |
| +0x0C | 4 | alpha (float, 0-1) |
| +0x10 | 16 | reserved |

## Scale Values by Handler Case

| Case | Species Example | Scale1 | Scale2 | Notes |
|------|-----------------|--------|--------|-------|
| 0 | COBWEB_SCRUB | 1.0 | 2.16 | Default |
| 5 | PIG | 1.0 | 1.2 | Small quadruped |
| 8 | LION | 1.0 | 2.16 | Medium quadruped |
| 9 | SHEEP | 1.0 | 2.16 | Livestock |
| 14 | YETI | 1.0 | 6.0 | Large biped |
| 16 | TURTLE/COW/MOOSE | 1.0 | 2.16 | Shared handler |
| 25 | PANTHER | 1.0 | 2.16 | Feline |
| 33 | OGRE | 1.0 | 4.0 | Large humanoid |
| 55 | WIZARD | 1.0 | 2.16 | Humanoid |
| 60 | ORC/OWL (shared) | 1.0 | 2.16 | Multi-species |
| 71 | CYCLOPS | 1.0 | 5.4 | Giant |
| 86 | CAT | 1.0 | 3.23 | Small feline |
| 105 | WOLF | 1.0 | 2.3 | Canine |
| 172 | TROLL | 1.0 | 6.0 | Giant |

## Painter Function Associations

Each handler configures which painter functions to use:

| Painter Type | Function | Used By |
|--------------|----------|---------|
| body_painter | FUN_180XXXXXX | All species |
| head_painter | FUN_180XXXXXX | Humanoids, some beasts |
| limb_painter | FUN_180XXXXXX | Multi-limbed creatures |
| detail_painter | FUN_180XXXXXX | Species with patterns |
| accessory_painter | FUN_180XXXXXX | Equipped creatures |

## Gaps and Missing Data

### Identified Gaps

1. **Handler cases 201-202**: DEMONIC_IDOL and DARK_TROLL exist in species enum but NOT in creaturegen dispatch (IDs > 200)
2. **Player races (0-3)**: Elf, Human handled separately - not through species dispatch
3. **Variant effects**: Full variant parameter tables not yet extracted
4. **Color presets**: Individual handler color values need extraction

### Species Outside Dispatch Range

| ID | Name | Reason |
|----|------|--------|
| 0 | ELF | Player race |
| 1 | ELF_F | Player race |
| 2 | HUMAN | Player race |
| 3 | HUMAN_F | Player race |
| 201 | DEMONIC_IDOL | ID > 200, not in dispatch |
| 202 | DARK_TROLL | ID > 200, not in dispatch |

### TODO

- [ ] Extract complete color presets for all 175 cases
- [ ] Document painter function associations per handler
- [ ] Map variant byte effects to parameter modifications
- [ ] Cross-reference with model geometry data
- [ ] Extract weight blend values per handler

## Implementation Reference

### C++ API (from species_dispatch.h)

```cpp
namespace creaturegen {
    // Check if species ID is valid for creaturegen
    bool is_valid_species(uint32_t id);
    
    // Get handler case index for species
    int species_to_case(uint32_t species_id);
    
    // Get species display name
    const char* species_name(SpeciesId id);
    
    // Get rendering parameters for species
    const SpeciesParams& get_species_params(uint32_t species_id);
}
```

### Usage Example

```cpp
#include "species_dispatch.h"

void spawn_creature(uint32_t species_id) {
    if (!creaturegen::is_valid_species(species_id)) return;
    
    int case_idx = creaturegen::species_to_case(species_id);
    const auto& params = creaturegen::get_species_params(species_id);
    
    printf("Spawning %s (case %d, scale %.2f)\n",
           creaturegen::species_name(static_cast<creaturegen::SpeciesId>(species_id)),
           case_idx, params.scale);
}
```

## References

- `species_dispatch.cpp` - Generated C++ implementation
- `species_dispatch.h` - Header with enums and declarations
- `paint_params.cpp` - Color parameter system
- `creature_models.json` - Model metadata
- `docs/SPECIES_TABLE.md` - Full species enumeration

---
*Generated from cubeworld-avx2.dll binary analysis*  
*Last updated: 2026-11-28*
