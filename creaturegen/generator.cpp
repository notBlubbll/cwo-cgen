// generator.cpp - Cube World Omega creature generation implementation
//
// STATUS vs THE REAL 0.2.5 BINARY (verified 2026-12-03, SHA256 574fe21b...):
// This file implements an ABSTRACT atlas-blitting pipeline. It is not a port of
// any function in the 0.2.5 binary: the old citations (FUN_18013a5a0 "main
// generator", FUN_18013a580 "normalize") are 0.2.1-era addresses that lie inside
// FUN_1801362e0 in 0.2.5. The real pipeline is per-part:
//   FUN_1803b8890 (resolve_creature_sprite) -> FUN_180145690 (closure factory)
//   -> one 0x640C0-byte part sprite per (species, part, body, detail, variant).
// The game-data tables referenced below were never loaded/verified, so generator()
// returns early unless init_tables() is called with real data.
//
// Verified fix in this revision: the unsigned-promotion bounds bug in
// render_body_part() (see comment at the bounds check).

#include "generator.h"
#include <algorithm>
#include <cmath>

namespace plasma {
namespace creaturegen {

// Constants from the 0.2.1-era analysis. UNVERIFIED for 0.2.5: the DAT_
// addresses below were not re-anchored to the real binary.
static constexpr float COLOR_SCALE = 1.0f;      // DAT_1804fb6e8
static constexpr float COLOR_DIVISOR = 255.0f; // DAT_1804fef74
static constexpr uint32_t MAX_SPRITE_DIM = 0x20000;
static constexpr uint32_t MAX_VOXEL_COUNT = 0x20001;
static constexpr uint8_t MIN_COLOR_VALUE = 2;

// Placeholder for actual game data addresses
// In a real implementation, these would be loaded from the game DLL or extracted
static SpriteAtlasInfo g_atlas_info = {0, 0, 0, 0};
static const uint32_t* g_width_table = nullptr;   // DAT_18061cdfc
static const uint32_t* g_offset_table = nullptr;  // DAT_18061d1fc  
static const uint32_t* g_color_atlas = nullptr;   // DAT_1805dcdec

// Helper: compute voxel width sum using SIMD-style accumulation
// Original uses AVX2 vpinsrd_avx / vpaddd_avx2 for vectorized summation
uint32_t compute_width_sum(const uint8_t* indices, size_t count,
                           const uint32_t* width_table) {
    if (count == 0 || width_table == nullptr) {
        return 0;
    }
    
    uint32_t sum = 0;
    
    // Original code has three paths:
    // - count < 8: scalar loop
    // - count < 32: 8-way unrolled  
    // - count >= 32: 32-way unrolled with AVX2
    
    // Simplified scalar implementation
    for (size_t i = 0; i < count; ++i) {
        sum += width_table[indices[i]];
    }
    
    return sum;
}

// Helper: render a single body part to the voxel buffer
void render_body_part(const BodyPartSlot& part,
                      uint8_t* voxel_buffer,
                      uint64_t* occupancy,
                      uint32_t width, uint32_t height,
                      int32_t x_offset, int32_t y_offset,
                      const SpriteAtlasInfo& atlas,
                      const uint32_t* width_table,
                      const uint32_t* offset_table,
                      const uint32_t* color_atlas) {
    
    // Validate atlas info
    if (atlas.atlas_dim_x == 0 || atlas.sprite_count == 0 ||
        atlas.cell_width == 0 || atlas.cell_height == 0) {
        return;
    }
    
    auto render_layer = [&](const uint8_t* indices, int64_t count,
                           float r_scale, float g_scale, float b_scale) {
        int32_t x_pos = x_offset;
        
        for (int64_t i = 0; i < count; ++i) {
            uint8_t idx = indices[i];
            
            // Lookup voxel dimensions
            uint32_t voxel_offset = offset_table[idx] * atlas.cell_width;
            uint32_t atlas_x = voxel_offset % atlas.atlas_dim_x;
            uint32_t atlas_y = (voxel_offset / atlas.atlas_dim_x) * atlas.cell_height;
            
            // Check for custom color (when offset matches index)
            float r_mult = COLOR_SCALE;
            float g_mult = COLOR_SCALE;
            float b_mult = COLOR_SCALE;
            
            if (offset_table[idx] == idx) {
                // Use part's custom colors
                r_mult = (part.color_r / COLOR_DIVISOR) * COLOR_SCALE;
                g_mult = (part.color_g / COLOR_DIVISOR) * COLOR_SCALE;
                b_mult = (part.color_b / COLOR_DIVISOR) * COLOR_SCALE;
            }
            
            // Render each column of this voxel piece
            uint32_t voxel_width = width_table[idx];
            uint32_t stride = width + 1;
            
            for (uint32_t dx = 0; dx < voxel_width; ++dx) {
                if (static_cast<uint32_t>(x_pos + dx) > height) continue;
                
                // Render each row (height direction)
                for (uint32_t dy = 0; dy < atlas.cell_height; ++dy) {
                    int32_t out_y = y_offset - dy;
                    if (out_y < 0 || static_cast<uint32_t>(out_y) >= width) continue;
                    
                    // Sample from color atlas
                    uint32_t atlas_idx = (atlas_y + dy) * atlas.atlas_dim_x + atlas_x + dx;
                    uint32_t color = color_atlas[atlas_idx];
                    
                    // Skip transparent pixels (alpha < 0xFF)
                    if ((color >> 24) < 0xFF) continue;
                    
                    // Extract and scale RGB components
                    uint8_t r_raw = color & 0xFF;
                    uint8_t g_raw = (color >> 8) & 0xFF;
                    uint8_t b_raw = (color >> 16) & 0xFF;
                    
                    uint8_t r_out = static_cast<uint8_t>(r_mult * r_raw);
                    uint8_t g_out = static_cast<uint8_t>(g_mult * g_raw);
                    uint8_t b_out = static_cast<uint8_t>(b_mult * b_raw);
                    
                    // Clamp to minimum value (avoid black becoming fully transparent)
                    r_out = std::max(r_out, MIN_COLOR_VALUE);
                    g_out = std::max(g_out, MIN_COLOR_VALUE);
                    b_out = std::max(b_out, MIN_COLOR_VALUE);
                    
                    // Bounds check.
                    // FIX 2026-12-03: `x_pos + dx` promoted to unsigned (int32 + uint32), so
                    // `x_pos + dx >= 0` was always true and a negative x_pos wrapped around
                    // before being used as a buffer index. Use a signed 64-bit column.
                    const int64_t col = static_cast<int64_t>(x_pos) + static_cast<int64_t>(dx);
                    if (out_y >= 0 && col >= 0 &&
                        static_cast<uint32_t>(out_y) < width &&
                        col < static_cast<int64_t>(height)) {
                        
                        uint64_t pixel_idx = static_cast<uint64_t>(stride) * static_cast<uint64_t>(col) + static_cast<uint32_t>(out_y);
                        
                        // Write RGB to voxel buffer
                        size_t byte_idx = pixel_idx * 3;
                        voxel_buffer[byte_idx + 0] = r_out;
                        voxel_buffer[byte_idx + 1] = g_out;
                        voxel_buffer[byte_idx + 2] = b_out;
                        
                        // Clear occupancy bit (0 = occupied, 1 = empty)
                        if (pixel_idx < 0x20000) {
                            uint32_t qword_idx = pixel_idx >> 6;
                            uint8_t bit_idx = pixel_idx & 0x3F;
                            occupancy[qword_idx] &= ~(1ULL << bit_idx);
                        }
                    }
                }
            }
            
            // Advance x position by this voxel's width
            x_pos += width_table[idx];
        }
    };
    
    // Render front layer
    if (part.front_count > 0) {
        render_layer(part.front_indices, part.front_count,
                    part.color_r, part.color_g, part.color_b);
    }
    
    // Render back layer (uses secondary colors)
    if (part.back_count > 0) {
        render_layer(part.back_indices, part.back_count,
                    part.color2_r, part.color2_g, part.color2_b);
    }
}

// Main generator function - ABSTRACT pipeline (NOT FUN_18013a5a0; see file header).
void generator(GenerationBuffer* params, PaintOutput* paint_out) {
    if (params == nullptr) return;
    
    // Check if generation is needed
    if (params->generation_needed != 1) {
        return;
    }
    
    // Validate atlas info loaded
    if (g_atlas_info.atlas_dim_x == 0) {
        // In production, this would load from game data
        // For now, skip generation
        return;
    }
    
    // Count active body parts and compute dimensions
    uint32_t active_parts = 0;
    uint32_t max_width = 1;
    
    for (size_t i = 0; i < NUM_BODY_PARTS; ++i) {
        const BodyPartSlot& part = params->body_parts[i];
        
        if (part.enabled != 1) continue;
        
        // Compute width for this part's front and back layers
        uint32_t front_width = 1;
        if (part.front_count > 0) {
            front_width = compute_width_sum(part.front_indices, 
                                           part.front_count, g_width_table) + 1;
        }
        
        uint32_t back_width = 1;
        if (part.back_count > 0) {
            back_width = compute_width_sum(part.back_indices,
                                          part.back_count, g_width_table) + 1;
        }
        
        uint32_t part_width = front_width + back_width;
        max_width = std::max(max_width, part_width);
        
        ++active_parts;
    }
    
    // Check for special body part at slot 7 (offset 0x720)
    // This is used for wings/tails on some creatures
    // Access would be: params->body_parts[5].xxx at +0x720 offset
    // (Note: slot 5 ends at 0x720, so "slot 7" is an extended structure)
    
    // Handle empty creature
    if (active_parts == 0) {
        params->output_valid = 0;
        // params[0x89C] = 0 in original
        params->generation_needed = 0;
        return;
    }
    
    // Compute sprite dimensions
    // Height = (active_parts * 13) + 1 (each part gets 13 rows)
    // Width = max_width + 1
    uint32_t sprite_height = active_parts * 13 + 1;
    uint32_t sprite_width = max_width + 1;
    
    // Validate dimensions
    if (sprite_height >= MAX_SPRITE_DIM || sprite_width >= MAX_SPRITE_DIM) {
        throw std::runtime_error("Sprite dimensions exceed fixed voxel capacity");
    }
    
    uint64_t total_pixels = static_cast<uint64_t>(sprite_height) * sprite_width;
    if (total_pixels >= MAX_VOXEL_COUNT) {
        throw std::runtime_error("Sprite dimensions exceed fixed voxel capacity");
    }
    
    // Initialize sprite header
    params->sprite_header.unknown0 = 0;
    params->sprite_header.unknown1 = 0;
    params->sprite_header.unknown2 = 0;
    params->sprite_header.unknown3 = 0;
    params->sprite_header.height = sprite_width;  // Note: swapped in original
    params->sprite_header.width = sprite_height;
    params->sprite_header.valid = 1;
    params->sprite_header.padding[0] = 0;
    params->sprite_header.padding[1] = 0;
    params->sprite_header.padding[2] = 0;
    
    // Clear voxel buffer
    if (sprite_height > 0) {
        std::memset(params->voxel_data, 0, total_pixels * 3);
    }
    
    // Clear occupancy bitmap
    std::memset(params->occupancy_bits, 0, 0x4000);
    
    // Render each active body part
    int32_t y_position = 0;
    int32_t row_offset = sprite_height - 1;
    
    for (size_t slot = 0; slot < NUM_BODY_PARTS; ++slot) {
        const BodyPartSlot& part = params->body_parts[slot];
        
        if (part.enabled != 1) continue;
        
        // Render this body part
        render_body_part(part,
                        params->voxel_data,
                        params->occupancy_bits,
                        sprite_width, sprite_height,
                        y_position, row_offset - (y_position * 13),
                        g_atlas_info,
                        g_width_table,
                        g_offset_table,
                        g_color_atlas);
        
        ++y_position;
    }
    
    // Post-processing: UNVERIFIED. The names FUN_1803a62B0 ("finishMesh") and
    // FUN_18013ab10 come from the 0.2.1-era analysis; 0x18013AB10 is inside
    // FUN_1801362e0 in 0.2.5 and is not a sprite post-processor.
    // Nothing here has been matched to the real binary.
    
    // Mark generation complete
    params->generation_needed = 0;
}

// Normalizer wrapper - ABSTRACT (NOT FUN_18013a580; see file header).
void normalize(GenerationBuffer* params) {
    // Create temporary paint output on stack (252 bytes)
    PaintOutput local_paint;
    std::memset(&local_paint, 0, sizeof(PaintOutput));
    
    // Call the main generator
    generator(params, &local_paint);
    
    // The paint output is discarded after this call
    // The generator fills computed fields directly in params:
    // - body_scale at offset +0x60
    // - height at offset +0x68
    // These are set by the generator based on voxel dimensions
}

// Initialization function to load game data tables
// Must be called before using generator()
void init_tables(const SpriteAtlasInfo& atlas,
                const uint32_t* width_table,
                const uint32_t* offset_table,
                const uint32_t* color_atlas) {
    g_atlas_info = atlas;
    g_width_table = width_table;
    g_offset_table = offset_table;
    g_color_atlas = color_atlas;
}

} // namespace creaturegen
} // namespace plasma
