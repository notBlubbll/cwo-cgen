#pragma once
// Head and Face Painters for Cube World creature generation
// Reverse-engineered from cubeworld-avx2.dll functions:
//   FUN_18042ac30 - Head structure
//   FUN_1804309d0 - Face features  
//   FUN_1804327f0 - Eyes/mouth
//   FUN_180421c20 - Ears/horns
//   FUN_180439ef0 - Hair/mane
//   FUN_18043ad80 - Snout/beak

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace cwo {
namespace creature {

// ============================================================================
// Core Types
// ============================================================================

struct RGB {
    std::uint8_t r, g, b;
    bool isEmpty() const { return r == 0 && g == 0 && b == 0; }
};

struct Vec3f {
    float x, y, z;
};

// Voxel grid structure matching the game's internal format
// Header: 16 bytes (unused, width, depth, height as uint32)
// Data: width * depth * height RGB triples (X-major: x + width*(y + depth*z))
// Mask: 0x4000 bytes bitmap for active voxels
struct VoxelGrid {
    std::uint32_t unused;
    std::uint32_t width;
    std::uint32_t depth;
    std::uint32_t height;
    std::vector<RGB> cells;
    std::vector<std::uint64_t> mask;  // Bitmap: bit set = voxel occupied

    VoxelGrid() : unused(0), width(0), depth(0), height(0) {}
    VoxelGrid(uint32_t w, uint32_t d, uint32_t h);
    
    void resize(uint32_t w, uint32_t d, uint32_t h);
    void clear();
    
    // Coordinate access
    size_t index(int x, int y, int z) const {
        return x + width * (y + depth * z);
    }
    
    bool inBounds(int x, int y, int z) const {
        return x >= 0 && x < (int)width && 
               y >= 0 && y < (int)depth && 
               z >= 0 && z < (int)height;
    }
    
    void setVoxel(int x, int y, int z, RGB color);
    void clearVoxel(int x, int y, int z);
    RGB getVoxel(int x, int y, int z) const;
    bool isOccupied(int x, int y, int z) const;
};

// ============================================================================
// Hash Functions (matching game's RNG pattern)
// ============================================================================

// Primary hash function used throughout creature generation
// Game pattern: ((seed >> 16) ^ seed ^ 0x3d) * 9; ((h >> 4) ^ h) * 0x27d4eb2d; (h >> 15) ^ h
inline std::uint32_t drawHash(std::uint32_t seed) {
    auto h = ((seed >> 16) ^ seed ^ 0x3du) * 9u;
    h = ((h >> 4) ^ h) * 0x27d4eb2du;
    return (h >> 15) ^ h;
}

// Offset hash for multi-value generation from same seed
inline std::uint32_t lane(std::uint32_t seed, std::uint32_t offset) {
    return drawHash(seed + offset);
}

// Brightness variation hash (secondary pattern found in decompilation)
// Pattern: (hash >> 0xd ^ hash) * 0x4bf19f61; then % 999
inline float brightnessVar(std::uint32_t hash) {
    std::uint32_t h = ((hash >> 0xd) ^ hash) * 0x4bf19f61u;
    h = (h >> 0x10) ^ h;
    return 0.9f + (float)(h % 999) * 0.001f * 0.14285f + 0.08f;
}

// ============================================================================
// Color Generation
// ============================================================================

// Skin color based on race and body seed
// Extracted from FUN_18013a5a0 and head painter analysis
struct SkinColor {
    float r, g, b;
    
    SkinColor() : r(0), g(0), b(0) {}
    SkinColor(float red, float grn, float blu) : r(red), g(grn), b(blu) {}
    
    // Convert to byte RGB with 0-255 range
    RGB toRGB() const {
        return RGB{
            std::uint8_t(r > 255 ? 255 : (r < 0 ? 0 : r)),
            std::uint8_t(g > 255 ? 255 : (g < 0 ? 0 : g)),
            std::uint8_t(b > 255 ? 255 : (b < 0 ? 0 : b))
        };
    }
    
    // Apply brightness variation
    SkinColor withBrightness(float factor) const {
        return SkinColor(r * factor, g * factor, b * factor);
    }
};

// Get base skin color for race/body combination
SkinColor getSkinColor(unsigned race, std::uint32_t body);

// Get eye color (derived from detail seed)
SkinColor getEyeColor(std::uint32_t detail);

// Get hair color
SkinColor getHairColor(std::uint32_t body, std::uint32_t detail);

// ============================================================================
// Species Classification
// ============================================================================

enum class SpeciesFamily : unsigned {
    Humanoid = 0,    // Elf, Human, Dwarf (races 0-5)
    Goblinoid = 1,   // Goblin (races 6-7)
    Lizardfolk = 2,  // Lizardman (races 8-9)
    Undead = 3,      // Undead (races 10-11)
    Frogfolk = 4,    // Frogman (races 12-13)
    Orcish = 5,      // Orc (races 14-15)
};

inline SpeciesFamily getSpeciesFamily(unsigned race) {
    return static_cast<SpeciesFamily>(race / 2);
}

inline bool hasSnout(unsigned race) {
    return race >= 8 && race <= 15;  // Lizard, Undead, Frog, Orc
}

inline bool hasHorns(unsigned race) {
    return race >= 6 && race <= 7;   // Goblin
}

inline bool hasLongEars(unsigned race) {
    return race <= 1;  // Elf
}

inline bool hasBeard(unsigned race, std::uint32_t body) {
    if (race >= 4 && race <= 5) {  // Dwarf always has beard
        return true;
    }
    if (race % 2 == 0) return false;  // Female = no beard
    // Male humans: 50% chance
    return race >= 2 && race <= 3 && (drawHash(body) & 1);
}

// ============================================================================
// Paint Context (tracks current drawing state)
// ============================================================================

struct PaintContext {
    SkinColor startColor;
    SkinColor endColor;
    int startProgress;    // For gradient interpolation
    int endProgress;
    int hasNoise;         // 1 = apply brightness variation
    
    PaintContext() : startProgress(0), endProgress(0), hasNoise(0) {}
    
    void setColor(const SkinColor& c) {
        startColor = c;
        endColor = c;
        startProgress = 0;
        endProgress = 0;
    }
    
    void setGradient(const SkinColor& start, const SkinColor& end, int s, int e) {
        startColor = start;
        endColor = end;
        startProgress = s;
        endProgress = e;
    }
    
    SkinColor colorAt(int progress, std::uint32_t noiseSeed) const;
};

// ============================================================================
// Head Structure Painter (FUN_18042ac30)
// Main head shape generation from species + seed
// ============================================================================

class HeadStructurePainter {
public:
    // Paint the basic head structure
    // Returns grid sized appropriately for species
    VoxelGrid paint(unsigned race, std::uint32_t seed, const Vec3f& baseColor);
    
private:
    void paintBox(VoxelGrid& grid, PaintContext& ctx,
                  int x, int y, int z,
                  int sizeX, int sizeY, int sizeZ);
    
    void paintBeveledBox(VoxelGrid& grid, PaintContext& ctx,
                         int x, int y, int z,
                         int sizeX, int sizeY, int sizeZ);
    
    void carveCorners(VoxelGrid& grid, int x, int y, int z,
                      int sizeX, int sizeY, int sizeZ);
};

// ============================================================================
// Face Features Painter (FUN_1804309d0)
// Face structure including cheeks, chin, etc.
// ============================================================================

class FaceFeaturesPainter {
public:
    // param_4 in original: 0 = standard, 1 = with noise
    VoxelGrid paint(std::uint32_t seed, const Vec3f& color, bool withNoise);
    
private:
    void paintFaceRegion(VoxelGrid& grid, PaintContext& ctx,
                         int progress, bool isTransition);
};

// ============================================================================
// Eyes/Mouth Painter (FUN_1804327f0)
// Eye placement, color, and expression
// ============================================================================

class EyesMouthPainter {
public:
    struct EyeConfig {
        int xOffset;        // Horizontal offset from center
        int yOffset;        // Depth offset
        int zOffset;        // Vertical offset
        int size;           // Eye size (1-3)
        SkinColor color;    // Eye color
        int expression;     // 0=neutral, 1=happy, etc.
    };
    
    // Paint eyes and mouth onto grid
    void paint(VoxelGrid& grid, std::uint32_t seed, const Vec3f& skinColor);
    
    // Calculate eye configuration from seed
    EyeConfig calculateEyeConfig(std::uint32_t seed, bool isLeft);
    
private:
    void paintEye(VoxelGrid& grid, const EyeConfig& cfg, bool isLeft);
    void paintMouth(VoxelGrid& grid, std::uint32_t seed, int expression);
    void paintPupil(VoxelGrid& grid, int x, int y, int z);
};

// ============================================================================
// Ears/Horns Painter (FUN_180421c20)
// Appendages with left/right mirroring
// ============================================================================

class EarsHornsPainter {
public:
    // isLeft: true for left ear/horn, false for right (mirrored)
    VoxelGrid paint(const Vec3f& color, bool isLeft);
    
    // Specialized painters for different species
    void paintElfEar(VoxelGrid& grid, const SkinColor& color, bool isLeft);
    void paintHumanEar(VoxelGrid& grid, const SkinColor& color, bool isLeft);
    void paintGoblinHorn(VoxelGrid& grid, const SkinColor& color, bool isLeft);
    void paintOrcEar(VoxelGrid& grid, const SkinColor& color, bool isLeft);
};

// ============================================================================
// Hair/Mane Painter (FUN_180439ef0)
// Hair style generation
// ============================================================================

class HairPainter {
public:
    struct HairStyle {
        int length;      // Hair length (0-3)
        int style;       // Style variant
        int volume;      // Hair volume/thickness
        bool hasBangs;
    };
    
    VoxelGrid paint(std::uint32_t seed, const Vec3f& color);
    
    HairStyle calculateStyle(std::uint32_t seed);
    
private:
    void paintHairStrand(VoxelGrid& grid, int x, int y, int z,
                         const SkinColor& color, int length);
    void growHair(VoxelGrid& grid, const SkinColor& baseColor, 
                  int startZ, int length);
};

// ============================================================================
// Snout/Beak Painter (FUN_18043ad80)
// Facial protrusions for non-humanoid species
// ============================================================================

class SnoutPainter {
public:
    struct SnoutConfig {
        int length;      // Protrusion length
        int width;       // Snout width
        int height;      // Snout height
        bool hasNostrils;
    };
    
    VoxelGrid paint(std::uint32_t seed, const Vec3f& color);
    
    SnoutConfig calculateConfig(std::uint32_t seed);
    
private:
    void paintSnoutBody(VoxelGrid& grid, const SkinColor& color, 
                        const SnoutConfig& cfg);
    void paintNostrils(VoxelGrid& grid, const SkinColor& color);
};

// ============================================================================
// Combined Head Painter
// Orchestrates all head components
// ============================================================================

class HeadPainter {
public:
    struct HeadResult {
        VoxelGrid grid;
        int eyeOffsetX;   // Eye attachment point
        int eyeOffsetY;
        int eyeOffsetZ;
    };
    
    // Main entry point - paints complete head
    HeadResult paint(unsigned race, std::uint32_t body, std::uint32_t detail,
                     std::uint8_t variant = 0);
    
private:
    HeadStructurePainter structurePainter;
    FaceFeaturesPainter facePainter;
    EyesMouthPainter eyesPainter;
    EarsHornsPainter earsPainter;
    HairPainter hairPainter;
    SnoutPainter snoutPainter;
    
    void compositeGrid(VoxelGrid& dest, const VoxelGrid& src, 
                       int offsetX, int offsetY, int offsetZ);
};

} // namespace creature
} // namespace cwo
