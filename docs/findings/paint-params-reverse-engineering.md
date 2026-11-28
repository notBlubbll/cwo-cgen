# Paint Parameters Reverse Engineering

## Summary

Reversed the creature color/paint parameter pipeline from `cubeworld-avx2.dll` function `FUN_18013A5A0` (17,010 bytes). This function initializes paint parameters for creature coloring based on species type and seed values.

## Key Findings

### 1. PaintParams Structure Layout (~256 bytes)

| Offset | Size | Description |
|--------|------|-------------|
| +0x00  | 4    | Base value (default -6.0f = 0xC0C00000) |
| +0x04  | 20   | Base parameters (zeroed on init) |
| +0x18  | 8    | Palette scale values |
| +0x20  | 20   | Reserved/padding |
| +0x34  | 32   | Color slot 0 (primary body color) |
| +0x54  | 32   | Color slot 1 (secondary body color) |
| +0x74  | 32   | Color slot 2 (pattern/detail color 1) |
| +0x94  | 32   | Color slot 3 (pattern/detail color 2) |
| +0xB4  | 32   | Color slot 4 (accent color 1) |
| +0xD4  | 32   | Color slot 5 (accent color 2) |
| +0xC4  | 4    | Saturation modifier (overlaps slot structure) |
| +0xC8  | 4    | Value modifier |
| +0xCC  | 4    | Blend weight 1 |
| +0xDC  | 4    | Contrast modifier |
| +0xEC  | 4    | Intensity weight |
| +0xF4  | 4    | Final weight (DAT_1804e1290) |

### 2. Hash Function (Murmur variant)

The game uses a consistent hash function throughout:

```c
uint32_t hashSeed(uint32_t seed, uint32_t offset) {
    uint32_t val = seed + offset;
    val = ((val >> 16) ^ val ^ 0x3d) * 9;      // Step 1
    val = ((val >> 4) ^ val) * 0x27d4eb2d;    // Step 2 (magic constant)
    return (val >> 15) ^ val;                  // Step 3
}
```

This is a Murmur hash finalizer variant. The magic constant `0x27d4eb2d` is characteristic of MurmurHash3.

### 3. Color Generation from Seeds

**Body Seed → Primary Colors:**
- Offset `0x929` (2345): Primary hue component
- Offset `0x5831` (22577): Secondary hue component
- Offset `0x18077`: Saturation value (mod 25, add 230)
- Result: Hue typically in [110, 150] range

**Detail Seed → Pattern Colors:**
- Offset `0x120f2c2a`: Detail hue 1
- Offset `0x1eebe6e`: Detail hue 2
- Offset `0x18014`: Base saturation
- Offset `0x82806`: Value/brightness

**Value/Brightness formula:**
```c
float value = ((hash % 999) / 1000.0f) * 0.7f + 0.5f;  // Range [0.5, 1.2]
```

### 4. Species Type Switch (200+ cases)

The function is a massive switch statement on `*(int*)(param_1 + 4)` - the species type. Key ranges:

| Range | Description |
|-------|-------------|
| 0x04-0x07 | Basic creatures (scale 1.5) |
| 0x08-0x0B | Small animals (squirrel, monkey, frog, turtle) |
| 0x0C-0x0F | Snails, special modifiers |
| 0x10 | Slime (custom base value) |
| 0x11-0x14 | Medium creatures (scale 0.8) |
| 0x15 | Skeleton (bone coloring) |
| 0x16 | Zombie (green/gray) |
| 0x17 | Ghost (pale blue, translucent) |
| 0x18 | Spider |
| 0x1D-0x23 | Fish (scale 2.0) |
| 0x24 | Default case |
| 0x25 | Wolf |
| 0x26 | Dragon (special DAT values) |
| 0x28-0x2C | Horse, cow, etc. |
| 0x2D | Pig (scale 1.2) |
| 0x31 | Cat (scale 3.23) |
| 0x32 | Dog (scale 2.3) |
| 0x36-0x37 | Birds |
| 0x38-0x39 | Rabbit (scale 1.1) |
| 0x3D | Bee (scale 3.6) |
| 0x3E-0x40 | Beetles, butterflies, insects |
| 0x4B-0x4E | Crabs |
| 0x50-0x52 | Crocodile, snake, lizard |
| 0x60 | Golem |
| 0x61 | Elemental (scale 5.4) |
| 0x62 | Mushroom |
| 0x70-0x7F | Gnomes and variants |
| 0x80-0x81 | Orcs |
| 0x85 | Troll (scale 6.0) |
| 0x89 | Ogre |
| 0x92 | Dragon alt |
| 0x96 | Giant (scale 6.12) |
| 0x98 | Boss (scale 2.72) |

### 5. Common Float Constants

| Hex Value | Float | Usage |
|-----------|-------|-------|
| 0xC0C00000 | -6.0 | Default base value |
| 0x3F800000 | 1.0 | Weight/scale |
| 0x3F666666 | 0.9 | Weight |
| 0x3F4CCCCD | 0.8 | Weight |
| 0x3F333333 | 0.7 | Weight |
| 0x3F000000 | 0.5 | Weight |
| 0x3FC00000 | 1.5 | Scale factor |
| 0x40000000 | 2.0 | Scale factor |
| 0x400CCCCD | 2.16 | Default species scale |
| 0xC0400000 | -3.0 | Modified base |
| 0xC1080000 | -8.5 | Offset value |
| 0x41200000 | 10.0 | High scale |

### 6. Seed-based Derivation Pattern

Some species (0x7F, 0x80, 0x8C, 0x8E) use the detail seed for runtime derivation:

```c
// Pattern from case 0x8c
uint32_t hash = hashSeed(detailSeed, 0x12daf);
float fVar9 = (float)(hash % 1000) / 1000.0f + 0.45f;
float fVar117 = fVar9 * 0.6f;
// Values stored back to param_1 + 0x60/0x64/0x68
```

### 7. Scale Factor Storage

Scale factors are stored at `param_1 + 0x60` (puVar1) and `param_1 + 0x68` (pfVar2):
- puVar1: X/Y scale (often same value replicated)
- pfVar2: Z scale

Default initialization:
```c
*(float*)(param_1 + 0x60) = DAT_1804e1fd4;  // ~1.0
*(float*)(param_1 + 0x64) = DAT_1804e1fd4;
*(float*)(param_1 + 0x68) = 0x3fe66666;     // ~1.8
```

## Validation Against GalleryStockLooks025.json

The JSON contains real Body/Detail seed → appearance mappings:

```json
"0": {"TypeClass":0,"Body":129413226,"Detail":324437812,"Origin":2900034736}
"1": {"TypeClass":515,"Body":2161553770,"Detail":3574127039,"Origin":3956946527}
```

- `TypeClass` appears to encode species type (0 = default, 515 = 0x203, etc.)
- `Body` seed drives primary colors through hash function
- `Detail` seed drives pattern/secondary colors

The TypeClass values suggest possible bit-packing: 515 = 0x203 could be species 3 with flags 0x200.

## Files Created

- `creaturegen/paint_params.h` - Header with structures and function declarations
- `creaturegen/paint_params.cpp` - Implementation with hash and color generation

## References

- Source: `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\v021\full\export-stage3.c:30837-33500`
- Function: FUN_18013A5A0 at RVA 0x13A5A0 (size 17010 bytes)
- Supporting lambdas: `creaturegen-lambdas.c` FUN_1801437f0, FUN_180143530
- Color caller: FUN_18044AB80, FUN_1803B2860
