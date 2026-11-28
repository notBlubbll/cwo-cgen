/**
 * @file accessories.h
 * @brief Creature accessory painters - wings, fins, spikes, shells, tails, patterns
 * 
 * Reverse engineered from cubeworld-avx2.dll
 * 
 * Key painters:
 *   - FUN_180416850: Wings/fins painter (45269 bytes, most complex)
 *   - FUN_180422b70: Spikes/spines painter (28902 bytes)
 *   - FUN_180429e80: Shell/armor painter (3489 bytes)
 *   - FUN_180422ab0: Pattern/markings painter (189 bytes, simple)
 *   - FUN_18044a230: Tail painter (2358 bytes)
 *   - FUN_18043dfe0: Detail painter 1 - body scales/texture
 *   - FUN_18043f4a0: Detail painter 2 - spots/stripes
 *   - FUN_18043de10: Detail painter 3 - gradient overlay
 *   - FUN_180440600: Pattern painter 1
 *   - FUN_18043c7c0: Pattern painter 2 - circular patterns
 * 
 * Seed Usage:
 *   - Wings: uses Detail seed (param_2 passed through lambda)
 *   - Spikes: uses Body seed + 0xEA offset
 *   - Shells: uses Body seed + 0xC823 offset  
 *   - Patterns: direct Body seed
 *   - Tails: uses Body seed + 0xEA offset
 */

#pragma once

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>

namespace cwo {
namespace creaturegen {

/**
 * @brief Color value passed to painters (RGB 0-255 floats)
 */
struct PainterColor {
    float r, g, b;
    int reserved;  // padding, used for gradient control in some painters
};

/**
 * @brief Voxel sprite structure matching game's internal format
 * 
 * Layout (from decompilation):
 *   offset 0x00: 8 bytes - sprite type/magic
 *   offset 0x04: int width
 *   offset 0x08: int height
 *   offset 0x0C: int depth
 *   offset 0x10: char[width*height*depth*3] - RGB voxel data
 *   offset 0x60010: uint64_t[2048] - presence bitmap (bit set = voxel exists)
 */
struct VoxelSprite {
    uint64_t type_magic;      // 0x00: type identifier
    int width;                // 0x04: X dimension  
    int height;               // 0x08: Y dimension
    int depth;                // 0x0C: Z dimension
    char voxels[0x60000];     // 0x10: RGB data (131072 voxels * 3 bytes)
    uint64_t presence[2048];  // 0x60010: presence bitmap
    
    static constexpr uint32_t MAX_VOXELS = 0x20000; // 131072
    
    void clear() {
        memset(voxels, 0, sizeof(voxels));
        memset(presence, 0, sizeof(presence));
    }
    
    void setVoxel(uint32_t idx, uint8_t r, uint8_t g, uint8_t b) {
        if (idx >= MAX_VOXELS) return;
        char* p = voxels + idx * 3;
        p[0] = static_cast<char>(r);
        p[1] = static_cast<char>(g);
        p[2] = static_cast<char>(b);
        // Set presence bit
        uint64_t& bitmap = presence[idx >> 6];
        uint8_t bit = static_cast<uint8_t>(idx & 0x3F);
        bitmap &= ~(1ULL << bit);  // Clear bit = voxel present (inverted logic)
    }
    
    bool hasVoxel(uint32_t idx) const {
        if (idx >= MAX_VOXELS) return false;
        uint64_t bitmap = presence[idx >> 6];
        uint8_t bit = static_cast<uint8_t>(idx & 0x3F);
        return (bitmap & (1ULL << bit)) == 0;  // Bit clear = present
    }
    
    uint32_t index(int x, int y, int z) const {
        return static_cast<uint32_t>((height * z + y) * width + x);
    }
};

/**
 * @brief Hash function used for seed-based variation
 * Pattern: (seed ^ (seed >> 16) ^ 0x3D) * 9
 *          result = (result ^ (result >> 4)) * 0x27D4EB2D
 *          final = result ^ (result >> 15)
 */
inline uint32_t seedHash(uint32_t seed) {
    uint32_t h = ((seed >> 16) ^ seed ^ 0x3D) * 9;
    h = ((h >> 4) ^ h) * 0x27D4EB2D;
    return (h >> 15) ^ h;
}

/**
 * @brief Multi-stage hash for varied accessory properties
 */
inline uint32_t seedHashN(uint32_t seed, int n) {
    return seedHash(seed + static_cast<uint32_t>(n));
}

// ============================================================================
// Core Box/Ellipsoid Painting Functions (from FUN_18046c690, FUN_18046c9d0, etc.)
// ============================================================================

/**
 * @brief Color gradient calculation between two points
 * Matches FUN_18046de90 behavior
 */
void calculateColorGradient(const PainterColor* colors, float* outRGB, 
                           uint32_t x, uint32_t y, uint32_t z);

/**
 * @brief Paint hollow rectangular box (wireframe edges)
 * Reverse engineered from FUN_18046c690
 * 
 * @param sprite Target voxel sprite
 * @param colors Gradient colors for painting
 * @param startX,startY,startZ Box corner
 * @param sizeX,sizeY,sizeZ Box dimensions
 */
void paintHollowBox(VoxelSprite* sprite, const PainterColor* colors,
                   uint32_t startX, uint32_t startY, uint32_t startZ,
                   int sizeX, int sizeY, int sizeZ);

/**
 * @brief Paint solid ellipsoid
 * Reverse engineered from FUN_18046c9d0
 */
void paintEllipsoid(VoxelSprite* sprite, const PainterColor* colors,
                   uint32_t startX, uint32_t startY, uint32_t startZ,
                   int sizeX, int sizeY, int sizeZ);

/**
 * @brief Paint hollow box variant (different edge logic)
 * Reverse engineered from FUN_18046cc90
 */
void paintHollowBoxVariant(VoxelSprite* sprite, const PainterColor* colors,
                          uint32_t startX, uint32_t startY, uint32_t startZ,
                          int sizeX, int sizeY, int sizeZ);

/**
 * @brief Paint ellipsoid with scale factor
 * Reverse engineered from FUN_18046d030
 */
void paintScaledEllipsoid(VoxelSprite* sprite, const PainterColor* colors,
                         uint32_t startX, uint32_t startY, int startZ,
                         int sizeX, int sizeY, int sizeZ, float scale);

// ============================================================================
// Accessory Painters
// ============================================================================

/**
 * @brief Wing/fin painter
 * Reverse engineered from FUN_180416850 (45269 bytes)
 * 
 * Uses Detail seed. Creates bilateral wing structures with:
 * - Variable wingspan based on seed
 * - Feather/membrane patterns
 * - Gradient coloring from base to tip
 * 
 * @param sprite Output voxel sprite (must be pre-allocated with correct type magic)
 * @param seed Detail seed value
 * @param color Base color for wings
 */
void paintWings(VoxelSprite* sprite, uint32_t seed, const PainterColor* color);

/**
 * @brief Spike/spine painter
 * Reverse engineered from FUN_180422b70 (28902 bytes)
 * 
 * Uses Body seed + 0xEA offset. Creates:
 * - Rows of spikes along spine
 * - Variable spike length/count based on seed
 * - Brightness variation per spike
 * 
 * @param sprite Output voxel sprite
 * @param seed Body seed value (will add 0xEA internally)
 * @param color Base spike color
 */
void paintSpikes(VoxelSprite* sprite, uint64_t seed, const PainterColor* color);

/**
 * @brief Shell/armor painter
 * Reverse engineered from FUN_180429e80 (3489 bytes)
 * 
 * Uses Body seed + 0xC823 offset. Creates protective shell patterns:
 * - Segmented armor plates
 * - Gradient from edge to center
 * 
 * @param sprite Output voxel sprite
 * @param seed Body seed value (will add 0xC823 internally)
 * @param color Base shell color
 */
void paintShell(VoxelSprite* sprite, uint32_t seed, const PainterColor* color);

/**
 * @brief Pattern/marking painter (simple)
 * Reverse engineered from FUN_180422ab0 (189 bytes)
 * 
 * Uses direct Body seed. Creates basic marking patterns with
 * minimal variation - delegates to FUN_18046c9d0 (ellipsoid) + FUN_1803908d0 (finalize)
 * 
 * @param sprite Output voxel sprite
 * @param color Pattern color
 */
void paintMarkings(VoxelSprite* sprite, const PainterColor* color);

/**
 * @brief Tail painter
 * Reverse engineered from FUN_18044a230 (2358 bytes)
 * 
 * Uses Body seed + 0xEA offset. Creates:
 * - Tapered tail shape
 * - Variable length (10-12 voxels based on seed)
 * - Gradient coloring
 * - Optional tuft at end (seed-dependent)
 * 
 * @param sprite Output voxel sprite
 * @param seed Body seed value
 * @param color Base tail color
 */
void paintTail(VoxelSprite* sprite, uint32_t seed, const PainterColor* color);

// ============================================================================
// Detail Painters (body textures, spots, stripes)
// ============================================================================

/**
 * @brief Body scales/texture detail painter
 * Reverse engineered from FUN_18043dfe0 (816 bytes)
 * 
 * Creates scale-like texturing on creature surface.
 * Uses rand() for variation (original uses rand() calls).
 * 
 * @param sprite Output voxel sprite
 * @param seed Base seed
 * @param color Texture color
 */
void paintBodyScales(VoxelSprite* sprite, uint32_t seed, uint64_t color);

/**
 * @brief Spots/stripes pattern painter
 * Reverse engineered from FUN_18043f4a0 (4400 bytes)
 * 
 * Creates circular spot patterns. Called with offsets:
 * - +0x26D2 for one pattern type
 * - +0x2BE3 for another pattern type
 * 
 * @param sprite Output voxel sprite
 * @param seed Pattern seed (with offset already applied)
 * @param color Pattern color
 */
void paintSpots(VoxelSprite* sprite, uint32_t seed, const PainterColor* color);

/**
 * @brief Gradient overlay detail painter
 * Reverse engineered from FUN_18043de10 (461 bytes)
 * 
 * Creates gradient overlays for body coloring.
 * Dimensions computed from seed with modular arithmetic.
 * 
 * @param sprite Output voxel sprite
 * @param seed Pattern seed (typically +0x5BCA from base)
 * @param color Gradient color
 */
void paintGradientOverlay(VoxelSprite* sprite, uint32_t seed, const PainterColor* color);

// ============================================================================
// Pattern Painters
// ============================================================================

/**
 * @brief Pattern painter type 1
 * Reverse engineered from FUN_180440600
 * 
 * Creates body stripe patterns.
 */
void paintStripes(VoxelSprite* sprite, uint32_t seed, const PainterColor* color);

/**
 * @brief Circular pattern painter
 * Reverse engineered from FUN_18043c7c0 (5648 bytes)
 * 
 * Creates circular/ring patterns on body surface.
 * Uses multiple distance-based rings with threshold comparisons.
 * 
 * @param sprite Output voxel sprite
 * @param seed Pattern seed
 * @param color Pattern color
 */
void paintCircularPattern(VoxelSprite* sprite, int seed, const PainterColor* color);

// ============================================================================
// Finalization
// ============================================================================

/**
 * @brief Finalize sprite after painting
 * Matches FUN_1803908d0 behavior - called at end of most painters
 */
void finalizeSprite(VoxelSprite* sprite, int flags);

// ============================================================================
// Species-Specific Accessory Sets
// ============================================================================

/**
 * @brief Species type IDs (from creature generation switch statements)
 */
enum class SpeciesType : int {
    // Cases 0-3: Basic quadrupeds
    Quadruped_A = 0,
    Quadruped_B = 1,
    Quadruped_C = 2,
    Quadruped_D = 3,
    
    // Cases 4-5: Medium creatures
    Medium_A = 4,
    Medium_B = 5,
    
    // Cases 6-7: Flying types
    Flying_A = 6,
    Flying_B = 7,
    
    // Cases 8-9: Aquatic
    Aquatic_A = 8,
    Aquatic_B = 9,
    
    // Additional types continue...
};

/**
 * @brief Accessory attachment points (from lambda captures)
 */
enum class AttachPoint : int {
    Back = 0,       // Wings, spines
    Spine = 1,      // Spikes along back
    Tail = 2,       // Tail attachment
    Shell = 3,      // Shell/armor
    Body = 4,       // Body patterns
    Head = 5,       // Head accessories
};

/**
 * @brief Get accessory set for a species type
 * Based on the lambda selection in FUN_180145690
 */
struct AccessorySet {
    bool hasWings;
    bool hasSpikes;
    bool hasShell;
    bool hasTail;
    bool hasPatterns;
    
    static AccessorySet forSpecies(SpeciesType type, int variant);
};

} // namespace creaturegen
} // namespace cwo
