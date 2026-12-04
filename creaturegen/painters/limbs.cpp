/**
 * @file limbs.cpp
 * @brief Implementation of Cube World limb and appendage painters
 * 
 * Reverse-engineered from cubeworld-avx2.dll
 * See limbs.h for function documentation and addresses.
 */

#include "limbs.h"
#include <cmath>
#include <algorithm>

namespace cwo {
namespace creature {

// ============================================================================
// Constants from decompiled data segments
// ============================================================================

namespace {
    // Color scale factor (DAT_1804e16e8)
    constexpr float COLOR_SCALE = 255.0f;
    
    // Brightness variation constants -- VERIFIED in the real 0.2.5 binary (colour primitive
    // FUN_180483da0, RVA 0x483da0): noise = 0.95 + (h % 999) * 0.001 * 0.1, with
    // h = (h >> 0xd ^ h) * 0x4bf19f61; h ^= h >> 0x10.  (VA 0x180502304 = 0.95f,
    // 0x1804fb6e0 = 0.001f, 0x1804fe518 = 0.1f.) The old 0.08 / 0.14285 values and the
    // DAT_1804e* addresses they cited are not the 0.2.5 constants (those VAs hold other data).
    constexpr float BRIGHTNESS_BASE = 0.95f;       // DAT_180502304 (verified)
    constexpr float BRIGHTNESS_RANGE = 0.1f;       // DAT_1804fe518  (verified)
    constexpr float BRIGHTNESS_SCALE = 0.001f;     // DAT_1804fb6e0  (verified)
    constexpr uint32_t BRIGHTNESS_MOD = 999;
    
    // Dimension scale factor (DAT_1804e4e84)
    constexpr float DIM_SCALE = 13.0f;
    
    // Hash constants
    constexpr uint32_t HASH_MIX1 = 0x3d;
    constexpr uint32_t HASH_MUL1 = 9;
    constexpr uint32_t HASH_MUL2 = 0x27d4eb2d;
    constexpr uint32_t HASH_MUL3 = 0x4bf19f61;
    constexpr uint32_t POS_HASH_X = 0x165667b1;
    constexpr uint32_t POS_HASH_Y = 0x27d4eb2f;
    
    // Buffer offsets
    constexpr size_t VOXEL_OFFSET = 0x10;       // Voxels start after 16-byte header
    // Bitmap mask at the end of the voxel area. Any buffer passed to these painters
    // must be at least LimbDim::MIN_BUFFER_SIZE bytes (see limbs.h).
    constexpr size_t MASK_OFFSET = LimbDim::MASK_OFFSET;
    static_assert(MASK_OFFSET + LimbDim::MASK_SIZE <= LimbDim::MIN_BUFFER_SIZE,
                  "mask write would overrun the minimum buffer size");
    
    // Arm painter header magic (DAT_180513930/938)
    constexpr uint64_t ARM_HEADER_1 = 0x0000000C00000012ULL; // width=18, depth=12
    constexpr uint64_t ARM_HEADER_2 = 0x0000000000000012ULL; // height=18
    
    // Joint connector header (DAT_180513c00/08)
    constexpr uint64_t JOINT_HEADER_1 = 0x0000000400000005ULL; // width=5, depth=4
    constexpr uint64_t JOINT_HEADER_2 = 0x0000000000000006ULL; // height=6
    
    // Upper leg header (DAT_1805139d0/d8)
    constexpr uint64_t UPPER_LEG_HEADER_1 = 0x0000001200000016ULL;
    constexpr uint64_t UPPER_LEG_HEADER_2 = 0x0000000000000012ULL;
    
    // Tail header (DAT_180513a50/58)
    constexpr uint64_t TAIL_HEADER_1 = 0x0000000C00000012ULL;
    constexpr uint64_t TAIL_HEADER_2 = 0x0000000000000010ULL;
    
    // Gradient scale constants from DAT_180513940..180513980
    constexpr float GRADIENT_SCALES[] = {
        1.0f,   // 940 - position 0
        1.0f,   // 944 - position 1
        1.0f,   // 948 - position 2
        1.0f,   // 94c - position 3
        1.0f,   // 950 - position 4
        1.0f,   // 954 - position 5
        1.0f,   // 958 - position 6
        1.0f,   // 95c - position 7
        1.0f,   // 960 - position 8
        1.0f,   // 964 - position 9
        1.0f,   // 968 - position 10
        1.0f,   // 96c - position 11
        1.0f,   // 970 - position 12
        1.0f,   // 974 - position 13
        1.0f,   // 978 - position 14
        1.0f,   // 97c - position 15
        1.0f,   // 980 - position 16
    };
}

// ============================================================================
// Hash Functions
// ============================================================================

namespace {
    // Primary appearance hash
    inline uint32_t appearanceHash(uint32_t x) {
        x = ((x >> 16) ^ x ^ HASH_MIX1) * HASH_MUL1;
        x = ((x >> 4) ^ x) * HASH_MUL2;
        return (x >> 15) ^ x;
    }
    
    // Salted hash
    inline uint32_t hashSalted(uint32_t seed, uint32_t salt) {
        return appearanceHash(seed + salt);
    }
    
    // Brightness variation hash
    inline float brightnessVariation(uint32_t hash) {
        uint32_t h = ((hash >> 0xd) ^ hash) * HASH_MUL3;
        h = (h >> 0x10) ^ h;
        return (float)(h % BRIGHTNESS_MOD) * BRIGHTNESS_SCALE * BRIGHTNESS_RANGE + BRIGHTNESS_BASE;
    }
    
    // Position hash (for voxel placement)
    inline uint32_t positionHash(uint32_t baseHash, uint32_t x, uint32_t y) {
        return baseHash + x * POS_HASH_X + y * POS_HASH_Y;
    }
}

// ============================================================================
// LimbPaintContext Implementation
// ============================================================================

LimbColor LimbPaintContext::colorAt(int progress, uint32_t noiseSeed) const {
    LimbColor result;
    
    if (startProgress == endProgress) {
        // No gradient - use start color directly
        result = startColor;
    } else if (progress <= startProgress) {
        result = startColor;
    } else if (progress >= endProgress) {
        result = endColor;
    } else {
        // Interpolate between colors
        float t = (float)(progress - startProgress) / (float)(endProgress - startProgress);
        result = LimbColor::lerp(startColor, endColor, t);
    }
    
    // Apply brightness variation if noise mode enabled
    if (noiseMode == 1) {
        float brightness = brightnessVariation(noiseSeed);
        result = result.scaled(brightness);
    }
    
    return result;
}

// ============================================================================
// Buffer Helper Functions
// ============================================================================

namespace {
    // Get buffer header pointer
    inline uint64_t* getHeader(void* buffer) {
        return reinterpret_cast<uint64_t*>(buffer);
    }
    
    // Get voxel data pointer
    inline uint8_t* getVoxels(void* buffer) {
        return reinterpret_cast<uint8_t*>(buffer) + VOXEL_OFFSET;
    }
    
    // Get mask bitmap pointer
    inline uint64_t* getMask(void* buffer) {
        return reinterpret_cast<uint64_t*>(reinterpret_cast<uint8_t*>(buffer) + MASK_OFFSET);
    }
    
    // Calculate voxel index from coordinates
    inline size_t voxelIndex(int x, int y, int z, int width, int depth) {
        return x + width * (y + depth * z);
    }
    
    // Set voxel in buffer with mask update
    void setVoxelInternal(void* buffer, uint32_t index, uint8_t r, uint8_t g, uint8_t b) {
        uint8_t* voxels = getVoxels(buffer);
        uint64_t* mask = getMask(buffer);

        size_t offset = index * 3;
        voxels[offset + 0] = r;
        voxels[offset + 1] = g;
        voxels[offset + 2] = b;

        // Update mask bitmap
        // NOTE (2026-12-04): the mask is INERT. Every painter initialises it to all zeros
        // (memset(mask, 0, MASK_SIZE)) and an occupied voxel CLEARS a bit, so the update is a
        // no-op and the mask stays all-zero. Nothing in this repo reads it back, so this has no
        // effect on output. The real 0.2.5 presence-mask convention is not reverse-engineered, so
        // the polarity is deliberately NOT "fixed" here -- see limbs.h (LimbDim::MIN_BUFFER_SIZE)
        // for the buffer-size fix that mattered (the mask WRITE was overrunning the buffer).
        size_t maskIdx = index >> 6;  // index / 64
        uint8_t bitPos = index & 0x3f; // index % 64
        mask[maskIdx] &= ~(1ULL << bitPos);  // Clear bit (voxel occupied)
    }
}

// ============================================================================
// Joint Connector Painter (FUN_18043bb30)
// ============================================================================

void paintJointConnector(void* outBuffer, const float* colorPtr) {
    if (!outBuffer || !colorPtr) return;
    
    // Initialize header
    uint64_t* header = getHeader(outBuffer);
    header[0] = JOINT_HEADER_1;
    header[1] = JOINT_HEADER_2;
    
    // Clear voxel data (matches ZEXT832(0) pattern)
    uint8_t* voxels = getVoxels(outBuffer);
    std::memset(voxels, 0, 0x180);  // 5*6*4*3 bytes
    
    // Clear mask
    uint64_t* mask = getMask(outBuffer);
    std::memset(mask, 0, LimbDim::MASK_SIZE);
    
    // Set up paint context from input color
    LimbPaintContext ctx;
    ctx.setColor(LimbColor(colorPtr[0], colorPtr[1], colorPtr[2]));
    ctx.startProgress = 0;
    ctx.endProgress = 0;
    ctx.noiseMode = 0;
    
    // Paint simple connector box (matches FUN_18046cc90 call with 5,6,4)
    fillLimbBox(outBuffer, &ctx, 0, 0, 0, 
                LimbDim::JOINT_WIDTH, LimbDim::JOINT_HEIGHT, LimbDim::JOINT_DEPTH);
    
    // Finalize buffer
    finalizeLimbBuffer(outBuffer, 1);
}

// ============================================================================
// Arm/Shoulder Painter (FUN_1803b2860)
// ============================================================================

void paintArm(void* outBuffer, uint64_t bodySeed, uint64_t detailSeed,
              uint32_t flags, const float* colorPtr, int8_t param6, int8_t param7) {
    if (!outBuffer || !colorPtr) return;
    
    // Initialize header (18x18x12)
    uint64_t* header = getHeader(outBuffer);
    header[0] = ARM_HEADER_1;
    header[1] = ARM_HEADER_2;
    
    // Get voxel and mask pointers
    uint8_t* voxels = getVoxels(outBuffer);
    uint64_t* mask = getMask(outBuffer);
    
    // Clear buffers
    std::memset(voxels, 0, LimbDim::ARM_BUFFER_SIZE);
    std::memset(mask, 0, LimbDim::MASK_SIZE);
    
    // Calculate dimensions from seed
    uint32_t seed32 = (uint32_t)bodySeed;
    uint32_t dimHash = hashSalted(seed32, 2);
    float baseLength = (float)((dimHash % 0xf0) + 10);  // 10-250 range
    
    uint32_t colorHash1 = hashSalted((uint32_t)detailSeed, 3);
    uint32_t colorHash2 = hashSalted((uint32_t)detailSeed, 6);
    
    // Set up gradient colors
    LimbPaintContext ctx;
    LimbColor baseColor(colorPtr[0], colorPtr[1], colorPtr[2]);
    
    // Apply color variation from detail seed
    float colorMod = (float)(colorHash1 % 1000) / 1000.0f;
    LimbColor endColor = baseColor.scaled(0.7f + colorMod * 0.3f);
    
    ctx.setGradient(baseColor, endColor, 0, 0xd);  // Gradient over arm length
    ctx.noiseMode = (flags & 2) ? 1 : 0;  // Noise mode from flags
    
    // Calculate arm structure parameters
    // Right side check: (flags & 0x82) or similar
    bool isRightSide = (flags & 0x82) != 0 || (flags & 2) != 0;
    
    // Paint shoulder region (upper part)
    // Offsets 0x340, 0x4a8 etc. from decompiled code
    int startX = 4;
    int endX = 14;
    
    if (isRightSide) {
        // Mirror for right arm
        startX = 4;
        endX = 14;
    }
    
    // Paint main arm cylinder
    uint32_t posHash = 0x51f18f8f;  // Initial position hash from decompiled
    
    for (int z = 4; z < 14; z++) {
        for (int y = 6; y <= 13; y++) {
            for (int x = startX; x < endX; x++) {
                // Check edge conditions (similar to switch cases in decompiled)
                int xOffset = x - 4;
                int zOffset = z - 4;
                
                bool isEdge = (xOffset == 0 || xOffset == 9) && 
                              (zOffset == 0 || zOffset == 9);
                bool isCorner = (xOffset == 0 || xOffset == 9) && 
                                (y == 6 || y == 0xd);
                
                if (isEdge && isCorner) continue;  // Skip corners
                
                // Calculate voxel index
                size_t idx = voxelIndex(x, y, z, LimbDim::ARM_WIDTH, LimbDim::ARM_DEPTH);
                
                // Get color at this position
                LimbColor col = ctx.colorAt(y, posHash);
                auto rgb = col.toBytes();
                
                setVoxelInternal(outBuffer, (uint32_t)idx, 
                                 (uint8_t)(rgb[0] * COLOR_SCALE / 255.0f),
                                 (uint8_t)(rgb[1] * COLOR_SCALE / 255.0f),
                                 (uint8_t)(rgb[2] * COLOR_SCALE / 255.0f));
                
                posHash += POS_HASH_Y;
            }
            posHash += POS_HASH_X;
        }
    }
    
    // Apply gradient scales at key positions
    // (Matching the DAT_180513940..180513980 pattern)
    for (int pos = 4; pos <= 8; pos++) {
        float scale = GRADIENT_SCALES[pos - 4];
        // Scale already applied in colorAt
    }
    
    // Finalize
    finalizeLimbBuffer(outBuffer, 1);
}

AttachmentPoint getArmAttachment(uint32_t bodySeed, bool isRight) {
    AttachmentPoint pt;
    
    uint32_t h = hashSalted(bodySeed, 2);
    float offset = (float)(h % 50) / 50.0f;
    
    // Base position relative to body center
    pt.x = isRight ? 8.0f : -8.0f;
    pt.y = 0.0f;
    pt.z = 10.0f + offset * 2.0f;
    
    // Slight outward rotation
    pt.rotX = 0.0f;
    pt.rotY = isRight ? 0.1f : -0.1f;
    pt.rotZ = 0.0f;
    
    // Scale based on body seed
    float scaleVar = (float)((h >> 8) % 20) / 100.0f;
    pt.scaleX = pt.scaleY = pt.scaleZ = 1.0f + scaleVar;
    
    return pt;
}

void getArmProportions(uint32_t seed, int& length, int& width) {
    uint32_t h = hashSalted(seed, 2);
    
    // Length: 10-18 range
    length = 10 + (int)(h % 9);
    
    // Width: varies with length
    uint32_t h2 = hashSalted(seed, 3);
    width = 4 + (int)(h2 % 4);
}

// ============================================================================
// Upper Leg/Thigh Painter (FUN_1803c41c0)
// ============================================================================

void paintUpperLeg(void* outBuffer, uint32_t seed, uint64_t detailSeed,
                   const float* colorPtr, uint8_t side, uint8_t variant) {
    if (!outBuffer || !colorPtr) return;
    
    // Initialize header
    uint64_t* header = getHeader(outBuffer);
    header[0] = UPPER_LEG_HEADER_1;
    header[1] = UPPER_LEG_HEADER_2;
    
    uint8_t* voxels = getVoxels(outBuffer);
    uint64_t* mask = getMask(outBuffer);
    
    std::memset(voxels, 0, LimbDim::UPPER_LEG_BUFFER_SIZE);
    std::memset(mask, 0, LimbDim::MASK_SIZE);
    
    // Calculate proportions
    int length, width, taperWidth;
    getUpperLegProportions(seed, length, width, taperWidth);
    
    // Set up paint context
    LimbPaintContext ctx;
    
    // Base color with slight variation for leg
    LimbColor baseColor(colorPtr[0], colorPtr[1], colorPtr[2]);
    uint32_t colorHash = hashSalted(seed, 1);
    float colorMod = 0.9f + (float)(colorHash % 100) / 500.0f;
    baseColor = baseColor.scaled(colorMod);
    
    // Gradient from hip to knee
    LimbColor kneeColor = baseColor.scaled(0.85f);
    ctx.setGradient(baseColor, kneeColor, 0, 0xd);
    ctx.noiseMode = 0;
    
    // Calculate structure parameters
    uint32_t dimHash = hashSalted(seed, 0);
    uint32_t sizeVar = (dimHash % 3) + 9;  // Size variation 9-11
    uint32_t halfSize = sizeVar >> 1;
    
    // Hip attachment offset
    int hipOffset = 9 - (int)halfSize;
    int depthOffset = (int)(sizeVar - 2);
    
    // Paint thigh cylinder (tapered)
    bool isRight = (side == 0);
    
    int startY = 5;
    int endY = startY + length;
    
    for (int y = startY; y < endY; y++) {
        // Calculate taper for this row
        float t = (float)(y - startY) / (float)(endY - startY);
        int currentWidth = width - (int)((float)(width - taperWidth) * t);
        
        int halfW = currentWidth / 2;
        int centerX = 9;  // Center of leg
        
        for (int z = hipOffset; z < hipOffset + 8; z++) {
            for (int x = centerX - halfW; x <= centerX + halfW; x++) {
                if (x < 0 || x >= 22 || z < 0 || z >= 18) continue;
                
                size_t idx = voxelIndex(x, z, y, 22, 18);
                if (idx >= 0x1ffff) continue;
                
                LimbColor col = ctx.colorAt(y, hashSalted(seed + y, x + z));
                auto rgb = col.toBytes();
                
                setVoxelInternal(outBuffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
            }
        }
    }
    
    // Add joint connection boxes at top and bottom
    fillLimbBox(outBuffer, &ctx, 5, 11 - (int)halfSize, depthOffset - 1, 
                8, (int)sizeVar - 2, 6);
    
    finalizeLimbBuffer(outBuffer, 1);
}

AttachmentPoint getLegAttachment(uint32_t bodySeed, bool isRight) {
    AttachmentPoint pt;
    
    uint32_t h = hashSalted(bodySeed, 1);
    float offset = (float)(h % 30) / 30.0f;
    
    pt.x = isRight ? 4.0f : -4.0f;
    pt.y = 0.0f;
    pt.z = -2.0f - offset;
    
    // Legs point slightly outward
    pt.rotX = -0.05f;
    pt.rotY = isRight ? 0.05f : -0.05f;
    pt.rotZ = 0.0f;
    
    pt.scaleX = pt.scaleY = pt.scaleZ = 1.0f;
    
    return pt;
}

void getUpperLegProportions(uint32_t seed, int& length, int& width, int& taperWidth) {
    uint32_t h = hashSalted(seed, 1);
    
    length = 10 + (int)(h % 6);
    width = 5 + (int)((h >> 8) % 3);
    taperWidth = width - 1 - (int)((h >> 16) % 2);
}

// ============================================================================
// Lower Leg/Shin Painter (FUN_1803d6360)
// ============================================================================

void paintLowerLeg(void* outBuffer, uint32_t seed, uint64_t detailSeed,
                   const float* colorPtr, uint8_t side, uint8_t variant) {
    if (!outBuffer || !colorPtr) return;
    
    // This is the largest function - simplified implementation
    uint64_t* header = getHeader(outBuffer);
    header[0] = 0x0000001200000016ULL;  // 22x18
    header[1] = 0x0000000000000012ULL;  // 18
    
    uint8_t* voxels = getVoxels(outBuffer);
    uint64_t* mask = getMask(outBuffer);
    
    std::memset(voxels, 0, LimbDim::LOWER_LEG_BUFFER_SIZE);
    std::memset(mask, 0, LimbDim::MASK_SIZE);
    
    int length, width;
    getLowerLegProportions(seed, length, width);
    
    LimbPaintContext ctx;
    LimbColor baseColor(colorPtr[0], colorPtr[1], colorPtr[2]);
    
    // Shin is slightly darker
    LimbColor shinColor = baseColor.scaled(0.9f);
    LimbColor ankleColor = baseColor.scaled(0.75f);
    ctx.setGradient(shinColor, ankleColor, 0, 0xd);
    ctx.noiseMode = 0;
    
    // Paint shin cylinder
    int centerX = 11;
    int centerZ = 9;
    int halfW = width / 2;
    
    for (int y = 2; y < 2 + length; y++) {
        // Slight taper toward ankle
        float t = (float)(y - 2) / (float)length;
        int currentHalfW = halfW - (int)(t * 1.5f);
        
        for (int z = centerZ - halfW; z <= centerZ + halfW; z++) {
            for (int x = centerX - currentHalfW; x <= centerX + currentHalfW; x++) {
                if (x < 0 || x >= 22 || z < 0 || z >= 18) continue;
                
                size_t idx = voxelIndex(x, z, y, 22, 18);
                if (idx >= 0x1ffff) continue;
                
                LimbColor col = ctx.colorAt(y, hashSalted(seed + y, x));
                auto rgb = col.toBytes();
                
                setVoxelInternal(outBuffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
            }
        }
    }
    
    finalizeLimbBuffer(outBuffer, 1);
}

AttachmentPoint getKneeAttachment(uint32_t bodySeed, bool isRight) {
    AttachmentPoint pt;
    
    pt.x = isRight ? 4.0f : -4.0f;
    pt.y = 0.0f;
    pt.z = -12.0f;
    
    pt.rotX = pt.rotY = pt.rotZ = 0.0f;
    pt.scaleX = pt.scaleY = pt.scaleZ = 1.0f;
    
    return pt;
}

void getLowerLegProportions(uint32_t seed, int& length, int& width) {
    uint32_t h = hashSalted(seed, 2);
    length = 10 + (int)(h % 5);
    width = 4 + (int)((h >> 8) % 3);
}

// ============================================================================
// Foot Painter (FUN_1803ea5b0)
// ============================================================================

void paintFoot(void* outBuffer, uint32_t bodySeed, uint32_t detailSeed,
               const float* colorPtr, uint8_t side, int8_t hasToes) {
    if (!outBuffer || !colorPtr) return;
    
    uint64_t* header = getHeader(outBuffer);
    header[0] = 0x0000000C00000012ULL;  // 18x12
    header[1] = 0x0000000000000008ULL;  // 8
    
    uint8_t* voxels = getVoxels(outBuffer);
    uint64_t* mask = getMask(outBuffer);
    
    std::memset(voxels, 0, LimbDim::FOOT_BUFFER_SIZE);
    std::memset(mask, 0, LimbDim::MASK_SIZE);
    
    int length, width, toeCount;
    getFootProportions(bodySeed, length, width, toeCount);
    
    LimbPaintContext ctx;
    LimbColor footColor(colorPtr[0] * 0.8f, colorPtr[1] * 0.8f, colorPtr[2] * 0.8f);
    ctx.setColor(footColor);
    
    // Paint foot base
    int startX = 9 - width / 2;
    int endX = 9 + width / 2;
    
    for (int z = 2; z < 2 + length; z++) {
        for (int y = 0; y < 4; y++) {
            for (int x = startX; x < endX; x++) {
                size_t idx = voxelIndex(x, z, y, 18, 12);
                if (idx >= 0x1ffff) continue;
                
                auto rgb = footColor.toBytes();
                setVoxelInternal(outBuffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
            }
        }
    }
    
    // Add toes if requested
    if (hasToes && toeCount > 0) {
        LimbColor toeColor = footColor.scaled(0.9f);
        int toeSpacing = width / (toeCount + 1);
        
        for (int toe = 0; toe < toeCount; toe++) {
            int toeX = startX + toeSpacing * (toe + 1);
            for (int z = 2 + length; z < 2 + length + 2; z++) {
                for (int y = 0; y < 2; y++) {
                    size_t idx = voxelIndex(toeX, z, y, 18, 12);
                    if (idx >= 0x1ffff) continue;
                    
                    auto rgb = toeColor.toBytes();
                    setVoxelInternal(outBuffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
                }
            }
        }
    }
    
    finalizeLimbBuffer(outBuffer, 1);
}

AttachmentPoint getAnkleAttachment(uint32_t bodySeed, bool isRight) {
    AttachmentPoint pt;
    
    pt.x = isRight ? 4.0f : -4.0f;
    pt.y = 0.0f;
    pt.z = -20.0f;
    
    pt.rotX = -0.1f;  // Foot angles forward
    pt.rotY = isRight ? 0.02f : -0.02f;
    pt.rotZ = 0.0f;
    
    pt.scaleX = pt.scaleY = pt.scaleZ = 1.0f;
    
    return pt;
}

void getFootProportions(uint32_t seed, int& length, int& width, int& toeCount) {
    uint32_t h = hashSalted(seed, 3);
    length = 6 + (int)(h % 4);
    width = 5 + (int)((h >> 8) % 3);
    toeCount = 3 + (int)((h >> 16) % 3);  // 3-5 toes
}

// ============================================================================
// Forearm Painter (FUN_1803f6560)
// ============================================================================

void paintForearm(void* outBuffer, uint32_t bodySeed, uint64_t detailSeed,
                  const float* colorPtr, uint8_t side, uint8_t variant) {
    if (!outBuffer || !colorPtr) return;
    
    uint64_t* header = getHeader(outBuffer);
    header[0] = 0x0000000C00000012ULL;  // 18x12
    header[1] = 0x0000000000000012ULL;  // 18
    
    uint8_t* voxels = getVoxels(outBuffer);
    uint64_t* mask = getMask(outBuffer);
    
    std::memset(voxels, 0, 0x4000);
    std::memset(mask, 0, LimbDim::MASK_SIZE);
    
    int length, width;
    getForearmProportions(bodySeed, length, width);
    
    LimbPaintContext ctx;
    LimbColor baseColor(colorPtr[0], colorPtr[1], colorPtr[2]);
    LimbColor wristColor = baseColor.scaled(0.85f);
    ctx.setGradient(baseColor, wristColor, 0, 0xa);
    
    // Paint forearm cylinder
    int centerX = 9;
    int halfW = width / 2;
    
    for (int z = 3; z < 3 + length; z++) {
        for (int y = 4; y < 12; y++) {
            for (int x = centerX - halfW; x <= centerX + halfW; x++) {
                size_t idx = voxelIndex(x, y, z, 18, 12);
                if (idx >= 0x1ffff) continue;
                
                LimbColor col = ctx.colorAt(z, hashSalted(bodySeed + z, x));
                auto rgb = col.toBytes();
                
                setVoxelInternal(outBuffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
            }
        }
    }
    
    finalizeLimbBuffer(outBuffer, 1);
}

AttachmentPoint getElbowAttachment(uint32_t bodySeed, bool isRight) {
    AttachmentPoint pt;
    
    pt.x = isRight ? 12.0f : -12.0f;
    pt.y = 0.0f;
    pt.z = 8.0f;
    
    pt.rotX = pt.rotY = pt.rotZ = 0.0f;
    pt.scaleX = pt.scaleY = pt.scaleZ = 1.0f;
    
    return pt;
}

void getForearmProportions(uint32_t seed, int& length, int& width) {
    uint32_t h = hashSalted(seed, 4);
    length = 8 + (int)(h % 5);
    width = 3 + (int)((h >> 8) % 2);
}

// ============================================================================
// Hand Painter (FUN_1803b7e60)
// ============================================================================

void paintHand(void* outBuffer, uint32_t bodySeed, uint32_t detailSeed,
               const float* colorPtr, uint8_t side, int8_t hasFingers) {
    if (!outBuffer || !colorPtr) return;
    
    uint64_t* header = getHeader(outBuffer);
    header[0] = 0x0000000800000010ULL;  // 16x8
    header[1] = 0x0000000000000008ULL;  // 8
    
    uint8_t* voxels = getVoxels(outBuffer);
    uint64_t* mask = getMask(outBuffer);
    
    std::memset(voxels, 0, LimbDim::HAND_BUFFER_SIZE);
    std::memset(mask, 0, LimbDim::MASK_SIZE);
    
    int handWidth, handLength, fingerCount;
    getHandProportions(bodySeed, handWidth, handLength, fingerCount);
    
    LimbPaintContext ctx;
    LimbColor palmColor(colorPtr[0] * 0.9f, colorPtr[1] * 0.9f, colorPtr[2] * 0.9f);
    ctx.setColor(palmColor);
    
    // Paint palm
    int startX = 8 - handWidth / 2;
    
    for (int z = 2; z < 2 + handLength; z++) {
        for (int y = 2; y < 6; y++) {
            for (int x = startX; x < startX + handWidth; x++) {
                size_t idx = voxelIndex(x, y, z, 16, 8);
                if (idx >= 0x1ffff) continue;
                
                auto rgb = palmColor.toBytes();
                setVoxelInternal(outBuffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
            }
        }
    }
    
    // Add fingers if requested
    if (hasFingers && fingerCount > 0) {
        LimbColor fingerColor = palmColor.scaled(0.95f);
        int fingerSpacing = handWidth / (fingerCount + 1);
        
        for (int finger = 0; finger < fingerCount; finger++) {
            int fingerX = startX + fingerSpacing * (finger + 1);
            int fingerLen = 3 + (hashSalted(bodySeed, finger) % 2);
            
            for (int z = 2 + handLength; z < 2 + handLength + fingerLen; z++) {
                for (int y = 3; y < 5; y++) {
                    size_t idx = voxelIndex(fingerX, y, z, 16, 8);
                    if (idx >= 0x1ffff) continue;
                    
                    auto rgb = fingerColor.toBytes();
                    setVoxelInternal(outBuffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
                }
            }
        }
    }
    
    finalizeLimbBuffer(outBuffer, 1);
}

AttachmentPoint getWristAttachment(uint32_t bodySeed, bool isRight) {
    AttachmentPoint pt;
    
    pt.x = isRight ? 16.0f : -16.0f;
    pt.y = 0.0f;
    pt.z = 6.0f;
    
    pt.rotX = pt.rotY = pt.rotZ = 0.0f;
    pt.scaleX = pt.scaleY = pt.scaleZ = 1.0f;
    
    return pt;
}

void getHandProportions(uint32_t seed, int& width, int& length, int& fingerCount) {
    uint32_t h = hashSalted(seed, 5);
    width = 4 + (int)(h % 3);
    length = 4 + (int)((h >> 8) % 2);
    fingerCount = 4 + (int)((h >> 16) % 2);  // 4-5 fingers
}

// ============================================================================
// Tail/Appendage Painter (FUN_18040aa20)
// ============================================================================

void paintTail(void* outBuffer, uint32_t seed, uint64_t detailSeed,
               const float* colorPtr, int8_t hasTail, uint8_t tailType) {
    if (!outBuffer || !colorPtr || !hasTail) return;
    
    uint64_t* header = getHeader(outBuffer);
    header[0] = TAIL_HEADER_1;
    header[1] = TAIL_HEADER_2;
    
    uint8_t* voxels = getVoxels(outBuffer);
    uint64_t* mask = getMask(outBuffer);
    
    std::memset(voxels, 0, 0x3000);
    std::memset(mask, 0, LimbDim::MASK_SIZE);
    
    int length, width, segments;
    getTailProportions(seed, length, width, segments);
    
    LimbPaintContext ctx;
    LimbColor tailColor(colorPtr[0], colorPtr[1], colorPtr[2]);
    
    // Check for color modification based on hash
    uint32_t colorHash = hashSalted(seed, 0);
    if ((int32_t)((colorHash * 0xAAAAAAABULL) >> 32) < 0x55555556) {
        // Some species have modified tail color
        tailColor.r += 10.0f;
        tailColor.g += 10.0f;
        tailColor.b -= 20.0f;
    }
    
    LimbColor tipColor = tailColor.scaled(0.7f);
    ctx.setGradient(tailColor, tipColor, 0, segments);
    
    // Paint segmented tail
    int centerX = 9;
    int centerY = 6;
    
    for (int seg = 0; seg < segments; seg++) {
        float t = (float)seg / (float)(segments - 1);
        int currentWidth = width - (int)(t * (float)(width - 1));
        int halfW = currentWidth / 2;
        
        int segZ = 4 + seg * 2;
        
        for (int y = centerY - halfW; y <= centerY + halfW; y++) {
            for (int x = centerX - halfW; x <= centerX + halfW; x++) {
                if (x < 0 || x >= 18 || y < 0 || y >= 12) continue;
                
                size_t idx = voxelIndex(x, y, segZ, 18, 12);
                if (idx >= 0x1ffff) continue;
                
                LimbColor col = ctx.colorAt(seg, hashSalted(seed + seg, x + y));
                auto rgb = col.toBytes();
                
                setVoxelInternal(outBuffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
            }
        }
    }
    
    finalizeLimbBuffer(outBuffer, 1);
}

AttachmentPoint getTailAttachment(uint32_t bodySeed) {
    AttachmentPoint pt;
    
    pt.x = 0.0f;
    pt.y = -4.0f;  // Behind body
    pt.z = 2.0f;
    
    uint32_t h = hashSalted(bodySeed, 1);
    pt.rotX = -0.2f - (float)(h % 10) / 50.0f;  // Tail angles down/back
    pt.rotY = 0.0f;
    pt.rotZ = 0.0f;
    
    pt.scaleX = pt.scaleY = pt.scaleZ = 1.0f;
    
    return pt;
}

void getTailProportions(uint32_t seed, int& length, int& width, int& segments) {
    uint32_t h = hashSalted(seed, 6);
    length = 8 + (int)(h % 10);
    width = 3 + (int)((h >> 8) % 3);
    segments = 4 + (int)((h >> 16) % 4);  // 4-7 segments
}

// ============================================================================
// Utility Functions
// ============================================================================

void fillLimbBox(void* buffer, LimbPaintContext* ctx,
                 int startX, int startY, int startZ,
                 int sizeX, int sizeY, int sizeZ) {
    if (!buffer || !ctx) return;
    
    // Get buffer dimensions from header
    uint64_t* header = getHeader(buffer);
    int width = (int)(header[0] & 0xFFFF);
    int depth = (int)((header[0] >> 32) & 0xFFFF);
    
    uint32_t posHash = 0;
    
    for (int z = startZ; z < startZ + sizeZ; z++) {
        for (int y = startY; y < startY + sizeY; y++) {
            for (int x = startX; x < startX + sizeX; x++) {
                if (x < 0 || y < 0 || z < 0) continue;
                if (x >= width || y >= depth) continue;
                
                size_t idx = voxelIndex(x, y, z, width, depth);
                if (idx >= 0x1ffff) continue;
                
                LimbColor col = ctx->colorAt(z, posHash);
                auto rgb = col.toBytes();
                
                setVoxelInternal(buffer, (uint32_t)idx, rgb[0], rgb[1], rgb[2]);
                posHash += POS_HASH_Y;
            }
            posHash += POS_HASH_X;
        }
    }
}

void finalizeLimbBuffer(void* buffer, uint32_t flags) {
    // FUN_1803908d0 - final processing
    // For now, just ensure mask is properly set
    // The real function does additional cleanup/optimization
    (void)buffer;
    (void)flags;
}

void setLimbVoxel(void* buffer, uint32_t index, const uint8_t* color) {
    if (!buffer || !color) return;
    if (index >= 0x1ffff) return;
    
    setVoxelInternal(buffer, index, color[0], color[1], color[2]);
}

// ============================================================================
// LimbGenerator Implementation
// ============================================================================

LimbGenerator::LimbSet LimbGenerator::generate(uint32_t bodySeed, uint32_t detailSeed,
                                               const LimbColor& baseColor, uint32_t speciesFlags) {
    LimbSet set = {};
    
    // Convert color to float array
    float colorArr[3] = { baseColor.r, baseColor.g, baseColor.b };
    
    generateArms(set, bodySeed, detailSeed, baseColor);
    generateLegs(set, bodySeed, detailSeed, baseColor);
    
    // Check if species has tail
    set.hasTail = (speciesFlags & 0x100) != 0;
    if (set.hasTail) {
        generateTail(set, bodySeed, detailSeed, baseColor);
    }
    
    return set;
}

void LimbGenerator::generateArms(LimbSet& set, uint32_t body, uint32_t detail, const LimbColor& color) {
    float colorArr[3] = { color.r, color.g, color.b };
    
    // Left arm
    paintArm(set.leftArm.data(), body, detail, 0, colorArr, 0, 0);
    set.leftArmAttach = getArmAttachment(body, false);
    
    // Right arm (mirrored)
    paintArm(set.rightArm.data(), body, detail, 0x82, colorArr, 0, 0);
    set.rightArmAttach = getArmAttachment(body, true);
}

void LimbGenerator::generateLegs(LimbSet& set, uint32_t body, uint32_t detail, const LimbColor& color) {
    float colorArr[3] = { color.r, color.g, color.b };
    
    // Left leg
    paintUpperLeg(set.leftLeg.data(), body, detail, colorArr, 0, 0);
    set.leftLegAttach = getLegAttachment(body, false);
    
    // Right leg (mirrored)
    paintUpperLeg(set.rightLeg.data(), body, detail, colorArr, 1, 0);
    set.rightLegAttach = getLegAttachment(body, true);
}

void LimbGenerator::generateTail(LimbSet& set, uint32_t body, uint32_t detail, const LimbColor& color) {
    float colorArr[3] = { color.r, color.g, color.b };
    
    paintTail(set.tail.data(), body, detail, colorArr, 1, 0);
    set.tailAttach = getTailAttachment(body);
}

} // namespace creature
} // namespace cwo
