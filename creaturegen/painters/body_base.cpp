/**
 * body_base.cpp - Cube World Base Body Voxel Painter Implementation
 * 
 * Reverse engineered from cubeworld-avx2.dll
 * 
 * Key functions implemented:
 *   - paint_body_base: Core body shape rasterizer (FUN_18044ab80)
 *   - paint_body_complex: Full body painter (FUN_180443f90)
 *   - paint_body_full: Entry point (FUN_180448700)
 */

#include "body_base.h"
#include <algorithm>
#include <cmath>

namespace cwo {

// ============================================================================
// CONSTANTS FROM DECOMPILATION
// ============================================================================

// Magic hash constants used throughout
constexpr uint32_t HASH_MULT_Y = 0x26254A26;
constexpr uint32_t HASH_MULT_X = 0x165667B1;
constexpr uint32_t HASH_MULT_Z = 0x27D4EB2F;
constexpr uint32_t HASH_VOXEL = 0x4BF19F61;
constexpr uint32_t HASH_SEED = 0x27D4EB2D;

// Various offset constants seen in decompilation
constexpr uint32_t OFFSET_B319E96B = 0xB319E96B;
constexpr uint32_t OFFSET_DAEED49A = 0xDAEED49A;
constexpr uint32_t OFFSET_02C3BFC9 = 0x02C3BFC9;
constexpr uint32_t OFFSET_2A98AAF8 = 0x2A98AAF8;
constexpr uint32_t OFFSET_526D9627 = 0x526D9627;

// Color/lighting constants
constexpr float DAT_1804fb6e8 = 255.0f;    // Color scale factor as used by THIS port (0..1 float -> byte).
                                           // NOTE: the real 0.2.5 binary stores x0.5 (VA 0x1804fb6e8 = 0.5f, verified)
                                           // and the game unpacks with x2; this port outputs full-range bytes instead.
constexpr float DAT_1804fb6e0 = 0.001f;    // Noise scale (verified at VA 0x1804fb6e0)
constexpr float DAT_1804fe518 = 0.1f;      // Noise multiplier (verified at VA 0x1804fe518)
constexpr float DAT_180502304 = 0.95f;     // Noise base (verified at VA 0x180502304) -- was wrongly 1.0
constexpr float DAT_1804fe514 = 0.8f;      // Color saturation

// ============================================================================
// INTERNAL HELPER FUNCTIONS
// ============================================================================

namespace {

/**
 * Compute per-voxel noise factor
 */
inline float compute_noise(uint32_t hash_state) {
    uint32_t h = (hash_state ^ (hash_state >> 13)) * HASH_VOXEL;
    h ^= (h >> 16);
    return DAT_180502304 + (static_cast<float>(h % 999) * DAT_1804fb6e0 * DAT_1804fe518);
}

/**
 * Interpolate color between start and end based on position
 */
inline void interpolate_color(float& r, float& g, float& b,
                              float start_r, float start_g, float start_b,
                              float end_r, float end_g, float end_b,
                              int32_t pos, int32_t start, int32_t end) {
    if (end == start) {
        r = start_r;
        g = start_g;
        b = start_b;
        return;
    }
    
    float t = static_cast<float>(pos - start) / static_cast<float>(end - start);
    t = std::clamp(t, 0.0f, 1.0f);
    
    r = start_r + (end_r - start_r) * t;
    g = start_g + (end_g - start_g) * t;
    b = start_b + (end_b - start_b) * t;
}

/**
 * Check bounds and write voxel
 * Returns false if index out of bounds (would trigger original crash handler)
 */
inline bool safe_write_voxel(VoxelSprite* sprite, uint32_t index,
                             float r, float g, float b) {
    if (index >= 0x20000) {
        // Original: FUN_18013ae60() - crash/assert
        return false;
    }
    
    write_voxel_f(sprite, index, r, g, b);
    return true;
}

/**
 * Paint a single row of voxels with optional noise
 */
void paint_row(VoxelSprite* sprite,
               int32_t x_start, int32_t x_end,
               int32_t y, int32_t z,
               float r, float g, float b,
               bool apply_noise, uint32_t noise_base) {
    
    int32_t width = sprite->width;
    int32_t height = sprite->height;
    int32_t depth = sprite->depth;
    
    for (int32_t x = x_start; x < x_end; x++) {
        // Bounds checking
        if (x < 0 || x >= width || y < 0 || y >= height || z < 0 || z >= depth) {
            continue;
        }
        
        uint32_t index = voxel_index(x, y, z, width, height);
        
        if (apply_noise) {
            uint32_t hash = noise_base + x * HASH_MULT_X;
            float noise = compute_noise(hash);
            safe_write_voxel(sprite, index, r * noise, g * noise, b * noise);
        } else {
            safe_write_voxel(sprite, index, r, g, b);
        }
    }
}

/**
 * Paint a rectangular region with solid or gradient color
 */
void paint_rect_region(VoxelSprite* sprite,
                       int32_t x_start, int32_t y_start, int32_t z_start,
                       int32_t x_end, int32_t y_end, int32_t z_end,
                       const ColorBlendState* blend) {
    
    int32_t width = sprite->width;
    int32_t height = sprite->height;
    int32_t depth = sprite->depth;
    
    // Clamp to sprite bounds
    x_start = std::max(0, x_start);
    y_start = std::max(0, y_start);
    z_start = std::max(0, z_start);
    x_end = std::min(x_end, width);
    y_end = std::min(y_end, height);
    z_end = std::min(z_end, depth);
    
    bool is_gradient = (blend->blend_start != blend->blend_end);
    bool apply_noise = (blend->noise_mode == 1);
    
    for (int32_t z = z_start; z < z_end; z++) {
        // Compute hash base for this z-layer
        uint32_t z_hash = z * HASH_MULT_Z;
        
        for (int32_t y = y_start; y < y_end; y++) {
            uint32_t yz_hash = z_hash + y * HASH_MULT_Y;
            
            for (int32_t x = x_start; x < x_end; x++) {
                uint32_t index = voxel_index(x, y, z, width, height);
                if (index >= 0x20000) continue;
                
                float r, g, b;
                
                if (is_gradient) {
                    // Interpolate color based on z position
                    if (z < blend->blend_start) {
                        r = blend->start_r;
                        g = blend->start_g;
                        b = blend->start_b;
                    } else if (z >= blend->blend_end) {
                        r = blend->end_r;
                        g = blend->end_g;
                        b = blend->end_b;
                    } else {
                        interpolate_color(r, g, b,
                                          blend->start_r, blend->start_g, blend->start_b,
                                          blend->end_r, blend->end_g, blend->end_b,
                                          z, blend->blend_start, blend->blend_end);
                    }
                } else {
                    r = blend->start_r;
                    g = blend->start_g;
                    b = blend->start_b;
                }
                
                if (apply_noise) {
                    uint32_t hash = yz_hash + x * HASH_MULT_X;
                    float noise = compute_noise(hash);
                    r *= noise;
                    g *= noise;
                    b *= noise;
                }
                
                // Scale to byte range and write
                safe_write_voxel(sprite, index, 
                                 r * DAT_1804fb6e8,
                                 g * DAT_1804fb6e8,
                                 b * DAT_1804fb6e8);
            }
        }
    }
}

} // anonymous namespace

// ============================================================================
// PUBLIC FUNCTION IMPLEMENTATIONS
// ============================================================================

void paint_body_base(VoxelSprite* sprite,
                     uint32_t part_id,
                     const ColorParams* colors,
                     const float* params) {
    
    // Calculate body dimensions from seed
    BodyDimensions dims = calc_body_dims_full(part_id);
    
    // Initialize sprite dimensions
    sprite->width = dims.width;
    sprite->height = dims.height;
    sprite->depth = dims.depth;
    
    // Clear voxel data
    std::memset(sprite->voxels, 0, sizeof(sprite->voxels));
    
    // Initialize coverage bitmap (all bits set = no voxels)
    std::memset(sprite->coverage_bitmap, 0xFF, sizeof(sprite->coverage_bitmap));
    
    // Setup color blending state
    ColorBlendState blend;
    blend.start_r = colors->r / 255.0f;
    blend.start_g = colors->g / 255.0f;
    blend.start_b = colors->b / 255.0f;
    blend.end_r = blend.start_r;
    blend.end_g = blend.start_g;
    blend.end_b = blend.start_b;
    blend.blend_start = 0;
    blend.blend_end = 0;
    blend.noise_mode = 0;
    
    // Paint core body region
    // From decompilation: core body spans roughly center area
    int32_t center_x = dims.width / 2;
    int32_t center_y = dims.height / 2;
    
    // Core torso bounds
    int32_t torso_x_min = center_x - 2;
    int32_t torso_x_max = center_x + 3;
    int32_t torso_y_min = dims.base_y;
    int32_t torso_y_max = dims.base_y + 8;
    int32_t torso_z_min = dims.base_z;
    int32_t torso_z_max = dims.base_z + dims.depth;
    
    // Paint torso
    paint_rect_region(sprite,
                      torso_x_min, torso_y_min, torso_z_min,
                      torso_x_max, torso_y_max, torso_z_max,
                      &blend);
}

void paint_body_complex(VoxelSprite* sprite,
                        uint32_t part_id,
                        const ColorParams* colors,
                        const float* params) {
    
    // Calculate dimensions
    BodyDimensions dims = calc_body_dims_full(part_id);
    
    // Get additional hash values for feature variation
    uint32_t h3 = seed_hash(part_id + 0x15);  // param_2 + 0x15 in decompilation
    uint32_t h4 = seed_hash(part_id + 0x16);
    uint32_t h5 = seed_hash(part_id + 0x17);
    
    // Feature modifiers
    uint32_t shoulder_var = h3 % 3;        // uVar37 = uVar88 % 3
    uint32_t torso_width = h4 & 1;         // uVar43 = (h >> 15 ^ h) & 1
    uint32_t torso_depth = h5 & 1;
    
    // Initialize sprite
    sprite->width = dims.width;
    sprite->height = dims.height;
    sprite->depth = dims.depth;
    
    std::memset(sprite->voxels, 0, sizeof(sprite->voxels));
    std::memset(sprite->coverage_bitmap, 0xFF, sizeof(sprite->coverage_bitmap));
    
    // Setup colors
    ColorBlendState blend;
    blend.start_r = colors->r / 255.0f;
    blend.start_g = colors->g / 255.0f;
    blend.start_b = colors->b / 255.0f;
    blend.end_r = blend.start_r * 0.8f;  // Slight gradient
    blend.end_g = blend.start_g * 0.8f;
    blend.end_b = blend.start_b * 0.8f;
    blend.blend_start = 6;
    blend.blend_end = 12;
    blend.noise_mode = 1;  // Enable noise
    
    int32_t width = sprite->width;
    int32_t height = sprite->height;
    int32_t depth = sprite->depth;
    
    // The decompilation shows complex nested loops painting body sections
    // Key patterns:
    // 1. Main torso: central column of voxels
    // 2. Shoulders: wider at top
    // 3. Hip area: narrower at bottom
    // 4. Carved regions for arms/legs
    
    // Calculate key coordinates from decompilation patterns:
    // uVar87 = 6 - uVar101 (base Y)
    // uVar55 = 10 - uVar6 (base Z)
    // iVar7 = uVar87 + uVar93
    // uVar8 = iVar7 + 0xb (some height calc)
    
    int32_t base_y = dims.base_y;
    int32_t base_z = dims.base_z;
    
    // Paint main torso sections
    // Section 1: Lower torso (hips)
    for (int32_t z = base_z; z < base_z + 5; z++) {
        uint32_t z_hash = z * HASH_MULT_Z;
        
        for (int32_t y = base_y; y < base_y + 6; y++) {
            uint32_t yz_hash = z_hash + y * HASH_MULT_Y;
            
            int32_t x_min = 3;
            int32_t x_max = width - 3;
            
            for (int32_t x = x_min; x < x_max; x++) {
                if (x < 0 || x >= width || y < 0 || y >= height) continue;
                
                uint32_t index = voxel_index(x, y, z, width, height);
                if (index >= 0x20000) continue;
                
                float r = blend.start_r, g = blend.start_g, b = blend.start_b;
                
                // Apply noise
                uint32_t hash = yz_hash + x * HASH_MULT_X;
                float noise = compute_noise(hash);
                
                safe_write_voxel(sprite, index,
                                 r * noise * DAT_1804fb6e8,
                                 g * noise * DAT_1804fb6e8,
                                 b * noise * DAT_1804fb6e8);
            }
        }
    }
    
    // Section 2: Mid torso (chest)
    for (int32_t z = base_z + 5; z < base_z + 10; z++) {
        uint32_t z_hash = z * HASH_MULT_Z;
        
        for (int32_t y = base_y - 1; y < base_y + 8; y++) {
            uint32_t yz_hash = z_hash + y * HASH_MULT_Y;
            
            int32_t x_min = 2;
            int32_t x_max = width - 2;
            
            for (int32_t x = x_min; x < x_max; x++) {
                if (x < 0 || x >= width || y < 0 || y >= height) continue;
                
                uint32_t index = voxel_index(x, y, z, width, height);
                if (index >= 0x20000) continue;
                
                // Interpolate color
                float t = static_cast<float>(z - (base_z + 5)) / 5.0f;
                float r = blend.start_r + (blend.end_r - blend.start_r) * t;
                float g = blend.start_g + (blend.end_g - blend.start_g) * t;
                float b = blend.start_b + (blend.end_b - blend.start_b) * t;
                
                uint32_t hash = yz_hash + x * HASH_MULT_X;
                float noise = compute_noise(hash);
                
                safe_write_voxel(sprite, index,
                                 r * noise * DAT_1804fb6e8,
                                 g * noise * DAT_1804fb6e8,
                                 b * noise * DAT_1804fb6e8);
            }
        }
    }
    
    // Section 3: Upper torso (shoulders)
    for (int32_t z = base_z + 10; z < depth && z < base_z + 14; z++) {
        uint32_t z_hash = z * HASH_MULT_Z;
        
        for (int32_t y = base_y - 2; y < base_y + 10; y++) {
            uint32_t yz_hash = z_hash + y * HASH_MULT_Y;
            
            // Shoulders are wider
            int32_t x_min = 1 + shoulder_var;
            int32_t x_max = width - 1 - static_cast<int32_t>(shoulder_var);
            
            for (int32_t x = x_min; x < x_max; x++) {
                if (x < 0 || x >= width || y < 0 || y >= height) continue;
                
                uint32_t index = voxel_index(x, y, z, width, height);
                if (index >= 0x20000) continue;
                
                float r = blend.end_r;
                float g = blend.end_g;
                float b = blend.end_b;
                
                uint32_t hash = yz_hash + x * HASH_MULT_X;
                float noise = compute_noise(hash);
                
                safe_write_voxel(sprite, index,
                                 r * noise * DAT_1804fb6e8,
                                 g * noise * DAT_1804fb6e8,
                                 b * noise * DAT_1804fb6e8);
            }
        }
    }
    
    // Carve out arm sockets (clear voxels at sides)
    // The decompilation shows many 0x0000 writes creating hollows
    int32_t arm_socket_z = base_z + 11;
    for (int32_t z = arm_socket_z; z < arm_socket_z + 3 && z < depth; z++) {
        for (int32_t y = base_y; y < base_y + 4; y++) {
            // Left socket
            for (int32_t x = 0; x < 3; x++) {
                if (y >= 0 && y < height) {
                    uint32_t index = voxel_index(x, y, z, width, height);
                    if (index < 0x20000) {
                        safe_write_voxel(sprite, index, 0, 0, 0);
                    }
                }
            }
            // Right socket
            for (int32_t x = width - 3; x < width; x++) {
                if (y >= 0 && y < height) {
                    uint32_t index = voxel_index(x, y, z, width, height);
                    if (index < 0x20000) {
                        safe_write_voxel(sprite, index, 0, 0, 0);
                    }
                }
            }
        }
    }
}

void paint_body_full(VoxelSprite* sprite,
                     uint32_t part_id,
                     const ColorParams* colors,
                     const float* params) {
    
    // Initialize sprite dimensions from seed
    BodyDimensions dims = calc_body_dims_full(part_id);
    
    // Set initial header values (matches decompilation pattern)
    // *param_1 = _DAT_18052ef10;
    // param_1[1] = uVar131;
    uint64_t* header = reinterpret_cast<uint64_t*>(sprite);
    header[0] = 0x000D000B000D000B;  // Default dimension pattern
    
    // Initialize voxel data pointer
    uint8_t* voxel_data = sprite->voxels;
    uint64_t* bitmap = sprite->coverage_bitmap;
    
    // Clear bitmap (memset to 0, then operations fill it)
    std::memset(bitmap, 0, 0x4000);  // 16KB bitmap clear
    
    // Set dimensions
    sprite->width = dims.width;
    sprite->height = dims.height;
    sprite->depth = dims.depth;
    
    // Clear voxels
    std::memset(voxel_data, 0, 0x4380);  // memset(_Dst_00,0,0x4380)
    
    // Build color state from parameters
    ColorBlendState local_blend;
    local_blend.start_r = colors->r / 255.0f;
    local_blend.start_g = colors->g / 255.0f;
    local_blend.start_b = colors->b / 255.0f;
    local_blend.end_r = local_blend.start_r;
    local_blend.end_g = local_blend.start_g;
    local_blend.end_b = local_blend.start_b;
    local_blend.blend_start = 0;
    local_blend.blend_end = 0;
    local_blend.noise_mode = 0;
    
    // Call sub-painters
    // FUN_1804828e0 - shoulder/upper body
    paint_shoulders(sprite, &local_blend,
                    dims.half_width, dims.base_y, dims.base_z,
                    dims.width, dims.height, dims.depth);
    
    // Update blend for torso
    local_blend.noise_mode = 1;
    
    // FUN_180482ba0 - torso core
    paint_torso_core(sprite, &local_blend,
                     dims.half_width - 1, dims.base_y + 2, dims.base_z + 2,
                     dims.width, dims.height, dims.depth);
    
    // Paint detail features (eyes, markings, etc)
    // These are painted with specific colors from params
    if (params != nullptr) {
        // Additional detail painting would go here
        // The decompilation shows complex conditional painting
        // based on hash values derived from part_id
    }
    
    // Final call to validate/finalize sprite
    // FUN_1803a62b0(param_1, ...) - finalization
}

void paint_shoulders(VoxelSprite* sprite,
                     const ColorBlendState* blend,
                     int32_t x_start, int32_t y_start,
                     int32_t z_start, int32_t width,
                     int32_t height, int32_t depth) {
    
    // Shoulder painting logic from FUN_1804828e0
    int32_t spr_width = sprite->width;
    int32_t spr_height = sprite->height;
    int32_t spr_depth = sprite->depth;
    
    // Calculate shoulder region bounds
    int32_t shoulder_width = 4;
    int32_t shoulder_height = 3;
    int32_t shoulder_depth = 2;
    
    // Left shoulder
    for (int32_t dz = 0; dz < shoulder_depth; dz++) {
        int32_t z = z_start + dz + 10;  // Upper body
        if (z >= spr_depth) continue;
        
        for (int32_t dy = 0; dy < shoulder_height; dy++) {
            int32_t y = y_start + dy;
            if (y < 0 || y >= spr_height) continue;
            
            for (int32_t dx = 0; dx < shoulder_width; dx++) {
                int32_t x = dx;
                if (x >= spr_width) continue;
                
                uint32_t index = voxel_index(x, y, z, spr_width, spr_height);
                if (index < 0x20000) {
                    float r = blend->start_r * DAT_1804fb6e8;
                    float g = blend->start_g * DAT_1804fb6e8;
                    float b = blend->start_b * DAT_1804fb6e8;
                    safe_write_voxel(sprite, index, r, g, b);
                }
            }
        }
    }
    
    // Right shoulder (mirror)
    for (int32_t dz = 0; dz < shoulder_depth; dz++) {
        int32_t z = z_start + dz + 10;
        if (z >= spr_depth) continue;
        
        for (int32_t dy = 0; dy < shoulder_height; dy++) {
            int32_t y = y_start + dy;
            if (y < 0 || y >= spr_height) continue;
            
            for (int32_t dx = 0; dx < shoulder_width; dx++) {
                int32_t x = spr_width - 1 - dx;
                if (x < 0) continue;
                
                uint32_t index = voxel_index(x, y, z, spr_width, spr_height);
                if (index < 0x20000) {
                    float r = blend->start_r * DAT_1804fb6e8;
                    float g = blend->start_g * DAT_1804fb6e8;
                    float b = blend->start_b * DAT_1804fb6e8;
                    safe_write_voxel(sprite, index, r, g, b);
                }
            }
        }
    }
}

void paint_torso_core(VoxelSprite* sprite,
                      const ColorBlendState* blend,
                      int32_t x_start, int32_t y_start,
                      int32_t z_start, int32_t width,
                      int32_t height, int32_t depth) {
    
    // Core torso painting from FUN_180482ba0
    int32_t spr_width = sprite->width;
    int32_t spr_height = sprite->height;
    int32_t spr_depth = sprite->depth;
    
    // Central column
    int32_t center_x = spr_width / 2;
    int32_t torso_half_w = 2;
    
    for (int32_t z = z_start; z < spr_depth - 2 && z < z_start + 10; z++) {
        uint32_t z_hash = static_cast<uint32_t>(z) * HASH_MULT_Z;
        
        // Variable width based on z (wider at top)
        int32_t width_at_z = torso_half_w + (z - z_start) / 3;
        
        for (int32_t y = y_start; y < spr_height - 2 && y < y_start + 8; y++) {
            uint32_t yz_hash = z_hash + static_cast<uint32_t>(y) * HASH_MULT_Y;
            
            for (int32_t dx = -width_at_z; dx <= width_at_z; dx++) {
                int32_t x = center_x + dx;
                if (x < 0 || x >= spr_width) continue;
                
                uint32_t index = voxel_index(x, y, z, spr_width, spr_height);
                if (index >= 0x20000) continue;
                
                float r = blend->start_r;
                float g = blend->start_g;
                float b = blend->start_b;
                
                // Apply noise if enabled
                if (blend->noise_mode == 1) {
                    uint32_t hash = yz_hash + static_cast<uint32_t>(x) * HASH_MULT_X;
                    float noise = compute_noise(hash);
                    r *= noise;
                    g *= noise;
                    b *= noise;
                }
                
                safe_write_voxel(sprite, index,
                                 r * DAT_1804fb6e8,
                                 g * DAT_1804fb6e8,
                                 b * DAT_1804fb6e8);
            }
        }
    }
}

void clear_region(VoxelSprite* sprite,
                  int32_t x_start, int32_t y_start, int32_t z_start,
                  int32_t x_end, int32_t y_end, int32_t z_end) {
    
    int32_t width = sprite->width;
    int32_t height = sprite->height;
    int32_t depth = sprite->depth;
    
    // Clamp bounds
    x_start = std::max(0, x_start);
    y_start = std::max(0, y_start);
    z_start = std::max(0, z_start);
    x_end = std::min(x_end, width);
    y_end = std::min(y_end, height);
    z_end = std::min(z_end, depth);
    
    // Write zeros to clear
    for (int32_t z = z_start; z < z_end; z++) {
        for (int32_t y = y_start; y < y_end; y++) {
            for (int32_t x = x_start; x < x_end; x++) {
                uint32_t index = voxel_index(x, y, z, width, height);
                if (index < 0x20000) {
                    uint8_t* p = sprite->voxel_ptr(index);
                    p[0] = 0;
                    p[1] = 0;
                    p[2] = 0;
                    
                    // Reset bitmap bit (voxel is now empty)
                    uint8_t bit = static_cast<uint8_t>(index & 0x3F);
                    sprite->coverage_bitmap[index >> 6] |= (1ULL << bit);
                }
            }
        }
    }
}

} // namespace cwo
