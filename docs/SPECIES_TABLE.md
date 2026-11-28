# Species Table

Complete enumeration of all 203 creature models in Cube World, extracted from `cubeworld-avx2.dll`.

## Overview

- **Total Models:** 203 (IDs 0-202)
- **Creaturegen Range:** 4-200 (197 valid species for procedural generation)
- **Unique Handlers:** 175 (many species share parameter presets)
- **Jump Table RVA:** 0x4ECB14

## Playable Races (IDs 0-15)

| ID | Name | Gender | Scale | Notes |
|----|------|--------|-------|-------|
| 0 | ELF | Male | 1.0 | Long pointed ears |
| 1 | ELF_F | Female | 1.0 | |
| 2 | HUMAN | Male | 1.0 | 10% bald |
| 3 | HUMAN_F | Female | 1.0 | |
| 4 | DWARF | Male | 0.8 | 50% bald, goblin haircuts |
| 5 | DWARF_F | Female | 0.8 | |
| 6 | GOBLIN | Male | 0.9 | Green skin |
| 7 | GOBLIN_F | Female | 0.9 | |
| 8 | LIZARDMAN | Male | 1.0 | Scaled skin, snout |
| 9 | LIZARDMAN_F | Female | 1.0 | |
| 10 | UNDEAD | Male | 1.0 | 50% angry expression |
| 11 | UNDEAD_F | Female | 1.0 | |
| 12 | FROGMAN | Male | 1.0 | Wide mouth, snout |
| 13 | FROGMAN_F | Female | 1.0 | |
| 14 | ORC | Male | 1.1 | Tusks, large ears |
| 15 | ORC_F | Female | 1.1 | |

## Monsters (IDs 16-50)

| ID | Name | Scale | Category |
|----|------|-------|----------|
| 16 | ZOMBIE | 1.0 | Undead |
| 17 | GREEN_SLIME | 1.5 | Slime |
| 18 | BLUE_SLIME | 1.5 | Slime |
| 19 | PINK_SLIME | 1.5 | Slime |
| 20 | YELLOW_SLIME | 1.5 | Slime |
| 21 | HEDGEHOG | 2.0 | Beast |
| 22 | HORNET | 3.6 | Insect |
| 23 | CRAB | 2.0 | Crustacean |
| 24 | BAT | 2.5 | Flying |
| 25 | TROLL | 6.0 | Giant |
| 26 | OGRE | 5.0 | Giant |
| 37 | MOLE | 1.5 | Beast |
| 38 | SKELETON | 1.0 | Undead |
| 42 | SKULL_BULL | 3.0 | Boss |
| 46 | TURTLE | 2.0 | Beast |
| 49 | WOLF | 2.3 | Beast |
| 50 | PANTHER | 2.5 | Beast |

## Pets & Animals (IDs 40-80)

| ID | Name | Scale | Tameable |
|----|------|-------|----------|
| 40 | COLLIE | 2.0 | Yes |
| 41 | SHEPHERD_DOG | 2.0 | Yes |
| 43 | ALPACA | 2.5 | Yes |
| 44 | BROWN_ALPACA | 2.5 | Yes |
| 47 | TERRIER | 2.0 | Yes |
| 48 | SCOTTISH_TERRIER | 2.0 | Yes |
| 51 | CAT | 3.23 | Yes |
| 52 | BROWN_CAT | 3.23 | Yes |
| 53 | WHITE_CAT | 3.23 | Yes |
| 54 | PIG | 1.2 | Yes |
| 55 | SHEEP | 1.5 | Yes |
| 56 | BUNNY | 1.1 | Yes |
| 64 | MONKEY | 1.5 | Yes |
| 68 | CROW | 2.5 | No |
| 69 | CHICKEN | 2.0 | No |
| 70 | SEAGULL | 2.5 | No |
| 71 | PARROT | 2.5 | Yes |
| 79 | PEACOCK | 2.5 | No |
| 80 | FROG | 1.0 | No |

## Insects (IDs 72-74, 102-105)

| ID | Name | Scale |
|----|------|-------|
| 72 | FLY | 3.0 |
| 73 | MIDGE | 2.5 |
| 74 | MOSQUITO | 2.5 |
| 102 | BARK_BEETLE | 3.0 |
| 103 | FIRE_BEETLE | 3.0 |
| 104 | SNOUT_BEETLE | 3.0 |
| 105 | LEMON_BEETLE | 3.0 |

## Bosses & Special (IDs 85-115)

| ID | Name | Scale | Type |
|----|------|-------|------|
| 88 | MINOTAUR | 4.0 | Boss |
| 97 | WEREWOLF | 3.0 | Boss |
| 98 | VAMPIRE | 1.5 | Boss |
| 106 | HELL_DEMON | 5.0 | Boss |
| 107 | GOLEM | 4.0 | Boss |
| 108 | EMBER_GOLEM | 4.5 | Boss |
| 109 | SNOW_GOLEM | 4.5 | Boss |
| 110 | YETI | 5.0 | Boss |
| 111 | CYCLOPS | 5.5 | Boss |
| 112 | MAMMOTH | 5.0 | Boss |
| 113 | LICH | 2.0 | Boss |

## Aquatic Creatures (IDs 127-145)

| ID | Name | Scale |
|----|------|-------|
| 127 | BLUE_FISH | 2.0 |
| 128 | YELLOW_FISH | 2.0 |
| 129 | SEAHORSE | 2.0 |
| 130 | MERMAID | 1.0 |
| 131 | MERMAN | 1.0 |
| 132 | SHARK | 3.0 |
| 135 | PIRANHA | 1.5 |
| 136 | BLOW_FISH | 2.0 |
| 139 | CLOWNFISH | 1.5 |
| 140 | JELLYFISH | 2.0 |
| 141 | SWORDFISH | 2.5 |
| 142 | ANGLER_FISH | 2.0 |
| 143 | CUTTLEFISH | 2.0 |

## Dragons (IDs 155-170)

| ID | Name | Scale | Element |
|----|------|-------|---------|
| 155 | DRAGON | 6.0 | Fire |
| 156 | FIRE_DRAGON | 6.5 | Fire |
| 157 | FROST_DRAGON | 6.5 | Ice |
| 158 | EARTH_DRAGON | 6.5 | Earth |
| 159 | THUNDER_DRAGON | 6.5 | Lightning |
| 160 | DARK_DRAGON | 7.0 | Dark |

## Environment Objects (IDs 27-36, 114-126)

| ID | Name | Type |
|----|------|------|
| 27 | BUSH | Plant |
| 28 | SNOW_BUSH | Plant |
| 29 | IRON_DEPOSIT | Ore |
| 30 | SILVER_DEPOSIT | Ore |
| 31 | GOLD_DEPOSIT | Ore |
| 32 | EMERALD_DEPOSIT | Ore |
| 33 | SAPPHIRE_DEPOSIT | Ore |
| 34 | RUBY_DEPOSIT | Ore |
| 35 | DIAMOND_DEPOSIT | Ore |
| 36 | WATER_BUBBLE | Effect |
| 114 | SNOW_BERRY_BUSH | Plant |
| 115 | COTTON_PLANT | Plant |
| 119 | GINSENG | Plant |
| 120 | CACTUS | Plant |
| 121 | THORN_TREE | Plant |

## Handler Groups (Shared Presets)

Many species share identical rendering parameters:

### 5 Species Share Handler
- ORC, WATER_BUBBLE, OWL, SNOW_GOLEM, BLUE_TURTLE

### 4 Species Share Handler  
- TURTLE, COW, MOOSE, ALPHA_DOG

### 3 Species Share Handler
- YELLOW_SLIME, HEDGEHOG, HORNET
- ROCKLING, OSTRICH, SNOW_LIONESS

### 2 Species Share Handler (examples)
- GOBLIN_F / ORC_F
- LIZARDMAN / ZOMBIE
- GOLD_DEPOSIT / GOLEM

## Species ID Formula

For humanoid races:
```
species_id = 2 * race_number + gender_bit
```

Where:
- `race_number`: 0=Elf, 1=Human, 2=Dwarf, 3=Goblin, 4=Lizard, 5=Undead, 6=Frog, 7=Orc
- `gender_bit`: 0=Male, 1=Female

Example: Female Human = 2 * 1 + 1 = 3

## Creaturegen Dispatch

The species switch validates IDs 4-200:
```asm
mov r10d, [rcx+4]    ; species id
add r10d, -4         ; adjust to 0-based
cmp r10d, 0xC4       ; check bounds (196)
ja default           ; out of range
```

IDs 0-3 (Elf/Human male/female) are handled separately as player characters.

---

*Extracted from cubeworld-avx2.dll at RVA 0x4ECB14*
