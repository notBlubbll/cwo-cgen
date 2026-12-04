# Species Table

Complete enumeration of all 203 creature models in Cube World 0.2.5, extracted from `cubeworld-avx2.dll` and cross-checked against `creaturegen/creature_models.json`. (An earlier revision named `CreatureModels025.json` as the cross-check; no file of that name exists in this repository.)

## Overview

- **Total Models:** 203 (IDs 0-202)
- **Creaturegen Dispatch Range:** 4-202 (199 ids with a jump-table entry; see "Creaturegen Dispatch" below). The hand port's `species_dispatch.h` still uses 4-200.
- **Distinct Handlers:** 137 + 1 default (138 distinct jump targets at VA `0x180506C10`)
- **Jump Table VA:** `0x180506C10` (RVA `0x506C10`) — 199 signed rel32 entries

*(An earlier revision of this overview said "Creaturegen Range 4-200 (197 valid species)", "175 unique handlers" and "Jump Table RVA 0x4ECB14". All three were wrong; see "Creaturegen Dispatch" below.)*

## Model Number Formula

```
model_number = 2 * race + lowBit
```
Where `lowBit` is 0 or 1 (often male/female or variant A/B).

## Complete Species List (Verified from Binary)

### Playable Races (IDs 0-15)

| ID | Name | Variant | Notes |
|----|------|---------|-------|
| 0 | ELF | Male | Long pointed ears |
| 1 | ELF (f) | Female | |
| 2 | HUMAN | Male | 10% bald |
| 3 | HUMAN (f) | Female | |
| 4 | DWARF | Male | 50% bald, goblin haircuts |
| 5 | DWARF (f) | Female | |
| 6 | GOBLIN | Male | Green skin |
| 7 | GOBLIN (f) | Female | |
| 8 | LIZARDMAN | Male | Scaled skin, snout |
| 9 | LIZARDMAN (f) | Female | |
| 10 | UNDEAD | Male | 50% angry expression |
| 11 | UNDEAD (f) | Female | |
| 12 | FROGMAN | Male | Wide mouth |
| 13 | FROGMAN (f) | Female | |
| 14 | ORC | Male | Tusks, large ears |
| 15 | ORC (f) | Female | |

### Monsters & Slimes (IDs 16-27)

| ID | Name | Category |
|----|------|----------|
| 16 | ZOMBIE | Undead |
| 17 | GREEN SLIME | Slime |
| 18 | BLUE SLIME | Slime |
| 19 | PINK SLIME | Slime |
| 20 | YELLOW SLIME | Slime |
| 21 | HEDGEHOG | Beast |
| 22 | HORNET | Insect |
| 23 | CRAB | Crustacean |
| 24 | BAT | Flying |
| 25 | TROLL | Giant |
| 26 | OGRE | Giant |
| 27 | BUSH | Plant |

### Environment & Deposits (IDs 28-37)

| ID | Name | Type |
|----|------|------|
| 28 | SNOW BUSH | Plant |
| 29 | IRON DEPOSIT | Ore |
| 30 | SILVER DEPOSIT | Ore |
| 31 | GOLD DEPOSIT | Ore |
| 32 | EMERALD DEPOSIT | Ore |
| 33 | SAPPHIRE DEPOSIT | Ore |
| 34 | RUBY DEPOSIT | Ore |
| 35 | DIAMOND DEPOSIT | Ore |
| 36 | WATER BUBBLE | Effect |
| 37 | MOLE | Beast |

### Skeletons & Dogs (IDs 38-49)

| ID | Name |
|----|------|
| 38 | SKELETON |
| 39 | OLD MAN |
| 40 | COLLIE |
| 41 | SHEPHERD DOG |
| 42 | SKULL BULL |
| 43 | ALPACA |
| 44 | BROWN ALPACA |
| 45 | EGG |
| 46 | TURTLE |
| 47 | TERRIER |
| 48 | SCOTTISH TERRIER |
| 49 | WOLF |

### Cats & Small Animals (IDs 50-59)

| ID | Name |
|----|------|
| 50 | PANTHER |
| 51 | CAT |
| 52 | BROWN CAT |
| 53 | WHITE CAT |
| 54 | PIG |
| 55 | SHEEP |
| 56 | BUNNY |
| 57 | PORCUPINE |
| 58 | FRIGHTENER |
| 59 | SAND HORROR |

### Humanoids & Gnolls (IDs 60-67)

| ID | Name |
|----|------|
| 60 | WIZARD |
| 61 | ROCKLING |
| 62 | GNOLL |
| 63 | POLAR GNOLL |
| 64 | MONKEY |
| 65 | GNOBOLD |
| 66 | INSECTOID |
| 67 | INSECT GUARD |

### Birds (IDs 68-79)

| ID | Name |
|----|------|
| 68 | CROW |
| 69 | CHICKEN |
| 70 | SEAGULL |
| 71 | PARROT |
| 72 | FLY |
| 73 | MIDGE |
| 74 | MOSQUITO |
| 75 | PLAIN RUNNER |
| 76 | LEAF RUNNER |
| 77 | SNOW RUNNER |
| 78 | DESERT RUNNER |
| 79 | PEACOCK |

### Amphibians & Reptiles (IDs 80-85)

| ID | Name |
|----|------|
| 80 | FROG |
| 81 | DUCKBILL |
| 82 | CROCODILE |
| 83 | ANUBIS |
| 84 | HORUS |
| 85 | JESTER |

### Magical Creatures (IDs 86-91)

| ID | Name |
|----|------|
| 86 | SPECTRINO |
| 87 | DJINN |
| 88 | MINOTAUR |
| 89 | IMP |
| 90 | SQUID |
| 91 | BITER |

### Forest Animals (IDs 92-99)

| ID | Name |
|----|------|
| 92 | KOALA |
| 93 | SQUIRREL |
| 94 | RACCOON |
| 95 | OWL |
| 96 | PENGUIN |
| 97 | WEREWOLF |
| 98 | VAMPIRE |
| 99 | PONY |

### Large Animals (IDs 100-107)

| ID | Name |
|----|------|
| 100 | CAMEL |
| 101 | COW |
| 102 | BARK BEETLE |
| 103 | FIRE BEETLE |
| 104 | SNOUT BEETLE |
| 105 | LEMON BEETLE |
| 106 | HELL DEMON |
| 107 | GOLEM |

### Golems & Giants (IDs 108-113)

| ID | Name |
|----|------|
| 108 | EMBER GOLEM |
| 109 | SNOW GOLEM |
| 110 | YETI |
| 111 | CYCLOPS |
| 112 | MAMMOTH |
| 113 | LICH |

### Plants (IDs 114-121)

| ID | Name |
|----|------|
| 114 | SNOW BERRY BUSH |
| 115 | COTTON PLANT |
| 116 | SCRUB |
| 117 | COBWEB SCRUB |
| 118 | FIRE SCRUB |
| 119 | GINSENG |
| 120 | CACTUS |
| 121 | THORN TREE |

### Objects & Training (IDs 122-126)

| ID | Name |
|----|------|
| 122 | SCARE CROW |
| 123 | AIM |
| 124 | DUMMY |
| 125 | VASE |
| 126 | BOMB |

### Aquatic Creatures (IDs 127-137)

| ID | Name |
|----|------|
| 127 | BLUE FISH |
| 128 | YELLOW FISH |
| 129 | SEAHORSE |
| 130 | MERMAID |
| 131 | MERMAN |
| 132 | SHARK |
| 133 | LANTERN FISH |
| 134 | MAW FISH |
| 135 | PIRANHA |
| 136 | BLOW FISH |
| 137 | BEAVER |

### Safari Animals (IDs 138-153)

| ID | Name |
|----|------|
| 138 | MOOSE |
| 139 | ZEBRA |
| 140 | ELEPHANT |
| 141 | ICELING |
| 142 | RHINO |
| 143 | OSTRICH |
| 144 | LION |
| 145 | LIONESS |
| 146 | SKELETON KNIGHT |
| 147 | SKELETON HORSE |
| 148 | SORCERER |
| 149 | HYENA |
| 150 | GIRAFFE |
| 151 | WARTHOG |
| 152 | ANTELOPE |
| 153 | MAKAKE |

### Skeletons & Lava (IDs 154-163)

| ID | Name |
|----|------|
| 154 | SKELETON DOG |
| 155 | LAVA TURTLE |
| 156 | MANTIS |
| 157 | PLANT CREATURE |
| 158 | RADISH CREATURE |
| 159 | RADISH CREATURE SPROUT |
| 160 | PLANT CREATURE SPROUT |
| 161 | ONIONLING |
| 162 | DESERT ONIONLING |
| 163 | SEEKER |

### Baby Animals & Pirates (IDs 164-177)

| ID | Name |
|----|------|
| 164 | BABY ELEPHANT |
| 165 | BABY MAMMOTH |
| 166 | PIRATE |
| 167 | PIRATE (f) |
| 168 | PIRATE CAPTAIN |
| 169 | FLAMINGO |
| 170 | TOUCAN |
| 171 | SILVER LION |
| 172 | BLUE TURTLE |
| 173 | SNOW GNOBOLD |
| 174 | SAVAGE DOG |
| 175 | SNOW LION |
| 176 | SNOW LIONESS |
| 177 | SNOW LEOPARD |

### Dark Creatures (IDs 178-202)

| ID | Name |
|----|------|
| 178 | ALPHA DOG |
| 179 | FLYING EYE |
| 180 | DEMON MARAUDER |
| 181 | DARK CULTIST |
| 182 | DARK CULTIST (f) |
| 183 | CRAWLER |
| 184 | NECROMANCER |
| 185 | TREANT |
| 186 | WRAITH |
| 187 | MANA DEER |
| 188 | CHILING |
| 189 | CHILING SPROUT |
| 190 | HABANERO |
| 191 | BLOOMLING |
| 192 | CATERPILLAR |
| 193 | EARTH CATERPILLAR |
| 194 | SNAIL |
| 195 | DARK JESTER |
| 196 | MEAN MUSHROOM |
| 197 | MONSTROSITY |
| 198 | DEMON PORTAL |
| 199 | ANGEL |
| 200 | FOREST SPIRIT |
| 201 | DEMONIC IDOL |
| 202 | DARK TROLL |

## NOT in Cube World 0.2.5

The following creatures do **NOT** exist in this version:
- ❌ Dragons (no dragon species at all)
- ❌ Phoenixes
- ❌ Griffins
- ❌ Any flying mounts beyond basic birds

## Handler Groups (Shared Presets)

Many species share identical rendering parameters:

### 5 Species Share Handler
- ORC, WATER_BUBBLE, OWL, SNOW_GOLEM, BLUE_TURTLE

### 4 Species Share Handler  
- TURTLE, COW, MOOSE, ALPHA_DOG

### 3 Species Share Handler
- YELLOW_SLIME, HEDGEHOG, HORNET
- ROCKLING, OSTRICH, SNOW_LIONESS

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

The species switch in the 0.2.5 binary's `FUN_180140e60` validates IDs **4–202** (disassembled from the real DLL on 2026-12-03):
```asm
mov  r10d, [rcx+4]    ; species id
add  r10d, -4         ; adjust to 0-based
cmp  r10d, 0xc6       ; range check (198 -> ids 4..202)
ja   default          ; out of range -> target 0x1801453b9
lea  r11, [rip+0x3c5cd9]      ; table at 0x180506C10 (199 signed rel32 entries)
movsxd r10, [r11+r10*4]
add  r10, r11
jmp  r10
```
The table resolves to 138 distinct targets (137 handlers and 1 default). Within the valid range only `#36` Water Bubble takes the default target.

An earlier version of this section quoted `cmp r10d, 0xC4` ("IDs 4-200", 197 species) and a "jump table RVA `0x4ECB14`" with "175 unique handlers". Those figures came from misreading code bytes as a table: `0x1804ECB14` is ordinary code and is not referenced as a table. `creaturegen/species_dispatch.h` still defines `SPECIES_MIN/MAX/COUNT` as 4/200/197 for the hand port.

IDs 0-3 (Elf/Human male/female) are not in this table; they are handled as player characters.

## 0.2.5 Binary Ground Truth: Procedural vs `.cub` Split (203 / 203)

Checked against the real DLL by calling it directly (dispatcher `RVA 0x145690`, rig `RVA 0x140E60`) on 2026-12-03, and cross-checked against `tools/generated/parity_report.md`:
- **Procedural closure dispatcher:** `RVA 0x145690` (`make_closure(closure, params)`) — returns a painter for 39 species
- **Per-species rig/transform table:** `RVA 0x140E60` (`get_transform(form, out63f)`) — returns 63 floats (`leftHand`, `rightHand`, `leftFoot`, `rightFoot`, `leftWing`, `rightWing`, `tail`, `body`, `head`, `entityScale`)

"203 / 203" means every species has a model in the viewer. It does **not** mean every model is generated from the game's code:

| Source in 0.2.5 DLL | Count | Species IDs | What the viewer shows |
|---------------------|------:|-------------|-----------------------|
| **Procedural (`0x145690` returns closures)** | 37 | `#0..15` Playable races (M/F), `#16` Zombie, `#17..20` Slimes, `#21` Hedgehog, `#22` Hornet, `#23` Crab, `#24` Bat, `#25` Troll (with shoulders), `#26` Ogre, `#27..28` Bush/Snow Bush, `#29..35` Iron/Silver/Gold/Emerald/Sapphire/Ruby/Diamond Deposits, `#202` Dark Troll (with eyes + shoulders) | Lifted from the DLL's painter code (`web/wasm/omega-025.wasm`); byte-identical to the DLL in the parity run |
| **Hybrid (`0x145690` head + `.cub` body)** | 2 | `#130` Mermaid, `#131` Merman | DLL-lifted procedural head on the game's `.cub` body |
| **Static `.cub` + `0x140E60` rig** | 163 | All remaining species except `#36` (this includes `#114` Snow Berry Bush and `#201` Demonic Idol, which are ordinary `.cub` models) | The game's own `.cub` files; bundle bytes equal the game files |
| **No painter and no `.cub`** | 1 | `#36` Water Bubble | An approximated stand-in; the only species with no real model |
| **Total** | **203** | `#0..#202` | [live 3D viewer](https://notblubbll.github.io/cwo-cgen/web/) |

The 39 closure-bearing species use **74 distinct closure functions** in 163 (species, slot) places.

---

*Species list: from `cubeworld-avx2.dll` and `creaturegen/creature_models.json`. (An earlier revision named `CreatureModels025.json` as the source; no file of that name exists in this repository.)*
*Coverage split: re-measured 2026-12-03 against the real DLL. The earlier "37 / 2 / 161 / 3 Special-Effect" table was wrong: `#114` and `#201` are `.cub` models and `#36` has no model.*
