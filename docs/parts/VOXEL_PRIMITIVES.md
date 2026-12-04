# Voxel Primitives Documentation

**Binary:** `cubeworld-avx2.dll` (SHA256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17`; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)

**Build note (2026-12-03):** the primitive functions addressed here (`FUN_1801345c0`, `FUN_18046c9d0`, `FUN_18046cc90`, `FUN_18046c690`, …) are from the **0.2.1** build (`re\v021\cubeworld-avx2.dll`, SHA256 `bc312b1943554c991ac81ae1f4b54b15a734c7ca5295562e2046fddc07b5a3d4`): all 12 addresses cited are function starts in 0.2.1 and none in 0.2.5. The hash above is the 0.2.5 binary, which is this repository's target; these addresses do not locate the same functions in it.

This document describes the voxel painting primitives and helper functions used by the creature/model generation system.

---

## Voxel Buffer Format

### Structure Layout (VoxelGrid)
```
Offset   Size    Description
------   ----    -----------
+0x00    4       Reserved/magic
+0x04    4       Width (X dimension) - int32
+0x08    4       Height (Y dimension) - int32
+0x0C    4       Depth (Z dimension) - int32
+0x10    varies  RGB Color Data (3 bytes per voxel)
+0x60010 varies  Occupancy Bitmap (1 bit per voxel)
+0x64010 varies  Additional metadata
```

### Key Constants
- **Max Voxels:** `0x1FFFF` (131,071 voxels)
- **Color Data Offset:** `base + 0x10`
- **Bitmap Offset:** `base + 0x60010`
- **Color Scale Factor:** `0.5` (DAT_1804e16e8)
- **Unit Sphere Constant:** `1.0` (DAT_1804e1290)
- **Two Constant:** `2.0` (DAT_1804e1fd8)

### Voxel Index Calculation
```c
voxelIndex = (Z * height + Y) * width + X;
// Or equivalently:
voxelIndex = *(int*)(param_1 + 8) * Z + Y) * *(int*)(param_1 + 4) + X;
```

### Color Writing Pattern
```c
// Calculate byte offset for RGB
offset = voxelIndex * 3;
colorBase = param_1 + 0x10;

// Write RGB (scaled by 0.5 from float input)
*(char*)(colorBase + offset + 0) = (char)(int)(0.5f * red);   // R
*(char*)(colorBase + offset + 1) = (char)(int)(0.5f * green); // G  
*(char*)(colorBase + offset + 2) = (char)(int)(0.5f * blue);  // B
```

### Bitmap Manipulation Pattern
The occupancy bitmap uses 64-bit words, with 1 bit per voxel. A **cleared bit** indicates the voxel is occupied (filled).

```c
// Bounds check
if (voxelIndex > 0x1FFFF) {
    FUN_1801345c0(); // Throws "invalid bitset position"
}

// Calculate bit position
byte bitPos = (byte)voxelIndex & 0x3F;  // Position within 64-bit word
ulonglong* wordPtr = (ulonglong*)(param_1 + 0x60010 + (voxelIndex >> 6) * 8);

// Clear bit to mark as occupied (AND with NOT mask)
*wordPtr = *wordPtr & (-2L << bitPos | 0xFFFFFFFFFFFFFFFEULL >> (0x40 - bitPos));
```

---

## Primitive Functions

### FUN_18046c9d0 - Filled Ellipsoid (Paint Filled Box)
**Address:** `0x18046c9d0` | **Size:** 677 bytes

Paints a filled ellipsoid (rounded box) using distance-squared testing.

```c
void FUN_18046c9d0(
    longlong param_1,    // VoxelGrid pointer
    undefined8 param_2,  // Gradient/color descriptor
    uint param_3,        // X start position
    uint param_4,        // Y start position
    uint param_5,        // Z start position
    int param_6,         // Width (X extent)
    int param_7,         // Height (Y extent)
    int param_8          // Depth (Z extent)
);
```

**Algorithm:**
1. Calculate ellipsoid center: `center = start + extent * 0.5`
2. Calculate scale factors: `scale = 2.0 / extent` per axis
3. For each voxel in bounding box:
   - Compute normalized distance from center
   - If `dist_x² + dist_y² + dist_z² <= 1.0`:
     - Get color via gradient function
     - Write RGB to color buffer
     - Clear occupancy bit

**Key Formula:**
```c
float centerX = extent * 0.5f + startX;
float scaleX = 2.0f / extent;
float dx = scaleX * (centerX - (currentX + 0.5f));
// Same for Y, Z
if (dx*dx + dy*dy + dz*dz <= 1.0f) {
    // Fill voxel
}
```

---

### FUN_18046cc90 - Beveled Box (Hollow Edge Painter)
**Address:** `0x18046cc90` | **Size:** 890 bytes

Paints only the edges/frame of a box, creating a beveled/wireframe effect.

```c
void FUN_18046cc90(
    longlong param_1,    // VoxelGrid pointer
    undefined8 param_2,  // Gradient/color descriptor
    uint param_3,        // X start
    ulonglong param_4,   // Y start
    uint param_5,        // Z start
    int param_6,         // Width
    int param_7,         // Height
    int param_8          // Depth
);
```

**Algorithm:**
1. Iterate through bounding box region
2. Skip interior voxels - only paint when:
   - At X edges (x == minX or x == maxX) AND
   - At Y edges (y == minY or y == maxY) AND
   - At Z bottom/top (z == minZ or z == maxZ)
3. For Z layers between top/bottom, only paint corner edges
4. Edge condition: `(bVar10 && x != minX) && (y != minY && y != maxY)`

This creates a hollow box frame effect with only the 12 edges visible.

---

### FUN_18046c690 - Generic Shape Painter (Outline)
**Address:** `0x18046c690` | **Size:** 804 bytes

Paints the outline/surface of a box region (faces without interior).

```c
void FUN_18046c690(
    longlong param_1,    // VoxelGrid pointer
    undefined8 param_2,  // Gradient/color descriptor
    uint param_3,        // X start
    ulonglong param_4,   // Y start
    uint param_5,        // Z start
    int param_6,         // Width
    int param_7,         // Height
    int param_8          // Depth
);
```

**Algorithm:**
1. Iterate through all voxels in bounding box
2. For the bottom/top Z layers (z == minZ or z == maxZ), paint all voxels
3. For intermediate Z layers, only paint edge voxels where:
   - X is at boundary (x == minX or x == maxX) OR
   - Y is at boundary (y == minY or y == maxY)
4. Skip interior voxels entirely

Creates a hollow box with solid faces.

---

### FUN_18046d030 - Rounded/Tapered Ellipsoid
**Address:** `0x18046d030` | **Size:** 770 bytes

Paints an ellipsoid with configurable taper factor along Z axis.

```c
void FUN_18046d030(
    longlong param_1,    // VoxelGrid pointer
    undefined8 param_2,  // Gradient/color descriptor
    uint param_3,        // X start
    uint param_4,        // Y start
    int param_5,         // Z start
    int param_6,         // Width
    int param_7,         // Height
    int param_8,         // Depth
    float param_9        // Taper factor (0.0-1.0)
);
```

**Algorithm:**
Similar to filled ellipsoid but with dynamic radius scaling:
```c
float taperScale = 1.0f + (param_9 * zOffset) / depth;
float dx = scaleX * distance * taperScale;
float dy = scaleY * distance * taperScale;
// Z scale remains constant
```

This creates shapes that narrow or widen along the Z axis.

---

### FUN_18046d360 - Noise-Based Sphere Painter
**Address:** `0x18046d360` | **Size:** 2839 bytes

Complex primitive using simplex/perlin noise for organic terrain-like shapes.

```c
void FUN_18046d360(
    longlong param_1,     // VoxelGrid pointer
    undefined8 param_2,   // Color descriptor
    float* param_3,       // Center position [X, Y, Z]
    int param_4,          // X radius
    int param_5,          // Y radius
    int param_6,          // Z radius
    int param_7,          // Seed/offset Y
    int param_8,          // Seed/offset Z
    int param_9,          // Scale param X
    int param_10,         // Scale param Y/Z
    float param_11,       // Noise frequency
    float param_12        // Radius/threshold
);
```

Uses thread-local noise tables and applies complex 2D simplex noise to create organic shapes. The algorithm:
1. Calculates bounding region from center ± radius
2. For each voxel, computes noise value using simplex algorithm
3. Uses noise to modulate the fill threshold
4. Creates crater-like, terrain, or blob shapes

---

### FUN_18046de90 - Gradient Point Calculator
**Address:** `0x18046de90` | **Size:** 599 bytes

Calculates interpolated color from a gradient descriptor based on Z position.

```c
void FUN_18046de90(
    int* param_1,        // Gradient descriptor
    undefined8* param_2, // Output RGB (3 floats)
    int param_3,         // X coordinate (for noise)
    int param_4,         // Y coordinate (for noise)
    int param_5          // Z coordinate (interpolation key)
);
```

**Gradient Descriptor Format:**
```
Offset   Type    Description
------   ----    -----------
+0x00    int     Z start position
+0x04    float   Start R
+0x08    float   Start G
+0x0C    float   Start A (brightness)
+0x10    int     Z end position
+0x14    float   End R
+0x18    float   End G
+0x1C    float   End A (brightness)
+0x20    int     Noise flag (1 = apply noise)
```

**Algorithm:**
```c
int zStart = param_1[0];
int zRange = param_1[4] - zStart;

if (zRange == 0 || z < zStart) {
    // Use start color
    if (noiseFlag) applyNoise();
    return startColor;
}
if (z >= param_1[4]) {
    // Use end color
    if (noiseFlag) applyNoise();
    return endColor;
}

// Linear interpolation
float t = (float)(z - zStart) / (float)zRange;
outR = startR + t * (endR - startR);
outG = startG + t * (endG - startG);
outA = startA + t * (endA - startA);

if (noiseFlag) {
    // Apply noise modifier
    uint hash = z * 0x26254a26 + y * 0x27d4eb2f + x * 0x165667b1;
    hash = ((hash >> 0xD) ^ hash) * 0x4BF19F61;
    float noise = ((hash >> 0x10 ^ hash) % 999) * 0.001f * factor + 0.95f;
    outR *= noise; outG *= noise; outA *= noise;
}
```

---

### FUN_180392c80 - X-Axis Mirror
**Address:** `0x180392c80` | **Size:** 513 bytes

Mirrors voxel data along the X axis (left-right symmetry).

```c
void FUN_180392c80(longlong param_1); // VoxelGrid pointer
```

**Algorithm:**
1. For X from 0 to width/2:
   - For each Y and Z:
     - Swap RGB between [x, y, z] and [width-1-x, y, z]
     - Swap occupancy bits between the two positions
2. Uses efficient bit manipulation for bitmap swapping

**Bitmap Swap Pattern:**
```c
// Read both bits
bit1 = (bitmap[idx1 >> 6] >> (idx1 & 0x3F)) & 1;
bit2 = (bitmap[idx2 >> 6] >> (idx2 & 0x3F)) & 1;

// Set each position to other's value
if (bit2) bitmap[idx1 >> 6] |= (1ULL << (idx1 & 0x3F));
else      bitmap[idx1 >> 6] &= ~(1ULL << (idx1 & 0x3F));
// Same for idx2 with bit1
```

---

### FUN_1803908d0 - Finalize Grid
**Address:** `0x1803908d0` | **Size:** 8934 bytes

Finalizes the voxel grid after painting, computing face visibility and normals.

```c
undefined8 FUN_1803908d0(
    longlong param_1,  // VoxelGrid pointer
    byte param_2       // Processing flags
);
```

**Algorithm:**
1. Sets finalization flag at offset +0x640B8
2. Iterates through all voxels
3. For each occupied voxel:
   - Checks 6 neighbors (±X, ±Y, ±Z)
   - Counts exposed faces (neighbor empty = face visible)
   - Accumulates statistics in local arrays
4. Allocates face/vertex buffers based on counts
5. Generates mesh data for rendering

**Neighbor Checking Pattern:**
```c
for (x, y, z in grid) {
    if (!hasColor(x, y, z)) continue;
    
    exposedFaces = 0;
    if (isEmpty(x-1, y, z)) exposedFaces++;  // -X face
    if (isEmpty(x+1, y, z)) exposedFaces++;  // +X face
    if (isEmpty(x, y-1, z)) exposedFaces++;  // -Y face
    if (isEmpty(x, y+1, z)) exposedFaces++;  // +Y face
    if (isEmpty(x, y, z-1)) exposedFaces++;  // -Z face
    if (isEmpty(x, y, z+1)) exposedFaces++;  // +Z face
    
    statistics[isOccupied ? 1 : 0] += exposedFaces;
}
```

---

### FUN_1801345c0 - Overflow Handler
**Address:** `0x1801345c0` | **Size:** 16 bytes

Throws an exception when voxel index exceeds maximum.

```c
void FUN_1801345c0(void) {
    // Does not return
    std::_Xout_of_range("invalid bitset position");
}
```

Called when `voxelIndex > 0x1FFFF` (131,071).

---

## Additional Primitives

### FUN_18046c310 - Cloud/Particle Generator
**Address:** `0x18046c310` | **Size:** 884 bytes

Generates randomized cloud-like structures using the noise-based sphere painter.

### FUN_18046e0f0 - Bone/Limb Generator
**Address:** `0x18046e0f0` | **Size:** 2650 bytes

Generates elongated shapes for creature limbs with procedural coloring.

### FUN_18046eb50 - Color Randomizer
**Address:** `0x18046eb50` | **Size:** 1294 bytes

Generates randomized color pairs for gradients based on seed values.

---

## Color Interpolation Formulas

### Linear Gradient
```c
t = (z - zStart) / (zEnd - zStart);
r = startR + t * (endR - startR);
g = startG + t * (endG - startG);
a = startA + t * (endA - startA);
```

### Noise Modifier (Hash-based)
```c
// Position-based hash
uint hash = z * 0x26254A26 + y * 0x27D4EB2F + x * 0x165667B1;
hash = ((hash >> 13) ^ hash) * 0x4BF19F61;
hash = (hash >> 16) ^ hash;

// Convert to noise factor (0.95 - 1.05 range approximately)
float noise = (hash % 999) * 0.001f * DAT_1804e44f8 + 0.95f;
```

### Final Color Scaling
All colors are scaled by 0.5 when written to the buffer:
```c
*(char*)colorPtr = (char)(int)(0.5f * colorFloat);
```

---

## Usage Example

```c
// Create a filled sphere
VoxelGrid* grid = ...;
GradientDesc gradient = {
    .zStart = 0,
    .startRGB = {255.0f, 100.0f, 50.0f},
    .zEnd = 10,
    .endRGB = {200.0f, 50.0f, 100.0f},
    .useNoise = 1
};

// Paint sphere at (10, 10, 5) with radius 8x8x8
FUN_18046c9d0(grid, &gradient, 10, 10, 5, 8, 8, 8);

// Mirror along X axis
FUN_180392c80(grid);

// Finalize for rendering
FUN_1803908d0(grid, 1);
```
