# Body Scales rand() Analysis

**Function:** `FUN_18043dfe0` (816 bytes)  
**Binary:** cubeworld-avx2.dll (c5c08b24)

## Finding: CONFIRMED NON-DETERMINISTIC

Body Scales uses C `rand()` **without** `srand()` seeding:

```c
// Lines 332017-332018
iVar2 = rand();  // No srand() call before this!
iVar3 = rand();

// Lines 332043, 332048
iVar7 = iVar3 % 2 + 2;   // Results in 2 or 3
iVar2 = iVar2 % 5 + 9;   // Results in 9-13

// Line 332090-332091 - Used in scale drawing
FUN_18043e310(param_1, 2 - iVar3 % 2, iVar7, iVar2, iVar10, uVar4, param_3, &local_48);
FUN_18043e310(param_1, 7, iVar7, iVar2, iVar10, uVar6, param_3, &local_48);
```

## What rand() Controls

| Parameter | Range | Effect |
|-----------|-------|--------|
| `iVar7` | 2-3 | Scale row count or spacing |
| `iVar2 % 5 + 9` | 9-13 | Scale column count or size |
| `2 - iVar3 % 2` | 1-2 | First call variant selector |

## What IS Deterministic (seed-based)

The function ALSO uses the standard appearance hash:

```c
uVar4 = (param_2 >> 0x10 ^ param_2 ^ 0x3d) * 9;
uVar8 = (uVar4 >> 4 ^ uVar4) * 0x27d4eb2d;
uVar8 = uVar8 >> 0xf ^ uVar8;
// ... more hash calculations for uVar4, uVar6, uVar11
```

These control:
- `uVar8 % 3 + 1` → Scale size variant (1-3)
- `uVar4 % 3 + 1` → Secondary scale size
- `uVar11 % 0xf0 + 10` → Color/brightness (10-250)

## Conclusion

**This is a WOLLAY QUIRK, not a bug in our code.**

Scale placement varies per game session because:
1. `rand()` is called without `srand(seed)`
2. The random values control row/column counts
3. The global C runtime rand state is shared

## Options for Our Implementation

### Option A: Match Wollay's behavior (non-deterministic)
```cpp
void paint_body_scales(VoxelBuffer& buf, uint32_t seed, const PaintParams& params) {
    int rand1 = rand();  // Non-deterministic like Wollay
    int rand2 = rand();
    int rows = rand2 % 2 + 2;
    int cols = rand1 % 5 + 9;
    // ... rest uses seed-based hash
}
```

### Option B: Make it deterministic (RECOMMENDED)
```cpp
void paint_body_scales(VoxelBuffer& buf, uint32_t seed, const PaintParams& params) {
    // Use seed-based hash instead of rand()
    uint32_t h1 = appearance_hash(seed + 0x5CA1E5);  // "SCALES" salt
    uint32_t h2 = appearance_hash(seed + 0x5CA1E6);
    int rows = h2 % 2 + 2;
    int cols = h1 % 5 + 9;
    // ... rest unchanged
}
```

### Recommendation

Use **Option B** for CW3 porting - deterministic scales are better for:
- Multiplayer consistency
- Save/load consistency
- Debugging

Document that this differs from Wollay's original (which had session-variable scales).

---

*Verified from decompiled FUN_18043dfe0 at export-batch.c:331985*
