# Body Painters Verification - Findings Report

**Date:** 2026-11-28  
**Binary:** cubeworld-avx2.dll (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**Task:** Verify body/torso painter functions against real binary

## Functions Decompiled

| Function | Address | Size | Type |
|----------|---------|------|------|
| FUN_18044ab80 | 0x18044ab80 | 2335 bytes | Base body rasterizer |
| FUN_180443f90 | 0x180443f90 | 24772 bytes | Complex body painter |
| FUN_180481a90 | 0x180481a90 | 3922 bytes | Entity processor (not body painter) |
| FUN_180482a30 | 0x180482a30 | 844 bytes | Vector handler (not body painter) |

**Note:** 180448700, 1804828e0, 180482ba0 did not resolve to separate functions - they may be inlined or inside larger functions.

## Critical Findings

### 1. Voxel Buffer Layout (VERIFIED)

```
Offset 0x00: Reserved (4 bytes)
Offset 0x04: Width (4 bytes) - range 11-13
Offset 0x08: Height (4 bytes) - range 13-17
Offset 0x0C: Depth (4 bytes) - usually 1
Offset 0x10: Voxel data start (3 bytes per voxel: RGB)
Offset 0x60010: Coverage bitmap (0x4000 bytes, 1 bit per voxel)
```

### 2. Voxel Write Pattern (VERIFIED)

From `FUN_18044ab80:92-93` and throughout:
```c
// Index calculation
uint index = (z * height + y) * width + x;

// RGB write (3 consecutive bytes)
*(char*)((longlong)_Dst + index * 3)        = (char)(int)(r * 255.0f);
*(char*)((longlong)param_1 + index * 3 + 0x11) = (char)(int)(g * 255.0f);
*(char*)((longlong)param_1 + index * 3 + 0x12) = (char)(int)(b * 255.0f);

// Bitmap clear (bit = 0 means voxel present)
bVar4 = (byte)index & 0x3f;
_Dst_00[index >> 6] &= (-2L << bVar4 | 0xfffffffffffffffeU >> (0x40 - bVar4));
```

**Max index check:** `if (0x1ffff < index) FUN_1801345c0();` (crash/assert)

### 3. Dimension Hash Formula (VERIFIED)

From `FUN_18044ab80:92-99`:
```c
uVar11 = (param_2 >> 0x10 ^ param_2 ^ 0x3d) * 9;
uVar19 = (uVar11 >> 4 ^ uVar11) * 0x27d4eb2d;
uVar19 = uVar19 >> 0xf ^ uVar19;
uVar32 = uVar19 % 3 + 0xb;  // Width: 11-13

uVar11 = (param_2 + 1 >> 0x10 ^ param_2 + 1 ^ 0x3d) * 9;
uVar11 = (uVar11 >> 4 ^ uVar11) * 0x27d4eb2d;
uVar11 = uVar11 >> 0xf ^ uVar11;
uVar33 = uVar11 % 5 + 0xd;  // Height: 13-17
```

### 4. Hash Constants (ALL VERIFIED)

| Constant | Value | Location |
|----------|-------|----------|
| HASH_MULT_Y | 0x26254A26 | FUN_180443f90:1390 `uVar13 + 0x26254a26` |
| HASH_MULT_X | 0x165667b1 | FUN_180443f90:807 `uVar21 + 0x165667b1` |
| HASH_MULT_Z | 0x27d4eb2f | FUN_180443f90:947 `uVar13 + 0x27d4eb2f` |
| HASH_VOXEL | 0x4bf19f61 | FUN_180443f90:729 `* 0x4bf19f61` |
| HASH_SEED | 0x27d4eb2d | FUN_18044ab80:94 `* 0x27d4eb2d` |

### 5. Noise System (VERIFIED)

From `FUN_180443f90:729-732`:
```c
// Hash chain:
uVar12 = (hash_base >> 0xd ^ hash_base) * 0x4bf19f61;
noise_val = (uVar12 >> 0x10 ^ uVar12) % 999;

// Final noise factor:
fVar75 = DAT_1804e81a4 + DAT_1804e44f8 * (float)noise_val * DAT_1804e16e0;
// = 1.0 + multiplier * noise_val * 0.001
```

### 6. Gradient System (VERIFIED)

From `FUN_180443f90:1341-1375`:
```c
// Gradient state from stack:
local_1c8, fStack_1c4, local_1c0  // Start RGB
local_1b8, fStack_1b4, local_1b0  // End RGB
local_1cc = blend_start (z position)
local_1bc = blend_end (z position)
local_1ac = noise_mode (0 or 1)

// Interpolation:
if (z < blend_start) color = start_color;
else if (z >= blend_end) color = end_color;
else {
    float t = (z - blend_start) / (blend_end - blend_start);
    color = start_color + (end_color - start_color) * t;
}
```

### 7. Sub-painter Calls (VERIFIED)

From `FUN_180443f90:691-693`:
```c
FUN_18046c690(param_1, &local_1cc, 6, 2, 5, 4, 1, 4);
FUN_18046c690(param_1, &local_1cc, 4, 4, 5, 8, 6, 5);
FUN_18046c690(param_1, &local_1cc, 5, 3, 9, 6, 6, 1);
```

### 8. Eye Placement (VERIFIED)

From `FUN_180443f90:2390-2401`:
```c
iVar37 = rand();  // For red variation
iVar34 = rand();  // For green variation
iVar57 = rand();  // For blue variation

fVar70 = (float)(iVar57 % 0x38 + 200);  // R: 200-255
uVar28 = (iVar34 % 100) * DAT_1804e44f4;  // G scaled
uVar45 = (iVar37 % 200) * DAT_1804e44f4;  // B scaled

// Eyes placed at:
// (iVar2 * 9 + 10) * uVar17 + 5  (left eye)
// (iVar2 * 9 + 10) * uVar17 + 10 (right eye)
```

## Implementation Comparison

### Our body_base.cpp vs Binary

| Feature | Our Implementation | Binary | Status |
|---------|-------------------|--------|--------|
| Voxel base offset | param_1 + 4 | param_1 + 0x10 | ⚠️ NEEDS FIX |
| Bitmap offset | coverage_bitmap | param_1 + 0xc002*8 | ⚠️ CHECK |
| Hash constants | Correct | Verified | ✅ OK |
| Dimension formula | Correct | Verified | ✅ OK |
| Noise calculation | Mostly correct | Minor adjustment needed | ⚠️ REVIEW |
| Gradient blend | Correct logic | Verified | ✅ OK |
| Sub-painter call | Missing FUN_18046c690 | Present | ⚠️ ADD |

## Documentation Created

- `C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\repo-temp\docs\parts\BODY_PAINTERS.md`
  - Complete algorithm documentation
  - Voxel buffer structure with exact offsets
  - Species body type mapping (humanoid only in these painters)
  - Dimension calculation formulas
  - Color/gradient system details
  - All hash constants verified

## Next Steps

1. Fix voxel base offset in body_base.cpp
2. Verify bitmap offset calculation
3. Add FUN_18046c690 implementation for region filling
4. Test with known seed values to compare output
