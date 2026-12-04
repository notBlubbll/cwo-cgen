/**
 * @file accessories.cpp
 * @brief Creature accessory painters implementation
 * 
 * Reverse engineered from cubeworld-avx2.dll
 * Functions: FUN_180416850, FUN_180422b70, FUN_180429e80, FUN_180422ab0,
 *            FUN_18044a230, FUN_18043dfe0, FUN_18043f4a0, FUN_18043de10,
 *            FUN_180440600, FUN_18043c7c0
 */

#include "accessories.h"
#include <algorithm>

namespace cwo {
namespace creaturegen {

// ============================================================================
// Constants from data section (DAT_1804e*)
// ============================================================================

static constexpr float SCALE_FACTOR = 0.5f;    // DAT_1804e16e8 (verified from binary)
static constexpr float INV_SCALE = 0.001f;     // DAT_1804e16e0 (1/999)
static constexpr float BRIGHTNESS_BASE = 0.6f; // DAT_1804e81a4
static constexpr float BRIGHTNESS_VAR = 0.004f;// DAT_1804e44f8
static constexpr float COLOR_OFFSET = 0.1f;    // DAT_1804e45ac
static constexpr float TWO_PI = 6.283185f;     // DAT_1804e1fd8
static constexpr float HALF = 0.5f;            // DAT_1804e1290
static constexpr float QUARTER = 0.25f;        // DAT_1804e4580
static constexpr float EIGHTH = 0.125f;        // DAT_1804e4510

// Type magic values for different sprite types
static constexpr uint64_t MAGIC_WINGS   = 0x0000001000000010ULL; // DAT_180513ab0
static constexpr uint64_t MAGIC_SPIKES  = 0x0000000E00000007ULL; // DAT_180513b10
static constexpr uint64_t MAGIC_SHELL   = 0x0000000D00000007ULL; // DAT_180513b20
static constexpr uint64_t MAGIC_MARKS   = 0x0000000800000008ULL; // DAT_180513b00
static constexpr uint64_t MAGIC_TAIL    = 0x0000000B0000000BULL; // DAT_180513e00
static constexpr uint64_t MAGIC_SCALES  = 0x0000000500000005ULL; // DAT_180513d60
static constexpr uint64_t MAGIC_SPOTS   = 0x0000000900000008ULL; // DAT_180513d70 base
static constexpr uint64_t MAGIC_PATTERN = 0x0000000600000006ULL; // DAT_180513c60

// ============================================================================
// Color Gradient Calculation (FUN_18046de90)
// ============================================================================

void calculateColorGradient(const PainterColor* colors, float* outRGB,
                           uint32_t x, uint32_t y, uint32_t z) {
    // Simple linear interpolation between start and end colors
    // The gradient direction is based on the reserved field
    const PainterColor& start = colors[0];
    const PainterColor& end = colors[1];
    
    float t = 0.0f;
    if (start.reserved != end.reserved) {
        t = static_cast<float>(z) / static_cast<float>(end.reserved - start.reserved);
        t = std::clamp(t, 0.0f, 1.0f);
    }
    
    outRGB[0] = start.r + t * (end.r - start.r);
    outRGB[1] = start.g + t * (end.g - start.g);
    outRGB[2] = start.b + t * (end.b - start.b);
}

// ============================================================================
// Core Box/Ellipsoid Painters (FUN_18046c690, FUN_18046c9d0, etc.)
// ============================================================================

void paintHollowBox(VoxelSprite* sprite, const PainterColor* colors,
                   uint32_t startX, uint32_t startY, uint32_t startZ,
                   int sizeX, int sizeY, int sizeZ) {
    if (sizeX <= 0 || sizeY <= 0 || sizeZ <= 0) return;
    
    uint32_t endX = startX + static_cast<uint32_t>(sizeX);
    uint32_t endY = startY + static_cast<uint32_t>(sizeY);
    uint32_t endZ = startZ + static_cast<uint32_t>(sizeZ);
    
    float rgb[3];
    
    for (uint32_t x = startX; x < endX; ++x) {
        bool xEdge = (x == startX || x == endX - 1);
        for (uint32_t y = startY; y < endY; ++y) {
            bool yEdge = (y == startY || y == endY - 1);
            for (uint32_t z = startZ; z < endZ; ++z) {
                bool zEdge = (z == startZ || z == endZ - 1);
                
                // Only paint edges (hollow box)
                if (!xEdge && !yEdge && !zEdge) continue;
                
                // Bounds check
                if (static_cast<int>(x) >= sprite->width ||
                    static_cast<int>(y) >= sprite->height ||
                    static_cast<int>(z) >= sprite->depth) continue;
                
                calculateColorGradient(colors, rgb, x, y, z);
                
                uint32_t idx = sprite->index(
                    static_cast<int>(x),
                    static_cast<int>(y),
                    static_cast<int>(z)
                );
                sprite->setVoxel(idx,
                    static_cast<uint8_t>(rgb[0] * SCALE_FACTOR),
                    static_cast<uint8_t>(rgb[1] * SCALE_FACTOR),
                    static_cast<uint8_t>(rgb[2] * SCALE_FACTOR)
                );
            }
        }
    }
}

void paintEllipsoid(VoxelSprite* sprite, const PainterColor* colors,
                   uint32_t startX, uint32_t startY, uint32_t startZ,
                   int sizeX, int sizeY, int sizeZ) {
    if (sizeX <= 0 || sizeY <= 0 || sizeZ <= 0) return;
    
    // Center and radius calculation
    float centerX = static_cast<float>(startX) + static_cast<float>(sizeX) * 0.5f;
    float centerY = static_cast<float>(startY) + static_cast<float>(sizeY) * 0.5f;
    float centerZ = static_cast<float>(startZ) + static_cast<float>(sizeZ) * 0.5f;
    
    float invRadX = TWO_PI / static_cast<float>(sizeX);
    float invRadY = TWO_PI / static_cast<float>(sizeY);
    float invRadZ = TWO_PI / static_cast<float>(sizeZ);
    
    float rgb[3];
    
    for (uint32_t x = startX; x < startX + sizeX; ++x) {
        float dx = invRadX * (centerX - (static_cast<float>(x) + 0.5f));
        float dx2 = dx * dx;
        
        for (uint32_t y = startY; y < startY + sizeY; ++y) {
            float dy = invRadY * (centerY - (static_cast<float>(y) + 0.5f));
            float dxy2 = dx2 + dy * dy;
            
            for (uint32_t z = startZ; z < startZ + sizeZ; ++z) {
                float dz = invRadZ * (centerZ - (static_cast<float>(z) + 0.5f));
                
                // Inside ellipsoid?
                if (dxy2 + dz * dz > HALF) continue;
                
                // Bounds check
                if (static_cast<int>(x) >= sprite->width ||
                    static_cast<int>(y) >= sprite->height ||
                    static_cast<int>(z) >= sprite->depth) continue;
                
                calculateColorGradient(colors, rgb, x, y, z);
                
                uint32_t idx = sprite->index(
                    static_cast<int>(x),
                    static_cast<int>(y),
                    static_cast<int>(z)
                );
                sprite->setVoxel(idx,
                    static_cast<uint8_t>(rgb[0] * SCALE_FACTOR),
                    static_cast<uint8_t>(rgb[1] * SCALE_FACTOR),
                    static_cast<uint8_t>(rgb[2] * SCALE_FACTOR)
                );
            }
        }
    }
}

void paintHollowBoxVariant(VoxelSprite* sprite, const PainterColor* colors,
                          uint32_t startX, uint32_t startY, uint32_t startZ,
                          int sizeX, int sizeY, int sizeZ) {
    if (sizeX <= 0 || sizeY <= 0 || sizeZ <= 0) return;
    
    uint32_t endX = startX + static_cast<uint32_t>(sizeX);
    uint32_t endY = startY + static_cast<uint32_t>(sizeY);
    uint32_t endZ = startZ + static_cast<uint32_t>(sizeZ);
    
    float rgb[3];
    
    for (uint32_t x = startX; x < endX; ++x) {
        bool xEdge = (x == startX || x == endX - 1);
        bool xInner = (x != startX && x != endX - 1);
        
        for (uint32_t y = startY; y < endY; ++y) {
            bool yEdge = (y == startY || y == endY - 1);
            bool yInner = (y != startY && y != endY - 1);
            
            for (uint32_t z = startZ; z < endZ; ++z) {
                bool zEdge = (z == startZ || z == endZ - 1);
                bool zInner = (z != startZ && z != endZ - 1);
                
                // Different logic for variant: interior faces only on z edges
                if (xInner && yInner && !zEdge) continue;
                if (xInner && yInner && zInner) continue;
                
                // Bounds check
                if (static_cast<int>(x) >= sprite->width ||
                    static_cast<int>(y) >= sprite->height ||
                    static_cast<int>(z) >= sprite->depth) continue;
                
                calculateColorGradient(colors, rgb, x, y, z);
                
                uint32_t idx = sprite->index(
                    static_cast<int>(x),
                    static_cast<int>(y),
                    static_cast<int>(z)
                );
                sprite->setVoxel(idx,
                    static_cast<uint8_t>(rgb[0] * SCALE_FACTOR),
                    static_cast<uint8_t>(rgb[1] * SCALE_FACTOR),
                    static_cast<uint8_t>(rgb[2] * SCALE_FACTOR)
                );
            }
        }
    }
}

void paintScaledEllipsoid(VoxelSprite* sprite, const PainterColor* colors,
                         uint32_t startX, uint32_t startY, int startZ,
                         int sizeX, int sizeY, int sizeZ, float scale) {
    // Scale affects the distance threshold
    float threshold = HALF * scale;
    paintEllipsoid(sprite, colors, startX, startY, static_cast<uint32_t>(startZ),
                   sizeX, sizeY, sizeZ);
}

// ============================================================================
// Wing/Fin Painter (FUN_180416850)
// ============================================================================

void paintWings(VoxelSprite* sprite, uint32_t seed, const PainterColor* color) {
    // Initialize sprite
    sprite->type_magic = MAGIC_WINGS;
    sprite->clear();
    
    // Generate wing dimensions from seed
    uint32_t h = seedHash(seed);
    int wingspan = static_cast<int>((h % 50) + 80);  // 80-130
    float brightness = BRIGHTNESS_BASE + INV_SCALE * static_cast<float>(h % 999) * BRIGHTNESS_VAR;
    
    // Wing dimensions
    sprite->width = 16;
    sprite->height = 16;
    sprite->depth = wingspan / 5;
    
    // Create gradient colors
    PainterColor startColor = *color;
    PainterColor endColor = *color;
    startColor.reserved = 0;
    endColor.reserved = sprite->depth;
    
    // Add color offset for end (wing tips lighter)
    endColor.r = std::min(255.0f, color->r + COLOR_OFFSET * 255);
    endColor.g = std::min(255.0f, color->g + COLOR_OFFSET * 255);
    endColor.b = std::min(255.0f, color->b + COLOR_OFFSET * 255);
    
    PainterColor colors[2] = { startColor, endColor };
    
    // Paint wing structure
    // Base attachment (thicker near body)
    paintHollowBox(sprite, colors, 5, 4, 0, 14, 8, 8);
    
    // Mid-wing (tapered)
    uint32_t h2 = seedHash(seed + 3);
    int midVariant = (h2 & 1) ? 1 : 0;
    paintHollowBox(sprite, colors, 4 + midVariant, 5, 8, 10, 7, 6);
    
    // Wing tip (narrowest)
    paintHollowBox(sprite, colors, 6, 6, 14, 6, 5, sprite->depth - 14);
    
    // Apply brightness variation per seed
    if (brightness != 1.0f) {
        for (int z = 0; z < sprite->depth; ++z) {
            for (int y = 0; y < sprite->height; ++y) {
                for (int x = 0; x < sprite->width; ++x) {
                    uint32_t idx = sprite->index(x, y, z);
                    if (sprite->hasVoxel(idx)) {
                        char* p = sprite->voxels + idx * 3;
                        uint32_t varH = seedHashN(seed + idx, 0);   // was float -> "% 999" did not compile
                        float localBright = brightness + static_cast<float>(varH % 999) * INV_SCALE * BRIGHTNESS_VAR;
                        p[0] = static_cast<char>(std::clamp(static_cast<int>(p[0]) * localBright, 0.0f, 127.0f));
                        p[1] = static_cast<char>(std::clamp(static_cast<int>(p[1]) * localBright, 0.0f, 127.0f));
                        p[2] = static_cast<char>(std::clamp(static_cast<int>(p[2]) * localBright, 0.0f, 127.0f));
                    }
                }
            }
        }
    }
    
    finalizeSprite(sprite, 1);
}

// ============================================================================
// Spike/Spine Painter (FUN_180422b70)
// ============================================================================

void paintSpikes(VoxelSprite* sprite, uint64_t seed, const PainterColor* color) {
    // Initialize sprite
    sprite->type_magic = MAGIC_SPIKES;
    sprite->clear();
    
    // Generate spike parameters from seed
    uint32_t seedVal = static_cast<uint32_t>(seed);
    
    // Setup colors for gradient
    PainterColor startColor = *color;
    PainterColor endColor = *color;
    startColor.reserved = 0;
    endColor.reserved = 0;
    PainterColor colors[2] = { startColor, endColor };
    
    // Spike grid dimensions: 14x7x6 based on FUN_18046cc90 call
    sprite->width = 14;
    sprite->height = 7;
    sprite->depth = 6;
    
    paintHollowBoxVariant(sprite, colors, 1, 2, 0xC, 0xE, 7, 6);
    
    // Check if this is variant 1 (uses brightness variation)
    uint32_t h = seedHash(seedVal);
    bool isVariant1 = (startColor.reserved == endColor.reserved);
    
    if (isVariant1) {
        // Variant with per-spike brightness variation
        uint32_t spikeBaseX = 3;
        uint32_t spikeBaseY = 2;
        
        for (int row = 3; row < 13; ++row) {
            for (int col = 2; col < 8; ++col) {
                // Per-spike hash for brightness
                uint32_t spikeHash = seedHashN(seedVal + row * 1000 + col, 0);
                spikeHash = (spikeHash >> 13 ^ spikeHash) * 0x4BF19F61;
                float spikeBright = BRIGHTNESS_BASE + BRIGHTNESS_VAR * INV_SCALE * (spikeHash % 999);
                
                // Check bounds and depth
                int spikeZ = sprite->depth - 9 + row;
                if (spikeZ < 0 || spikeZ >= sprite->depth) continue;
                if (col < 0 || col >= sprite->height) continue;
                if (row < 0 || row >= sprite->width) continue;
                
                uint32_t idx = sprite->index(row, col, spikeZ);
                if (idx >= VoxelSprite::MAX_VOXELS) continue;
                
                sprite->setVoxel(idx,
                    static_cast<uint8_t>(color->r * spikeBright),
                    static_cast<uint8_t>(color->g * spikeBright),
                    static_cast<uint8_t>(color->b * spikeBright)
                );
            }
        }
    } else {
        // Standard spike rows along spine
        uint8_t baseR = static_cast<uint8_t>(color->r * SCALE_FACTOR);
        uint8_t baseG = static_cast<uint8_t>(color->g * SCALE_FACTOR);
        uint8_t baseB = static_cast<uint8_t>(color->b * SCALE_FACTOR);
        
        // Paint rows at different depths
        int depths[] = {-9, -8, -7, -6, -5, -4, -3};
        int positions[] = {2, 3, 4, 5, 6};
        
        for (int d = 0; d < 7; ++d) {
            int z = sprite->depth + depths[d];
            if (z < 0 || z >= sprite->depth) continue;
            
            for (int p = 0; p < 5; ++p) {
                for (int x = 3; x < 13; ++x) {
                    int y = positions[p];
                    if (y >= sprite->height) continue;
                    
                    uint32_t idx = sprite->index(x, y, z);
                    if (idx >= VoxelSprite::MAX_VOXELS) continue;
                    
                    sprite->setVoxel(idx, baseR, baseG, baseB);
                }
            }
        }
    }
    
    finalizeSprite(sprite, 1);
}

// ============================================================================
// Shell/Armor Painter (FUN_180429e80)
// ============================================================================

void paintShell(VoxelSprite* sprite, uint32_t seed, const PainterColor* color) {
    // Initialize sprite
    sprite->type_magic = MAGIC_SHELL;
    sprite->clear();
    
    // Shell is a simple dome shape with scaled colors
    sprite->width = 7;
    sprite->height = 7;
    sprite->depth = 7;
    
    float scale1 = 1.0f;    // DAT_1804e16e8
    float scale2 = 0.75f;   // DAT_1804e44f4
    
    // Base shell color
    uint8_t r = static_cast<uint8_t>(color->r * scale1);
    uint8_t g = static_cast<uint8_t>(color->g * scale1);
    uint8_t b = static_cast<uint8_t>(color->b * scale1);
    
    // Scaled edge color
    uint8_t r2 = static_cast<uint8_t>(color->r * scale2 * scale1);
    uint8_t g2 = static_cast<uint8_t>(color->g * scale2 * scale1);
    uint8_t b2 = static_cast<uint8_t>(color->b * scale2 * scale1);
    
    // Paint shell segments in layers
    // These offsets match the decompiled pattern
    int offsets[] = {0x22, 0x8b, 0xf4, 0x15d, 0x1c6, 0x22f};
    
    // Layer 0: Base layer with main color
    for (int layer = 0; layer < 6; ++layer) {
        int baseY = layer + 1;
        for (int x = 1; x < 6; ++x) {
            for (int z = 1; z < 6; ++z) {
                int y = baseY;
                if (y >= sprite->height) continue;
                
                uint32_t idx = sprite->index(x, y, z);
                sprite->setVoxel(idx, r, g, b);
            }
        }
    }
    
    // Edge highlights with scaled color
    for (int y = 5; y < 7; ++y) {
        for (int x = 1; x < 4; ++x) {
            for (int z = 1; z < 4; ++z) {
                uint32_t idx = sprite->index(x, y, z);
                sprite->setVoxel(idx, r2, g2, b2);
            }
        }
    }
    
    finalizeSprite(sprite, 1);
}

// ============================================================================
// Pattern/Marking Painter (FUN_180422ab0)
// ============================================================================

void paintMarkings(VoxelSprite* sprite, const PainterColor* color) {
    // Initialize sprite
    sprite->type_magic = MAGIC_MARKS;
    sprite->clear();
    
    // Simple 8x8x8 marking pattern
    sprite->width = 8;
    sprite->height = 8;
    sprite->depth = 8;
    
    // Create gradient colors
    PainterColor colors[2];
    colors[0] = *color;
    colors[0].reserved = 0;
    colors[1] = *color;
    colors[1].reserved = 0;
    
    // Fill with solid ellipsoid
    paintEllipsoid(sprite, colors, 0, 0, 0, 8, 8, 8);
    
    finalizeSprite(sprite, 1);
}

// ============================================================================
// Tail Painter (FUN_18044a230)
// ============================================================================

void paintTail(VoxelSprite* sprite, uint32_t seed, const PainterColor* color) {
    // Initialize sprite
    sprite->type_magic = MAGIC_TAIL;
    sprite->clear();
    
    // Generate tail parameters
    uint32_t h = seedHash(seed);
    int tailLength = static_cast<int>((h % 3) + 10);  // 10-12
    
    sprite->width = 11;
    sprite->height = 11;
    sprite->depth = tailLength;
    
    // Create gradient for tail tip fade
    float baseR = color->r;
    float baseG = color->g;
    float baseB = color->b;
    float tipR = baseR - baseR * 0.15f;  // DAT_1804e4f58
    float tipG = baseG - baseG * 0.15f;
    float tipB = baseB - baseB * 0.15f;
    
    PainterColor startColor = *color;
    PainterColor endColor;
    endColor.r = tipR;
    endColor.g = tipG;
    endColor.b = tipB;
    endColor.reserved = 0;
    startColor.reserved = 0;
    PainterColor colors[2] = { startColor, endColor };
    
    // Paint tapered tail
    paintEllipsoid(sprite, colors, 0, 0, 0, 11, 11, tailLength);
    
    // Clear center column for hollow effect
    for (int z = 0; z < tailLength - 2; ++z) {
        for (int y = 0; y < 11; ++y) {
            sprite->voxels[sprite->index(5, y, z) * 3] = 0;
            sprite->voxels[sprite->index(5, y, z) * 3 + 1] = 0;
            sprite->voxels[sprite->index(5, y, z) * 3 + 2] = 0;
            // Mark as not present
            uint32_t idx = sprite->index(5, y, z);
            sprite->presence[idx >> 6] |= (1ULL << (idx & 0x3F));
        }
    }
    
    // Add gradient coloring along length
    for (int z = 0; z < tailLength; ++z) {
        float t = static_cast<float>(z) / static_cast<float>(tailLength);
        float interpR = baseR + t * (tipR - baseR);
        float interpG = baseG + t * (tipG - baseG);
        float interpB = baseB + t * (tipB - baseB);
        
        for (int y = 0; y < 11; ++y) {
            for (int x = 0; x < 11; ++x) {
                uint32_t idx = sprite->index(x, y, z);
                if (sprite->hasVoxel(idx)) {
                    sprite->setVoxel(idx,
                        static_cast<uint8_t>(interpR * SCALE_FACTOR),
                        static_cast<uint8_t>(interpG * SCALE_FACTOR),
                        static_cast<uint8_t>(interpB * SCALE_FACTOR)
                    );
                }
            }
        }
    }
    
    // Optional tuft based on seed
    uint32_t h2 = seedHash(seed + 1);
    bool hasTuft = (h2 & 1) != 0;
    
    if (hasTuft && tailLength >= 6) {
        // Add tuft at end
        int tuftZ = tailLength - 1;
        for (int y = 3; y < 8; ++y) {
            for (int x = 3; x < 8; ++x) {
                uint32_t idx = sprite->index(x, y, tuftZ);
                sprite->setVoxel(idx,
                    static_cast<uint8_t>(tipR * SCALE_FACTOR),
                    static_cast<uint8_t>(tipG * SCALE_FACTOR),
                    static_cast<uint8_t>(tipB * SCALE_FACTOR)
                );
            }
        }
    }
    
    finalizeSprite(sprite, 1);
}

// ============================================================================
// Detail Painters
// ============================================================================

void paintBodyScales(VoxelSprite* sprite, uint32_t seed, uint64_t colorPacked) {
    // Initialize sprite  
    sprite->type_magic = MAGIC_SCALES;
    sprite->clear();
    
    // NOTE: Original Wollay code uses rand() without srand(), making scales
    // non-deterministic per game session. We use seed-based hash instead
    // for deterministic output (better for multiplayer/saves).
    // Original: int r1 = rand(); int r2 = rand();
    uint32_t r1 = seedHash(seed + 0x5CA1E5);  // "SCALES" salt for determinism
    uint32_t r2 = seedHash(seed + 0x5CA1E6);
    
    // Dimension computation from seed
    uint32_t h = seedHash(seed);
    uint32_t h2 = seedHash(seed + 1);
    
    int minDim = static_cast<int>((h % 3) + 1);
    int maxDim = static_cast<int>((h2 % 3) + 1);
    if (maxDim < minDim) std::swap(minDim, maxDim);
    
    // Additional seed check
    uint32_t h3 = seedHash(seed + 2);
    bool useAlt = ((h3 & 1) != 0);
    
    int dim1 = useAlt ? maxDim : minDim;
    
    // Dimension selection
    int sizeA = (r2 % 2) + 2;
    int sizeB = (h % 3) + 3;
    
    sprite->width = 5 + minDim;
    sprite->height = 5;
    sprite->depth = 5 + maxDim;
    
    // Scale intensity from seed
    float intensity = static_cast<float>((seedHash(seed + 7) % 240) + 10);
    
    // Extract color
    uint8_t r = static_cast<uint8_t>((colorPacked >> 0) & 0xFF);
    uint8_t g = static_cast<uint8_t>((colorPacked >> 8) & 0xFF);
    uint8_t b = static_cast<uint8_t>((colorPacked >> 16) & 0xFF);
    
    // Create scale pattern
    PainterColor color;
    color.r = static_cast<float>(r);
    color.g = static_cast<float>(g);
    color.b = static_cast<float>(b);
    color.reserved = 0;
    PainterColor colors[2] = { color, color };
    
    // Paint base scales
    paintHollowBox(sprite, colors, 0, 0, 0, sprite->width, sprite->height, sprite->depth);
    
    finalizeSprite(sprite, 1);
}

void paintSpots(VoxelSprite* sprite, uint32_t seed, const PainterColor* color) {
    // Initialize
    sprite->type_magic = MAGIC_SPOTS;
    sprite->clear();
    
    // Dimension from seed (like original uses param_2 + offset)
    uint32_t h = seedHash(seed);
    int extraW = static_cast<int>((h & 1));
    
    sprite->width = 8 + extraW;  // 8 or 9
    sprite->height = 5 + (h & 3);
    sprite->depth = 5 + ((h >> 2) & 3);
    
    // Pattern dimensions
    int patternX = sprite->width;
    int patternY = sprite->height;
    int patternZ = sprite->depth;
    
    // Create colors
    PainterColor startColor = *color;
    startColor.r += COLOR_OFFSET * 255;
    startColor.g += COLOR_OFFSET * 255;
    startColor.b += COLOR_OFFSET * 255;
    startColor.reserved = 0;
    
    PainterColor colors[2] = { startColor, *color };
    colors[1].reserved = patternZ;
    
    // Paint circular spots at various positions
    // The original uses complex distance calculations
    int centerY = patternY / 2;
    int centerZ = patternZ / 2;
    
    for (int x = 0; x < patternX; ++x) {
        float tx = static_cast<float>(x) / static_cast<float>(patternX);
        
        for (int y = 0; y < patternY; ++y) {
            for (int z = 0; z < patternZ; ++z) {
                // Distance from center for spot pattern
                float dy = static_cast<float>(y - centerY) / static_cast<float>(patternY);
                float dz = static_cast<float>(z - centerZ) / static_cast<float>(patternZ);
                float dist = dy * dy + dz * dz;
                
                // Multiple ring thresholds
                if (dist < 0.1f || (dist > 0.15f && dist < 0.25f)) {
                    // Interpolate color
                    float r = startColor.r + tx * (color->r - startColor.r);
                    float g = startColor.g + tx * (color->g - startColor.g);  
                    float b = startColor.b + tx * (color->b - startColor.b);
                    
                    uint32_t idx = sprite->index(x, y, z);
                    sprite->setVoxel(idx,
                        static_cast<uint8_t>(r * SCALE_FACTOR),
                        static_cast<uint8_t>(g * SCALE_FACTOR),
                        static_cast<uint8_t>(b * SCALE_FACTOR)
                    );
                }
            }
        }
    }
    
    finalizeSprite(sprite, 1);
}

void paintGradientOverlay(VoxelSprite* sprite, uint32_t seed, const PainterColor* color) {
    // Initialize
    sprite->type_magic = MAGIC_PATTERN;
    sprite->clear();
    
    // Dimension computation with modular arithmetic (matches FUN_18043de10)
    uint32_t h1 = seedHash(seed);
    uint32_t h2 = seedHash(seed + 1);
    uint32_t h3 = seedHash(seed + 2);
    
    int dimX = ((h1 & 1) * 2) + 12;    // 12 or 14
    int dimY = static_cast<int>((h2 % 3) + 12);
    int dimZ = static_cast<int>((h3 % 3) + 7);
    
    int halfZ = dimZ >> 1;
    
    sprite->width = dimX;
    sprite->height = dimY;
    sprite->depth = dimZ;
    
    // Apply offset color
    PainterColor offsetColor = *color;
    offsetColor.r += 5.0f;  // DAT_1804e45ac scaled
    offsetColor.g += 5.0f;
    
    PainterColor colors[2];
    colors[0] = *color;
    colors[0].reserved = halfZ;
    colors[1] = offsetColor;
    colors[1].reserved = halfZ + dimZ;
    
    // Paint gradient ellipsoid
    int startX = (dimX >> 1) ^ 7;
    int startY = 5 - (dimY >> 1);
    
    paintScaledEllipsoid(sprite, colors, 
                        static_cast<uint32_t>(startX), 
                        static_cast<uint32_t>(startY), 
                        halfZ,
                        dimX, dimY, dimZ, 0.6f);
    
    finalizeSprite(sprite, 1);
}

// ============================================================================
// Pattern Painters
// ============================================================================

void paintStripes(VoxelSprite* sprite, uint32_t seed, const PainterColor* color) {
    sprite->type_magic = MAGIC_PATTERN;
    sprite->clear();
    
    uint32_t h = seedHash(seed);
    
    sprite->width = 8;
    sprite->height = 8;
    sprite->depth = 8;
    
    PainterColor colors[2] = { *color, *color };
    
    // Stripe pattern - alternating rows
    for (int z = 0; z < sprite->depth; ++z) {
        bool stripe = ((z / 2) % 2) == 0;
        if (!stripe) continue;
        
        for (int y = 0; y < sprite->height; ++y) {
            for (int x = 0; x < sprite->width; ++x) {
                uint32_t idx = sprite->index(x, y, z);
                sprite->setVoxel(idx,
                    static_cast<uint8_t>(color->r * SCALE_FACTOR),
                    static_cast<uint8_t>(color->g * SCALE_FACTOR),
                    static_cast<uint8_t>(color->b * SCALE_FACTOR)
                );
            }
        }
    }
    
    finalizeSprite(sprite, 1);
}

void paintCircularPattern(VoxelSprite* sprite, int seed, const PainterColor* color) {
    // Initialize
    sprite->type_magic = MAGIC_PATTERN;
    sprite->clear();
    
    // Dimensions
    sprite->width = 6;
    sprite->height = 6;
    sprite->depth = 10;
    
    // Distance thresholds from DAT_180513c74, etc.
    float threshold1 = 0.3f;
    float threshold2 = 0.4f;
    float threshold3 = 0.5f;
    float threshold4 = 0.6f;
    
    // Create gradient
    PainterColor startColor = *color;
    startColor.r += COLOR_OFFSET * 255;
    startColor.g += COLOR_OFFSET * 255;
    startColor.b += COLOR_OFFSET * 255;
    
    // Paint rings at different Z levels
    for (int ring = 0; ring < 6; ++ring) {
        float t = static_cast<float>(ring) / 7.0f;
        
        float interpR = startColor.r + t * (color->r - startColor.r);
        float interpG = startColor.g + t * (color->g - startColor.g);
        float interpB = startColor.b + t * (color->b - startColor.b);
        
        for (int z = 0; z < sprite->depth; ++z) {
            for (int y = 0; y < sprite->height; ++y) {
                for (int x = 0; x < sprite->width; ++x) {
                    // Distance from center
                    float dx = (static_cast<float>(x) - 3.0f) / 3.0f;
                    float dy = (static_cast<float>(y) - 3.0f) / 3.0f;
                    float dist = dx * dx + dy * dy;
                    
                    // Check if within ring
                    float ringDist = static_cast<float>(ring) / 10.0f;
                    if (std::abs(dist - ringDist) < 0.1f) {
                        uint32_t idx = sprite->index(x, y, z);
                        sprite->setVoxel(idx,
                            static_cast<uint8_t>(interpR * SCALE_FACTOR),
                            static_cast<uint8_t>(interpG * SCALE_FACTOR),
                            static_cast<uint8_t>(interpB * SCALE_FACTOR)
                        );
                    }
                }
            }
        }
    }
    
    finalizeSprite(sprite, 1);
}

// ============================================================================
// Finalization (FUN_1803908d0)
// ============================================================================

void finalizeSprite(VoxelSprite* sprite, int flags) {
    // The original function performs cleanup and validation
    // For now, this is a no-op placeholder matching the call pattern
    (void)sprite;
    (void)flags;
}

// ============================================================================
// Species Accessory Sets
// ============================================================================

AccessorySet AccessorySet::forSpecies(SpeciesType type, int variant) {
    AccessorySet set = {};
    
    // Based on the switch statements in FUN_180145690
    switch (type) {
        case SpeciesType::Quadruped_A:
        case SpeciesType::Quadruped_B:
            // Lambda 0-3: Basic quadrupeds, minimal accessories
            set.hasTail = true;
            set.hasPatterns = (variant == 2 || variant == 3);
            break;
            
        case SpeciesType::Quadruped_C:
        case SpeciesType::Quadruped_D:
            set.hasTail = true;
            set.hasPatterns = true;
            set.hasSpikes = (variant >= 2);
            break;
            
        case SpeciesType::Medium_A:
        case SpeciesType::Medium_B:
            // Lambda 13-16: Medium creatures
            set.hasTail = true;
            set.hasPatterns = true;
            set.hasShell = (variant == 6 || variant >= 8);
            break;
            
        case SpeciesType::Flying_A:
        case SpeciesType::Flying_B:
            // Lambda 5-8: Flying types
            set.hasWings = true;
            set.hasTail = true;
            set.hasPatterns = (variant == 2 || variant == 3);
            break;
            
        case SpeciesType::Aquatic_A:
        case SpeciesType::Aquatic_B:
            // Lambda 9-12: Aquatic types
            set.hasWings = true;  // Fins
            set.hasTail = true;
            set.hasPatterns = true;
            break;
    }
    
    return set;
}

} // namespace creaturegen
} // namespace cwo
