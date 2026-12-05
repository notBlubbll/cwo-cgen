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
    // Re-base into a taller grid of the same footprint, keeping existing voxels (z preserved).
    // Used to make room above the skull for the hair cap.
    void growHeight(uint32_t newHeight);
    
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

// Baldness gate -- VERIFIED against the real 0.2.5 binary (2026-12-03).
//
// Elf/human head painter FUN_1803c86b0 (RVA 0x3C86B0; invoked by closures RVA 0x146220,
// reached for races 0-3). Raw disassembly 0x1803ca7ca..0x1803ca813:
//     test bpl,bpl            ; female flag (param_6) -> hair always, seed detail+7
//     je   <roll>
//     ...hash of [rsp+0xdc] = detail_seed + 7 ...
//     imul eax,ecx,0xcccccccd ; ror eax,1   (== hash / 10, the compiler's %10 idiom)
//     cmp  eax,0x1999999a ; jb ...          ; taken <=> hash % 10 != 0
// The hair call (0x1803ca8d8 -> FUN_1803c4670) is reached on the "%10 != 0" path and skipped
// on the "%10 == 0" path. That sense was settled by the ORACLE (real DLL via RVA 0x145690),
// not by reading the interleaved code: over 400 detail seeds the set of bald elf/human MALE
// heads is EXACTLY { d : lane(d, 7) % 10 == 0 } (42/400 = 10.5%), and females are never
// bald. This agrees with Wollay's published `if (female || fastRand(seed++) % 10) hair()`.
//
// The roll uses the DETAIL seed with salt 7 -- not the body seed, and not salt 0xEA. (The
// body-seed / 0xEA hair salt used elsewhere in this file came from the 0.2.1 lambda docs.)
//
// Dwarf (races 4-5, painter FUN_180400400): VERIFIED 2026-12-04.
// Raw disassembly of the gate (0x1804026c5..0x180402901). Let d = detail seed:
//     (hash(d+9) & 3) == 0                 -> HAIR   painter FUN_1803c4670, hair seed d+10   [branch A]
//     else (hash(d+10) & 1) == 0            -> HAIR   painter FUN_1803c4670, hair seed d+11   [branch B]
//     else (the bit is 1)                  -> OTHER  painter FUN_1803d91a0, seed d+12         [branch C]
// Only ONE of these three outcomes is bald, and it is branch B -- the branch that calls the hair
// painter yet ends up with no hair. This was settled against the oracle (real DLL, race 4, 400
// detail seeds, body seed fixed) WITHOUT relying on a colour classifier:
//   * every one of branch B's 150 seeds has a flat, fixed 26-voxel skin cap as its top slab (0
//     exceptions) -- a bald head;
//   * branch A (99 seeds) carries a full cap of 44 voxels in a seed-dependent colour -- hair;
//   * branch C (151 seeds) carries a small tuft of 1..30 voxels in a seed-dependent colour --
//     the "goblin haircut" Wollay mentions, NOT bald. (FUN_1803d91a0 is that hair painter.)
// So a dwarf male is bald iff  (hash(d+9) & 3) != 0  AND  (hash(d+10) & 1) == 0   -> 150/400 = 37.5%.
// An earlier pass reported "188/400 (47%) bald, predicate unverified" -- that figure came from a
// classifier which labelled any head whose top slab was skin-coloured as bald; 38 branch-C heads
// end in a skin-coloured cap ABOVE the tuft and were miscounted. Females (race 5) bypass the
// gate and are never bald (0/400).
// NOTE: this port only gates WHETHER hair is drawn. Its own hair shape/colour is still the port's
// (seeded from body + 0xEA) and does not reproduce the game's three dwarf hairstyles.
inline bool hasHair_025(unsigned race, std::uint32_t detail) {
    const bool female = (race % 2) == 1;      // even id = male, odd id = female (0.2.5 oracle)
    if (race <= 3) {                          // elf (0,1) / human (2,3): VERIFIED rule
        return female || (lane(detail, 7) % 10) != 0;
    }
    if (race <= 5) {                          // dwarf (4,5): VERIFIED rule (see above)
        // bald exactly on branch B: the (d+9)&3 test fails, then the (d+10)&1 coin lands on 0.
        return female || ((lane(detail, 9) & 3) == 0) || ((lane(detail, 10) & 1) != 0);
    }
    return true;
}

// Undead angry-eyebrow gate -- VERIFIED against the real 0.2.5 binary (2026-12-04).
//
// Undead head painter FUN_1803cdcb0 (RVA 0x3CDCB0), gate at 0x1803d484d..0x1803d488f.
// The hashed slot is [rsp+0x138], written at 0x1803cde8b from `lea ebp,[rdx+4]`
// (0x1803cde57). The closure FUN_180147740 passes the body seed as that argument.
// Raw gate:
//     default ebx = 2 (ANGRY)
//     cmove ebx, requested    ; if (hash & 1) == 0, keep the requested expression
//     cmovne ebx, requested   ; if requested != NEUTRAL, always keep it
// so in NEUTRAL the brows are ANGRY iff appearance_hash(body_seed + 4) & 1 == 1.
// (An earlier note inverted this cmove and wrote "& 1 == 0". The decompile and the
// oracle agree on == 1, which is also Wollay's `if (fastRand(seed++) % 2)`.)
//
// Oracle (real DLL via RVA 0x145690), not the disassembly alone. The eyebrow painter
// FUN_1803cc960 adds exactly one voxel per brow when expression == 2, at
// (x+1, z=15, y-1) for the mirror-0 call (x=6) and (x-1, z=15, y-1) for mirror 1
// (x=11). Call y for a neutral request is uVar24+3, with
// uVar24 = 10 - ((hash(body) & 1) + 7) / 2; an angry request places its own extra
// voxel one lower (table DAT_18052ed78[0] == 1). Comparing those two slots:
//   race 10, 220 body seeds, detail fixed: the set where the neutral head already
//     has that voxel is EXACTLY { b : lane(b, 4) & 1 == 1 } (119/220, sd 0).
//     A second sample (200 seeds, other detail) was also sd 0. Stepping the body
//     seed flipped the result 34/80 times, exactly as often as the predicate;
//     stepping the detail seed flipped it 0/80 times.
//   race 11: the same predicate, sd 0 on every seed whose brow row was still visible
//     (171/220, 171/220 on a second detail, 156/200 on a second sample). The other
//     seeds have that slot overwritten by the female hair painter (FUN_1803c4670,
//     which females always call); those are unobservable, not a different gate.
//     Zero false positives on the visible set.
// Non-neutral requested expressions skip the coin (the cmovne). Other races do not
// use this painter. The value this returns is the EXPRESSION value only; the brow
// voxel geometry itself is drawn by paintUndeadBrows025 in head.cpp (both sides,
// four voxels each, whenever the brow path runs -- see the block header there for
// the verified formulas and the box-relative placement).
inline bool undeadAngryBrows_025(unsigned race, std::uint32_t body, std::uint8_t expression) {
    return (race == 10 || race == 11) && expression == 0 && (lane(body, 4) & 1) == 1;
}

// Brightness variation hash (per-voxel noise factor).
// VERIFIED against the real 0.2.5 binary: colour primitive FUN_180483da0 (RVA 0x483da0):
//     h = (hash >> 0xd ^ hash) * 0x4bf19f61;  h = h >> 0x10 ^ h;
//     noise = DAT_180502304 + (h % 999) * DAT_1804fb6e0 * DAT_1804fe518
//           = 0.95      + (h % 999) * 0.001     * 0.1          -> [0.95, 1.049]
// (constants read from the real file: VA 0x180502304=0.95, 0x1804fb6e0=0.001, 0x1804fe518=0.1).
// The previous "0.9 + n*0.001*0.14285 + 0.08" formula came from the 0.2.1-era docs and does
// not match 0.2.5. NOTE: the binary feeds this hash COORDINATES (z*0x26254a26 + y*0x27d4eb2f
// + x*0x165667b1); the call sites here still pass a running seed instead -- UNVERIFIED plumbing.
inline float brightnessVar(std::uint32_t hash) {
    std::uint32_t h = ((hash >> 0xd) ^ hash) * 0x4bf19f61u;
    h = (h >> 0x10) ^ h;
    return 0.95f + (float)(h % 999) * 0.001f * 0.1f;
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

// Base skin colour. Dwarf (FUN_1801471e0) shares the elf/human row; undead
// (FUN_180147740) is hash%30+220 on salts 0/1/2. Both verified 2026-12-04.
SkinColor getSkinColor(unsigned race, std::uint32_t body);

// Eye colour. Two rows are VERIFIED against the 0.2.5 bytes (findings
// cwo-cgen-feature-colours-2026-12-04.md; re/verify_feature_colours.py):
//   elf/human head painter FUN_1803c86b0 rolls the BODY seed --
//     {hash(body)%240+10, hash(body+1)%240+10, hash(body+2)%240+10}, built at
//     0x1803c8728..0x1803c876c (rdx = arg2 = body, from the closure call at
//     0x1801463cb) and handed to the eye painter FUN_1803cb370 as colour A
//     (lea rsi, [rsp+0x120] at 0x1803ca903; calls at 0x1803ca92c / 0x1803ca96f).
//   dwarf head painter FUN_180400400 rolls the DETAIL seed -- r14d = arg3 =
//     detail (mov r14d, r8d at 0x180400470; closure arg3 = ctx+0x14), the same
//     %240+10 idiom at 0x180400562..0x1804005a4, colour A at &rsp+0x280 passed
//     to FUN_1803cb370 at 0x1804033a1 / 0x1804033c9 (x=6/11, y=14).
// Other races keep the port's own (unverified for 0.2.5) formula; their
// painters' %240+10 sites exist in the corpus but were not re-disassembled.
SkinColor getEyeColor(unsigned race, std::uint32_t body, std::uint32_t detail);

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
    
// Paint eyes and mouth onto grid.
    // expressionOverride >= 0 replaces the generic expression bit. The undead
    // neutral angry-brow gate (undeadAngryBrows_025) passes 2 (ANGRY) here.
    // race/body are needed only for the verified 0.2.5 eye colour rows
    // (getEyeColor): elf/human roll the BODY seed, dwarves the DETAIL seed.
    void paint(VoxelGrid& grid, unsigned race, std::uint32_t body, std::uint32_t detail,
               const Vec3f& skinColor, int expressionOverride = -1);
    
    // Calculate eye configuration from seed
    EyeConfig calculateEyeConfig(unsigned race, std::uint32_t body, std::uint32_t detail,
                                 bool isLeft);
    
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

// Gradient context of the REAL 0.2.5 hair painter FUN_1803c4670 (verified
// byte-level 2026-12-04; see .opencode-findings/cwo-cgen-hair-painter-port-2026-12-04.md).
// Layout matches the binary's 36-byte struct exactly:
//   {int zLo; float A.r,A.g,A.b; int zHi; float B.r,B.g,B.b; int noiseFlag;}
struct HairCtx025 {
    int zLo;
    float a[3];
    int zHi;
    float b[3];
    int noise;
};

// Gradient context of the elf/human hair painter FUN_1803c4670 as built by the
// head painter FUN_1803c86b0 at 0x1803ca81e (the A/B colour rolls and
// t = (hash(D+6)%1000)/999 are byte-verified; elf/human noise is OFF).
HairCtx025 hairCtx025(std::uint32_t detail);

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

// Port of the real 0.2.5 elf/human hair painter FUN_1803c4670
    // (SHA256 574fe21b..., RVA 0x3C4670). VERIFIED AGAINST THE LIVE DLL
    // (re\hair_oracle025.py): 80 oracle runs (20 detail seeds x both sexes x
    // flat/real ctx) -> 44 cases byte-exact; every other case differs ONLY by
    // MISSING voxels (zero wrong values, zero extra voxels). The known gaps
    // are documented in the findings file: the extra loop at 0x1803c7bbf
    // (never ported) plus a few prefix/style rows not yet closed. So: wherever
    // this port paints, it paints what the game paints.
// (FUN_1803c86b0 @ 0x1803ca8d8) passes (out, ctx, x=4, y=6, z=9, w=10,
    // d=8, p8=3, p9=7, seed, female) with seed = detail+7 (female) or
    // detail+8 (male). Writes at the binary's absolute coordinates into a
    // VoxelGrid whose index() already matches the binary's volume layout;
    // the caller must allocate non-clipping dimensions (the binary's own
    // volume dims are unknown -- HeadPainter::paint uses 18x24x20).
    // Every write stores the game's unpacked full-range byte
    // 2*(int)(0.5f*channel) (the binary stores half-scale; see body_base.cpp).
    // hitExtraLoop (optional) is set when the male style-3 gate at 0x1803c7778
    // diverts into the extra loop at 0x1803c7bbf, which is deliberately NOT
    // ported (per-voxel y/z formula never reduced); the strand tail that would
    // follow it is then skipped too.
    void paint025(VoxelGrid& grid, const HairCtx025& ctx, int x, int y, int z,
                  int w, int d, int p8, int p9, std::uint32_t seed, bool female,
                  bool* hitExtraLoop = nullptr);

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
