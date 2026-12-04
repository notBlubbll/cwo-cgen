/**
 * @file prng.cpp
 * @brief Cube World creature generation PRNG/hash functions - Implementation
 *
 * Reverse-engineered from the real 0.2.5 cubeworld-avx2.dll
 * (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17).
 * NOTE: get_dimensions() / get_color_params() below still carry comments that
 * cite FUN_18044ed00 (appearance.log) -- that is a 0.2.1-era address and in
 * the 0.2.5 build it lands inside FUN_180448700 (an unrelated function).
 * Their formulas were NOT re-verified against 0.2.5 (see findings 2026-12-03).
 */

#include "prng.h"
#include <cstdio>

namespace cwo {
namespace creaturegen {

//==============================================================================
// Dimension Generation
//==============================================================================

void get_dimensions(uint32_t seed, int& width, int& height, int& depth) {
    /*
     * From FUN_18044ed00 (appearance.log:123-174):
     *
     * The dimension calculation uses salts 0 and 2:
     *
     * // First hash for base dimension index (0-4)
     * uVar9 = (seed + 2 >> 16 ^ seed + 2 ^ 0x3d) * 9;
     * uVar9 = (uVar9 >> 4 ^ uVar9) * 0x27d4eb2d;
     * uVar9 = uVar9 >> 0xf ^ uVar9;
     * uVar13 = uVar9 % 5;  // dim_index: 0-4
     *
     * // Second hash for alternate dimension
     * uVar11 = seed >> 16 ^ seed ^ 0x3d;  // Note: no +2 here
     * // This is used to calculate a secondary dimension offset
     *
     * // Final dimensions:
     * dim_base = uVar13 * 2 + 13;  // 13, 15, 17, 19, or 21
     *
     * The function also calculates:
     * uVar11 = uVar9 + 5 + (uVar9 / 5) * -5;  // Another modulo 5 offset
     * uVar9 = uVar13 * 2 + 0xd;  // Same as dim_base
     */

    // Get the main dimension index
    uint32_t h = appearance_hash_salted(seed, salt::PART_2);
    uint32_t dim_index = h % 5;

    // Calculate base dimension (applies to all axes initially)
    int dim_base = static_cast<int>(dim_index * 2 + 13);

    // For the secondary dimension adjustment, the game uses the basic hash of seed
    // for per-axis adjustments via SIMD, but we simplify here.

    // The game uses similar dimensions for width/height with depth variation
    // iVar29 = auVar4._0_4_ = (dim_index * 2 + DAT_180513ae0) * 2 + DAT_1804e79d4
    // The DAT values adjust per-axis

    // Simplified output matching common patterns
    width = dim_base;
    height = dim_base;
    depth = static_cast<int>(dim_index * 2 + 13);  // Same formula

    // Note: The actual game has more complex per-axis calculations
    // using SIMD operations on packed dimension values.
}

void get_color_params(uint32_t seed, bool is_pet,
                      float& hue, float& saturation,
                      float& lightness_a, float& lightness_b) {
    /*
     * From FUN_18044ed00 (appearance.log:178-204):
     *
     * Color generation differs for pets vs non-pets.
     *
     * For non-pets (param_3 == 0):
     *   hue:         (hash(seed+4) % 0x50) => [0, 80)
     *   saturation:  (hash(seed+3) % 0x46) + 0x5a => [90, 160)
     *   lightness_a: (hash(seed+5) % 100) + 0x50 => [80, 180)
     *   lightness_b: (hash(seed+6) % 0x32) + 200 => [200, 250)
     *
     * For pets (param_3 != 0):
     *   Uses constant values from DAT_1804e4768, DAT_1804e4f54, etc.
     *   Appears to use more muted/consistent coloring.
     */

    if (!is_pet) {
        // Hue: salt 4, range [0, 80)
        uint32_t h4 = appearance_hash_salted(seed, salt::PART_4);
        hue = static_cast<float>(h4 % 0x50);

        // Saturation: salt 3, range [90, 160)
        uint32_t h3 = appearance_hash_salted(seed, salt::PART_3);
        saturation = static_cast<float>((h3 % 0x46) + 0x5a);

        // Lightness A: salt 5, range [80, 180)
        uint32_t h5 = appearance_hash_salted(seed, salt::PART_5);
        lightness_a = static_cast<float>((h5 % 100) + 0x50);

        // Lightness B: salt 6, range [200, 250)
        uint32_t h6 = appearance_hash_salted(seed, salt::PART_6);
        lightness_b = static_cast<float>((h6 % 0x32) + 200);
    } else {
        // Pet colors - fixed values from game constants
        // DAT_1804e4768 = 230.0f (approximate)
        // DAT_1804e4f54 = 1.0f (approximate)
        // DAT_180513e80 = 50.0f (approximate)
        hue = 50.0f;
        saturation = 230.0f;
        lightness_a = 1.0f;
        lightness_b = 200.0f;
    }
}

//==============================================================================
// Test Vectors
//==============================================================================

#ifdef CREATUREGEN_PRNG_TEST

namespace {

// Computed test vectors from the hash algorithm
constexpr uint32_t compute_test_hash(uint32_t x) {
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}

constexpr uint32_t compute_test_hash_salted(uint32_t seed, uint32_t salt) {
    uint32_t x = seed + salt;
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}

} // anonymous namespace

bool run_test_vectors() {
    bool all_passed = true;

    // Test appearance_hash basic values
    struct HashTest {
        uint32_t input;
        uint32_t expected;
    };

    // Compute expected values at compile time
    constexpr HashTest hash_tests[] = {
        { 0,          compute_test_hash(0) },
        { 1,          compute_test_hash(1) },
        { 0x12345678, compute_test_hash(0x12345678) },
        { 0xFFFFFFFF, compute_test_hash(0xFFFFFFFF) },
        { 0x3d,       compute_test_hash(0x3d) },  // XOR constant itself
    };

    printf("=== appearance_hash() tests ===\n");
    for (const auto& test : hash_tests) {
        uint32_t result = appearance_hash(test.input);
        bool passed = (result == test.expected);
        printf("  hash(0x%08x) = 0x%08x (expected 0x%08x) %s\n",
               test.input, result, test.expected,
               passed ? "PASS" : "FAIL");
        all_passed &= passed;
    }

    // Test appearance_hash_salted
    struct SaltedHashTest {
        uint32_t seed;
        uint32_t salt;
        uint32_t expected;
    };

    constexpr SaltedHashTest salted_tests[] = {
        { 0,      salt::PART_2,     compute_test_hash_salted(0, 2) },
        { 0,      salt::PART_11,    compute_test_hash_salted(0, 11) },
        { 0x1000, salt::SPRITE_ID,  compute_test_hash_salted(0x1000, 0xea) },
        { 0x1000, salt::VARIANT_A,  compute_test_hash_salted(0x1000, 0xc823) },
        { 0x5678, salt::PART_7,     compute_test_hash_salted(0x5678, 7) },
    };

    printf("\n=== appearance_hash_salted() tests ===\n");
    for (const auto& test : salted_tests) {
        uint32_t result = appearance_hash_salted(test.seed, test.salt);
        bool passed = (result == test.expected);
        printf("  hash_salted(0x%08x, 0x%04x) = 0x%08x (expected 0x%08x) %s\n",
               test.seed, test.salt, result, test.expected,
               passed ? "PASS" : "FAIL");
        all_passed &= passed;
    }

    // Test position_hash
    printf("\n=== position_hash() tests ===\n");
    {
        // position_hash(0, 0) should be 0 (both inputs shift to 0)
        uint32_t result = position_hash(0, 0);
        uint32_t expected = ((0 >> 13) ^ 0) * 0x4bf19f61;
        bool passed = (result == expected);
        printf("  pos_hash(0, 0) = 0x%08x (expected 0x%08x) %s\n",
               result, expected, passed ? "PASS" : "FAIL");
        all_passed &= passed;
    }
    {
        // position_hash(64, 64) - both >> 6 = 1
        uint32_t h = 1 * 0x27d4eb2f + 1 * 0x165667b1;
        uint32_t expected = ((h >> 13) ^ h) * 0x4bf19f61;
        uint32_t result = position_hash(64, 64);
        bool passed = (result == expected);
        printf("  pos_hash(64, 64) = 0x%08x (expected 0x%08x) %s\n",
               result, expected, passed ? "PASS" : "FAIL");
        all_passed &= passed;
    }

    // Test derived functions
    printf("\n=== Derived function tests ===\n");
    {
        // Ring count should be in [3, 6]
        for (uint32_t seed = 0; seed < 100; ++seed) {
            uint32_t rings = get_ring_count(seed);
            if (rings < 3 || rings > 6) {
                printf("  get_ring_count(%u) = %u OUT OF RANGE [3,6] FAIL\n",
                       seed, rings);
                all_passed = false;
            }
        }
        printf("  get_ring_count range check (100 seeds): %s\n",
               all_passed ? "PASS" : "FAIL");
    }
    {
        // Noise seeds should be in [0, 99999]
        bool noise_passed = true;
        for (uint32_t seed = 0; seed < 100; ++seed) {
            for (uint32_t i = 0; i < 4; ++i) {
                uint32_t noise = get_noise_seed(seed, i);
                if (noise >= 100000) {
                    printf("  get_noise_seed(%u, %u) = %u OUT OF RANGE FAIL\n",
                           seed, i, noise);
                    noise_passed = false;
                }
            }
        }
        printf("  get_noise_seed range check (400 values): %s\n",
               noise_passed ? "PASS" : "FAIL");
        all_passed &= noise_passed;
    }

    // Test dimensions
    printf("\n=== Dimension tests ===\n");
    {
        bool dim_passed = true;
        for (uint32_t seed = 0; seed < 100; ++seed) {
            int w, h, d;
            get_dimensions(seed, w, h, d);
            // Dimensions should be in {13, 15, 17, 19, 21}
            if (w < 13 || w > 21 || (w - 13) % 2 != 0) {
                printf("  get_dimensions(%u): width=%d OUT OF RANGE FAIL\n", seed, w);
                dim_passed = false;
            }
            if (h < 13 || h > 21 || (h - 13) % 2 != 0) {
                printf("  get_dimensions(%u): height=%d OUT OF RANGE FAIL\n", seed, h);
                dim_passed = false;
            }
        }
        printf("  get_dimensions range check (100 seeds): %s\n",
               dim_passed ? "PASS" : "FAIL");
        all_passed &= dim_passed;
    }

    printf("\n=== Overall: %s ===\n", all_passed ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return all_passed;
}

#endif // CREATUREGEN_PRNG_TEST

} // namespace creaturegen
} // namespace cwo

//==============================================================================
// Standalone test driver
//==============================================================================

#ifdef CREATUREGEN_PRNG_MAIN

int main() {
    printf("Cube World Creature Generation PRNG Test Suite\n");
    printf("================================================\n\n");

#ifdef CREATUREGEN_PRNG_TEST
    bool success = cwo::creaturegen::run_test_vectors();
    return success ? 0 : 1;
#else
    printf("Tests not compiled. Define CREATUREGEN_PRNG_TEST to enable.\n");

    // Print some example values
    printf("\nExample hash values:\n");
    for (uint32_t i = 0; i < 10; ++i) {
        uint32_t h = cwo::creaturegen::appearance_hash(i);
        printf("  appearance_hash(%u) = 0x%08x\n", i, h);
    }

    printf("\nExample salted hash values (seed=0x1234):\n");
    for (uint32_t salt = 0; salt <= 11; ++salt) {
        uint32_t h = cwo::creaturegen::appearance_hash_salted(0x1234, salt);
        printf("  hash_salted(0x1234, %2u) = 0x%08x\n", salt, h);
    }

    printf("\nExample dimensions:\n");
    for (uint32_t seed = 0; seed < 5; ++seed) {
        int w, h, d;
        cwo::creaturegen::get_dimensions(seed, w, h, d);
        printf("  seed=%u: %dx%dx%d\n", seed, w, h, d);
    }

    return 0;
#endif
}

#endif // CREATUREGEN_PRNG_MAIN
