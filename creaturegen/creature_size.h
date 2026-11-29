#pragma once
// Exact Cube World Omega 0.2.5 actor size rules (1:1 port of CreatureSize025.cs).
// Verified 16,240/16,240 zero-diff against both stock 0.2.5 AVX2 (RVA 0x140EF7..0x1454D1,
// table 0x506C10) and baseline (0x4D4640) backends.

#include <cstdint>
#include "prng.h"

namespace cwo::creaturegen {

struct CreatureSize025 {
    float width;
    float height;

    static constexpr uint32_t FLAG_ENHANCED = 0x04000000u; // x1.5
    static constexpr uint32_t FLAG_LARGE    = 0x08000000u; // x7.0
    static constexpr uint32_t FLAG_ELITE    = 0x40100000u; // x1.25 (either or both bits, once)
    static constexpr uint32_t SCALE_MASK    = FLAG_ENHANCED | FLAG_ELITE | FLAG_LARGE;

    static constexpr uint32_t speciesDefaultFlags(uint32_t model) noexcept {
        if (model == 25 || (model >= 106 && model <= 112) || model == 202) return FLAG_LARGE;
        if (model == 26 || model == 88 || model == 168 || model == 197) return FLAG_ENHANCED;
        return 0;
    }

    static constexpr float sizeVariation(uint32_t bodySeed) noexcept {
        return static_cast<float>(appearance_hash_salted(bodySeed, 0x12DAFu) % 1000u) / 999.0f;
    }

    constexpr CreatureSize025 multiply(float factor) const noexcept {
        float w = width * factor;
        float h = height * factor;
        if (w <= 8.0f) return {w, h};
        float fit = 8.0f / w; // width capped at 8.0 after EACH stage, preserving aspect ratio
        return {w * fit, h * fit};
    }

    constexpr double centerAboveFloor() const noexcept {
        return static_cast<double>(height) * 0.5 + static_cast<double>(0x028f5c28u) / 4294967296.0;
    }

    static constexpr float FIXED_SIZE_Z[203] = {
        1.8f, 1.8f, 1.8f, 1.8f, 1.4999999f, 1.4999999f, 1.4999999f, 1.4999999f, 1.8f, 1.8f,
        1.8f, 1.8f, 1.8f, 1.8f, 1.8f, 1.8f, 1.8f, 0.8f, 0.8f, 0.8f,
        0.8f, 1.0f, 1.8f, 1.2f, 2.16f, 1.8f, 3.6f, 2.0f, 1.6f, 2.0f,
        2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 1.8f, 1.4999999f, 2.16f, 2.16f,
        1.0f, 1.0f, 4.0f, 2.16f, 2.16f, 1.2f, 1.0f, 2.34f, 0.7f, 3.23f,
        2.3f, 2.16f, 2.16f, 2.16f, 0.8f, 1.2f, 1.1f, 1.1f, 2.5f, 2.5f,
        2.16f, 3.6000001f, 1.1999999f, 1.8f, 1.36f, 2.16f, 2.16f, 2.16f, 2.16f, 1.65f,
        2.16f, 2.16f, 2.16f, 2.16f, 2.16f, 2.6999998f, 2.6999998f, 2.6999998f, 2.6999998f, 3.75f,
        2.16f, 1.0f, 1.0f, 2.16f, 2.16f, 2.16f, 2.16f, 3.2400002f, 2.9f, 2.16f,
        1.0f, 2.3760002f, 2.3760002f, 1.5120001f, 1.944f, 1.8f, 1.8f, 5.3999996f, 2.16f, 1.6f,
        3.0f, 3.0f, 1.6f, 1.6f, 1.6f, 1.6f, 2.6999998f, 1.8f, 1.8f, 1.8f,
        1.8f, 1.8f, 1.12f, 1.8f, 2.0f, 1.5f, 2.0f, 1.7f, 2.0f, 1.0f,
        4.0f, 12.0f, 4.0f, 2.0f, 2.5f, 1.25f, 0.8f, 0.0f, 0.0f, 2.0f,
        2.16f, 2.16f, 6.0f, 6.0f, 6.0f, 6.0f, 6.0f, 1.8f, 3.0f, 2.0f,
        0.0f, 2.6999998f, 0.0f, 3.75f, 2.3f, 2.1f, 2.16f, 1.6f, 2.16f, 3.23f,
        6.12f, 1.12f, 2.72f, 2.5500002f, 1.0f, 1.0f, 2.16f, 2.6999998f, 2.6999998f, 1.2f,
        1.2f, 2.6999998f, 2.6999998f, 2.16f, 2.8f, 2.8f, 2.16f, 2.16f, 2.6999998f, 3.75f,
        3.75f, 2.1f, 2.2f, 2.16f, 1.0f, 2.3f, 2.1f, 2.3f, 2.0f, 2.16f,
        3.6f, 2.16f, 2.16f, 1.6f, 2.16f, 10.0f, 3.0f, 3.0f, 3.6f, 2.8799999f,
        3.6f, 3.6f, 1.6f, 1.6f, 1.6f, 2.16f, 1.5f, 4.8f, 4.95f, 3.6399999f,
        1.1999999f, 3.0f, 1.8f
    };

    static constexpr float FIXED_WIDTH[203] = {
        0.8f, 0.8f, 0.8f, 0.8f, 0.6666666f, 0.6666666f, 0.6666666f, 0.6666666f, 0.8f, 0.8f,
        0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f,
        0.8f, 0.8f, 0.8f, 0.8f, 0.96000004f, 0.8f, 1.6f, 0.8f, 0.8f, 0.8f,
        0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.6666666f, 0.96000004f, 0.96000004f,
        0.8f, 0.8f, 2.8f, 0.96000004f, 0.96000004f, 0.8f, 0.8f, 1.04f, 0.8f, 1.52f,
        1.84f, 0.96000004f, 0.96000004f, 0.96000004f, 0.8f, 1.2f, 1.0f, 1.0f, 1.4f, 1.4f,
        0.96000004f, 2.4f, 0.53333336f, 0.8f, 0.64000005f, 0.96000004f, 0.96000004f, 0.96000004f, 0.96000004f, 0.8f,
        0.96000004f, 0.96000004f, 0.96000004f, 0.96000004f, 0.96000004f, 1.2f, 1.2f, 1.2f, 1.2f, 1.2f,
        0.96000004f, 1.0f, 1.0f, 0.96000004f, 0.96000004f, 0.96000004f, 0.96000004f, 1.44f, 1.6f, 0.96000004f,
        0.8f, 1.0560001f, 1.0560001f, 0.672f, 0.864f, 0.8f, 0.8f, 2.4f, 0.96000004f, 1.4399999f,
        1.8f, 1.8f, 1.6f, 1.6f, 1.6f, 1.6f, 1.2f, 0.8f, 0.8f, 0.8f,
        0.8f, 0.8f, 1.0f, 0.8f, 2.0f, 0.5f, 2.0f, 0.5f, 2.0f, 1.0f,
        1.5f, 3.0f, 0.8f, 1.5f, 1.5f, 1.5f, 0.8f, 0.0f, 0.0f, 0.8f,
        0.96000004f, 0.96000004f, 2.4f, 2.4f, 2.4f, 2.4f, 2.4f, 0.8f, 1.8f, 1.8f,
        0.0f, 1.2f, 0.0f, 1.2f, 1.84f, 1.68f, 0.96000004f, 1.4399999f, 0.96000004f, 1.52f,
        2.8799999f, 1.12f, 1.2800001f, 1.2f, 0.8f, 0.8f, 0.96000004f, 1.2f, 1.2f, 1.2f,
        1.2f, 1.2f, 1.2f, 0.96000004f, 2.5f, 2.5f, 0.96000004f, 0.96000004f, 1.2f, 1.2f,
        1.2f, 1.68f, 1.6f, 0.96000004f, 0.8f, 1.84f, 1.68f, 1.84f, 1.6f, 0.96000004f,
        1.6f, 0.96000004f, 0.96000004f, 1.6f, 0.96000004f, 4.0f, 3.0f, 1.8f, 1.6f, 1.2800001f,
        1.6f, 1.6f, 1.6f, 1.6f, 1.6f, 0.96000004f, 1.0f, 1.6f, 2.25f, 1.248f,
        0.53333336f, 1.5f, 0.8f
    };

    static constexpr CreatureSize025 compute(uint32_t model, uint32_t bodySeed, uint32_t flags) noexcept {
        float v = sizeVariation(bodySeed);
        float w = (model == 127 || model == 128) ? (1.2f + 0.5f * v) * 0.8f
                : (model == 140) ? (6.0f + v)
                : (model == 142) ? (4.0f + 0.5f * v)
                : (model < 203 ? FIXED_WIDTH[model] : 0.8f);
        float h = (model == 127 || model == 128) ? w
                : (model == 140 || model == 142) ? (w * 1.12f)
                : (model < 203 ? FIXED_SIZE_Z[model] : 1.8f);
        CreatureSize025 s{w, h};
        if (flags & FLAG_ENHANCED) s = s.multiply(1.5f);
        if (flags & FLAG_ELITE)    s = s.multiply(1.25f);
        if (flags & FLAG_LARGE)    s = s.multiply(7.0f);
        return s;
    }
};

} // namespace cwo::creaturegen
