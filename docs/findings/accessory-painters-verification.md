# Accessory Painter Verification - Summary Findings

**Task**: Verify ALL accessory/detail painter functions against real binary
**Binary**: `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)
**Date**: 2026-11-28

## Functions Decompiled and Analyzed

| Function | Address | Size | Verification Status |
|----------|---------|------|---------------------|
| Wings/Fins | `180416850` | 45,269 B | ⚠️ MAJOR GAPS |
| Spikes/Spines | `180422b70` | 28,902 B | ⚠️ GAPS |
| Shell/Armor | `180429e80` | 3,489 B | ❌ WRONG SIGNATURE |
| Markings | `180422ab0` | 189 B | ❌ WRONG SIGNATURE |
| Tail | `18044a230` | 2,358 B | ⚠️ Minor gaps |
| Body Scales | `18043dfe0` | 816 B | ❌ USES RAND() |
| Spots/Stripes | `18043f4a0` | 4,400 B | ⚠️ Pattern logic |
| Gradient Overlay | `18043de10` | 461 B | ✅ Mostly correct |
| Pattern Painter 1 | `180440600` | 3,345 B | ⚠️ Needs review |
| Circular Pattern | `18043c7c0` | 5,648 B | ⚠️ Wrong seed type |
| Claws/Talons | `18044b4f0` | 612 B | ❌ WRONG SIGNATURE |
| Misc Accessories | `18044cca0` | 8,155 B | ⚠️ Complex, needs work |
| Accessories 2 | `18044b760` | 1,167 B | ⚠️ Uses uint64 |

## Critical Discoveries

### 1. Body Scales Uses C `rand()`!
```cpp
// From FUN_18043dfe0 at line 8783:
iVar2 = rand();  // Position randomness
iVar3 = rand();  // Size variation
```
**Impact**: Scale placement is NOT deterministic from creature seed alone!

### 2. Shell and Markings Don't Use Seed
```cpp
// FUN_180429e80 - Shell - seed param_2 is IGNORED
// FUN_180422ab0 - Markings - NO seed parameter at all!
void FUN_180422ab0(undefined8 *param_1, undefined8 *param_2)  // param_2 is color, not seed
```

### 3. Wings Function is 45KB
Our ~300-line implementation cannot match 45,269 bytes of decompiled code.
Missing: bone segments, position brightness, Z-gradients, attachment math.

### 4. Spikes/Accessories2 Use uint64 Seed
```cpp
void FUN_180422b70(undefined8 *param_1, ulonglong param_2, undefined8 *param_3)
void FUN_18044b760(undefined4 *param_1, undefined8 param_2, undefined8 *param_3)
```

### 5. Circular Pattern Uses Signed Int
```cpp
void FUN_18043c7c0(undefined8 *param_1, int param_2, float *param_3)
                                        ^^^ signed, not unsigned!
```

## Hash Function Verified

All functions use identical Wollay hash:
```cpp
uint32_t h = ((seed >> 16) ^ seed ^ 0x3D) * 9;
h = ((h >> 4) ^ h) * 0x27D4EB2D;
return (h >> 15) ^ h;
```

## Magic Values (Type + Dimensions)

| Address | Value | For |
|---------|-------|-----|
| `180513ab0` | `0x1000000010` | Wings |
| `180513b00` | `0x0800000008` | Markings |
| `180513b10` | `0x0E00000007` | Spikes |
| `180513b20` | `0x0D00000007` | Shell |
| `180513d60` | `0x0500000005` | Scales |
| `180513e00` | `0x0B0000000B` | Tail |

## Full Documentation

Complete documentation written to:
`C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\repo-temp\docs\parts\ACCESSORY_PAINTERS.md`

Includes:
- All 13 functions analyzed
- Seed usage patterns
- Species → accessory mapping
- Data section constants
- Implementation gaps
- Recommended fixes
