# Cube World Limb and Appendage Painters - Reverse Engineering Analysis

## Overview

Reverse-engineered the limb painter functions from `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash) in the region `0x180416850..0x18044CCA0`.

## Functions Analyzed

| Address | Size | Lambda | Purpose | C++ Function |
|---------|------|--------|---------|--------------|
| FUN_1803b2860 | 11,382 bytes | [00], [04] | Arm/shoulder painter | `paintArm()` |
| FUN_18043bb30 | 261 bytes | [01],[06],[10],[14],[18],[22],[26] | Joint connector stub | `paintJointConnector()` |
| FUN_1803c41c0 | 54,503 bytes | [05] | Upper leg/thigh painter | `paintUpperLeg()` |
| FUN_1803d6360 | 81,567 bytes | [09] | Lower leg/shin painter | `paintLowerLeg()` |
| FUN_1803ea5b0 | 47,163 bytes | [13] | Foot structure painter | `paintFoot()` |
| FUN_1803b7e60 | 44,727 bytes | [17] | Hand structure painter | `paintHand()` |
| FUN_1803f6560 | 59,402 bytes | [21] | Forearm painter | `paintForearm()` |
| FUN_18040aa20 | 47,881 bytes | [25] | Tail/appendage painter | `paintTail()` |

## Key Patterns Identified

### 1. Buffer Structure (All Painters)
```
+0x00:    Header (16 bytes) - width, depth, height as uint32
+0x10:    Voxel data (varies by size) - RGB triples
+0x60010: Mask bitmap (0x4000 bytes) - bit clear = voxel occupied
```

### 2. Hash Function (MurmurHash3-style finalizer)
```cpp
uint32_t appearanceHash(uint32_t x) {
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    return (x >> 15) ^ x;
}
```

### 3. Position Hash Constants
- X multiplier: `0x165667b1`
- Y multiplier: `0x27d4eb2f`
- Secondary mixer: `0x4bf19f61`

### 4. Color Scaling
- Color scale factor: `255.0f` (DAT_1804e16e8)
- Brightness variation: `0.08f + (hash % 999) * 0.001f * 0.14285f`

### 5. Arm Painter (FUN_1803b2860) Structure
- Grid: 18x18x12 voxels
- Buffer size: `0x4380` bytes for voxels
- Called twice with mirror flag for left/right
- Flags: `0x82` indicates right side
- Gradient positions: 4-13 (DAT_180513940..180513980)

### 6. Joint Connector (FUN_18043bb30)
- Minimal 5x6x4 geometry
- Called after each major limb painter
- Simple pass-through coloring from parent limb

### 7. Upper Leg (FUN_1803c41c0) Structure
- Buffer size: `0x5388` bytes
- Side parameter (0=left, 1=right)
- Tapered from hip to knee
- Uses FUN_18046c690 for box primitives

### 8. Attachment Point Calculation
Each limb has calculated attachment points based on body seed:
```cpp
AttachmentPoint getArmAttachment(uint32_t bodySeed, bool isRight) {
    uint32_t h = hashSalted(bodySeed, 2);
    float offset = (h % 50) / 50.0f;
    // Position relative to body center
    pt.x = isRight ? 8.0f : -8.0f;
    pt.z = 10.0f + offset * 2.0f;
}
```

## Output Files Created

1. `creaturegen/painters/limbs.h` - Header with:
   - All limb painter function declarations
   - `AttachmentPoint` structure
   - `LimbColor` utility class
   - `LimbPaintContext` for gradient/noise handling
   - `LimbGenerator` orchestrator class
   - Dimension constants in `LimbDim` namespace

2. `creaturegen/painters/limbs.cpp` - Implementation with:
   - All 8 painter functions
   - Attachment point calculators
   - Proportion generators
   - Helper functions (`fillLimbBox`, `finalizeLimbBuffer`)
   - `LimbGenerator::generate()` for complete limb sets

## Data Segment References

| Address | Value | Purpose |
|---------|-------|---------|
| DAT_180513930 | 0x00000012 | Arm width (18) |
| DAT_180513c00 | 0x00000005 | Joint width (5) |
| DAT_1805139d0 | 0x00000016 | Upper leg dimension |
| DAT_180513a50 | 0x00000012 | Tail width |
| DAT_1804e16e8 | 255.0f | Color scale |
| DAT_1804e4e84 | 13.0f | Dimension scale |
| DAT_180513940..980 | 1.0f | Gradient scales |

## Lambda Invocation Pattern

From `creaturegen-invokes.txt`:
```
lambda[00]: FUN_1803b2860  # Left arm
lambda[01]: FUN_18043bb30  # Joint
lambda[04]: FUN_1803b2860  # Right arm (with 0x82 flag)
lambda[05]: FUN_1803c41c0  # Upper leg
lambda[06]: FUN_18043bb30  # Knee joint
lambda[09]: FUN_1803d6360  # Lower leg
lambda[10]: FUN_18043bb30  # Ankle joint
lambda[13]: FUN_1803ea5b0  # Foot
...
```

## Remaining Work

1. Full validation against game output
2. Species-specific limb variations
3. Animation bone attachment points
4. Exact gradient scale values from data segments
5. Edge case handling in decompiled switch statements
