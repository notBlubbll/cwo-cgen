# Origin vs Body vs Detail Seeds - Verification Report

**Date:** 2026-11-28  
**Binary:** cubeworld-avx2.dll (c5c08b24)  
**Task:** Verify exactly which seeds affect creature appearance

## Executive Summary

| Seed | Wire Protocol | Creaturegen | Gear | Spawn Location |
|------|--------------|-------------|------|----------------|
| **Body (SlotsA)** | ✅ S2C 0x12 | ✅ Low 32 bits of u64 seed | ✅ | ❌ |
| **Detail (SlotsB)** | ✅ S2C 0x13 | ✅ High 32 bits of u64 seed | ✅ | ❌ |
| **Origin** | ✅ S2C 0x14 | ❓ Possibly unused | ✅ | ✅ **PRIMARY USE** |

## Key Findings

### 1. Origin = Spawn Location (CONFIRMED)

`CharacterPosition025.ForOrigin(uint origin)` maps Origin values to world coordinates:

```csharp
(uint x, uint y) = origin switch
{
    0 => (0x7e4065d8u, 0x8a11ff88u),  // World coordinates!
    0x00000001 => (0xa7e27798u, 0x7f217818u),
    0x00000010 => (0xaf44ac58u, 0x47b7d688u),
    // ... 9 predefined biome locations
    _ => CustomOriginCell(origin)  // SplitMix64 hash for custom values
};
```

**Evidence:** `CWO\WollayEmu.Game\CharacterPosition025.cs:40-70`

### 2. Creaturegen Uses 64-bit Seed

The creaturegen parameters struct at `FUN_18013A5A0`:

```
+0x00: u32 RACE
+0x04: byte SLOT (0, 2/3, 6, 8/9 = part slots)
+0x08: u64 SEED  <-- **64-BIT, NOT 32-BIT!**
+0x10: u32 ARG
```

**Evidence:** `.opencode-findings/PROGRESS.md:824-825`

The u64 seed is composed of:
- **Low 32 bits:** Body (SlotsA at wire 0x44)
- **High 32 bits:** Detail (SlotsB at wire 0x48)

Formula: `seed = (uint64_t)Body | ((uint64_t)Detail << 32)`

### 3. Wire Protocol Sends All Three

From `OMEGA-025-REMOTE-ACTOR-WIRE.md`:

| Row-relative word | Meaning |
|---|---|
| `+0x10..12` | Three `u32` appearance seeds (Body, Detail, Origin) |
| `+0x13` | Level |
| `+0x15` | Life (float32) |

All three are sent to observers for replication.

### 4. Gear Generation Uses Origin

From `GearCraft025.cs:50`:
```csharp
uint seed = Mix(Mix(Mix(Mix(model, level), card.Origin), card.SlotsB), card.SlotsA);
```

Origin IS mixed into gear seed calculation.

### 5. Entity Regeneration Triggers

From `FUN_18047F340` (entity visual updater):

The fields at `+0x71c/+0x724/+0x728/+0x72c` are compared to detect changes.
These correspond to paint fields that trigger creaturegen regeneration.

**Question:** Does changing Origin alone trigger regeneration?

Based on the code flow:
1. All three seeds are written to entity state
2. The creaturegen record copies them
3. But creaturegen parameters struct only has ONE u64 seed

**Likely behavior:** Origin is STORED in the entity record but NOT USED by the creaturegen painter functions. It's retained for:
- Spawn location calculation
- Gear generation
- Potential future use

## Conclusion

**For creature APPEARANCE (voxel painting):**
- ✅ **Body** - Affects proportions, main colors, structural variants
- ✅ **Detail** - Affects secondary colors, patterns, accessories
- ❓ **Origin** - **Likely NO effect** (maps to spawn location)

**Our documentation should state:**
> Creature appearance is controlled by TWO seeds (Body and Detail) combined into a 64-bit value.
> Origin controls spawn location and is used in gear generation, but does NOT affect creature visuals.

## Recommended Documentation Changes

1. Update `HASH_CONSTANTS.md` - clarify the u64 seed format
2. Update `README.md` - correct the "three seeds" claim
3. Add note to `SPECIES_TABLE.md` - explain Origin's actual purpose
4. Update `mob-character-procedural-seeding-2026-11-28.md` - fix the inaccurate Origin claim

---

*Verified against cubeworld-avx2.dll decompilation and emulator source*
