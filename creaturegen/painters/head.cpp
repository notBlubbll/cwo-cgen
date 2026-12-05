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

SkinColor getEyeColor(unsigned race, std::uint32_t body, std::uint32_t detail) {
    // VERIFIED 0.2.5 rows (head.h declaration comment cites the exact sites):
    //   races 0-3 (elf/human family -- the closure dispatch sends species 0-3 to
    //     FUN_180146220 -> FUN_1803c86b0): hash(body+k)%240+10
    //   races 4-5 (dwarf, FUN_1801471e0 -> FUN_180400400): hash(detail+k)%240+10
    // Anything else keeps the port's own formula (UNVERIFIED for 0.2.5).
    if (race < 4 || race / 2 == 2) {
        const std::uint32_t s = (race / 2 == 2) ? detail : body;  // dwarf rolls detail
        return SkinColor((float)(10 + lane(s, 0) % 240),
                         (float)(10 + lane(s, 1) % 240),
                         (float)(10 + lane(s, 2) % 240));
    }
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

void EyesMouthPainter::paint(VoxelGrid& grid, unsigned race, std::uint32_t body,
                             std::uint32_t detail, const Vec3f& skinColor,
                             int expressionOverride) {
    // Eye placement calculated from seed
    // Pattern from decompilation: symmetric placement with variations
    
    std::uint32_t h0 = drawHash(detail);
    std::uint32_t h1 = lane(detail, 1);
    std::uint32_t h2 = lane(detail, 2);
    std::uint32_t h3 = lane(detail, 0x15);  // Eye-specific offset
    
    // Eye position offsets
    int eyeSpacing = 2 + ((h0 * 2) & 2);  // 2-4 spacing
    int eyeHeight = (grid.height / 2) + (h1 & 1);
    int eyeDepth = 2 + (h2 & 1);
    
    // Eye size from seed
    int eyeSize = 1 + (h3 % 3);  // 1-3
    
    // Calculate configurations
    EyeConfig leftEye = calculateEyeConfig(race, body, detail, true);
    EyeConfig rightEye = calculateEyeConfig(race, body, detail, false);
    if (expressionOverride >= 0) {
        leftEye.expression = expressionOverride;
        rightEye.expression = expressionOverride;
    }
    
    // Paint eyes
    paintEye(grid, leftEye, true);
    paintEye(grid, rightEye, false);
    
// Expression/mouth. The generic bit is the port's own, not Wollay's rule.
    // Undead neutral heads pass expressionOverride = 2 when undeadAngryBrows_025 fires.
    int expression = (expressionOverride >= 0) ? expressionOverride : (lane(detail, 0x16) & 1);
    paintMouth(grid, detail, expression);
}

EyesMouthPainter::EyeConfig EyesMouthPainter::calculateEyeConfig(unsigned race,
                                                                 std::uint32_t body,
                                                                 std::uint32_t detail,
                                                                 bool isLeft) {
    EyeConfig cfg;
    
    std::uint32_t h = drawHash(detail + (isLeft ? 0x15 : 0x16));
    std::uint32_t h2 = lane(detail, 0x17);
    
    // Position offsets
    int centerX = 6;  // Approximate grid center
    int spacing = 2 + ((h * 2) & 2);
    
    cfg.xOffset = isLeft ? (centerX - spacing) : (centerX + spacing - 1);
    cfg.yOffset = 2 + (h2 & 1);
    cfg.zOffset = 6 + ((h >> 8) & 1);
    cfg.size = 1 + (h % 3);
    
    // Eye color -- VERIFIED rows for elf/human (body seed) and dwarf (detail
    // seed); other races keep the port's own formula. See getEyeColor.
    cfg.color = getEyeColor(race, body, detail);
    cfg.expression = (lane(detail, 0x18) & 3);
    
    return cfg;
}

void EyesMouthPainter::paintEye(VoxelGrid& grid, const EyeConfig& cfg, bool isLeft) {
    // The eye voxels take the painter's colour argument. In the 0.2.5 binary
    // FUN_1803cb370 scales it by 0.5 for its half-scale store; this port stores
    // full-range bytes, so the raw colour is used (body_base.cpp:37-39).
    // The sclera/pupil split is the port's own: the binary's eye-vs-pupil
    // geometry is not decoded, only that this colour is the eye painter's input.
    RGB eyeColor{cfg.color.toRGB()};
    
    // Paint eye based on size
    for (int dz = 0; dz < cfg.size; ++dz) {
        for (int dx = 0; dx < cfg.size; ++dx) {
            int x = cfg.xOffset + dx;
            int y = cfg.yOffset;
            int z = cfg.zOffset + dz;
            
            if (grid.inBounds(x, y, z)) {
                grid.setVoxel(x, y, z, eyeColor);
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
// paint025 -- byte-level port of the REAL 0.2.5 elf/human hair painter
// FUN_1803c4670 (RVA 0x3C4670, .pdata 0x1803c4670..0x1803c86b0).
//
// Structure follows the binary exactly: the shared prefix (3 slab boxes, the
// two side columns, the front lip, the two bangs boxes, the female ellipsoids,
// the four corner ticks and the taper strip), the style dispatch (male table
// {0,1,2,3,4} mod 5, female {1,2} mod 2), the four style bodies, the default
// path and the shared strand tail.
//
// Register-state note: the strand tail is entered from five different style
// exits, and style 1's two exits leave the emitted-blue register (r9 in the
// binary) holding the last written blue byte instead of p8. The strand's zi
// loop and its p8 >= -p9 gate are bounded by that register, so it is emulated
// here as r9reg. Everything else (r8/r10/r11/r12/r15) is reloaded on every
// exit edge, as in the assembly.
// ============================================================================

namespace {

// FUN_180483da0 -- gradient (with the optional per-voxel noise term).
void h025Gradient(const HairCtx025& c, float* o, int px, int py, int pz) {
    const int zLo = c.zLo;
    const int span = c.zHi - zLo;
    const bool noise = (c.noise == 1);
    if (span == 0 || pz == zLo || pz < zLo) {
        if (!noise) {
            o[0] = c.a[0]; o[1] = c.a[1]; o[2] = c.a[2];
            return;
        }
        std::uint32_t h = (std::uint32_t)pz * 0x26254a26u + (std::uint32_t)py * 0x27d4eb2fu +
                          (std::uint32_t)px * 0x165667b1u;
        h = (h >> 13 ^ h) * 0x4bf19f61u;
        const float n = (float)((h >> 16 ^ h) % 999u) * 0.001f * 0.1f + 0.95f;
        o[0] = n * c.a[0]; o[1] = n * c.a[1]; o[2] = n * c.a[2];
        return;
    }
    if (pz < c.zHi) {
        const float t = (float)(pz - zLo) / (float)span;
        o[0] = c.a[0] + t * (c.b[0] - c.a[0]);
        o[1] = c.a[1] + t * (c.b[1] - c.a[1]);
        o[2] = c.a[2] + t * (c.b[2] - c.a[2]);
        if (noise) {
            std::uint32_t h = (std::uint32_t)pz * 0x26254a26u + (std::uint32_t)py * 0x27d4eb2fu +
                              (std::uint32_t)px * 0x165667b1u;
            h = (h >> 13 ^ h) * 0x4bf19f61u;
            const float n = (float)((h >> 16 ^ h) % 999u) * 0.001f * 0.1f + 0.95f;
            o[0] *= n; o[1] *= n; o[2] *= n;
        }
        return;
    }
    if (!noise) {
        o[0] = c.b[0]; o[1] = c.b[1]; o[2] = c.b[2];
        return;
    }
    std::uint32_t h = (std::uint32_t)pz * 0x26254a26u + (std::uint32_t)py * 0x27d4eb2fu +
                      (std::uint32_t)px * 0x165667b1u;
    h = (h >> 13 ^ h) * 0x4bf19f61u;
    const float n = (float)((h >> 16 ^ h) % 999u) * 0.001f * 0.1f + 0.95f;
    o[0] = n * c.b[0]; o[1] = n * c.b[1]; o[2] = n * c.b[2];
}

inline int h025SignedDiv2(int v) { return v >= 0 ? v / 2 : -((-v + 1) / 2); }
inline int h025Div2(int v) { return v / 2; }  // binary: shr 1 (v >= 0 on every use)

} // namespace

// Gradient context of FUN_1803c4670 (FUN_1803c86b0 @ 0x1803ca81e): the elf/human
// call passes zLo=0, zHi=12, noiseFlag=0 with A/B rolled from the DETAIL seed.
//   A = (hash(D)%240+10, hash(D+1)%240+10, hash(D+3)%240+10)
//   B = (A.b + t*(hash(D)%240 - hash(D+3)%240),
//        hash(D+4)%240+10 + t*(hash(D+1)%240 - hash(D+4)%240),
//        hash(D+6)%240+10 + t*(hash(D+3)%240 - hash(D+6)%240))
//   t = (hash(D+6)%1000)/999
HairCtx025 hairCtx025(std::uint32_t detailSeed) {
    const std::uint32_t hD  = drawHash(detailSeed);
    const std::uint32_t hD1 = drawHash(detailSeed + 1u);
    const std::uint32_t hD3 = drawHash(detailSeed + 3u);
    const std::uint32_t hD4 = drawHash(detailSeed + 4u);
    const std::uint32_t hD6 = drawHash(detailSeed + 6u);
    const float t = (float)(hD6 % 1000u) / 999.0f;
    HairCtx025 c;
    c.zLo = 0;
    c.a[0] = (float)(hD % 240u + 10u);
    c.a[1] = (float)(hD1 % 240u + 10u);
    c.a[2] = (float)(hD3 % 240u + 10u);
    c.zHi = 12;
    c.b[0] = c.a[2] + t * (float)(int)(hD % 240u - hD3 % 240u);
    c.b[1] = (float)(hD4 % 240u + 10u) + t * (float)(int)(hD1 % 240u - hD4 % 240u);
    c.b[2] = (float)(hD6 % 240u + 10u) + t * (float)(int)(hD3 % 240u - hD6 % 240u);
    c.noise = 0;
    return c;
}

void HairPainter::paint025(VoxelGrid& g, const HairCtx025& ctx, int x, int y, int z,
                           int w, int d, int p8, int p9, std::uint32_t seed, bool female,
                           bool* hitExtraLoop) {
    if (hitExtraLoop) *hitExtraLoop = false;

    // Emulated r9 register (clobbered by every emit to the written blue byte).
    std::uint32_t r9reg = (std::uint32_t)p8;

    // One voxel write: FUN_180483da0 -> x0.5 -> truncate -> store. The port
    // stores the game's unpacked full-range byte 2*(int)(0.5f*channel).
    auto emit = [&g, &r9reg](int px, int py, int pz, const HairCtx025& c) {
        if (!g.inBounds(px, py, pz)) return;
        float col[3];
        h025Gradient(c, col, px, py, pz);
        const int r = (int)(0.5f * col[0]);
        const int gg = (int)(0.5f * col[1]);
        const int b = (int)(0.5f * col[2]);
        r9reg = (std::uint32_t)b;  // vcvttss2si r9d, xmm2
        RGB v;
        v.r = (std::uint8_t)(2 * r);
        v.g = (std::uint8_t)(2 * gg);
        v.b = (std::uint8_t)(2 * b);
        g.setVoxel(px, py, pz, v);
    };
    auto black = [&g](int px, int py, int pz) {
        RGB v = g.getVoxel(px, py, pz);
        return v.r == 0 && v.g == 0 && v.b == 0;
    };

// FUN_1804825a0 -- box with the four vertical corner columns of its bottom
    // and top slabs skipped.
    auto box = [&](const HairCtx025& c, int px, int py, int pz, int pw, int pd, int ph) {
        if (pw <= 0 || pd <= 0 || ph <= 0) return;
        for (int xx = px; xx < px + pw; ++xx) {
            for (int yy = py; yy < py + pd; ++yy) {
                const bool inner = (xx != px && xx != px + pw - 1) ||
                                   (yy != py && yy != py + pd - 1);
                if (inner) emit(xx, yy, pz, c);
                for (int k = 0; k <= ph - 2; ++k) {
                    if (inner || k != ph - 2) emit(xx, yy, pz + 1 + k, c);
                }
            }
        }
    };

    // FUN_1804828e0 -- ellipsoid: (x/2+x, y/2+y, z/2+z) centre, 2/d per axis,
    // write when the normalised squared distance <= 1.
    auto ell = [&](const HairCtx025& c, int px, int py, int pz, int pw, int pd, int ph) {
        if (pw <= 0 || pd <= 0 || ph <= 0) return;
        const float cx = (float)pw * 0.5f + (float)px;
        const float cy = (float)pd * 0.5f + (float)py;
        const float cz = (float)ph * 0.5f + (float)pz;
        const float fx = 2.0f / (float)pw;
        const float fy = 2.0f / (float)pd;
        const float fz = 2.0f / (float)ph;
        for (int xx = px; xx < px + pw; ++xx) {
            const float a = fx * (cx - ((float)xx + 0.5f));
            const float a2 = a * a;
            for (int yy = py; yy < py + pd; ++yy) {
                const float b = fy * (cy - ((float)yy + 0.5f));
                const float s = a2 + b * b;
                for (int zz = pz; zz < pz + ph; ++zz) {
                    const float e = fz * (cz - ((float)zz + 0.5f));
                    if (s + e * e <= 1.0f) emit(xx, yy, zz, c);
                }
            }
        }
    };

    // ---- shared prefix -----------------------------------------------------
    // style id: male {0,1,2,3,4} mod 5 (DAT_18052e6b0, fifth dword forced to 4),
    // female the immediate 0x200000001 = {1,2} mod 2.
    const int styleId = female ? ((drawHash(seed) % 2u) == 0 ? 1 : 2)
                               : (int)(drawHash(seed) % 5u);

    box(ctx, x, y - 1, z + 1, w, d + 1, 1);   // 0x1803c47b1
    box(ctx, x, y - 1, z + 2, w, d, 1);       // 0x1803c47e5
    box(ctx, x + 1, y, z + 3, w - 2, d - 2, 1);  // 0x1803c4836

    const int rightX = x + w;  // [rsp+0x70] low dword (right side column / taper)

    // Side columns, gated d > 3: y from y+1 while < y+d-2.
    if (d > 3) {
        for (int yy = y + 1; yy < y + d - 2; ++yy) emit(x - 1, yy, z + 1, ctx);
        for (int yy = y + 1; yy < y + d - 2; ++yy) emit(rightX, yy, z + 1, ctx);
    }

    // Front lip, gated w > -2 && p9 > 0 && d > 5.
    if (w > -2 && p9 > 0 && d > 5) {
        const int xLast = x + w;  // outer loop runs x-1 .. x+w inclusive
        for (int xx = x - 1; xx <= xLast; ++xx) {
            for (int yy = y; yy <= y + d / 2 - 3; ++yy) {
                for (int zz = z - p9 + 1; zz <= z; ++zz) emit(xx, yy, zz, ctx);
            }
        }
    }

    // Bangs thickness roll: hash(seed+1)%5; female style-1 gets +3; forced to 0
    // when hash(seed+2)&1 (female only -- male esi is 0 so the cmovne is dead).
    int bangU = (int)(drawHash(seed + 1) % 5u);
    if (female) {
        if (styleId == 1) bangU += 3;
        if (drawHash(seed + 2) & 1u) bangU = 0;
    }
    const float bangF = (float)bangU * 0.5f + (float)p9;      // u*0.5 + p9
    const float bangI = (float)(bangU + p9);                 // (float)(u + p9)
    box(ctx, x, y - 1, (int)((float)(z + 1) - bangF), w, 1, (int)(bangF + 2.0f));
    box(ctx, x + 1, y - 2, (int)((float)(z + 2) - bangI), w - 2, 1, (int)bangI);

    // Female-only ellipsoids, gated hash(seed+2)&1. They advance the seed
    // cursor by 10 (stored cursor seed+13 instead of seed+3).
    int cursor = female ? (int)seed + 3 : (int)seed + 2;   // [rsp+0xd8]
    if (female && (drawHash(seed + 2) & 1u)) {
        const int c = (int)seed + 3;                        // r15 / uVar9
        const std::uint32_t r5 = drawHash((std::uint32_t)c) % 5u;
        const std::uint32_t cr = drawHash((std::uint32_t)(c + 2)) % 210u + 30u;
        const std::uint32_t cg = drawHash((std::uint32_t)(c + 3)) % 210u + 30u;
        const std::uint32_t cb = drawHash((std::uint32_t)(c + 4)) % 210u + 30u;
        HairCtx025 flat = ctx;
        flat.zLo = 0; flat.zHi = 0; flat.noise = 0;
        flat.a[0] = (float)cr; flat.a[1] = (float)cg; flat.a[2] = (float)cb;
        flat.b[0] = (float)cr; flat.b[1] = (float)cg; flat.b[2] = (float)cb;
        const int side = (int)(drawHash((std::uint32_t)(c + 5)) % 3u) * 2 + 2;
        const int half = h025Div2(side);
        const int baseXY = h025SignedDiv2(w) + x;
        ell(flat, baseXY - half,
            (int)(drawHash((std::uint32_t)(c + 6)) & 1u) + y - 4,
            (int)r5 + z - 3 - half, side, side, side);
        const int w2 = (int)(drawHash((std::uint32_t)(c + 1)) & 1u) * 2 + 4;
        const std::uint32_t h6 = drawHash((std::uint32_t)(c + 7)) % 6u;
        const std::uint32_t bit11 = drawHash((std::uint32_t)(c + 8)) & 1u;
        ell(ctx, baseXY - h025Div2(w2), (int)bit11 + y - 6,
            z + (int)r5 + (int)bit11 - (int)h6 - 7, w2, 4, (int)h6 + 4);
        cursor = c + 10;
    }

    // Four corner ticks, all at (x-1 | x+w, y+d/2-1 | y+d/2-2, z-2..z | z-3..z).
    const int tickY1 = y + d / 2 - 1;
    const int tickY2 = y + d / 2 - 2;
    for (int zz = z - 2; zz <= z; ++zz) emit(x - 1, tickY1, zz, ctx);
    for (int zz = z - 3; zz <= z; ++zz) emit(x - 1, tickY2, zz, ctx);
    for (int zz = z - 2; zz <= z; ++zz) emit(rightX, tickY1, zz, ctx);
    for (int zz = z - 3; zz <= z; ++zz) emit(rightX, tickY2, zz, ctx);

    // Taper strip: hash(cursor)&1+2 rows, weight (len-i)/len optionally squared.
    {
        const std::uint32_t tLen = drawHash((std::uint32_t)cursor) & 1u;
        const int len = (int)tLen + 2;
        const std::uint32_t baseRoll = drawHash((std::uint32_t)(cursor + 1));
        const bool square = (drawHash((std::uint32_t)(cursor + 2)) & 1u) == 0;
        const float base = (float)(baseRoll % 6u + (female ? 2u : 0u) + 3u);
        const float flen = (float)len;
        for (int i = 0; i < len; ++i) {
            float t = (float)(len - i) / flen;
            if (square) t = 1.0f - (1.0f - t) * (1.0f - t);
            const int h = (int)(base * t);
            if (h <= 0) continue;
            const int yy = y + d / 2 + i;
            for (int zz = z - h + 1; zz <= z; ++zz) {
                emit(x - 1, yy, zz, ctx);
                emit(rightX, yy, zz, ctx);
            }
        }
    }

    // ---- dispatch ----------------------------------------------------------
    // male r11 = cursor+4 (seed+6), female r11 = [rsp+0xe8] = cursor+3.
    const int bodyCursor = female ? cursor + 3 : cursor + 4;
    std::uint32_t gateBit = 0;
    if (!female) gateBit = drawHash((std::uint32_t)(cursor + 3)) & 1u;  // [rsp+0x88]
int reg11 = bodyCursor;

    // One style-1 column curve. Curve 1 (0x1803c582b) and curve 2 (0x1803c6815)
    // share the whole body; only the rolls, the bias/drop reflection, the x base
    // and the occupancy row count differ.
    const int lim = w / 2 - 2;  // occupancy gate limit [rsp+0xd8]/r13d
    auto s1Curve = [&](int count, int bias, int drop, int lowMode, int highMode,
                       float divisor, bool isCurve2, int occRows) {
        if (count <= 0) return;
        for (int i = 0; i < count; ++i) {
            const float t = (float)i / divisor;
            float low, high;
            switch (lowMode) {
                case 1:  low = t * t; break;
                case 2:  low = 1.0f - (1.0f - t) * (1.0f - t); break;
                default: low = t; break;
            }
            switch (highMode) {
                case 1:  high = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t); break;
                case 2:  high = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t) * (1.0f - t); break;
                default: high = t; break;
            }
            const int zLo = (int)(((float)(z - drop) + (float)drop * low) + 0.5f);
            const int zHiRaw = (int)(((float)(z + 2 - drop) + (float)drop * high) + 0.5f);
            const int zHi = zHiRaw + ((i != 0 && zHiRaw - zLo < 2) ? 1 : 0);
            // Column x base: the binary keeps the base in the invariant stack
            // slot [rsp+0x70] (= rightX, written once at 0x1803c4a55) and
            // reloads it into the x-base register at every occupancy gate
            // (0x1803c5d1f / 0x1803c6c7b / 0x1803c6f13 / 0x1803c7034), so each
            // column of curve 2 uses the fixed base rightX - i. (Curve 1 walks
            // (x - 1) + i instead.) There is no carried-over leftover to track.
            const int xv = isCurve2 ? rightX - i : (x - 1) + i;
            const int yFront = d + y;
            bool frontRan = false;
            if (zHi > zLo) {
                for (int zz = zLo; zz < zHi; ++zz) emit(xv, yFront, zz, ctx);
                frontRan = true;
            }
            if (i == 0) continue;
            // Second run (0x1803c5bf0 / 0x1803c6b50): z outer in [zLo+1, zHi],
            // y inner in [d+y-2, d+y) -- the byte loops are zz-outer/yy-inner.
            if (frontRan) {
                for (int zz = zLo + 1; zz <= zHi; ++zz) {
                    for (int yy = d + y - 2; yy < d + y; ++yy) emit(xv, yy, zz, ctx);
                }
            }
            // Occupancy gate: a skipped front run still falls into the occupancy
            // dispatch (0x1803c5bc0 / 0x1803c6b30), so the rows below run for
            // every 0 < i < lim regardless of whether the window was empty.
            if (i >= lim) continue;
            // Occupancy rows: curve 1 paints y = d+y-1, d+y-2; curve 2 also d+y-3.
            // Every layer is only repainted when already occupied -- the
            // "z-1 occupied" path (0x1803c6cef jne / 0x1803c5da5 jne) stores z-1
            // once and then falls into the ordinary z-probe (0x1803c6f01 ->
            // 0x1803c6d2b / 0x1803c5f99 -> 0x1803c5ddb), so neither curve ever
            // creates a voxel here. Probes read three distinct cells, so
            // precomputing them is exact.
            for (int k = 0; k < occRows; ++k) {
                const int yy = d + y - 1 - k;
                if (!black(xv, yy, z - 1)) emit(xv, yy, z - 1, ctx);
                if (!black(xv, yy, z)) emit(xv, yy, z, ctx);
                if (!black(xv, yy, z + 1)) emit(xv, yy, z + 1, ctx);
            }
        }
    };

    if (styleId == 0) {
        // Default path (local_160 == 0, male only): straight to the strand gate.
        r9reg = (std::uint32_t)p8;
        reg11 = bodyCursor;
    } else if (styleId == 1) {
        const std::uint32_t r11save = (std::uint32_t)reg11;
        const int roll = (int)(drawHash(r11save) % 7u);
        const int bias = roll - 3;
        const int count = roll + w / 2 - 3;
        const int lowMode = (int)(drawHash(r11save + 2u) % 3u);
        const int highMode = (int)(drawHash(r11save + 1u) % 3u);
        const int dropRoll = (int)(drawHash(r11save + 3u) & 3u);
        const int drop = (bias < 0 ? bias : 0) + dropRoll + 3;
        const float div1 = (float)w * 0.5f + (float)bias - 1.0f;
        s1Curve(count, bias, drop, lowMode, highMode, div1, false, 2);
        // Curve 2 (0x1803c6815): count = floor(w/2) - bias, drop reflected.
        const int count2 = w / 2 - bias;
        if (count2 <= 0) {
            r9reg = (std::uint32_t)p8;          // funnel 0x1803c75c4
            reg11 = (int)r11save + 7;
        } else {
            s1Curve(count2, bias,
                    (int)(drawHash(r11save + 6u) & 3u) - (bias > 0 ? bias : 0) + 3,
                    (int)(drawHash(r11save + 5u) % 3u),
                    (int)(drawHash(r11save + 4u) % 3u),
                    (float)w * 0.5f - (float)bias - 1.0f, true, 3);
            r9reg = (std::uint32_t)p8;          // funnel 0x1803c75c4 / exit 0x1803c7067
            reg11 = (int)r11save + 7;           // [rsp+0xd8] = r11+7 (0x1803c6842)
        }
    } else if (styleId == 2) {
        r9reg = (std::uint32_t)p8;
        if (w > 0) {
            const int endA = (int)(drawHash((std::uint32_t)reg11) & 3u) + 1;
            const int endB = (int)(drawHash((std::uint32_t)(reg11 + 1)) & 3u) + 1;
            const float divw = (float)w - 1.0f;
            for (int i = 0; i < w; ++i) {
                const float t = (float)i / divw;
                const int height = (int)((float)endA * (1.0f - t) + (float)endB * t);
                if (height <= 0) continue;
                const bool edge = (i == 0 || i == w - 1);
                // Edge columns: y in [d+y-2, d+y). Interior: [d+y-2, d+y].
                const int yLast = edge ? d + y - 1 : d + y;
                for (int yy = d + y - 2; yy <= yLast; ++yy) {
                    for (int zz = z - height + 1; zz <= z; ++zz) emit(x + i, yy, zz, ctx);
                }
            }
            if (w >= 5) {
                for (int xx = x + 2; xx < x + w - 2; ++xx) emit(xx, d + y, z + 1, ctx);
                for (int xx = x + 2; xx < x + w - 2; ++xx) emit(xx, d + y - 1, z + 2, ctx);
            }
        }
        reg11 = bodyCursor + 2;
    } else if (styleId == 3) {
        // Style 3 is male-only. The length-roll cursor starts at r11+1 (0x1803c60cb).
        std::uint32_t cur = (std::uint32_t)(reg11 + 1);
        if (p8 >= 0 && (drawHash((std::uint32_t)reg11) % 3u) != 0) {
            // Tail A (0x1803c7166): x walk i = -1..w, z walk zi = 0..p8.
            for (int i = -1;; ++i) {
                const int xv = x + i;
                for (int zi = 0;; ++zi) {
                    const int zv = z + zi;
                    if (xv >= 0 && (d + y - 2) >= 0 && zv >= 0 &&
                        xv < (int)g.width && (d + y - 2) < (int)g.depth &&
                        zv < (int)g.height && !black(xv, d + y - 2, zv)) {
                        // Probe: first of d+y-1..d+y+2 that is out of range or black;
                        // d+y+2 only selects when negative; d+y+3 when d+y+2 is painted.
                        int ysel = -1;
                        const int cand[4] = {d + y - 1, d + y, d + y + 1, d + y + 2};
                        for (int k = 0; k < 4; ++k) {
                            if (xv < 0 || zv < 0 || cand[k] < 0 || cand[k] >= (int)g.depth ||
                                black(xv, cand[k], zv)) { ysel = cand[k]; break; }
                        }
                        if (ysel < 0) ysel = black(xv, cand[3], zv) ? cand[3] : d + y + 3;
                        const std::uint32_t h = drawHash(cur);
                        cur += 1u;
                        const int rem = (int)(h % 5u);
                        if (rem >= 3) {
                            const int yEnd = ysel + rem - 2;
                            for (int yy = ysel; yy < yEnd; ++yy) emit(xv, yy, zv, ctx);
                        }
                    }
                    if (zi == p8) break;
                }
                if (i == w) break;
            }
        }
        // Tail B (0x1803c779f) -- reached for every real box: x walk i = -1..w,
        // y walk j = -1..d, cursor continuing from tail A.
        for (int i = -1;; ++i) {
            const int xv = x + i;
            for (int j = -1;; ++j) {
                const int yv = y + j;
                if (xv >= 0 && yv >= 0 && z >= 0 && xv < (int)g.width &&
                    yv < (int)g.depth && z < (int)g.height && !black(xv, yv, z)) {
                    // Z probe: first of z+1..z+4 that is < 0 or black, with the
                    // dimZ-z == k dimZ shortcut; z+5 when z+4 is painted.
                    int zsel = -1;
                    for (int k = 1; k <= 4; ++k) {
                        if ((int)g.height - z == k) { zsel = (int)g.height; break; }
                        if (z + k < 0 || black(xv, yv, z + k)) { zsel = z + k; break; }
                    }
                    if (zsel < 0) zsel = z + 5;
                    const std::uint32_t h = drawHash(cur);
                    cur += 1u;
                    const int rem = (int)(h % 5u);
                    if (rem >= 3) {
                        const int zEnd = zsel + rem - 2;
                        for (int zz = zsel; zz < zEnd; ++zz) emit(xv, yv, zz, ctx);
                    }
                }
                if (j == d) break;
            }
            if (i == w) break;
        }
        r9reg = (std::uint32_t)p8;  // tail-B leaves r9=p8 via the reload idioms
                                    // (0x1803c780d / 0x1803c789a) on every path
                                    // converging on the exit edge 0x1803c7794
        // Neg-exit strand gate (0x1803c7739): divert into the extra loop when
        // d >= 2 && hash(cur)%3 != 0 && p8 >= -2. Bytes: the %3 test is the
        // magic-multiply idiom (h*0xAAAAAAAB < 0x55555556 <=> h%3==0, checked
        // numerically over 200k values), inverted by the OR/skip chain
        // (cmp edx,2 / setl cl @0x1803c776c..76f; mov dl,1 @0x1803c7772;
        // or cl,al / jne skip @0x1803c7774..776; cmp r9d,-2 / jge
        // 0x1803c7bbf @0x1803c7778..77c). The gate stages r11 = cur+1
        // (lea r11d,[rax+1] @0x1803c7739) -- the extra loop's start cursor --
        // and hashes cur without consuming it separately.
        if (d >= 2 && (drawHash(cur) % 3u) != 0 && p8 >= -2) {
            if (hitExtraLoop) *hitExtraLoop = true;
            // ---- Extra loop A (0x1803c7bbf) ---------------------------------
            // Entry seeds the probe slots from r15 = x ([rsp+0xd0] = x written
            // 0x1803c4856, live through the tail-B exit reload 0x1803c77e8):
            // C4 = x-5 @0x1803c7bc3, B0 = x-2 @0x1803c7bce, B8 = x-3 @0x1803c7bda,
            // D8 = x-4 @0x1803c7be6. Cand1 reads slot58 = x-1: the single
            // pre-loop writer 0x1803c486b stores r9, and r9 was RELOADED to
            // r15-1 = x-1 at 0x1803c4846 (lea r9d,[r15-1]) after the box#3 call
            // consumed the earlier S_C8 load of 0x1803c482e -- confirmed by the
            // gen_tracer ground truth on detail=42: loop-A bursts anchor exactly
            // at x-1/x-2/x-3 (ra=0x3c7e8a runs (2..3,5,9),(1..2,6,8),(3,6,12),
            // (2,7,8),(1..2,9,10),(1..2,11,10)). Slot78 (emit-y twin) seeds from
            // S_108 = y-1 @0x1803c7bfa. Outer
            // limit S_F8 = d-2 ([rsp+0xf8] written 0x1803c47f7, lea eax,[rbp-2]).
            // Both walks are do-while: outer i = -1..d-3 (inc/cmp/je
            // 0x1803c7c08..7c15), inner k = -2..p8 INCLUSIVE (the exit test
            // cmp r13d,r9d @0x1803c7c66 runs AFTER the body, so body(k=p8)
            // executes; r9 = p8 from the tail-B reload idioms 0x1803c780d/789a).
            // Per (i,k) the binary probes (x, y+i, z+k): sign-or-chain
            // 0x1803c7c72..7c76, bounds 0x1803c7c7c..7c8d, flat index
            // (depth*zp + yCur)*width + x @0x1803c7c8f..97, RGB-all-zero =
            // black @0x1803c7c9f..cb4. When filled, the emit anchor is the
            // first BLACK of the flat probes plane+{x-1, x-2, x-3, x-4} (chain
            // 0x1803c7cb6..7dbd; negative slots short-circuit unprobed through
            // the js edges 0x1803c7cd8/7d29/7d80/7dcd; a PAINTED x-4 selects
            // the x-5 fallback through the cmove pair 0x1803c7def/7df7).
            // The cursor advances by exactly 1 per filled hit (r8 = r11+1
            // 0x1803c7dfb, hash(r11) 0x1803c7dff..7e37, both rem branches
            // install r11+1: direct @0x1803c7c46 or via the [rsp+0x68] save /
            // post-burst reload 0x1803c7e40 / 0x1803c7f1b -- the save never
            // diverges from r11). rem = hash%5 >= 3 emits rem-2 voxels over
            // [anchor-rem+3 .. anchor] (counter init 0x1803c7e45..4b, exit
            // test AFTER each emit 0x1803c7e60..6a) -- all at (xx, y+i, z+k):
            // the gradient gets z = ebp @0x1803c7e70 and the store plane tracks
            // z+k because S_F0 = z-2 (rewritten 0x1803c50e4 on the post-bangs
            // merge every execution) is pre-incremented per k step
            // (inc esi @0x1803c7c64), giving store z = (z-2)+(k+2) = z+k.
            std::uint32_t exCur = (std::uint32_t)cur + 1;
            const long volCells = (long)g.width * g.depth * g.height;
            auto filledFlat = [&](long flatIdx) {
                // Raw data-base + 3*flat probe like the binary; out-of-volume
                // offsets read as black in the port's grid (documented residual:
                // the binary would read adjacent heap there).
                if (flatIdx < 0 || flatIdx >= volCells) return false;
                return !black((int)(flatIdx % g.width),
                              (int)((flatIdx / g.width) % g.depth),
                              (int)(flatIdx / ((long)g.width * g.depth)));
            };
            // First-black-wins chain over raw-slot candidates; negative slots
            // short-circuit; a painted LAST candidate picks the fallback.
            auto pickAnchorA = [&](long plane) {
                if (x - 1 < 0 || !filledFlat(plane + x - 1)) return x - 1;   // cand1 slot58
                for (int s = x - 2; s >= x - 4; --s) {
                    if (s < 0) return s;                            // js edge
                    if (!filledFlat(plane + s)) return s;           // black wins
                }
                return x - 5;   // painted x-4 -> C4 fallback (cmove 0x1803c7df7)
            };
            const int outerLim = d - 2;   // S_F8
            for (int i = -1;; ++i) {
                const int yCur = y + i;   // edi; slot78 twin (y-1 + i+1)
                for (int k = -2;; ) {
                    const int zp = z + k; // ebp = r10 + r13
                    if (x >= 0 && yCur >= 0 && zp >= 0 && x < (int)g.width &&
                        yCur < (int)g.depth && zp < (int)g.height &&
                        !black(x, yCur, zp)) {
                        const long plane = ((long)g.depth * zp + yCur) * g.width;
                        const int anchor = pickAnchorA(plane);
                        const std::uint32_t h = drawHash(exCur);
                        exCur += 1u;
                        const int rem = (int)(h % 5u);
                        if (rem >= 3) {
                            for (int xx = anchor - rem + 3; xx <= anchor; ++xx)
                                emit(xx, yCur, zp, ctx);
                        }
                    }
                    if (k == p8) break;   // exit on the OLD k (0x1803c7c66)
                    ++k;
                }
                if (i == outerLim - 1) break;  // incremented i reaches S_F8
            }
            // ---- Stripe loop (0x1803c7fbb) ------------------------------------
            // Entered when loop A's outer i hits S_F8 (je 0x1803c7f42
            // @0x1803c7c15). Entry re-seeds the slots around rightX = x+w
            // ([rsp+0x70], invariant written 0x1803c4a55 from r13 = w+x):
            // C4 = w+x+4 @0x1803c7f57, B0 = rightX+1 @0x1803c7f61, B8 = rightX+2
            // @0x1803c7f6c, D8 = rightX+3 @0x1803c7f77; slot54 (emit-y twin)
            // re-seeds from S_108 @0x1803c7f8b; slot60 = rightX-1 @0x1803c7f97;
            // the walk counter restarts at -1 @0x1803c7f7e under the SAME S_F8
            // limit (cmp @0x1803c7fae) and the same k range. The fill probe sits
            // at (rightX-1, y+t, z+k) with the odd 'rightX <= width' bound
            // (cmp [rsp+0x70],ecx / jg @0x1803c801c -- equal to rightX-1 < width)
            // and index (depth*zp + yp)*width + rightX-1 @0x1803c8031..3a.
            // Candidate chain (0x1803c8058..81ab): the G1/G2 setcc gates
            // (signs + rightX vs width; failures choose the preloaded edi,
            // rightX-1 @0x1803c806a-era or rightX @0x1803c8085) are followed by
            // candA probing plane+rightX directly (black -> rightX, painted ->
            // next); candB/C/D = rightX+1/+2/+3 each gate on slot<0 || slot>=width
            // BEFORE probing (a gate failure chooses the slot itself, e.g.
            // 0x1803c80e9 jne with edi preloaded @0x1803c80d0), first black
            // wins, and a painted rightX+3 selects the w+x+4 fallback (cmove
            // pair 0x1803c81a1/81a8). Cursor bookkeeping identical to loop A
            // (advance-then-test @0x1803c81ab..81ea, save/reload
            // 0x1803c81f0 / 0x1803c82b4). rem >= 3 emits UPWARD from the anchor
            // over [anchor .. anchor+rem-3] (limit edi0+rem-2 built
            // 0x1803c81f5..fd; post-increment exit test 0x1803c8200..05) at
            // (xx, y+t, z+k) -- same z-tracking identity as loop A (inc esi
            // @0x1803c8004 over S_F0 = z-2).
            const int rightXv = rightX;
            auto pickAnchorS = [&](long plane, int rx) {
                if (!filledFlat(plane + rx)) return rx;             // candA black
                for (int s = rx + 1; s <= rx + 3; ++s) {
                    if (s < 0 || s >= (int)g.width) return s;       // gate-fail choice
                    if (!filledFlat(plane + s)) return s;           // black wins
                    if (s == rx + 3) return w + x + 4;              // painted last: cmove fallback
                }
                return rx + 3;   // unreachable
            };
            for (int t = -1;; ++t) {
                const int yp = y + t;   // r15d body-top twin (0x1803c7fcb); slot54 twin
                for (int k = -2;; ) {
                    const int zp = z + k;
                    const int rxm1 = rightXv - 1;
                    if (rxm1 >= 0 && yp >= 0 && zp >= 0 && rightXv <= (int)g.width &&
                        yp < (int)g.depth && zp < (int)g.height &&
                        !black(rxm1, yp, zp)) {
                        const long plane = ((long)g.depth * zp + yp) * g.width;
                        int anchor;
                        if (rightXv > (int)g.width) {
                            anchor = rxm1;   // G1 fail (dead after the fill bound)
                        } else if (rightXv >= (int)g.width) {
                            anchor = rightXv;  // G2 fail: edi := rightX @0x1803c8085
                        } else {
                            anchor = pickAnchorS(plane, rightXv);
                        }
                        const std::uint32_t h = drawHash(exCur);
                        exCur += 1u;
                        const int rem = (int)(h % 5u);
                        if (rem >= 3) {
                            for (int xx = anchor; xx <= anchor + rem - 3; ++xx)
                                emit(xx, yp, zp, ctx);
                        }
                    }
                    if (k == p8) break;
                    ++k;
                }
                if (t == outerLim - 1) break;  // -> post-extra strand gate
            }
            // Post-extra strand gate (0x1803c82db, je @0x1803c7fb5): r15 = x
            // reloaded ([rsp+0xd0]), dl FORCED to 1 (mov dl,1 @0x1803c82e3),
            // the w >= -1 / dl&1 / r9 >= -p9 checks (@0x1803c82e5..8306) are the
            // shared-tail condition below (strandBit is true for style 3), and
            // r9 = p8 holds through the reload idiom 0x1803c82ce -- so the
            // shared tail runs with the ADVANCED cursor and the zi floor -p9
            // ([rsp+0x60] rewrite @0x1803c82ff) its zi = -p9 start mirrors.
            reg11 = (int)exCur;
            r9reg = (std::uint32_t)p8;
        } else {
            reg11 = (int)cur + 1;
        }
    } else if (styleId == 4) {
        r9reg = (std::uint32_t)p8;
        const std::uint32_t h0 = drawHash((std::uint32_t)reg11);
        const std::uint32_t h1 = drawHash((std::uint32_t)(reg11 + 1));
        const float t0 = (float)(h0 % 1000u) / 999.0f * 6.0f - 3.0f;
        const float t1 = (float)(h1 % 1000u) / 999.0f * 6.0f - 3.0f;
        const float wf = (float)w;
        const float xPlusHalfW = wf * 0.5f + (float)x;  // xmm11
        box(ctx, x, (int)((float)(y + d + 1) - 6.0f), z, w, 6, 3);        // box A
        box(ctx, (int)(t0 * 0.5f + (xPlusHalfW - wf * 0.75f * 0.5f)),
            (int)(t1 * 0.5f + ((float)(y + d + 1) - 4.5f)), z + 1,
            (int)(wf * 0.75f + 0.5f), 5, 3);                              // box B
        const float wq = wf * 0.75f * 0.75f;
        box(ctx, (int)(t0 + (xPlusHalfW - wq * 0.5f)),
            (int)(t1 + ((float)(y + d + 1) - 3.375f)), z + 2,
            (int)(wq + 0.5f), 3, 3);                                      // box C
        // Spine (0x1803c6450): two %1000/999 lengths off r11+2 and r11+3.
        const float sp0 = (float)(drawHash((std::uint32_t)(reg11 + 2)) % 1000u) / 999.0f * 2.0f;
        const int len1 = (int)(sp0 + 0.5f);
        if (len1 <= 0) {
            reg11 = bodyCursor;  // funnel 0x1803c7570 leaves r11 = the cursor
        } else {
            const float sp1 = (float)(drawHash((std::uint32_t)(reg11 + 3)) % 1000u) / 999.0f * 2.0f;
            const int len2 = (int)(sp1 + 0.5f);
            if (len2 <= 0) {
                reg11 = bodyCursor + 4;  // 0x1803c771d: r11 = r13+4
            } else {
                const int xs = (int)(t0 + (xPlusHalfW - sp0 * 0.5f));
                const int ys = (int)(t1 + ((float)(y + d + 1) - sp1));
                for (int xx = xs; xx < xs + len1; ++xx) {
                    for (int yy = ys; yy < ys + len2; ++yy) {
                        // Spine z layers are [z+3 .. z+5] INCLUSIVE: the counter
                        // starts at S_78=z+2 (edi=z at 0x1803c4775 survives the
                        // box#1 call -- FUN_1804825a0 pushes/pops rdi -- and is
                        // stored as rdi+2 at 0x1803c47b6/0x1803c47c1), is
                        // pre-incremented before the first emit (0x1803c6455),
                        // and the boundary test (cmp r13d,r12d; jge at
                        // 0x1803c6450, limit r12d=[rsp+0x240]+5=z+5 built at
                        // 0x1803c63f0/0x1803c63f7) runs AFTER each emit -- so
                        // the limit value z+5 itself is emitted. Verified by
                        // the inline-hook tracer (gen_tracer.py, det=12345:
                        // emitter ra=0x1803c646e logged (7,13..14, z=12..14)).
                        for (int zz = z + 3; zz <= z + 5; ++zz) emit(xx, yy, zz, ctx);
                    }
                }
                reg11 = bodyCursor + 4;  // [rsp+0x60] = r11+4 (0x1803c63c6)
            }
        }
    }

    // ---- shared strand tail (0x1803c8364) --------------------------------
    // Single entry edge into the tail body: the six style-exit funnels land on
    // the gate test at 0x1803c82f1 carrying dl = S_88 low byte (loaded at
    // 0x1803c75c7 / 0x1803c7701; S_88 := 0 on the male dispatch path at
    // 0x1803c579b, := the h32 roll at 0x1803c57fc for female, := d+y+2 in the
    // tail-A setup at 0x1803c71b4), while style 3's non-divert exit FORCES
    // dl=1 (mov dl,1 at 0x1803c7772, edge 0x1803c7794). Every funnel pre-checks
    // w >= -1 (0x1803c75da / 0x1803c770f / 0x1803c7791); the gate re-checks w
    // only on the extra-complex edge (0x1803c82e5), tests dl (0x1803c82f1),
    // rewrites the zi-floor slot to -p9 (0x1803c82ff) and requires live
    // r9 >= -p9 (0x1803c8303). The anchor cell is (x+i, y+1, zv): [rsp+0xe0]
    // = y+1 written at 0x1803c485e, filled-gate read at 0x1803c843f..0x1803c8465.
    // Probe candidates in order: y (S_C8, 0x1803c47a6), y-1 (S_108, 0x1803c47da),
    // y-2 (S_110 = S_C8-2, 0x1803c4a6c), y-3 (S_80 = S_C8-3, 0x1803c8376) with
    // the y-4 fallback (S_B0 = S_C8-4, 0x1803c836c) chosen by the cmove at
    // 0x1803c8585 when y-3 is painted; reads at 0x1803c8490 / 0x1803c84da /
    // 0x1803c851c / 0x1803c855d. Cursor bump per probed cell at 0x1803c8588,
    // len = h%5 - (zi<2) - 2 at 0x1803c85c6..0x1803c85ce, emit rows
    // [ysel-len+1, ysel] at 0x1803c85de..0x1803c85e4.
    //
    // zi CEILING dynamics: the ceiling is the r9 register. Every store destroys
    // it to the emitted blue int (vcvttss2si r9d at 0x1803c8657), but the
    // restore block after each COMPLETED emit row-loop reloads r9d =
    // [rsp+0x258] = p8 (0x1803c83dc -> 0x1803c83f6), and the ceiling is only
    // sampled at the zi-increment block (cmp esi,r9d at 0x1803c8416). The
    // transient blue value is therefore never observed at a sample point: the
    // ceiling is the entry value until the first emitting cell, then p8 for the
    // rest of the tail. Entry r9 is p8 on every style exit via the reload
    // idioms (0x1803c780d / 0x1803c789a / 0x1803c7f35 / 0x1803c82ce).
    const bool strandBit = (styleId == 3) || (gateBit & 1u) != 0;
    if (w >= -1 && strandBit && (int)r9reg >= -p9) {
        int zlim = (int)r9reg;  // live r9 at tail entry (0x1803c8303 gate operand)
        for (int i = -1;; ++i) {
            const int xv = x + i;
            for (int zi = -p9;; ++zi) {
                const int zv = z + zi;
                const int yAnchor = y + 1;
                if (xv >= 0 && yAnchor >= 0 && zv >= 0 && xv < (int)g.width &&
                    yAnchor < (int)g.depth && zv < (int)g.height && !black(xv, yAnchor, zv)) {
                    // Downward probe: first of y, y-1, y-2, y-3 that is < 0 or
                    // black; y-4 when y-3 is painted (cmove at 0x1803c8585).
                    int ysel;
                    if (xv < 0 || zv < 0 || yAnchor < 0) ysel = yAnchor;
                    else if (y < 0 || black(xv, y, zv)) ysel = y;
                    else if (y - 1 < 0 || black(xv, y - 1, zv)) ysel = y - 1;
                    else if (y - 2 < 0 || black(xv, y - 2, zv)) ysel = y - 2;
                    else if (y - 3 < 0 || black(xv, y - 3, zv)) ysel = y - 3;
                    else ysel = y - 4;
                    const std::uint32_t h = drawHash((std::uint32_t)reg11);
                    reg11 += 1;
                    int len = (int)(h % 5u) - (zi < 2 ? 1 : 0) - 2;
                    if (len > 0) {
                        for (int yy = ysel - len + 1; yy <= ysel; ++yy) emit(xv, yy, zv, ctx);
                        zlim = p8;  // emit-row-loop done -> restore r9=p8 (0x1803c83f6)
                    }
                }
                if (zi == zlim) break;
            }
            if (i == w) break;
        }
    }
}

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
// Undead angry brows -- FUN_1803cc960, reached only from the undead head
// painter FUN_1803cdcb0 (races 10-11). VERIFIED against the 0.2.5 bytes
// (re/verify_brow_voxels.py; findings cwo-cgen-undead-brow-voxels-2026-12-04.md):
//   four voxels per brow, BOTH sides always, no per-side hash, no race/female
//   test inside the painter; colour = the head painter's colour pointer x 0.75
//   (0x1803d48a0 + 0x1803d48b8, both loads -> 0x1804fe5a0 = 0.75f).
//   A blend at (outer, y, z)      = trunc((c*0.15 + existing*0.85*2) * 0.5)
//   B solid at (centre, y, z)     = trunc(c * 0.5)
//   C solid at (inner, y, z)      = trunc(c * 0.5)
//   D solid at (outer, y, z - 1)  = trunc(c * 0.5)   [expression 2 only;
//        expression 3 takes a different block at 0x1803ccc64 that is NOT yet
//        decoded, so this port draws A/B/C for it but not D]
//   The brow path runs unless (requested & 0xFB) == 1, i.e. requested 1 or 5
//   draws the eyes twice instead (0x1803d475f cmp byte [rsp+0x94],1 / jne).
//   Call z = (requested != 3) + uVar24 + yoff, yoff = DAT_18052ed78[req-2] for
//   requested 2/3/4 (table {1,3,3}), else 2; uVar24 = 10-((hash(body)&1)+7)>>1.
//
// BINARY FRAME (its own undead volume): head box call (x=5, y=6, z=uVar24,
// w=8, d=9) [0x1803ce242..0x1803ce269]; brow calls (6 or 11, 0xf, call_z)
// [0x1803d4909 / 0x1803d4955] with mirrors 0 / 1 -> outer = centre +- 1.
//
// PORT FRAME (documented adaptation -- the port's head box is its own generic
// (2,2,2,12,11,10), NOT the binary's undead box, so absolute literals cannot
// be copied; the same box-RELATIVE invariants are used instead):
//   * brow row = the box's face edge. The binary's face edge is box_y + d
//     (its eyes sit there too, and its y axis runs back -> front); the port's
//     face is on the LOW-y side (face composited at y=0, "Front of head";
//     nostrils at y=1; eyes at the box's first rows), so the port's face edge
//     is box_y - 1 = 1. The two frames' y axes are flipped.
//   * brow z = box_z + 3 = 5 (binary: uVar24 + 3; the port's box base is a
//     fixed 2 and carries no uVar24, so the brow does not move with the body
//     seed here -- the binary varies the BOX position, not the offset).
//   * centres = box centre +- 3 (binary literals 6 and 11 are box_x+1 and
//     box_x+6 for its w=8 box, i.e. centre +- 3; the port's w=12 box keeps the
//     spacing and the symmetry). x axes agree in direction in both frames.
// BYTE SCALE: the binary stores HALF-scale bytes and the game unpacks x2; this
// port stores full-range bytes (creaturegen/painters/body_base.cpp:37-39), so
// every binary byte below is doubled at the store. The blend reads the port's
// full-range existing byte as its half-scale equivalent (existing * 0.5).
// The volume occupancy mask (cleared per paint) is handled by setVoxel, same
// semantics as the binary's clear at 0x1803ccadc.
// ============================================================================

namespace {

inline uint8_t browClampByte(float v) {
    if (v < 0.0f) v = 0.0f;
    if (v > 255.0f) v = 255.0f;
    return (uint8_t)v;
}

// Binary solid write: byte = trunc(colour * 0.5), rendered x2.
inline uint8_t browSolidByte(float channel) {
    return browClampByte(2.0f * (float)(int)(channel * 0.5f));
}

// Binary blend write against the cell's current byte.
inline uint8_t browBlendByte(float channel, uint8_t existing) {
    float half = (float)existing * 0.5f;                 // port full-range -> binary half-scale
    float b = (channel * 0.15f + half * 0.85f * 2.0f) * 0.5f;
    return browClampByte(2.0f * (float)(int)b);
}

void paintUndeadBrows025(VoxelGrid& grid, const Vec3f& skin, std::uint8_t requested, std::uint8_t drawn) {
    if ((requested & 0xFB) == 1) return;                  // requested 1 or 5: eyes twice, no brows
    const int browY = 1;                                  // box_y - 1 (port face edge; see header)
    const int yoffTable[3] = {1, 3, 3};                   // DAT_18052ed78, requested 2/3/4
    int yoff = (requested >= 2 && requested <= 4) ? yoffTable[requested - 2] : 2;
    int browZ = 2 + (requested != 3 ? 1 : 0) + yoff;      // box_z + (requested!=3) + yoff
    // FUN_1803cc960 raises EVERY voxel by one in z when the DRAWN expression is 1 or 4
    // (cmp esi,4 / je inc; cmp esi,1 / jne -- 0x1803cc99c..0x1803cc9a6). requested 1
    // already returned above, so this fires for drawn 4; found by the reconstructed
    // brow harness (race 10/11 body=12345678 variant=4 mismatching at (5,1,6)).
    if (drawn == 1 || drawn == 4) browZ += 1;
    const float c[3] = {skin.x * 0.75f, skin.y * 0.75f, skin.z * 0.75f};
    const bool angry = (drawn == 2);

    const int centres[2] = {5, 11};                       // box centre (8) +- 3
    for (int side = 0; side < 2; ++side) {
        const int centre = centres[side];
        const int outer = (side == 0) ? centre + 1 : centre - 1;  // mirror 0: x+1, mirror 1: x-1
        const int inner = (side == 0) ? centre - 1 : centre + 1;
        if (grid.inBounds(outer, browY, browZ)) {         // A: blend (bounds as in 0x1803cca43)
            RGB ex = grid.getVoxel(outer, browY, browZ);
            RGB blended{browBlendByte(c[0], ex.r), browBlendByte(c[1], ex.g),
                        browBlendByte(c[2], ex.b)};
            grid.setVoxel(outer, browY, browZ, blended);
        }
        const RGB solid{browSolidByte(c[0]), browSolidByte(c[1]), browSolidByte(c[2])};
        grid.setVoxel(centre, browY, browZ, solid);       // B
        grid.setVoxel(inner, browY, browZ, solid);        // C
        if (angry)                                        // D: expression 2 only
            grid.setVoxel(outer, browY, browZ - 1, solid);
    }
}

} // namespace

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
    // requested expression wins, and no other race uses this coin. The forced value
    // is the expression handed to the eyes/mouth painter AND to the brow voxels below.
    // variant is the requested expression (the closure's param_6).
    int expressionOverride = -1;
    if (undeadAngryBrows_025(race, body, variant))
        expressionOverride = 2; // ANGRY
    eyesPainter.paint(result.grid, race, body, detail, baseColor, expressionOverride);
    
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
    // lane(detail, 7) % 10 == 0; females always have hair.
    //
// Races 0-3 (elf/human) use the REAL 0.2.5 painter FUN_1803c4670 through
    // HairPainter::paint025. Verified against the live DLL (re\hair_oracle025.py):
    // 80/80 full-set byte-exact (20 detail seeds x both sexes x flat/real ctx;
    // zero missing, zero extra voxels). The closure arc is documented in
    // .opencode-findings\cwo-cgen-hair-painter-port-2026-12-05.md ss1-10
    // (curve-2 closure 396bc08, strand/spine closure acee8fb, extra-loop +
    // stripe loop ef52bef). Volume 18x24x20, elf/human box params
    // (out, ctx, 4, 6, 9, 10, 8, 3, 7). The painter seed is detail+7 (female) /
    // detail+8 (male); the style-body cursor is +6 more (+16 with the bun).
    // Races 4+ keep the 0.2.1-derived port path (FUN_180439ef0 approximation),
    // whose own colour/seed is UNVERIFIED for 0.2.5.
    if ((race < 6 || race >= 14) && hasHair_025(race, detail)) {  // Humanoids and orcs
        VoxelGrid hair;
        if (race < 4) {
            hair = VoxelGrid(18, 24, 20);  // non-clipping dims (the binary's own are unknown)
            const bool female = (race % 2) != 0;
            const std::uint32_t hairSeed = detail + (female ? 7u : 8u);
hairPainter.paint025(hair, hairCtx025(detail), 4, 6, 9, 10, 8, 3, 7,
                                 hairSeed, female);
        } else {
            SkinColor hairColor = getHairColor(body, detail);
            Vec3f hc{hairColor.r, hairColor.g, hairColor.b};
            hair = hairPainter.paint(body + 0xea, hc);
        }
        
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
    
    // 6b. Undead brow VOXELS (FUN_1803cc960 geometry, both sides always; the
    // formulas and gates are VERIFIED, the box-relative placement is a
    // documented adaptation of the binary's absolute literals -- see the block
    // header above). Drawn expression is 2 exactly when the neutral gate fired
    // or the caller requested angry; that is the only case that gets the extra
    // voxel one below the outer blend. ORDER FIX (2026-12-05, DLL oracle
    // re\brow_oracle025.py): FUN_1803cdcb0 never calls a snout painter (no
    // FUN_18043ad80 among its calls) and its final state keeps the brow bytes
    // on every centre/inner cell -- raw (66,65,68) at (5/6/11/12, 15, z) for
    // body=12345678 variant=4, i.e. exactly the x2 port solid (132,130,136) --
    // while head-box flesh ((88,86,91) = trunc(skin*0.5)) survives only UNDER
    // the blend cell, whose final (84,82,87) = the binary's own blend-over-
    // flesh result. The port used to draw the brows here at step 3b, so the
    // step-6 snout composite erased them on tall-brow seeds: race 10/11
    // body=12345678 variant=4 kept (174,171,179) = skin x brightnessVar(~0.983)
    // at (5,1,7) instead of the verified solid. The brows are now painted LAST,
    // after the snout, so they win their cells exactly like the binary's; the
    // port's snout has no counterpart inside this painter and may not cover a
    // verified brow voxel. Eyes-vs-brow order is unchanged (binary calls eyes
    // 0x1803d47ee before brows 0x1803d4917/0x1803d4963).
    if (race == 10 || race == 11) {
        int drawn = (expressionOverride >= 0) ? expressionOverride : (int)variant;
        paintUndeadBrows025(result.grid, baseColor, variant, (std::uint8_t)drawn);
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
