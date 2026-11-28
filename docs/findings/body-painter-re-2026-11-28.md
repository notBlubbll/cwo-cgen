# Body Painter Reverse Engineering - 2026-11-28

## Summary

Reverse engineered the base body voxel painter functions from `cubeworld-avx2.dll` and produced C++ implementations in `creaturegen/painters/body_base.{h,cpp}`.

## Target Functions

| Function | Address | Size | Description |
|----------|---------|------|-------------|
| FUN_18044ab80 | 0x18044ab80 | ~250 lines | Base body voxel rasterizer |
| FUN_180443f90 | 0x180443f90 | ~2588 lines | Complex body painter |
| FUN_180448700 | 0x180448700 | ~29794 bytes | Full body painter entry point |
| FUN_1804828e0 | 0x1804828e0 | - | Shoulder sub-painter |
| FUN_180482ba0 | 0x180482ba0 | - | Torso core sub-painter |

## Painter Signature

From `creaturegen-spawn-api.md`:
```c
void painter(sprite*, part_id, float colors*, float params*)
```

Actual call pattern from lambda (FUN_1801437f0:111):
```c
FUN_18044ab80(param_2, iVar1 + 0x13af, &local_30, &local_24);
```

Where:
- `param_2` = sprite output buffer
- `iVar1 + 0x13af` = seed/part_id (salt 0x13AF for this body part)
- `&local_30` = packed color params (RGB floats via vmovlps)
- `&local_24` = additional brightness/scale params

## Sprite Structure

```
+0x0000: width (int32)     - Typically 11-13 for humanoid body
+0x0004: height (int32)    - Typically 13-17 for body
+0x0008: depth (int32)
+0x000C: z_dim (int32)
+0x0010: voxels[131072*3]  - 3 bytes per voxel (RGB), 393KB max
+0x60010: reserved/gap
+0x18004: coverage_bitmap  - 16KB (2048 uint64_t), bit clear = voxel set
```

## Dimension Calculation

From seed hash sequence:
```c
uint32_t h0 = seed_hash(seed);     // ((seed ^ (seed >> 16) ^ 0x3D) * 9; >>4^; *0x27D4EB2D; >>15^)
uint32_t h1 = seed_hash(seed + 1);
uint32_t h2 = seed_hash(seed + 2);

// Width: (h0 * 2) & 2 gives 0 or 2, plus 10 -> range [10, 12]
width_var = (h0 * 2) & 2;
width = width_var + 10;

// Height: 11 + (h2 & 1) -> range [11, 12]
height = 11 + (h2 & 1);
```

## Hash Constants

From decompilation:
```c
HASH_MULT_Y = 0x26254A26  // Y-coordinate hash multiplier
HASH_MULT_X = 0x165667B1  // X-coordinate hash multiplier  
HASH_MULT_Z = 0x27D4EB2F  // Z-coordinate hash multiplier
HASH_VOXEL  = 0x4BF19F61  // Per-voxel noise hash
HASH_SEED   = 0x27D4EB2D  // Seed hash multiplier
```

## Color/Noise Constants

```c
DAT_1804fb6e8 = 255.0f    // Color scale (byte conversion)
DAT_1804fb6e0 = 0.001f    // Noise scale
DAT_1804fe518 = 0.1f      // Noise multiplier
DAT_180502304 = 1.0f      // Noise base
DAT_1804fe514 = 0.8f      // Color saturation
```

## Voxel Writing Pattern

From decompilation:
```c
// Write voxel at index with 3-byte RGB
uint8_t* p = sprite->voxels + index * 3;
p[0] = r;  // Red
p[1] = g;  // Green  
p[2] = b;  // Blue

// Update coverage bitmap (clear bit = voxel set)
if (index < 0x20000) {
    uint8_t bit = index & 0x3F;
    bitmap[index >> 6] &= ~(1ULL << bit);
} else {
    FUN_18013ae60();  // Overflow handler (crash)
}
```

## Body Structure Components

From FUN_180448700 decompilation analysis:

1. **Core torso**: Central column, painted first with base color
2. **Shoulders**: Upper body wider region (FUN_1804828e0)
3. **Torso core**: Mid-body main mass (FUN_180482ba0)
4. **Carved regions**: Arm/leg socket hollows (zeros written)
5. **Detail features**: Eyes, markings based on hash

## Gradient Blending

When `blend_start != blend_end`:
```c
float t = (pos - blend_start) / (blend_end - blend_start);
r = start_r + (end_r - start_r) * t;
g = start_g + (end_g - start_g) * t;
b = start_b + (end_b - start_b) * t;
```

## Noise Application

When `noise_mode == 1`:
```c
uint32_t hash = coord_hash(y, x) + z * HASH_MULT_Z;
uint32_t h = (hash ^ (hash >> 13)) * 0x4BF19F61;
h ^= (h >> 16);
float noise = 1.0f + (h % 999) * 0.001f * 0.1f;
// Range: [1.0, 1.0999] brightness variation
```

## Files Produced

| File | Description |
|------|-------------|
| `creaturegen/painters/body_base.h` | Header with structures, constants, declarations |
| `creaturegen/painters/body_base.cpp` | Implementation of painter functions |

## Key Structures

```cpp
struct VoxelSprite {
    int32_t width, height, depth, z_dim;
    uint8_t voxels[131072 * 3];
    uint8_t reserved[0x4380];
    uint64_t coverage_bitmap[2048];
};

struct ColorParams {
    float r, g, b;
};

struct ColorBlendState {
    float start_r, start_g, start_b;
    float end_r, end_g, end_b;
    int32_t blend_start, blend_end;
    int32_t noise_mode;
};
```

## References

- Ghidra headless decompilation output (body-painters project)
- `CWO/.opencode-findings/creaturegen-spawn-api.md` - Painter documentation
- `CWO/re/cur/creaturegen-lambdas.c` - Lambda call patterns (line 111)
- `CWO/re/cur/creaturegen-callers.c` - Caller decompilations

## Notes

1. The decompilation shows heavy use of AVX2 intrinsics (vpsrld, vpslld, vpmulld, etc.) for SIMD hash computation in the original
2. The bitmap manipulation uses a specific pattern: `(-2L << bit | 0xFFFFFFFFFFFFFFFE >> (64-bit))`
3. Function FUN_18013ae60 is called on voxel index overflow - likely assert/crash handler
4. The 0x4380 size for memset corresponds to the voxel data initialization region
5. Final call FUN_1803a62b0 appears to be sprite validation/finalization
