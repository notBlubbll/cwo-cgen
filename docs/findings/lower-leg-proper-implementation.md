# Lower Leg Painter - Complete Implementation Analysis

**Function:** `FUN_1803d6360` (81,567 bytes, ~8,165 lines)  
**Binary:** cubeworld-avx2.dll (c5c08b24)  
**Location:** export-stage3.c:115132-123302  
**Analysis Date:** 2026-11-28

## Executive Summary

The Lower Leg painter is **81KB** because it's not a simple leg - it's a **procedurally-generated anatomical limb** with:
1. **8 vertical Z-layer base painting** (seed-conditional layer counts)
2. **Multiple param_6-based anatomical variations** (6 different leg types: '\x01' through '\x05' + default)
3. **Gradient interpolation** between start/end colors along the limb
4. **Hash-based noise dithering** for organic appearance (param_5 flag controls this)
5. **Joint articulation paint passes** at multiple Y positions
6. **Ankle/foot transition details** with separate color calculations
7. **Multiple helper function calls** for complex sub-regions
8. **Species-specific conditional branches** based on param_6

---

## Function Signature

```c
void FUN_1803d6360(
    undefined8 *param_1,  // Voxel buffer structure
    uint param_2,         // Creature seed
    undefined8 param_3,   // Additional seed data
    float *param_4,       // Base color RGB float[3]
    char param_5,         // Dither flag (0 = solid color, 1 = noise dithering)
    char param_6          // Leg type: '\0', '\x01', '\x02', '\x03', '\x04', '\x05'
)
```

## Seed-Based Dimension System (Lines 115166-115220)

### Primary Hash Calculations
```c
// export-stage3.c:115166
uVar19 = (param_2 >> 0x10 ^ param_2 ^ 0x3d) * 9;
uVar19 = (uVar19 >> 4 ^ uVar19) * 0x27d4eb2d;
uVar51 = (uVar19 >> 0xf ^ uVar19) & 1;  // 0 or 1

// Dimensions derived from seed
uVar42 = uVar51 + 0xb;   // Width: 11 or 12 voxels
uVar20 = uVar67 + 9;     // Height: 9 or 10 voxels  
uVar74 = uVar42 >> 1;    // Half-width: 5 or 6
```

### Key Constants
| Symbol | Hex Value | Meaning |
|--------|-----------|---------|
| DAT_1804e16e8 | 0.5f | Color multiplier |
| DAT_1804e81a4 | ~1.0f | Noise base value |
| DAT_1804e16e0 | ~0.001f | Noise scale factor |
| DAT_1804e44f8 | ~0.1f | Noise amplitude |
| 0x27d4eb2f | LCG multiplier | Hash step constant |
| 0x165667b1 | Secondary hash | Loop hash increment |
| 0x4bf19f61 | Noise hash | Dither calculation |
| 0x3d8 (984) | Voxel stride | Buffer row size |
| 0x168 (360) | Layer stride | Z-layer offset |

---

## The 8-Layer Z-Pass System (Lines 115340-116009)

### Structure
The function paints up to 8 vertical Z-layers with 0x168 (360) byte stride:

| Layer | Offset | Loop Start | Stride |
|-------|--------|------------|--------|
| 0 | 0x1da3 | Line 115340 | Base |
| 1 | 0x1da6 | Line 115410 | +3 bytes |
| 2 | 0x1da9 | +0x168 | Layer Z+1 |
| 3 | 0x1dac | +0x168 | Layer Z+2 |
| 4 | 0x1daf | +0x168 | Layer Z+3 |
| 5 | 0x1db2 | +0x168 | Layer Z+4 |
| 6 | 0x1db5 | +0x168 | Layer Z+5 |
| 7 | 0x1db8 | +0x168 | Layer Z+6 |
| 8 | 0x1dbb | +0x168 | Layer Z+7 |

### Conditional Layer Painting (Lines 115494-115560)
```c
// export-stage3.c:115494
if (uVar65 != iVar49 + 9U) {
    // Paint layer 1
    if (uVar65 != iVar49 + 10U) {
        // Paint layer 2
        if (uVar65 != iVar49 + 0xbU) {
            // Paint layer 3...
            // Continues to layer 7
```

This creates **seed-based variable leg length** - shorter creatures skip outer layers.

---

## Color Gradient System (Lines 116233-116400)

### Two-Color Interpolation
```c
// export-stage3.c:116234
fVar129 = local_2b8 - local_2c8;  // Delta R
fVar105 = fStack_2b4 - fStack_2c4;  // Delta G
fVar104 = local_2b0 - local_2c0;  // Delta B
fVar110 = (float)(local_2bc - local_2cc);  // Distance

// Interpolation factor
fVar100 = (float)local_274 / fVar110;
fVar112 = local_2c8 + fVar129 * fVar100;  // Interpolated R
fVar124 = fStack_2c4 + fVar105 * fVar100; // Interpolated G
fVar100 = local_2c0 + fVar100 * fVar104;  // Interpolated B
```

### Three-Zone Color Logic (Lines 116329-116385)
```c
if (local_2cc < (int)uVar65) {
    if ((int)uVar65 < local_2bc) {
        // MIDDLE: Use interpolated color (gradient zone)
        fVar106 = fVar124; fVar127 = fVar100; fVar111 = fVar112;
    } else {
        // TOP: Use end color (local_2b8, fStack_2b4, local_2b0)
        fVar106 = fStack_2b4; fVar127 = local_2b0; fVar111 = local_2b8;
    }
} else {
    // BOTTOM: Use start color (local_2c8, fStack_2c4, local_2c0)
    fVar106 = fStack_2c4; fVar127 = local_2c0; fVar111 = local_2c8;
}
```

---

## Noise Dithering System (Lines 116281-116295)

When `param_5 == 1` (dither enabled):
```c
// export-stage3.c:116283
uVar25 = (uVar69 >> 0xd ^ uVar69) * 0x4bf19f61;
fVar127 = fVar128 + (float)((uVar25 >> 0x10 ^ uVar25) % 999) * DAT_1804e16e0 * DAT_1804e44f8;

// Apply noise multiplier to RGB
fVar111 = fVar127 * local_2c8;
fVar106 = fVar127 * fStack_2c4;
fVar127 = fVar127 * local_2c0;
```

**Purpose:** Creates organic variation in color - each voxel gets slightly different brightness.

---

## Leg Type Variations (param_6 Branches)

### Type '\x04' - Standard Leg (Lines 116743-116879)
```c
// export-stage3.c:116745
if (param_6 == '\x04') {
    // 8 loops from column 5 to 0xd (13)
    // Seed-based hash: iVar23 + (int)local_1f8 * -0x26254a26 + 0x840a7380
    for (lVar45 = 5; lVar45 != 0xd; lVar45++) {
        // Paint with gradient interpolation
    }
}
```

### Type '\x03' - Joint Section (Lines 116880-117416)
```c
// export-stage3.c:116880
else if (param_6 == '\x03') {
    // Additional joint articulation
    // Calls to column positions 5, 6, 0xb, 0xc
    // Separate color calculations per column
}
```

### Type '\x02' - Transition Zone (Lines 117418-117870)
Similar structure with different offset calculations.

---

## Helper Function Calls

### FUN_18046c690 - Sub-region Painter (Line 116226)
```c
// export-stage3.c:116226
FUN_18046c690(param_1, &local_2cc, 5, 0xb - uVar74, uVar139, uVar140, 1, uVar67 + 8);
FUN_18046c690(param_1, &local_2cc, 6, 10 - uVar74, uVar139, uVar140, 1, uVar67 + 6);
```
Called with column positions 5 and 6, painting sub-regions at calculated Y positions.

### FUN_1803b5520 - Joint Articulation (Lines 119694-119695)
```c
// export-stage3.c:119694
FUN_1803b5520(param_1, 6, uVar19, uVar81, puVar97, puVar141, param_6, uVar48);
FUN_1803b5520(param_1, 0xb, uVar19, uVar81, puVar97, puVar141, param_6, uVar48);
```
Called at columns 6 and 0xb (11) for joint detail painting.

### FUN_1803d5ec0 - Ankle Details (Lines 123210-123212)
```c
// export-stage3.c:123210
FUN_1803d5ec0(param_1, 3, 10, iVar49, CONCAT44(uVar48,iVar12), CONCAT44(uVar142,iVar66), 
              local_230, &local_154, 0);
FUN_1803d5ec0(param_1, 0xe, 10, iVar49, iVar12, iVar66, pfVar10, &local_154, 1);
```

### FUN_1803c3350 - Conditional Detail (Line 123296)
```c
// export-stage3.c:123296
if (((uVar19 >> 0xf ^ uVar19) & 1) != 0) {
    FUN_1803c3350(param_1, &local_178, 4, local_198, uVar43, 10, ...);
}
```
Called conditionally based on another seed hash.

### FUN_1803908d0 - Finalization (Line 123299)
```c
// export-stage3.c:123299
FUN_1803908d0(param_1, 1);
```
Final processing call, likely cleanup or buffer finalization.

---

## Ankle/Foot Transition (Lines 122917-123042)

### Secondary Color Calculation
```c
// export-stage3.c:122917
fVar112 = DAT_1804e4510 * local_230[2];
fVar124 = local_14c * DAT_1804e4580;
fVar100 = DAT_1804e4510 * local_230[1];
fVar129 = local_150 * DAT_1804e4580;
fVar105 = DAT_1804e4510 * *local_230;
fVar104 = DAT_1804e4580 * local_224;
```

Different color multipliers for ankle region create visual distinction.

### Claws/Nails Detail (Lines 123040-123048)
```c
// export-stage3.c:123040
uVar19 = (uVar20 + 3 >> 0x10 ^ uVar20 + 3 ^ 0x3d) * 9;
uVar19 = (uVar19 >> 4 ^ uVar19) * 0x27d4eb2d;
fVar129 = (float)((uVar19 >> 0xf ^ uVar19) % 0x38 + 200);  // 200-255 range

// Nail color calculation
fVar104 = fVar104 * DAT_1804e1fd4;  // Brighter highlights
```

---

## Voxel Bitmap System

### 64-bit Word Masking (Throughout function)
```c
// export-stage3.c:115493
bVar18 = (byte)uVar30 & 0x3f;  // Bit position (0-63)
_Dst[uVar30 >> 6] = _Dst[uVar30 >> 6] & 
    (-2L << bVar18 | 0xfffffffffffffffeU >> 0x40 - bVar18);
```

Each voxel has a corresponding bit in a bitmap for occupancy tracking.

### Buffer Index Calculation
```c
// Voxel index = (Y * stride + X) * 3 (for RGB)
lVar79 = uVar37 * 3;
*(char *)((longlong)_Dst_00 + lVar79) = R;
*(char *)((longlong)param_1 + lVar79 + 0x11) = G;
*(char *)((longlong)param_1 + lVar79 + 0x12) = B;
```

---

## Why 81KB?

| Component | Approx. Lines | Purpose |
|-----------|---------------|---------|
| 8 Z-layer passes | ~1,500 | Base leg shape with conditional counts |
| Gradient interpolation | ~500 | Smooth color transitions |
| Noise dithering | ~300 | Organic appearance |
| param_6 type branches | ~3,000 | 6 different leg types (joints, ankles, etc.) |
| Mirror/side handling | ~200 | Left/right leg variations |
| Helper function calls | ~100 | Sub-region painting |
| Ankle/foot details | ~600 | Transition colors, claws |
| Joint articulation | ~800 | Multiple Y-position paint passes |
| Edge case handling | ~1,000 | Bounds checking, negative coords |
| Loop unrolling | ~500 | Compiler optimization artifacts |

**Total complexity:** The function isn't painting "a leg" - it's painting a **multi-segmented anatomical limb** with:
- Variable length based on seed
- Gradient coloring for natural appearance
- Noise dithering for organic look
- Multiple joint articulation points
- Ankle/foot transition with different colors
- Claw/nail details with highlights
- 6 different leg type variations

---

## Key Findings for Implementation

1. **Don't simplify to taper** - Use 8 discrete Z-layers with conditional painting
2. **Implement gradient interpolation** - Three-zone color system (bottom/middle/top)
3. **Add noise dithering** - Hash-based per-voxel brightness variation when param_5=1
4. **Handle param_6 variations** - Different code paths for different leg types
5. **Call helper functions** - FUN_18046c690, FUN_1803b5520, FUN_1803d5ec0 for sub-regions
6. **Use correct constants** - 0.5 color multiplier, proper hash values

---

*Complete analysis of FUN_1803d6360 from export-stage3.c:115132-123302*
