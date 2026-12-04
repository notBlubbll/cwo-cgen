/**
 * @file paint_params.cpp
 * @brief The 252-byte paint / transform parameter struct of the REAL 0.2.5 build.
 *
 * Ported 2026-12-03 from FUN_180140e60 (VA 0x180140e60, size 18479) in
 * cubeworld-avx2.dll SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17.
 *
 * What is verified here:
 *   - the 252-byte default image written by the function prologue
 *   - the four body-seed scale modulations (salts 0x2655 / 0x1656A09 / 0x3A0D2 / 0xC3AE)
 *   - the three size-flag stages with width cap 8.0
 *   - width/height for every species (via creature_size.h, verified 10,962/10,962
 *     against the live DLL)
 * What is NOT ported: the per-species colour-slot writes inside the switch
 * body (137 handlers). The previous version of this file contained invented
 * "species presets" (skeleton = hue 45, zombie = hue 100, dragon, ghost, ...) and
 * a `getSpeciesScale` table keyed on wrong species ids; none of that existed in
 * the binary and it has been removed rather than propagated.
 */

#include "paint_params.h"
#include "creature_size.h"
#include <cstring>

namespace plasma {
namespace creaturegen {

//-----------------------------------------------------------------------------
// Default image (bit-exact copy of what FUN_180140e60 writes in its prologue)
//-----------------------------------------------------------------------------

// Copied from 0x18050a540 .. +0xBF in the real binary (6 slots x 8 floats).
const ColorSlot DEFAULT_COLOUR_SLOTS[6] = {
    { {  1.0f, -3.0f,    1.0f, -10.5f, 0.0f, 0.0f, 0.0f, 0.98f } },   // +0x34
    { {  3.0f,  1.0f,  -10.5f,    0.0f, 0.0f, 0.0f, 0.98f, 0.0f } },  // +0x54
    { {  0.0f,  0.0f,    1.0f,    0.0f, 0.0f, 0.0f, 1.0f, -3.0f } },   // +0x74
    { { -5.0f,  0.0f,    3.0f,   -5.0f, 0.0f, 0.0f, -8.0f,  2.0f } },  // +0x94
    { {  0.0f,  0.0f,    0.0f,    1.0f, 0.0f, 0.0f, -5.0f,  0.0f } },   // +0xB4
    { {  0.0f,  0.0f,    1.0f,    0.0f, 0.5f, 5.0f, 1.01f,  1.0f } },  // +0xD4
};

void PaintParams::reset() {
    // *(undefined4 *)param_2 = 0xc0c00000;
    baseValue = -6.0f;
    // +0x04..+0x17 = 0
    std::memset(baseParams, 0, sizeof(baseParams));
    // param_2[3] = DAT_18050a530  (u64 0x40c000003f800000 -> {1.0f, 6.0f})
    v18 = 1.0f;
    v1c = 6.0f;
    // param_2[4] = 0; param_2[5] = 0; *(param_2 + 6) = 0
    reserved20_lo = reserved20_hi = 0;
    reserved28_lo = reserved28_hi = 0;
    reserved30 = 0;
    // +0x34..+0xF3 = 6 x 32 bytes from 0x18050a540
    for (size_t i = 0; i < 6; ++i) colourSlots[i] = DEFAULT_COLOUR_SLOTS[i];
    // *(undefined8 *)(param_2 + 0xf4) = {1.0f, 1.0f}
    weightF4 = 1.0f;
    weightF8 = 1.0f;
}

//-----------------------------------------------------------------------------
// Hash (the appearance hash; verified against raw disassembly 0x1801454d1..0x180145503)
//-----------------------------------------------------------------------------

uint32_t hashSeed(uint32_t seed, uint32_t offset) {
    uint32_t val = seed + offset;                     // ADD EAX,[RCX+0xc]
    val = ((val >> 16) ^ val ^ 0x3d) * 9;             // SHR/XOR/XOR/LEA [R8+R8*8]
    val = ((val >> 4) ^ val) * 0x27d4eb2d;            // SHR/XOR/IMUL
    val = (val >> 15) ^ val;                          // SHR/XOR
    return val;
}

float scale_modulation(uint32_t bodySeed, uint32_t salt) {
    // ((float)((uVar9 >> 0xf ^ uVar9) % 1000) / DAT_18050ae90) * DAT_1804fe518 + DAT_180502304
    const float t = static_cast<float>(hashSeed(bodySeed, salt) % 1000u) / SCALE_MOD_DIV;
    return t * SCALE_MOD_AMP + SCALE_MOD_BASE;
}

void apply_size_flags(float& width, float& height, uint32_t flags) {
    // The binary scales the x/y lanes of the width pair and the height, then caps.
    const auto stage = [&width, &height](float factor) {
        const float w = width * factor;
        const float h = height * factor;
        width = w;
        height = h;
        if (WIDTH_CAP < w) {              // DAT_1804fe5f0 < auVar108._0_4_
            const float fit = WIDTH_CAP / w;
            width = w * fit;
            height = h * fit;
        }
    };
    if (flags & FLAG_ENHANCED) stage(1.5f);   // DAT_1804fe5d4
    if (flags & FLAG_ELITE)    stage(1.25f);  // DAT_1804fe5ac  (either or both bits, once)
    if (flags & FLAG_LARGE)    stage(7.0f);   // DAT_1804fe648
}

//-----------------------------------------------------------------------------
// build_paint_params: prologue + species size + flags + scale modulations
//-----------------------------------------------------------------------------

EntitySize build_paint_params(uint32_t species, uint32_t bodySeed, uint32_t flags,
                             PaintParams& out) {
    out.reset();

    // Per-species width/height. The four seed-dependent species use exactly the
    // formulas decoded from the switch:
    //   case 0x7f/0x80 (127,128): w = (((hash(body+0x12DAF)%1000)/999)*0.5 + 1.2) * 0.8, h = w
    //   case 0x8c (140): w = (hash%1000)/999 + 6.0,           h = w * 1.12
    //   case 0x8e (142): w = ((hash%1000)/999)*0.5 + 4.0,     h = w * 1.12
    // Everything else comes from the FIXED tables. CreatureSize025::compute implements
    // these (verified bit-exact against the live DLL) and ALSO applies the size
    // flags, so we take its base size and then apply the flags once, here.
    const cwo::creaturegen::CreatureSize025 base = [&]() {
        // compute() with flags = 0 yields the un-scaled base size.
        return cwo::creaturegen::CreatureSize025::compute(species, bodySeed, 0u);
    }();
    float width  = base.width;
    float height = base.height;
    apply_size_flags(width, height, flags);

    // Scale modulations (0x1801454d1..0x18014562c), applied verbatim:
    //   salt 0x2655  : params +0xEC *= m
    //   salt 0x1656A09: params +0x18 (param_2 + 3) and +0x34 *= m
    //   salt 0x3A0D2 : params +0xDC *= m
    //   salt 0xC3AE  : params +0x50 (param_2 + 10) and +0x6C *= m
    // Slot arithmetic: colourSlots[k] starts at +0x34 + 0x20*k, data[i] at +4*i.
    const float m_head  = scale_modulation(bodySeed, SALT_SCALE_HEAD);
    const float m_hands = scale_modulation(bodySeed, SALT_SCALE_HANDS);
    const float m_body  = scale_modulation(bodySeed, SALT_SCALE_BODY);
    const float m_feet  = scale_modulation(bodySeed, SALT_SCALE_FEET);

    out.v18                       *= m_hands;    // +0x18
    out.colourSlots[0].data[0]    *= m_hands;    // +0x34
    out.colourSlots[1].data[6]    *= m_feet;     // +0x6C
    out.colourSlots[0].data[7]    *= m_feet;     // +0x50
    out.colourSlots[5].data[2]    *= m_body;     // +0xDC
    out.colourSlots[5].data[6]    *= m_head;     // +0xEC

    return { width, height };
}

} // namespace creaturegen
} // namespace plasma
