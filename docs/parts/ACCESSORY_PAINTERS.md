# Accessory Painter Functions - Verified Against Binary

**Binary**: `cubeworld-avx2.dll` (SHA256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17`; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)
**Build note (2026-12-03):** the function addresses in this document (`0x180416850`, `0x18046c690`, `0x180422b70`, …) are from the **0.2.1** build (`re\v021\cubeworld-avx2.dll`, SHA256 `bc312b1943554c991ac81ae1f4b54b15a734c7ca5295562e2046fddc07b5a3d4`): 19 of the 20 addresses cited are function starts there and 1 is in 0.2.5. They do not locate the same painters in 0.2.5. The hash above is the 0.2.5 binary, which is this repository's target.
**Decompilation**: Ghidra 12.2 headless with DecompTargets.java
**Date**: 2026-11-28

## Table of Contents

1. [Hash Function (Wollay Hash)](#hash-function-wollay-hash)
2. [Function Overview](#function-overview)
3. [Detailed Function Analysis](#detailed-function-analysis)
4. [Data Section Constants](#data-section-constants)
5. [Species → Accessory Mapping](#species--accessory-mapping)
6. [Seed Usage Patterns](#seed-usage-patterns)
7. [Implementation Gaps](#implementation-gaps)

---

## Hash Function (Wollay Hash)

All accessory painters use the same hash function for seed derivation:

```cpp
// From decompilation - seen in EVERY accessory function
uint32_t wollayHash(uint32_t seed) {
    uint32_t h = ((seed >> 16) ^ seed ^ 0x3D) * 9;
    h = ((h >> 4) ^ h) * 0x27D4EB2D;
    return (h >> 15) ^ h;
}

// Sequential seed derivation (param_2 + N for each variation)
uint32_t hashN(uint32_t baseSeed, int offset) {
    return wollayHash(baseSeed + offset);
}
```

**Constants verified from binary**:
- Initial XOR: `0x3D`
- First multiply: `9` (0x9)
- Second multiply: `0x27D4EB2D`
- Final shift: 15 bits

---

## Function Overview

| Address | Function | Size | Seed Type | Description |
|---------|----------|------|-----------|-------------|
| `180416850` | Wings/Fins | 45,269 B | Body seed | Massive function with bone structure |
| `180422b70` | Spikes/Spines | 28,902 B | uint64 | Spine rows along back |
| `180429e80` | Shell/Armor | 3,489 B | Body seed | 7x7x7 dome with layers |
| `180422ab0` | Markings | 189 B | None | Simple 8x8x8 ellipsoid |
| `18044a230` | Tail | 2,358 B | Body seed | 11x11xN tapered tail |
| `18043dfe0` | Body Scales | 816 B | **rand()** + Body | Uses C runtime rand()! |
| `18043f4a0` | Spots/Stripes | 4,400 B | Body seed | Pattern variations |
| `18043de10` | Gradient Overlay | 461 B | Body seed | Scaled ellipsoid overlay |
| `180440600` | Pattern Painter 1 | 3,345 B | Body seed | Fixed dimension patterns |
| `18043c7c0` | Circular Pattern | 5,648 B | int (signed) | Ring-based patterns |
| `18044b4f0` | Claws/Talons | 612 B | None | Simple claw shape |
| `18044cca0` | Misc Accessories | 8,155 B | Body seed | Face/head features |
| `18044b760` | Accessories 2 | 1,167 B | uint64 | Additional decorations |

---

## Detailed Function Analysis

### FUN_180416850 - Wings/Fins Painter (45,269 bytes)

**Signature**: `void FUN_180416850(VoxelSprite* sprite, uint32_t seed, float* color)`

**Magic Value**: `_DAT_180513ab0` = `0x0000001000000010` (16x16 base dims)

**Algorithm**:
1. Initialize sprite with magic `0x0000001000000010`
2. Allocate `0x4380` bytes for voxel data, `0x4000` for presence bitmap
3. Compute wingspan from seed: `(hash(seed) % 50) + 80` → 80-130 range
4. Create gradient colors between base and tip
5. Paint bone structure using multiple `FUN_18046c690` calls:
   - Base attachment at (5, 4, 0x0E) → 8x7x1
   - Mid-wing sections
   - Tip structure
6. Apply per-voxel brightness variation using position-based hashing:
   ```cpp
   uint32_t voxelHash = (position * 0x165667B1 + 0xF852E91B);
   voxelHash = ((voxelHash >> 13) ^ voxelHash) * 0x4BF19F61;
   float brightness = 0.6f + (voxelHash % 999) * 0.001f * 0.004f;
   ```

**Key DAT Constants**:
- `DAT_1804e81a4` = 0.6 (brightness base)
- `DAT_1804e44f8` = 0.004 (brightness variation)
- `DAT_1804e16e0` = 0.001 (inverse scale)
- `DAT_180513ad0` = dimension multiplier vector

**CRITICAL GAP**: Our implementation is too simplified. The binary has ~45KB of wing bone logic including:
- Multiple bone segments with different orientations
- Position-dependent brightness variation
- Z-gradient coloring for wing membranes

---

### FUN_180422b70 - Spikes/Spines Painter (28,902 bytes)

**Signature**: `void FUN_180422b70(VoxelSprite* sprite, uint64_t seed, float* color)`

**Magic Value**: `_DAT_180513b10` = `0x0000000E00000007` (14x7 base, variable depth)

**Algorithm**:
1. Initialize with spike magic
2. Use uint64 seed (note: different from most painters!)
3. Base call: `FUN_18046cc90(sprite, colors, 1, 2, 0xC, 0xE, 7, 6)` → hollow box variant
4. Create individual spike voxels along grid:
   - Rows from 3 to 13
   - Columns from 2 to 8
   - Per-spike brightness hash
5. Two variants: flat color vs brightness-varied

**Key Pattern**:
```cpp
// Per-spike brightness calculation
uint32_t spikeHash = hashN(seed, row * 1000 + col);
spikeHash = ((spikeHash >> 13) ^ spikeHash) * 0x4BF19F61;
float brightness = 0.6f + (spikeHash % 999) * 0.001f * 0.004f;
```

---

### FUN_180429e80 - Shell/Armor Painter (3,489 bytes)

**Signature**: `void FUN_180429e80(VoxelSprite* sprite, uint32_t seed, float* color)`

**Magic Value**: `_DAT_180513b20` = `0x0000000D00000007` (13x7)

**Algorithm**:
1. Create fixed-size 7x7x7 shell
2. Base color: `color * DAT_1804e16e8` (1.0 scale)
3. Edge color: `color * DAT_1804e44f4 * DAT_1804e16e8` (0.75 darkened)
4. Direct voxel writes in layered pattern:
   - Write at offsets: 0x22, 0x8B, 0xF4, 0x15D, 0x1C6, 0x22F...
   - Multiple layers with alternating colors

**Key Constants**:
- `DAT_1804e16e8` = 1.0 (scale factor)
- `DAT_1804e44f4` = 0.75 (edge darkening)

**NO SEED USAGE**: The seed parameter is not used! Shell shape is fixed.

---

### FUN_180422ab0 - Pattern/Markings Painter (189 bytes)

**Signature**: `void FUN_180422ab0(VoxelSprite* sprite, float* color)`

**Magic Value**: `_DAT_180513b00` = `0x0000000800000008` (8x8)

**Algorithm** (VERY SIMPLE):
```cpp
*sprite = _DAT_180513b00;        // Magic init
sprite[1] = _UNK_180513b08;      // Dimensions
memset(sprite + 2, 0, 0x600);    // Clear voxels
memset(sprite + 0xc002, 0, 0x4000); // Clear presence
FUN_18046c9d0(sprite, colors, 0, 0, 0, 8, 8, 8); // Paint 8x8x8 ellipsoid
FUN_1803908d0(sprite, 1);        // Finalize
```

**NO SEED PARAMETER**: This function takes only sprite and color!

---

### FUN_18044a230 - Tail Accessories Painter (2,358 bytes)

**Signature**: `void FUN_18044a230(VoxelSprite* sprite, uint32_t seed, float* color)`

**Magic Value**: `_DAT_180513e00` = `0x0000000B0000000B` (11x11)

**Algorithm**:
1. Compute tail length: `hash(seed) % 3 + 10` → 10-12 range
2. Initialize 11x11xN sprite
3. Call `FUN_18046c9d0(sprite, colors, 0, -1, 4, 11, 11, length)` for base
4. Clear center column (hollow effect):
   ```cpp
   for z in 0..length-2:
       for y in 0..11:
           clear voxel at (5, y, z)  // 17 iterations loop
   ```
5. Apply tip color gradient:
   - Tip color = base * 0.85 (using `DAT_1804e4f58` = 0.15 subtraction)
   - Linear interpolation along Z

**Key Constants**:
- `DAT_1804e4f58` = 0.15 (tip darkening factor)
- `DAT_1804e4580` = 0.25 (gradient steps)

---

### FUN_18043dfe0 - Body Scales Painter (816 bytes)

**Signature**: `void FUN_18043dfe0(VoxelSprite* sprite, uint32_t seed, uint64_t colorPacked)`

**Magic Value**: `_DAT_180513d60` = `0x0000000500000005` (5x5)

**⚠️ CRITICAL: Uses C runtime rand()!**

```cpp
int r1 = rand();  // Position randomness
int r2 = rand();  // Size variation
// ... then uses seed for other derivations
```

**Algorithm**:
1. Call `rand()` twice for placement variation
2. Compute min/max dimensions from seed hash:
   ```cpp
   uint32_t h1 = hash(seed) % 3 + 1;
   uint32_t h2 = hash(seed + 1) % 3 + 1;
   if (h2 < h1) swap(h1, h2);
   ```
3. Conditional branch based on `hash(seed + 2) & 1`
4. Compute sprite dimensions: `5 + minDim`, `5`, `5 + maxDim`
5. Scale intensity: `(hash(seed + offset) % 240) + 10`
6. Call helper `FUN_18043e310` twice with different Y positions:
   - First at `2 - r2 % 2`
   - Second at `7`

**IMPLICATION**: Scale placement depends on global `rand()` state at call time!

---

### FUN_18043f4a0 - Spots/Stripes Painter (4,400 bytes)

**Signature**: `void FUN_18043f4a0(VoxelSprite* sprite, uint32_t seed, float* color)`

**Magic Value**: `_DAT_180513d70` (variable)

**Algorithm**:
1. Compute dimensions from seed:
   ```cpp
   int extraW = hash(seed) & 1;  // 8 or 9 width
   int height = 5 + (hash(seed) & 3);
   int depth = 5 + ((hash(seed) >> 2) & 3);
   ```
2. Offset color: `color + 0.1 * 255` for highlight
3. Paint circular spots using distance calculations:
   ```cpp
   float dist = dy*dy + dz*dz;
   if (dist < 0.1f || (dist > 0.15f && dist < 0.25f)) {
       // Paint voxel with interpolated color
   }
   ```

**Pattern Type**: Concentric rings at multiple threshold levels

---

### FUN_18043de10 - Gradient Overlay Painter (461 bytes)

**Signature**: `void FUN_18043de10(VoxelSprite* sprite, uint32_t seed, float* color)`

**Magic Value**: `_DAT_180513d50`

**Algorithm**:
1. Dimension computation:
   ```cpp
   int dimX = ((hash(seed) & 1) * 2) + 12;    // 12 or 14
   int dimY = (hash(seed + 1) % 3) + 12;      // 12-14
   int dimZ = (hash(seed + 2) % 3) + 7;       // 7-9
   ```
2. Offset color by `DAT_1804e45ac` (0.1 offset)
3. Create gradient between base and offset color
4. Call `FUN_18046d030` for scaled ellipsoid with `0x3f19999a` (0.6 float)

---

### FUN_180440600 - Pattern Painter 1 (3,345 bytes)

**Signature**: `void FUN_180440600(VoxelSprite* sprite, uint32_t seed, float* color)`

**Magic Value**: `_DAT_180513da0`

**Algorithm**: 
- Fixed pattern dimensions
- Direct voxel writes with pre-computed colors
- Multiple loops for different pattern regions
- Uses `ZEXT832(0)` for fast zero initialization

---

### FUN_18043c7c0 - Circular Pattern Painter (5,648 bytes)

**Signature**: `void FUN_18043c7c0(VoxelSprite* sprite, int seed, float* color)`

**Note**: Uses signed int for seed!

**Magic Value**: `_DAT_180513c60` = `0x0000000600000006` (6x6)

**Algorithm**:
- Fixed 6x6x10 dimensions
- Ring thresholds: 0.3, 0.4, 0.5, 0.6
- Gradient from offset color to base over ring indices

---

### FUN_18044b4f0 - Claws/Talons Painter (612 bytes)

**Signature**: `void FUN_18044b4f0(VoxelSprite* sprite, float* color)`

**Magic Value**: `_DAT_180513e20`

**NO SEED PARAMETER** - Fixed claw shape!

**Algorithm**:
```cpp
// Simple fixed pattern
// Offset color calculation:
float offset = DAT_1804e4530;  // Some offset constant
float tip[3] = {color[0] + offset, color[1] + offset, color[2] + offset};
// Mix between tip and base
```

---

### FUN_18044cca0 - Misc Accessories Painter (8,155 bytes)

**Signature**: `void FUN_18044cca0(VoxelSprite* sprite, uint32_t seed, float* color)`

**Algorithm**:
1. Complex seed derivations for multiple variations
2. Conditional eyes/horns based on `(hash(seed) >> 15) & 1`
3. Face feature placement at calculated positions
4. Many bounds checks (the `0x1ffff` checks)

**Key Patterns**:
- Uses hash for feature toggle: `hash(seed) & 1`
- Position offsets: `hash(seed + N) % 3`

---

### FUN_18044b760 - Accessories 2 Painter (1,167 bytes)

**Signature**: `void FUN_18044b760(VoxelSprite* sprite, uint64_t seed, float* color)`

**Note**: Uses uint64 seed like spikes!

**Algorithm**:
1. Dimension from seed: `(hash(seed) & 3) * 2 + 7`
2. Additional features based on `hash(seed + N) & 3`
3. Conditional stripes based on `(hash(seed + 3) % 100 + iteration) & 2`

---

## Data Section Constants

### Magic Values (Sprite Type + Dimensions)

| Address | Value | Meaning |
|---------|-------|---------|
| `180513ab0` | `0x0000001000000010` | Wings: 16x16 base |
| `180513b00` | `0x0000000800000008` | Markings: 8x8 |
| `180513b10` | `0x0000000E00000007` | Spikes: 14x7 |
| `180513b20` | `0x0000000D00000007` | Shell: 13x7 |
| `180513c60` | `0x0000000600000006` | Circular: 6x6 |
| `180513d50` | Variable | Gradient overlay |
| `180513d60` | `0x0000000500000005` | Scales: 5x5 |
| `180513da0` | Variable | Pattern 1 |
| `180513e00` | `0x0000000B0000000B` | Tail: 11x11 |
| `180513e20` | Variable | Claws |

### Floating Point Constants

| Address | Value | Usage |
|---------|-------|-------|
| `1804e16e8` | 1.0 | Scale factor |
| `1804e16e0` | 0.001 | Inverse 999 |
| `1804e44f4` | 0.75 | Edge darkening |
| `1804e44f8` | 0.004 | Brightness variance |
| `1804e45ac` | 0.1 | Color offset |
| `1804e4580` | 0.25 | Quarter step |
| `1804e4f58` | 0.15 | Tip darkening |
| `1804e81a4` | 0.6 | Brightness base |
| `1804e1fd0` | Variable | Noise factor |
| `1804e1fd4` | Variable | Secondary noise |

---

## Species → Accessory Mapping

Based on call site analysis (not in these functions - see FUN_180145690):

| Species Type | Wings | Spikes | Shell | Markings | Tail | Scales |
|--------------|-------|--------|-------|----------|------|--------|
| Quadruped_A/B | ❌ | ❌ | ❌ | variant 2,3 | ✅ | ❌ |
| Quadruped_C/D | ❌ | variant ≥2 | ❌ | ✅ | ✅ | ❌ |
| Flying_A/B | ✅ | ❌ | ❌ | variant 2,3 | ✅ | ❌ |
| Aquatic_A/B | ✅ (fins) | ❌ | ❌ | ✅ | ✅ | ❌ |
| Medium_A/B | ❌ | ❌ | variant 6+ | ✅ | ✅ | ❌ |

---

## Seed Usage Patterns

### Body Seed (param_2)
Most functions derive multiple values from body seed:
```cpp
uint32_t dim1 = hash(seed) % range;
uint32_t dim2 = hash(seed + 1) % range;
uint32_t variant = hash(seed + 2) & 1;
// etc.
```

### No Seed
- `FUN_180422ab0` (Markings) - Only takes sprite + color
- `FUN_18044b4f0` (Claws) - Only takes sprite + color

### C Runtime rand()
- `FUN_18043dfe0` (Body Scales) - **Uses rand() for placement!**
  - This means scale position depends on global random state
  - NOT reproducible from creature seed alone

### uint64 Seed
- `FUN_180422b70` (Spikes)
- `FUN_18044b760` (Accessories 2)
  - These take 64-bit seed, but only use lower 32 bits for hashing

---

## Implementation Gaps

### Critical Gaps in Our Implementation

1. **Wings/Fins (FUN_180416850)**
   - Our code is ~300 lines, binary is 45KB
   - Missing: Multi-segment bone structure
   - Missing: Position-based brightness variation per voxel
   - Missing: Z-gradient membrane coloring
   - Missing: Complex attachment calculations

2. **Body Scales (FUN_18043dfe0)**
   - **Uses C rand()** - we didn't implement this!
   - Placement is NOT deterministic from creature seed alone
   - Helper function `FUN_18043e310` logic unknown

3. **Spikes (FUN_180422b70)**
   - Uses uint64 seed (we have uint32)
   - Per-spike brightness variation missing
   - 28KB of logic vs our ~100 lines

4. **Shell (FUN_180429e80)**
   - **Does not use seed at all!**
   - Our implementation incorrectly takes seed parameter
   - Direct voxel writes at fixed offsets

5. **Markings (FUN_180422ab0)**
   - **No seed parameter!**
   - Our function signature is wrong

6. **Circular Pattern (FUN_18043c7c0)**
   - Takes signed int, not unsigned
   - Ring thresholds: 0.3, 0.4, 0.5, 0.6 (we have different)

### Core Painting Functions Not Fully Analyzed

| Function | Purpose | Status |
|----------|---------|--------|
| `FUN_18046c690` | Hollow box painter | Partially understood |
| `FUN_18046c9d0` | Ellipsoid/scaled painter | Used everywhere |
| `FUN_18046cc90` | Box variant | Used by spikes |
| `FUN_18046d030` | Scaled ellipsoid | Used by gradient |
| `FUN_18043e310` | Scale helper | Unknown |
| `FUN_1803908d0` | Finalize sprite | Simple (flags) |

### Recommended Fixes

1. Remove seed from Shell painter signature
2. Remove seed from Markings painter signature
3. Add `rand()` calls to Body Scales
4. Change Circular Pattern seed to signed int
5. Rewrite Wings with proper bone structure
6. Add per-voxel brightness variation to Spikes
7. Implement helper functions before complex painters

---

## Verification Commands

```powershell
# Decompile any function
$ghidra = "C:\Users\User\scoop\apps\ghidra\current"
& "$ghidra\support\analyzeHeadless.bat" `
  "C:\Users\User\Desktop\EXPERIMENTS\CWO\re" "cwo-cur" `
  -noanalysis -process cubeworld-avx2.dll `
  -scriptPath "C:\Users\User\Desktop\EXPERIMENTS\CWO\re" `
  -postScript DecompTargets.java -timeout 600 <hex_address>
```
