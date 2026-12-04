# PRNG System - Cube World Creature Generation

**Binary**: `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)  
**Region**: 0x13A5A0..0x144D93 (creaturegen lambdas)  
**Primary Function**: `FUN_18044ed00` (creature appearance generator, 2564 bytes)

**Build note (2026-12-03):** the functions and line numbers cited here (`FUN_18044ed00`, `FUN_18013f350`, `FUN_180140dd0`, `FUN_180143ab0`, …, and the `creaturegen-lambdas.c` / `zone-builders.c` / `export-batch.c` exports) are from the **0.2.1** build (`re\v021\cubeworld-avx2.dll`, SHA256 `bc312b1943554c991ac81ae1f4b54b15a734c7ca5295562e2046fddc07b5a3d4`): all 7 addresses cited are function starts in 0.2.1 and none in 0.2.5. The hash algorithm and test vectors below were re-computed on 2026-12-03 and are correct (the same function is in 0.2.5), but the salt list and call-site locations are 0.2.1 and have not been re-checked on 0.2.5. Section 4.1 below is out of date: `prng.h` now carries the correct test vectors.

## 1. Hash Functions

### 1.1 Core Appearance Hash (`appearance_hash`)

**Decompiled from FUN_18044ed00 @ 0x18044ed00:**

```c
// Binary pattern (scalar form, lines 334000-334002):
uVar9 = (param_2 + 2 >> 0x10 ^ param_2 + 2 ^ 0x3d) * 9;
uVar9 = (uVar9 >> 4 ^ uVar9) * 0x27d4eb2d;
uVar9 = uVar9 >> 0xf ^ uVar9;
```

**Our Implementation:**
```cpp
inline constexpr uint32_t appearance_hash(uint32_t x) noexcept {
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}
```

| Step | Operation | Constants |
|------|-----------|-----------|
| 1 | `(x >> 16) ^ x ^ 0x3d` | XOR constant 0x3d (61) |
| 2 | `result * 9` | First multiplier |
| 3 | `(x >> 4) ^ x` | Bit mixing |
| 4 | `result * 0x27d4eb2d` | Second multiply (`0x27d4eb2f`, an xxHash32 prime, minus 2) |
| 5 | `(x >> 15) ^ x` | Final avalanche |

**SIMD Variant (AVX2):**
The binary uses SIMD for parallel hashing. The `* 9` is computed as `x + (x << 3)`:
```c
// Lines 334004-334014:
auVar19 = vpslld_avx(ZEXT416(uVar11),3);    // x << 3
auVar4._0_4_ = uVar11 + auVar19._0_4_;       // x + (x << 3) = x * 9
// ...
auVar4 = vpmulld_avx(auVar19 ^ auVar4, auVar20);  // * 0x27d4eb2d
```

✅ **VERIFIED**: Our implementation matches the binary exactly.

### 1.2 Salted Appearance Hash (`appearance_hash_salted`)

**Decompiled pattern (e.g., FUN_18013f350 @ 0x18013f350):**
```c
// From creaturegen-lambdas.c:250-252
uVar2 = (uVar1 + 2 >> 0x10 ^ uVar1 + 2 ^ 0x3d) * 9;
uVar3 = (uVar2 >> 4 ^ uVar2) * 0x27d4eb2d;
uVar3 = uVar3 >> 0xf ^ uVar3;
```

**Our Implementation:**
```cpp
inline constexpr uint32_t appearance_hash_salted(uint32_t seed, uint32_t salt) noexcept {
    uint32_t x = seed + salt;
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}
```

✅ **VERIFIED**: Salt is added to seed, then same hash function applied.

### 1.3 Position Hash (`position_hash`)

**Decompiled from zone-builders.c:3226-3227:**
```c
uVar14 = (param_6 >> 6) * 0x27d4eb2f + (param_5 >> 6) * 0x165667b1;
uVar14 = (uVar14 >> 0xd ^ uVar14) * 0x4bf19f61;
```

**Our Implementation:**
```cpp
inline constexpr uint32_t position_hash(uint32_t x, uint32_t y) noexcept {
    uint32_t h = (y >> 6) * 0x27d4eb2f + (x >> 6) * 0x165667b1;
    h = ((h >> 13) ^ h) * 0x4bf19f61;
    return h;
}
```

| Constant | Value | Purpose |
|----------|-------|---------|
| 0x165667b1 | X coordinate multiplier | Different from Y for asymmetry |
| 0x27d4eb2f | Y coordinate multiplier | Note: NOT same as 0x27d4eb2d |
| 0x4bf19f61 | Secondary mixer | Final avalanche |

✅ **VERIFIED**: Exact match with decompiled code.

**Note**: The `>> 6` effectively divides coordinates by 64, grouping into 64-unit zones.

---

## 2. Salt Constants Table

### 2.1 Sequential Salts (0-11)

| Salt | Decimal | Usage | Location |
|------|---------|-------|----------|
| 0 | 0 | Base hue | FUN_180140dd0:323 |
| 1 | 1 | Saturation base | FUN_180140dd0:321-322 |
| 2 | 2 | **Dimension calculation** | FUN_18044ed00:334000 |
| 3 | 3 | Scale factor (0.5-1.2) | FUN_18013f350:253-255 |
| 4 | 4 | Hue offset (0-80) | FUN_18044ed00:334057 |
| 5 | 5 | Lightness A (80-130) | FUN_18044ed00:334065-67 |
| 6 | 6 | Lightness B (200-250) | FUN_18044ed00:334061-63 |
| 7 | 7 | Noise seed 0 | FUN_18044ed00:334093-94 |
| 8 | 8 | Noise seed 1 | FUN_18044ed00:334095-96 |
| 9 | 9 | Noise seed 2 | FUN_18044ed00:334097-98 |
| 10 | 10 | Noise seed 3 | FUN_18044ed00:334099-100 |
| 11 (0xb) | 11 | **Ring count** (3-6) | FUN_18044ed00:334105-107 |

### 2.2 Magic Salts (Specific Purposes)

| Salt | Hex | Decimal | Usage | Location |
|------|-----|---------|-------|----------|
| PART_21 | 0x15 | 21 | Extended part index | FUN_18044ed00:334110 |
| RING_INCREMENT | 0x19 | 25 | Ring generation step | FUN_18044ed00:334210 |
| SPRITE_ID | 0xea | 234 | Sprite/icon selection | FUN_180143ab0:111, FUN_180144090:1341 |
| FEATURE_A | 0xdf | 223 | Feature toggle | zone-builders.c:3240 |
| RING_BASE | 0x15a | 346 | Ring generation base | FUN_18044ed00:334110 |
| FEATURE_B | 0x2c4 | 708 | Feature toggle | zone-builders.c:3237 |
| DECORATION | 0x2668 | 9832 | Decoration selection | FUN_180142600:1469 |
| VARIANT_B | 0x13af | 5039 | Variant selection | FUN_1801437f0:111 |
| FEATURE_C | 0x20b3 | 8371 | Feature toggle | export-batch.c:68852 |
| VARIANT_A | 0xc823 | 51235 | Variant selection | FUN_180142600:1469 |
| VOXEL_COLOR_A | 0x18014 | 98324 | Voxel coloring | FUN_1801437f0:67, FUN_180143ab0:1115 |
| LIGHTNESS | 0x18077 | 98423 | Lightness calculation | FUN_1801437f0:34 |
| VOXEL_COLOR_B | 0x82806 | 534534 | Voxel coloring | FUN_1801437f0:69-70 |

### 2.3 Vectorized Salts (AVX2 Parallel Hashing)

Found in creaturegen-lambdas.c where 4 hashes are computed simultaneously:
```c
// FUN_1801437f0:28-32
auVar13._0_4_ = iVar1 + 0x929;      // 2345
auVar13._4_4_ = iVar1 + 0x5831;     // 22577
auVar13._8_4_ = iVar1;              // 0
auVar13._12_4_ = iVar1;             // 0
```

| Salt | Hex | Decimal | Context |
|------|-----|---------|---------|
| Vec[0] | 0x929 | 2345 | Color component 0 |
| Vec[1] | 0x5831 | 22577 | Color component 1 |
| Vec[2] | 0x120f2c2a | 302492714 | Hue variation |
| Vec[3] | 0x1eebe6e | 32300654 | Saturation variation |

---

## 3. Test Vectors

### 3.1 Appearance Hash

| Input | Output | Notes |
|-------|--------|-------|
| `appearance_hash(0)` | `0xc0a9496a` | Zero input |
| `appearance_hash(1)` | `0x27922c9d` | Minimal change |
| `appearance_hash(0x12345678)` | `0x45adcdd4` | Generic |
| `appearance_hash(0xDEADBEEF)` | `0x572e7c2d` | High bits |

### 3.2 Salted Appearance Hash

| Seed | Salt | Output |
|------|------|--------|
| 0 | 2 | `0xc6793575` |
| 0 | 3 | `0x87d06fbe` |
| 0x1000 | 0xea | `0xd7950142` |
| 0x1000 | 0x13af | `0xc2f4ac4a` |

### 3.3 Position Hash

| X | Y | Output |
|---|---|--------|
| 0 | 0 | `0x00000000` |
| 64 | 64 | `0xa9f28f7a` |
| 128 | 256 | `0x1013a9fd` |

### 3.4 Derived Values (seed = 0x1234)

| Calculation | Salt | Hash | Modulo | Result |
|-------------|------|------|--------|--------|
| Dimension base | 2 | 0x76b80650 | % 5 | 3 |
| Dimension width | - | - | base*2+13 | 19 |
| Ring count | 11 | 0xa9c13277 | (hash&3)+3 | 6 |
| Noise[0] | 7 | - | % 100000 | 59816 |
| Noise[1] | 8 | - | % 100000 | 60587 |
| Noise[2] | 9 | - | % 100000 | 57989 |
| Noise[3] | 10 | - | % 100000 | 80023 |

---

## 4. Gaps and Issues

### 4.1 ✅ Test vectors in `prng.h` are now correct (resolved)

An earlier revision of this section reported that the test vectors in `prng.h` were wrong. Re-checked on 2026-12-03: `creaturegen/prng.h` now carries the correct values, and every one of them was re-computed and matches:
```cpp
// Current values in prng.h (all re-computed and confirmed):
 * appearance_hash(0)          = 0xc0a9496a
 * appearance_hash(1)          = 0x27922c9d
 * appearance_hash(0x12345678) = 0x45adcdd4
 * appearance_hash(0xDEADBEEF) = 0x572e7c2d
 * appearance_hash_salted(0, 2)       = 0xc6793575
 * appearance_hash_salted(0, 3)       = 0x87d06fbe
 * appearance_hash_salted(0x1000, 0xea) = 0xd7950142
 * position_hash(64, 64)   = 0xa9f28f7a
 * position_hash(128, 256) = 0x1013a9fd
```
The derived-value table in §3.4 (seed `0x1234`) was re-computed as well and is correct.

### 4.2 ⚠️ Missing Salt Constants

The following salts found in decompiled code are NOT in prng.h namespace:

| Salt | Hex | Usage |
|------|-----|-------|
| 0x929 | 2345 | Vectorized color[0] |
| 0x5831 | 22577 | Vectorized color[1] |
| 0x18077 | 98423 | Lightness calculation |
| 0x3d7 | 983 | Creature type offset |
| 0x343 | 835 | Unknown |
| 0x157 | 343 | Unknown |

### 4.3 ✅ position_hash_3d — VERIFIED (was speculative until 2026-12-04)

The `position_hash_3d` function in `prng.h` used a speculative implementation; it is now the real 0.2.5 form (verified 2026-12-04). Real 0.2.5 code (`FUN_180483da0` / `FUN_180438a80`):
```cpp
uVar = param_z * 0x26254a26 + param_y * 0x27d4eb2f + param_x * 0x165667b1;
uVar = (uVar >> 0xd ^ uVar) * 0x4bf19f61;
```

Evidence: `.opencode-findings/cwo-cgen-prng-leftovers-2026-12-04.md` §2. The three constants and the mixer were confirmed by a byte-level scan; the only two sites where all four constants occur together are `0x1803e9c16` and `0x18043a7b4`. `position_hash`'s `>> 6` zone form was verified at the same time against `FUN_1800fd5b0` (`shr ..6` on both axes, `(y>>6)*0x27d4eb2f + (x>>6)*0x165667b1`, `((h>>13)^h)*0x4bf19f61`); the caller applies the final `(h>>16)^h % 100000` itself, so the port correctly returns the intermediate state.

**Status**: No direct evidence in decompiled code for 3D position hash. The 2D version is verified, but the Z combination method is assumed.

### 4.4 ✅ Verified Correct

| Item | Status |
|------|--------|
| `appearance_hash()` constants (0x3d, 9, 0x27d4eb2d) | ✅ Exact match |
| `appearance_hash_salted()` salt addition | ✅ Exact match |
| `position_hash()` constants (0x165667b1, 0x27d4eb2f, 0x4bf19f61) | ✅ Exact match |
| Dimension calculation (salt=2, %5, *2+13) | ✅ Verified |
| Ring count (salt=11, &3, +3) | ✅ Verified |
| Noise seeds (salt=7-10, %100000) | ✅ Verified |

---

## 5. Additional Hash Variants Found

### 5.1 Position Hash with Additional XOR

In zone-builders.c:3228, position hash output is combined with zone data:
```c
uStack_15c = uVar14 >> 0x10 ^ *(byte *)(param_4 + 0x16 + lVar1 * 0x18) ^ uVar14;
```
This is a secondary mixing step, not part of the core hash.

### 5.2 Position Hash with Zone Offsets

Found in zone-builders.c with various additive constants:
```c
// line 1344
uVar15 = (auStack_3b4[0] + (int)local_3b8) * 0x27d4eb2f + local_39c * 0x165667b1 + 0x4fef216e;

// line 2334
uVar26 = ... + 0x552eaa91;

// line 4930
uVar4 = param_5 * 0x165667b1 + param_6 * 0x27d4eb2f + 0xd8d42aab;
```
These additive constants (0x4fef216e, 0x552eaa91, 0xd8d42aab) are zone-specific salts.

### 5.3 xxHash-style Seeds

Found in export-batch.c lines 320646-320956:
```c
uVar15 = (param_4 + 0x9e3779b9 >> 0x10 ^ param_4 + 0x9e3779b9 ^ 0x3d) * 9;
uVar15 = (param_4 + 0x85ebca6b >> 0x10 ^ ...
uVar4 = (uVar4 + 0xc2b2ae35 >> 0x10 ^ ...
uVar4 = (uVar4 + 0x27d4eb2f >> 0x10 ^ ...
uVar4 = (uVar4 + 0x165667b1 >> 0x10 ^ ...
```

These are xxHash32 prime constants used for multi-round hashing:
| Constant | Name |
|----------|------|
| 0x9e3779b9 | PRIME32_1 (PHI) |
| 0x85ebca6b | PRIME32_2 |
| 0xc2b2ae35 | PRIME32_3 |
| 0x27d4eb2f | Used in position_hash |
| 0x165667b1 | Used in position_hash |

---

## 6. Recommended Fixes

### 6.1 Test vectors (done)

The vectors in `creaturegen/prng.h` were replaced with the correct values (see §4.1). The block below is what they should read; it matches the current file.

```cpp
/**
 * @brief Verify PRNG implementation against known game values
 *
 * Test vectors verified against cubeworld-avx2.dll:
 *
 * appearance_hash(0) = 0xc0a9496a
 * appearance_hash(1) = 0x27922c9d
 * appearance_hash(0x12345678) = 0x45adcdd4
 * appearance_hash(0xDEADBEEF) = 0x572e7c2d
 *
 * appearance_hash_salted(0, 2) = 0xc6793575
 * appearance_hash_salted(0x1000, 0xea) = 0xd7950142
 *
 * position_hash(0, 0) = 0x00000000
 * position_hash(64, 64) = 0xa9f28f7a
 * position_hash(128, 256) = 0x1013a9fd
 *
 * @return true if all tests pass
 */
```

### 6.2 Add Missing Salt Constants

Add to `namespace salt`:
```cpp
// Vectorized color salts
constexpr uint32_t COLOR_VEC_0    = 0x929;    // 2345 - Color component 0
constexpr uint32_t COLOR_VEC_1    = 0x5831;   // 22577 - Color component 1

// Additional discovery
constexpr uint32_t LIGHTNESS_ALT  = 0x18077;  // 98423 - Alternate lightness
constexpr uint32_t CREATURE_TYPE  = 0x3d7;    // 983 - Creature type offset
```

### 6.3 Mark Speculative Code

Add `// SPECULATIVE` comment to `position_hash_3d`:
```cpp
/**
 * @brief Extended position hash with Z coordinate
 * 
 * @warning SPECULATIVE: No direct evidence in decompiled code.
 * The Z combination method is assumed based on common patterns.
 */
```

---

## 7. Summary

| Component | Status | Notes |
|-----------|--------|-------|
| Core hash algorithm | ✅ **CONFIRMED IN 0.2.5** | The same scalar mix appears in the decompiled 0.2.5 painters; test vectors re-computed |
| Hash constants | ✅ **CONFIRMED IN 0.2.5** | `0x3d`, `9`, `0x27d4eb2d` seen in 0.2.5 code; the position-hash constants below are from the 0.2.1 notes |
| Sequential salts (0-11) | ?? **0.2.1 only** | Taken from the 0.2.1 lambdas; the 0.2.5 oracle shows different salts for some uses (baldness uses detail + 7, the undead angry bit **body + 4**, see below) |
| Magic salts | ⚠️ **0.2.1 only, incomplete** | Not re-checked on 0.2.5 |
| Test vectors | ✅ **CORRECT** | `prng.h` now matches the re-computed values |
| position_hash_3d | ✅ **VERIFIED** (2026-12-04) | `z*0x26254a26 + y*0x27d4eb2f + x*0x165667b1`, prng-leftovers §2 |
| SIMD equivalence | ✅ **VERIFIED** | x*9 = x+(x<<3) |

**Overall Assessment**: The hash function and its test vectors are correct. The salt tables describe the 0.2.1 build and have not been re-checked on 0.2.5. `position_hash_3d` is verified (2026-12-04).
