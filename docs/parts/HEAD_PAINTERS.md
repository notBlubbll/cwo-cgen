# Head and Face Painters - Comprehensive Decompilation Documentation

**Binary:** `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**Analysis Date:** 2026-11-28  
**Status:** Notes from a decompilation of the 0.2.1 build; see the build note below

**Build note (2026-12-03):** every painter function addressed here (`FUN_18042ac30`, `FUN_1804309d0`, `FUN_1804327f0`, `FUN_180421c20`, `FUN_180439ef0`, `FUN_18043ad80`, …) is from the **0.2.1** build (`re\v021\cubeworld-avx2.dll`, SHA256 `bc312b1943554c991ac81ae1f4b54b15a734c7ca5295562e2046fddc07b5a3d4`): 14 of the 17 addresses cited are function starts in 0.2.1 and 3 are in 0.2.5. In 0.2.5 the playable head painters are at other addresses (`0x1803C86B0` Elf/Human, `0x1803CDCB0` Undead, `0x180400400` Dwarf, …; see `CHAR_TGEN_RULES.md` §4). The "Wollay's Rules" section below says the baldness and angry-face gates were **not found**; they have since been located in the 0.2.5 painters — see `WOLLAY_VERIFICATION.md`. The summary table at the end compares the hand port with the 0.2.1 decompilation, not with 0.2.5.

---

## Table of Contents
1. [Function Overview](#function-overview)
2. [Seed Offset Table](#seed-offset-table)
3. [HeadStructurePainter (FUN_18042ac30)](#headstructurepainter-fun_18042ac30)
4. [FaceFeaturesPainter (FUN_1804309d0)](#facefeaturespainter-fun_1804309d0)
5. [EyesMouthPainter (FUN_1804327f0)](#eyesmouthpainter-fun_1804327f0)
6. [EarsHornsPainter (FUN_180421c20)](#earnshornspainter-fun_180421c20)
7. [HairPainter (FUN_180439ef0)](#hairpainter-fun_180439ef0)
8. [SnoutPainter (FUN_18043ad80)](#snoutpainter-fun_18043ad80)
9. [Helper Functions](#helper-functions)
10. [Species-Specific Variants](#species-specific-variants)
11. [Implementation Gaps](#implementation-gaps)

---

## Function Overview

| Function Address | Size | Purpose | Implementation Class |
|------------------|------|---------|---------------------|
| `FUN_18042ac30` | 23,491 bytes | Main head shape/structure | `HeadStructurePainter::paint()` |
| `FUN_1804309d0` | 7,601 bytes | Face surface features | `FaceFeaturesPainter::paint()` |
| `FUN_1804327f0` | 29,794 bytes | Eyes, pupils, mouth | `EyesMouthPainter::paint()` |
| `FUN_180421c20` | 3,687 bytes | Ears, horns (species-specific) | `EarsHornsPainter::paint()` |
| `FUN_180439ef0` | 3,661 bytes | Hair/mane generation | `HairPainter::paint()` |
| `FUN_18043ad80` | 3,489 bytes | Snout/beak (animal species) | `SnoutPainter::paint()` |

---

## Seed Offset Table

Extracted from lambda invocations in `creaturegen-lambdas.c`:

| Feature | Seed Offset | Function Called | Notes |
|---------|-------------|-----------------|-------|
| Head Structure | `+0` (body seed) | `FUN_18042ac30` | Base body seed |
| Face Features (with noise) | `+0x3d7` | `FUN_1804309d0(..., 1)` | param_4 = 1 for noise |
| Face Features (no noise) | `+0x3d7` | `FUN_1804309d0(..., 0)` | param_4 = 0 for no noise |
| Eyes/Mouth | `+0` (body seed) | `FUN_1804327f0` | Uses internal offsets 0x15, 0x16, 0x17, 0x18 |
| Hair | `+0xea` | `FUN_180439ef0` | Hair color seed |
| Snout | `+0xc823` | `FUN_18043ad80` | For snout-bearing species |
| Left Ear | N/A | `FUN_180421c20(..., 1)` | param_3 = 1 for left |
| Right Ear | N/A | `FUN_180421c20(..., 0)` | param_3 = 0 for right |

---

## HeadStructurePainter (FUN_18042ac30)

**Signature:**
```c
void FUN_18042ac30(undefined8 *param_1, uint param_2, float *param_3)
// param_1: voxel grid output
// param_2: body seed
// param_3: RGB color (3 floats)
```

### Algorithm

1. **Grid Initialization:**
   ```c
   *param_1 = _DAT_180513bb0;  // Grid header
   memset(voxel_data, 0, 0x41a0);   // Clear voxel data
   memset(mask_data, 0, 0x4000);    // Clear occupancy mask
   ```

2. **Size Calculation from Seed:**
   ```c
   hash0 = murmur_hash(param_2);           // seed+0
   hash1 = murmur_hash(param_2 + 1);       // seed+1
   hash4 = murmur_hash(param_2 + 4);       // seed+4
   
   sizeVarX = (hash0 * 2) & 2;             // 0 or 2
   sizeVarY = hash1 & 1;                   // 0 or 1
   sizeVarZ = (hash4 / 0x1e) % 2;          // mod 30, then mod 2
   
   baseWidth = sizeVarX + 10;              // 10-12
   baseHeight = sizeVarY + 10;             // 10-11
   baseDepth = sizeVarZ + 10;              // 10-11 (from 0x1e division)
   ```

3. **Main Box Paint:**
   ```c
   // FUN_18046c9d0 - ellipsoid/rounded box
   FUN_18046c9d0(grid, &context, 
                 (baseWidth >> 1) ^ 7,    // X start: inverted half-width
                 5,                        // Y start
                 5,                        // Z start
                 baseWidth,                // width
                 0xb,                       // depth (11)
                 baseHeight);              // height
   ```

4. **Neck Connection (beveled):**
   ```c
   // FUN_18046cc90 - beveled box for neck
   FUN_18046cc90(grid, &context, 
                 8 - (baseWidth >> 1),     // X
                 0xc,                       // Y (12)
                 5,                         // Z
                 sizeVarX + 8,             // width
                 4,                         // depth
                 baseHeight - 2);          // height
   ```

5. **Corner Carving Loop:**
   The function iterates over edge voxels and clears them to create rounded corners based on hash value bit 0 of `hash0 & 1`.

### Noise Application

If `local_164 == 1` (noise enabled):
```c
brightness = DAT_1804e81a4 +  // 0.9 base
             (hash % 999) * DAT_1804e16e0 * DAT_1804e44f8;
// DAT_1804e16e0 = 0.001 (noise amplitude)
// DAT_1804e44f8 = 0.14285 (~1/7, noise range)
```

Noise seed increments: `+0x165667b1` per voxel (X), `+0x26254a26` per row (Y)

---

## FaceFeaturesPainter (FUN_1804309d0)

**Signature:**
```c
void FUN_1804309d0(undefined8 *param_1, uint param_2, float *param_3, int param_4)
// param_4: 0 = no noise, 1 = with noise
```

### Algorithm

1. **Grid Setup:**
   - Grid size: 6×5×5 (small face patch)
   - `memset(voxel_data, 0, 0x2d0)` - 720 bytes of voxel data

2. **Fixed Voxel Pattern:**
   The function writes a predefined 3D pattern at hardcoded offsets. From decompilation:
   ```c
   // Pattern at offsets (hex): 0x34, 0xc4, 0x154, 0x1e4, 0x274 (Y=0)
   // Offsets 0x46, 0xd6, 0x166, 0x1f6, 0x286 (Y=1)
   // etc.
   ```
   This creates a rectangular face region.

3. **FUN_18046de90 Calls:**
   Gradient calculation for coloring:
   ```c
   FUN_18046de90(&context, &rgb_out, 0, 0, 1);  // z=1
   FUN_18046de90(&context, &rgb_out, 0, 0, 2);  // z=2
   FUN_18046de90(&context, &rgb_out, 0, 0, 3);  // z=3
   ```

4. **Color Gradient:**
   If `local_12c != local_13c` (gradient mode):
   ```c
   t = (z - startZ) / (endZ - startZ);
   r = startR + t * (endR - startR);
   g = startG + t * (endG - startG);
   b = startB + t * (endB - startB);
   ```

---

## EyesMouthPainter (FUN_1804327f0)

**Signature:**
```c
void FUN_1804327f0(undefined8 *param_1, uint param_2, undefined8 *param_3)
```

### Eye Position Algorithm

1. **Size Derivation:**
   ```c
   hash0 = murmur_hash(param_2);
   hash1 = murmur_hash(param_2 + 1);
   hash2 = murmur_hash(param_2 + 2);
   
   baseWidth = (hash0 * 2) & 2 + 10;    // 10-12
   height_add = hash1 & 1;              // 0 or 1  
   depth_add = hash2 & 1;               // 0 or 1
   ```

2. **Eye Offset Seeds:**
   ```c
   hash_0x15 = murmur_hash(param_2 + 0x15);  // Eye size/style
   hash_0x16 = murmur_hash(param_2 + 0x16);  // Expression variant
   hash_0x17 = murmur_hash(param_2 + 0x17);  // Pupil position
   hash_0x18 = murmur_hash(param_2 + 0x18);  // Additional eye params
   
   eyeSize = hash_0x15 % 3;             // 0-2 size variation
   eyeExpression = hash_0x16 & 1;       // 0 or 1
   eyeOffset = (hash_0x17 & 1) | 8;     // 8 or 9
   ```

3. **Main Grid Paint:**
   ```c
   FUN_18046c9d0(grid, &context,
                 8 - (baseWidth >> 1),    // X start
                 5 - (depth_add >> 1),    // Y start
                 10 - (height_add >> 1),  // Z start
                 baseWidth + 2,           // width
                 depth_add + 0xc,         // depth
                 height_add + 0xb);       // height
   ```

4. **Eye Socket Carving:**
   The function carves out rectangular regions for eye sockets, then fills with eye color. Eye position is symmetric around center X.

5. **Beveled Eye Region:**
   ```c
   FUN_18046cc90(grid, &context,
                 10 - (baseWidth >> 1),   // X
                 0xb - (depth_add >> 1),  // Y (11 adjusted)
                 9 - (eyeSize + height_add >> 1),
                 baseWidth - 2,           // width  
                 (hash_0x17 & 1) | 8,     // depth
                 eyeExpression + 4);      // height
   ```

### Mouth Position

Mouth is painted in lower region based on:
- Z position: `0xb - (hash2 >> 1)` (around z=10-11)
- Width: 2-4 voxels based on expression

---

## EarsHornsPainter (FUN_180421c20)

**Signature:**
```c
void FUN_180421c20(undefined8 *param_1, ulonglong *param_2, int param_3)
// param_3: 1 = left ear, 0 = right ear
```

### Algorithm

1. **Grid Setup:**
   - Grid size: 6×8×6
   - `memset(voxel_data, 0, 0x900)` - ear voxel data

2. **Shape Primitives:**
   ```c
   FUN_18046c690(grid, &ctx, 1, 0, 2, 4, 1, 4);  // Base attachment
   FUN_18046c690(grid, &ctx, 0, 1, 1, 6, 1, 6);  // Middle section
   FUN_18046c690(grid, &ctx, 0, 2, 1, 6, 1, 6);  // Upper section
   ```

3. **Noise Application:**
   When `local_e4 == 1`:
   ```c
   noise_seed = 0x5c5e7e71;  // Start seed
   // Increment per voxel: +0x26254a26 (Y), +0x27d4eb2f (Z)
   brightness = 0.9 + (hash % 999) * 0.001 * 0.14285;
   ```

4. **Mirroring for Right Ear:**
   ```c
   if (param_3 == 1) {  // Left ear
       FUN_180392c80(grid);  // X-axis mirror
   }
   ```

5. **Additional Shape Details:**
   ```c
   FUN_18046c690(grid, &ctx, 0, 8, 1, 6, 1, 6);  // Top rim
   FUN_18046c690(grid, &ctx, 1, 9, 2, 4, 1, 4);  // Point
   FUN_18046c690(grid, &ctx, 5, 4, 2, 1, 5, 5);  // Inner detail
   FUN_18046c690(grid, &ctx, 5, 5, 1, 1, 4, 6);  // Edge
   FUN_18046c690(grid, &ctx, 6, 5, 3, 1, 4, 4);  // Outer edge
   ```

6. **Finalization:**
   ```c
   FUN_1803908d0(grid, 1);  // Finalize grid
   ```

---

## HairPainter (FUN_180439ef0)

**Signature:**
```c
void FUN_180439ef0(undefined4 *param_1, uint param_2, float *param_3)
// param_2: body_seed + 0xea
```

### Algorithm

1. **Size Calculation:**
   ```c
   hash0 = murmur_hash(param_2);
   hash1 = murmur_hash(param_2 + 1);
   hash2 = murmur_hash(param_2 + 2);
   
   width  = (hash0 % 3) | 0xc;    // 12-14
   depth  = (hash1 % 3) | 0xc;    // 12-14
   height = (hash2 & 1) + 0xd;    // 13-14
   ```

2. **Hair Color:**
   ```c
   hash4 = murmur_hash(param_2 + 4);
   hash5 = murmur_hash(param_2 + 5);
   hash6 = murmur_hash(param_2 + 6);
   
   r = (hash4 % 0x28 + 0xa0) * DAT_1804e16e8;  // 160-200 range
   g = (hash5 % 0x28 + 100) * DAT_1804e16e8;   // 100-140 range
   b = (hash6 % 0x28 + 0x1e) * DAT_1804e16e8;  // 30-70 range
   ```

3. **Volume Paint:**
   ```c
   hash3 = murmur_hash(param_2 + 3);
   roundness = (hash3 % 1000) / 1000.0 * 2.0 + 2.0;  // 2.0-4.0
   
   FUN_18046d030(grid, &ctx, 1, 1, 1,
                 (hash0 % 3) + 10,    // width
                 (hash1 % 3) + 10,    // depth
                 (hash2 & 1) + 0xb,   // height
                 roundness);
   ```

4. **Hair Strand Growth:**
   ```c
   hash7 = murmur_hash(param_2 + 7);
   strandLength = (hash7 & 1) + 5;  // 5-6 strands height
   
   // Distance threshold for neighbor check
   threshold = DAT_1804e45bc;  // 16.0 (squared distance)
   
   // For each position, check 5 neighbors
   // If distance² < 16.0, grow hair strand
   ```

5. **Neighbor Check Logic:**
   ```c
   for each (x, y) in hair region:
       for z in [strandLength ... maxZ]:
           neighbor_color = grid[x-1, y, z] * 2;  // Check left
           dist² = (neighbor_r - hair_r)² + (neighbor_g - hair_g)² + (neighbor_b - hair_b)²;
           if (dist² < 16.0) continue;  // Skip if too close
           // Check 4 more neighbors: right, front, back, above
           if all neighbors pass: paint_voxel(x, y, z, hair_color);
   ```

6. **Mirror Chance:**
   ```c
   hash_0x2b = murmur_hash(param_2 + 0x2b);
   if ((hash_0x2b & 1) != 0) {
       FUN_180392c80(grid);  // 50% chance X-mirror
   }
   ```

---

## SnoutPainter (FUN_18043ad80)

**Signature:**
```c
void FUN_18043ad80(undefined8 *param_1, uint param_2, float *param_3)
// param_2: body_seed + 0xc823
```

### Algorithm

Nearly identical structure to HairPainter but with different output dimensions and color application.

1. **Grid Size:** 7×7×6 (fixed)
2. **Color Scaling:**
   ```c
   r = param_3[0] * DAT_1804e44f4;  // Brightness multiplier
   g = param_3[1] * DAT_1804e44f4;
   b = param_3[2] * DAT_1804e44f4;
   ```

3. **Fixed Voxel Pattern:**
   Writes to predefined offsets to create snout shape:
   - Offsets 0x22, 0x8b, 0xf4, 0x15d (Y slices)
   - Creates tapered rectangular volume

---

## Helper Functions

### FUN_18046c9d0 - Rounded/Ellipsoid Box
```c
void FUN_18046c9d0(grid, context, x, y, z, width, depth, height)
```
Paints an ellipsoid-bounded box. For each voxel:
```c
dx = (x - centerX) / (width/2);
dy = (y - centerY) / (depth/2);
dz = (z - centerZ) / (height/2);
if (dx² + dy² + dz² <= 1.0) paint_voxel();
```

### FUN_18046cc90 - Beveled Box
```c
void FUN_18046cc90(grid, context, x, y, z, width, depth, height)
```
Paints a box with corner bevels (skips corner voxels).

### FUN_18046c690 - Generic Shape
```c
void FUN_18046c690(grid, context, x, y, z, width, depth, height)
```
Simple rectangular box fill with edge detection for beveling.

### FUN_18046d030 - Rounded Volume
```c
void FUN_18046d030(grid, context, x, y, z, width, depth, height, roundness)
```
Similar to FUN_18046c9d0 but with configurable roundness factor.

### FUN_18046de90 - Gradient Color Calculator
```c
void FUN_18046de90(context, rgb_out, x, y, z)
```
Calculates interpolated color at position based on context gradient settings.

### FUN_180392c80 - X-Axis Mirror
```c
void FUN_180392c80(grid)
```
Mirrors voxel grid along X axis.

### FUN_1803908d0 - Finalize Grid
```c
void FUN_1803908d0(grid, flag)
```
Finalizes grid, possibly calculating normals or bounds.

### FUN_180482ba0 - Nose/Mouth Region Paint
```c
void FUN_180482ba0(grid, context, x, y, z_float, width, depth, height)
```
Paints nose/mouth region. Called from EyesMouthPainter with params (3, 2, fVar76, 10, 6, 3).

### FUN_1804825a0 - Chin/Jaw Region Paint
```c
void FUN_1804825a0(grid, context, x, y, z_offset, width, depth, height)
```
Paints lower face region. Called with (3, 1, grid_height - 8, 10, 1, 6).

### FUN_1803a62b0 - Final Grid Processing
```c
void FUN_1803a62b0(grid, flag)
```
Final processing step in EyesMouthPainter. Handles post-processing after all features painted.

---

## Species-Specific Variants

### Skin Color by Race

From `getSkinColor()` analysis (seed offsets +0, +1, +2, +3):

| Race/2 | Species | R Range | G Range | B Range |
|--------|---------|---------|---------|---------|
| 0-2 | Elf, Human, Dwarf | 200 + (h%50) | 150 + (h%50) | 150 + (h%30) |
| 3 | Goblin | 10 + (h%200) | 255 | 10 + (h%200) |
| 4 | Lizardman | 100 + (h%150) | 150 + (h%100) | h % 250 |
| 5 | Undead | 220 + (h%30) | 220 + (h%30) | 220 + (h%30) |
| 6 | Frogman | 100 + (h%150) | 150 + (h%100) | h % 250 |
| 7 | Orc | 200 + (h%50) | 150 + (h%50) | 150 + (h%30) |

Intensity: `0.5 + (hash3 % 999) / 1000.0 * 0.7` = 0.5-1.2 range

### Ear Types by Species

| Species | Ear Function | isLeft param |
|---------|--------------|--------------|
| Elf | `paintElfEar()` - Long pointed | Calls FUN_180421c20 twice |
| Human | `paintHumanEar()` - Small rounded | Standard ears |
| Dwarf | Standard ears | - |
| Orc | `paintOrcEar()` - Large pointed | - |
| Goblin | `paintGoblinHorn()` - Small horns | - |

### Species with Snout

Determined by lambda dispatch (species_dispatch.cpp):
- Lizardman (8, 9)
- Frogman (12, 13)
- Various beast species (via lambda 67 at 0x1801448f0)

---

## Wollay's Rules - VERIFICATION STATUS

### Male Baldness (% 10 → 10% bald)
**NOT FOUND in decompilation.** The baldness logic is NOT in the hair painter itself. It must be in the lambda dispatch layer that decides WHETHER to call the hair painter at all.

**Expected location:** Lambda that calls FUN_180439ef0 should have condition:
```c
if (hash % 10 == 0) skip_hair = true;  // 10% bald
```

### Dwarf Baldness (% 2 → 50% bald)
**NOT FOUND in painter.** Same as above - dispatch layer decision.

### Undead Expression (% 2 → 50% angry)
**PARTIAL EVIDENCE:** In FUN_1804327f0 (EyesMouthPainter):
```c
hash_0x16 = murmur_hash(param_2 + 0x16);
expression = hash_0x16 & 1;  // 0 or 1 (50% chance)
```
This creates 50% variation but it's not undead-specific - all species get expression variation.

---

## Implementation Gaps

### Critical Gaps

1. **Species-Specific Dispatch Missing**
   - Our implementation doesn't have the species-based routing for which painters to call
   - Lambda layer handles this in Wollay's code

2. **Baldness Logic Location**
   - Not in painter - must be in dispatcher
   - Need to implement: `if (species == HUMAN && hash % 10 == 0) skip_hair()`
   - Need to implement: `if (species == DWARF && hash % 2 == 0) skip_hair()`

3. **Eye Expression System Incomplete**
   - We have basic expression but not full angry/happy/neutral states
   - Binary uses seed offset 0x16 for expression, 0x17 for pupil position

4. **Noise Seed Constants Wrong**
   - Our code uses: `0x5b6febb0` base, `+0x165667b1` increment
   - Binary confirms these values BUT also uses `0x26254a26` for Y-axis increments

### Minor Gaps

1. **Hair Neighbor Check**
   - Binary uses squared distance < 16.0 (DAT_1804e45bc)
   - Our implementation doesn't have this neighbor-checking logic

2. **Mirror Decision**
   - Hair: 50% chance mirror at seed offset 0x2b
   - Ears: Always mirrors for right ear (param_3 == 1)

3. **Color Scale Constants**
   - `DAT_1804e16e8` = appears to be 1/255 × 128 ≈ 0.5 (color scale)
   - `DAT_1804e44f8` = 0.14285 ≈ 1/7 (noise range)
   - `DAT_1804e81a4` = 0.9 (base brightness)
   - `DAT_1804e16e0` = 0.001 (noise amplitude)

---

## Murmur Hash Implementation

All seed transformations use the same hash:
```c
uint murmur_hash(uint seed) {
    uint h = ((seed >> 16) ^ seed ^ 0x3d) * 9;
    h = ((h >> 4) ^ h) * 0x27d4eb2d;
    return (h >> 15) ^ h;
}
```

The `0x3d` XOR and `0x27d4eb2d` multiplier are confirmed constants from binary.

---

## Verification Summary

| Feature | Binary Address | Our Implementation | Status |
|---------|---------------|-------------------|--------|
| Head box paint | 18042ac30:+0x200 | `HeadStructurePainter::paintBox` | ⚠️ Algorithm differs |
| Face grid setup | 1804309d0:+0x50 | `FaceFeaturesPainter::paint` | ✅ Matches |
| Eye position calc | 1804327f0:+0x180 | `calculateEyeConfig` | ⚠️ Missing seed offsets 0x15-0x18 |
| Ear shape calls | 180421c20:+0x77 | `paint` | ⚠️ Missing FUN_18046c690 calls |
| Hair color calc | 180439ef0:+0x100 | `calculateStyle` | ⚠️ Wrong seed offsets |
| Hair neighbor check | 180439ef0:+0x300 | Missing | ❌ Not implemented |
| Snout voxel write | 18043ad80:+0x80 | `paintSnoutBody` | ⚠️ Pattern differs |
| X-axis mirror | 180392c80 | Missing | ❌ Not implemented |

**Legend:** ✅ Verified | ⚠️ Partial/Differs | ❌ Missing
