# PRNG Verification Report

**Task**: Verify PRNG implementation against Cube World binary  
**Binary**: `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**Date**: 2026-11-28

## Summary

| Component | Status |
|-----------|--------|
| Core `appearance_hash()` | ✅ **EXACT MATCH** |
| Core `appearance_hash_salted()` | ✅ **EXACT MATCH** |
| Core `position_hash()` | ✅ **EXACT MATCH** — verified 2026-12-04 against `FUN_1800fd5b0` (`shr ..6` on both axes) |
| Test vectors in prng.h | ❌ **WRONG - NEED FIX** |
| Salt constant table | ⚠️ **INCOMPLETE - 6 missing** |
| `position_hash_3d()` | ✅ **VERIFIED / FIXED** 2026-12-04 — `z*0x26254a26 + y*0x27d4eb2f + x*0x165667b1` |

## Critical Findings

### 1. ❌ WRONG Test Vectors (prng.h:340-351)

Current (WRONG):
```
appearance_hash(0) = 0x34d1b9c9
appearance_hash(1) = 0x9f2e38a7
```

Correct:
```
appearance_hash(0) = 0xc0a9496a
appearance_hash(1) = 0x27922c9d
```

### 2. ✅ Core Hash Algorithm VERIFIED

Decompiled from FUN_18044ed00 @ 0x18044ed00:
```c
x = ((x >> 16) ^ x ^ 0x3d) * 9;
x = ((x >> 4) ^ x) * 0x27d4eb2d;
x = (x >> 15) ^ x;
```
Our implementation: **EXACT MATCH**

### 3. ✅ Position Hash VERIFIED

Decompiled from zone-builders.c:3226-3227:
```c
h = (y >> 6) * 0x27d4eb2f + (x >> 6) * 0x165667b1;
h = ((h >> 13) ^ h) * 0x4bf19f61;
```
Our implementation: **EXACT MATCH**

### 4. ⚠️ Missing Salt Constants

| Salt | Hex | Usage |
|------|-----|-------|
| COLOR_VEC_0 | 0x929 | Vectorized color[0] |
| COLOR_VEC_1 | 0x5831 | Vectorized color[1] |
| LIGHTNESS_ALT | 0x18077 | Lightness calculation |
| CREATURE_TYPE | 0x3d7 | Creature type offset |
| 0x343 | 835 | Unknown |
| 0x157 | 343 | Unknown |

## Verification Test Vectors

```python
appearance_hash(0) = 0xc0a9496a
appearance_hash(1) = 0x27922c9d
appearance_hash(0x12345678) = 0x45adcdd4
appearance_hash(0xDEADBEEF) = 0x572e7c2d

appearance_hash_salted(0, 2) = 0xc6793575
appearance_hash_salted(0x1000, 0xea) = 0xd7950142

position_hash(0, 0) = 0x00000000
position_hash(64, 64) = 0xa9f28f7a
position_hash(128, 256) = 0x1013a9fd
```

## Full Documentation

Created: `C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\repo-temp\docs\parts\PRNG_SYSTEM.md`

Contains:
- Side-by-side decompiled vs implementation comparison
- Complete salt constant table with file:line references  
- All hash variants found in creaturegen region
- xxHash-style prime constants discovered
- Recommended fixes with exact code

## Files Modified/Created

1. `repo-temp/docs/parts/PRNG_SYSTEM.md` - Full documentation
2. `verify_prng.py` - Test vector generator (temp)

## Action Items

1. **Fix test vectors** in prng.h lines 340-351
2. **Add missing salts** to namespace (6 entries)
3. ~~**Mark position_hash_3d** as speculative~~ **DONE 2026-12-04** — replaced with the real 3-D form (z*0x26254a26 + y*0x27d4eb2f + x*0x165667b1); see .opencode-findings/cwo-cgen-prng-leftovers-2026-12-04.md
