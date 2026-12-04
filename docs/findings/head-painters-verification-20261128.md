# Head/Face Painters Binary Verification Report

**Task:** Verify ALL head/face painter functions against real binary  
**Binary:** `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**Date:** 2026-11-28  
**Analysis Method:** Ghidra decompilation of existing v021 export files

---

## Executive Summary

Verified 6 head/face painter functions totaling 71,723 bytes of decompiled code. Found significant gaps between our implementation and Wollay's binary, particularly in:

1. **Species-specific dispatch logic** - Not in our painters
2. **Baldness rules** - Located in lambda dispatch, not painters
3. **Hair neighbor-checking algorithm** - Missing entirely
4. **Exact seed offset usage** - Several incorrect offsets

---

## Function Verification Table

| Function | Address | Size | Decompiled | Status |
|----------|---------|------|------------|--------|
| HeadStructurePainter | FUN_18042ac30 | 23,491 | ✅ export-stage3.c:149168 | ⚠️ Algorithm differs |
| FaceFeaturesPainter | FUN_1804309d0 | 7,601 | ✅ export-stage2.c:140040 | ✅ Mostly correct |
| EyesMouthPainter | FUN_1804327f0 | 29,794 | ✅ export-stage3.c:151598 | ⚠️ Eye seeds wrong |
| EarsHornsPainter | FUN_180421c20 | 3,687 | ✅ export-batch.c:329322 | ⚠️ Shape calls missing |
| HairPainter | FUN_180439ef0 | 3,661 | ✅ export-batch.c:330384 | ❌ Neighbor check missing |
| SnoutPainter | FUN_18043ad80 | 3,489 | ✅ export-batch.c:330826 | ⚠️ Voxel pattern differs |

---

## Critical Findings

### 1. Seed Offset Table (VERIFIED)

```
Feature          | Seed Offset | Called Function
-----------------|-------------|------------------
Head Structure   | +0          | FUN_18042ac30
Face Features    | +0x3d7      | FUN_1804309d0
Eyes/Mouth       | +0 (internal: 0x15-0x18) | FUN_1804327f0
Hair             | +0xea       | FUN_180439ef0
Snout            | +0xc823     | FUN_18043ad80
Ears             | N/A (color only) | FUN_180421c20
```

**Source:** `creaturegen-lambdas.c` lines 585, 657, 729, 1405, 1469, 1533

### 2. Baldness Logic Location

**NOT in painters.** Baldness decisions are made in the lambda dispatcher that decides whether to invoke the hair painter at all.

```c
// Lambda FUN_180142470 calls FUN_180439ef0
// The 10% / 50% bald logic must be BEFORE this call
```

**Action Required:** Implement in species dispatch layer

### 3. Hair Neighbor Check Algorithm

Binary at `FUN_180439ef0:+0x300` implements:

```c
// Distance threshold (DAT_1804e45bc = 16.0 squared)
for each voxel in hair region:
    // Check 5 neighbors: left, right, front, back, above
    for neighbor in [x-1, x+1, y-1, y+1, z+1]:
        neighbor_color = voxel[neighbor] * 2;  // Double for comparison
        dist² = (r-nr)² + (g-ng)² + (b-nb)²;
        if (dist² < 16.0) skip;  // Too close to existing hair
    // Only paint if all neighbors pass
```

**Our implementation:** Missing entirely

### 4. Eye Seed Offsets

Binary uses internal offsets from body seed:
- `+0x15`: Eye size/style (hash % 3)
- `+0x16`: Expression variant (hash & 1)
- `+0x17`: Pupil position ((hash & 1) | 8)
- `+0x18`: Additional params

**Our implementation:** Uses generic calculations without these offsets

### 5. Noise Constants (VERIFIED)

```c
DAT_1804e16e8 = 0.5          // Color scale (128/255)
DAT_1804e44f8 = 0.14285      // Noise range (~1/7)
DAT_1804e81a4 = 0.9          // Base brightness
DAT_1804e16e0 = 0.001        // Noise amplitude
DAT_1804e45bc = 16.0         // Hair distance threshold (squared)
```

### 6. Mirror Function

`FUN_180392c80` performs X-axis mirror. Called:
- Hair: 50% chance at seed offset 0x2b
- Ears: Always for right ear (param_3 == 1)

**Our implementation:** Mirror function not implemented

---

## Species Color Ranges (VERIFIED)

| Race/2 | Species | R | G | B |
|--------|---------|---|---|---|
| 0-2 | Human/Elf/Dwarf | 200+(h%50) | 150+(h%50) | 150+(h%30) |
| 3 | Goblin | 10+(h%200) | 255 | 10+(h%200) |
| 4,6 | Lizard/Frog | 100+(h%150) | 150+(h%100) | h%250 |
| 5 | Undead | 220+(h%30) | 220+(h%30) | 220+(h%30) |
| 7 | Orc | Same as Human | - | - |

**Intensity multiplier:** `0.5 + (hash3 % 999) / 1000.0 * 0.7`

---

## Helper Function Signatures

```c
// Rounded box (ellipsoid bounded)
FUN_18046c9d0(grid, ctx, x, y, z, w, d, h);

// Beveled box (corners cut)
FUN_18046cc90(grid, ctx, x, y, z, w, d, h);

// Generic shape (edge-aware fill)
FUN_18046c690(grid, ctx, x, y, z, w, d, h);

// Rounded volume with configurable roundness
FUN_18046d030(grid, ctx, x, y, z, w, d, h, roundness);

// Gradient color at position
FUN_18046de90(ctx, rgb_out, x, y, z);

// X-axis mirror
FUN_180392c80(grid);

// Finalize grid
FUN_1803908d0(grid, flag);
```

---

## Implementation Priority

1. **HIGH:** Add hair neighbor check algorithm (affects visual quality)
2. **HIGH:** Implement baldness in species dispatch layer
3. **MEDIUM:** Fix eye seed offsets (0x15-0x18)
4. **MEDIUM:** Add X-axis mirror function
5. **LOW:** Align ear shape FUN_18046c690 calls
6. **LOW:** Match exact voxel patterns in snout

---

## Documentation Created

Full documentation written to:
`C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\repo-temp\docs\parts\HEAD_PAINTERS.md`

Contains:
- Complete decompiled algorithm for each painter
- Species-specific variant table
- Exact seed offset usage
- Implementation gap analysis
- Helper function documentation
