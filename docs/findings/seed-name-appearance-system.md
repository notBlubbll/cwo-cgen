# Cube World Seed, Name & Appearance System

**Binary:** `cubeworld-avx2.dll` (SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; `c5c08b24…` is only the legacy release-folder label, not a file hash)  
**RE Source:** `CWO/re/v021/full/export-batch.c`, `race-families.txt`  
**Analysis Date:** 2026-11-28

---

## Executive Summary

Cube World uses a **deterministic seed-based system** for generating both creature **names** and **visual appearance**. The system consists of:

1. **Name Generation**: Race-specific syllable templates expanded by a grammar-driven PRNG
2. **Appearance Generation**: Three 32-bit seeds (Body, Detail, Origin) that fully determine visual appearance
3. **Land Naming**: 20 cultural templates for location/region names

---

## 1. Name Generation System

### 1.1 Core Algorithm

**Function:** `FUN_180208050` @ RVA 0x208050 (1007 bytes)  
**Template Expander:** `FUN_180209b30` @ RVA 0x209b30 (1236 bytes)

The name generator uses a **grammar-based template system**:

```
{A|B|C}  = Pick ONE alternative randomly (seed advances)
[x|y]    = Optional element (taken when hash & 1)
```

### 1.2 Draw-Hash Function (Name PRNG)

Same as the appearance hash - MurmurHash3-style finalizer:

```c
uint32_t nameHash(uint32_t seed) {
    uint32_t h = ((seed >> 16) ^ seed ^ 0x3d) * 9;
    h = (h ^ (h >> 4)) * 0x27d4eb2d;
    h ^= h >> 15;
    return h;
}
```

Each `{...}` group consumes ONE hash iteration. The seed advances through the template, producing deterministic names.

---

## 2. Race Name Templates (201 Races)

### 2.1 Playable Races (0-15)

| Race ID | Name | Gender | Template |
|---------|------|--------|----------|
| 0 | ELF (M) | M | `{AE\|AEL\|CAEL\|EL\|ER\|FAE\|GAL\|ILA\|LAE\|LOR\|NAE\|RHI\|SIL\|TAE\|THA\|VAEL\|YLL}{DAN\|DOR\|DRIS\|LAS\|LION\|LOR\|NAR\|RAS\|REL\|RION\|SEN\|THIR\|VAN\|WEN\|ZAR}` |
| 1 | ELF (F) | F | `{AE\|AEL\|ARA\|ELI\|FAE\|ILA\|LAE\|LIA\|LOR\|LYR\|NAE\|RIA\|SAE\|SIL\|THA\|VAE\|YLL}{DRA\|EL\|LIA\|LIS\|LUNA\|NA\|NIEL\|RA\|RIEL\|SIA\|THA\|VIA\|WEN\|YRA}` |
| 2 | HUMAN (M) | M | `{AL\|AR\|BEN\|COR\|DAR\|ED\|EL\|GAR\|JON\|KA\|LEO\|MAR\|NIK\|OR\|REN\|SAM\|THE\|VAL\|WIL\|YOR}{DAN\|DER\|DREN\|GAN\|IAN\|IC\|IN\|LAN\|MAR\|MON\|NAR\|RIC\|RON\|SEN\|TAN\|TOR\|VAN\|WIN}` |
| 3 | HUMAN (F) | F | `{ADA\|ALI\|AN\|ARI\|BEL\|CLA\|ELI\|EVA\|ISA\|JEN\|KA\|LIA\|MAR\|MEL\|NORA\|SEL\|TAL\|VER\|YSA}{BEL\|DA\|EL\|ENA\|IA\|INA\|IS\|KA\|LIA\|MIRA\|NA\|NEL\|RA\|RIA\|SA\|SEL\|YA}` |
| 4 | DWARF (M) | M | `{BAL\|BAR\|BROM\|DOR\|DUR\|GAR\|GIM\|GRIM\|KAR\|KOR\|MOR\|NOR\|OR\|RAG\|THOR\|TOR\|UR\|VAR}{BART\|BEK\|BOR\|DAN\|DOR\|DRUM\|GAR\|GRIM\|KAR\|KUN\|LOK\|RIN\|THOR\|VAR}` |
| 5 | DWARF (F) | F | `{AL\|BRYN\|DAG\|DOR\|DUR\|FRA\|GRI\|GUN\|HEL\|HIL\|KAR\|MOR\|NUR\|RAG\|THOR\|UR}{A\|DA\|DIS\|DRA\|HILD\|IKA\|IN\|MIRA\|NA\|RIN\|SA\|TRUD\|VAR}` |
| 6 | GOBLIN (M) | M | `{BRA\|CHIK\|DRA\|GRA\|GRI\|KAZ\|KRI\|MOG\|NIK\|RAZ\|RIK\|SKA\|UG\|VRA\|XEL\|ZIK}{BAK\|BO\|DIX\|GAK\|GIX\|KAZ\|KIK\|MOK\|NAX\|NIK\|RIX\|ROK\|TAK\|VOK\|ZIG}` |
| 7 | GOBLIN (F) | F | `{AZ\|CHI\|GRA\|KAZ\|KI\|KRA\|MIA\|NIX\|RAZ\|RI\|SKI\|VEX\|XIA\|ZA\|ZIF\|ZURI}{BA\|BIA\|KA\|KIA\|LA\|LIX\|MA\|MIRA\|NA\|NIA\|RA\|RIA\|XA\|ZIA}` |
| 8 | LIZARDMAN (M) | M | `{AZ\|CHAZ\|DRA\|KAZ\|KRA\|RAZ\|SAZ\|SKA\|SSE\|TAZ\|VRA\|XER\|ZAK\|ZEL\|ZER\|ZHA}{AK\|AX\|EK\|IK\|KOR\|RAX\|REK\|RIX\|TAK\|UX\|ZAR\|ZEK\|ZIC\|ZOR}` |
| 9 | LIZARDMAN (F) | F | `{AZ\|DRA\|IZA\|KAZ\|KIRA\|LIS\|MAY\|RAZ\|SA\|SSE\|VRA\|XIA\|ZA\|ZEL\|ZIRA}{A\|ARA\|IRA\|ISSA\|IYA\|KA\|KIA\|MA\|RA\|RIA\|SA\|YA\|ZIA}` |
| 10 | UNDEAD (M) | M | `{AL\|AZ\|COR\|DEM\|DRA\|KAL\|MAL\|MOR\|MUR\|NAR\|SEV\|THA\|VAR\|VEL\|VOR\|ZUL}{AN\|AR\|DAN\|EN\|IUS\|KOR\|MIR\|OR\|OS\|RAN\|TUS\|VAN\|VOR\|ZAD}` |
| 11 | UNDEAD (F) | F | `{AL\|AZ\|COR\|DEM\|DRA\|KAL\|MAL\|MOR\|MYR\|NAR\|SEV\|THA\|VEL\|VOR\|ZUL}{A\|ARA\|ENA\|IRA\|IS\|KIRA\|MORA\|NA\|RA\|RIA\|TANA\|VIA\|YRA\|ZARA}` |
| 12 | FROGMAN (M) | M | `{BIL\|BUL\|GLO\|GUL\|KRO\|MOK\|MUR\|QUA\|QUI\|RIB\|SLO\|TOB\|WIB\|WOK\|ZIB}{AK\|BIL\|BIT\|BOK\|GUL\|IK\|IP\|LUK\|OK\|RIK\|UB\|UK\|WAK}` |
| 13 | FROGMAN (F) | F | `{BIL\|BUL\|GLO\|GUL\|KRO\|MOK\|MUR\|QUA\|QUI\|RIB\|SLA\|WIB\|WOK\|ZIB}{A\|BIA\|BULA\|IKA\|ILA\|LUA\|MAYA\|MOKA\|RIA\|UBA\|ULA\|WIA}` |
| 14 | ORC (M) | M | `{AG\|BRA\|GAR\|GOR\|GRA\|GRU\|KAR\|KRO\|MOG\|MOR\|NAR\|RAG\|THR\|UG\|UR\|VOR\|ZAG}{AK\|DOK\|GASH\|GOR\|KAZ\|MUK\|RAK\|ROK\|RUK\|TAK\|THAR\|UG\|UR\|ZOR}` |
| 15 | ORC (F) | F | `{AG\|BRA\|GAR\|GRA\|GUR\|KAR\|KRA\|MOG\|MOR\|NAR\|RAG\|SHA\|UG\|URA\|VRA\|ZAG}{A\|ARA\|DA\|GRA\|KA\|KRA\|MA\|RA\|RAH\|SHA\|TA\|THA\|URA\|ZA}` |

### 2.2 Monster Name Template Categories

Monsters share templates across species families:

| Template ID | Races Using It | Template |
|-------------|----------------|----------|
| **ZOMBIE** | 16, 38, 58, 86, 113, 146-148, 154, 184-186, 197 | `{AZ\|DRA\|KEL\|MAL\|MOR\|NEX\|RAV\|SEK\|THA\|VAR\|VOR\|ZUL}{AR\|EK\|EN\|ETH\|IUS\|OR\|OS\|RAN\|US\|VOR}` |
| **PLANT** | 17-20, 27-28, 114-119, 157-162, 188-192 | `{BLO\|BRI\|FER\|FLORA\|LUM\|MOSS\|NIM\|ORA\|PET\|RADI\|SIL\|VERA}{A\|EL\|EN\|I\|IS\|LO\|ON\|RA\|RI\|ULA}` |
| **CRITTER** | 21, 37, 51-54, 92-94 | `{BI\|BEL\|FI\|KI\|LI\|LU\|MI\|MO\|NE\|NI\|NO\|PI\|POM\|RI\|TA\|TI}{A\|EL\|EN\|ET\|I\|IN\|IS\|KA\|LI\|LO\|MI\|O\|RA\|U}` |
| **INSECT** | 22, 66-69, 72-73, 102-105, 156, 192-196 | `{CHI\|DRI\|KRI\|MEX\|NIX\|SKI\|TEK\|THRI\|VEX\|XIK\|ZEK\|ZIX}{AK\|AR\|ET\|IK\|IS\|IX\|OR\|RA\|RI\|TA\|US}` |
| **AQUATIC** | 23, 46, 80-81, 90, 127-137, 155, 172 | `{AQU\|BORA\|COR\|DEL\|ILI\|MAR\|MERA\|NAR\|ORA\|PEL\|SUL\|TAL\|VEL}{A\|AN\|EL\|EN\|IA\|IS\|ON\|OR\|RA\|RIS\|US}` |
| **OGRE** | 25-26, 110-111 | `{BRO\|DRO\|GAR\|GRO\|KRO\|MOG\|OGR\|RAG\|THO\|TOR\|UG\|VOR}{AK\|DOR\|GAM\|GOR\|MOK\|RAK\|RUM\|TH\|UK\|UM}` |
| **ROCK** | 29-35, 61, 107-109 | `{BA\|DOR\|GAL\|GOR\|KAL\|KOR\|MON\|OR\|RUM\|TAL\|TOR\|VAR}{AK\|AN\|EK\|GOR\|ON\|OR\|UM\|UN\|US}` |
| **CANINE** | 40-41, 47-49, 97, 149, 174-178 | `{AR\|BAL\|FEN\|GAR\|KA\|KOR\|RA\|RAN\|RON\|TAR\|VAR\|VEL\|ZOR}{AK\|AN\|AR\|EN\|IK\|IN\|OR\|RA\|UN\|US}` |
| **FELINE** | 42-44, 54-55, 99-101, 139-145, 150-153 | `{ALA\|BRA\|DA\|ELA\|FARA\|GORA\|KA\|LUMA\|MARA\|NELA\|ORA\|TAVA\|VENA}{BA\|DA\|LA\|LO\|NA\|RA\|RI\|RO\|TA\|VA\|YA}` |
| **DESERT** | 50, 144-145, 171, 175-177, 179-181 | `{AZ\|ESH\|KHA\|NA\|NY\|RA\|SA\|SHA\|SHE\|VE\|ZHA}{ARA\|IRI\|ORA\|RA\|RI\|SAA\|VARA\|YRA}` |
| **DEMON** | 59, 83-84, 87-89, 106, 163, 179-183 | `{AZ\|BEL\|DRA\|GOR\|KHA\|MAL\|NAR\|RAZ\|SHA\|THU\|VEX\|ZAR}{AK\|AR\|AZ\|EK\|GOR\|ION\|OTH\|RAK\|US\|ZUL}` |
| **FAIRY** | 59, 85, 86-87, 92-93, 163, 171, 179, 183, 187, 199 | `{AERI\|CA\|ELA\|FIRA\|KIRI\|LIRA\|NAVI\|ORA\|SARI\|TIRI\|VAYA\|ZIRI}{A\|EL\|EN\|IA\|I\|O\|RA\|RI\|SA\|YA}` |
| **NOBLE** (default) | 62, 98 + out-of-range | `{AD\|AL\|CAS\|COR\|DAM\|DRA\|LEV\|LUC\|MAL\|MAR\|NO\|OR\|RAV\|SEV\|SOR\|VAL\|VAR\|VEL}{AR\|EN\|IAN\|IUS\|OR\|OS\|REN\|RIC\|RIN\|ROS\|US\|VAN\|VOR\|YR}` |

### 2.3 Example Names by Race

| Race | Seed | Generated Name |
|------|------|----------------|
| ELF (M, 0) | 12345 | CAELSEN |
| HUMAN (M, 2) | 12345 | SAMSEN |
| ZOMBIE (16) | 777 | ZULUS |
| HEDGEHOG (21) | 42 | NIU |

---

## 3. Full Race Manifest (201 Races)

The game supports **201 race IDs** (0-200), mapped to display names:

### 3.1 Playable Races (0-15)
| ID | G0 (Male) | G1 (Female) |
|----|-----------|-------------|
| 0-1 | ELF | ELF |
| 2-3 | HUMAN | HUMAN |
| 4-5 | DWARF | DWARF |
| 6-7 | GOBLIN | GOBLIN |
| 8-9 | LIZARDMAN | LIZARDMAN |
| 10-11 | UNDEAD | UNDEAD |
| 12-13 | FROGMAN | FROGMAN |
| 14-15 | ORC | ORC |

### 3.2 Monster Races (16-200)
| Model | G0 | G1 |
|-------|----|----|
| 8 | ZOMBIE | GREEN SLIME |
| 9 | BLUE SLIME | PINK SLIME |
| 10 | YELLOW SLIME | HEDGEHOG |
| 11 | HORNET | CRAB |
| 12 | BAT | TROLL |
| 13 | OGRE | BUSH |
| ... | ... | ... |
| 48 | PENGUIN | WEREWOLF |
| 49 | VAMPIRE | PONY |
| 53 | HELL DEMON | GOLEM |
| 97 | WEREWOLF | (97) |
| 98 | VAMPIRE | (98) |
| 99 | DEMON PORTAL | ANGEL |
| 100 | FOREST SPIRIT | (OOB→"") |

**Full list:** See `race-families.txt` (193 entries covering all 201 cases)

---

## 4. Appearance Seed System

### 4.1 Three Seed Components

| Seed | Offset | Controls |
|------|--------|----------|
| **Body** | +0x44 (SlotsA) | Body proportions, main colors, structural variants (horns, ears, tail) |
| **Detail** | +0x48 (SlotsB) | Secondary colors, patterns, markings, accessory colors |
| **Origin** | +0x4C | Equipment generation, spawn position, minor variations |

### 4.2 Wire Protocol (Server → Client)

```
ACTOR record (40 bytes at client state offset 0x38):
  +0x01: Class (1=warrior, 2=rogue, 3=mage, 4=ranger)
  +0x02: Gender (0=male, 1=female)
  +0x04: Model/Race (u32, 0-202)
  +0x0C: Body seed (u32)
  +0x10: Detail seed (u32)
  +0x18: Level (u32)
```

### 4.3 Appearance Hash (Per-Part Variation)

Each body part uses the base seed with a **part-specific salt**:

```c
uint32_t appearance_hash(uint32_t seed, uint32_t part_salt) {
    uint32_t x = seed + part_salt;
    x = (x ^ 0x3d) * 9;
    x = x ^ (x >> 4);
    x = x * 0x27d4eb2d;
    x = x ^ (x >> 15);
    return x;
}

// Part variant = hash % N (where N = number of variants for that part)
```

### 4.4 Documented Part Salts

| Salt | Hex | Part |
|------|-----|------|
| 0x00 | 0 | Base body |
| 0x01 | 1 | Head variant |
| 0x02 | 2 | Limb variant |
| 0xEA | 234 | FUN_180450330 explicit salt |
| 0xC823 | 51235 | FUN_18043bc40 explicit salt |
| 0x5CA1E5 | 6070757 | Body scales (CW3 fix) |

### 4.5 What DOES NOT Affect Appearance

- **Origin seed**: Primarily for equipment/spawn, minimal visual impact
- **Race ID alone**: Same race with different seeds = different appearance
- **Player position**: No effect on appearance seeds

---

## 5. Land/Location Name Generation

### 5.1 System Overview

**Function:** `FUN_1804b78c0` @ RVA 0x4b78c0 (1531 bytes)

The game has **20 cultural templates** for naming locations, each with 2-3 syllable groups:

### 5.2 The 20 Land Cultures

| Culture | Style | Template |
|---------|-------|----------|
| 0 | ELVISH | `{AELA\|ALBA\|ELI\|...}{DOR\|LIA\|MERE\|...}` |
| 1 | CELTIC | `{ARD\|BRAE\|CAER\|DUN\|GLEN\|...}{ACH\|AN\|EN\|...}` |
| 2 | SYLVAN | `{AEL\|EIL\|ELA\|FAY\|...}{ADOR\|ARIA\|EN\|...}` |
| 3 | ARABIAN | `{AL\|AZ\|BA\|DAR\|HAS\|...}{A\|I\|U}{BAN\|DOR\|IM\|...}` |
| 4 | NORSE | `{FRO\|HRA\|ISA\|KAL\|NOR\|...}{DAL\|FELL\|GAR\|HEIM\|...}` |
| 5 | FROST | `{EIR\|FEN\|FRO\|GLIM\|HAIL\|...}{DALE\|HOLM\|LUND\|...}` |
| 6 | DWARVEN | `{BAR\|DUR\|GAR\|GRIM\|...}{AK\|AN\|DUN\|GARD\|...}` |
| 7 | VOLCANIC | `{ASH\|BRIM\|CIN\|EMBER\|IGN\|...}{AR\|AX\|DRA\|GOR\|...}` |
| 8 | DARK | `{DRA\|DREAD\|DUSK\|GRAV\|MAL\|...}{ACH\|AR\|ETH\|GARD\|...}` |
| 9 | SHADOW | `{BLACK\|BRAM\|DUSK\|GLOAM\|...}{BORNE\|FELL\|HOLLOW\|...}` |
| 10 | JUNGLE | `{AMA\|CHA\|IXA\|JA\|KA\|...}{BA\|KA\|LA\|...}{A\|I\|O\|...}` |
| 11 | SAVANNA | `{AKA\|AMBA\|KALA\|KASA\|...}{BA\|DA\|KA\|...}` |
| 12 | CANYON | `{ARA\|BRAK\|CARA\|KOR\|...}{DO\|DAN\|GOR\|...}` |
| 13 | OCEAN | `{AE\|AZU\|COR\|DEL\|MAR\|...}{A\|E\|I\|...}{DRA\|LIS\|MERE\|...}` |
| 14 | DRAGON | `{AER\|DRAK\|KAR\|KOR\|...}{AK\|AX\|GOR\|...}` |
| 15 | ISLAND | `{AMA\|CORA\|KAI\|LUMA\|...}{BA\|KAI\|LA\|...}` |
| 16 | MEADOW | `{AELA\|BELA\|ELDA\|LORA\|...}{DOR\|LIA\|MERE\|...}` |
| 17 | TUNDRA | `{EIR\|FRO\|HRA\|ISA\|...}{DAL\|FELL\|HEIM\|...}` |
| 18 | FOREST | `{AEL\|EIL\|FAY\|LOR\|...}{ARIA\|EN\|ETH\|...}` |
| 19 | MOUNTAIN | `{BAR\|DUR\|GAR\|KAR\|...}{AK\|AN\|GOR\|...}` |

### 5.3 Culture Selection

Currently: `culture = nameHash(locationSeed) % 20`

The official client uses region/biome data to select culture, but the exact driver is not fully reversed.

---

## 6. Additional Appearance Modifiers

### 6.1 AppearanceFlags (Bitfield at entity struct)

| Flag | Value | Effect |
|------|-------|--------|
| Quadruped | 0x01 | Four-legged locomotion |
| Unarmored | 0x02 | No armor rendering |
| Large | 0x04 | 1.5x size multiplier |
| Giant | 0x08 | 15x size multiplier |
| Boss | 0x10 | 10x size multiplier |
| SuppressHairDebris | 0x20 | No hair particles |

### 6.2 Size Variations

**Function:** `FUN_140e40` (dimension switch)

- 5 discrete dimension presets (13-21 voxels base)
- Per-entity 3-float scale at struct offset +0x58..+0x60
- Default Z height: 1.8f

### 6.3 Expression States

- Expression state: `uint32_t` at entity offset +0x24
- Published/applied key pairs at creature record +0x904/+0x914

### 6.4 Equipment Slots (10 total)

| Slot | Location |
|------|----------|
| 0 | Neck |
| 1 | Shoulder |
| 2 | Chest |
| 3 | Hand |
| 4 | Left finger |
| 5 | Right finger |
| 6 | Left weapon |
| 7 | Right weapon |
| 8 | Foot |
| 9 | Pet |

---

## 7. Implementation Example

### 7.1 Generating a Creature Name

```cpp
std::string generateName(uint32_t raceId, uint32_t seed) {
    const char* template = getRaceTemplate(raceId);
    std::string result;
    
    while (*template) {
        if (*template == '{') {
            // Parse alternatives
            std::vector<std::string> alts = parseAlternatives(template);
            uint32_t h = nameHash(seed);
            seed = h;  // Advance seed
            result += alts[h % alts.size()];
        } else if (*template == '[') {
            // Optional element
            std::vector<std::string> opts = parseOptional(template);
            uint32_t h = nameHash(seed);
            seed = h;
            if (h & 1) result += opts[0];
        } else {
            result += *template;
        }
        template++;
    }
    return result;
}
```

### 7.2 Generating Appearance Variants

```cpp
struct CreatureAppearance {
    uint8_t bodyVariant;      // hash(bodySeed + 0) % bodyVariants
    uint8_t headVariant;      // hash(bodySeed + 1) % headVariants
    uint8_t limbVariant;      // hash(bodySeed + 2) % limbVariants
    uint32_t primaryColor;    // Derived from bodySeed
    uint32_t secondaryColor;  // Derived from detailSeed
    uint32_t markingPattern;  // Derived from detailSeed + salt
};

CreatureAppearance generateAppearance(uint32_t bodySeed, uint32_t detailSeed, uint32_t raceId) {
    CreatureAppearance app;
    app.bodyVariant = appearance_hash(bodySeed, 0) % getBodyVariants(raceId);
    app.headVariant = appearance_hash(bodySeed, 1) % getHeadVariants(raceId);
    app.limbVariant = appearance_hash(bodySeed, 2) % getLimbVariants(raceId);
    // ... color derivation from seed
    return app;
}
```

---

## 8. Summary

| System | Input | Output |
|--------|-------|--------|
| **Creature Name** | Race ID + Seed | Deterministic name string |
| **Body Appearance** | Body seed + Race | Body proportions, main colors |
| **Detail Appearance** | Detail seed + Race | Patterns, markings, accessories |
| **Location Name** | Location seed + Culture | Deterministic place name |

**Key Insight**: Both name and appearance generation use the **same underlying hash function** (MurmurHash3 finalizer), but with different templates and salt offsets. This creates billions of unique combinations from simple 32-bit seeds.
