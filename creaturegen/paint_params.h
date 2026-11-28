/**
 * @file paint_params.h
 * @brief Cube World creature color/paint parameter system
 * 
 * Reverse engineered from cubeworld-avx2.dll FUN_18013A5A0
 * 
 * Paint parameters control creature coloring:
 * - Base color at offset +0x0 (default -6.0f)
 * - 6 color slots at +0x34, +0x54, +0x74, +0x94, +0xB4, +0xD4 (32 bytes each)
 * - Weight/blend parameters at +0xC0..+0xF4
 * 
 * Colors are generated from Body and Detail seeds via a hash function
 * and species-specific presets modify the palette.
 */

#pragma once

#include <cstdint>
#include <array>

namespace plasma {
namespace creaturegen {

/**
 * @brief Color slot - 8 floats (32 bytes) for HSV/RGB color data
 * 
 * Each slot contains:
 * - [0-1]: Hue range or RGB R-G values
 * - [2-3]: Saturation or RGB B-A values  
 * - [4-5]: Value/brightness modifiers
 * - [6-7]: Blend weights or alpha
 */
struct ColorSlot {
    float data[8] = {0};
    
    // Helper accessors for common patterns
    float hue() const { return data[0]; }
    float saturation() const { return data[1]; }
    float value() const { return data[2]; }
    float weight() const { return data[3]; }
    
    void set(float h, float s, float v, float w = 0.0f) {
        data[0] = h;
        data[1] = s;
        data[2] = v;
        data[3] = w;
    }
};

/**
 * @brief Paint parameters structure (~256 bytes)
 * 
 * Layout derived from FUN_18013A5A0:
 * +0x00: baseValue (-6.0f default)
 * +0x04: baseParams[5] - zeroed on init
 * +0x18: paletteScale (DAT_1804f0270)
 * +0x20: reserved
 * +0x34: colorSlots[0] - primary body color
 * +0x54: colorSlots[1] - secondary body color
 * +0x74: colorSlots[2] - pattern/detail color 1
 * +0x94: colorSlots[3] - pattern/detail color 2
 * +0xB4: colorSlots[4] - accent color 1
 * +0xD4: colorSlots[5] - accent color 2
 * +0xC0: hueShift (at boundary of slot structure)
 * +0xC4: saturationMod
 * +0xC8: valueMod
 * +0xCC: blendWeight1
 * +0xD0-DC: additional modifiers
 * +0xDC: contrastMod
 * +0xEC: intensityWeight
 * +0xF4: finalWeight
 */
struct PaintParams {
    // +0x00: Base value (default -6.0f = 0xC0C00000)
    float baseValue = -6.0f;
    
    // +0x04: Base parameters (zeroed on init)
    float baseParams[5] = {0};
    
    // +0x18: Palette scale/range
    float paletteScale = 0.0f;
    float paletteScale2 = 0.0f;
    
    // +0x20: Reserved/padding to align color slots
    uint8_t reserved1[0x14] = {0};  // Pad to 0x34
    
    // +0x34: 6 color slots, each 32 bytes
    std::array<ColorSlot, 6> colorSlots;
    
    // +0xF4: Final blend weights (at end of structure)
    float hueWeight = 0.0f;
    float satWeight = 0.0f;
    float valWeight = 0.0f;
    float finalWeight = 0.0f;
    
    // Reset to default state
    void reset() {
        baseValue = -6.0f;
        for (int i = 0; i < 5; i++) baseParams[i] = 0;
        paletteScale = 0.0f;
        paletteScale2 = 0.0f;
        for (auto& slot : colorSlots) {
            for (int j = 0; j < 8; j++) slot.data[j] = 0;
        }
        hueWeight = 0;
        satWeight = 0;
        valWeight = 0;
        finalWeight = 0;
    }
};

/**
 * @brief Creature generation input parameters
 */
struct CreatureParams {
    uint32_t speciesType;    // +0x04: Species ID (switch key in FUN_18013A5A0)
    uint32_t flags;          // +0x08: Creature flags
    uint32_t detailSeed;     // +0x0C: Detail/pattern seed
    uint32_t bodySeed;       // +0x10: Body/primary color seed
    uint32_t unknown14;      // +0x14: Additional parameter
    uint8_t unknown18;       // +0x18: Flag byte
    
    // Derived color values stored back at +0x60
    float derivedHue;        // +0x60
    float derivedSat;        // +0x64  
    float derivedVal;        // +0x68
};

/**
 * @brief Hash function for seed-based color generation
 * 
 * Murmur hash finalizer variant used throughout creature generation.
 * Pattern: ((val >> 16) ^ val ^ 0x3d) * 9, then
 *          ((val >> 4) ^ val) * 0x27d4eb2d, then
 *          (val >> 15) ^ val
 * 
 * @param seed Input seed value
 * @param offset Offset added before hashing (varies per use)
 * @return Hashed value suitable for modulo operations
 */
uint32_t hashSeed(uint32_t seed, uint32_t offset = 0);

/**
 * @brief Generate pseudo-random float from seed
 * 
 * @param seed Input seed
 * @param offset Hash offset
 * @param modulo Modulo divisor for range
 * @return Float value in range [0, 1) scaled by modulo
 */
float hashToFloat(uint32_t seed, uint32_t offset, uint32_t modulo);

/**
 * @brief Generate color hue from body seed
 * 
 * Uses multiple hash rounds with different offsets to derive
 * primary hue values in range [110, 150] typically.
 * 
 * @param bodySeed Body seed value
 * @return Hue value (0-360 scale)
 */
float generateHueFromSeed(uint32_t bodySeed);

/**
 * @brief Generate saturation from seed
 * 
 * @param seed Seed value
 * @param offset Hash offset
 * @return Saturation value (0-1 scale, often [0.5, 1.2])
 */
float generateSaturationFromSeed(uint32_t seed, uint32_t offset = 0x18014);

/**
 * @brief Generate value/brightness from seed
 * 
 * @param seed Seed value
 * @param offset Hash offset  
 * @return Value (0-1 scale)
 */
float generateValueFromSeed(uint32_t seed, uint32_t offset = 0x82806);

/**
 * @brief Fill paint parameters for a specific species
 * 
 * Main entry point - implements the giant switch statement from FUN_18013A5A0.
 * Species types include (in hex):
 * - 0x04-0x07: Basic creatures
 * - 0x08-0x0F: Medium creatures  
 * - 0x10-0x23: Large creatures
 * - 0x24-0x40: Special variants
 * - And many more species-specific cases
 * 
 * @param creatureParams Input creature parameters with seeds
 * @param paintParams Output paint parameters to fill
 */
void fillPaintParams(const CreatureParams& creatureParams, PaintParams& paintParams);

/**
 * @brief Apply species-specific color preset
 * 
 * Some species have hardcoded color palettes that override
 * seed-generated colors.
 * 
 * @param speciesType Species ID
 * @param paintParams Paint params to modify
 * @return true if preset was applied
 */
bool applySpeciesPreset(uint32_t speciesType, PaintParams& paintParams);

/**
 * @brief Get default scale factors for a species
 * 
 * Returns the puVar1/pfVar2 values used to scale the paint params.
 * Default is (1.0, 2.16) but varies significantly by species.
 * 
 * @param speciesType Species ID
 * @param outScale1 Output X/Y scale
 * @param outScale2 Output Z scale  
 */
void getSpeciesScale(uint32_t speciesType, float& outScale1, float& outScale2);

// Species type constants (partial list from decompiled switch cases)
namespace SpeciesType {
    constexpr uint32_t BASIC_CREATURE_MIN = 0x04;
    constexpr uint32_t BASIC_CREATURE_MAX = 0x07;
    constexpr uint32_t SQUIRREL = 0x08;
    constexpr uint32_t MONKEY = 0x09;
    constexpr uint32_t FROG = 0x0A;
    constexpr uint32_t TURTLE = 0x0B;
    constexpr uint32_t SNAIL = 0x0C;
    constexpr uint32_t SLIME = 0x10;
    constexpr uint32_t SKELETON = 0x15;
    constexpr uint32_t ZOMBIE = 0x16;
    constexpr uint32_t GHOST = 0x17;
    constexpr uint32_t SPIDER = 0x18;
    constexpr uint32_t FISH_SMALL = 0x1D;
    constexpr uint32_t FISH_LARGE = 0x23;
    constexpr uint32_t DEFAULT = 0x24;
    constexpr uint32_t WOLF = 0x25;
    constexpr uint32_t DRAGON = 0x26;
    constexpr uint32_t HORSE = 0x28;
    constexpr uint32_t COW = 0x2B;
    constexpr uint32_t PIG = 0x2D;
    constexpr uint32_t CAT = 0x31;
    constexpr uint32_t DOG = 0x32;
    constexpr uint32_t BIRD_SMALL = 0x36;
    constexpr uint32_t BIRD_LARGE = 0x37;
    constexpr uint32_t RABBIT = 0x38;
    constexpr uint32_t BEE = 0x3D;
    constexpr uint32_t BEETLE = 0x3E;
    constexpr uint32_t BUTTERFLY = 0x3F;
    constexpr uint32_t INSECT_GENERIC = 0x40;
    constexpr uint32_t WORM = 0x42;
    constexpr uint32_t SNAIL_ALT = 0x43;
    constexpr uint32_t CRAB = 0x4B;
    constexpr uint32_t CROCODILE = 0x50;
    constexpr uint32_t SNAKE = 0x51;
    constexpr uint32_t LIZARD = 0x52;
    constexpr uint32_t GOLEM = 0x60;
    constexpr uint32_t ELEMENTAL = 0x61;
    constexpr uint32_t MUSHROOM = 0x62;
    constexpr uint32_t GNOME = 0x70;
    constexpr uint32_t ORC = 0x81;
    constexpr uint32_t TROLL = 0x85;
    constexpr uint32_t OGRE = 0x89;
    constexpr uint32_t GIANT = 0x96;
    constexpr uint32_t BOSS = 0x98;
    constexpr uint32_t DRAGON_ALT = 0x92;
}

// Common float constants used in species presets
namespace PaintConst {
    constexpr float DEFAULT_BASE = -6.0f;      // 0xC0C00000
    constexpr float WEIGHT_1_0 = 1.0f;         // 0x3F800000
    constexpr float WEIGHT_0_8 = 0.8f;         // 0x3FCCCCCD  
    constexpr float WEIGHT_0_5 = 0.5f;         // 0x3F000000
    constexpr float WEIGHT_0_7 = 0.7f;         // ~0.7
    constexpr float SCALE_DEFAULT = 2.16f;     // Common puVar1 scale
    constexpr float HUE_RANGE = 40.0f;         // 0x28 = 40 for modulo
    constexpr float SAT_RANGE = 25.0f;         // 0x19 = 25 for modulo
    constexpr float HUE_OFFSET = 110.0f;       // 0x6E = 110 base hue
}

} // namespace creaturegen
} // namespace plasma
