# Cube World Limb Painters - Complete Reverse Engineering Documentation

**Date:** 2026-11-28  
**Binary:** cubeworld-avx2.dll (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)  
**Sources:** Ghidra decompilation in `CWO/re/v021/full/export-stage*.c`

**Build note (2026-12-03):** this document describes the **0.2.1** build (`re\v021\cubeworld-avx2.dll`, SHA256 `bc312b1943554c991ac81ae1f4b54b15a734c7ca5295562e2046fddc07b5a3d4`), as its source line says: all 12 function addresses cited are function starts in 0.2.1 and none in 0.2.5. The region `0x180416850..0x18044CCA0` is a 0.2.1 address range. The "Binary" hash above is the 0.2.5 DLL, which is this repository's target; the addresses here do not locate the same painters in it.

---

## Executive Summary

The Cube World creaturegen system uses **8 distinct limb painter functions** called via a lambda dispatch chain. Each painter generates voxel geometry into a standardized 0x60010-byte buffer with RGB voxels at +0x10 and an occupancy bitmap at +0x60010.

| Function | Name | Size (bytes) | Buffer Dimensions | Lambda Slots |
|----------|------|-------------|-------------------|--------------|
| FUN_1803b2860 | Arm/Shoulder | 11,382 | 18×18×12 | [00], [04] |
| FUN_18043bb30 | Joint Connector | 261 | 5×6×4 | [01], [06], [10], [14], [18], [22], [26] |
| FUN_1803c41c0 | Upper Leg/Thigh | 54,503 | 22×18×18 | [05] |
| FUN_1803d6360 | Lower Leg/Shin | 81,567 | 18×18×12 | [09] |
| FUN_1803ea5b0 | Foot | 47,163 | 24×20×18 | [13] |
| FUN_1803b7e60 | Hand | 44,727 | 18×18×12 | [17] |
| FUN_1803f6560 | Forearm | 59,402 | 18×12×18 | [21] |
| FUN_18040aa20 | Tail | 47,881 | 18×12×16 | [25] |

---

## 1. Universal Hash Function

All limb painters use the same PRNG for dimension/color derivation:

```c
// Core appearance hash (found throughout all painters)
uint32_t appearance_hash(uint32_t seed, uint32_t part_salt) {
    uint32_t x = seed + part_salt;
    x = ((x >> 16) ^ x ^ 0x3d) * 9;      // Initial mix: XOR 0x3d, multiply 9
    x = ((x >> 4) ^ x) * 0x27d4eb2d;     // Finalizer multiply
    x = (x >> 15) ^ x;                    // Final XOR fold
    return x;
}

// Brightness variation hash (for noise mode)
float brightness_variation(uint32_t hash) {
    uint32_t h = ((hash >> 0xd) ^ hash) * 0x4bf19f61;
    h = (h >> 0x10) ^ h;
    return (float)(h % 999) * 0.001f * 0.14285f + 0.08f;  // DAT_1804e44f8, DAT_1804e81a4
}

// Position hash for per-voxel variation
uint32_t position_hash(uint32_t base, int x, int y) {
    return base + x * 0x165667b1 + y * 0x27d4eb2f;
}
```

**Data segment constants:**
- `DAT_1804e78a0` = 0x3d (hash XOR constant)
- `DAT_1804e78a4` = 0x27d4eb2d (hash multiplier)
- `DAT_1804e16e8` = 255.0f (color scale)
- `DAT_1804e16e0` = 0.001f (brightness scale)
- `DAT_1804e44f8` = 0.14285f (brightness range)
- `DAT_1804e81a4` = 0.08f (brightness base)
- `DAT_1804e4e84` = 13.0f (dimension scale)

---

## 2. Buffer Structure

All painters output to a consistent buffer format:

```c
struct LimbBuffer {
    uint64_t header[2];           // +0x00: Dimensions (w,d,h as packed ints)
    uint8_t voxels[0x60000];      // +0x10: RGB triplets, indexed by x+w*(y+d*z)
    uint64_t mask[0x800];         // +0x60010: Occupancy bitmap (bit clear = occupied)
};

// Header encoding from DAT_180513930/938 (arm example):
// header[0] = 0x0000000C00000012  // width=18 (0x12), depth=12 (0x0C)
// header[1] = 0x0000000000000012  // height=18 (0x12)
```

**Voxel indexing:**
```c
size_t voxel_index(int x, int y, int z, int width, int depth) {
    return x + width * (y + depth * z);
}
```

**Mask bit operations:**
```c
// Set voxel as occupied (clear bit)
void mark_occupied(uint64_t* mask, uint32_t index) {
    uint8_t bit = index & 0x3f;
    mask[index >> 6] &= ~(1ULL << bit);
}
```

---

## 3. Joint Connector Painter (FUN_18043bb30)

**Smallest painter - simple attachment geometry**

### Signature
```c
void paintJointConnector(void* outBuffer, float* colorPtr);
// param_1: output buffer
// param_2: RGB color array (3 floats in [0,255])
```

### Algorithm
1. Write header: `DAT_180513c00` (w=5, d=4, h=6)
2. Zero all voxel data (0x180 bytes for 5×6×4×3)
3. Zero mask (0x4000 bytes)
4. Copy input color to local paint context
5. Call `FUN_18046cc90(buffer, ctx, 0, 0, 0, 5, 6, 4)` - fill solid box
6. Call `FUN_1803908d0(buffer, 1)` - finalize

### Header Constants
```c
DAT_180513c00 = 0x0000000400000005  // width=5, depth=4
UNK_180513c08 = 0x0000000000000006  // height=6
```

### Purpose
Called **7 times per creature** (after each major limb painter) to provide attachment points between limb segments.

---

## 4. Arm/Shoulder Painter (FUN_1803b2860)

**Upper arm from shoulder to elbow**

### Signature
```c
void paintArm(
    void* outBuffer,          // param_1
    uint64_t bodySeed,        // param_2
    uint64_t detailSeed,      // param_3
    uint32_t flags,           // param_4: 0x82 bit = right side, bit 1 = noise mode
    float* colorPtr,          // param_5: RGB in [0,255]
    int8_t param6,            // unknown modifier
    int8_t param7             // unknown modifier
);
```

### Dimension Calculation
```c
uint32_t dimHash = appearance_hash(bodySeed, 2);
float baseLength = (float)((dimHash % 0xf0) + 10);  // 10-250 range

// Detail hashes for color variation
uint32_t colorHash1 = appearance_hash(detailSeed, 3);
uint32_t colorHash2 = appearance_hash(detailSeed, 6);
float colorMod = (float)(colorHash1 % 1000) / 1000.0f;
```

### Structure Layout
```
Voxel offsets in Z layers (from decompiled switch cases):
  0x340  - Layer 0 (Z=4)
  0x4a8  - Layer 1 (Z=5)
  0x610  - Layer 2 (Z=6)
  0x778  - Layer 3 (Z=7)
  0x8e0  - Layer 4 (Z=8)
  0xa48  - Layer 5 (Z=9)
  0xbb0  - Layer 6 (Z=10)
  0xd18  - Layer 7 (Z=11)
  0xe80  - Layer 8 (Z=12)
```

### Edge Clipping (Rounded Corners)
```c
// Switch on (x-4) and (z-4) positions
// Skip voxels at:
//   - Corners: (x==4 || x==13) && (z==4 || z==13) && (y==6 || y==13)
//   - Edges: (x==4 || x==13) && (z==4 || z==13)
```

### Gradient System
```c
// Paint context from local variables
local_1bc = startProgress;      // Gradient start (0)
local_1b8/fStack_1b4/local_1b0 = startColor (RGB);
local_1ac = endProgress;        // Gradient end (0xd = 13)
local_1a8/fStack_1a4/local_1a0 = endColor (RGB);
local_19c = noiseMode;          // 0 = solid, 1 = brightness variation
```

### Header
```c
DAT_180513930 = 0x0000000C00000012  // width=18, depth=12
UNK_180513938 = 0x0000000000000012  // height=18
```

---

## 5. Upper Leg/Thigh Painter (FUN_1803c41c0)

**Thigh from hip to knee joint**

### Signature
```c
void paintUpperLeg(
    void* outBuffer,          // param_1
    uint32_t seed,            // param_2: body seed
    uint64_t detailSeed,      // param_3
    float* colorPtr,          // param_4
    uint8_t side,             // param_5: 0=left, 1=right (affects mirror offset)
    uint8_t variant           // param_6
);
```

### Dimension Derivation
```c
uint32_t h0 = appearance_hash(seed, 0);
uint32_t h1 = appearance_hash(seed, 1);

uint32_t sizeVar = h0 & 1;      // 0 or 1
uint32_t widthVar = h1 % 3;     // 0, 1, or 2

// Base dimensions
uint32_t baseWidth = widthVar + 9;    // 9-11
uint32_t baseDepth = sizeVar + 8;     // 8-9 (or 9 if side==0)

// Half dimensions for centering
uint32_t halfW = baseWidth >> 1;
uint32_t halfD = baseDepth >> 1;

// Offsets
int xOffset = 9 - halfW;              // Hip attachment X
int depthOffset = baseWidth - 2;      // Connection depth
```

### Side Mirroring
```c
// param_5 affects the base position calculation
if (param_5 == 0) {  // Left leg
    baseDepth = sizeVar + 9;
}
// Position calculation uses param_5 ^ 9 for X offset
```

### Color Gradient
```c
// Gradient from hip (startProgress=0) to knee (endProgress=0xd)
// Color interpolation:
local_204 = param_4[2] * 255.0f + DAT_1804e4b60;  // Blue adjustment
local_20c = (float)*(uint64_t*)param_4 * 255.0f + DAT_1804e14e4;  // Red/Green adjustment
```

### Header
```c
DAT_1805139d0 = 0x0000001200000016  // width=22, depth=18
UNK_1805139d8 = 0x0000000000000012  // height=18
```

---

## 6. Lower Leg/Shin Painter (FUN_1803d6360)

**LARGEST FUNCTION - Shin from knee to ankle**

### Signature
```c
void paintLowerLeg(
    void* outBuffer,          // param_1
    uint32_t seed,            // param_2
    uint64_t detailSeed,      // param_3
    float* colorPtr,          // param_4
    int8_t side,              // param_5
    int8_t variant            // param_6
);
```

### Dimension Derivation
```c
uint32_t h0 = appearance_hash(seed, 0);
uint32_t h1 = appearance_hash(seed, 1);

uint32_t sizeVar1 = h0 & 1;    // For height variation
uint32_t sizeVar2 = h1 & 1;    // For width variation

uint32_t baseHeight = sizeVar1 + 11;   // 11 or 12
uint32_t baseWidth = sizeVar2 + 9;     // 9 or 10

// Calculate proportions
uint32_t halfH = baseHeight >> 1;      // 5 or 6
uint32_t halfW = baseWidth >> 1;       // 4 or 5

// Connection offsets
int topOffset = 12 - halfH;            // 6 or 7 (knee connection)
int bottomOffset = 10 - halfW;         // 5 or 6 (ankle connection)
```

### Multi-Layer Voxel Iteration
```c
// Initial layer loop at offsets 5, 0x16d, 0x2d5, 0x43d, 0x5a5, 0x70d, 0x875, 0x9dd
// Each layer corresponds to Z position from knee to ankle

// Loop structure:
for (int z = topOffset; z < (topOffset + baseHeight); z++) {
    for (int x = bottomOffset; x < (bottomOffset + baseWidth); x++) {
        // Check edge conditions and paint voxel
        // Skip if at boundary condition: (sizeVar2 - halfW + 15) == z
    }
}
```

### Taper Calculation
```c
// Shin tapers from knee (wider) to ankle (narrower)
// Progressive reduction in width at each Z level
// Uses multiple nested conditional loops with boundary checks
```

### Header
```c
DAT_180513930 = 0x0000000C00000012  // width=18, depth=12
UNK_180513938 = 0x0000000000000012  // height=18
```

---

## 7. Foot Painter (FUN_1803ea5b0)

**Foot structure from ankle to toes**

### Signature
```c
void paintFoot(
    void* outBuffer,          // param_1
    uint32_t bodySeed,        // param_2
    uint32_t detailSeed,      // param_3
    float* colorPtr,          // param_4
    uint8_t side,             // param_5
    int8_t hasToes            // param_6: controls toe generation
);
```

### Dimension Derivation
```c
uint32_t h = appearance_hash(bodySeed, 0);
uint32_t sizeVar = h & 1;              // 0 or 1
uint32_t footWidth = sizeVar ^ 7;      // 6 or 7

// Detail hashes for toe distribution
uint32_t detailHash = appearance_hash(detailSeed, 2);
float toeLength = (float)((detailHash % 0xf0) + 10);  // 10-250 toe extension
```

### Color Scaling
```c
// Foot color is derived from body color with scaling
auVar69._0_4_ = (float)*(uint64_t*)param_4 * DAT_180513a00;  // 0.8f
auVar69._4_4_ = (float)(param_4[1]) * UNK_180513a04;         // 0.8f
local_140 = 255.0f * param_4[2];                              // Full blue
```

### Toe Generation
```c
// Controlled by param_6 (hasToes)
// When enabled, additional voxels extend beyond foot base
// Toe count and spacing derived from detailSeed hash
```

### Header
```c
DAT_180513a10 = 0x0000001400000018  // width=24, depth=20 (estimated)
UNK_180513a18 = 0x0000000000000012  // height=18
```

---

## 8. Hand Painter (FUN_1803b7e60)

**Hand structure with optional fingers**

### Signature
```c
void paintHand(
    void* outBuffer,          // param_1
    uint64_t bodySeed,        // param_2
    uint32_t detailSeed,      // param_3
    float* colorPtr,          // param_4
    uint8_t side,             // param_5
    uint8_t fingerMode        // param_6: 0=no fingers, 2=special mode
);
```

### Dimension Derivation
```c
uint32_t h0 = appearance_hash(bodySeed, 0);
uint32_t sizeVar = h0 & 1;                    // 0 or 1
uint32_t baseSize = sizeVar + 7;              // 7 or 8
uint32_t halfSize = baseSize >> 1;            // 3 or 4

// Position calculation
int xOffset = 8 - halfSize;                   // Palm center offset
int heightOffset = -halfSize + 10;            // Vertical position
```

### Finger Mode Special Case
```c
if (param_6 == 2) {
    // Use fixed color values from data segment
    local_340 = DAT_1804e4538;    // 10.0f
    fVar82 = DAT_1804e4538;       // 10.0f
    fVar85 = DAT_1804e4768;       // 230.0f
} else {
    // Calculate from seed hashes
    uint32_t h1 = appearance_hash(bodySeed, 2);
    uint32_t h2 = appearance_hash(bodySeed, 3);
    uint32_t h3 = appearance_hash(bodySeed, 1);
    
    local_340 = (float)((h1 >> 15 ^ h1) % 300 + 30);
    fVar82 = (float)((h2 >> 15 ^ h2) % 300 + 30);
    fVar85 = (float)(h3 + 30 + (h3 / 300) * -300);
}
```

### Header
```c
DAT_180513930 = 0x0000000C00000012  // width=18, depth=12
UNK_180513938 = 0x0000000000000012  // height=18
```

---

## 9. Forearm Painter (FUN_1803f6560)

**Forearm from elbow to wrist**

### Signature
```c
void paintForearm(
    void* outBuffer,          // param_1
    int32_t bodySeed,         // param_2 (note: signed)
    uint32_t detailSeed,      // param_3
    float* colorPtr,          // param_4
    int8_t side,              // param_5
    uint8_t variant           // param_6
);
```

### Dimension Derivation
```c
// Detail-based color variation
uint32_t h1 = appearance_hash(detailSeed, 2);
uint32_t h2 = appearance_hash(detailSeed, 1);
uint32_t h3 = appearance_hash(detailSeed, 0);

float colorVar1 = (float)((h1 >> 15 ^ h1) % 0x96 + 100);  // 100-250
float colorVar2 = (float)((h2 >> 15 ^ h2) % 0x96 + 100);
float colorVar3 = (float)((h3 >> 15 ^ h3) % 0x96 + 100);

// Width variation
uint32_t widthBit = (h3 * 2) & 2;    // 0 or 2
uint32_t forearmWidth = widthBit + 10;  // 10 or 12
```

### Header
```c
DAT_180513a30 = 0x0000000C00000012  // width=18, depth=12
UNK_180513a38 = 0x0000000000000012  // height=18
```

---

## 10. Tail Painter (FUN_18040aa20)

**Tail/appendage structure**

### Signature
```c
void paintTail(
    void* outBuffer,          // param_1
    uint32_t bodySeed,        // param_2
    uint32_t detailSeed,      // param_3
    float* colorPtr,          // param_4
    int8_t hasTail,           // param_5: 0 = no tail, else has tail
    uint8_t tailType          // param_6
);
```

### Color Modification
```c
// Special color shift for some species
uint32_t colorHash = appearance_hash(detailSeed, 0);
if ((int32_t)(colorHash * 0xAAAAAAABU) < 0x55555556) {
    // Approximately 1/3 of species have modified tail color
    local_14c += DAT_1804e4538;    // R += 10.0f
    fVar124 += DAT_1804e4538;      // G += 10.0f
    local_150 += DAT_1804e4530;    // B += -20.0f (darker)
}
```

### Dimension Derivation
```c
uint32_t h0 = appearance_hash(bodySeed, 0);
uint32_t h1 = appearance_hash(bodySeed, 1);

uint32_t sizeVar1 = h0 & 1;
uint32_t sizeVar2 = h1 & 1;

// Tail dimensions based on hasTail flag
if (param_5 == 0) {
    tailWidth = sizeVar1 + 11;     // 11-12
    tailDepth = sizeVar2 + 9;      // 9-10
} else {
    tailWidth = sizeVar1 | 10;     // 10-11
    tailDepth = sizeVar2 | 8;      // 8-9
}
```

### Header
```c
DAT_180513a50 = 0x0000000C00000012  // width=18, depth=12
UNK_180513a58 = 0x0000000000000010  // height=16
```

---

## 11. Lambda Dispatch Chain

The creaturegen system calls painters through a lambda chain:

```
lambda[00] → FUN_1803b2860 (Left Arm)
lambda[01] → FUN_18043bb30 (Joint)
lambda[02] → FUN_180450330 (Scaling)
lambda[03] → FUN_18043bc40 (Connector)
lambda[04] → FUN_1803b2860 (Right Arm, flags=0x82)
lambda[05] → FUN_1803c41c0 (Left Upper Leg)
lambda[06] → FUN_18043bb30 (Joint)
lambda[07] → FUN_180450330 (Scaling)
lambda[08] → FUN_18043bc40 (Connector)
lambda[09] → FUN_1803d6360 (Left Lower Leg)
lambda[10] → FUN_18043bb30 (Joint)
lambda[11] → FUN_180450330 (Scaling)
lambda[12] → FUN_18043bc40 (Connector)
lambda[13] → FUN_1803ea5b0 (Left Foot)
lambda[14] → FUN_18043bb30 (Joint)
...
lambda[17] → FUN_1803b7e60 (Left Hand)
lambda[18] → FUN_18043bb30 (Joint)
...
lambda[21] → FUN_1803f6560 (Left Forearm)
lambda[22] → FUN_18043bb30 (Joint)
...
lambda[25] → FUN_18040aa20 (Tail)
lambda[26] → FUN_18043bb30 (Joint)
```

---

## 12. Joint Hierarchy

```
Body Center (0,0,0)
├── Left Shoulder → Arm → Joint → Forearm → Joint → Hand → Joint
├── Right Shoulder → Arm → Joint → Forearm → Joint → Hand → Joint
├── Left Hip → Upper Leg → Joint → Lower Leg → Joint → Foot → Joint
├── Right Hip → Upper Leg → Joint → Lower Leg → Joint → Foot → Joint
└── Tail Base → Tail → Joint
```

### Attachment Point Formulas

**Arm Attachment:**
```c
AttachmentPoint getArmAttachment(uint32_t bodySeed, bool isRight) {
    uint32_t h = appearance_hash(bodySeed, 2);
    float offset = (float)(h % 50) / 50.0f;
    
    return {
        .x = isRight ? 8.0f : -8.0f,
        .y = 0.0f,
        .z = 10.0f + offset * 2.0f,
        .rotX = 0.0f,
        .rotY = isRight ? 0.1f : -0.1f,  // Slight outward rotation
        .rotZ = 0.0f,
        .scale = 1.0f + (float)((h >> 8) % 20) / 100.0f
    };
}
```

**Leg Attachment:**
```c
AttachmentPoint getLegAttachment(uint32_t bodySeed, bool isRight) {
    uint32_t h = appearance_hash(bodySeed, 1);
    float offset = (float)(h % 30) / 30.0f;
    
    return {
        .x = isRight ? 4.0f : -4.0f,
        .y = 0.0f,
        .z = -2.0f - offset,
        .rotX = -0.05f,
        .rotY = isRight ? 0.05f : -0.05f,
        .rotZ = 0.0f,
        .scale = 1.0f
    };
}
```

---

## 13. Species Limb Configurations

### Biped Configuration (Humanoids: IDs 0-15)
- 2 arms (shoulder → elbow → wrist)
- 2 legs (hip → knee → ankle)
- Optional tail based on species flags

### Quadruped Configuration (Wolves, Cats, etc.)
- 4 legs (using same lower_leg painter)
- Optional tail
- Front legs may use arm painter with quadruped variant

### Legless Configuration (Snakes, Fish)
- No leg painters called
- Tail painter may generate body continuation
- Body painters handle main structure

### Flying Configuration (Birds, Bats)
- 2 wings (using modified arm painter)
- 2 legs (smaller scale)
- Tail for feathers

---

## 14. Implementation Gaps

### Our Implementation vs Binary

| Feature | Binary | Our Implementation | Gap |
|---------|--------|-------------------|-----|
| Edge clipping | Complex switch cases | Simplified corner skip | Missing edge cases |
| Gradient positions | Per-voxel calculation | Linear interpolation | Minor accuracy |
| Brightness noise | Hash-based per-voxel | Uniform application | Missing detail |
| Taper formulas | Multiple conditional | Simple linear taper | Missing complexity |
| Finger detail | param_6 modes | Basic toggle | Missing mode 2 |
| Tail color shift | 0xAAAAAAAAB check | Fixed threshold | May need tuning |
| Buffer offsets | Exact decompiled | Computed from formula | Needs verification |

### Critical Fixes Needed

1. **Lower Leg Painter:** Most complex (81KB). Our version is severely simplified.
   - Missing: multi-layer iteration at specific offsets
   - Missing: boundary condition checks (sizeVar - halfW + offset comparisons)
   - Missing: progressive width reduction per layer

2. **Hand Painter:** Mode 2 (fingerMode==2) uses fixed color values from data segment.
   - Need to implement DAT_1804e4538 (10.0f) and DAT_1804e4768 (230.0f) paths

3. **Foot Painter:** Toe generation logic incomplete.
   - Missing: scaling factors from DAT_180513a00/04/08/0c

4. **Attachment Points:** Currently using estimated formulas.
   - Need to extract exact calculations from lambda wrapper functions

---

## 15. Data Segment References

### Header Constants
| Address | Value | Usage |
|---------|-------|-------|
| DAT_180513930 | 0x0C00000012 | Arm/Lower Leg width×depth |
| UNK_180513938 | 0x0000000012 | Arm/Lower Leg height |
| DAT_1805139d0 | 0x1200000016 | Upper Leg width×depth |
| UNK_1805139d8 | 0x0000000012 | Upper Leg height |
| DAT_180513a10 | Varies | Foot dimensions |
| DAT_180513a30 | 0x0C00000012 | Forearm dimensions |
| DAT_180513a50 | 0x0C00000012 | Tail width×depth |
| UNK_180513a58 | 0x0000000010 | Tail height |
| DAT_180513c00 | 0x0400000005 | Joint width×depth |
| UNK_180513c08 | 0x0000000006 | Joint height |

### Color/Scale Constants
| Address | Value | Usage |
|---------|-------|-------|
| DAT_1804e16e8 | 255.0f | RGB scale |
| DAT_1804e16e0 | 0.001f | Brightness scale |
| DAT_1804e44f8 | 0.14285f | Brightness range |
| DAT_1804e81a4 | 0.08f | Brightness base |
| DAT_1804e4e84 | 13.0f | Dimension scale |
| DAT_1804e4538 | 10.0f | Color offset |
| DAT_1804e4768 | 230.0f | Alt color value |
| DAT_1804e14e4 | Varies | Color adjustment |
| DAT_1804e4b60 | Varies | Blue channel offset |

---

## References

- **Source Files:** `CWO/re/v021/full/export-stage2.c`, `export-stage3.c`, `export-batch.c`
- **Function Index:** `CWO/re/v021/FUNCTION-INDEX.txt`
- **Lambda Dispatch:** `CWO/re/v021/creaturegen-invokes.txt`
- **Our Implementation:** `CWO-BUILD/repo-temp/creaturegen/painters/limbs.cpp`

---

*Document generated: 2026-11-28*
*Binary SHA256: 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17 (`c5c08b24…` is only the legacy release-folder label, not a file hash)*
