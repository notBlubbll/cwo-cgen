/**
 * @file paint_params.cpp
 * @brief Cube World creature color/paint parameter system implementation
 * 
 * Reverse engineered from cubeworld-avx2.dll FUN_18013A5A0 (size 17010 bytes)
 * 
 * The original function is a massive switch statement (~200 cases) that fills
 * paint parameters based on creature species type. Each species has specific
 * color presets and uses hash-derived values from Body and Detail seeds.
 */

#include "paint_params.h"
#include <cmath>
#include <algorithm>

namespace plasma {
namespace creaturegen {

//-----------------------------------------------------------------------------
// Hash function implementation
//-----------------------------------------------------------------------------

uint32_t hashSeed(uint32_t seed, uint32_t offset) {
    // Add offset to seed
    uint32_t val = seed + offset;
    
    // First mixing step: ((val >> 16) ^ val ^ 0x3d) * 9
    val = ((val >> 16) ^ val ^ 0x3d) * 9;
    
    // Second mixing step: ((val >> 4) ^ val) * 0x27d4eb2d
    val = ((val >> 4) ^ val) * 0x27d4eb2d;
    
    // Final mixing: (val >> 15) ^ val
    val = (val >> 15) ^ val;
    
    return val;
}

float hashToFloat(uint32_t seed, uint32_t offset, uint32_t modulo) {
    uint32_t hashed = hashSeed(seed, offset);
    return static_cast<float>(hashed % modulo);
}

//-----------------------------------------------------------------------------
// Color generation from seeds
//-----------------------------------------------------------------------------

float generateHueFromSeed(uint32_t bodySeed) {
    // Pattern from FUN_1801437f0:
    // - Hash with offset 0x18077, modulo 25 (0x19), add 230 (0xE6)
    // This generates hue in range [230, 255] which wraps to [230, 255]
    // But the actual hue seems to be in [110, 150] range after processing
    
    uint32_t hashed = hashSeed(bodySeed, 0x18077);
    float hue = static_cast<float>((hashed % 25) + 230);  // 0xE6 = 230
    
    // The function also computes additional values with offsets:
    // 0x929 (2345), 0x5831 (22577) for vector operations
    
    // Convert to [0, 360] scale if needed
    return fmod(hue, 360.0f);
}

float generateSaturationFromSeed(uint32_t seed, uint32_t offset) {
    // Pattern from FUN_1801437f0:
    // Hash with offset, derive value in [20, 120] range, then scale
    
    uint32_t hash1 = hashSeed(seed, offset);
    uint32_t hash2 = hashSeed(seed, 0x82806);
    
    int base = (hash1 % 100) + 20;  // Range [20, 120]
    int addend = (hash2 % 20);      // Range [0, 20]
    
    return static_cast<float>(base + addend);
}

float generateValueFromSeed(uint32_t seed, uint32_t offset) {
    // Similar pattern - hash then modulo
    uint32_t hashed = hashSeed(seed, offset);
    
    // Value often in [0.5, 1.2] range after scaling
    float rawVal = static_cast<float>(hashed % 999) / 1000.0f;
    return rawVal * 0.7f + 0.5f;  // Scale to [0.5, 1.2]
}

//-----------------------------------------------------------------------------
// Species scale factors
//-----------------------------------------------------------------------------

void getSpeciesScale(uint32_t speciesType, float& outScale1, float& outScale2) {
    // Default values used by most species
    outScale1 = 1.0f;    // DAT_1804e1fd4 replicated
    outScale2 = 2.16f;   // pfVar2 default
    
    // Many species use DAT_1804f0350 for outScale1 and 2.16 for outScale2
    // Some species have specific overrides:
    
    switch (speciesType) {
        case 0x04: case 0x05: case 0x06: case 0x07:
            // DAT_1804f16b0, 1.5
            outScale2 = 1.5f;
            break;
            
        case 0x11: case 0x12: case 0x13: case 0x14:
            outScale2 = 0.8f;
            break;
            
        case 0x15:  // Skeleton
            outScale2 = 1.0f;
            break;
            
        case 0x17:  // Ghost
            outScale2 = 1.2f;
            break;
            
        case 0x18:  // Spider
            outScale2 = 2.16f;
            break;
            
        case 0x1D: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22: case 0x23:
            // Fish - 2.0
            outScale2 = 2.0f;
            break;
            
        case 0x25:  // Wolf
            // Uses division by DAT_1804e46ac
            break;
            
        case 0x2A:
            outScale2 = 4.0f;
            break;
            
        case 0x2D:  // Pig
            outScale2 = 1.2f;
            break;
            
        case 0x2F:
            outScale2 = 2.34f;
            break;
            
        case 0x30:
            outScale2 = 0.7f;
            break;
            
        case 0x31:  // Cat
            outScale2 = 3.23f;
            break;
            
        case 0x32:  // Dog
            outScale2 = 2.3f;
            break;
            
        case 0x38: case 0x39:  // Rabbit
            outScale2 = 1.1f;
            break;
            
        case 0x3B:
            outScale2 = 2.5f;
            break;
            
        case 0x3D:  // Bee
            outScale2 = 3.6f;
            break;
            
        case 0x40:  // Insect
            outScale2 = 1.36f;
            break;
            
        case 0x45:
            outScale2 = 1.65f;
            break;
            
        case 0x4F:
            outScale2 = 3.75f;
            break;
            
        case 0x58:
            outScale2 = 2.9f;
            break;
            
        case 0x61:  // Elemental
            outScale2 = 5.4f;
            break;
            
        case 0x70:  // Gnome
            outScale2 = 1.12f;
            break;
            
        case 0x73:
            outScale2 = 1.5f;
            break;
            
        case 0x79:
            outScale2 = 12.0f;
            break;
            
        case 0x85:  // Troll
            outScale2 = 6.0f;
            break;
            
        case 0x8F:
            outScale2 = 3.75f;
            break;
            
        case 0x96:  // Giant
            outScale2 = 6.12f;
            break;
            
        case 0x98:  // Boss
            outScale2 = 2.72f;
            break;
            
        default:
            outScale2 = 2.16f;
            break;
    }
}

//-----------------------------------------------------------------------------
// Species preset application
//-----------------------------------------------------------------------------

bool applySpeciesPreset(uint32_t speciesType, PaintParams& paintParams) {
    // Many species have hardcoded color values loaded from DAT_ constants
    // This function handles the most common presets
    
    switch (speciesType) {
        case 0x08: case 0x09:  // Squirrel, Monkey
            // Modify slot 5 with DAT_1804f16a0 additions
            // *(float *)(param_2 + 0xe4) += some_value
            return true;
            
        case 0x0E: case 0x0F:
            // Set specific weights
            // *(float *)(param_2 + 0xec) = 0x3f666666 (0.9)
            // *(float *)(param_2 + 0x1f) = 0x3f99999a (1.2)
            paintParams.hueWeight = 0.9f;
            return true;
            
        case 0x10:  // Slime
            // Special slime coloring
            paintParams.baseValue = -3.0f;  // Different base
            return true;
            
        case 0x15:  // Skeleton
            // Bone coloring - low saturation
            paintParams.colorSlots[0].set(45.0f, 0.1f, 0.9f, 0.0f);
            paintParams.colorSlots[1].set(40.0f, 0.1f, 0.85f, 0.0f);
            return true;
            
        case 0x16:  // Zombie  
            // Green/gray tones
            paintParams.colorSlots[0].set(100.0f, 0.4f, 0.5f, 0.0f);
            paintParams.colorSlots[1].set(90.0f, 0.3f, 0.4f, 0.0f);
            return true;
            
        case 0x17:  // Ghost
            // Pale blue, translucent
            paintParams.colorSlots[0].set(200.0f, 0.2f, 0.9f, 0.5f);
            paintParams.colorSlots[1].set(210.0f, 0.15f, 0.95f, 0.5f);
            return true;
            
        case 0x26: case 0x92:  // Dragon
            // Dragon uses specific DAT values for epic coloring
            paintParams.colorSlots[0].set(0.0f, 0.9f, 0.8f, 0.0f);
            paintParams.colorSlots[1].set(30.0f, 0.85f, 0.75f, 0.0f);
            return true;
            
        case 0x62:  // Mushroom
            // Fungal colors
            paintParams.colorSlots[0].set(30.0f, 0.7f, 0.6f, 0.0f);
            paintParams.colorSlots[1].set(350.0f, 0.6f, 0.5f, 0.0f);
            return true;
            
        default:
            return false;  // No preset, use seed-generated
    }
}

//-----------------------------------------------------------------------------
// Main paint params fill function
//-----------------------------------------------------------------------------

void fillPaintParams(const CreatureParams& creatureParams, PaintParams& paintParams) {
    // Reset to defaults first
    paintParams.reset();
    
    // Set base value (-6.0f = 0xC0C00000)
    paintParams.baseValue = PaintConst::DEFAULT_BASE;
    
    // Check if species type is in valid range
    uint32_t speciesType = creatureParams.speciesType;
    
    // The original uses: if (0xc4 < *(int *)(param_1 + 4) - 4U) goto default;
    // This means species types 4..200 (0xC4 = 196 + 4 = 200) are handled
    
    if (speciesType < 4 || speciesType > 200) {
        // Default case - use standard scaling
        float scale1, scale2;
        getSpeciesScale(0x24, scale1, scale2);  // Default species
        return;
    }
    
    // Try to apply species-specific preset first
    if (applySpeciesPreset(speciesType, paintParams)) {
        // Preset applied, may still need to generate some values from seeds
    }
    
    // Generate colors from body seed
    uint32_t bodySeed = creatureParams.bodySeed;
    
    // Primary hue generation (similar to FUN_1801437f0 pattern)
    // Uses offsets 0x929, 0x5831, etc.
    float hue1 = hashToFloat(bodySeed, 0x929, 40) + 110.0f;   // [110, 150]
    float hue2 = hashToFloat(bodySeed, 0x5831, 40) + 110.0f;
    
    // Saturation from different offset
    float sat = generateValueFromSeed(bodySeed, 0x18077);
    
    // Apply to primary slots
    paintParams.colorSlots[0].data[0] = hue1;
    paintParams.colorSlots[0].data[1] = sat;
    paintParams.colorSlots[0].data[2] = 0.8f;  // Default value
    
    paintParams.colorSlots[1].data[0] = hue2;
    paintParams.colorSlots[1].data[1] = sat * 0.9f;
    paintParams.colorSlots[1].data[2] = 0.75f;
    
    // Detail seed affects secondary/pattern colors
    uint32_t detailSeed = creatureParams.detailSeed;
    
    // Pattern colors from detail seed
    float detailHue1 = hashToFloat(detailSeed, 0x120f2c2a, 20) + 
                       hashToFloat(detailSeed, 0x18014, 100) + 20.0f;
    float detailHue2 = hashToFloat(detailSeed, 0x1eebe6e, 20) + 
                       hashToFloat(detailSeed, 0x18014, 100) + 20.0f;
    
    paintParams.colorSlots[2].data[0] = detailHue1;
    paintParams.colorSlots[2].data[1] = sat * 0.7f;
    paintParams.colorSlots[2].data[2] = 0.7f;
    
    paintParams.colorSlots[3].data[0] = detailHue2;
    paintParams.colorSlots[3].data[1] = sat * 0.65f;
    paintParams.colorSlots[3].data[2] = 0.65f;
    
    // Apply species-specific scale
    float scale1, scale2;
    getSpeciesScale(speciesType, scale1, scale2);
    
    // Some species types have special seed-based calculations
    // Pattern from case 0x7f/0x80 and others:
    switch (speciesType) {
        case 0x7f: case 0x80: {
            // Uses detailSeed + 0x12daf offset
            uint32_t hash = hashSeed(creatureParams.detailSeed, 0x12daf);
            float derived = (static_cast<float>(hash % 1000) / 1000.0f) * 0.5f + 0.5f;
            // Scale by derived value
            paintParams.colorSlots[0].data[0] *= derived;
            paintParams.colorSlots[0].data[1] *= derived;
            break;
        }
        
        case 0x8c: {
            // Uses detailSeed + 0x12daf, different formula
            uint32_t hash = hashSeed(creatureParams.detailSeed, 0x12daf);
            float fVar9 = static_cast<float>(hash % 1000) / 1000.0f + 0.45f;  // ~DAT_1804e45cc
            float fVar117 = fVar9 * 0.6f;  // ~DAT_1804f0a40
            // Store derived values back (would go to param_1 + 0x60/0x64/0x68)
            break;
        }
        
        case 0x8e: {
            // Another variant with different scaling
            uint32_t hash = hashSeed(creatureParams.detailSeed, 0x12daf);
            float fVar9 = (static_cast<float>(hash % 1000) / 1000.0f) * 0.5f + 0.4f;
            float fVar117 = fVar9 * 0.6f;
            break;
        }
        
        default:
            break;
    }
    
    // Handle division scaling for certain species (LAB_18013e515)
    // Pattern: *puVar1 = *puVar1 / DAT_1804e46ac; *pfVar2 = *pfVar2 / DAT_1804e46ac;
    // DAT_1804e46ac appears to be ~1.0 or a normalization constant
    
    // Set final weights
    paintParams.finalWeight = 1.0f;  // DAT_1804e1290
}

//-----------------------------------------------------------------------------
// Color utility functions  
//-----------------------------------------------------------------------------

namespace {

// Convert HSV to RGB (helper for preview/debug)
void hsvToRgb(float h, float s, float v, float& r, float& g, float& b) {
    if (s <= 0.0f) {
        r = g = b = v;
        return;
    }
    
    h = fmod(h, 360.0f) / 60.0f;
    int i = static_cast<int>(h);
    float f = h - i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));
    
    switch (i) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        default: r = v; g = p; b = q; break;
    }
}

// Lerp between two color slots
void lerpColorSlots(const ColorSlot& a, const ColorSlot& b, float t, ColorSlot& out) {
    for (int i = 0; i < 8; i++) {
        out.data[i] = a.data[i] + (b.data[i] - a.data[i]) * t;
    }
}

} // anonymous namespace

} // namespace creaturegen
} // namespace plasma
