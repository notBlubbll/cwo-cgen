/**
 * body_base.h - Cube World Base Body Voxel Painter
 * 
 * Reverse engineered from cubeworld-avx2.dll functions:
 *   - FUN_18044ab80: Base body voxel rasterizer (~250 lines)
 *   - FUN_180443f90: Complex body painter (~2588 lines) 
 *   - FUN_180448700: Body voxel painter with multiple sub-painters
 *
 * Painter signature: painter(sprite*, part_id, float colors*, float params*)
 */

#pragma once

#include <cstdint>
#include <cstring>
#include <cmath>

namespace cwo {

// ============================================================================
// SPRITE STRUCTURE
// ============================================================================

/**
 * Voxel sprite structure used for creature body parts
 * 
 * Memory layout:
 *   +0x0000: width (int32)
 *   +0x0004: height (int32)  
 *   +0x0008: depth (int32)
 *   +0x000C: z_dim (int32)
 *   +0x0010: voxels[131072 * 3] - 3 bytes per voxel (RGB)
 *   +0x60010: more data...
 *   +0x18004 (from sprite+2): coverage bitmap (16KB = 2048 uint64_t)
 * 
 * Total size: at least 0x60010 + 0x4380 for the bitmap
 */
struct alignas(16) VoxelSprite {
    int32_t width;      // +0x00: Width in voxels (typically 11-13 for body)
    int32_t height;     // +0x04: Height in voxels (typically 13-17 for body)
    int32_t depth;      // +0x08: Depth dimension
    int32_t z_dim;      // +0x0C: Z dimension / layer count
    
    // Voxel data follows at +0x10
    // Each voxel is 3 bytes: R, G, B
    // Max 131072 voxels (0x20000) = 393216 bytes
    uint8_t voxels[131072 * 3];  // +0x10: RGB voxel data
    
    // Gap/reserved space
    uint8_t reserved[0x4380];    // Alignment padding
    
    // Coverage bitmap at offset 0x18004 from sprite base
    // Each bit indicates if voxel at that index is "covered"
    // 0x4000 bytes = 16KB = 2048 uint64_t entries
    // Bit clear (AND with mask) means voxel is set/visible
    uint64_t coverage_bitmap[2048];  // 16KB bitmap
    
    // Helper methods
    inline uint8_t* voxel_ptr(uint32_t index) {
        return &voxels[index * 3];
    }
    
    inline void set_voxel(uint32_t index, uint8_t r, uint8_t g, uint8_t b) {
        if (index >= 0x20000) return; // Bounds check
        uint8_t* p = voxel_ptr(index);
        p[0] = r;
        p[1] = g;
        p[2] = b;
        
        // Clear coverage bit - indicates voxel is set
        uint8_t bit = index & 0x3F;
        coverage_bitmap[index >> 6] &= ~(1ULL << bit);
    }
    
    inline bool is_voxel_set(uint32_t index) const {
        if (index >= 0x20000) return false;
        uint8_t bit = index & 0x3F;
        return (coverage_bitmap[index >> 6] & (1ULL << bit)) == 0;
    }
};

// Verify structure layout
static_assert(offsetof(VoxelSprite, voxels) == 0x10, "voxels offset mismatch");

// ============================================================================
// HASH/RNG FUNCTIONS
// ============================================================================

/**
 * Primary hash function used for dimension/feature calculation
 * Based on xorshift-multiply pattern with constants from decompilation
 */
inline uint32_t seed_hash(uint32_t seed) {
    uint32_t x = (seed ^ (seed >> 16) ^ 0x3D) * 9;
    x = (x ^ (x >> 4)) * 0x27D4EB2D;
    return x ^ (x >> 15);
}

/**
 * Secondary hash for per-voxel variation
 * Uses different constants for local noise
 */
inline uint32_t voxel_hash(uint32_t x) {
    uint32_t h = (x ^ (x >> 13)) * 0x4BF19F61;
    return h ^ (h >> 16);
}

/**
 * Combined hash for coordinate-based RNG
 * Uses the magic constants 0x26254A26 and 0x165667B1
 */
inline uint32_t coord_hash(uint32_t y, uint32_t x) {
    return y * 0x26254A26 + x * 0x165667B1;
}

// ============================================================================
// BODY DIMENSION CALCULATION
// ============================================================================

/**
 * Calculate body dimensions from creature seed
 * 
 * @param seed Creature generation seed (part_id parameter)
 * @param out_width Output width (11-13 range for humanoids)
 * @param out_height Output height (13-17 range)
 * @param out_depth Output depth
 */
inline void calc_body_dimensions(uint32_t seed, 
                                  int32_t& out_width, 
                                  int32_t& out_height,
                                  int32_t& out_depth) {
    // Hash sequence to derive dimensions
    uint32_t h0 = seed_hash(seed);
    uint32_t h1 = seed_hash(seed + 1);
    uint32_t h2 = seed_hash(seed + 2);
    
    // Width: (hash % 3) + 11 -> range [11, 13]
    // The decompilation shows: uVar99 = uVar15 * 2 & 2 (gives 0 or 2)
    // Then local_178 = uVar99 + 10 -> gives 10 or 12
    // So effective width range is [10, 12] in some cases
    uint32_t width_var = (h0 * 2) & 2;  // 0 or 2
    out_width = static_cast<int32_t>(width_var + 10);
    
    // Height derives from additional hash
    // uVar93 = (h1 >> 15 ^ h1) & 1 -> 0 or 1
    // local_110 = h2 & 1
    // Height builds from these
    uint32_t h1_bit = h1 & 1;  // 0 or 1
    uint32_t h2_bit = h2 & 1;  // 0 or 1
    
    // Base height 11, plus variation
    out_height = static_cast<int32_t>(11 + h2_bit);
    
    // Depth typically matches or relates to height
    out_depth = out_height;
}

/**
 * Alternative dimension calculation matching the original more closely
 * From FUN_180448700 decompilation
 */
struct BodyDimensions {
    int32_t width;          // iVar1 in decompilation
    int32_t height;         // iVar41
    int32_t depth;          // iVar45
    int32_t half_width;     // uVar36
    int32_t center_offset;  // uVar101
    int32_t base_y;         // uVar87
    int32_t base_z;         // uVar55
};

inline BodyDimensions calc_body_dims_full(uint32_t seed) {
    BodyDimensions dims;
    
    uint32_t h0 = seed_hash(seed);
    uint32_t h1 = seed_hash(seed + 1);
    uint32_t h2 = seed_hash(seed + 2);
    
    // From decompilation patterns:
    // uVar99 = uVar15 * 2 & 2;
    // local_178 = (ulonglong)(uVar99 + 10);
    uint32_t width_var = (h0 * 2) & 2;  // 0 or 2
    
    // uVar93 = (h1 >> 15 ^ h1) & 1
    uint32_t h1_mod = h1 & 1;
    
    // local_110 = h2 & 1
    // uVar16 = uVar16 + 0xb  (so 11 or 12)
    uint32_t h2_mod = h2 & 1;
    uint32_t height_base = h2_mod + 11;
    
    // uVar36 = uVar99 + 10 >> 1  (half width)
    uint32_t half_w = (width_var + 10) >> 1;
    
    // uVar101 = uVar93 + 0xb >> 1
    uint32_t center_off = (h1_mod + 11) >> 1;
    
    dims.width = static_cast<int32_t>(width_var + 10);
    dims.half_width = static_cast<int32_t>(half_w);
    dims.center_offset = static_cast<int32_t>(center_off);
    dims.base_y = static_cast<int32_t>(6 - center_off);
    dims.height = static_cast<int32_t>(height_base);
    dims.base_z = static_cast<int32_t>(10 - (height_base >> 1));
    dims.depth = dims.height;  // Often same
    
    return dims;
}

// ============================================================================
// COLOR STRUCTURES
// ============================================================================

/**
 * Color parameters passed to painter functions
 * Corresponds to param_3 in the decompilation
 */
struct ColorParams {
    float r;        // +0x00: Red component (0-255 as float)
    float g;        // +0x04: Green component
    float b;        // +0x08: Blue component
    // Additional color data may follow
};

/**
 * Blending state for gradient colors
 * Used when local_1a4 != local_194 (different start/end colors)
 */
struct ColorBlendState {
    float start_r, start_g, start_b;
    float end_r, end_g, end_b;
    int32_t blend_start;    // local_1a4
    int32_t blend_end;      // local_194
    int32_t noise_mode;     // local_184: 0=solid, 1=noisy
};

// ============================================================================
// VOXEL WRITING FUNCTIONS
// ============================================================================

/**
 * Color normalization factor
 * DAT_1804fb6e8 = 1.0f / 255.0f typically, but used as 255.0f here
 */
constexpr float COLOR_SCALE = 255.0f;
constexpr float COLOR_INV_SCALE = 1.0f / 255.0f;

/**
 * Noise parameters from decompilation
 */
constexpr float NOISE_BASE = 0.95f;     // DAT_180502304 -- VERIFIED in the real 0.2.5 binary (was wrongly 1.0f)
constexpr float NOISE_SCALE = 0.001f;   // DAT_1804fb6e0  
constexpr float NOISE_MULT = 0.1f;      // DAT_1804fe518

/**
 * Write a voxel with bounds checking and bitmap update
 * 
 * @param sprite Target sprite
 * @param index Linear voxel index
 * @param r Red (0-255)
 * @param g Green (0-255)
 * @param b Blue (0-255)
 */
inline void write_voxel(VoxelSprite* sprite, uint32_t index, 
                        uint8_t r, uint8_t g, uint8_t b) {
    if (index >= 0x20000) {
        // Original calls FUN_18013ae60() on overflow - likely assert/crash
        return;
    }
    
    uint8_t* dst = sprite->voxel_ptr(index);
    dst[0] = r;
    dst[1] = g;
    dst[2] = b;
    
    // Clear coverage bitmap bit
    uint8_t bit = static_cast<uint8_t>(index & 0x3F);
    sprite->coverage_bitmap[index >> 6] &= 
        (~(1ULL << bit)) | (0xFFFFFFFFFFFFFFFEULL >> (64 - bit));
}

/**
 * Write voxel from float colors (pre-scaled 0-255)
 */
inline void write_voxel_f(VoxelSprite* sprite, uint32_t index,
                          float r, float g, float b) {
    write_voxel(sprite, index, 
                static_cast<uint8_t>(r),
                static_cast<uint8_t>(g),
                static_cast<uint8_t>(b));
}

/**
 * Write voxel with noise modulation
 * Applies per-voxel brightness variation using hash
 */
inline void write_voxel_noisy(VoxelSprite* sprite, uint32_t index,
                              float r, float g, float b,
                              uint32_t noise_seed) {
    uint32_t h = voxel_hash(noise_seed);
    float noise = NOISE_BASE + (static_cast<float>(h % 999) * NOISE_SCALE * NOISE_MULT);
    
    write_voxel_f(sprite, index,
                  noise * r,
                  noise * g,
                  noise * b);
}

/**
 * Calculate linear voxel index from 3D coordinates
 * 
 * @param x X coordinate
 * @param y Y coordinate (row)
 * @param z Z coordinate (layer)
 * @param width Sprite width
 * @param height Sprite height
 */
inline uint32_t voxel_index(int32_t x, int32_t y, int32_t z,
                            int32_t width, int32_t height) {
    return static_cast<uint32_t>((z * height + y) * width + x);
}

// ============================================================================
// PAINTER FUNCTION DECLARATIONS
// ============================================================================

/**
 * Base body voxel rasterizer (FUN_18044ab80)
 * 
 * Paints the core body shape for humanoid creatures.
 * 
 * @param sprite Output sprite buffer (must be pre-allocated)
 * @param part_id Part identifier / seed for dimension calculation
 * @param colors Color parameters (RGB as floats)
 * @param params Additional generation parameters (nullable)
 */
void paint_body_base(VoxelSprite* sprite, 
                     uint32_t part_id,
                     const ColorParams* colors,
                     const float* params);

/**
 * Complex body painter (FUN_180443f90)
 * 
 * Full body structure painter with multiple sub-components:
 * - Torso shape
 * - Shoulder areas
 * - Neck connection
 * - Hip regions
 * 
 * @param sprite Output sprite buffer
 * @param part_id Part identifier / seed
 * @param colors Color parameters
 * @param params Additional parameters
 */
void paint_body_complex(VoxelSprite* sprite,
                        uint32_t part_id,
                        const ColorParams* colors,
                        const float* params);

/**
 * Body painter entry point (FUN_180448700)
 * 
 * Main entry that calls sub-painters and applies final touches.
 * 
 * @param sprite Output sprite buffer
 * @param part_id Part identifier / seed
 * @param colors Color parameters  
 * @param params Additional parameters
 */
void paint_body_full(VoxelSprite* sprite,
                     uint32_t part_id,
                     const ColorParams* colors,
                     const float* params);

// ============================================================================
// HELPER SUB-PAINTERS
// ============================================================================

/**
 * Paint shoulder region (called from FUN_1804828e0)
 */
void paint_shoulders(VoxelSprite* sprite,
                     const ColorBlendState* blend,
                     int32_t x_start, int32_t y_start,
                     int32_t z_start, int32_t width,
                     int32_t height, int32_t depth);

/**
 * Paint torso core (called from FUN_180482ba0)
 */
void paint_torso_core(VoxelSprite* sprite,
                      const ColorBlendState* blend,
                      int32_t x_start, int32_t y_start,
                      int32_t z_start, int32_t width,
                      int32_t height, int32_t depth);

/**
 * Clear/carve out voxels in region (zero out)
 */
void clear_region(VoxelSprite* sprite,
                  int32_t x_start, int32_t y_start, int32_t z_start,
                  int32_t x_end, int32_t y_end, int32_t z_end);

} // namespace cwo
