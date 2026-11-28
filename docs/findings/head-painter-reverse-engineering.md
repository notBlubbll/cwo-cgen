# Head and Face Painter Reverse Engineering

## Summary

Reverse-engineered the head and face voxel painter functions from `cubeworld-avx2.dll` and produced C++ implementations in `creaturegen/painters/head.h` and `head.cpp`.

## Functions Analyzed

| Function Address | Size | Purpose | Implementation |
|-----------------|------|---------|----------------|
| FUN_18042ac30 | 23491 bytes | Head structure (main shape) | `HeadStructurePainter::paint()` |
| FUN_1804309d0 | 7601 bytes | Face features | `FaceFeaturesPainter::paint()` |
| FUN_1804327f0 | 29794 bytes | Eyes/mouth | `EyesMouthPainter::paint()` |
| FUN_180421c20 | 3687 bytes | Ears/horns | `EarsHornsPainter::paint()` |
| FUN_180439ef0 | 3661 bytes | Hair/mane | `HairPainter::paint()` |
| FUN_18043ad80 | 3489 bytes | Snout/beak | `SnoutPainter::paint()` |

## Key Findings

### 1. Hash Function Pattern (drawHash)

All creature generation uses a consistent hash function:
```cpp
uint32_t drawHash(uint32_t seed) {
    auto h = ((seed >> 16) ^ seed ^ 0x3du) * 9u;
    h = ((h >> 4) ^ h) * 0x27d4eb2du;
    return (h >> 15) ^ h;
}
```

This is called with seed offsets to generate multiple independent values:
- `lane(seed, 0)` = `drawHash(seed)`
- `lane(seed, 1)` = `drawHash(seed + 1)`
- etc.

### 2. Voxel Grid Format

Grid header structure (16 bytes):
```cpp
struct VoxelGridHeader {
    uint32_t unused;      // offset 0x00
    uint32_t width;       // offset 0x04
    uint32_t depth;       // offset 0x08
    uint32_t height;      // offset 0x0C
    // RGB cells follow at offset 0x10
    // Bitmap mask at offset 0xC002 * 8 (0x60010)
};
```

Cells are stored X-major: `index = x + width * (y + depth * z)`

Mask uses inverted logic: **cleared bits = occupied voxels**

### 3. Brightness Variation Pattern

For noisy surfaces (skin with texture):
```cpp
float brightnessVar(uint32_t hash) {
    uint32_t h = ((hash >> 0xd) ^ hash) * 0x4bf19f61u;
    h = (h >> 0x10) ^ h;
    return 0.9f + (h % 999) * 0.001f * 0.14285f + 0.08f;
}
```

Noise seed increments per voxel:
- Primary increment: `0x165667b1`
- Secondary increment: `0x26254a26`
- Tertiary increment: `0x27d4eb2f`

### 4. Helper Functions Used

| Function | Purpose |
|----------|---------|
| FUN_18046c9d0 | Paint filled box |
| FUN_18046cc90 | Paint beveled box |
| FUN_18046c690 | Generic shape painter |
| FUN_18046de90 | Gradient point calculator |
| FUN_18046d030 | Rounded/ellipsoid painter |
| FUN_180392c80 | X-axis mirror |
| FUN_1803908d0 | Finalize grid |

### 5. Species-Specific Variants

Identified from lambda dispatch in `creaturegen-lambdas.c`:

| Race IDs | Species | Head Features |
|----------|---------|---------------|
| 0-1 | Elf | Long pointed ears |
| 2-3 | Human | Standard ears, possible beard |
| 4-5 | Dwarf | Standard ears, always beard |
| 6-7 | Goblin | Small horns |
| 8-9 | Lizardman | Snout, scales |
| 10-11 | Undead | Snout, pale skin |
| 12-13 | Frogman | Snout, wide mouth |
| 14-15 | Orc | Snout, tusks, large ears |

### 6. Seed Offsets

Specific offsets found in lambda callers:
- Body seed: base for skin color
- Detail seed: eye color, expression
- Body + 0x3d7: Face features
- Body + 0xea: Hair style/color
- Body + 0xc823: Snout configuration
- Body + 0x26d2: Secondary snout variant

### 7. Color Generation

Skin color by race family:
```
Elf/Human/Dwarf: R=200-250, G=150-200, B=150-180
Goblin/Orc:      R=10-210,  G=255,     B=10-210  (green)
Lizard/Frog:     R=100-250, G=150-250, B=0-250
Undead:          R=220-250, G=220-250, B=220-250 (pale)
```

Intensity multiplier: `0.5 + (seed % 999) / 1000 * 0.7`

### 8. Constants Extracted

| Address | Value | Purpose |
|---------|-------|---------|
| DAT_1804e16e8 | ~0.5 | Color scale factor |
| DAT_1804e44f8 | ~0.14285 | Noise range |
| DAT_1804e81a4 | ~0.9 | Base brightness |
| DAT_1804e16e0 | ~0.001 | Noise amplitude |
| DAT_1804e45bc | ~16.0 | Hair distance threshold |

## Files Created

- `creaturegen/painters/head.h` - Header with class declarations
- `creaturegen/painters/head.cpp` - Implementation

## Cross-References

The existing `Infinite-Cubes/cubeworld3/src/game/OmegaCharacterHead.cpp` uses a bytecode interpreter approach with `OmegaHeadProgram.inc`. The new implementation provides direct C++ generation for better integration and modification.

## Limitations

1. Expression variants (beyond 0-3) not fully mapped
2. Some species-specific horn/antenna geometry simplified  
3. Dynamic animation states not implemented
4. Hair physics simulation not included

## Related Files

- `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\v021\full\export-stage3.c:149168` - FUN_18042ac30
- `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\v021\full\export-stage2.c:140040` - FUN_1804309d0
- `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\v021\full\export-stage3.c:151598` - FUN_1804327f0
- `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\v021\full\export-batch.c:329322` - FUN_180421c20
- `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\v021\full\export-batch.c:330384` - FUN_180439ef0
- `C:\Users\User\Desktop\EXPERIMENTS\CWO\re\v021\full\export-batch.c:330826` - FUN_18043ad80
