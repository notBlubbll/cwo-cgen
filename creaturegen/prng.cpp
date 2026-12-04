/**
 * @file prng.cpp
 * @brief Cube World creature generation PRNG/hash functions - Implementation
 *
 * Reverse-engineered from the real 0.2.5 cubeworld-avx2.dll
 * (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17).
 *
 * 2026-12-04 status:
 *   - appearance_hash / appearance_hash_salted / noise_mix: VERIFIED exact.
 *   - position_hash >> 6 zone form: VERIFIED in FUN_1800fd5b0 (0.2.5).
 *   - position_hash_3d: VERIFIED/UPDATED to real 3D form
 *     z*0x26254a26 + y*0x27d4eb2f + x*0x165667b1 (then noise_mix).
 *   - noise_brightness % 999 path: VERIFIED in FUN_180466260 / FUN_180438a80.
 *   - get_dimensions() / get_color_params(): NOT verified for 0.2.5. They are
 *     0.2.1-era synthetic helpers with no equivalent in the 0.2.5 build; kept
 *     only for the standalone test driver.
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
     * UNVERIFIED for 0.2.5. This is the 0.2.1-era form transcribed from
     * appearance.log / FUN_18044ed00. In the real 0.2.5 build that VA is not
     * a standalone helper and no equivalent generic dimension generator exists;
     * dimensions are species-specific (creature_size.h) or computed in
     * FUN_180140e60 (e.g. fish width from hash(body+0x12DAF) % 1000).
     *
     * Kept unchanged because it is only exercised by the standalone test driver
     * and has no callers in the painter code.
     */

    // Original 0.2.1-era formula: salt 2, mod 5, *2+13
    uint32_t h = appearance_hash_salted(seed, salt::PART_2);
    uint32_t dim_index = h % 5;
    int dim_base = static_cast<int>(dim_index * 2 + 13);

    width = dim_base;
    height = dim_base;
    depth = dim_base;
}

void get_color_params(uint32_t seed, bool is_pet,
                      float& hue, float& saturation,
                      float& lightness_a, float& lightness_b) {
    /*
     * UNVERIFIED for 0.2.5. This is the 0.2.1-era form transcribed from
     * appearance.log / FUN_18044ed00. In the real 0.2.5 build colours are
     * written per-species by FUN_180140e60 handlers and by the individual
     * part painters; there is no single get_color_params helper.
     *
     * Kept unchanged because it is only exercised by the standalone test driver.
     */

    if (!is_pet) {
        // Original 0.2.1-era formula
        uint32_t h4 = appearance_hash_salted(seed, salt::PART_4);
        hue = static_cast<float>(h4 % 0x50);

        uint32_t h3 = appearance_hash_salted(seed, salt::PART_3);
        saturation = static_cast<float>((h3 % 0x46) + 0x5a);

        uint32_t h5 = appearance_hash_salted(seed, salt::PART_5);
        lightness_a = static_cast<float>((h5 % 100) + 0x50);

        uint32_t h6 = appearance_hash_salted(seed, salt::PART_6);
        lightness_b = static_cast<float>((h6 % 0x32) + 200);
    } else {
        // Pet colors - fixed values from 0.2.1-era notes (unverified)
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
