/**
 * @file prng.h
 * @brief Cube World creature generation PRNG/hash functions
 *
 * Reverse-engineered from the real 0.2.5 build of cubeworld-avx2.dll
 * (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17,
 * image base 0x180000000). Verified 2026-12-03 against raw disassembly of
 * FUN_180140e60 (tail 0x1801454d1..0x180145503) and the closure factory
 * FUN_180145690. Earlier citations to FUN_18013f350 / FUN_18044ed00 are
 * 0.2.1-era addresses and do not name these functions in 0.2.5.
 *
 * Creature generation uses TWO distinct hash forms (see noise_mix()):
 *   1. appearance_hash  - "seed -> choice" hash (colors, structure rolls,
 *      size variation). 0x3d / *9 / 0x27d4eb2d form.
 *   2. noise_mix        - per-voxel brightness noise on a coordinate state
 *      (0x165667b1 / 0x27d4eb2f / 0x26254a26 strides). 0x4bf19f61 form.
 * The port previously only had form 1.
 *
 * Key constants:
 *   - 0x3d (61)        : XOR constant in mix step          (DAT_1805019e0)
 *   - 9               : Multiply constant in first mix     (LEA [R8+R8*8])
 *   - 0x27d4eb2d      : Finalizer constant                 (DAT_1805019e4)
 *   - 0x165667b1      : Position hash X multiplier
 *   - 0x27d4eb2f      : Position hash Y multiplier
 *   - 0x26254a26      : Position hash Z multiplier (3D)
 *   - 0x4bf19f61      : Noise mixer / position-hash second multiplier
 */

#ifndef CREATUREGEN_PRNG_H
#define CREATUREGEN_PRNG_H

#include <cstdint>

namespace cwo {
namespace creaturegen {

//==============================================================================
// Core Hash Functions
//==============================================================================

/**
 * @brief Primary appearance hash - "seed -> choice" hash
 *
 * This is the hash used for every seed-driven roll in creature generation
 * (colors, structure variants, size variation). Pattern: mix high/low bits,
 * multiply, shift-xor cascade. All arithmetic is 32-bit wrapping.
 *
 * VERIFIED 2026-12-03 against raw disassembly of the real 0.2.5 build
 * (FUN_180140e60, head-scale roll at 0x1801454d1; same leaf inlined at
 * 0x180145554 / 0x1801455c2 / 0x18014562c and in FUN_180145690 case 0x19):
 * @code
 *   1801454d1  MOV  EAX,0x2655                       ; salt
 *   1801454d6  ADD  EAX,[RCX+0xc]                   ; x = bodySeed + salt
 *   1801454dc  SHR  R8D,0x10                        ; x >> 16
 *   1801454e0  XOR  R8D,EAX                         ; ^ x
 *   1801454e3  XOR  R8D,0x3d                        ; ^ 0x3d
 *   1801454e7  LEA  EAX,[R8+R8*8]                   ; * 9  (32-bit wrap)
 *   1801454ee  SHR  R8D,0x4                         ; (x >> 4)
 *   1801454f2  XOR  R8D,EAX                         ; ^ x
 *   1801454f5  IMUL EAX,R8D,0x27d4eb2d              ; (32-bit wrap)
 *   1801454ff  SHR  R8D,0xf                         ; (x >> 15)
 *   180145503  XOR  R8D,EAX                         ; ^ x
 *   180145506  IMUL RAX,R8,0x10624dd3 ; SHR RAX,0x26 ... ; unsigned % 1000
 * @endcode
 * There is NO leading `x ^= x >> 13` / `* 0x4bf19f61` step in this hash.
 *
 * @param x Input seed value
 * @return Hashed 32-bit value
 */
inline constexpr uint32_t appearance_hash(uint32_t x) noexcept {
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}

/**
 * @brief Salted appearance hash - combines seed with part_salt before hashing
 *
 * Most common usage pattern in creaturegen. Adds a salt to the seed,
 * then applies appearance_hash. The salt is added with 32-bit wrapping
 * addition (ADD EAX,[RCX+0xc]) BEFORE the first shift.
 *
 * VERIFIED: e.g. foot painter FUN_180451b50 computes
 * `((hash(footSeed+0..2) % 0x50) + 0x50) * 0.5` and
 * `((hash(footSeed+3..5) % 0x50) + 0x50) * 0.5` (upper / sole colors).
 *
 * @param seed Base seed (typically Body + Detail combined)
 * @param salt Part-specific salt (0, 1, 2, ... or larger magic values)
 * @return Hashed 32-bit value
 */
inline constexpr uint32_t appearance_hash_salted(uint32_t seed, uint32_t salt) noexcept {
    uint32_t x = seed + salt;
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}

/**
 * @brief Position-based hash for terrain/zone coordinates
 *
 * Used for generating zone-consistent features based on world position.
 * Different constants than the appearance hash.
 *
 * VERIFIED 2026-12-04 against the real 0.2.5 build in FUN_1800fd5b0
 * (world/zone material lookup, decompiled lines 212-214):
 * @code
 *   uVar25 = (param_7 >> 6) * 0x27d4eb2f + (param_6 >> 6) * 0x165667b1;
 *   uVar25 = (uVar25 >> 0xd ^ uVar25) * 0x4bf19f61;
 * @endcode
 * Callers typically apply noise_mix() to the returned state before using it
 * (e.g. `(noise_mix(position_hash(x,y)) % 100000)` in the same function).
 *
 * @param x World X coordinate
 * @param y World Y coordinate
 * @return Position hash intermediate state (apply noise_mix() for final value)
 */
inline constexpr uint32_t position_hash(uint32_t x, uint32_t y) noexcept {
    uint32_t h = (y >> 6) * 0x27d4eb2f + (x >> 6) * 0x165667b1;
    h = ((h >> 13) ^ h) * 0x4bf19f61;
    return h;
}

/**
 * @brief Per-voxel noise mixer (the SECOND creaturegen hash form)
 *
 * VERIFIED 2026-12-03 from decompile of the real 0.2.5 torso painter
 * FUN_180466260 (elf/human body, called with bodySeed + 0xea). Every
 * per-voxel brightness term is computed as:
 * @code
 *   uVar21 = (uVar18 + 0xb3b56bb4 >> 0xd ^ uVar18 + 0xb3b56bb4) * 0x4bf19f61;
 *   fVar86 = fVar85 + fVar61 * (float)((uVar21 >> 0x10 ^ uVar21) % 999) * fVar62;
 * @endcode
 * where uVar18 is a per-voxel coordinate state advanced by 0x165667b1 per
 * step (vpsrld/vpxor/vpmulld lane-strided variants also exist). This is the
 * same `mix()` form the sibling tgen project verified for terrain.
 * It is NOT a leading step of appearance_hash; the two forms are used
 * side-by-side in the same painter for different purposes.
 *
 * @param s Coordinate / state value
 * @return Mixed 32-bit value
 */
inline constexpr uint32_t noise_mix(uint32_t s) noexcept {
    uint32_t h = ((s >> 13) ^ s) * 0x4bf19f61;
    return (h >> 16) ^ h;
}

/**
 * @brief Per-voxel brightness noise, the exact form used by painters
 *
 * VERIFIED 2026-12-04 from the real 0.2.5 build (torso painter
 * FUN_180466260 and colour primitive FUN_180438a80). The pattern is:
 * @code
 *   n = noise_mix(coord + salt) % 999;
 *   brightness = base + (float)n * scale_a * scale_b;
 * @endcode
 * The most common colour-primitive scales are 0.001 and 0.1, giving a
 * [0.001*0, 0.001*0.1*998] = [0, ~0.0998] perturbation on top of the base.
 * Other painters fold an amplitude into scale_a/scale_b (e.g. fVar61*fVar62
 * in FUN_180466260). The `% 999` step is exact and universal.
 *
 * @param coord Per-voxel coordinate state
 * @param salt  Additive salt (e.g. 0xb3b56bb4, 0xd9dab5da, 0x676ad768, ...)
 * @param base  Base brightness
 * @param scale_a First multiplicative scale (e.g. 0.001)
 * @param scale_b Second multiplicative scale (e.g. 0.1)
 * @return brightness contribution
 */
inline constexpr float noise_brightness(uint32_t coord, uint32_t salt,
                                        float base, float scale_a, float scale_b) noexcept {
    uint32_t n = noise_mix(coord + salt) % 999u;
    return base + static_cast<float>(n) * scale_a * scale_b;
}

/**
 * @brief Extended position hash with Z coordinate
 *
 * VERIFIED 2026-12-04 from the real 0.2.5 build. The colour/brightness
 * primitive (e.g. FUN_180438a80 and the helper cited as FUN_180483da0)
 * computes the 3D noise state as:
 * @code
 *   uVar = param_z * 0x26254a26 + param_y * 0x27d4eb2f + param_x * 0x165667b1;
 *   uVar = (uVar >> 0xd ^ uVar) * 0x4bf19f61;
 * @endcode
 * As with position_hash(), this returns the intermediate state; apply
 * noise_mix() to obtain the final 32-bit hash value used by painters.
 *
 * @param x World X coordinate
 * @param y World Y coordinate
 * @param z World Z coordinate (height)
 * @return 3D position hash intermediate state
 */
inline constexpr uint32_t position_hash_3d(uint32_t x, uint32_t y, uint32_t z) noexcept {
    uint32_t s = z * 0x26254a26 + y * 0x27d4eb2f + x * 0x165667b1;
    return ((s >> 13) ^ s) * 0x4bf19f61;
}

//==============================================================================
// Seed Combination Functions
//==============================================================================

/**
 * @brief Combine Body and Detail seeds for creature appearance
 *
 * The game typically uses simple addition to combine seeds.
 * Additional part salts are added in subsequent hash calls.
 *
 * @param body_seed Creature body seed (from spawn or player creation)
 * @param detail_seed Creature detail seed
 * @return Combined seed for appearance_hash_salted calls
 */
inline constexpr uint32_t combine_seeds(uint32_t body_seed, uint32_t detail_seed) noexcept {
    return body_seed + detail_seed;
}

/**
 * @brief Generate a ranged value from hash output
 *
 * Common pattern: hash % modulo to get a value in [0, modulo)
 *
 * @param hash The hash output
 * @param modulo Upper bound (exclusive)
 * @return Value in range [0, modulo)
 */
inline constexpr uint32_t hash_to_range(uint32_t hash, uint32_t modulo) noexcept {
    return hash % modulo;
}

/**
 * @brief Generate a ranged value with offset
 *
 * Pattern: (hash % range) + offset to get value in [offset, offset+range)
 *
 * @param hash The hash output
 * @param range Size of range
 * @param offset Starting offset
 * @return Value in range [offset, offset+range)
 */
inline constexpr uint32_t hash_to_offset_range(uint32_t hash, uint32_t range, uint32_t offset) noexcept {
    return (hash % range) + offset;
}

//==============================================================================
// Part Salt Constants
//==============================================================================

/**
 * Part-specific salts discovered in creaturegen region.
 * These modify the base seed to produce different results for each body part.
 *
 * Usage: appearance_hash_salted(combined_seed, SALT_xxx)
 */
namespace salt {

// Sequential salts (most common)
constexpr uint32_t PART_0  = 0;
constexpr uint32_t PART_1  = 1;
constexpr uint32_t PART_2  = 2;   // Very common - dimensions, colors
constexpr uint32_t PART_3  = 3;   // Colors, features
constexpr uint32_t PART_4  = 4;   // Colors, saturation
constexpr uint32_t PART_5  = 5;   // Colors, brightness
constexpr uint32_t PART_6  = 6;   // Size variations
constexpr uint32_t PART_7  = 7;   // Noise seeds
constexpr uint32_t PART_8  = 8;   // Noise seeds
constexpr uint32_t PART_9  = 9;   // Noise seeds
constexpr uint32_t PART_10 = 10;  // Noise seeds
constexpr uint32_t PART_11 = 11;  // Ring count

// Magic salts (larger values, specific purposes)
constexpr uint32_t SPRITE_ID       = 0xea;     // 234 - Sprite/icon selection
constexpr uint32_t VARIANT_A       = 0xc823;   // 51235 - Variant selection
constexpr uint32_t VARIANT_B       = 0x13af;   // 5039 - Alternate variant
constexpr uint32_t VARIANT_C       = 0x2668;   // 9832 - Third variant
constexpr uint32_t DECORATION      = 0x26d2;   // 9938 - Decoration selection
constexpr uint32_t FEATURE_A       = 0xdf;     // 223 - Feature toggle
constexpr uint32_t FEATURE_B       = 0x2c4;    // 708 - Feature toggle
constexpr uint32_t FEATURE_C       = 0x20b3;   // 8371 - Feature toggle
constexpr uint32_t PART_21         = 0x15;     // 21 - Extended part
constexpr uint32_t RING_BASE       = 0x15a;    // 346 - Ring generation base
constexpr uint32_t RING_INCREMENT  = 0x19;     // 25 - Ring generation step
constexpr uint32_t VOXEL_COLOR_A   = 0x18014;  // 98324 - Voxel coloring
constexpr uint32_t VOXEL_COLOR_B   = 0x82806;  // 534534 - Voxel coloring

// Vectorized color salts (AVX2 parallel hashing)
constexpr uint32_t COLOR_VEC_0     = 0x929;    // 2345 - Vectorized color[0]
constexpr uint32_t COLOR_VEC_1     = 0x5831;   // 22577 - Vectorized color[1]
constexpr uint32_t LIGHTNESS_ALT   = 0x18077;  // 98423 - Lightness calculation
constexpr uint32_t CREATURE_TYPE   = 0x3d7;    // 983 - Creature type/face features

} // namespace salt

//==============================================================================
// Dimension Generation
//==============================================================================

/**
 * @brief Generate creature dimensions from seed
 *
 * @warning UNVERIFIED for 0.2.5. The citation below is to FUN_18044ed00,
 *          a 0.2.1-era helper; in the real 0.2.5 build that VA falls inside
 *          an unrelated function and there is no equivalent generic dimension
 *          helper. Creature dimensions in 0.2.5 come from species-specific
 *          fixed-size tables (creature_size.h) and seed-dependent formulas in
 *          FUN_180140e60 (e.g. fish width from hash(body+0x12DAF) % 1000).
 *          This helper is retained for the standalone test driver only.
 *
 * @code
 * // Original 0.2.1-era form (appearance.log:123-127):
 * uVar9 = (seed + 2 >> 16 ^ seed + 2 ^ 0x3d) * 9;
 * uVar9 = (uVar9 >> 4 ^ uVar9) * 0x27d4eb2d;
 * uVar9 = uVar9 >> 0xf ^ uVar9;
 * dim_base = uVar9 % 5;      // 0-4
 * dim_width = dim_base * 2 + 13;  // 13, 15, 17, 19, 21
 * @endcode
 *
 * @param seed Combined seed (Body + Detail)
 * @param[out] width Output width
 * @param[out] height Output height
 * @param[out] depth Output depth
 */
void get_dimensions(uint32_t seed, int& width, int& height, int& depth);

/**
 * @brief Generate creature color parameters from seed
 *
 * @warning UNVERIFIED for 0.2.5. Like get_dimensions(), this helper was
 *          transcribed from a 0.2.1-era source (appearance.log / FUN_18044ed00)
 *          and has no direct equivalent in the real 0.2.5 build. Colours in
 *          0.2.5 are written per-species by the handlers in FUN_180140e60 and
 *          by the individual part painters (FUN_180466260, FUN_180438a80, ...).
 *          This helper is retained for the standalone test driver only.
 *
 * @param seed Combined seed (Body + Detail)
 * @param is_pet Whether this is a pet (uses different color logic)
 * @param[out] hue Output hue [0-80]
 * @param[out] saturation Output saturation [90-160]
 * @param[out] lightness_a Output lightness A [80-180]
 * @param[out] lightness_b Output lightness B [200-250]
 */
void get_color_params(uint32_t seed, bool is_pet,
                      float& hue, float& saturation,
                      float& lightness_a, float& lightness_b);

/**
 * @brief Generate ring count for circular features
 *
 * @code
 * // From appearance.log:229-231:
 * uVar13 = (seed + 0xb >> 16 ^ seed + 0xb ^ 0x3d) * 9;
 * uVar13 = (uVar13 >> 4 ^ uVar13) * 0x27d4eb2d;
 * ring_count = ((uVar13 >> 0xf ^ uVar13) & 3) + 3;  // 3-6 rings
 * @endcode
 *
 * @param seed Combined seed
 * @return Ring count in range [3, 6]
 */
inline uint32_t get_ring_count(uint32_t seed) noexcept {
    uint32_t h = appearance_hash_salted(seed, salt::PART_11);
    return (h & 3) + 3;
}

/**
 * @brief Generate noise seed for voxel generation
 *
 * @code
 * // From appearance.log:217-228:
 * // Uses salts 7, 8, 9, 10 to generate 4 noise seeds
 * // Each is: hash % 100000
 * @endcode
 *
 * @param seed Combined seed
 * @param index Noise index (0-3)
 * @return Noise seed in range [0, 99999]
 */
inline uint32_t get_noise_seed(uint32_t seed, uint32_t index) noexcept {
    uint32_t h = appearance_hash_salted(seed, salt::PART_7 + index);
    return h % 100000;
}

//==============================================================================
// Painter-Specific Hash Functions
//==============================================================================

/**
 * @brief Generate painter variation from seed
 *
 * Used by painter lambdas to get consistent visual variations.
 *
 * @param seed Painter context seed (from param_1 + 0x10)
 * @param salt Part-specific salt
 * @param modulo Range modulo
 * @return Variation value in [0, modulo)
 */
inline uint32_t painter_variation(uint32_t seed, uint32_t salt, uint32_t modulo) noexcept {
    return hash_to_range(appearance_hash_salted(seed, salt), modulo);
}

/**
 * @brief Generate painter rotation/offset value (0-49 range)
 *
 * @code
 * // Common pattern in lambda[39-44]:
 * local_8 = (float)((uVar2 >> 0xf ^ uVar2) % 0x32);  // % 50
 * @endcode
 *
 * @param seed Painter context seed
 * @return Rotation value in [0, 49]
 */
inline uint32_t painter_rotation(uint32_t seed) noexcept {
    return appearance_hash_salted(seed, salt::PART_2) % 50;
}

/**
 * @brief Generate painter scale factor (0-9 range)
 *
 * @code
 * // From lambda[58, 60]:
 * local_4 = (float)((uVar2 >> 0xf ^ uVar2) % 10);
 * @endcode
 *
 * @param seed Painter context seed
 * @return Scale value in [0, 9]
 */
inline uint32_t painter_scale(uint32_t seed) noexcept {
    return appearance_hash_salted(seed, salt::PART_2) % 10;
}

//==============================================================================
// Test Vectors
//==============================================================================

#ifdef CREATUREGEN_PRNG_TEST

/**
 * @brief Verify PRNG implementation against known game values
 *
 * Test vectors RE-VERIFIED 2026-12-03 against the real 0.2.5 build
 * (SHA256 574fe21b...). The full 32-bit values are computed by the exact
 * disassembled leaf (0x1801454d1..0x180145503) and cross-checked against
 * the live DLL through FUN_180140e60 case 0x7f (blue/yellow fish width,
 * which exposes hash(body+0x12DAF) % 1000): 12/12 vectors PASS.
 *
 * appearance_hash(0)          = 0xc0a9496a
 * appearance_hash(1)          = 0x27922c9d
 * appearance_hash(0x12345678) = 0x45adcdd4
 * appearance_hash(0xDEADBEEF) = 0x572e7c2d
 * appearance_hash(0x3d)       = 0x00000000  // XOR constant cancels!
 *
 * appearance_hash_salted(0, 2)       = 0xc6793575
 * appearance_hash_salted(0, 3)       = 0x87d06fbe
 * appearance_hash_salted(0x1000, 0xea) = 0xd7950142
 * appearance_hash_salted(0x1000, 0x13af) = 0xc2f4ac4a
 * appearance_hash_salted(0x1000, 0xc823) = 0x516b2711
 *
 * position_hash(0, 0)     = 0x00000000
 * position_hash(64, 64)   = 0xa9f28f7a
 * position_hash(128, 256) = 0x1013a9fd
 *
 * The position_hash vectors are now confirmed against the real 0.2.5 build:
 * FUN_1800fd5b0 uses exactly `(y>>6)*0x27d4eb2f + (x>>6)*0x165667b1` followed
 * by `((h>>13)^h)*0x4bf19f61` (decompiled lines 212-214).
 *
 * @return true if all tests pass
 */
bool run_test_vectors();

#endif // CREATUREGEN_PRNG_TEST

} // namespace creaturegen
} // namespace cwo

#endif // CREATUREGEN_PRNG_H
