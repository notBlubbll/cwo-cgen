# Voxel Primitives Analysis - Complete Verification

**Binary:** `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)
**Source:** Ghidra decompilation from `v021/full/export-batch.c` and `export-stage2.c`

## Summary

Verified all 8 requested helper functions plus discovered 3 additional primitives. Full documentation created at `repo-temp/docs/parts/VOXEL_PRIMITIVES.md`.

---

## Voxel Buffer Format

### Structure Layout
```
+0x04: Width (int32)
+0x08: Height (int32)  
+0x0C: Depth (int32)
+0x10: RGB color data (3 bytes/voxel, max 0x1FFFF voxels)
+0x60010: Occupancy bitmap (1 bit/voxel, 64-bit words)
```

### Key Constants (from DAT_ references)
- `DAT_1804e16e8` = 0.5 (color scale factor)
- `DAT_1804e1290` = 1.0 (unit sphere constant)
- `DAT_1804e1fd8` = 2.0 (diameter constant)

### Voxel Index Formula
```c
index = (z * height + y) * width + x
// File: export-batch.c:338322
uVar5 = (*(int*)(param_1 + 8) * z + y) * *(int*)(param_1 + 4) + x;
```

### Bitmap Clear Pattern
```c
// File: export-batch.c:338331-338333
bVar2 = (byte)uVar5 & 0x3f;  // bit position in 64-bit word
puVar1 = (ulonglong*)(param_1 + 0x60010 + (uVar5 >> 6) * 8);
*puVar1 = *puVar1 & (-2L << bVar2 | 0xfffffffffffffffeU >> 0x40 - bVar2);
```

---

## Verified Functions

### 1. FUN_18046c9d0 - Filled Ellipsoid (export-batch.c:338266)
- **Size:** 677 bytes
- **Signature:** `void(grid, gradient, x, y, z, width, height, depth)`
- **Algorithm:** Distance-squared test from ellipsoid center
- **Key line 338317:** `if (fVar18 + fVar3 * fVar3 <= fVar16)` (sphere test)

### 2. FUN_18046cc90 - Beveled Box (export-batch.c:338347)
- **Size:** 890 bytes
- **Algorithm:** Paints only edges where `(x==min||x==max) && (y==min||y==max)`
- **Key line 338397:** Complex edge detection boolean logic

### 3. FUN_18046c690 - Generic Shape (export-batch.c:338166)
- **Size:** 804 bytes
- **Algorithm:** Paints surface/outline, skips interior
- **Key line 338214:** `bVar10 = uVar8 != local_78 && uVar8 != (uint)local_90 || bVar11 && uVar7 != param_3;`

### 4. FUN_18046de90 - Gradient Calculator (export-batch.c:339012)
- **Size:** 599 bytes
- **Gradient struct:** zStart, RGB1, alpha1, zEnd, RGB2, alpha2, noiseFlag (36 bytes)
- **Hash formula line 339038:** `hash = z * 0x26254a26 + y * 0x27d4eb2f + x * 0x165667b1`

### 5. FUN_18046d030 - Rounded/Tapered Ellipsoid (export-batch.c:338449)
- **Size:** 770 bytes
- **Extra param:** taper factor (param_9)
- **Key line 338508:** `fVar3 = fVar23 + (param_9 * iVar10) / fVar15;` (taper scaling)

### 6. FUN_180392c80 - X-axis Mirror (export-batch.c:323241)
- **Size:** 513 bytes
- **Algorithm:** Swaps voxels between x and (width-1-x)
- **Loops line 323340:** `while (uVar21 != iVar4 / 2)` (stops at midpoint)

### 7. FUN_1803908d0 - Finalize Grid (export-stage2.c:129988)
- **Size:** 8934 bytes
- **Sets flag:** `*(param_1 + 0x640b8) = 1` (line 130115)
- **Counts exposed faces per voxel for mesh generation**

### 8. FUN_1801345c0 - Overflow Handler (export-batch.c:97632)
- **Size:** 16 bytes
- **Action:** `std::_Xout_of_range("invalid bitset position")`
- **Trigger:** `voxelIndex > 0x1FFFF`

---

## Additional Primitives Discovered

### FUN_18046d360 - Noise Sphere (export-batch.c:338543)
- **Size:** 2839 bytes
- Complex simplex noise-based shape painter
- Uses thread-local noise tables (line 338651-338708)

### FUN_18046c310 - Cloud Generator (export-batch.c:338027)
- **Size:** 884 bytes
- Calls FUN_18046d360 in loop for particle effects (line 338157)

### FUN_18046eb50 - Color Randomizer (export-batch.c:339412)
- **Size:** 1294 bytes
- Procedural color generation from seed

---

## Color Writing Pattern (all primitives)

```c
// Exact pattern from export-batch.c:338324-338326
lVar4 = (ulonglong)uVar5 * 3;
*(char*)(local_f0 + lVar4) = (char)(int)(fVar9 * local_fc);     // R
*(char*)(local_f0 + 1 + lVar4) = (char)(int)(fVar9 * local_f8); // G
*(char*)(local_f0 + 2 + lVar4) = (char)(int)(fVar9 * local_f4); // B
// where local_f0 = param_1 + 0x10, fVar9 = 0.5
```

---

## Verification Status

| Function | Status | Key Finding |
|----------|--------|-------------|
| FUN_18046c9d0 | ✅ Verified | Filled ellipsoid using dist² test |
| FUN_18046cc90 | ✅ Verified | Beveled box (edges only) |
| FUN_18046c690 | ✅ Verified | Outline/surface painter |
| FUN_18046de90 | ✅ Verified | Z-based gradient + noise hash |
| FUN_18046d030 | ✅ Verified | Tapered ellipsoid with param_9 |
| FUN_180392c80 | ✅ Verified | X-axis mirror (width/2 swaps) |
| FUN_1803908d0 | ✅ Verified | Finalizer, counts exposed faces |
| FUN_1801345c0 | ✅ Verified | Throws out_of_range exception |

**Output file:** `repo-temp/docs/parts/VOXEL_PRIMITIVES.md` (complete documentation)
