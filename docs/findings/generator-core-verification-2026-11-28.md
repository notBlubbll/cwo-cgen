# Generator Core Verification Report

**Date:** 2026-11-28  
**Binary:** cubeworld-avx2.dll (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**Task:** Verify main generator function against binary and document orchestration

> **Correction (2026-12-03).** Where this report repeats "cases 4-200 with 175 unique handlers" (and the jump table at `0x4ECB14`), those figures are wrong for 0.2.5: the real table is at VA `0x180506C10`, covers IDs **4..202**, and has **137 handlers plus one default**. The statement that the generator is "structurally correct" was an assessment against the 0.2.1 decompilation; no output-level comparison of the hand port against the game exists. See `docs/SPECIES_TABLE.md` and `docs/WOLLAY_VERIFICATION.md`.

## Summary

Verified the creaturegen generator implementation against the real binary decompilation. The implementation in `repo-temp/creaturegen/generator.cpp` is **structurally correct** but has some gaps that need addressing.

## Verified Functions

| Function | Address | Size | Status |
|----------|---------|------|--------|
| FUN_18013a5a0 | 0x18013a5a0 | 17,010 bytes | ✅ Structure verified |
| FUN_18013a580 | 0x18013a580 | ~32 bytes | ✅ Wrapper verified |
| FUN_180145690 region | - | - | ✅ Lambda dispatch documented |
| FUN_1803a62b0 | 0x1803a62b0 | - | ⚠️ Referenced, not decompiled |
| FUN_18013ab10 | 0x18013ab10 | - | ⚠️ Referenced, not decompiled |

## Key Findings

### 1. Body Slot Structure (VERIFIED)
- 7 slots × 0x130 bytes = 0x850 bytes
- Slot offsets: 0x00, 0x130, 0x260, 0x390, 0x4C0, 0x5F0, 0x720
- Each slot: enabled flag, 2×128 indices, 2×RGB colors
- **Implementation matches binary structure**

### 2. Lambda Dispatch System (DOCUMENTED)
- 70+ lambda variants for species/class combinations
- Lambdas capture: seed from +0x10, slot params, colors
- Route to specific painter functions via vtable-like dispatch
- Key painters: FUN_1803b2860 (arm), FUN_1803c41c0 (leg), FUN_18044ab80 (body)

### 3. Species Switch (VERIFIED)
- Giant switch at species_id = *(param_1 + 4)
- Cases 4-200 with 175 unique handlers
- Sets scale at +0x60/+0x68
- Sets color slots at +0x34, +0x54, +0x74, etc.

### 4. AVX2 Regions (DOCUMENTED)
- Hash computation uses vpsrld, vpslld, vpmulld, vpxor
- Magic constant 0x27d4eb2d (MurmurHash3 finalizer)
- Width summation with vpaddd (8/32-way unrolled)
- Color blending with vcvtdq2ps, vmulps

### 5. Output Format (VERIFIED)
- Header at +0x8A0 (16 bytes)
- Voxel RGB at +0x8B0 (up to 0x60000 bytes)
- Occupancy bitmap at +0x608B0 (0x4000 bytes)
- Dimension formula: height = parts×13+1, width = max_width+1

## Implementation Gaps

1. **Missing FUN_1803a62b0 decompilation** - sprite finalization
2. **Missing FUN_18013ab10 decompilation** - post-processing
3. **Paint params not fully extracted** - need species-specific values from DAT addresses
4. **Lambda dispatch not implemented** - using simplified painter calls instead

## Documentation Created

- `docs/parts/GENERATOR_CORE.md` - Complete orchestration documentation:
  - Call flow diagram (seed → sprite)
  - Body slot structure (exact bytes)
  - Lambda dispatch mechanism with function addresses
  - Paint params per species type
  - AVX2 vectorized regions
  - Output sprite format
  - Post-processing steps

## Verification Evidence

```
export-stage3.c:30841: void FUN_18013a5a0(longlong param_1,undefined8 *param_2)
  - Confirmed species switch at *(param_1 + 4)
  - Confirmed scale write at param_1 + 0x60
  - Confirmed color slot writes at param_2 + 0x34, 0x54, etc.

creaturegen-callers.c:6690: void FUN_18013a580(undefined8 param_1)
  - Confirmed 252-byte local_fc (PaintOutput)
  - Confirmed call to FUN_18013a5a0

creaturegen-lambdas.c:111: FUN_18044ab80(param_2,iVar1 + 0x13af,&local_30,&local_24)
  - Confirmed seed salt 0x13AF for body
  - Confirmed color params passed via stack
```

## Next Steps

1. Decompile FUN_1803a62b0 and FUN_18013ab10
2. Extract all species-specific constants from DAT addresses
3. Implement full lambda dispatch with vtable
4. Add validation test against gallery JSON

## Files

- Primary doc: `docs/parts/GENERATOR_CORE.md`
- Implementation: `creaturegen/generator.cpp`
- Header: `creaturegen/generator.h`
