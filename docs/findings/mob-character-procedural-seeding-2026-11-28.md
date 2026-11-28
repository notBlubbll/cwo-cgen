# Cube World Procedural Mob & Character Appearance System

**Date:** 2026-11-28  
**Binary:** cubeworld-avx2.dll (build c5c08b24)  
**Source:** RE artifacts in `CWO/re/v021/`, emulator code in `CWO/WollayEmu.Game/`

## Executive Summary

Cube World uses **two 32-bit seeds** combined into a **64-bit seed** to determine creature appearance:
- **Body** (u32): Controls body proportions, main colors, and structural variants
- **Detail** (u32): Controls secondary colors, patterns, and accessory details

**⚠️ CORRECTION:** Origin (u32) does **NOT** affect creature appearance. It is used for:
- **Spawn location** (maps to world coordinates via `ForOrigin()`)
- **Equipment/gear generation** (mixed into gear seed calculation)

The game's `creaturegen::generator` function at RVA 0x13A5A0 takes these seeds and deterministically produces voxel-based creature models using a hash-based PRNG.

---

## 1. Wire Protocol (Server → Client)

### Character Card Structure (CustomChar in emulator)

| Offset | Field | Size | Description |
|--------|-------|------|-------------|
| 0x38 | ACTOR record | 40B | Contains class, gender, race, body/detail vars |
| 0x39 | Class | u8 | 1=warrior, 2=rogue, 3=mage, 4=ranger |
| 0x3A | Gender | u8 | 0=male, 1=female |
| 0x3C | Model | u32 | Race/species ID (0-202) |
| 0x44 | SlotsA/Body | u32 | Body variation seed |
| 0x48 | SlotsB/Detail | u32 | Detail variation seed |

### Protocol Tags

```
0x000E = ACTOR record (40 bytes at client state offset 0x38)
         - byte @+1: class
         - byte @+2: gender
         - u32 @+4: race/model
         - u32 @+12: body variation
         - u32 @+16: detail variation
         - u32 @+24: level
         
0x0011 = Subject ID / slot ID
0x0012 = Counter (also carries body,detail in some contexts)
```

### MobForm025 Record (Emulator)

```csharp
internal sealed record MobForm025(
    string Species,      // Display name
    uint TypeClass,      // Type | (class << 8)
    uint Model,          // 0-202 model ID
    uint Variant,        // Sub-variant (usually 0)
    uint PlacementMask,  // Terrain placement flags
    uint Body,           // Body seed
    uint Detail,         // Detail seed
    uint Origin,         // Origin seed (for gear generation)
    uint Level,          // Creature level
    uint LifeBits,       // HP as IEEE float bits
    uint Resource,       // MP/resource
    uint Flags,          // Behavior flags
    uint Mode            // AI mode
);
```

---

## 2. Client-Side Generation Pipeline

### The Generator Function (creaturegen::generator)

**Location:** `FUN_18013A5A0` (RVA 0x13A5A0, ~55 KB region)

**Signature:**
```cpp
std::function<void(plasma::sprite&)> creaturegen::plasma::generator(const parameters&)
```

**Input Record (0x718 = 1816 bytes):**

| Offset | Field | Description |
|--------|-------|-------------|
| +0x04 | Species ID | Valid 4..200 (197 species) |
| +0x08 | Seed (u64) | **64-bit seed** = `Body \| (Detail << 32)` |
| +0x60 | Body Scale | Computed by generator |
| +0x68 | Height | Computed by generator |

**Note:** The seed is 64-bit, combining Body (low 32 bits) and Detail (high 32 bits).
Origin is NOT passed to the generator - it's used for spawn location only.

**Species Dispatch:**
- 197-entry jump table at RVA 0x4ECB14
- 137 unique parameter cases (many species share presets)
- Variant byte dispatch: 10-entry table at 0x4ED138

### Hash/PRNG Function

The appearance hash used throughout the painter system:

```c
uint32_t appearance_hash(uint32_t seed, uint32_t part_salt) {
    uint32_t x = seed + part_salt;
    x = (x ^ 0x3d) * 9;
    x = x ^ (x >> 4);
    x = x * 0x27d4eb2d;
    x = x ^ (x >> 15);
    return x;
}

// Usage: hash % N gives the variant index for each part
```

### Paint Pipeline

1. **Species case** fills a paint-params record:
   - Colors at offsets +0x34..+0xD4 (32-byte slots)
   - Weights at offsets +0xC0..+0xF4
   - Default value: -6.0f at +0x0

2. **Variant dispatch** constructs the painter functor:
   - Captures 16 bytes of params + seed
   - Self-reference at +0x38

3. **Painter invoked** with `plasma::sprite&` to rasterize voxels

### The 33 Painter Functions

Located in region 0x180416850..0x18044CCA0:

| Function | Description |
|----------|-------------|
| FUN_18044ab80 | Base body voxel rasterizer (w=hash%3+11, h=hash%5+13) |
| FUN_180443f90 | Complex body (~2588 lines) |
| FUN_1803b2860 | Part painter 1 |
| FUN_18043bb30 | Part painter 2 |
| FUN_1803c41c0 | Part painter 3 |
| ... | (33+ total painters) |

---

## 3. Spawn/Update Flow

### Character Creation (Player Init)

**Function:** `FUN_180147080` (28 KB)

1. Seeds sourced from doubles at game+0x100272b0/+0x100272b8
2. Multiplied by 2^32, stored at +0x443ad8/+0x443ae0
3. Calls `FUN_18013A580(game+0x443AB8)` to normalize
4. Checks 33-slot render table at game+0x10088308

### Creature State Init

**Function:** `FUN_1802C3C30` (2692 B)

1. Category dispatch via jump table at DAT_180504e18
2. Sets behavior flags at +0x78, +0x9c8, +0x9d0, +0x9d4
3. Calls generator + `FUN_1801394d0`

### Entity Visual Update (THE Regenerate Trigger)

**Function:** `FUN_18047F340` (3882 B)

1. Memcpy 0x718 record from entity list
2. Compare identity keys:
   - entity+0x3748 vs rec[2]
   - entity+0x3738 vs rec[6] (Body)
   - entity+0x373c vs rec[7] (Detail)
   - entity+0x3740 vs rec[8]
   - etc.
3. ANY change triggers `FUN_18013A5a0(&record, entity+0x3560)`
4. Paint cache stored at entity+0x3560

---

## 4. Replication Recipe

To replicate the game's procedural generation 1:1:

### Step 1: Build the Parameters Record

```c
struct CreatureParams {
    uint8_t pad[4];
    uint32_t species_id;    // +0x04: 4..200
    uint8_t pad2[8];
    uint32_t seed;          // +0x10: Body seed
    // ... rest filled by normalizer
};
```

### Step 2: Call the Normalizer

```c
// FUN_18013A580 normalizes the record
void normalize_creature(CreatureParams* record) {
    // This fills +0x60 scale, +0x68 height
    // and species-specific parameters
}
```

### Step 3: Generate Paint Data

```c
// FUN_18013A5A0 generates the actual voxel colors
void generate_creature(CreatureParams* record, PaintOutput* paint) {
    // Species dispatch via jump table
    // Each species has 1-5 variant sub-cases
    // Uses hash(seed + part_salt) % N for each part
}
```

### Step 4: Write to Entity

```c
struct EntityVisuals {
    // Identity keys at entity+0x3738..0x3774
    uint32_t unknown1;      // +0x3738
    uint32_t body;          // +0x373c (triggers repaint on change)
    uint32_t detail;        // +0x3740
    uint16_t flags1;        // +0x3742
    // ...
    
    // Paint cache at entity+0x3560
    PaintCache paint;
};
```

---

## 5. Seed Examples from Stock Looks

From `GalleryStockLooks025.json`:

| Model | Species | TypeClass | Body | Detail | Origin |
|-------|---------|-----------|------|--------|--------|
| 0 | Elf (m) | 0 | 0x07B63E6A | 0x135A5934 | 0xACD3B2B0 |
| 1 | Elf (f) | 515 | 0x80DD40EA | 0xD50E7F3F | 0xEBF57F5F |
| 2 | Elf (m) | 0 | 0x878E2B17 | 0x2535D722 | 0xBEB8D646 |
| 51 | Cat | 5 | 0x4CE20B34 | 0x63AE9B55 | 0x41AA3D10 |
| 54 | Pig | 5 | 0xAA316FEB | 0xC1032BC3 | 0xB563ADF1 |
| 65 | Gnobold | 1 | 0x094E9AB7 | 0x4D595F43 | 0x642CF36B |
| 194 | Snail | 1 | 0xD18D00D8 | 0xB4EB2DE9 | 0x6AA3DD05 |

---

## 6. MobEncounters025.cs: Server-Side Generation

The emulator generates mob packs with deterministic seeds:

```csharp
// From MobEncounters025.cs
private static ulong Mix(ulong value) {
    unchecked {
        value += 0x9e3779b97f4a7c15ul;
        value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ul;
        value = (value ^ (value >> 27)) * 0x94d049bb133111ebul;
        return value ^ (value >> 31);
    }
}

// Regional pack selection
ulong regionXY = ((ulong)(tileX >> 2) << 32) | (uint)(tileY >> 2);
ulong region = Mix(regionXY ^ Mix(worldSeed));
var pack = RegionalPack(region, site);
```

Each pack member has pre-recorded Body/Detail/Origin from stock captures:

```csharp
private static readonly Pack Cat117 = new("Cat", 51, 5, 2, 1,
    new Member(0, 0, 0xcbc365b5, 0x8d1a82ff, 0xbc74a809, 0x4388503f, Mask: 0));
//                      ^Body       ^Detail    ^Origin    ^LifeBits
```

---

## 7. What Each Seed Controls

### Body Seed (SlotsA)
- **Primary body proportions** (height, width ratios)
- **Main body colors** (fur, skin, scales primary hue)
- **Structural variants** (horn shapes, ear types, tail styles)
- **Limb proportions** (arm/leg length ratios)

### Detail Seed (SlotsB)
- **Secondary colors** (spots, stripes, markings)
- **Pattern distribution** (where markings appear)
- **Accessory colors** (claws, eyes, teeth)
- **Texture details** (roughness, sheen variations)

### Origin Seed
- **Equipment generation** (starter gear seeds)
- **Name generation** (combined with race templates)
- **Spawn position variations** (minor offsets)
- Less impact on visual appearance than Body/Detail

---

## 8. Implementation Notes

### Gallery Clone Behavior

When a player clicks an exhibit in the creature gallery:
1. The exhibit's current Body/Detail seeds are captured
2. These are stored in `DisplayForm.Seeds`
3. The player's visual appearance temporarily uses these seeds
4. Original seeds restore on character selection

### Render Table

- 33-slot table at game+0x10088308
- 32-byte stride per entry
- Used for render-thread scheduling

### Entity Paint Cache

- Located at entity+0x3560
- Contains the final voxel color data
- Regenerated whenever identity keys change

---

## References

- `CWO/re/v021/` - Ghidra decompilation artifacts
- `CWO/.opencode-findings/creaturegen-spawn-api.md` - Detailed RE notes
- `CWO/WollayEmu.Game/MobEncounters025.cs` - Server-side mob generation
- `CWO/WollayEmu.Game/CreatureTestWorld025.cs` - Gallery implementation
- `CWO/WollayEmu.Game/Models.cs` - CustomChar structure
- `GalleryStockLooks025.json` - Stock appearance samples
