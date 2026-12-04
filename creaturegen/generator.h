// generator.h - Cube World Omega creature generation
//
// STATUS OF THIS FILE vs THE REAL 0.2.5 BINARY (verified 2026-12-03, SHA256 574fe21b...):
//   * The addresses in the old header comment (FUN_18013a5a0 / FUN_18013a580) are
//     0.2.1-era. In 0.2.5 both addresses fall INSIDE FUN_1801362e0 (size 18340),
//     which is not the creature generator.
//   * The REAL 0.2.5 pipeline is per-part, not a 7-slot voxel blit:
//       FUN_1803b8890  plasma::sprite_manager::resolve_creature_sprite
//                      (sprite_handle&, creaturegen::part, creature_state const&, pool&)
//         -> FUN_180145690  closure factory: std::function<void(plasma::sprite&)>
//                            keyed on (species, part, bodySeed, detailSeed, variant)
//         -> the closure paints ONE part sprite of 0x640C0 bytes
//         -> results cached in a 0x400-entry LRU (0x30-byte records)
//       FUN_180140e60  builds the 252-byte paint/transform params + entity scale
//                      (see paint_params.h). 0x180140E40 is a thin wrapper of it.
//   * The BodyPartSlot / PaintOutput / VoxelSpriteHeader structs below are
//     therefore NOT binary-accurate; they are kept only so existing code that
//     includes this header keeps compiling. Treat them as an abstract output
//   representation, not as the game's memory layout.
//   * What IS verified in this file: nothing in the rendering path below.

#pragma once
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace plasma {
namespace creaturegen {

// Body part slot size = 0x130 (304 bytes)
static constexpr size_t BODY_PART_SIZE = 0x130;
static constexpr size_t NUM_BODY_PARTS = 7;  // slots 0-6, slot 7 is special

// PaintOutput structure (252 bytes) - ABSTRACT output buffer.
// NOTE: 252 (0xFC) is the real size of the paint/transform parameter struct that
// FUN_180140e60 writes (offsets +0x00..+0xFB), but that struct holds colour and
// scale parameters, NOT voxel data. It is documented in paint_params.h.
struct PaintOutput {
    uint8_t data[252];  // 0xFC bytes
};

// Body part slot within GenerationBuffer (0x130 = 304 bytes each)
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

// Voxel sprite output header (at GenerationBuffer +0x8A0) - ABSTRACT layout; NOT from the binary.
// The overlapping / "reused" fields below are unfounded: the real 0.2.5 part sprite is one
// 0x640C0-byte record whose header layout has not been reverse-engineered. Do not cite these offsets.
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

// GenerationBuffer structure (0x718 = 1816 bytes input, extends further for output)
// ABSTRACT input/output record (see status block at top of file).
struct alignas(16) GenerationBuffer {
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
    //
    // CORRECTION (0.2.5, verified 2026-12-03 against FUN_180140e60): the real
    // "form" record read by the paint/transform builder uses these offsets:
    //   +0x04  uint32 species_id   (range-checked as 0xc6 < species-4 -> default)
    //   +0x0c  uint32 body_seed    (all seed rolls: +0x2655/+0x1656a09/+0x3a0d2/
    //                              +0xc3ae scale mods, +0x12daf size variation)
    //   +0x60  float  width  (x,y pair; OUTPUT, capped <= 8.0 after each flag stage)
    //   +0x68  float  height (OUTPUT)
    //   +0x78  uint32 flags  (0x04000000 enhanced x1.5, 0x40100000 elite x1.25,
    //                        0x08000000 large x7.0)
    // The "+0x10 seed (uint64)" claim above is NOT what the 0.2.5 binary reads.
};

// ---------------------------------------------------------------------------
// SpeciesId: the 203 catalog species (0..202) in the real 0.2.5 binary.
// Names verified 203/203 against creature_models.json (field "n").
// NOTE: the enum that previously stood here ("SpeciesType", ELF_MALE = 0,
// GREEN_SLIME = 17, ..., "// continues to ~200") was a mislabeled partial copy
// with invented values and has been removed. Use creaturegen::SpeciesId from
// species_dispatch.h for the authoritative list.
// ---------------------------------------------------------------------------

// Global lookup tables (addresses in cubeworld-avx2.dll)
// DAT_18061cdec: sprite atlas dimensions
// DAT_18061cdf0: sprite count
// DAT_18061cdf4: width
// DAT_18061cdf8: height  
// DAT_18061cdfc: voxel width lookup (256 entries, uint32_t)
// DAT_18061d1fc: voxel offset lookup (256 entries, uint32_t)
// DAT_1805dcdec: color atlas (ARGB pixels)
// UNVERIFIED for 0.2.5: these DAT_ addresses come from the 0.2.1-era analysis and
// were not re-anchored. Nothing below has been matched to the real binary.

struct SpriteAtlasInfo {
    uint32_t atlas_dim_x;    // DAT_18061cdec
    uint32_t sprite_count;   // DAT_18061cdf0
    uint32_t cell_width;     // DAT_18061cdf4
    uint32_t cell_height;    // DAT_18061cdf8
};

// Main generator function (ABSTRACT output pipeline; see the status block at the
// top of this file). Corresponds to no single function in the real 0.2.5 binary --
// the real per-part painter is FUN_180145690 + the closure it returns.
void generator(GenerationBuffer* params, PaintOutput* paint_out);

// Normalizer wrapper (same caveat as generator()).
void normalize(GenerationBuffer* params);

// Load the game-data tables required by generator(). Not part of the binary;
// provided so the abstract pipeline can be driven with real data.
void init_tables(const SpriteAtlasInfo& atlas,
                 const uint32_t* width_table,
                 const uint32_t* offset_table,
                 const uint32_t* color_atlas);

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
