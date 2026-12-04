# Hash Constants Reference

All hash constants discovered in Cube World's creature generation system.

## Primary Hash Function

The core hash is a custom integer mix. It reuses constants from **xxHash32** (it was previously described here as a "MurmurHash3-style finalizer", which is inaccurate — MurmurHash3's finalizer constants are `0xff51afd7` and `0xc4ceb9fe1`, neither of which appears in the game's hash):

```cpp
inline uint32_t appearance_hash(uint32_t x) {
    x = ((x >> 16) ^ x ^ 0x3d) * 9;      // Step 1: XOR-shift-multiply
    x = ((x >> 4) ^ x) * 0x27d4eb2d;     // Step 2: Finalizer multiply
    x = (x >> 15) ^ x;                    // Step 3: Final XOR-shift
    return x;
}
```

## Core Constants

| Constant | Hex | Decimal | Purpose |
|----------|-----|---------|---------|
| XOR_CONST | `0x3D` | 61 | First mix XOR constant |
| MUL_FIRST | `0x09` | 9 | First mix multiply |
| MUL_SECOND | `0x27D4EB2D` | 666906413 | Second mix multiply (`0x27D4EB2F`, xxHash32 `PRIME32_4`, minus 2) |

## Position Hash Constants

Used for world-position-based generation:

| Constant | Hex | Purpose |
|----------|-----|---------|
| X_MULT | `0x165667B1` | X-coordinate multiplier (xxHash32 `PRIME32_5`) |
| Y_MULT | `0x26254A26` | Y-coordinate multiplier |
| Z_MULT | `0x27D4EB2F` | Z-coordinate multiplier (xxHash32 `PRIME32_4`) |
| SECONDARY | `0x4BF19F61` | Secondary mixer |

```cpp
inline uint32_t position_hash(uint32_t x, uint32_t y) {
    uint32_t h = (y >> 6) * 0x27d4eb2f + (x >> 6) * 0x165667b1;
    h = ((h >> 13) ^ h) * 0x4bf19f61;
    return h;
}
```

## Per-Voxel Noise Constants

| Constant | Hex | Purpose |
|----------|-----|---------|
| NOISE_INCREMENT_1 | `0x165667B1` | Primary voxel noise increment |
| NOISE_INCREMENT_2 | `0x26254A26` | Secondary noise increment |
| NOISE_INCREMENT_3 | `0x27D4EB2F` | Tertiary noise increment |
| NOISE_MIXER | `0x4BF19F61` | Noise mixing constant |

## Part Salt Constants

Salts added to base seed before hashing to generate per-part variations:

### Sequential Salts (0-11)

| Salt | Purpose | Usage |
|------|---------|-------|
| 0 | Base variation | Dimension type |
| 1 | Secondary variation | Alternate dimension |
| 2 | **Very common** | Dimensions, main color |
| 3 | Colors, features | Saturation component |
| 4 | Colors | Hue component |
| 5 | Colors | Lightness A |
| 6 | Size | Lightness B, scale |
| 7-10 | Noise seeds | 4 octaves of procedural noise |
| 11 | Ring count | `(hash & 3) + 3` → [3, 6] |

### Magic Salts (larger values)

| Salt | Hex | Purpose |
|------|-----|---------|
| 21 | `0x15` | Extended part |
| 223 | `0xDF` | Feature toggle A |
| 234 | `0xEA` | **Hair/sprite selection** |
| 346 | `0x15A` | Ring generation base |
| 708 | `0x2C4` | Feature toggle B |
| 983 | `0x3D7` | **Face features** |
| 5039 | `0x13AF` | Variant selection B |
| 8371 | `0x20B3` | Feature toggle C |
| 9832 | `0x2668` | Variant selection C |
| 9938 | `0x26D2` | Decoration selection |
| 51235 | `0xC823` | **Snout configuration** |
| 98324 | `0x18014` | Voxel color A |
| 534534 | `0x82806` | Voxel color B |

## Float Constants (from DAT_ symbols)

| Address | Value | Purpose |
|---------|-------|---------|
| `DAT_1804E16E8` | 255.0 | Color byte scale |
| `DAT_1804E16E0` | 0.001 | Inverse noise scale (1/999) |
| `DAT_1804E81A4` | 0.9 | Brightness base |
| `DAT_1804E44F8` | 0.14285 | Noise range (~1/7) |
| `DAT_1804E45BC` | 16.0 | Hair distance threshold² |
| `DAT_1804E1FD8` | 6.283185 | 2π (Two PI) |
| `DAT_1804E1290` | 0.5 | Half constant |

## Brightness Variation Formula

```cpp
float brightnessVar(uint32_t hash) {
    uint32_t h = ((hash >> 0xd) ^ hash) * 0x4bf19f61;
    h = (h >> 0x10) ^ h;
    return 0.9f + (h % 999) * 0.001f * 0.14285f + 0.08f;
}
// Result range: approximately [0.98, 1.12]
```

## Dimension Formulas

### Body Dimensions
```cpp
uint32_t h = appearance_hash(seed + 2);
int dim_index = h % 5;        // 0-4
int dim_base = dim_index * 2 + 13;  // 13, 15, 17, 19, 21
```

### Head Dimensions
```cpp
int sizeVarX = (h0 * 2) & 2;   // 0 or 2
int sizeVarY = h1 & 1;          // 0 or 1
int width = 12 + sizeVarX;      // 12-14
int depth = 11 + sizeVarY;      // 11-12
```

## Color Generation Formulas

### Primary Colors (from Body seed)
```cpp
hue      = (hash_salted(seed, 4) % 0x50);        // [0, 80)
sat      = (hash_salted(seed, 3) % 0x46) + 90;   // [90, 160)
light_a  = (hash_salted(seed, 5) % 100) + 80;    // [80, 180)
light_b  = (hash_salted(seed, 6) % 0x32) + 200;  // [200, 250)
```

### Detail Colors (from Detail seed)
```cpp
detail_hue_1 = hash_salted(seed, 0x120f2c2a);
detail_hue_2 = hash_salted(seed, 0x1eebe6e);
base_sat     = hash_salted(seed, 0x18014);
brightness   = hash_salted(seed, 0x82806);
```

## Test Vectors (Verified)

```cpp
appearance_hash(0)          = 0xC0A9496A
appearance_hash(1)          = 0x27922C9D
appearance_hash(0x12345678) = 0x45ADCDD4
appearance_hash(0x3D)       = 0x00000000  // XOR constant → 0 input!

position_hash(0, 0)   = 0x00000000
position_hash(64, 64) = 0xA9F28F7A
```

## Lambda Call Sites Summary

72+ lambda functions use the hash pattern. Key examples:

| Lambda | Address | Salt | Modulo | Purpose |
|--------|---------|------|--------|---------|
| [00] | 0x18013F350 | +2 | % 5 | Dimension index |
| [05] | 0x18013F990 | +1, +0 | dual | Two-stage variation |
| [39-44] | 0x180142790+ | +2 | % 50 | Rotation/offset |
| [56-57] | 0x180143AB0+ | +0x18014, +0x82806 | - | Voxel colors |
| [58, 60] | 0x180143E70+ | +2 | % 10 | Scale factor |

---

*Extracted from cubeworld-avx2.dll region 0x13A5A0..0x144D93*
