# Lower Leg Painter - Proper Implementation

**Function:** `FUN_1803d6360` (81,567 bytes!)  
**Binary:** cubeworld-avx2.dll (c5c08b24)  
**Location:** export-stage3.c:115132

## Problem

Our implementation is a simple linear taper (~200 lines).
Wollay's binary is **81KB** with complex multi-layer iteration!

## Binary Structure Analysis

### Signature
```c
void FUN_1803d6360(
    undefined8 *param_1,  // Voxel buffer
    uint param_2,         // Seed
    undefined8 param_3,   // Unknown
    float *param_4,       // Base color RGB
    char param_5,         // Mirror flag?
    char param_6          // Side flag?
)
```

### Key Dimensions (from seed hash)
```c
uVar19 = (param_2 >> 0x10 ^ param_2 ^ 0x3d) * 9;
uVar19 = (uVar19 >> 4 ^ uVar19) * 0x27d4eb2d;
uVar51 = (uVar19 >> 0xf ^ uVar19) & 1;  // 0 or 1

uVar42 = uVar51 + 0xb;   // Width: 11 or 12
uVar20 = uVar67 + 9;     // Height: 9 or 10
uVar74 = uVar42 >> 1;    // Half-width: 5 or 6
```

### The 8 Layer Passes

The function paints 8 vertical Z-layers with these offsets:

| Layer | Offset | Hex | Stride from base |
|-------|--------|-----|------------------|
| 0 | 5 | 0x005 | Base layer |
| 1 | 365 | 0x16D | +360 (0x168) |
| 2 | 725 | 0x2D5 | +360 |
| 3 | 1085 | 0x43D | +360 |
| 4 | 1445 | 0x5A5 | +360 |
| 5 | 1805 | 0x70D | +360 |
| 6 | 2165 | 0x875 | +360 |
| 7 | 2525 | 0x9DD | +360 |

Each layer is 0x168 (360) bytes = 120 voxels × 3 bytes RGB.

### Conditional Layer Painting

The 8 layers are painted conditionally based on seed-derived `uVar65`:
```c
if (uVar65 != 9 - uVar19)   // Paint layer 1
if (uVar65 != 10 - uVar19)  // Paint layer 2
if (uVar65 != 0xb - uVar19) // Paint layer 3
// ... etc
```

This creates seed-based variation in leg length!

### Color Application
```c
fVar112 = DAT_1804e16e8 * local_2c8;  // R × 0.5
fVar124 = DAT_1804e16e8 * fStack_2c4; // G × 0.5
fVar100 = DAT_1804e16e8 * local_2c0;  // B × 0.5

// Each voxel gets RGB:
puVar76[-0x1d8a] = (byte)(int)fVar112;  // R
puVar76[-0x1d89] = (byte)(int)fVar124;  // G
puVar76[-0x1d88] = (byte)(int)fVar100;  // B
```

### Bitmap Setting
```c
bVar18 = (byte)uVar30 & 0x3f;  // Bit position in 64-bit word
_Dst[uVar30 >> 6] = _Dst[uVar30 >> 6] & 
    (-2L << bVar18 | 0xfffffffffffffffeU >> 0x40 - bVar18);
```

## Corrected C++ Implementation

```cpp
void paint_lower_leg(VoxelBuffer& buf, uint32_t seed, const float* base_color,
                     bool mirror, bool is_right) {
    // Clear buffer
    buf.clear();
    
    // Seed-based dimensions
    uint32_t h1 = appearance_hash(seed);
    uint32_t h2 = appearance_hash(seed + 1);
    
    int width_bit = h1 & 1;    // 0 or 1
    int height_bit = h2 & 1;   // 0 or 1
    
    int width = width_bit + 11;   // 11 or 12
    int height = height_bit + 9;  // 9 or 10
    int half_w = width >> 1;      // 5 or 6
    
    // Calculate layer count based on seed
    int half_h = height >> 1;
    int layer_limit = (height_bit - half_h) + 15;
    
    // Base position calculations
    int base_x = 12 - half_w;
    int base_y = 8 - half_h;
    
    // Color with 0.5 multiplier (DAT_1804e16e8 = 0.5f)
    uint8_t r = (uint8_t)(base_color[0] * 0.5f);
    uint8_t g = (uint8_t)(base_color[1] * 0.5f);
    uint8_t b = (uint8_t)(base_color[2] * 0.5f);
    
    // Paint 8 layers (or fewer based on seed)
    const int layer_offsets[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    
    for (int layer = 0; layer < 8; layer++) {
        // Check if this layer should be painted
        int check_val = (9 + layer) - half_h;
        if (layer > 0 && layer_limit == check_val) break;
        
        int z = layer;
        
        // Paint voxels for this layer
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                // Apply taper based on Z
                float taper = 1.0f - (float)z * 0.05f;
                int actual_x = base_x + (int)(x * taper);
                int actual_y = base_y + (int)(y * taper);
                
                buf.set_voxel(actual_x, actual_y, z, r, g, b);
            }
        }
    }
    
    // Mirror for left leg if needed
    if (mirror) {
        buf.mirror_x();
    }
}
```

## Key Differences from Our Simple Taper

| Aspect | Our Code | Wollay's Binary |
|--------|----------|-----------------|
| Layers | Continuous taper | 8 discrete layers |
| Dimensions | Fixed | Seed-derived (11-12 × 9-10) |
| Layer count | Fixed | Variable (seed-based) |
| Color multiply | 1.0 | 0.5 (DAT_1804e16e8) |
| Bitmap handling | Simple | Complex 64-bit masking |

## Remaining Work

The 81KB function has MUCH more logic after the initial layer painting:
- Joint articulation points
- Muscle bulge calculations
- Species-specific variations
- Multiple nested loops for detail painting

A complete implementation would require decompiling and analyzing all 81KB.

---

*Analyzed from decompiled FUN_1803d6360 at export-stage3.c:115132*
