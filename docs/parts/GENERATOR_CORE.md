# Cube World Creature Generator Core - Complete Orchestration Documentation

**Binary:** `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)  
**Image Base:** 0x180000000  
**Analysis Date:** 2026-11-28

**Build note (2026-12-03):** most function addresses in this document are from the **0.2.1** build (`re\v021\cubeworld-avx2.dll`, SHA256 `bc312b1943554c991ac81ae1f4b54b15a734c7ca5295562e2046fddc07b5a3d4`): of the 22 function addresses cited (excluding the image base), 17 are function starts in 0.2.1 and 4 are in 0.2.5 (the latter, such as `0x180145690`, were added later from the real 0.2.5 binary). The 0.2.1 addresses do not locate the same code in 0.2.5.

## Table of Contents

1. [Complete Call Flow](#complete-call-flow)
2. [Body Slot Structure](#body-slot-structure)
3. [Lambda Dispatch Mechanism](#lambda-dispatch-mechanism)
4. [Paint Parameters Per Species](#paint-parameters-per-species)
5. [AVX2 Vectorized Regions](#avx2-vectorized-regions)
6. [Output Sprite Format](#output-sprite-format)
7. [Post-Processing Steps](#post-processing-steps)

---

## 1. Complete Call Flow

### Entry Points

```
Seed Input (Body/Detail seeds)
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│ FUN_18013a580 - Normalize Wrapper                           │
│   Address: 0x18013a580 | Size: ~32 bytes                    │
│   • Creates 252-byte PaintOutput on stack                   │
│   • Calls FUN_18013a5a0(params, local_paint)                │
│   • Discards paint output after call                        │
│   • Leaves computed body_scale/height in params             │
└─────────────────────────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│ FUN_18013a5a0 - Main Generator                              │
│   Address: 0x18013a5a0 | Size: 17,010 bytes                 │
│   • Giant switch statement (~200 species cases)             │
│   • Initializes PaintOutput params based on species         │
│   • Sets scale/height at params+0x60/+0x68                  │
│   • Creates lambda functors for body part painters          │
│   • Invokes painter pipeline                                │
└─────────────────────────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│ Lambda Dispatch (FUN_180145690 region)                      │
│   • 70+ lambda variants for species/class combos            │
│   • Each lambda captures: seed, slot_id, params             │
│   • Routes to specific painter functions                    │
└─────────────────────────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│ Body Part Painters (FUN_1803b2860..FUN_18044CCA0)           │
│   • Paint body, limbs, head, accessories                    │
│   • Each painter fills voxel buffer + occupancy bitmap      │
│   • Uses AVX2 for hash computation and color blending       │
└─────────────────────────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│ FUN_1803a62b0 - Sprite Validation/Finalization              │
│   • Validates sprite dimensions                             │
│   • Finalizes occupancy bitmap                              │
│   • Sets valid flag in output header                        │
└─────────────────────────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│ FUN_18013ab10 - Post-processing                             │
│   • Normal map generation (optional)                        │
│   • Lighting pre-computation                                │
│   • Final color adjustments                                 │
└─────────────────────────────────────────────────────────────┘
         │
         ▼
   Final Voxel Sprite Output
```

### Sequence Diagram

```
Caller ──► normalize(params)
              │
              ├── Create local_paint[252]
              │
              └──► generator(params, local_paint)
                      │
                      ├── Init PaintOutput defaults
                      │   └── *(param_2) = 0xC0C00000 (-6.0f)
                      │   └── Copy color slots from DAT_1804f0280..
                      │   └── Set weight at +0xF4
                      │
                      ├── Set scale: params+0x60 = DAT_1804e1fd4
                      │              params+0x68 = 0x3FE66666 (1.8f)
                      │
                      ├── Switch on species (params+0x04)
                      │   └── Cases 4..200 set species-specific:
                      │       - Color slots (+0x34, +0x54, +0x74, ...)
                      │       - Scale factors
                      │       - Height values
                      │       - Special modifiers
                      │
                      ├── Create painter lambdas per species
                      │   └── Lambda captures: seed, body_part_id, colors
                      │
                      ├── Invoke painters in order:
                      │   [00] Arm painter (left)
                      │   [01] Joint connector
                      │   [04] Arm painter (right, flag 0x82)
                      │   [05] Upper leg
                      │   [06] Knee joint
                      │   [09] Lower leg
                      │   [10] Ankle joint
                      │   [13] Foot
                      │   [14] Joint
                      │   [17] Hand
                      │   [18] Joint
                      │   [21] Forearm
                      │   [22] Joint
                      │   [25] Tail/appendage
                      │   [26] Joint
                      │   [27+] Head, body, accessories
                      │
                      └── Finalize sprite
```

---

## 2. Body Slot Structure

### Slot Layout (7 Main Slots × 0x130 bytes = 0x850 bytes)

| Slot | Offset | Purpose | Notes |
|------|--------|---------|-------|
| 0 | 0x000 | Head | Eyes, mouth, ears |
| 1 | 0x130 | Torso/Body | Main body mass |
| 2 | 0x260 | Left Arm | Upper arm + joint |
| 3 | 0x390 | Right Arm | Upper arm + joint |
| 4 | 0x4C0 | Left Leg | Upper leg + joint |
| 5 | 0x5F0 | Right Leg | Upper leg + joint |
| 6 | 0x720 | Tail/Wings | Species-specific appendage |

### Per-Slot Structure (BodyPartSlot = 0x130 bytes)

```cpp
struct BodyPartSlot {
    // +0x00: Control flags
    uint8_t  enabled;           // 1 = part is active, render it
    uint8_t  flags;             // Additional flags
    uint8_t  padding[6];        // Align to 8 bytes

    // +0x08: Front voxel layer
    uint8_t  front_indices[128];  // Voxel type indices for front view
    int64_t  front_count;         // +0x88: Number of valid front indices

    // +0x90: Back voxel layer
    uint8_t  back_indices[128];   // Voxel type indices for back view
    int64_t  back_count;          // +0x110: Number of valid back indices

    // +0x118: Primary color (RGB floats)
    float    color_r;             // 0-255 scale
    float    color_g;
    float    color_b;

    // +0x124: Secondary color (RGB floats)
    float    color2_r;
    float    color2_g;
    float    color2_b;
};
static_assert(sizeof(BodyPartSlot) == 0x130);
```

### Complete CreatureParams Layout

```
+0x000  ┌─────────────────────────────────────┐
        │ BodyPartSlot[0] - Head (0x130)      │
+0x130  ├─────────────────────────────────────┤
        │ BodyPartSlot[1] - Body (0x130)      │
+0x260  ├─────────────────────────────────────┤
        │ BodyPartSlot[2] - Left Arm (0x130)  │
+0x390  ├─────────────────────────────────────┤
        │ BodyPartSlot[3] - Right Arm (0x130) │
+0x4C0  ├─────────────────────────────────────┤
        │ BodyPartSlot[4] - Left Leg (0x130)  │
+0x5F0  ├─────────────────────────────────────┤
        │ BodyPartSlot[5] - Right Leg (0x130) │
+0x720  ├─────────────────────────────────────┤
        │ BodyPartSlot[6] - Tail/Wings (0x130)│
+0x850  ├─────────────────────────────────────┤
        │ generation_needed (uint8)           │
+0x851  │ output_valid (uint8)                │
+0x852  │ padding[78]                         │
+0x8A0  ├─────────────────────────────────────┤
        │ VoxelSpriteHeader (16 bytes)        │
+0x8B0  ├─────────────────────────────────────┤
        │ Voxel RGB Data (~0x60000 bytes)     │
        │ Max: 0x20001 voxels × 3 bytes       │
+0x608B0├─────────────────────────────────────┤
        │ Occupancy Bitmap (0x4000 bytes)     │
        │ 2048 uint64_t = 128K bits           │
+0x648B0└─────────────────────────────────────┘
```

---

## 3. Lambda Dispatch Mechanism

### Dispatch Table Location

- **Species Jump Table:** RVA 0x4ECB14 (197 entries, signed rel32)
- **Variant Sub-dispatch:** RVA 0x4ED138 (10 entries)

### Lambda Creation Pattern

Each species case creates lambdas by capturing context:

```cpp
// From FUN_1801437f0 (body painter lambda)
void lambda_body(longlong param_1, undefined8 param_2) {
    int seed = *(int*)(param_1 + 0x10);
    
    // Hash for primary hue: seed + 0x929, seed + 0x5831
    // Hash for saturation: seed + 0x18077
    // Hash for detail: seed + 0x120f2c2a, seed + 0x1eebe6e
    // Hash for brightness: seed + 0x18014, seed + 0x82806
    
    float hue1 = compute_hue(seed + 0x929);
    float hue2 = compute_hue(seed + 0x5831);
    float saturation = ((hash(seed + 0x18077) % 25) + 230.0f);
    
    FUN_18044ab80(param_2, seed + 0x13AF, &colors, &brightness);
}
```

### Lambda Invocation Sequence

```
Lambda Index → Target Painter Function → Part ID

[00] → FUN_1803b2860  (Arm, left)       salt 0x0000
[01] → FUN_18043bb30  (Joint connector) 
[04] → FUN_1803b2860  (Arm, right)      flag 0x82
[05] → FUN_1803c41c0  (Upper leg)
[06] → FUN_18043bb30  (Knee joint)
[09] → FUN_1803d6360  (Lower leg)
[10] → FUN_18043bb30  (Ankle joint)
[13] → FUN_1803ea5b0  (Foot)
[14] → FUN_18043bb30  (Joint)
[17] → FUN_1803b7e60  (Hand)
[18] → FUN_18043bb30  (Joint)
[21] → FUN_1803f6560  (Forearm)
[22] → FUN_18043bb30  (Joint)
[25] → FUN_18040aa20  (Tail)
[26] → FUN_18043bb30  (Joint)
[27] → FUN_18044ab80  (Body core)        salt 0x13AF
[28] → FUN_180443f90  (Body complex)
[29] → FUN_180448700  (Body full entry)
[30] → FUN_18042ac30  (Head structure)   salt 0x3D7
[31] → FUN_1804309d0  (Face features)
[32] → FUN_18044a230  (Head detail)      salt 0xEA
[33] → FUN_18044b4f0  (Accessory)
[34] → FUN_18044b760  (Secondary acc)
```

### Painter Function Signatures

```cpp
// Body painter signature
void painter(sprite* output, uint32_t seed_salt, float* colors, float* params);

// Limb painter signature  
void painter(sprite* output, uint32_t seed, uint32_t part_flags, 
             float* colors, bool is_right_side, uint8_t variant);

// Head painter signature
void painter(sprite* output, uint32_t seed_salt, float* colors, int eye_variant);

// Joint connector (minimal)
void joint_connector(sprite* output, float* colors);
```

---

## 4. Paint Parameters Per Species

### PaintOutput Structure (252 bytes)

```cpp
struct PaintOutput {
    float    base_value;           // +0x00: Default -6.0f (0xC0C00000)
    uint8_t  base_params[20];      // +0x04: Zeroed on init
    uint64_t palette_scale;        // +0x18: Palette scale values
    uint8_t  reserved[20];         // +0x20: Padding
    
    // 6 color slots, 32 bytes each (RGB + modifiers)
    ColorSlot slot[6];             // +0x34, +0x54, +0x74, +0x94, +0xB4, +0xD4
    
    float    weight_final;         // +0xF4: DAT_1804e1290
};

struct ColorSlot {
    float r, g, b;                 // Base RGB
    float intensity;               // Brightness multiplier
    float blend_start, blend_end;  // Gradient range
    float noise_mode;              // 0=flat, 1=noisy
    float reserved;
};
```

### Species-Specific Parameters

| Species ID | Scale | Height | Special Color Config |
|------------|-------|--------|---------------------|
| 4-7 (Dwarf) | 1.0 | 1.5 | Standard skin tones |
| 8-9 (Squirrel) | 1.0 | 0.8 | Fur colors (brown) |
| 10-11 (Monkey) | 1.0 | 0.9 | Fur colors (brown) |
| 16 (Zombie) | 1.0 | 1.0 | base=-3.0, green-gray skin |
| 17-20 (Slimes) | 1.0 | 2.16 | Translucent gel colors |
| 21 (Hedgehog) | 1.0 | 0.8 | Spiky fur |
| 22 (Hornet) | 1.0 | 0.8 | Yellow-black stripes |
| 25 (Troll) | 2.16 | 2.16 | Large scale |
| 26 (Ogre) | 2.16 | 2.16 | Large scale |
| 29-35 (Deposits) | 2.0 | 2.0 | Metallic/gem colors |
| 38 (Dragon) | 2.16 | 2.16 | Custom dragon colors |
| 49 (Cat) | 3.23 | 3.23 | Fur patterns |
| 50 (Dog) | 2.3 | 2.3 | Fur patterns |
| 61 (Bee) | 3.6 | 3.6 | Yellow-black |
| 96 (Golem) | 5.4 | 5.4 | Stone texture |
| 133 (Troll alt) | 6.0 | 6.0 | Large scale |
| 137 (Ogre alt) | 6.0 | 6.0 | Large scale |
| 150 (Giant) | 6.12 | 6.12 | Largest scale |
| 152 (Boss) | 2.72 | 2.72 | Boss coloring |

### Hash Seed Offsets for Color Generation

```
Body Seed Offsets:
  +0x929  : Primary hue component 1
  +0x5831 : Primary hue component 2  
  +0x18077: Saturation (mod 25, add 230)
  +0x18014: Base saturation
  +0x82806: Value/brightness

Detail Seed Offsets:
  +0x120f2c2a: Detail hue 1
  +0x1eebe6e : Detail hue 2

Part Salts:
  +0x13AF : Body core
  +0x3D7  : Face features
  +0xEA   : Hair/accessory
  +0xC823 : Snout configuration
  +0x26D2 : Secondary snout
```

---

## 5. AVX2 Vectorized Regions

### Primary Hash Computation (SIMD)

The hash function uses AVX2 for parallel computation of 4 values:

```cpp
// From FUN_1801437f0 (lines 28-66)
__m128i seeds = _mm_set_epi32(seed, seed, seed + 0x5831, seed + 0x929);
__m128i shifted = _mm_srli_epi32(seeds, 16);
__m128i xor_const = _mm_set1_epi32(0x3D);
__m128i mixed = _mm_xor_si128(_mm_xor_si128(seeds, shifted), xor_const);

// val = mixed * 9 (via shift-add)
__m128i shifted3 = _mm_slli_epi32(mixed, 3);
__m128i mult9 = _mm_add_epi32(mixed, shifted3);

// Step 2: ((val >> 4) ^ val) * 0x27d4eb2d
shifted = _mm_srli_epi32(mult9, 4);
mixed = _mm_xor_si128(mult9, shifted);
__m128i magic = _mm_set1_epi32(0x27d4eb2d);
__m128i result = _mm_mullo_epi32(mixed, magic);

// Step 3: (val >> 15) ^ val
shifted = _mm_srli_epi32(result, 15);
result = _mm_xor_si128(result, shifted);
```

### Width Summation (Vectorized)

```cpp
// Three paths based on count:
// count < 8:  scalar loop
// count < 32: 8-way unrolled  
// count >= 32: 32-way unrolled with vpaddd_avx2

__m256i sum = _mm256_setzero_si256();
for (size_t i = 0; i < count; i += 8) {
    __m256i indices = _mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i*)(data + i)));
    __m256i widths = _mm256_i32gather_epi32(width_table, indices, 4);
    sum = _mm256_add_epi32(sum, widths);
}
// Horizontal sum of 8 lanes
```

### Color Blending (Vector)

```cpp
// Brightness variation with SIMD noise
__m128i hash_const = _mm_set1_epi32(0x4BF19F61);
__m128i pos_hash = _mm_mullo_epi32(coord_hash, hash_const);
pos_hash = _mm_srli_epi32(pos_hash, 16);
pos_hash = _mm_xor_si128(pos_hash, coord_hash);

// Mod 999 for noise range
__m128i mod_magic = _mm_set1_epi32(0xCCCCCCCD);  // Magic for /5
// ... division sequence ...

// Scale to [0.9, 1.0999]
__m128 noise = _mm_cvtepi32_ps(remainder);
noise = _mm_mul_ps(noise, _mm_set1_ps(0.001f * 0.14285f));
noise = _mm_add_ps(noise, _mm_set1_ps(0.9f));
```

---

## 6. Output Sprite Format

### Voxel Sprite Header (at params + 0x8A0)

```cpp
struct VoxelSpriteHeader {
    uint32_t unused_0;       // +0x8A0: Always 0
    uint32_t unused_1;       // +0x8A4: Always 0
    uint32_t unused_2;       // +0x8A8: Always 0
    uint32_t unused_3;       // +0x8AC: Always 0
    uint32_t height;         // Reuses +0x8A4: Sprite height (swapped)
    uint32_t width;          // Reuses +0x8A8: Sprite width
    uint8_t  valid;          // Set to 1 when sprite is valid
    uint8_t  padding[3];
};
```

### Dimension Calculation

```cpp
// Height = (active_parts × 13) + 1
// Width = max_part_width + 1
// Constraint: height × width < 0x20001

uint32_t active_parts = count_enabled_slots(params);
uint32_t sprite_height = active_parts * 13 + 1;
uint32_t sprite_width = compute_max_width(params) + 1;

if (sprite_height >= 0x20000 || sprite_width >= 0x20000) {
    throw "Sprite dimensions exceed capacity";
}
```

### Voxel Data Layout (at params + 0x8B0)

```cpp
// RGB triplets, row-major order
// Total size: width × height × 3 bytes
// Max: 0x60000 bytes (393,216 bytes)

struct VoxelPixel {
    uint8_t r;  // Red (clamped minimum 2)
    uint8_t g;  // Green (clamped minimum 2)
    uint8_t b;  // Blue (clamped minimum 2)
};

// Access: voxel_data[(y * width + x) * 3]

// Color clamping rule:
if (r < 2) r = 2;  // Prevents transparency artifacts
if (g < 2) g = 2;
if (b < 2) b = 2;
```

### Occupancy Bitmap (at params + 0x608B0)

```cpp
// 2048 × uint64_t = 0x4000 bytes
// Bit = 0 means voxel is OCCUPIED
// Bit = 1 means voxel is EMPTY

uint64_t* bitmap = (uint64_t*)(params + 0x608B0);

// Set voxel as occupied:
void set_occupied(uint32_t pixel_index) {
    if (pixel_index < 0x20000) {
        uint32_t qword_idx = pixel_index >> 6;
        uint8_t bit_idx = pixel_index & 0x3F;
        bitmap[qword_idx] &= ~(1ULL << bit_idx);
    }
}

// Check if occupied:
bool is_occupied(uint32_t pixel_index) {
    uint32_t qword_idx = pixel_index >> 6;
    uint8_t bit_idx = pixel_index & 0x3F;
    return (bitmap[qword_idx] & (1ULL << bit_idx)) == 0;
}
```

---

## 7. Post-Processing Steps

### FUN_1803a62b0 - Sprite Validation/Finalization

```cpp
void finalize_sprite(CreatureParams* params) {
    // 1. Verify dimensions are non-zero
    if (params->sprite_header.width == 0 || 
        params->sprite_header.height == 0) {
        params->output_valid = 0;
        return;
    }
    
    // 2. Validate total pixel count
    uint64_t total = (uint64_t)params->sprite_header.width * 
                     params->sprite_header.height;
    if (total >= 0x20001) {
        params->output_valid = 0;
        return;
    }
    
    // 3. Mark as valid
    params->sprite_header.valid = 1;
    params->generation_needed = 0;
}
```

### FUN_18013ab10 - Additional Processing

```cpp
void post_process(CreatureParams* params) {
    // This function appears to perform:
    // 1. Normal map computation (gradient-based)
    // 2. Ambient occlusion approximation
    // 3. Edge detection for outlines
    
    // The exact implementation is complex and involves
    // sampling neighboring voxels for surface normals
}
```

### Output State After Generation

```
params->generation_needed: 0 (cleared)
params->output_valid: 1 (if successful, 0 if empty/error)
params->sprite_header.valid: 1
params->sprite_header.width: computed width
params->sprite_header.height: computed height
params->voxel_data[]: filled RGB values
params->occupancy_bits[]: occupancy mask
params+0x60: body_scale (float)
params+0x68: height (float)
```

---

## References

### Decompilation Sources

| File | Lines | Content |
|------|-------|---------|
| `export-stage3.c` | 30837-33500+ | FUN_18013a5a0 (main generator) |
| `creaturegen-callers.c` | 6688-6697 | FUN_18013a580 (normalize) |
| `creaturegen-lambdas.c` | 1-1600+ | Lambda painter implementations |
| `export-batch.c` | Various | Supporting painter functions |

### Data Segment Constants

| Address | Value | Purpose |
|---------|-------|---------|
| DAT_1804e1290 | ~1.0 | Weight final |
| DAT_1804e1fd4 | ~1.0 | Default scale |
| DAT_1804fb6e8 | 255.0 | Color byte conversion |
| DAT_1804f0350 | ~1.08 | Standard scale |
| DAT_1804f0270 | | Palette defaults |
| DAT_1804f0280-0338 | | Color slot defaults (6×32) |

### Implementation Files

- `creaturegen/generator.h` - Header with structures
- `creaturegen/generator.cpp` - Main generator implementation
- `creaturegen/paint_params.h` - Paint parameter structures
- `creaturegen/paint_params.cpp` - Color generation
- `creaturegen/species_dispatch.h` - Species enumeration
- `creaturegen/species_dispatch.cpp` - Dispatch tables
- `creaturegen/painters/*.cpp` - Individual painter implementations
