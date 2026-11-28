// generator.h - Cube World Omega creature generation
// Reverse engineered from cubeworld-avx2.dll FUN_18013a5a0 / FUN_18013a580
// Namespace: plasma::creaturegen

#pragma once
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace plasma {
namespace creaturegen {

// Body part slot size = 0x130 (304 bytes)
static constexpr size_t BODY_PART_SIZE = 0x130;
static constexpr size_t NUM_BODY_PARTS = 7;  // slots 0-6, slot 7 is special

// PaintOutput structure (252 bytes) - used by normalize() wrapper
// Created on stack in FUN_18013a580, passed to generator() then discarded
struct PaintOutput {
    uint8_t data[252];  // 0xFC bytes
};

// Body part slot within CreatureParams (0x130 = 304 bytes each)
// 7 slots at offsets: 0x00, 0x130, 0x260, 0x390, 0x4C0, 0x5F0, 0x720
struct BodyPartSlot {
    uint8_t enabled;             // +0x00: 1 = part is active
    uint8_t padding1[7];         // +0x01
    uint8_t front_indices[128];  // +0x08: voxel data indices for front
    int64_t front_count;         // +0x88: number of front voxels
    uint8_t back_indices[128];   // +0x90: voxel data indices for back
    int64_t back_count;          // +0x110: number of back voxels
    float color_r;               // +0x118: primary red
    float color_g;               // +0x11C: primary green
    float color_b;               // +0x120: primary blue
    float color2_r;              // +0x124: secondary red
    float color2_g;              // +0x128: secondary green
    float color2_b;              // +0x12C: secondary blue
};
static_assert(sizeof(BodyPartSlot) <= BODY_PART_SIZE, "BodyPartSlot exceeds slot size");

// Voxel sprite output header (at CreatureParams + 0x8A0)
struct VoxelSpriteHeader {
    uint32_t unknown0;           // +0x8A0
    uint32_t unknown1;           // +0x8A4
    uint32_t unknown2;           // +0x8A8
    uint32_t unknown3;           // +0x8AC: flags
    uint32_t height;             // +0x8A4 (reused): sprite height dimension
    uint32_t width;              // +0x8A8 (reused): sprite width dimension
    uint8_t  valid;              // +0x8AC: set to 1 when valid
    uint8_t  padding[3];         // +0x8AD-0x8AF
};

// CreatureParams structure (0x718 = 1816 bytes input, extends further for output)
// Input record passed to plasma::creaturegen::generator()
struct alignas(16) CreatureParams {
    // Body part slots (7 x 0x130 = 0x850 bytes)
    BodyPartSlot body_parts[NUM_BODY_PARTS];  // +0x000 to +0x84F
    
    uint8_t generation_needed;    // +0x850: 1 = need to generate
    uint8_t output_valid;         // +0x851: set to 0 if no parts
    uint8_t padding_852[78];      // +0x852 to +0x89F
    
    // Voxel sprite output area starts at +0x8A0
    VoxelSpriteHeader sprite_header;  // +0x8A0
    
    // Voxel RGB data follows at +0x8B0
    // Max size: 0x20001 * 3 bytes = ~384KB
    uint8_t voxel_data[0x60000];  // +0x8B0: RGB triplets
    
    // Occupancy bitmap at +0x608B0
    uint64_t occupancy_bits[0x800];  // +0x608B0: 0x4000 bytes = 128KB entries
    
    // Additional input fields that inform generation
    // These are at specific known offsets within the 0x718 input area:
    // +0x04: species_id (uint32_t, range 4..200)
    // +0x10: seed (uint64_t, used for Body RNG)
    // +0x60: body_scale (float, OUTPUT)
    // +0x68: height (float, OUTPUT)
};

// Species type enumeration (matches race table in game)
enum class SpeciesType : uint32_t {
    ELF_MALE = 0,
    ELF_FEMALE = 1,
    HUMAN_MALE = 2,
    HUMAN_FEMALE = 3,
    DWARF_MALE = 4,
    DWARF_FEMALE = 5,
    GOBLIN_MALE = 6,
    GOBLIN_FEMALE = 7,
    LIZARDMAN_MALE = 8,
    LIZARDMAN_FEMALE = 9,
    UNDEAD_MALE = 10,
    UNDEAD_FEMALE = 11,
    FROGMAN_MALE = 12,
    FROGMAN_FEMALE = 13,
    ORC_MALE = 14,
    ORC_FEMALE = 15,
    ZOMBIE = 16,
    GREEN_SLIME = 17,
    BLUE_SLIME = 18,
    PINK_SLIME = 19,
    YELLOW_SLIME = 20,
    HEDGEHOG = 21,
    HORNET = 22,
    CRAB = 23,
    BAT = 24,
    TROLL = 25,
    OGRE = 26,
    BUSH = 27,
    SNOW_BUSH = 28,
    IRON_DEPOSIT = 29,
    SILVER_DEPOSIT = 30,
    GOLD_DEPOSIT = 31,
    EMERALD_DEPOSIT = 32,
    SAPPHIRE_DEPOSIT = 33,
    RUBY_DEPOSIT = 34,
    DIAMOND_DEPOSIT = 35,
    // ... continues to ~200 species
};

// Class type for humanoid races
enum class ClassType : uint8_t {
    WARRIOR = 0,
    RANGER = 1,
    MAGE = 2,
    ROGUE = 3,
    // Additional class variants...
};

// Global lookup tables (addresses in cubeworld-avx2.dll)
// DAT_18061cdec: sprite atlas dimensions
// DAT_18061cdf0: sprite count
// DAT_18061cdf4: width
// DAT_18061cdf8: height  
// DAT_18061cdfc: voxel width lookup (256 entries, uint32_t)
// DAT_18061d1fc: voxel offset lookup (256 entries, uint32_t)
// DAT_1805dcdec: color atlas (ARGB pixels)

struct SpriteAtlasInfo {
    uint32_t atlas_dim_x;    // DAT_18061cdec
    uint32_t sprite_count;   // DAT_18061cdf0
    uint32_t cell_width;     // DAT_18061cdf4
    uint32_t cell_height;    // DAT_18061cdf8
};

// Main generator function
// Takes CreatureParams (0x718 bytes input), outputs voxel sprite data
// Corresponds to FUN_18013a5a0
void generator(CreatureParams* params, PaintOutput* paint_out);

// Normalizer wrapper
// Creates temporary PaintOutput on stack, calls generator, discards paint
// Fills computed fields (body_scale, height) in params
// Corresponds to FUN_18013a580  
void normalize(CreatureParams* params);

// Helper: compute voxel width sum for a body part's indices
uint32_t compute_width_sum(const uint8_t* indices, size_t count, 
                           const uint32_t* width_table);

// Helper: render body part to voxel buffer
void render_body_part(const BodyPartSlot& part, 
                      uint8_t* voxel_buffer,
                      uint64_t* occupancy,
                      uint32_t width, uint32_t height,
                      int32_t x_offset, int32_t y_offset,
                      const SpriteAtlasInfo& atlas,
                      const uint32_t* width_table,
                      const uint32_t* offset_table,
                      const uint32_t* color_atlas);

} // namespace creaturegen
} // namespace plasma
