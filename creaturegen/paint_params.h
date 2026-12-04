/**
 * @file paint_params.h
 * @brief Cube World creature paint / transform parameters (the 252-byte struct)
 *
 * VERIFIED 2026-12-03 against the REAL 0.2.5 binary (SHA256 574fe21b...):
 * the builder is FUN_180140e60(form, out) -- VA 0x180140e60, size 18479 --
 * which writes exactly 252 bytes (offsets +0x00..+0xFB) and then fills the
 * form's width/height (+0x60/+0x68) from the species switch.
 *
 *   form fields read:  +0x04 uint32 species   +0x0c uint32 body_seed   +0x78 uint32 flags
 *
 * Initialisation performed by FUN_180140e60 BEFORE the species switch
 * (verbatim from the decompile):
 * @code
 *   *(undefined4 *)param_2 = 0xc0c00000;                 // +0x00  = -6.0f
 *   *(undefined8 *)((longlong)param_2 + 4) = 0;          // +0x04..+0x0B = 0
 *   *(undefined8 *)((longlong)param_2 + 0xc) = 0;       // +0x0C..+0x13 = 0
 *   *(undefined4 *)((longlong)param_2 + 0x14) = 0;     // +0x14..+0x17 = 0
 *   param_2[3] = DAT_18050a530;                         // +0x18 u64 = {1.0f, 6.0f}
 *   param_2[4] = 0;  param_2[5] = 0;                    // +0x20, +0x28 = 0
 *   *(undefined4 *)(param_2 + 6) = 0;                   // +0x30 = 0
 *   +0x34..+0xF3 = 6 x 32 bytes copied from 0x18050a540 (see DEFAULT_COLOUR_SLOTS)
 *   *(undefined8 *)((longlong)param_2 + 0xf4) = {1.0f, 1.0f};   // +0xF4, +0xF8
 *   form+0x60 = {DAT_1804fbfd4 x2} (= 0.8f, 0.8f);  form+0x68 = 0x3fe66666 (1.8f)
 * @endcode
 * After the switch, every species path ends by applying the three size flags
 * (0x04000000 x1.5, 0x40100000 x1.25, 0x08000000 x7.0, each capped to width
 * <= 8.0) and then four body-seed scale modulations (see creature_size.h and
 * the constants below).
 *
 * The previous version of this header described a "~256 byte" struct with
 * HSV colour slots and hue/sat/val weights. Those field names were guesses;
 * the offsets below are the binary's.
 */

#pragma once

#include <cstdint>
#include <cstddef>   // offsetof

namespace plasma {
namespace creaturegen {

/**
 * @brief One 32-byte colour slot (8 floats) as stored by the binary.
 *
 * The game treats these as 4-lane float vectors (vmovlps/vblendvps), not as
 * HSV triplets. Values are consumed by the painters as channel bases and
 * blend parameters; their per-species meaning is set in FUN_180140e60's switch.
 */
struct ColorSlot {
    float data[8] = {0};

    void set(float a, float b, float c, float d = 0.0f) {
        data[0] = a; data[1] = b; data[2] = c; data[3] = d;
    }
};

/**
 * @brief The 252-byte paint / transform parameter struct written by FUN_180140e60.
 *
 *  +0x00  float   baseValue        default -6.0f (0xC0C00000); several species
 *                                  overwrite it (e.g. 0x10 -> DAT_18050a670 = -6.0f,
 *                                  0x15 -> DAT_1804fecc0 = -4.0f, 0xc4 -> -8.0f)
 *  +0x04  uint8[20]  zeroed on init (species paths store floats/ints here:
 *                                  e.g. 0x10 -> +0x08 = 90.0f, +0x10 = -90.0f)
 *  +0x18  float   v18 = 1.0f      (u64 load DAT_18050a530)
 *  +0x1c  float   v1c = 6.0f
 *  +0x20  uint64  0
 *  +0x28  uint64  0
 *  +0x30  uint32  0
 *  +0x34  ColorSlot colourSlots[6]   default copied from 0x18050a540
 *  +0xF4  float   1.0f
 *  +0xF8  float   1.0f
 *
 * Offsets that species paths write frequently (all verified in the decompile):
 *  +0x34 (slot0 ch0), +0x5c, +0x6c, +0x7c, +0x8c, +0xa4, +0xc4, +0xcc, +0xdc,
 *  +0xe4, +0xec, +0xe0 (= param_2[0x1c]), +0xa0 (= param_2[0x14]).
 *  `param_2` is an undefined8* in the decompile, so param_2[N] means byte
 *  offset 8*N; e.g. param_2 + 0x18 = +0xC0, param_2 + 0x1f = +0xF8.
 */
struct PaintParams {
    static constexpr size_t SIZE = 252;

    float    baseValue = -6.0f;          // +0x00
    uint8_t  baseParams[20] = {0};       // +0x04..+0x17
    float    v18 = 1.0f;                 // +0x18
    float    v1c = 6.0f;                 // +0x1C
    // +0x20 and +0x28 are written as 64-bit zero stores in the binary. They are kept as
    // pairs of uint32_t (not uint64_t) so the struct alignment stays 4 and sizeof stays 252
    // exactly like the binary's record; the byte contents are identical (all zero).
    uint32_t reserved20_lo = 0;         // +0x20
    uint32_t reserved20_hi = 0;         // +0x24
    uint32_t reserved28_lo = 0;         // +0x28
    uint32_t reserved28_hi = 0;         // +0x2C
    uint32_t reserved30 = 0;             // +0x30

    ColorSlot colourSlots[6];             // +0x34 .. +0xF3 (plain array: no extra padding)

    float    weightF4 = 1.0f;           // +0xF4  (DAT_1804fb290)
    float    weightF8 = 1.0f;           // +0xF8

    // Reset to the binary's initial state (FUN_180140e60 prologue).
    void reset();
};

static_assert(sizeof(PaintParams) == PaintParams::SIZE, "PaintParams must be exactly 252 bytes");
static_assert(offsetof(PaintParams, baseValue)    == 0x00 && offsetof(PaintParams, baseParams) == 0x04 &&
              offsetof(PaintParams, v18)          == 0x18 && offsetof(PaintParams, v1c)        == 0x1C &&
              offsetof(PaintParams, reserved20_lo) == 0x20 && offsetof(PaintParams, reserved28_lo) == 0x28 &&
              offsetof(PaintParams, reserved30)   == 0x30 && offsetof(PaintParams, colourSlots) == 0x34 &&
              offsetof(PaintParams, weightF4)     == 0xF4 && offsetof(PaintParams, weightF8)   == 0xF8,
              "PaintParams field offsets must match the binary (FUN_180140e60)");

// Default colour-slot contents copied from 0x18050a540 in the real binary.
extern const ColorSlot DEFAULT_COLOUR_SLOTS[6];

/**
 * @brief Input record ("form") fields that FUN_180140e60 reads.
 *
 * VERIFIED offsets in the real 0.2.5 build (decompile of FUN_180140e60):
 *   +0x04  uint32 species     switch key; range-checked as 0xc6 < (species-4)
 *   +0x0c  uint32 bodySeed    every seed roll uses this field
 *   +0x78  uint32 flags       size flags (see FLAG_* below)
 * Output written back into the same record:
 *   +0x60  float width  (x and y lanes; DAT_1804fbfd4 = 0.8f default)
 *   +0x68  float height (0x3fe66666 = 1.8f default)
 * The detail seed is NOT read by FUN_180140e60 (it is consumed by the painters).
 */
struct CreatureParams {
    uint32_t speciesType = 0;   // +0x04
    uint32_t bodySeed = 0;      // +0x0c
    uint32_t flags = 0;         // +0x78
};

// Size flags applied by FUN_180140e60 after the species switch (verbatim):
//   0x04000000 -> * DAT_1804fe5d4 (1.5f)   LAB_1801453c6
//   0x40100000 -> * DAT_1804fe5ac (1.25f)  LAB_180145419  (either or both bits, once)
//   0x08000000 -> * DAT_1804fe648 (7.0f)
// After EACH stage: if width > DAT_1804fe5f0 (8.0f), scale both by 8.0f / width.
constexpr uint32_t FLAG_ENHANCED = 0x04000000u;
constexpr uint32_t FLAG_ELITE    = 0x40100000u;
constexpr uint32_t FLAG_LARGE    = 0x08000000u;

// Body-seed scale modulations applied at the very end of FUN_180140e60
// (0x1801454d1..0x18014562c). Each is:
//   m = ((float)(appearance_hash(bodySeed + salt) % 1000) / 999.0f) * 0.1f + 0.95f
// (DAT_18050ae90 = 999.0f, DAT_1804fe518 = 0.1f, DAT_180502304 = 0.95f)
//   0x002655   -> params +0xEC *= m                      (head)
//   0x1656A09 -> params +0x18 and +0x34 *= m              (hands)
//   0x0003A0D2 -> params +0xDC *= m                       (body)
//   0x0000C3AE -> params +0x50 and +0x68 *= m             (feet)
// NOTE: `params +0x18` is written through `param_2 + 3` (a float store at +0x18).
constexpr uint32_t SALT_SCALE_HEAD  = 0x00002655u;
constexpr uint32_t SALT_SCALE_HANDS = 0x1656A09u;
constexpr uint32_t SALT_SCALE_BODY  = 0x0003A0D2u;
constexpr uint32_t SALT_SCALE_FEET  = 0x0000C3AEu;

constexpr float SCALE_MOD_DIV = 999.0f;   // DAT_18050ae90
constexpr float SCALE_MOD_AMP = 0.1f;     // DAT_1804fe518
constexpr float SCALE_MOD_BASE = 0.95f;   // DAT_180502304
constexpr float WIDTH_CAP = 8.0f;         // DAT_1804fe5f0

/**
 * @brief The appearance hash, exactly as used by FUN_180140e60.
 *
 * Pattern: ((x >> 16) ^ x ^ 0x3d) * 9, then ((x >> 4) ^ x) * 0x27d4eb2d,
 * then (x >> 15) ^ x. All 32-bit wrapping. VERIFIED against raw disassembly
 * (0x1801454d1..0x180145503). This is the same function as
 * cwo::creaturegen::appearance_hash in prng.h.
 */
uint32_t hashSeed(uint32_t seed, uint32_t offset = 0);

/**
 * @brief scale_mod(bodySeed, salt) = 0.95 + (hash(bodySeed + salt) % 1000) / 999 * 0.1
 */
float scale_modulation(uint32_t bodySeed, uint32_t salt);

/**
 * @brief Apply the three size-flag stages to (width, height), capping width at 8.0
 *        after each stage. This is the exact tail of FUN_180140e60.
 */
void apply_size_flags(float& width, float& height, uint32_t flags);

/**
 * @brief Build the paint/transform parameter struct exactly like FUN_180140e60:
 *        prologue defaults -> species colour writes -> species width/height ->
 *        size flags -> scale modulations.
 *
 * The per-species colour writes are the kColourWrites table in paint_params.cpp.
 * Every entry was recovered from the live 0.2.5 DLL and checked byte-exact
 * (see the 2026-12-04 findings). A write that could not be made exact is not
 * in the table. Species whose width/height depend on the body seed (127, 128,
 * 140, 142) use the verified formulas; all other species take their values
 * from creature_size.h, which was verified bit-exact (10,962/10,962) against
 * the live DLL.
 *
 * @param species   +0x04
 * @param bodySeed  +0x0c
 * @param flags     +0x78
 * @param out       the 252-byte struct
 * @return the resulting entity size (width, height)
 */
struct EntitySize { float width; float height; };
EntitySize build_paint_params(uint32_t species, uint32_t bodySeed, uint32_t flags,
                             PaintParams& out);

} // namespace creaturegen
} // namespace plasma
