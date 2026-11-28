/**
 * @file prng.h
 * @brief Cube World creature generation PRNG/hash functions
 *
 * Reverse-engineered from cubeworld-avx2.dll (creaturegen region 0x13A5A0..0x144D93)
 * Binary: c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2
 *
 * The game uses a MurmurHash3-style finalizer for deterministic procedural generation.
 * Seeds are combined as: combined_seed = base_seed + part_salt
 * Then hashed to produce uniform pseudo-random outputs.
 *
 * Key constants:
 *   - 0x3d (61)        : XOR constant in mix step
 *   - 9               : Multiply constant in first mix
 *   - 0x27d4eb2d      : MurmurHash3 finalizer constant
 *   - 0x165667b1      : Position hash X multiplier
 *   - 0x27d4eb2f      : Position hash Y multiplier
 *   - 0x4bf19f61      : Position hash secondary mixer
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
 * @brief Primary appearance hash - MurmurHash3-style finalizer
 *
 * This is the main PRNG used throughout creature generation.
 * Pattern: mix high/low bits, multiply, shift-xor cascade
 *
 * @code
 * // Decompiled pattern from 18044ed00:
 * uVar = (seed >> 0x10 ^ seed ^ 0x3d) * 9;
 * uVar = (uVar >> 4 ^ uVar) * 0x27d4eb2d;
 * result = uVar >> 0xf ^ uVar;
 * @endcode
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
 * then applies the high-bit mix before the main hash.
 *
 * @code
 * // Decompiled pattern (e.g., lambda[00] at 18013f350):
 * uVar = (seed + salt >> 0x10 ^ seed + salt ^ 0x3d) * 9;
 * uVar = (uVar >> 4 ^ uVar) * 0x27d4eb2d;
 * result = uVar >> 0xf ^ uVar;
 * @endcode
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
 * @code
 * // Decompiled from FUN_1800fc2a0 (batch54.c:568-569):
 * uVar = (y >> 6) * 0x27d4eb2f + (x >> 6) * 0x165667b1;
 * uVar = (uVar >> 0xd ^ uVar) * 0x4bf19f61;
 * @endcode
 *
 * @param x World X coordinate
 * @param y World Y coordinate
 * @return Position-based hash value
 */
inline constexpr uint32_t position_hash(uint32_t x, uint32_t y) noexcept {
    uint32_t h = (y >> 6) * 0x27d4eb2f + (x >> 6) * 0x165667b1;
    h = ((h >> 13) ^ h) * 0x4bf19f61;
    return h;
}

/**
 * @brief Extended position hash with Z coordinate
 *
 * @warning SPECULATIVE: No direct binary evidence for this exact algorithm.
 *          Based on extrapolation from position_hash() pattern.
 *          Use with caution - may not match game behavior.
 *
 * @param x World X coordinate
 * @param y World Y coordinate
 * @param z World Z coordinate (height)
 * @return Position-based hash value
 */
inline constexpr uint32_t position_hash_3d(uint32_t x, uint32_t y, uint32_t z) noexcept {
    // First combine X and Y
    uint32_t h = position_hash(x, y);
    // Then mix in Z with the standard finalizer
    h = h + z;
    h = ((h >> 16) ^ h) * 0x4bf19f61;
    return h;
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
 * @code
 * // From FUN_18044ed00 (appearance.log:123-127):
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
 * @param seed Combined seed (Body + Detail)
 * @param is_pet Whether this is a pet (uses different color logic)
 * @param[out] hue Output hue [0-80]
 * @param[out] saturation Output saturation [70-180]
 * @param[out] lightness_a Output lightness A [80-130]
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
 * Test vectors VERIFIED against cubeworld-avx2.dll decompilation:
 *
 * appearance_hash(0)          = 0xc0a9496a
 * appearance_hash(1)          = 0x27922c9d
 * appearance_hash(0x12345678) = 0x45adcdd4
 * appearance_hash(0xDEADBEEF) = 0x572e7c2d
 * appearance_hash(0x3d)       = 0x00000000  // XOR constant cancels!
 *
 * appearance_hash_salted(0, 2)       = 0xc6793575
 * appearance_hash_salted(0x1000, 0xea) = 0xd7950142
 *
 * position_hash(0, 0)     = 0x00000000
 * position_hash(64, 64)   = 0xa9f28f7a
 * position_hash(128, 256) = 0x1013a9fd
 *
 * @return true if all tests pass
 */
bool run_test_vectors();

#endif // CREATUREGEN_PRNG_TEST

} // namespace creaturegen
} // namespace cwo

#endif // CREATUREGEN_PRNG_H
