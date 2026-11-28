# Creaturegen Generator Reverse Engineering

## Overview

Reverse engineered the main creature generation functions from `cubeworld-avx2.dll`:

| Function | Address | Size | Purpose |
|----------|---------|------|---------|
| `FUN_18013a5a0` | 0x18013a5a0 | ~17KB | Main generator - processes body parts, renders voxel sprite |
| `FUN_18013a580` | 0x18013a580 | ~32 bytes | Normalizer wrapper - creates temp buffer, calls generator |

## Namespace

From demangled vtable symbols:
```
plasma::creaturegen::generator(struct plasma::creaturegen::parameters const &)
plasma::sprite
```

## Key Structures

### CreatureParams (Input: 0x718 bytes, extends for output)

**Body Part Slots (7 × 0x130 = 0x850 bytes)**

Each slot at offsets: 0x00, 0x130, 0x260, 0x390, 0x4C0, 0x5F0, 0x720

| Offset | Type | Field |
|--------|------|-------|
| +0x00 | uint8 | enabled (1 = active) |
| +0x08 | uint8[128] | front_indices (voxel data indices) |
| +0x88 | int64 | front_count |
| +0x90 | uint8[128] | back_indices (voxel data indices) |
| +0x110 | int64 | back_count |
| +0x118 | float | color_r (primary) |
| +0x11C | float | color_g (primary) |
| +0x120 | float | color_b (primary) |
| +0x124 | float | color2_r (secondary) |
| +0x128 | float | color2_g (secondary) |
| +0x12C | float | color2_b (secondary) |

**Control Fields**

| Offset | Type | Field |
|--------|------|-------|
| +0x850 | uint8 | generation_needed (1 = needs generation) |
| +0x851 | uint8 | output_valid |

**Output Area (starts at +0x8A0)**

| Offset | Type | Field |
|--------|------|-------|
| +0x8A0 | uint32×4 | sprite header |
| +0x8A4 | uint32 | sprite height |
| +0x8A8 | uint32 | sprite width |
| +0x8AC | uint8 | valid flag |
| +0x8B0 | RGB×N | voxel data (up to 0x60000 bytes) |
| +0x608B0 | uint64×0x800 | occupancy bitmap (0x4000 bytes) |

### PaintOutput (252 bytes)

Temporary buffer created on stack by normalize(). Passed to generator() then discarded.

## Global Lookup Tables

| Address | Purpose |
|---------|---------|
| DAT_18061cdec | Atlas dimension X |
| DAT_18061cdf0 | Sprite count |
| DAT_18061cdf4 | Cell width |
| DAT_18061cdf8 | Cell height |
| DAT_18061cdfc | Voxel width table (256 × uint32) |
| DAT_18061d1fc | Voxel offset table (256 × uint32) |
| DAT_1805dcdec | Color atlas (ARGB pixels) |

## Algorithm

### Width Computation (SIMD vectorized)

```
width_sum = Σ width_table[indices[i]] for i in 0..count
```

Uses AVX2 `vpaddd_avx2` for 8/32-way parallel summation.

### Dimension Calculation

```
sprite_height = (active_parts × 13) + 1
sprite_width = max_part_width + 1

Constraint: height × width < 0x20001
```

### Rendering Loop

For each enabled body part:
1. Compute atlas coordinates from offset_table
2. For each voxel index in front/back layers:
   - Sample color from atlas (DAT_1805dcdec)
   - Apply color scaling if custom (when offset == index)
   - Write RGB to output buffer
   - Clear occupancy bit

Color clamping: values < 3 are clamped to 2 (prevents transparency issues).

## Species Types (from race table)

Mapped via switch statement on species_id (param_1[+0x04]):

| ID | Species | ID | Species |
|----|---------|----|---------|
| 0-1 | ELF | 2-3 | HUMAN |
| 4-5 | DWARF | 6-7 | GOBLIN |
| 8-9 | LIZARDMAN | 10-11 | UNDEAD |
| 12-13 | FROGMAN | 14-15 | ORC |
| 16 | ZOMBIE | 17-20 | SLIMES |
| 21 | HEDGEHOG | 22 | HORNET |
| 25 | TROLL | 26 | OGRE |
| ... | (continues to ~200) | |

## Lambda Dispatch (FUN_180145690)

Creates painter lambdas based on species/class:
- Species determines base body structure
- Class (at param_2[+0x01]) selects armor/weapon variation
- 70+ lambda variants for different combinations

## Files Created

- `C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\creaturegen\generator.h`
- `C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\creaturegen\generator.cpp`

## Related Functions

- `FUN_1803a62b0` - Sprite validation/finalization
- `FUN_18013ab10` - Post-processing (normal maps/lighting)
- `FUN_180145690` - Lambda painter dispatch
- `FUN_180146220` - Scale/dimension computation

## Source Evidence

Decompilation from Ghidra 11.4.3 on `cubeworld-avx2.dll`:
- `creaturegen-callers.c:6688-6697` - normalize() wrapper
- `decomp-creaturegen1.log` - lambda dispatch details
- `race-table.log` - species enumeration
