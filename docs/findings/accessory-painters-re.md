# Accessory & Detail Painter Reverse Engineering

## Summary

Reverse engineered 11 painter functions from `cubeworld-avx2.dll` to produce C++ implementations for creature accessory generation.

## Functions Analyzed

| Function | Size | Purpose | Seed Source |
|----------|------|---------|-------------|
| FUN_180416850 | 45,269 bytes | Wings/fins painter | Detail seed |
| FUN_180422b70 | 28,902 bytes | Spikes/spines painter | Body seed + 0xEA |
| FUN_180429e80 | 3,489 bytes | Shell/armor painter | Body seed + 0xC823 |
| FUN_180422ab0 | 189 bytes | Pattern/markings painter | Body seed |
| FUN_18044a230 | 2,358 bytes | Tail painter | Body seed + 0xEA |
| FUN_18043dfe0 | 816 bytes | Body scales detail | Body seed |
| FUN_18043f4a0 | 4,400 bytes | Spots/stripes detail | Body seed + 0x26D2/0x2BE3 |
| FUN_18043de10 | 461 bytes | Gradient overlay detail | Body seed + 0x5BCA |
| FUN_180440600 | 3,345 bytes | Pattern painter 1 | Body seed |
| FUN_18043c7c0 | 5,648 bytes | Circular pattern painter | Body seed |

## Core Helper Functions

All painters use these shared voxel painting utilities:

| Helper | Line (export-batch.c) | Purpose |
|--------|----------------------|---------|
| FUN_18046c690 | 338166 | Paint hollow box (wireframe) |
| FUN_18046c9d0 | 338266 | Paint solid ellipsoid |
| FUN_18046cc90 | 338347 | Paint hollow box variant |
| FUN_18046d030 | 338449 | Paint scaled ellipsoid |
| FUN_18046de90 | - | Calculate color gradient |
| FUN_1803908d0 | - | Finalize sprite |

## VoxelSprite Structure

Determined from decompilation at `export-stage3.c:141393`:

```cpp
struct VoxelSprite {
    uint64_t type_magic;      // 0x00: type identifier
    int width;                // 0x04: X dimension  
    int height;               // 0x08: Y dimension
    int depth;                // 0x0C: Z dimension
    char voxels[0x60000];     // 0x10: RGB data (131072 voxels * 3 bytes)
    uint64_t presence[2048];  // 0x60010: presence bitmap
};
```

Presence bitmap uses inverted logic: **bit clear = voxel present**.

## Seed Hash Function

Standard hash used throughout creature generation:

```cpp
uint32_t seedHash(uint32_t seed) {
    uint32_t h = ((seed >> 16) ^ seed ^ 0x3D) * 9;
    h = ((h >> 4) ^ h) * 0x27D4EB2D;
    return (h >> 15) ^ h;
}
```

Pattern observed at `export-stage3.c:141555`:
```
uVar17 = (param_2 >> 0x10 ^ param_2 ^ 0x3d) * 9;
uVar17 = (uVar17 >> 4 ^ uVar17) * 0x27d4eb2d;
fVar87 = (float)((uVar17 >> 0xf ^ uVar17) % 0x32 + 0x50);
```

## Key Constants (DAT_1804e*)

| Symbol | Value | Usage |
|--------|-------|-------|
| DAT_1804e16e8 | 1.0f | Scale factor |
| DAT_1804e16e0 | 0.001f | Inverse scale (1/999) |
| DAT_1804e81a4 | 0.6f | Brightness base |
| DAT_1804e44f8 | 0.004f | Brightness variation |
| DAT_1804e45ac | 0.1f | Color offset |
| DAT_1804e1fd8 | 2π | Two pi |
| DAT_1804e1290 | 0.5f | Half |

## Species-Specific Accessory Selection

From `creaturegen-lambdas.c:1990-2069`, the lambda captures select accessories:

```
Species Type    Variant    Accessories
--------------------------------------
0-3 (Quad A-D)  0,1       Tail only
0-3             2,3       Tail + Patterns
4-5 (Medium)    6         Tail + Patterns + Shell
6-7 (Flying)    0-3       Wings + Tail + Patterns
8-9 (Aquatic)   all       Fins + Tail + Patterns
```

## Wing Painter Detail (FUN_180416850)

**Input**: Detail seed, RGB color

**Key operations**:
1. `memset` voxel buffer at offset 0x10 (size 0x4380 = 17,280 bytes)
2. `memset` presence bitmap at offset 0x60010 (size 0x4000 = 16,384 bytes)
3. Compute wingspan: `(seedHash(seed) % 50) + 80` → 80-130 range
4. Call `FUN_18046c690` to paint wing box structures
5. Apply per-voxel brightness variation using nested hash

**Bilateral symmetry**: Wings are painted once then mirrored internally.

## Spike Painter Detail (FUN_180422b70)

**Input**: Body seed + 0xEA, RGB color

**Two variants** based on `local_1b4 - local_1c4 == 0`:
1. **Variant 0**: Standard spike rows along spine depths [-9 to -3]
2. **Variant 1**: Per-spike brightness variation using `seedHashN()`

**Grid dimensions**: 14×7×6 (from `FUN_18046cc90` call at line 146311)

## Tail Painter Detail (FUN_18044a230)

**Input**: Body seed + 0xEA, RGB color

**Key dimensions**:
- Length: `(seedHash(seed) % 3) + 10` → 10-12 voxels
- Width/Height: 11×11

**Gradient**: Tip is 15% darker (DAT_1804e4f58 = 0.15)

**Optional tuft**: `seedHash(seed + 1) & 1` determines presence

## Output Files

Created:
- `C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\creaturegen\painters\accessories.h`
- `C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\creaturegen\painters\accessories.cpp`

## Citation References

| Finding | Source |
|---------|--------|
| Wing painter signature | `export-stage3.c:141398` |
| Spike painter variant logic | `export-stage3.c:146329` |
| Shell painter offsets | `export-batch.c:329809` |
| Tail length formula | `export-batch.c:332546` |
| Seed hash pattern | `export-stage3.c:141555-141557` |
| Box painter logic | `export-batch.c:338197-338262` |
| Species lambda selection | `creaturegen-lambdas.c:1990-2069` |
