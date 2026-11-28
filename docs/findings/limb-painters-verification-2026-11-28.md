# Limb Painters Verification Report

**Date:** 2026-11-28  
**Binary:** cubeworld-avx2.dll (c5c08b24)  
**Task:** Verify ALL limb painter functions against real binary

---

## Summary

Verified 8 limb painter functions from decompiled binary against our implementation in `creaturegen/painters/limbs.cpp`. **Multiple significant gaps identified.**

---

## Functions Verified

| Function | Size | Decompiled Location | Status |
|----------|------|---------------------|--------|
| FUN_18043bb30 (Joint) | 261 B | export-batch.c:331445 | ✅ Mostly correct |
| FUN_1803b2860 (Arm) | 11,382 B | export-stage2.c:137358 | ⚠️ Partial |
| FUN_1803c41c0 (Upper Leg) | 54,503 B | export-stage3.c:107322 | ⚠️ Partial |
| FUN_1803d6360 (Lower Leg) | 81,567 B | export-stage3.c:115132 | ❌ Severely simplified |
| FUN_1803ea5b0 (Foot) | 47,163 B | export-stage3.c:123303 | ⚠️ Missing toe logic |
| FUN_1803b7e60 (Hand) | 44,727 B | export-stage3.c:103119 | ⚠️ Missing mode 2 |
| FUN_1803f6560 (Forearm) | 59,402 B | export-stage3.c:128383 | ⚠️ Partial |
| FUN_18040aa20 (Tail) | 47,881 B | export-stage3.c:136474 | ⚠️ Color shift approximate |

---

## Critical Findings

### 1. Hash Function (VERIFIED ✅)
Our hash implementation matches binary exactly:
```c
x = ((x >> 16) ^ x ^ 0x3d) * 9;
x = ((x >> 4) ^ x) * 0x27d4eb2d;
x = (x >> 15) ^ x;
```
Constants from: DAT_1804e78a0 (0x3d), DAT_1804e78a4 (0x27d4eb2d)

### 2. Buffer Structure (VERIFIED ✅)
- Header at +0x00 (16 bytes)
- Voxels at +0x10 (0x60000 bytes)
- Mask at +0x60010 (0x4000 bytes)
- Mask bit clear = voxel occupied

### 3. Joint Connector (VERIFIED ✅)
Simplest function - our implementation correct:
- Header: 0x0400000005, 0x0000000006 (5×6×4)
- Calls FUN_18046cc90 for solid box fill
- Calls FUN_1803908d0 for finalization

### 4. Lower Leg Painter (GAP ❌)
**Most complex function (81KB)** - our version severely simplified.

Binary has:
- Multi-layer iteration at offsets 5, 0x16d, 0x2d5, 0x43d, 0x5a5, 0x70d, 0x875, 0x9dd
- Boundary conditions: `uVar65 != 9 - uVar19`, etc.
- Progressive width at each layer: `uVar51 * 0x12 + 0x90 != (int)lVar59`

Our version:
- Simple linear taper
- Missing layer-specific logic
- Missing boundary skipping

### 5. Hand Painter Mode 2 (GAP ⚠️)
Binary code at export-stage3.c:103325:
```c
if (param_6 == 2) {
    local_340 = DAT_1804e4538;    // 10.0f
    fVar82 = DAT_1804e4538;       // 10.0f
    fVar85 = DAT_1804e4768;       // 230.0f
}
```
Our implementation ignores this special finger mode.

### 6. Tail Color Shift (GAP ⚠️)
Binary code at export-stage3.c:136661:
```c
if ((uVar22 >> 0xf ^ uVar22) * -0x55555555 < 0x55555556) {
    local_14c = local_14c + DAT_1804e4538;    // R += 10
    fVar124 = fVar124 + DAT_1804e4538;        // G += 10
    local_150 = local_150 + DAT_1804e4530;    // B += -20
}
```
Check: `(hash * 0xAAAAAAABU) < 0x55555556` (approx 1/3 chance)

### 7. Foot Toe Generation (GAP ⚠️)
Binary uses scaling factors from data segment:
- DAT_180513a00: X scale
- UNK_180513a04: Y scale
- UNK_180513a08: Z scale
- UNK_180513a0c: W scale (unused?)

Our implementation uses hardcoded 0.8f multiplier.

---

## Lambda Dispatch Chain (VERIFIED ✅)

From creaturegen-invokes.txt:
```
[00] Arm (left)      → [01] Joint → [02] Scale → [03] Connector
[04] Arm (right)     → [05] Upper Leg ...
[09] Lower Leg       → [10] Joint ...
[13] Foot            → [14] Joint ...
[17] Hand            → [18] Joint ...
[21] Forearm         → [22] Joint ...
[25] Tail            → [26] Joint
```

Right arm uses flags=0x82 (confirmed in binary at lambda[04]).

---

## Header Dimension Constants (VERIFIED ✅)

| Part | Address | Width×Depth | Height |
|------|---------|-------------|--------|
| Arm | DAT_180513930 | 18×12 | 18 |
| Upper Leg | DAT_1805139d0 | 22×18 | 18 |
| Lower Leg | DAT_180513930 | 18×12 | 18 |
| Foot | DAT_180513a10 | 24×20 | 18 |
| Hand | DAT_180513930 | 18×12 | 18 |
| Forearm | DAT_180513a30 | 18×12 | 18 |
| Tail | DAT_180513a50 | 18×12 | 16 |
| Joint | DAT_180513c00 | 5×4 | 6 |

---

## Attachment Point Formulas

**Arm:** offset from hash(seed,2) % 50 / 50.0f, slight outward rotation
**Leg:** offset from hash(seed,1) % 30 / 30.0f, slight outward rotation
**Tail:** fixed position, rotation from hash(seed,1) % 10 / 50.0f

---

## Species Limb Configurations

Based on SPECIES_TABLE.md and lambda dispatch:
- **Bipeds (IDs 0-15):** 2 arms + 2 legs + optional tail
- **Quadrupeds:** 4 legs (using leg painters) + tail
- **Fish/Snakes:** No limb painters, tail only
- **Birds:** Modified arm painters for wings

---

## Recommended Fixes

### Priority 1: Lower Leg Painter
Rewrite to match binary's multi-layer structure with:
- Layer-specific voxel offsets
- Boundary condition checks
- Progressive taper per layer

### Priority 2: Hand Mode 2
Add special case for param_6 == 2:
```cpp
if (fingerMode == 2) {
    colorR = 10.0f;   // DAT_1804e4538
    colorG = 10.0f;
    colorB = 230.0f;  // DAT_1804e4768
}
```

### Priority 3: Tail Color Shift
Implement proper check:
```cpp
if ((hash * 0xAAAAAAABU) < 0x55555556U) {
    color.r += 10.0f;
    color.g += 10.0f;
    color.b -= 20.0f;
}
```

### Priority 4: Foot Scaling
Extract exact scale factors from DAT_180513a00..0c segment.

---

## Documentation Generated

Full documentation written to:
`CWO-BUILD/repo-temp/docs/parts/LIMB_PAINTERS.md`

Contains:
- Complete algorithm for each limb type
- Attachment point formulas (estimated)
- Species limb configuration table
- Joint hierarchy diagram
- Implementation gaps list
- Data segment references

---

## References

- `CWO/re/v021/full/export-stage2.c:137358` (Arm)
- `CWO/re/v021/full/export-stage3.c:103119` (Hand)
- `CWO/re/v021/full/export-stage3.c:107322` (Upper Leg)
- `CWO/re/v021/full/export-stage3.c:115132` (Lower Leg)
- `CWO/re/v021/full/export-stage3.c:123303` (Foot)
- `CWO/re/v021/full/export-stage3.c:128383` (Forearm)
- `CWO/re/v021/full/export-stage3.c:136474` (Tail)
- `CWO/re/v021/full/export-batch.c:331445` (Joint)
- `CWO/re/v021/creaturegen-invokes.txt` (Lambda chain)
