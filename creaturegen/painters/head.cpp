// Head and Face Painters Implementation
// Reverse-engineered from cubeworld-avx2.dll
// 
// Key functions mapped:
//   FUN_18042ac30 -> HeadStructurePainter::paint() 
//   FUN_1804309d0 -> FaceFeaturesPainter::paint()
//   FUN_1804327f0 -> EyesMouthPainter::paint()
//   FUN_180421c20 -> EarsHornsPainter::paint()
//   FUN_180439ef0 -> HairPainter::paint()
//   FUN_18043ad80 -> SnoutPainter::paint()
//
// Helper functions:
//   FUN_18046c9d0 -> paintBox (filled box)
//   FUN_18046cc90 -> paintBeveledBox (beveled edges)
//   FUN_18046c690 -> Generic shape painter
//   FUN_18046de90 -> Gradient point calculator
//   FUN_18046d030 -> Rounded box painter
//   FUN_180392c80 -> X-axis mirror
//   FUN_1803908d0 -> Finalize grid

#include "head.h"
#include <algorithm>
#include <cmath>

namespace cwo {
namespace creature {

// ============================================================================
// Constants extracted from decompilation
// ============================================================================

// DAT_1804e16e8 - Color scale factor (converts 0-255 to byte)
static constexpr float COLOR_SCALE = 0.5f;  // Actually appears to be 1/255 * 128

// DAT_1804e44f8 - Noise range multiplier
static constexpr float NOISE_RANGE = 0.14285f;  // ~1/7

// DAT_1804e81a4 - Base brightness offset  
static constexpr float BRIGHTNESS_BASE = 0.9f;

// DAT_1804e16e0 - Noise amplitude
static constexpr float NOISE_AMP = 0.001f;

// DAT_1804e45bc - Distance threshold for hair neighbor check
static constexpr float HAIR_DISTANCE_SQ = 16.0f;

// ============================================================================
// VoxelGrid Implementation
// ============================================================================

VoxelGrid::VoxelGrid(uint32_t w, uint32_t d, uint32_t h) {
    resize(w, d, h);
}

void VoxelGrid::resize(uint32_t w, uint32_t d, uint32_t h) {
    width = w;
    depth = d;
    height = h;
    size_t total = w * d * h;
    cells.resize(total);
    std::fill(cells.begin(), cells.end(), RGB{0, 0, 0});
    
    // Mask: 1 bit per voxel, packed into 64-bit words
    // 0x4000 bytes = 0x20000 bits = 131072 max voxels
    size_t maskWords = (total + 63) / 64;
    mask.resize(maskWords);
    std::fill(mask.begin(), mask.end(), 0ULL);
}

void VoxelGrid::clear() {
    std::fill(cells.begin(), cells.end(), RGB{0, 0, 0});
    std::fill(mask.begin(), mask.end(), 0ULL);
}

void VoxelGrid::growHeight(uint32_t newHeight) {
    if (newHeight <= height) return;
    VoxelGrid grown(width, depth, newHeight);
    for (uint32_t z = 0; z < height; ++z)
        for (uint32_t y = 0; y < depth; ++y)
            for (uint32_t x = 0; x < width; ++x) {
                RGB c = getVoxel((int)x, (int)y, (int)z);
                if (!c.isEmpty()) grown.setVoxel((int)x, (int)y, (int)z, c);
            }
    *this = std::move(grown);
}

void VoxelGrid::setVoxel(int x, int y, int z, RGB color) {
    if (!inBounds(x, y, z)) return;
    size_t idx = index(x, y, z);
    if (idx >= 0x1FFFF) return;  // Bounds check from decompilation
    
    cells[idx] = color;
    
    // Set mask bit (clear = occupied in game's convention)
    // The game uses inverted logic: clearing bits marks voxels as filled
    size_t wordIdx = idx >> 6;
    uint64_t bitMask = 1ULL << (idx & 0x3F);
    mask[wordIdx] &= ~bitMask;  // Clear bit = voxel present
}

void VoxelGrid::clearVoxel(int x, int y, int z) {
    if (!inBounds(x, y, z)) return;
    size_t idx = index(x, y, z);
    if (idx >= 0x1FFFF) return;
    
    cells[idx] = RGB{0, 0, 0};
    
    size_t wordIdx = idx >> 6;
    uint64_t bitMask = 1ULL << (idx & 0x3F);
    mask[wordIdx] |= bitMask;  // Set bit = voxel empty
}

RGB VoxelGrid::getVoxel(int x, int y, int z) const {
    if (!inBounds(x, y, z)) return RGB{0, 0, 0};
    return cells[index(x, y, z)];
}

bool VoxelGrid::isOccupied(int x, int y, int z) const {
    if (!inBounds(x, y, z)) return false;
    size_t idx = index(x, y, z);
    size_t wordIdx = idx >> 6;
    uint64_t bitMask = 1ULL << (idx & 0x3F);
    return (mask[wordIdx] & bitMask) == 0;  // Clear bit = occupied
}

// ============================================================================
// Color Generation
// ============================================================================

SkinColor getSkinColor(unsigned race, std::uint32_t body) {
    // VERIFIED 2026-12-04 against the real 0.2.5 head closures (see
    // .opencode-findings/cwo-cgen-part-painters-decompile-2026-12-04.md ss2, formulas read from
    // the decompiled closures in re/decomp/cgen-painters/):
    //   elf/human  FUN_180146220 : hash(s)%50+200, hash(s+1)%50+150, hash(s+2)%30+150,
    //                              brightness hash(s+3)%999/1000*0.7+0.5
    //   goblin     FUN_180146860 : hash(s)%200+10, G = 255 const, hash(s+1)%200+10,
    //                              brightness hash(s+2)%999/1000*0.7+0.5
    //   orc        FUN_180146d20 : byte-identical to the goblin closure except its target
    //                              -> the orc row below correctly shares the goblin case
    //                              (an earlier audit claimed orc wrongly used the human row;
    //                              it does not -- case 7 falls into case 3. That claim is
    //                              withdrawn by the new closure decompiles.)
    //   lizardman  FUN_1801481e0 / frogman FUN_180147ca0 : hash(s)%150+100, hash(s+1)%100+150,
    //                              hash(s+2)%250 (again two identical closures)
    //   dwarf      FUN_1801471e0 : same formula as elf/human. Colour is built HERE, not in
    //                              FUN_180400400. Raw 0x180147223..0x180147241: blue =
    //                              hash(s+2)%30+0x96 (imul 0x88888889; shr 0x24; add 0x96).
    //                              R/G: vpaddd xmmword [0x18050b9c0]={200,150} after divisor
    //                              broadcast [0x1805019f0]=50 (0x18014732e..0x180147340),
    //                              lane1 = hash(s+1) via vpinsrd 0x1801472cc. Brightness
    //                              hash(s+3)%999/1000*0.7+0.5. &colour is passed to
    //                              FUN_180400400, which copies it into the box context
    //                              (local_208); the painter's %240 rolls are eyes/hair.
    //   undead     FUN_180147740 : hash(s)%30+220, hash(s+1)%30+220, hash(s+2)%30+220,
    //                              brightness hash(s+3)%999/1000*0.7+0.5. Raw
    //                              0x180147787..0x1801477a4: blue = hash(s+2)%30+0xdc.
    //                              R/G: vpbroadcastd [0x18050b9f0]=220 after divisor
    //                              broadcast [0x180501a74]=30 (0x180147890..0x1801478ab);
    //                              vpinsrd 0x18014782e puts hash(s+1) in lane 1, so G is
    //                              not a copy of R. &colour is passed to FUN_1803cdcb0,
    //                              which copies it to local_290 for the box prims. The
    //                              painter's %300+0x1e rolls are feature voxels, not skin.
    //   Oracle (real DLL paint(), 10 body seeds): dominant voxel == (int)(formula*0.5)
    //   for races 4, 5, 10 and 11, 40/40 exact. The *0.5 is the shared box write
    //   (FUN_1804825a0, DAT_1804fb6e8) and is not applied here.
    const std::uint32_t rh = drawHash(body);
    const std::uint32_t gh = lane(body, 1);
    const std::uint32_t bh = lane(body, 2);

    unsigned red, green, blue;
    std::uint32_t lightSeed = lane(body, 3);

    switch (race / 2) {
    case 3:  // Goblin (races 6,7)
    case 7:  // Orc (races 14,15) -- VERIFIED: the orc closure equals the goblin closure
        red = 10 + rh % 200;
        green = 255;
        blue = 10 + gh % 200;
        lightSeed = bh;
        break;

    case 4:  // Lizardman (races 8,9)
    case 6:  // Frogman (races 12,13) -- both VERIFIED against their identical closures
        red = 100 + rh % 150;
        green = 150 + gh % 100;
        blue = bh % 250;
        break;

    case 5:  // Undead (races 10,11) -- VERIFIED FUN_180147740: each channel hash%30+220
        red = 220 + rh % 30;
        green = 220 + gh % 30;
        blue = 220 + bh % 30;
        break;

    case 2:   // Dwarf (races 4,5) -- VERIFIED FUN_1801471e0, same constants as elf/human
    default:  // Elf/Human (races 0-3) -- VERIFIED FUN_180146220
        red = 200 + rh % 50;
        green = 150 + gh % 50;
        blue = 150 + bh % 30;
        break;
    }
    
    // Intensity variation from seed
    float intensity = 0.5f + (float)(lightSeed % 999) / 1000.0f * 0.7f;
    
    return SkinColor(red * intensity, green * intensity, blue * intensity);
}

SkinColor getEyeColor(std::uint32_t detail) {
    // Eye color derived from detail seed
    // Pattern: base color + variation from seed
    std::uint32_t h = drawHash(detail + 0x100);
    
    // Most eyes are darker variants
    float r = 20.0f + (h % 100);
    float g = 20.0f + (lane(detail, 0x101) % 100);
    float b = 30.0f + (lane(detail, 0x102) % 150);
    
    return SkinColor(r, g, b);
}

SkinColor getHairColor(std::uint32_t body, std::uint32_t detail) {
    // Hair color from body/detail seeds
    // Offset 0xea used in lambda calls
    std::uint32_t seed = body + 0xea;
    
    std::uint32_t rh = drawHash(seed + 4);
    std::uint32_t gh = lane(seed, 5);  
    std::uint32_t bh = lane(seed, 6);
    
    // Hair has wider color range than skin
    float r = (float)(0xa0 + rh % 0x28);  // 160-200 range
    float g = (float)(0x64 + gh % 0x28);  // 100-140 range
    float b = (float)(0x1e + bh % 0x28);  // 30-70 range
    
    return SkinColor(r, g, b);
}

// ============================================================================
// Paint Context
// ============================================================================

SkinColor PaintContext::colorAt(int progress, std::uint32_t noiseSeed) const {
    SkinColor result;
    
    if (endProgress == startProgress) {
        result = startColor;
    } else {
        // Interpolate between start and end colors
        float t = (float)(progress - startProgress) / (float)(endProgress - startProgress);
        t = std::max(0.0f, std::min(1.0f, t));
        
        result.r = startColor.r + t * (endColor.r - startColor.r);
        result.g = startColor.g + t * (endColor.g - startColor.g);
        result.b = startColor.b + t * (endColor.b - startColor.b);
    }
    
    // Apply noise if enabled
    if (hasNoise) {
        float brightness = brightnessVar(noiseSeed);
        result = result.withBrightness(brightness);
    }
    
    return result;
}

// ============================================================================
// HeadStructurePainter (FUN_18042ac30)
// ============================================================================

VoxelGrid HeadStructurePainter::paint(unsigned race, std::uint32_t seed, const Vec3f& baseColor) {
    // Calculate head dimensions from seed
    // Pattern from decompilation: hash operations determine size variations
    std::uint32_t h0 = drawHash(seed);
    std::uint32_t h1 = lane(seed, 1);
    std::uint32_t h2 = lane(seed, 4);
    
    // Size variations: 0-2 range added to base sizes
    int sizeVarX = (h0 * 2) & 2;  // 0 or 2
    int sizeVarY = h1 & 1;         // 0 or 1
    int sizeVarZ = (lane(seed, 4) / 0x1e) % 2;  // 0 or 1 from modulo
    
    // Base head size (species-dependent)
    int baseWidth = 12 + sizeVarX;
    int baseDepth = 11 + sizeVarY;
    int baseHeight = 10 + sizeVarZ;
    
    // Grid dimensions with padding
    VoxelGrid grid(baseWidth + 4, baseDepth + 4, baseHeight + 4);
    
    PaintContext ctx;
    SkinColor skin(baseColor.x, baseColor.y, baseColor.z);
    ctx.setColor(skin);
    ctx.hasNoise = 0;  // Head structure typically no noise
    
    // Main head box (centered)
    int startX = 2;
    int startY = 2;
    int startZ = 2;
    
    // FUN_18046c9d0 call pattern from decompilation
    // paintBox(grid, ctx, startX, startY, startZ, sizeX, sizeY, sizeZ)
    paintBox(grid, ctx, startX, startY, startZ, baseWidth, baseDepth, baseHeight);
    
    // Carve edges/corners based on seed
    int cornerSize = (h0 & 1) + 1;
    carveCorners(grid, startX, startY, startZ, baseWidth, baseDepth, baseHeight);
    
    // FUN_18046cc90 - Add beveled neck connection region
    int neckX = (baseWidth >> 1) - 2;
    int neckY = baseDepth - 2;
    int neckZ = 0;
    paintBeveledBox(grid, ctx, startX + neckX, startY + neckY, startZ + neckZ, 4, 2, 4);
    
    return grid;
}

void HeadStructurePainter::paintBox(VoxelGrid& grid, PaintContext& ctx,
                                     int x, int y, int z,
                                     int sizeX, int sizeY, int sizeZ) {
    // FUN_18046c9d0 equivalent - filled box
    std::uint32_t noiseSeed = 0x5b6febb0;  // Base noise seed from decompilation
    
    for (int iz = z; iz < z + sizeZ; ++iz) {
        for (int iy = y; iy < y + sizeY; ++iy) {
            for (int ix = x; ix < x + sizeX; ++ix) {
                if (grid.inBounds(ix, iy, iz)) {
                    SkinColor c = ctx.colorAt(iz, noiseSeed);
                    grid.setVoxel(ix, iy, iz, c.toRGB());
                    noiseSeed += 0x165667b1;  // Noise seed increment
                }
            }
        }
    }
}

void HeadStructurePainter::paintBeveledBox(VoxelGrid& grid, PaintContext& ctx,
                                            int x, int y, int z,
                                            int sizeX, int sizeY, int sizeZ) {
    // FUN_18046cc90 equivalent - box with beveled edges
    std::uint32_t noiseSeed = 0x5c5e7e71;
    
    for (int iz = z; iz < z + sizeZ; ++iz) {
        for (int iy = y; iy < y + sizeY; ++iy) {
            for (int ix = x; ix < x + sizeX; ++ix) {
                // Skip corner voxels for bevel effect
                int edgeCount = (ix == x || ix == x + sizeX - 1 ? 1 : 0) +
                               (iy == y || iy == y + sizeY - 1 ? 1 : 0) +
                               (iz == z || iz == z + sizeZ - 1 ? 1 : 0);
                
                if (edgeCount < 2 && grid.inBounds(ix, iy, iz)) {
                    SkinColor c = ctx.colorAt(iz, noiseSeed);
                    grid.setVoxel(ix, iy, iz, c.toRGB());
                }
                noiseSeed += 0x27d4eb2f;
            }
        }
    }
}

void HeadStructurePainter::carveCorners(VoxelGrid& grid, int x, int y, int z,
                                         int sizeX, int sizeY, int sizeZ) {
    // Pattern from decompilation: clear voxels at extreme corners
    // Creates more natural head shape
    
    // Clear 3D corner regions
    int corners[8][3] = {
        {0, 0, 0}, {sizeX-1, 0, 0}, {0, sizeY-1, 0}, {sizeX-1, sizeY-1, 0},
        {0, 0, sizeZ-1}, {sizeX-1, 0, sizeZ-1}, {0, sizeY-1, sizeZ-1}, {sizeX-1, sizeY-1, sizeZ-1}
    };
    
    for (int c = 0; c < 8; ++c) {
        grid.clearVoxel(x + corners[c][0], y + corners[c][1], z + corners[c][2]);
    }
}

// ============================================================================
// FaceFeaturesPainter (FUN_1804309d0)
// ============================================================================

VoxelGrid FaceFeaturesPainter::paint(std::uint32_t seed, const Vec3f& color, bool withNoise) {
    // Face grid: smaller region for facial features
    // Grid size from decompilation: typically 6x5x5 region
    VoxelGrid grid(6, 5, 5);
    
    PaintContext ctx;
    SkinColor skin(color.x, color.y, color.z);
    ctx.setColor(skin);
    ctx.hasNoise = withNoise ? 1 : 0;
    
    // Face features painted at specific offsets
    // Pattern: central face area with cheek bulges
    
    std::uint32_t noiseSeed = seed * 0x26254a26 + 0x339b0081;
    
    // Central face plane
    for (int y = 1; y < 4; ++y) {
        for (int x = 1; x < 5; ++x) {
            SkinColor c = ctx.colorAt(y, noiseSeed);
            grid.setVoxel(x, y, 2, c.toRGB());
            noiseSeed += 0x165667b1;
        }
    }
    
    // Cheek regions (slightly forward)
    for (int z = 1; z < 4; ++z) {
        SkinColor c = ctx.colorAt(z, noiseSeed);
        grid.setVoxel(0, 2, z, c.toRGB());
        grid.setVoxel(5, 2, z, c.toRGB());
        noiseSeed += 0x26254a26;
    }
    
    return grid;
}

void FaceFeaturesPainter::paintFaceRegion(VoxelGrid& grid, PaintContext& ctx,
                                           int progress, bool isTransition) {
    // Gradient paint for face region transitions
    // Used for skin tone variations across face
}

// ============================================================================
// EyesMouthPainter (FUN_1804327f0)
// ============================================================================

void EyesMouthPainter::paint(VoxelGrid& grid, std::uint32_t seed, const Vec3f& skinColor,
                             int expressionOverride) {
    // Eye placement calculated from seed
    // Pattern from decompilation: symmetric placement with variations
    
    std::uint32_t h0 = drawHash(seed);
    std::uint32_t h1 = lane(seed, 1);
    std::uint32_t h2 = lane(seed, 2);
    std::uint32_t h3 = lane(seed, 0x15);  // Eye-specific offset
    
    // Eye position offsets
    int eyeSpacing = 2 + ((h0 * 2) & 2);  // 2-4 spacing
    int eyeHeight = (grid.height / 2) + (h1 & 1);
    int eyeDepth = 2 + (h2 & 1);
    
    // Eye size from seed
    int eyeSize = 1 + (h3 % 3);  // 1-3
    
    // Calculate configurations
    EyeConfig leftEye = calculateEyeConfig(seed, true);
    EyeConfig rightEye = calculateEyeConfig(seed, false);
    if (expressionOverride >= 0) {
        leftEye.expression = expressionOverride;
        rightEye.expression = expressionOverride;
    }
    
    // Paint eyes
    paintEye(grid, leftEye, true);
    paintEye(grid, rightEye, false);
    
    // Expression/mouth. The generic bit is the port's own, not Wollay's rule.
    // Undead neutral heads pass expressionOverride = 2 when undeadAngryBrows_025 fires.
    int expression = (expressionOverride >= 0) ? expressionOverride : (lane(seed, 0x16) & 1);
    paintMouth(grid, seed, expression);
}

EyesMouthPainter::EyeConfig EyesMouthPainter::calculateEyeConfig(std::uint32_t seed, bool isLeft) {
    EyeConfig cfg;
    
    std::uint32_t h = drawHash(seed + (isLeft ? 0x15 : 0x16));
    std::uint32_t h2 = lane(seed, 0x17);
    
    // Position offsets
    int centerX = 6;  // Approximate grid center
    int spacing = 2 + ((h * 2) & 2);
    
    cfg.xOffset = isLeft ? (centerX - spacing) : (centerX + spacing - 1);
    cfg.yOffset = 2 + (h2 & 1);
    cfg.zOffset = 6 + ((h >> 8) & 1);
    cfg.size = 1 + (h % 3);
    
    // Eye color
    cfg.color = getEyeColor(seed);
    cfg.expression = (lane(seed, 0x18) & 3);
    
    return cfg;
}

void EyesMouthPainter::paintEye(VoxelGrid& grid, const EyeConfig& cfg, bool isLeft) {
    // Eye white/sclera
    RGB white{240, 240, 240};
    
    // Paint eye based on size
    for (int dz = 0; dz < cfg.size; ++dz) {
        for (int dx = 0; dx < cfg.size; ++dx) {
            int x = cfg.xOffset + dx;
            int y = cfg.yOffset;
            int z = cfg.zOffset + dz;
            
            if (grid.inBounds(x, y, z)) {
                grid.setVoxel(x, y, z, white);
            }
        }
    }
    
    // Paint pupil (center of eye)
    if (cfg.size >= 2) {
        int px = cfg.xOffset + cfg.size / 2;
        int pz = cfg.zOffset + cfg.size / 2;
        paintPupil(grid, px, cfg.yOffset, pz);
    }
}

void EyesMouthPainter::paintPupil(VoxelGrid& grid, int x, int y, int z) {
    RGB black{10, 10, 10};
    if (grid.inBounds(x, y, z)) {
        grid.setVoxel(x, y, z, black);
    }
}

void EyesMouthPainter::paintMouth(VoxelGrid& grid, std::uint32_t seed, int expression) {
    // Mouth position: lower center of face
    int mouthX = grid.width / 2 - 1;
    int mouthY = 1;  // Front of face
    int mouthZ = 3;  // Lower portion
    
    RGB mouthColor{80, 20, 20};  // Darker red for mouth
    
    // Simple mouth line
    int mouthWidth = 2 + (expression > 0 ? 1 : 0);
    
    for (int dx = 0; dx < mouthWidth; ++dx) {
        if (grid.inBounds(mouthX + dx, mouthY, mouthZ)) {
            grid.setVoxel(mouthX + dx, mouthY, mouthZ, mouthColor);
        }
    }
}

// ============================================================================
// EarsHornsPainter (FUN_180421c20)
// ============================================================================

VoxelGrid EarsHornsPainter::paint(const Vec3f& color, bool isLeft) {
    // Ear grid: 6x8x6 from decompilation analysis
    VoxelGrid grid(6, 8, 6);
    
    SkinColor skin(color.x, color.y, color.z);
    
    // Basic ear shape - vertical fin shape
    // Pattern from FUN_18046c690 calls in decompilation
    
    std::uint32_t noiseSeed = isLeft ? 0x5c5e7e71 : 0x9da40bb3;
    
    // Ear base (attached to head)
    for (int z = 1; z < 5; ++z) {
        for (int x = 1; x < 4; ++x) {
            SkinColor c = skin.withBrightness(brightnessVar(noiseSeed));
            grid.setVoxel(x, 7, z, c.toRGB());
            noiseSeed += 0x165667b1;
        }
    }
    
    // Ear middle
    for (int y = 4; y < 7; ++y) {
        for (int z = 2; z < 4; ++z) {
            SkinColor c = skin.withBrightness(brightnessVar(noiseSeed));
            grid.setVoxel(2, y, z, c.toRGB());
            noiseSeed += 0x26254a26;
        }
    }
    
    // Mirror for right ear handled by caller
    
    return grid;
}

void EarsHornsPainter::paintElfEar(VoxelGrid& grid, const SkinColor& color, bool isLeft) {
    // Longer pointed ear shape for elves
    for (int z = 1; z < 6; ++z) {
        int width = z < 3 ? 2 : 1;  // Tapers to point
        for (int x = 0; x < width; ++x) {
            grid.setVoxel(isLeft ? x : (5 - x), 4, z, color.toRGB());
        }
    }
}

void EarsHornsPainter::paintHumanEar(VoxelGrid& grid, const SkinColor& color, bool isLeft) {
    // Smaller rounded ear for humans
    for (int z = 2; z < 4; ++z) {
        for (int x = 1; x < 3; ++x) {
            grid.setVoxel(isLeft ? x : (5 - x), 4, z, color.toRGB());
        }
    }
}

void EarsHornsPainter::paintGoblinHorn(VoxelGrid& grid, const SkinColor& color, bool isLeft) {
    // Small horn/point for goblins
    int baseX = isLeft ? 1 : 4;
    for (int z = 3; z < 6; ++z) {
        SkinColor darker = color.withBrightness(0.7f);
        grid.setVoxel(baseX, 3, z, darker.toRGB());
    }
}

void EarsHornsPainter::paintOrcEar(VoxelGrid& grid, const SkinColor& color, bool isLeft) {
    // Larger pointed ear for orcs
    for (int z = 1; z < 5; ++z) {
        int width = 2;
        for (int x = 0; x < width; ++x) {
            grid.setVoxel(isLeft ? x : (5 - x), 4, z, color.toRGB());
        }
    }
}

// ============================================================================
// HairPainter (FUN_180439ef0)
// ============================================================================

VoxelGrid HairPainter::paint(std::uint32_t seed, const Vec3f& color) {
    // Hair grid dimensions from seed
    std::uint32_t h0 = drawHash(seed);
    std::uint32_t h1 = lane(seed, 1);
    std::uint32_t h2 = lane(seed, 2);
    
    // Size variations
    int sizeX = 12 + (h0 % 3);  // Base: 12-14
    int sizeY = 12 + (h1 % 3);  // Base: 12-14
    int sizeZ = 13 + (h2 & 1);  // Base: 13-14
    
    VoxelGrid grid(sizeX, sizeY, sizeZ);
    
    SkinColor hairColor(color.x, color.y, color.z);
    
    // Hair style calculation
    HairStyle style = calculateStyle(seed);
    
    // FUN_18046d030 - Rounded hair volume
    // Paint base hair volume
    std::uint32_t noiseSeed = seed + 0x5b6febb0;
    
    int startZ = sizeZ - style.length - 3;
    
    for (int z = startZ; z < sizeZ - 1; ++z) {
        // Hair gets narrower toward top
        int shrink = (z - startZ) / 3;
        int xStart = 1 + shrink;
        int xEnd = sizeX - 1 - shrink;
        int yStart = 1 + shrink;
        int yEnd = sizeY - 1 - shrink;
        
        for (int y = yStart; y < yEnd; ++y) {
            for (int x = xStart; x < xEnd; ++x) {
                // Skip if too close to existing voxel (neighbor check)
                bool hasNeighbor = false;
                RGB existing = grid.getVoxel(x, y, z);
                if (!existing.isEmpty()) continue;
                
                SkinColor c = hairColor.withBrightness(brightnessVar(noiseSeed));
                grid.setVoxel(x, y, z, c.toRGB());
                noiseSeed += 0x165667b1;
            }
        }
    }
    
    // Hair strands on top
    growHair(grid, hairColor, sizeZ - 2, style.length);
    
    return grid;
}

HairPainter::HairStyle HairPainter::calculateStyle(std::uint32_t seed) {
    HairStyle style;
    
    std::uint32_t h = drawHash(seed + 3);
    std::uint32_t h2 = lane(seed, 7);
    
    style.length = 5 + (h % 4);  // 5-8 length
    style.style = h2 % 3;
    style.volume = 2 + (lane(seed, 8) & 1);
    style.hasBangs = (lane(seed, 0x2b) & 1) != 0;
    
    return style;
}

void HairPainter::paintHairStrand(VoxelGrid& grid, int x, int y, int z,
                                   const SkinColor& color, int length) {
    for (int i = 0; i < length; ++i) {
        if (grid.inBounds(x, y, z + i)) {
            SkinColor c = color.withBrightness(0.9f + 0.1f * (float)i / length);
            grid.setVoxel(x, y, z + i, c.toRGB());
        }
    }
}

void HairPainter::growHair(VoxelGrid& grid, const SkinColor& baseColor,
                            int startZ, int length) {
    // Add hair strands projecting upward
    std::uint32_t noiseSeed = 0x9da40bb3;
    
    int midX = grid.width / 2;
    int midY = grid.depth / 2;
    
    for (int y = 2; y < (int)grid.depth - 2; ++y) {
        for (int x = 2; x < (int)grid.width - 2; ++x) {
            // Distance from center affects strand length
            int dx = x - midX;
            int dy = y - midY;
            int dist = dx * dx + dy * dy;
            
            if (dist < 16) {  // Within radius
                int strandLen = length - dist / 4;
                if (strandLen > 0) {
                    SkinColor c = baseColor.withBrightness(brightnessVar(noiseSeed));
                    paintHairStrand(grid, x, y, startZ, c, strandLen);
                }
            }
            noiseSeed += 0x165667b1;
        }
    }
}

// ============================================================================
// SnoutPainter (FUN_18043ad80)
// ============================================================================

VoxelGrid SnoutPainter::paint(std::uint32_t seed, const Vec3f& color) {
    // Snout grid - similar structure to FUN_180439ef0 (shares initialization code)
    VoxelGrid grid(7, 7, 6);
    
    SkinColor snoutColor(color.x, color.y, color.z);
    
    SnoutConfig cfg = calculateConfig(seed);
    
    // Paint snout body
    paintSnoutBody(grid, snoutColor, cfg);
    
    // Add nostrils if configured
    if (cfg.hasNostrils) {
        paintNostrils(grid, snoutColor);
    }
    
    return grid;
}

SnoutPainter::SnoutConfig SnoutPainter::calculateConfig(std::uint32_t seed) {
    SnoutConfig cfg;
    
    std::uint32_t h = drawHash(seed);
    
    cfg.length = 3 + (h % 3);     // 3-5 length
    cfg.width = 4 + (lane(seed, 1) % 2);   // 4-5 width
    cfg.height = 3 + (lane(seed, 2) & 1);  // 3-4 height
    cfg.hasNostrils = (lane(seed, 3) % 3) != 0;  // 66% chance
    
    return cfg;
}

void SnoutPainter::paintSnoutBody(VoxelGrid& grid, const SkinColor& color,
                                   const SnoutConfig& cfg) {
    // Snout tapers toward front
    std::uint32_t noiseSeed = 0x5b6febb0;
    
    for (int y = 0; y < cfg.length; ++y) {
        // Taper factor
        float taper = 1.0f - (float)y / (cfg.length * 2);
        int w = (int)(cfg.width * taper);
        int h = (int)(cfg.height * taper);
        
        int xStart = (grid.width - w) / 2;
        int zStart = (grid.height - h) / 2;
        
        for (int z = zStart; z < zStart + h; ++z) {
            for (int x = xStart; x < xStart + w; ++x) {
                SkinColor c = color.withBrightness(brightnessVar(noiseSeed));
                grid.setVoxel(x, y, z, c.toRGB());
                noiseSeed += 0x165667b1;
            }
        }
    }
}

void SnoutPainter::paintNostrils(VoxelGrid& grid, const SkinColor& color) {
    // Two dark spots near front of snout
    RGB dark = color.withBrightness(0.3f).toRGB();
    
    int frontY = 1;
    int midZ = grid.height / 2;
    
    // Left nostril
    grid.setVoxel(2, frontY, midZ, dark);
    // Right nostril
    grid.setVoxel(4, frontY, midZ, dark);
}

// ============================================================================
// HeadPainter - Combined orchestrator
// ============================================================================

HeadPainter::HeadResult HeadPainter::paint(unsigned race, std::uint32_t body,
                                            std::uint32_t detail, std::uint8_t variant) {
    HeadResult result;
    
    // Get base skin color
    SkinColor skin = getSkinColor(race, body);
    Vec3f baseColor{skin.r, skin.g, skin.b};
    
    // 1. Paint base head structure
    result.grid = structurePainter.paint(race, body, baseColor);
    
    // 2. Add face features
    Vec3f faceColor = baseColor;
    bool withNoise = (detail & 1) != 0;
    VoxelGrid face = facePainter.paint(body + 0x3d7, faceColor, withNoise);
    
    // Composite face onto head
    int faceOffsetX = (result.grid.width - face.width) / 2;
    int faceOffsetY = 0;  // Front of head
    int faceOffsetZ = result.grid.height / 2;
    compositeGrid(result.grid, face, faceOffsetX, faceOffsetY, faceOffsetZ);
    
    // 3. Add eyes and mouth.
    // 0.2.5 undead gate (VERIFIED, see undeadAngryBrows_025 in head.h): in a neutral
    // request, races 10-11 draw angry brows when lane(body, 4) & 1 == 1. Any other
    // requested expression wins, and no other race uses this coin. The port has no
    // eyebrow geometry, so the forced value is the expression passed to the eyes/mouth
    // painter. variant is the requested expression (the closure's param_6).
    int expressionOverride = -1;
    if (undeadAngryBrows_025(race, body, variant))
        expressionOverride = 2; // ANGRY
    eyesPainter.paint(result.grid, detail, baseColor, expressionOverride);
    
    // 4. Add ears/horns based on species
    if (hasLongEars(race)) {
        SkinColor earColor = skin;
        VoxelGrid leftEar = earsPainter.paint(baseColor, true);
        VoxelGrid rightEar = earsPainter.paint(baseColor, false);
        
        compositeGrid(result.grid, leftEar, 0, result.grid.depth / 2, result.grid.height / 2);
        compositeGrid(result.grid, rightEar, result.grid.width - rightEar.width, 
                     result.grid.depth / 2, result.grid.height / 2);
    }
    
    // 5. Add hair (if applicable)
    // 0.2.5 gate (VERIFIED, see hasHair_025 in head.h): elf/human males are bald when
    // lane(detail, 7) % 10 == 0; females always have hair. The hair STYLE/colour seed below
    // (body + 0xea) is the port's pre-existing 0.2.1-derived value and is UNVERIFIED for 0.2.5
    // (the real painter FUN_1803c4670 is seeded from the detail seed: detail+7 / detail+8).
    if ((race < 6 || race >= 14) && hasHair_025(race, detail)) {  // Humanoids and orcs
        SkinColor hairColor = getHairColor(body, detail);
        Vec3f hc{hairColor.r, hairColor.g, hairColor.b};
        VoxelGrid hair = hairPainter.paint(body + 0xea, hc);
        
        // Seat the hair cap on the skull. PORT-INTERNAL FIX (2026-12-03): the previous anchor
        // `height - 2` put the hair grid's *bottom* (its widest slab) two slabs above the
        // head's top occupied slab, so the whole hair volume extended past the grid and ZERO
        // hair voxels were ever written (verified with a probe: 0 of 879 in bounds). The hair
        // volume is a cap -- widest at its z=3..5, narrowing upward -- so it is now placed with
        // that widest slab one above the head's top occupied slab. The hair GEOMETRY itself is
        // still the port's own and does NOT match the real 0.2.5 painter FUN_1803c4670.
        int headTop = -1;
        for (int z = (int)result.grid.height - 1; z >= 0 && headTop < 0; --z) {
            for (uint32_t y = 0; y < result.grid.depth && headTop < 0; ++y) {
                for (uint32_t x = 0; x < result.grid.width; ++x) {
                    if (!result.grid.getVoxel((int)x, (int)y, z).isEmpty()) { headTop = z; break; }
                }
            }
        }
        // First occupied slab of the hair volume (normally z=3).
        int hairBase = -1;
        for (uint32_t z = 0; z < hair.height && hairBase < 0; ++z) {
            for (uint32_t y = 0; y < hair.depth && hairBase < 0; ++y) {
                for (uint32_t x = 0; x < hair.width; ++x) {
                    if (!hair.getVoxel((int)x, (int)y, (int)z).isEmpty()) { hairBase = (int)z; break; }
                }
            }
        }
        if (headTop < 0) headTop = (int)result.grid.height - 1;
        if (hairBase < 0) hairBase = 0;
        int hairOffsetZ = headTop + 1 - hairBase;
        int hairOffsetX = (result.grid.width - (int)hair.width) / 2;
        int hairOffsetY = (result.grid.depth - (int)hair.depth) / 2;
        // Make room above the skull so the cap is not clipped by the grid's top edge.
        int needed = hairOffsetZ + (int)hair.height;
        if (needed > (int)result.grid.height) result.grid.growHeight((uint32_t)needed);
        compositeGrid(result.grid, hair, hairOffsetX, hairOffsetY, hairOffsetZ);
    }
    
    // 6. Add snout (for applicable species)
    if (hasSnout(race)) {
        Vec3f snoutColor = baseColor;
        VoxelGrid snout = snoutPainter.paint(body + 0xc823, snoutColor);
        
        // Snout attached to front-center of face
        int snoutOffsetX = (result.grid.width - snout.width) / 2;
        int snoutOffsetY = 0;  // Front
        int snoutOffsetZ = result.grid.height / 2 - snout.height / 2;
        compositeGrid(result.grid, snout, snoutOffsetX, snoutOffsetY, snoutOffsetZ);
    }
    
    // Calculate eye attachment points for expression system
    result.eyeOffsetX = result.grid.width / 2;
    result.eyeOffsetY = 2;
    result.eyeOffsetZ = result.grid.height / 2 + 2;
    
    return result;
}

void HeadPainter::compositeGrid(VoxelGrid& dest, const VoxelGrid& src,
                                 int offsetX, int offsetY, int offsetZ) {
    for (int z = 0; z < (int)src.height; ++z) {
        for (int y = 0; y < (int)src.depth; ++y) {
            for (int x = 0; x < (int)src.width; ++x) {
                RGB voxel = src.getVoxel(x, y, z);
                if (!voxel.isEmpty()) {
                    int dx = offsetX + x;
                    int dy = offsetY + y;
                    int dz = offsetZ + z;
                    if (dest.inBounds(dx, dy, dz)) {
                        dest.setVoxel(dx, dy, dz, voxel);
                    }
                }
            }
        }
    }
}

} // namespace creature
} // namespace cwo
