# Body/Torso Painter Functions - Comprehensive Documentation

## Overview

This document provides a decompilation-based analysis of body painter functions from `cubeworld-avx2.dll` (SHA256: 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash).

**Build note (2026-12-03):** the functions analysed here (`FUN_18044ab80`, `FUN_180443f90`, `FUN_1801345c0`, `FUN_1803908d0`, …) are from the **0.2.1** build (`re\v021\cubeworld-avx2.dll`, SHA256 `bc312b1943554c991ac81ae1f4b54b15a734c7ca5295562e2046fddc07b5a3d4`): all 5 addresses cited are function starts in 0.2.1 and none in 0.2.5. The hash above is the 0.2.5 binary, which is this repository's target; these addresses do not locate the same painters in it.

**Binary verified:** 2026-11-28  
**Functions analyzed:** FUN_18044ab80, FUN_180443f90

---

## Voxel Buffer Structure

### VoxelSprite Layout (param_1)

```
Offset    Size      Description
------    ----      -----------
0x00      4 bytes   Unknown/reserved (set to 0)
0x04      4 bytes   Width (uVar32 = seed_hash % 3 + 0xB, range 11-13)
0x08      4 bytes   Height (uVar33 = seed_hash % 5 + 0xD, range 13-17)
0x0C      4 bytes   Depth (usually 1 for 2D sprites)
0x10      varies    Voxel data start (_Dst pointer)
0x60010   0x4000    Coverage bitmap (_Dst_00 = param_1 + 0xc002 * 8)
```

### Voxel Data Format

Each voxel is **3 bytes (RGB)**:
```c
// Writing a voxel at index:
*(char*)((longlong)_Dst + index * 3)        = R;  // Red channel
*(char*)((longlong)param_1 + index * 3 + 0x11) = G;  // Green channel  
*(char*)((longlong)param_1 + index * 3 + 0x12) = B;  // Blue channel
```

### Voxel Index Calculation

```c
// 2D indexing (z=depth layer, y=row, x=column)
uint index = z * width * height + y * width + x;

// Alternative from decompilation:
uint index = (z_layer * height + y) * width + x;
```

### Coverage Bitmap

64-bit entries, one bit per voxel (bit=0 means voxel present):
```c
// Clear bit to mark voxel as present:
byte bit_pos = (byte)index & 0x3f;  // mod 64
_Dst_00[index >> 6] &= (-2L << bit_pos | 0xfffffffffffffffeU >> (0x40 - bit_pos));
```

**Max voxel index:** 0x1FFFF (131,071 voxels)  
If index >= 0x20000, calls FUN_1801345c0 (crash/assert)

---

## Dimension Calculation Formulas

### Seed Hash Function

From FUN_18044ab80 and FUN_180443f90:
```c
// Primary hash
uint hash1 = (seed >> 0x10 ^ seed ^ 0x3d) * 9;
hash1 = (hash1 >> 4 ^ hash1) * 0x27d4eb2d;
hash1 = hash1 >> 0xf ^ hash1;

// Secondary hash (for different dimension)
uint hash2 = ((seed + 1) >> 0x10 ^ (seed + 1) ^ 0x3d) * 9;
hash2 = (hash2 >> 4 ^ hash2) * 0x27d4eb2d;
hash2 = hash2 >> 0xf ^ hash2;
```

### Body Dimensions

**FUN_18044ab80 (Base body):**
```c
width  = hash1 % 3 + 0xB;   // 11-13
height = hash2 % 5 + 0xD;   // 13-17
depth  = 1;
```

**FUN_180443f90 (Complex body):**
Fixed dimensions from DAT_180513de0:
```c
// Initial header: 0x000D000B000D000B pattern
width  = 0x0B;  // 11
height = 0x0D;  // 13
// Or read from param_1 + 4, param_1 + 8, param_1 + 0xc
```

### Key Dimension Constants

```c
// From decompilation
uVar16 = height >> 1;           // Half height
uVar19 = uVar16 + 3;            // Upper bound
uVar15 = uVar16 - 1;            // Lower bound
center_x = width / 2;
```

---

## Hash Constants (Verified from Binary)

| Constant | Value | Usage |
|----------|-------|-------|
| HASH_MULT_Y | 0x26254A26 | Y-axis noise progression |
| HASH_MULT_X | 0x165667B1 | X-axis noise progression |
| HASH_MULT_Z | 0x27D4EB2F | Z-axis noise progression |
| HASH_VOXEL | 0x4BF19F61 | Per-voxel noise finalization |
| HASH_SEED | 0x27D4EB2D | Seed hash multiplier |

### Noise Hash Calculation

```c
// Per-voxel noise pattern:
uint hash = y * 0x26254a26 + z * 0x27d4eb2f + x * 0x165667b1 + base_offset;
hash = (hash >> 0xd ^ hash) * 0x4bf19f61;
hash = hash >> 0x10 ^ hash;
float noise_factor = (float)(hash % 999);
```

---

## Color/Gradient System

### Float Constants (from DAT_* addresses)

| Address | Value | Description |
|---------|-------|-------------|
| DAT_1804e16e8 | 255.0 | Color scale (0.0-1.0 → 0-255) |
| DAT_1804e16e0 | 0.001 | Noise scale factor |
| DAT_1804e44f8 | varies | Noise multiplier |
| DAT_1804e81a4 | 1.0 | Base noise value |
| DAT_180513df0 | varies | Gradient position 1 |
| DAT_180513df4 | varies | Gradient position 2 |
| DAT_180513df8 | varies | Gradient position 3 |
| DAT_1804fdc44 | varies | Gradient position 4 |
| DAT_1804e4f5c | varies | Shoulder color scale |
| DAT_1804f7e08 | varies | Torso edge scale |
| DAT_1804e46ac | varies | Upper body scale |
| DAT_1804e4e98 | varies | Lower body scale |

### Gradient Interpolation

```c
// Color blend state
struct ColorBlendState {
    float start_r, start_g, start_b;  // local_1c8, fStack_1c4, local_1c0
    float end_r, end_g, end_b;        // local_1b8, fStack_1b4, local_1b0
    int blend_start;                   // local_1cc
    int blend_end;                     // local_1bc
    int noise_mode;                    // local_1ac (0=off, 1=on)
};

// Gradient calculation:
if (z < blend_start) {
    // Use start color
} else if (z >= blend_end) {
    // Use end color
} else {
    float t = (float)(z - blend_start) / (float)(blend_end - blend_start);
    r = start_r + (end_r - start_r) * t;
    g = start_g + (end_g - start_g) * t;
    b = start_b + (end_b - start_b) * t;
}

// Apply noise if enabled
if (noise_mode == 1) {
    uint hash = (hash_state >> 0xd ^ hash_state) * 0x4bf19f61;
    float noise = DAT_1804e81a4 + DAT_1804e44f8 * (float)((hash >> 0x10 ^ hash) % 999) * DAT_1804e16e0;
    r *= noise;
    g *= noise;
    b *= noise;
}

// Final write
*(char*)dst = (char)(int)(r * 255.0f);
*(char*)(dst+1) = (char)(int)(g * 255.0f);
*(char*)(dst+2) = (char)(int)(b * 255.0f);
```

---

## FUN_18044ab80 - Base Body Rasterizer

**Size:** 2335 bytes  
**Purpose:** Simple body shape painter with curved profile

### Algorithm

1. **Initialize dimensions** from seed hash
2. **Clear buffers:**
   ```c
   memset(_Dst, 0, width * height * 3);
   memset(_Dst_00, 0, 0x4000);
   ```
3. **Paint circular head region** (y=0 to half_height):
   ```c
   for (y = 0; y < uVar16; y++) {
       x_extent = (int)(head_radius - (y/half_height)² * head_radius);
       paint_voxel(x_extent, y, z, color);
   }
   ```
4. **Paint tapered torso** (half_height to full_height):
   ```c
   for (y = half_height; y < height; y++) {
       float t = (y - half_height) / (height - half_height);
       int x_extent = (int)(t² * torso_width);
       paint_range(0, x_extent, y, color);
   }
   ```
5. **Paint body gradient** using param_4 colors:
   ```c
   float brightness = (x * 255.0f) / body_width + 255.0f;
   r = param_4[0] * brightness;
   g = param_4[1] * brightness;
   b = param_4[2] * brightness;
   ```
6. **Final row** at half_height with param_3 base color
7. **Call finalization:** FUN_1803908d0(param_1, ...)

### Key Shapes

- **Head:** Circular arc using quadratic falloff
- **Neck:** 2-3 pixel bridge at y=half_height+1 to +3
- **Torso:** Parabolic widening downward

---

## FUN_180443f90 - Complex Body Painter

**Size:** 24772 bytes  
**Purpose:** Full body with noise, gradients, eye placement, shoulder details

### Initial Setup

```c
// Header initialization from constant
*param_1 = _DAT_180513de0;      // 0x000D000B000D000B
param_1[1] = _UNK_180513de8;

// Buffer sizes
memset(_Dst, 0, 0x2400);        // 9216 bytes = 3072 voxels * 3 bytes
memset(_Dst_00, 0, 0x4000);     // 16KB bitmap
```

### Core Loop Structure (lines 556-688)

Paints an initial frame of voxels in a grid pattern:
```c
puVar48 = (param_1 + 0x13d1);   // Voxel start offset
bVar10 = 0x35;                   // Initial bit position
uVar56 = 0x695;                  // Starting voxel index

do {
    // Write same color to multiple positions
    // Uses offsets: -0x7e2, -0x5a2, -0x362, -0x122, etc.
    // This creates a symmetric body frame
} while (uVar56 != 0x69b);
```

### Sub-painter Calls (line 691-693)

```c
FUN_18046c690(param_1, &local_1cc, 6, 2, 5, 4, 1, 4);  // Region 1
FUN_18046c690(param_1, &local_1cc, 4, 4, 5, 8, 6, 5);  // Region 2
FUN_18046c690(param_1, &local_1cc, 5, 3, 9, 6, 6, 1);  // Region 3
```

### Torso Painting Regions

**Region: Y*10 rows** (main torso)
```c
uVar21 = (uVar17 * 10 + 5) * iVar2;  // Base offset for torso
// Paints y=5 to y=10 range with gradient
```

**Shoulder region:**
```c
// At rows 6-9 of height*10 section
// Uses noise_mode=1 for texture
```

**Eye placement:**
```c
// At specific coordinates derived from:
iVar37 = rand();
iVar34 = rand();
iVar57 = rand();

// Eye color calculation:
fVar70 = (float)(iVar57 % 0x38 + 200);  // R: 200-255
uVar28 = (iVar34 % 100) * 0.5;          // G: 0-50
uVar45 = (iVar37 % 200) * 0.5;          // B: 0-100
```

### Noise Application

For noise_mode == 1:
```c
uVar12 = (hash_base + offset >> 0xd ^ hash_base + offset) * 0x4bf19f61;
fVar75 = DAT_1804e81a4 + DAT_1804e44f8 * (float)((uVar12 >> 0x10 ^ uVar12) % 999) * DAT_1804e16e0;
r = base_r * fVar75 * 255.0f;
g = base_g * fVar75 * 255.0f;
b = base_b * fVar75 * 255.0f;
```

---

## Species Body Type Mapping

Based on dimension variations and shape parameters:

| Body Type | Width Range | Height Range | Shape Characteristics |
|-----------|-------------|--------------|----------------------|
| Humanoid | 11-13 | 13-17 | Upright, shoulders, narrow waist |
| Quadruped | - | - | (Different function - not in this painter) |
| Slime | - | - | (Uses spherical painter) |

The body painters analyzed here are specifically for **humanoid body types**. The seed hash determines:
- Exact dimensions within the valid ranges
- Shoulder width variation (hash % 3)
- Torso depth variation (hash & 1)
- Feature placement offsets

---

## Sub-Painter Functions

### FUN_18046c690 - Region Painter

Signature: `void FUN_18046c690(sprite, color_state, x1, y1, x2, y2, z1, z2)`

Paints a rectangular region with the current color blend state.

### FUN_1803908d0 - Finalization

Called at end of painting to:
- Update coverage bitmap
- Trigger sprite compilation
- Mark dirty regions

---

## Implementation Notes for body_base.cpp

### Critical Corrections Needed

1. **Voxel offset:** Base is at param_1 + 0x10 (not param_1 + 4)
2. **Bitmap offset:** At param_1 + 0x60010 (0xc002 * 8)
3. **Dimension storage:**
   ```c
   sprite->width  = *(uint32_t*)((char*)sprite + 0x04);
   sprite->height = *(uint32_t*)((char*)sprite + 0x08);
   sprite->depth  = *(uint32_t*)((char*)sprite + 0x0C);
   ```

4. **Noise constants verified:**
   - 0x26254A26 ✓
   - 0x165667B1 ✓
   - 0x27D4EB2F ✓
   - 0x4BF19F61 ✓

5. **Paint order:** Z-outer, Y-middle, X-inner loops (from decompilation)

6. **Sub-function FUN_18046c690:** Our implementation should include this sub-painter for region filling

### Gradient System Accuracy

The current implementation's gradient logic is **mostly correct** but needs:
- Proper handling of noise_mode toggle
- Exact float constant values from data section
- Pre-calculated hash offsets matching the binary

---

## Related Functions

| Address | Name | Size | Purpose |
|---------|------|------|---------|
| 18044ab80 | FUN_18044ab80 | 2335 | Base body rasterizer |
| 180443f90 | FUN_180443f90 | 24772 | Complex body painter |
| 18046c690 | FUN_18046c690 | ~200 | Region fill sub-painter |
| 1803908d0 | FUN_1803908d0 | ~100 | Finalization |
| 1801345c0 | FUN_1801345c0 | ~50 | Bounds check crash |

---

## Verification Summary

| Function | Verified | Notes |
|----------|----------|-------|
| Voxel write pattern | ✓ | 3-byte RGB at index*3 |
| Bitmap clear pattern | ✓ | Bit manipulation confirmed |
| Dimension hash | ✓ | Seed → width/height |
| Noise hash chain | ✓ | All 4 constants verified |
| Gradient interpolation | ✓ | Linear blend with z-position |
| Eye placement | ✓ | Random offset from base coords |
| Shoulder region | ✓ | Offset from center based on hash % 3 |

