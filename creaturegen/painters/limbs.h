/**
 * @file limbs.h
 * @brief Cube World limb and appendage painters
 * 
 * Reverse-engineered from cubeworld-avx2.dll (creaturegen region 0x180416850..0x18044CCA0)
 * Binary: c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2
 * 
 * Limb painters in call sequence:
 *   lambda[00,04]: FUN_1803b2860 - Arm/shoulder painter (11382 bytes)
 *   lambda[01,06,10,14,18,22,26]: FUN_18043bb30 - Joint connector stub (261 bytes)
 *   lambda[05]: FUN_1803c41c0 - Upper leg/thigh painter (54503 bytes)
 *   lambda[09]: FUN_1803d6360 - Lower leg/shin painter (81567 bytes)
 *   lambda[13]: FUN_1803ea5b0 - Foot structure painter (47163 bytes)
 *   lambda[17]: FUN_1803b7e60 - Hand structure painter (44727 bytes)
 *   lambda[21]: FUN_1803f6560 - Forearm painter (59402 bytes)
 *   lambda[25]: FUN_18040aa20 - Tail/appendage painter (47881 bytes)
 * 
 * Key patterns:
 * - All painters require a MIN_BUFFER_SIZE (0x64010) buffer: voxels at +0x10,
 *   presence mask at +0x60010 (0x4000 bytes). (Was documented as 0x60010, which
 *   is too small -- the mask would overrun it.)
 * - Seed mixing: ((seed+n) >> 16 ^ (seed+n) ^ 0x3d) * 9 -> (h >> 4 ^ h) * 0x27d4eb2d
 * - Color scale factor: DAT_1804e16e8 (255.0f)
 * - Attachment point calculation from body seed
 * - Mirror support via param flags (0x82 = right side, etc.)
 */

#pragma once

#include <cstdint>
#include <cstring>
#include <array>
#include "../prng.h"

namespace cwo {
namespace creature {

// ============================================================================
// Forward declarations
// ============================================================================

struct VoxelGrid;
struct PaintContext;

// ============================================================================
// Limb Attachment Point
// ============================================================================

/**
 * @brief Attachment point for connecting limbs to body
 * 
 * Calculated from body seed and limb type. Contains:
 * - Position offset (x, y, z) relative to body center
 * - Rotation angles for joint articulation
 * - Scale factors for limb proportions
 */
struct AttachmentPoint {
    float x, y, z;         // Position offset
    float rotX, rotY, rotZ; // Joint rotation (radians)
    float scaleX, scaleY, scaleZ; // Proportion scaling
    
    AttachmentPoint() : x(0), y(0), z(0), rotX(0), rotY(0), rotZ(0),
                        scaleX(1), scaleY(1), scaleZ(1) {}
};

// ============================================================================
// Limb Dimension Constants
// ============================================================================

namespace LimbDim {
    // Arm painter FUN_1803b2860 uses 18x18x12 structure
    // Offsets: 0x340, 0x4a8, 0x610, 0x778, 0x8e0, 0xa48, 0xbb0, 0xd18, 0xe80
    constexpr uint32_t ARM_WIDTH = 18;
    constexpr uint32_t ARM_HEIGHT = 18;
    constexpr uint32_t ARM_DEPTH = 12;
    constexpr uint32_t ARM_BUFFER_SIZE = 0x4380;  // memset size for arm voxels
    
    // Upper leg FUN_1803c41c0 uses 0x5388 buffer
    constexpr uint32_t UPPER_LEG_BUFFER_SIZE = 0x5388;
    
    // Lower leg FUN_1803d6360 uses larger structure
    constexpr uint32_t LOWER_LEG_BUFFER_SIZE = 0x6000;
    
    // Joint connector FUN_18043bb30 uses 5x6x4
    constexpr uint32_t JOINT_WIDTH = 5;
    constexpr uint32_t JOINT_HEIGHT = 6;
    constexpr uint32_t JOINT_DEPTH = 4;
    
    // Hand FUN_1803b7e60
    constexpr uint32_t HAND_BUFFER_SIZE = 0x4000;
    
    // Foot FUN_1803ea5b0
    constexpr uint32_t FOOT_BUFFER_SIZE = 0x4800;
    
    // Mask size (bitmap for occupied voxels)
    constexpr uint32_t MASK_SIZE = 0x4000;
    // Where the painters write the mask (limbs.cpp MASK_OFFSET).
    constexpr uint32_t MASK_OFFSET = 0x60010;

    // Minimum output-buffer size. The painters write the presence mask at
    // MASK_OFFSET for MASK_SIZE (0x4000) bytes, i.e. up to +0x64010 exclusive.
    // The real 0.2.5 part record is 0x640C0 bytes (tools/extract_omega025_all.py
    // allocates exactly that), so this is also below the binary's own record.
    // BUG FIXED 2026-12-04: the buffers were declared 0x60010, which put the whole
    // 16 KB mask past the end of the array (access violation 0xC0000005 reproduced).
    constexpr uint32_t MIN_BUFFER_SIZE = MASK_OFFSET + MASK_SIZE;   // 0x64010
    static_assert(MIN_BUFFER_SIZE == 0x64010, "limb buffer must hold voxel area + full presence mask");
}

// ============================================================================
// Limb Color Parameters
// ============================================================================

/**
 * @brief Color parameters for limb painting
 * 
 * Colors are passed as float RGB in [0,255] range.
 * Interpolation happens between start/end colors based on progress.
 */
struct LimbColor {
    float r, g, b;
    
    LimbColor() : r(0), g(0), b(0) {}
    LimbColor(float red, float grn, float blu) : r(red), g(grn), b(blu) {}
    
    // Convert to byte RGB
    std::array<uint8_t, 3> toBytes() const {
        return {
            uint8_t(r > 255 ? 255 : (r < 0 ? 0 : r)),
            uint8_t(g > 255 ? 255 : (g < 0 ? 0 : g)),
            uint8_t(b > 255 ? 255 : (b < 0 ? 0 : b))
        };
    }
    
    // Apply brightness factor
    LimbColor scaled(float factor) const {
        return LimbColor(r * factor, g * factor, b * factor);
    }
    
    // Interpolate between two colors
    static LimbColor lerp(const LimbColor& a, const LimbColor& b, float t) {
        return LimbColor(
            a.r + (b.r - a.r) * t,
            a.g + (b.g - a.g) * t,
            a.b + (b.b - a.b) * t
        );
    }
};

// ============================================================================
// Limb Paint Context
// ============================================================================

/**
 * @brief Painting state for limb generation
 * 
 * Tracks color gradient progress and noise settings.
 * Pattern from decompiled local_1bc, local_1ac, local_19c variables.
 */
struct LimbPaintContext {
    LimbColor startColor;    // local_1b8/fStack_1b4/local_1b0
    LimbColor endColor;      // local_1a8/fStack_1a4/local_1a0
    int32_t startProgress;   // local_1bc (gradient start position)
    int32_t endProgress;     // local_1ac (gradient end position)
    int32_t noiseMode;       // local_19c (0 = solid, 1 = brightness variation)
    
    LimbPaintContext() : startProgress(0), endProgress(0), noiseMode(0) {}
    
    void setColor(const LimbColor& c) {
        startColor = c;
        endColor = c;
        startProgress = 0;
        endProgress = 0;
    }
    
    void setGradient(const LimbColor& start, const LimbColor& end, int s, int e) {
        startColor = start;
        endColor = end;
        startProgress = s;
        endProgress = e;
    }
    
    /**
     * Calculate color at given progress position
     * Applies brightness variation if noiseMode == 1
     * Uses hash pattern: (h >> 0xd ^ h) * 0x4bf19f61
     */
    LimbColor colorAt(int progress, uint32_t noiseSeed) const;
};

// ============================================================================
// Joint Connector Painter (FUN_18043bb30)
// ============================================================================

/**
 * @brief Minimal geometry for joint attachment points
 * 
 * Creates small 5x6x4 connector piece between body and limb.
 * Called after each major limb painter to provide attachment.
 * 
 * Decompiled signature:
 *   void FUN_18043bb30(undefined8 *param_1, undefined8 *param_2)
 * 
 * @param outBuffer Output voxel buffer (LimbDim::MIN_BUFFER_SIZE = 0x64010 bytes minimum)
 * @param colorPtr Pointer to base color (3 floats)
 */
void paintJointConnector(void* outBuffer, const float* colorPtr);

// ============================================================================
// Arm/Shoulder Painter (FUN_1803b2860)
// ============================================================================

/**
 * @brief Upper arm and shoulder structure
 * 
 * Creates arm from shoulder to elbow joint.
 * Called twice (lambda[00] and lambda[04]) with mirror flag.
 * 
 * Decompiled signature:
 *   void FUN_1803b2860(undefined8 *param_1, ulonglong param_2, ulonglong param_3,
 *                      uint param_4, undefined8 *param_5, char param_6, char param_7)
 * 
 * @param outBuffer Output voxel buffer
 * @param bodySeed Body appearance seed (param_2)
 * @param detailSeed Detail appearance seed (param_3)
 * @param flags Mirror/side flags (param_4): bit 0x82 = right side
 * @param colorPtr Base color RGB pointer (param_5)
 * @param param6 Unknown modifier
 * @param param7 Unknown modifier
 */
void paintArm(void* outBuffer, uint64_t bodySeed, uint64_t detailSeed,
              uint32_t flags, const float* colorPtr, int8_t param6, int8_t param7);

/**
 * @brief Calculate arm attachment point from body seed
 * 
 * @param bodySeed Body appearance seed
 * @param isRight True for right arm, false for left
 * @return Attachment point for arm connection
 */
AttachmentPoint getArmAttachment(uint32_t bodySeed, bool isRight);

/**
 * @brief Calculate arm proportions from seed
 * 
 * @param seed Combined body+detail seed
 * @param[out] length Upper arm length (8-18 range)
 * @param[out] width Arm width (varies by length)
 */
void getArmProportions(uint32_t seed, int& length, int& width);

// ============================================================================
// Upper Leg/Thigh Painter (FUN_1803c41c0)
// ============================================================================

/**
 * @brief Upper leg from hip to knee
 * 
 * Decompiled signature:
 *   void FUN_1803c41c0(undefined8 *param_1, uint param_2, undefined8 param_3,
 *                      float *param_4, byte param_5, byte param_6)
 * 
 * @param outBuffer Output voxel buffer
 * @param seed Appearance seed
 * @param detailSeed Detail seed
 * @param colorPtr Base color RGB
 * @param side Side flag (0 = left, 1 = right for mirroring)
 * @param variant Leg variant/style
 */
void paintUpperLeg(void* outBuffer, uint32_t seed, uint64_t detailSeed,
                   const float* colorPtr, uint8_t side, uint8_t variant);

/**
 * @brief Calculate leg attachment to body
 */
AttachmentPoint getLegAttachment(uint32_t bodySeed, bool isRight);

/**
 * @brief Get upper leg dimensions
 * 
 * @param seed Appearance seed
 * @param[out] length Thigh length
 * @param[out] width Thigh width at hip
 * @param[out] taperWidth Width at knee (tapered)
 */
void getUpperLegProportions(uint32_t seed, int& length, int& width, int& taperWidth);

// ============================================================================
// Lower Leg/Shin Painter (FUN_1803d6360)
// ============================================================================

/**
 * @brief Lower leg from knee to ankle
 * 
 * Largest limb function (81567 bytes), handles complex shin geometry.
 * 
 * @param outBuffer Output voxel buffer
 * @param seed Appearance seed
 * @param detailSeed Detail seed
 * @param colorPtr Base color RGB
 * @param side Side flag
 * @param variant Leg variant
 */
void paintLowerLeg(void* outBuffer, uint32_t seed, uint64_t detailSeed,
                   const float* colorPtr, uint8_t side, uint8_t variant);

/**
 * @brief Get knee joint attachment
 */
AttachmentPoint getKneeAttachment(uint32_t bodySeed, bool isRight);

/**
 * @brief Get lower leg proportions
 */
void getLowerLegProportions(uint32_t seed, int& length, int& width);

// ============================================================================
// Foot Painter (FUN_1803ea5b0)
// ============================================================================

/**
 * @brief Foot structure
 * 
 * Creates foot from ankle to toes.
 * 
 * @param outBuffer Output voxel buffer
 * @param bodySeed Body seed
 * @param detailSeed Detail seed
 * @param colorPtr Base color
 * @param side Side flag
 * @param hasToes Include toe detail
 */
void paintFoot(void* outBuffer, uint32_t bodySeed, uint32_t detailSeed,
               const float* colorPtr, uint8_t side, int8_t hasToes);

/**
 * @brief Get ankle attachment point
 */
AttachmentPoint getAnkleAttachment(uint32_t bodySeed, bool isRight);

/**
 * @brief Get foot dimensions
 */
void getFootProportions(uint32_t seed, int& length, int& width, int& toeCount);

// ============================================================================
// Forearm Painter (FUN_1803f6560)
// ============================================================================

/**
 * @brief Forearm from elbow to wrist
 * 
 * @param outBuffer Output voxel buffer
 * @param bodySeed Body seed
 * @param detailSeed Detail seed
 * @param colorPtr Base color
 * @param side Side flag
 * @param variant Forearm variant
 */
void paintForearm(void* outBuffer, uint32_t bodySeed, uint64_t detailSeed,
                  const float* colorPtr, uint8_t side, uint8_t variant);

/**
 * @brief Get elbow attachment
 */
AttachmentPoint getElbowAttachment(uint32_t bodySeed, bool isRight);

/**
 * @brief Get forearm proportions
 */
void getForearmProportions(uint32_t seed, int& length, int& width);

// ============================================================================
// Hand Painter (FUN_1803b7e60)
// ============================================================================

/**
 * @brief Hand structure with fingers
 * 
 * @param outBuffer Output voxel buffer
 * @param bodySeed Body seed
 * @param detailSeed Detail seed
 * @param colorPtr Base color
 * @param side Side flag
 * @param hasFingers Include finger detail
 */
void paintHand(void* outBuffer, uint32_t bodySeed, uint32_t detailSeed,
               const float* colorPtr, uint8_t side, int8_t hasFingers);

/**
 * @brief Get wrist attachment
 */
AttachmentPoint getWristAttachment(uint32_t bodySeed, bool isRight);

/**
 * @brief Get hand dimensions
 */
void getHandProportions(uint32_t seed, int& width, int& length, int& fingerCount);

// ============================================================================
// Tail/Appendage Painter (FUN_18040aa20)
// ============================================================================

/**
 * @brief Tail or other appendage
 * 
 * Creates tail structures for applicable species.
 * 
 * @param outBuffer Output voxel buffer
 * @param seed Appearance seed
 * @param detailSeed Detail seed
 * @param colorPtr Base color
 * @param hasTail Whether species has tail
 * @param tailType Tail style variant
 */
void paintTail(void* outBuffer, uint32_t seed, uint64_t detailSeed,
               const float* colorPtr, int8_t hasTail, uint8_t tailType);

/**
 * @brief Get tail attachment to body
 */
AttachmentPoint getTailAttachment(uint32_t bodySeed);

/**
 * @brief Get tail dimensions
 */
void getTailProportions(uint32_t seed, int& length, int& width, int& segments);

// ============================================================================
// Combined Limb Generator
// ============================================================================

/**
 * @brief Generate all limbs for a creature
 * 
 * Orchestrates painting of all limbs with proper attachment points.
 */
class LimbGenerator {
public:
    struct LimbSet {
        std::array<uint8_t, LimbDim::MIN_BUFFER_SIZE> leftArm;
        std::array<uint8_t, LimbDim::MIN_BUFFER_SIZE> rightArm;
        std::array<uint8_t, LimbDim::MIN_BUFFER_SIZE> leftLeg;
        std::array<uint8_t, LimbDim::MIN_BUFFER_SIZE> rightLeg;
        std::array<uint8_t, LimbDim::MIN_BUFFER_SIZE> tail;
        
        AttachmentPoint leftArmAttach;
        AttachmentPoint rightArmAttach;
        AttachmentPoint leftLegAttach;
        AttachmentPoint rightLegAttach;
        AttachmentPoint tailAttach;
        
        bool hasTail;
    };
    
    /**
     * @brief Generate complete limb set for creature
     * 
     * @param bodySeed Body appearance seed
     * @param detailSeed Detail appearance seed
     * @param baseColor Base skin/body color
     * @param speciesFlags Species-specific limb flags
     * @return Complete limb geometry set
     */
    LimbSet generate(uint32_t bodySeed, uint32_t detailSeed,
                     const LimbColor& baseColor, uint32_t speciesFlags);
    
private:
    void generateArms(LimbSet& set, uint32_t body, uint32_t detail, const LimbColor& color);
    void generateLegs(LimbSet& set, uint32_t body, uint32_t detail, const LimbColor& color);
    void generateTail(LimbSet& set, uint32_t body, uint32_t detail, const LimbColor& color);
};

// ============================================================================
// Utility Functions
// ============================================================================

/**
 * @brief Fill box primitive in voxel buffer
 * 
 * Common helper used by all limb painters.
 * Decompiled as FUN_18046c690.
 * 
 * @param buffer Voxel buffer
 * @param ctx Paint context with color info
 * @param startX Box start X
 * @param startY Box start Y
 * @param startZ Box start Z
 * @param sizeX Box width
 * @param sizeY Box depth
 * @param sizeZ Box height
 */
void fillLimbBox(void* buffer, LimbPaintContext* ctx,
                 int startX, int startY, int startZ,
                 int sizeX, int sizeY, int sizeZ);

/**
 * @brief Finalize limb voxel buffer
 * 
 * Decompiled as FUN_1803908d0 - applies final processing.
 * 
 * @param buffer Voxel buffer
 * @param flags Processing flags
 */
void finalizeLimbBuffer(void* buffer, uint32_t flags);

/**
 * @brief Apply voxel to buffer with bounds check
 * 
 * @param buffer Voxel buffer
 * @param index Voxel index
 * @param color RGB color bytes
 */
void setLimbVoxel(void* buffer, uint32_t index, const uint8_t* color);

} // namespace creature
} // namespace cwo
