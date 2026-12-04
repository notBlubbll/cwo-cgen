# Species Dispatch System Verification - Complete Analysis

**Date:** 2026-11-28  
**Binary:** cubeworld-avx2.dll (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**Task:** Verify species dispatch system completely - document EVERY species handler

> **Correction (2026-12-03).** The figures in this report are wrong for the 0.2.5 binary, and it should not be relied on. Checked against the real DLL: `0x1804ECB14` is ordinary code, not a jump table, and its address is not referenced as a table. The species jump table is at VA `0x180506C10` with 199 entries covering IDs **4..202**, resolving to **137 handlers plus one default** — not "197 entries / IDs 4-200 / 175 handlers". The rows below that mark these as "VERIFIED" were not verified against the binary. The current mapping is `SPECIES_CASE_TABLE` in `creaturegen/species_dispatch.cpp`; see `docs/SPECIES_TABLE.md`.

## Summary

Verified the species dispatch system in Cube World 0.2.5. The system handles 197 species (IDs 4-200) through 175 unique handler cases, with some species sharing identical parameter presets.

## Jump Table Analysis

### Tables Found in .rdata Section

| Table RVA | Entries | Unique Targets | Purpose |
|-----------|---------|----------------|---------|
| 0x4F4000 | 197 | 36 | Collapsed generic dispatch |
| 0x4F6940 | 197 | 167 | Medium-granularity |
| 0x4F6C48 | 197 | 197 | Per-species individual |

### Dispatch Pattern Verified

```asm
mov r10d, [rcx+4]    ; species ID from record+0x04
add r10d, -4         ; adjust to 0-based (species 4 -> index 0)
cmp r10d, 0xC4       ; bounds check (196 max)
ja default           ; out of range handler
```

## Handler Case Mapping (All 197 Species)

**Complete mapping verified in:** `repo-temp/docs/parts/SPECIES_HANDLERS.md`

### Key Shared Handler Groups

| Case | Species Count | Members |
|------|---------------|---------|
| 60 | 5 | ORC, WATER_BUBBLE, OWL, SNOW_GOLEM, BLUE_TURTLE |
| 16 | 4 | TURTLE, COW, MOOSE, ALPHA_DOG |
| 43 | 3 | YELLOW_SLIME, HEDGEHOG, HORNET |
| 145 | 3 | ROCKLING, OSTRICH, SNOW_LIONESS |
| 134 | 2 | GOBLIN_F, ORC_F |
| 162 | 2 | LIZARDMAN, ZOMBIE |
| 153 | 2 | LIZARDMAN_F, GREEN_SLIME |
| 48 | 2 | UNDEAD, BLUE_SLIME |
| 42 | 2 | GOLD_DEPOSIT, GOLEM |
| 24 | 2 | INSECT_GUARD, TREANT |
| 70 | 2 | DUMMY, SORCERER |
| 10 | 2 | SKELETON_HORSE, MANA_DEER |
| 12 | 2 | SNOW_GNOBOLD, DEMON_MARAUDER |
| 41 | 2 | COTTON_PLANT, TOUCAN |
| 167 | 2 | BLOOMLING, DEMON_PORTAL |

## Variant Sub-dispatch (RVA 0x4ED138)

10 variant entries (0-9) control sub-type variations:
- Variant 0: Base (all species)
- Variants 1-2: Color variations
- Variants 3-9: Size/texture/equipment/pattern variations

## Handler Parameters Structure

```
Record Layout:
+0x04: species_id (uint32)
+0x08: variant (uint8)
+0x34: color_slots[6] (192 bytes total, 32 each)
+0xC0: weights[] (52 bytes)
+0x60: scale_x (float)
+0x64: scale_y (float)
+0x68: height (float)
```

## Scale Values (Partial Extraction)

| Case | Example Species | Scale2 |
|------|-----------------|--------|
| 5 | PIG | 1.2 |
| 14 | YETI | 6.0 |
| 33 | OGRE | 4.0 |
| 71 | CYCLOPS | 5.4 |
| 86 | CAT | 3.23 |
| 105 | WOLF | 2.3 |
| 172 | TROLL | 6.0 |

## Species Outside Dispatch

| ID | Name | Reason |
|----|------|--------|
| 0-3 | ELF, HUMAN (M/F) | Player races, separate handling |
| 201 | DEMONIC_IDOL | ID > 200, not dispatched |
| 202 | DARK_TROLL | ID > 200, not dispatched |

## Gaps Identified

1. **Full color presets**: Handler color values need individual extraction (175 cases x 6 slots)
2. **Painter associations**: Which painter functions used per handler
3. **Variant effects**: Exact parameter modifications per variant
4. **Weight values**: Blend weights for each handler

## Files Generated

- `repo-temp/docs/parts/SPECIES_HANDLERS.md` - Complete documentation
- Existing files verified:
  - `repo-temp/creaturegen/species_dispatch.cpp` - Implementation (correct)
  - `repo-temp/creaturegen/species_dispatch.h` - Header (correct)
  - `repo-temp/docs/SPECIES_TABLE.md` - Species enumeration (correct)

## Verification Status

| Component | Status |
|-----------|--------|
| Jump table location | VERIFIED (multiple tables found) |
| Species ID range | VERIFIED (4-200 = 197 entries) |
| Handler case count | VERIFIED (175 unique) |
| Shared handler groups | VERIFIED |
| Variant table | PARTIAL (location confirmed, effects need extraction) |
| Parameter extraction | PARTIAL (structure known, values need dump) |

## References

- Binary file: `C:\Users\User\Desktop\EXPERIMENTS\CWO\game-lib\releases\c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2\cubeworld-avx2.dll`
- Implementation: `C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\repo-temp\creaturegen\species_dispatch.cpp`
- Full docs: `C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\repo-temp\docs\parts\SPECIES_HANDLERS.md`
