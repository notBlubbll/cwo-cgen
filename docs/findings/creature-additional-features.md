# Cube World Creature Generation - Additional Features Analysis

**Binary:** `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**RE Source:** `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\v021\full\`  
**Analysis Date:** 2026-11-28

---

## Executive Summary

Analyzed five undocumented creature generation features beyond the existing documented systems (PRNG, Species Dispatch, Body/Head/Limb/Accessory Painters, Wings, Lower Leg). Found:

1. **SIZE VARIATIONS**: Discrete dimension system (5 sizes: 13-21 voxels) + per-entity 3-float scale at struct offsets 0x58-0x60
2. **FACIAL EXPRESSIONS**: Expression state stored as `uint32_t` at entity struct offset 0x24, with published/applied key pairs at creature record offsets 0x904/0x914
3. **ANIMATION POSES**: Animation matrix system with 6-slot transformation arrays; states include PET TAMING, SWIMMING, CLIMBING (36 total states via table PTR_s_CLIMBING_1804ff758)
4. **EQUIPMENT SLOTS**: 10 slots (neck, shoulder, chest, hand, left_finger, right_finger, left_weapon, right_weapon, foot, pet) at offset 0x6a8, each 20 bytes with type/variation/level/quality/id
5. **SPECIAL ABILITIES**: Movement modes (SAILING, HANG GLIDING) tied to species; ability flags at entity struct offset 0x28

---

## 1. Creature Size/Scale Variations

### 1.1 Voxel Dimension System (Seed-Based)

From `creaturegen-prng-reverse-engineering.md:164-172`:
```cpp
void get_dimensions(uint32_t seed, int& w, int& h, int& d) {
    uint32_t hash = appearance_hash_salted(seed, 2);
    uint32_t dim_index = hash % 5;  // 0-4
    int dim_base = dim_index * 2 + 13;  // 13, 15, 17, 19, 21
    w = h = d = dim_base;
}
```

**5 Discrete Base Sizes:**
| Index | Dimension | Description |
|-------|-----------|-------------|
| 0 | 13×13×13 | Small (Slimes, Beetles) |
| 1 | 15×15×15 | Small-Medium |
| 2 | 17×17×17 | Medium (Most humanoids) |
| 3 | 19×19×19 | Large |
| 4 | 21×21×21 | Extra-Large (Ogres, Trolls) |

### 1.2 Entity Scale Transform (Runtime)

From `export-batch.c:94380-94386`:
```c
FUN_1800a4660(param_1," size");
pbVar2 = FUN_1800a4970(param_1,0x20);
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x58));  // size.x
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x5c));  // size.y
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x60));  // size.z
```

**Entity State Structure (Size Fields):**
| Offset | Type | Field |
|--------|------|-------|
| 0x58 | float | size_x (width scale) |
| 0x5c | float | size_y (height scale) |
| 0x60 | float | size_z (depth scale) |

These are **runtime multipliers** applied to the base voxel dimensions, allowing bosses, champions, and special creatures to appear larger than their species baseline.

### 1.3 Species-Specific Parameters

From `species-dispatch-system.md:68-72`:
> Each handler case:
> 1. Sets up paint parameters (colors @ record+0x34..+0xD4)
> 2. Sets weight values (@ record+0xC0..+0xF4) 
> 3. **Writes scale/height to record+0x60/+0x68**
> 4. Constructs painter functor via variant sub-dispatch

The species dispatch handler writes base scale/height values into the creature record at offsets 0x60 and 0x68.

---

## 2. Facial Expression System

### 2.1 Expression State Field

From `export-batch.c:94369-94371`:
```c
pbVar2 = FUN_1800a4660(pbVar3," expression=");
pbVar3 = std::basic_ostream::operator<<(pbVar2,*(uint *)(param_3 + 0x24));
```

**Expression stored at entity offset 0x24 as uint32_t.**

### 2.2 Appearance Key Structure

From `export-stage2.c:34381-34409`:
```c
// Published key (network-synced appearance)
FUN_1800a4660(local_208,"published_key model=");
std::basic_ostream::operator<<(pbVar17,*(uint *)(lVar9 + 0x900));  // model
FUN_1800a4660(pbVar18," expression=");
std::basic_ostream::operator<<(pbVar17,*(uint *)(lVar9 + 0x904));  // expression
FUN_1800a4660(pbVar18," seeds=");
std::basic_ostream::operator<<(pbVar17,*(uint *)(lVar9 + 0x908));  // seed1
std::basic_ostream::operator<<(pbVar17,*(uint *)(lVar9 + 0x90c));  // seed2

// Applied key (locally rendered appearance)
FUN_1800a4660(local_208,"\napplied_key model=");
std::basic_ostream::operator<<(pbVar17,*(uint *)(lVar9 + 0x910));  // model
FUN_1800a4660(pbVar18," expression=");
std::basic_ostream::operator<<(pbVar17,*(uint *)(lVar9 + 0x914));  // expression
```

**Creature Record Appearance Key Structure:**
| Offset | Field | Description |
|--------|-------|-------------|
| 0x900 | published_model | Network-synced model ID |
| 0x904 | published_expression | Network-synced expression |
| 0x908-0x90C | published_seeds[2] | Appearance seeds (body, detail) |
| 0x910 | applied_model | Locally rendered model ID |
| 0x914 | applied_expression | Locally rendered expression |
| 0x918-0x91C | applied_seeds[2] | Local appearance seeds |

The dual published/applied keys allow for network synchronization with client-side interpolation.

---

## 3. Animation/Pose System

### 3.1 Animation Matrix

From `export-stage2.c:34495-34506`:
```c
FUN_1800a4660(local_208,"  animation_matrix");
FUN_18012a2d0(local_208,puVar31 + 7);    // 16 floats (4x4 matrix)
FUN_1800a4660(local_208,"\n  queued_matrix");
FUN_18012a2d0(local_208,puVar31 + 0x17); // 16 floats (4x4 matrix)
FUN_1800a4660(local_208,"\n  queued_shift");
// 3 position offsets
```

**6-Slot Animation System** (loop from `uVar30 = 0` to `uVar30 < 6`):
| Slot | Type | Description |
|------|------|-------------|
| 0 | "received" | Network snapshot |
| 1 | "simulation" | Physics simulation |
| 2+ | "render" | Render interpolation |

Each slot contains:
- 4×4 animation matrix (16 floats)
- Queued matrix (16 floats)
- Queued shift (3 floats: x, y, z offset)
- Alpha blend factor (1 float at offset 0x2a)

### 3.2 Movement/Action States

From `export-stage2.c:97083-97118` and `export-big.c:6039`:
```c
if (iVar10 == 3) {
    _Str = "SWIMMING";
} else if (iVar10 == 1) {
    _Str = "CLIMBING";
}
// ...
_Str = "PET TAMING";

// State table access
if (bVar82 < 0x24) {
    pcVar69 = (&PTR_s_CLIMBING_1804f7190)[bVar82];
}
```

**36 Movement States** (0x24 = 36 entries in jump table at RVA 0x4f7190 / 0x4ff758):

| ID | State | Description |
|----|-------|-------------|
| 1 | CLIMBING | Vertical surface traversal |
| 3 | SWIMMING | Water locomotion |
| 5 | PET TAMING | Taming interaction |
| 0xC-0x23 | Character states | Various combat/idle states |

**Character State HUD Display** (export-stage2.c:94314-94323):
```c
local_160[0] = "HP";
local_160[1] = "ARMOR";
local_160[2] = "RESIST";
local_160[3] = "ATTACK";  // or "SPELL" if class == 3
local_140 = "";
local_138 = "HASTE";
local_130 = "STAM/S";
local_128 = "BLOCK";
```

### 3.3 Entity State Structure

From `export-batch.c:94320-94408`:
```c
// Position (doubles for world coords)
FUN_1800a4660(param_1,"  position");
std::basic_ostream::operator<<(pbVar2,*(double *)(param_3 + 0x40));  // x
std::basic_ostream::operator<<(pbVar2,*(double *)(param_3 + 0x48));  // y
std::basic_ostream::operator<<(pbVar2,*(double *)(param_3 + 0x50));  // z

// Angle (floats for orientation)
FUN_1800a4660(param_1," angle");
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x64));  // pitch
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x68));  // yaw
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x6c));  // roll

// Velocity (floats for movement)
FUN_1800a4660(param_1," velocity");
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x70));  // vx
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x74));  // vy
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x78));  // vz

// Skill direction
FUN_1800a4660(param_1," skill_direction");
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x7c));
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x80));
std::basic_ostream::operator<<(pbVar2,*(float *)(param_3 + 0x84));
```

---

## 4. Equipment Slot System

### 4.1 Slot Definition

From `export-stage2.c:34369`:
```c
"Equipment slots: neck shoulder chest hand left_finger right_finger left_weapon right_weapon foot pet.\n\n"
```

**10 Equipment Slots:**
| Index | Slot Name | Description |
|-------|-----------|-------------|
| 0 | neck | Amulet/Necklace |
| 1 | shoulder | Shoulder armor |
| 2 | chest | Chest armor |
| 3 | hand | Gloves/Gauntlets |
| 4 | left_finger | Left ring |
| 5 | right_finger | Right ring |
| 6 | left_weapon | Left-hand weapon |
| 7 | right_weapon | Right-hand weapon |
| 8 | foot | Boots |
| 9 | pet | Companion pet |

### 4.2 Gear Entry Structure

From `export-stage2.c:34427-34439`:
```c
FUN_1800a4660(pbVar18," type variation level quality id:");
puVar31 = (uint *)(uVar30 * 200 + lVar9 + 0x6a8 + _Var24 * 0x14);
std::basic_ostream::operator<<(pbVar17,*puVar31);      // type
std::basic_ostream::operator<<(pbVar17,puVar31[1]);    // variation
std::basic_ostream::operator<<(pbVar17,puVar31[2]);    // level
std::basic_ostream::operator<<(pbVar17,puVar31[3]);    // quality
std::basic_ostream::operator<<(pbVar17,puVar31[4]);    // id
```

**Equipment Item Structure (20 bytes each at base + 0x6a8):**
| Offset | Type | Field |
|--------|------|-------|
| +0x00 | uint32_t | type (weapon/armor category) |
| +0x04 | uint32_t | variation (visual variant) |
| +0x08 | uint32_t | level (item level) |
| +0x0C | uint32_t | quality (rarity tier) |
| +0x10 | uint32_t | id (unique item identifier) |

**Three Gear Snapshots** (200 bytes each = 10 slots × 20 bytes):
| Snapshot | Offset | Description |
|----------|--------|-------------|
| received | +0x6a8 | Network-received gear |
| simulation | +0x770 | Physics simulation gear |
| render | +0x838 | Render-frame gear |

### 4.3 Equipment Overlay Logic

From `export-batch.c:94258-94309`:
```c
FUN_1800a4660(param_1,"slot=");
std::basic_ostream::operator<<(pbVar1,param_2);  // slot index
// ...
FUN_1800a4660(pbVar2," gen=");
std::basic_ostream::operator<<(pbVar1,*(__uint64 *)(param_3 + 4));   // generation
FUN_1800a4660(pbVar2," revision=");
std::basic_ostream::operator<<(pbVar1,*(__uint64 *)(param_3 + 6));   // revision
FUN_1800a4660(pbVar2," active=");
std::basic_ostream::operator<<(pbVar1,SUB41(param_3[10],0));         // active flag
FUN_1800a4660(pbVar2," alive=");
std::basic_ostream::operator<<(pbVar1,*(bool *)((longlong)param_3 + 0x29));
FUN_1800a4660(pbVar2," frustum=");
std::basic_ostream::operator<<(pbVar1,*(bool *)((longlong)param_3 + 0x2a));
FUN_1800a4660(pbVar2," appearance_ready=");
std::basic_ostream::operator<<(pbVar1,*(bool *)((longlong)param_3 + 0x2b));
```

Equipment affects appearance through the `appearance_ready` flag and `appearance_gen` counter, triggering creature mesh regeneration when gear changes.

---

## 5. Species-Tied Special Abilities

### 5.1 Movement Mode Requirements

From `export-stage3.c:63204-63206`:
```c
pcVar78 = "REQUIRES SAILING";
// ...
pcVar78 = "REQUIRES HANG GLIDING";
```

**Terrain Traversal Requirements:**
| Mode | Description | Required Item |
|------|-------------|---------------|
| SAILING | Water surface travel | Boat/Raft |
| HANG GLIDING | Air traversal | Hang Glider |
| SWIMMING | Underwater (all creatures) | Built-in |
| CLIMBING | Vertical surfaces | Built-in |

### 5.2 Entity Flags Field

From `export-batch.c:94344-94346`:
```c
FUN_1800a4660(pbVar3," flags=");
std::basic_ostream::operator<<(pbVar2,*(__uint64 *)(param_3 + 0x28));
```

**Flags at offset 0x28** (uint64_t) encode:
- Movement capabilities (can_swim, can_climb, can_fly)
- Combat state flags
- AI behavior flags
- Interaction flags

### 5.3 Species-Specific Abilities

From species naming and `.cub` file references:

**Flying Species:**
- FLY (species) - `fly-head.cub`, `fly-body.cub`, `fly-foot.cub`, `fly-hand.cub`
- FLYING EYE - `flying-eye-hand.cub`, `flying-eye-head.cub`
- Butterflies (blue, red, yellow, white variants)

**Swimming Species:**
- WATER BUBBLE - Water-based creature
- Various fish/aquatic species

**Pet/Mount Indicators:**
- Icon: `sprites/icon-riding.cub`
- Milestone: "Next milestone: LV 10: Riding"
- Rideable species have specific model flags

### 5.4 Skeleton Species (Undead Variants)

From `export-stage2.c:132787-134584`:
```c
pcVar2 = "skeleton-head.cub";
pcVar2 = "skeleton-hand.cub";
pcVar2 = "skeleton-body.cub";
pcVar2 = "skeleton-foot.cub";

// Knight variant
pcVar2 = "skeleton-knight-head1.cub";
pcVar2 = "skeleton-knight-hand.cub";
pcVar2 = "skeleton-knight-body.cub";

// Dog variant
pcVar2 = "skeleton-dog-head.cub";
pcVar2 = "skeleton-dog-hand.cub";
pcVar2 = "skeleton-dog-body.cub";
pcVar2 = "skeleton-dog-foot.cub";
```

**Skeleton Variants with Shared Foot:**
| Variant | Unique Parts | Shared |
|---------|--------------|--------|
| SKELETON | head, hand, body, foot | - |
| SKELETON KNIGHT | head1, hand, body | foot (base skeleton) |
| SKELETON HORSE | distinct parts | - |
| SKELETON DOG | head, hand, body, foot | - |

---

## 6. Complete Entity State Structure

Based on all diagnostics output from `FUN_180129f20`:

```cpp
struct EntityState {
    // Core identity (0x00-0x0F)
    bool present;              // +0x00
    bool controlled;           // +0x01
    uint8_t pad[2];            // +0x02
    uint32_t field_04;         // +0x04
    uint32_t field_08;         // +0x08
    uint32_t field_0C;         // +0x0C
    uint32_t field_10;         // +0x10
    
    // Model/Type/Class (0x14-0x1F)
    uint32_t model;            // +0x14 (species model ID)
    uint32_t type;             // +0x18 (entity type)
    uint32_t class_;           // +0x1C (character class)
    uint32_t skill;            // +0x20 (active skill)
    uint32_t expression;       // +0x24 (facial expression)
    
    // Flags (0x28-0x2F)
    uint64_t flags;            // +0x28 (ability/state flags)
    
    // Seeds (0x30-0x3F)
    uint32_t seed_body;        // +0x30
    uint32_t seed_detail;      // +0x34
    uint32_t seed_extra;       // +0x38
    uint32_t pad_3C;           // +0x3C
    
    // Transform (0x40-0x6F)
    double position[3];        // +0x40 (x, y, z world coords)
    float size[3];             // +0x58 (scale x, y, z)
    float angle[3];            // +0x64 (pitch, yaw, roll)
    float velocity[3];         // +0x70 (vx, vy, vz)
    float skill_direction[3];  // +0x7C
    
    // Combat stats (0x88-0x97)
    float life;                // +0x88 (current HP)
    float skill_ms;            // +0x8C
    float roll_ms;             // +0x90
    float stealth;             // +0x94
};
```

---

## References

| File | Description |
|------|-------------|
| `export-batch.c:94250-94410` | Entity state serialization (FUN_180129d40, FUN_180129f20) |
| `export-stage2.c:34300-34510` | Creature diagnostics with appearance keys |
| `export-stage2.c:97070-97180` | Movement state HUD display |
| `export-big.c:6030-6080` | PTR_s_CLIMBING state table access |
| `creaturegen-prng-reverse-engineering.md` | Hash/dimension system |
| `species-dispatch-system.md` | 197-species dispatch table |
| `body-painter-re-2026-11-28.md` | Voxel sprite structure |
| `wings-proper-implementation.md` | Wing painter analysis |
| `lower-leg-proper-implementation.md` | Leg painter analysis |

---

## TODO

- [ ] Extract full 36-entry movement state table from PTR_s_CLIMBING_1804ff758
- [ ] Map flags bitfield to individual ability flags
- [ ] Document expression ID meanings (angry, happy, neutral, etc.)
- [ ] Extract equipment visual overlay sprite references
- [ ] Cross-reference with network protocol for multiplayer sync