// Auto-generated species dispatch implementation
// Species dispatch for the REAL Cube World Omega 0.2.5 build (regenerated 2026-12-03 from the binary).
// Species ID range handled by creaturegen: 4..202 (199 entries). Player races 0..3 are handled by the
// same closure factory (FUN_180145690) but are outside the species jump table's range check.

#include "species_dispatch.h"

namespace creaturegen {

// Species name table
static const char* const SPECIES_NAMES[] = {
    "Elf",
    "Elf F",
    "Human",
    "Human F",
    "Dwarf",
    "Dwarf F",
    "Goblin",
    "Goblin F",
    "Lizardman",
    "Lizardman F",
    "Undead",
    "Undead F",
    "Frogman",
    "Frogman F",
    "Orc",
    "Orc F",
    "Zombie",
    "Green Slime",
    "Blue Slime",
    "Pink Slime",
    "Yellow Slime",
    "Hedgehog",
    "Hornet",
    "Crab",
    "Bat",
    "Troll",
    "Ogre",
    "Bush",
    "Snow Bush",
    "Iron Deposit",
    "Silver Deposit",
    "Gold Deposit",
    "Emerald Deposit",
    "Sapphire Deposit",
    "Ruby Deposit",
    "Diamond Deposit",
    "Water Bubble",
    "Mole",
    "Skeleton",
    "Old Man",
    "Collie",
    "Shepherd Dog",
    "Skull Bull",
    "Alpaca",
    "Brown Alpaca",
    "Egg",
    "Turtle",
    "Terrier",
    "Scottish Terrier",
    "Wolf",
    "Panther",
    "Cat",
    "Brown Cat",
    "White Cat",
    "Pig",
    "Sheep",
    "Bunny",
    "Porcupine",
    "Frightener",
    "Sand Horror",
    "Wizard",
    "Rockling",
    "Gnoll",
    "Polar Gnoll",
    "Monkey",
    "Gnobold",
    "Insectoid",
    "Insect Guard",
    "Crow",
    "Chicken",
    "Seagull",
    "Parrot",
    "Fly",
    "Midge",
    "Mosquito",
    "Plain Runner",
    "Leaf Runner",
    "Snow Runner",
    "Desert Runner",
    "Peacock",
    "Frog",
    "Duckbill",
    "Crocodile",
    "Anubis",
    "Horus",
    "Jester",
    "Spectrino",
    "Djinn",
    "Minotaur",
    "Imp",
    "Squid",
    "Biter",
    "Koala",
    "Squirrel",
    "Raccoon",
    "Owl",
    "Penguin",
    "Werewolf",
    "Vampire",
    "Pony",
    "Camel",
    "Cow",
    "Bark Beetle",
    "Fire Beetle",
    "Snout Beetle",
    "Lemon Beetle",
    "Hell Demon",
    "Golem",
    "Ember Golem",
    "Snow Golem",
    "Yeti",
    "Cyclops",
    "Mammoth",
    "Lich",
    "Snow Berry Bush",
    "Cotton Plant",
    "Scrub",
    "Cobweb Scrub",
    "Fire Scrub",
    "Ginseng",
    "Cactus",
    "Thorn Tree",
    "Scare Crow",
    "Aim",
    "Dummy",
    "Vase",
    "Bomb",
    "Blue Fish",
    "Yellow Fish",
    "Seahorse",
    "Mermaid",
    "Merman",
    "Shark",
    "Lantern Fish",
    "Maw Fish",
    "Piranha",
    "Blow Fish",
    "Beaver",
    "Moose",
    "Zebra",
    "Elephant",
    "Iceling",
    "Rhino",
    "Ostrich",
    "Lion",
    "Lioness",
    "Skeleton Knight",
    "Skeleton Horse",
    "Sorcerer",
    "Hyena",
    "Giraffe",
    "Warthog",
    "Antelope",
    "Makake",
    "Skeleton Dog",
    "Lava Turtle",
    "Mantis",
    "Plant Creature",
    "Radish Creature",
    "Radish Creature Sprout",
    "Plant Creature Sprout",
    "Onionling",
    "Desert Onionling",
    "Seeker",
    "Baby Elephant",
    "Baby Mammoth",
    "Pirate",
    "Pirate F",
    "Pirate Captain",
    "Flamingo",
    "Toucan",
    "Silver Lion",
    "Blue Turtle",
    "Snow Gnobold",
    "Savage Dog",
    "Snow Lion",
    "Snow Lioness",
    "Snow Leopard",
    "Alpha Dog",
    "Flying Eye",
    "Demon Marauder",
    "Dark Cultist",
    "Dark Cultist F",
    "Crawler",
    "Necromancer",
    "Treant",
    "Wraith",
    "Mana Deer",
    "Chiling",
    "Chiling Sprout",
    "Habanero",
    "Bloomling",
    "Caterpillar",
    "Earth Caterpillar",
    "Snail",
    "Dark Jester",
    "Mean Mushroom",
    "Monstrosity",
    "Demon Portal",
    "Angel",
    "Forest Spirit",
    "Demonic Idol",
    "Dark Troll",
};

const char* species_name(SpeciesId id) {
    uint32_t idx = static_cast<uint32_t>(id);
    if (idx < 203) return SPECIES_NAMES[idx];
    return "Unknown";
}

// Species to handler case mapping table
// -1 means invalid/unhandled species
// Species -> handler-case mapping, DECODED FROM THE REAL 0.2.5 BINARY (2026-12-03).
// Source: species jump table at VA 0x180506c10 (199 signed rel32 entries, species 4..202),
//   consumed by FUN_180140e60:  MOV R11,0x180506c10 ; MOVSXD R10,[R11+R10*4] ; ADD R10,R11 ; JMP R10
//   range check: 0xc6 < (species-4) -> default  (so the valid range is 4..202, NOT 4..200).
// Case index = rank of the handler target VA among the 137 non-default targets (ascending).
// Case 137 = DEFAULT (target 0x1801453b9), reached only by species outside 4..202.
// NOTE: the previous table in this file (175 cases, 197 entries, 'jump table at RVA 0x4ECB14')
//   was WRONG: 0x1804ECB14 lies inside .text and is not referenced by any instruction;
//   those 175 'cases' were 197*4 bytes of code misread as offsets.
static const int16_t SPECIES_CASE_TABLE[199] = {
        2, // species   4: DWARF
        2, // species   5: DWARF_F
        2, // species   6: GOBLIN
        2, // species   7: GOBLIN_F
       10, // species   8: LIZARDMAN
       10, // species   9: LIZARDMAN_F
       13, // species  10: UNDEAD
       13, // species  11: UNDEAD_F
       11, // species  12: FROGMAN
       11, // species  13: FROGMAN_F
       14, // species  14: ORC
       14, // species  15: ORC_F
       36, // species  16: ZOMBIE
        3, // species  17: GREEN_SLIME
        3, // species  18: BLUE_SLIME
        3, // species  19: PINK_SLIME
        3, // species  20: YELLOW_SLIME
       44, // species  21: HEDGEHOG
      134, // species  22: HORNET
      126, // species  23: CRAB
       38, // species  24: BAT
        9, // species  25: TROLL
      102, // species  26: OGRE
       35, // species  27: BUSH
      135, // species  28: SNOW_BUSH
        1, // species  29: IRON_DEPOSIT
        1, // species  30: SILVER_DEPOSIT
        1, // species  31: GOLD_DEPOSIT
        1, // species  32: EMERALD_DEPOSIT
        1, // species  33: SAPPHIRE_DEPOSIT
        1, // species  34: RUBY_DEPOSIT
        1, // species  35: DIAMOND_DEPOSIT
      137, // species  36: WATER_BUBBLE  (default)
      136, // species  37: MOLE
       34, // species  38: SKELETON
        0, // species  39: OLD_MAN
       15, // species  40: COLLIE
       15, // species  41: SHEPHERD_DOG
       45, // species  42: SKULL_BULL
       18, // species  43: ALPACA
       18, // species  44: BROWN_ALPACA
       46, // species  45: EGG
       50, // species  46: TURTLE
      127, // species  47: TERRIER
       85, // species  48: SCOTTISH_TERRIER
       53, // species  49: WOLF
       59, // species  50: PANTHER
        8, // species  51: CAT
        8, // species  52: BROWN_CAT
        8, // species  53: WHITE_CAT
       39, // species  54: PIG
      132, // species  55: SHEEP
       33, // species  56: BUNNY
       33, // species  57: PORCUPINE
       58, // species  58: FRIGHTENER
      117, // species  59: SAND_HORROR
        0, // species  60: WIZARD
       37, // species  61: ROCKLING
       12, // species  62: GNOLL
      105, // species  63: POLAR_GNOLL
       83, // species  64: MONKEY
        0, // species  65: GNOBOLD
       32, // species  66: INSECTOID
      119, // species  67: INSECT_GUARD
       26, // species  68: CROW
       73, // species  69: CHICKEN
       48, // species  70: SEAGULL
       26, // species  71: PARROT
       31, // species  72: FLY
       72, // species  73: MIDGE
       31, // species  74: MOSQUITO
        6, // species  75: PLAIN_RUNNER
        6, // species  76: LEAF_RUNNER
        6, // species  77: SNOW_RUNNER
        6, // species  78: DESERT_RUNNER
      103, // species  79: PEACOCK
      113, // species  80: FROG
       40, // species  81: DUCKBILL
       42, // species  82: CROCODILE
        5, // species  83: ANUBIS
        5, // species  84: HORUS
        5, // species  85: JESTER
        0, // species  86: SPECTRINO
      118, // species  87: DJINN
      120, // species  88: MINOTAUR
       56, // species  89: IMP
      123, // species  90: SQUID
      128, // species  91: BITER
      133, // species  92: KOALA
       86, // species  93: SQUIRREL
      131, // species  94: RACCOON
       47, // species  95: OWL
      125, // species  96: PENGUIN
       88, // species  97: WEREWOLF
       52, // species  98: VAMPIRE
       23, // species  99: PONY
      129, // species 100: CAMEL
      130, // species 101: COW
       55, // species 102: BARK_BEETLE
        7, // species 103: FIRE_BEETLE
        7, // species 104: SNOUT_BEETLE
        7, // species 105: LEMON_BEETLE
       41, // species 106: HELL_DEMON
       43, // species 107: GOLEM
       21, // species 108: EMBER_GOLEM
       21, // species 109: SNOW_GOLEM
       16, // species 110: YETI
       16, // species 111: CYCLOPS
      122, // species 112: MAMMOTH
       51, // species 113: LICH
       91, // species 114: SNOW_BERRY_BUSH
       61, // species 115: COTTON_PLANT
       17, // species 116: SCRUB
      114, // species 117: COBWEB_SCRUB
       17, // species 118: FIRE_SCRUB
       62, // species 119: GINSENG
       49, // species 120: CACTUS
       68, // species 121: THORN_TREE
      124, // species 122: SCARE_CROW
       70, // species 123: AIM
       60, // species 124: DUMMY
       93, // species 125: VASE
       76, // species 126: BOMB
       25, // species 127: BLUE_FISH
       25, // species 128: YELLOW_FISH
       94, // species 129: SEAHORSE
        0, // species 130: MERMAID
        0, // species 131: MERMAN
        4, // species 132: SHARK
       65, // species 133: LANTERN_FISH
        4, // species 134: MAW_FISH
        4, // species 135: PIRANHA
        4, // species 136: BLOW_FISH
      115, // species 137: BEAVER
      112, // species 138: MOOSE
       63, // species 139: ZEBRA
      116, // species 140: ELEPHANT
      121, // species 141: ICELING
       54, // species 142: RHINO
       75, // species 143: OSTRICH
       20, // species 144: LION
       22, // species 145: LIONESS
       34, // species 146: SKELETON_KNIGHT
       23, // species 147: SKELETON_HORSE
        0, // species 148: SORCERER
       57, // species 149: HYENA
      108, // species 150: GIRAFFE
       97, // species 151: WARTHOG
       79, // species 152: ANTELOPE
      106, // species 153: MAKAKE
      110, // species 154: SKELETON_DOG
       64, // species 155: LAVA_TURTLE
       32, // species 156: MANTIS
       67, // species 157: PLANT_CREATURE
       66, // species 158: RADISH_CREATURE
       30, // species 159: RADISH_CREATURE_SPROUT
       30, // species 160: PLANT_CREATURE_SPROUT
       29, // species 161: ONIONLING
       29, // species 162: DESERT_ONIONLING
      100, // species 163: SEEKER
       19, // species 164: BABY_ELEPHANT
       19, // species 165: BABY_MAMMOTH
        0, // species 166: PIRATE
        0, // species 167: PIRATE_F
       69, // species 168: PIRATE_CAPTAIN
      111, // species 169: FLAMINGO
       81, // species 170: TOUCAN
       82, // species 171: SILVER_LION
      109, // species 172: BLUE_TURTLE
        0, // species 173: SNOW_GNOBOLD
      104, // species 174: SAVAGE_DOG
       20, // species 175: SNOW_LION
       22, // species 176: SNOW_LIONESS
       99, // species 177: SNOW_LEOPARD
       98, // species 178: ALPHA_DOG
      107, // species 179: FLYING_EYE
      101, // species 180: DEMON_MARAUDER
       27, // species 181: DARK_CULTIST
       27, // species 182: DARK_CULTIST_F
       84, // species 183: CRAWLER
        0, // species 184: NECROMANCER
       71, // species 185: TREANT
       96, // species 186: WRAITH
       78, // species 187: MANA_DEER
       28, // species 188: CHILING
       77, // species 189: CHILING_SPROUT
       28, // species 190: HABANERO
       95, // species 191: BLOOMLING
       24, // species 192: CATERPILLAR
       24, // species 193: EARTH_CATERPILLAR
       92, // species 194: SNAIL
        5, // species 195: DARK_JESTER
       74, // species 196: MEAN_MUSHROOM
       87, // species 197: MONSTROSITY
       80, // species 198: DEMON_PORTAL
       89, // species 199: ANGEL
       12, // species 200: FOREST_SPIRIT
       90, // species 201: DEMONIC_IDOL
        9, // species 202: DARK_TROLL
};

int species_to_case(uint32_t species_id) {
    // Range check mirrors the binary: 0xc6 < (species - 4) -> default.
    if (species_id < SPECIES_MIN || species_id > SPECIES_MAX) return CASE_DEFAULT;
    return SPECIES_CASE_TABLE[species_id - SPECIES_MIN];
}

// Handler case descriptions (species grouped by shared paint-param handler).
// handler_va = exact jump target inside FUN_180140e60 in the real 0.2.5 binary.
struct HandlerInfo {
    uint64_t handler_va;    // Virtual address in original DLL
    const char* description;
};

// Handler target per case, DECODED FROM THE REAL 0.2.5 BINARY (2026-12-03).
// handler_va is the exact jump target inside FUN_180140e60 (the 0.2.5 paint-params /
// transform builder, VA 0x180140e60, size 18479). The previous HANDLER_INFO in this file
// listed VAs like 0x1004ECB14 -- those are not addresses in this binary.
static const HandlerInfo HANDLER_INFO[NUM_HANDLER_CASES] = {
    { 0x180140f41, "39 OLD_MAN, 60 WIZARD, 65 GNOBOLD, 86 SPECTRINO, 130 MERMAID, 131 MERMAN, 148 SORCERER, 166 PIRATE, 167 PIRATE_F, 173 SNOW_GNOBOLD, 184 NECROMANCER" }, // case 0
    { 0x180140f86, "29 IRON_DEPOSIT, 30 SILVER_DEPOSIT, 31 GOLD_DEPOSIT, 32 EMERALD_DEPOSIT, 33 SAPPHIRE_DEPOSIT, 34 RUBY_DEPOSIT, 35 DIAMOND_DEPOSIT" }, // case 1
    { 0x180140fc6, "4 DWARF, 5 DWARF_F, 6 GOBLIN, 7 GOBLIN_F" }, // case 2
    { 0x180140ff0, "17 GREEN_SLIME, 18 BLUE_SLIME, 19 PINK_SLIME, 20 YELLOW_SLIME" }, // case 3
    { 0x180141030, "132 SHARK, 134 MAW_FISH, 135 PIRANHA, 136 BLOW_FISH" }, // case 4
    { 0x180141060, "83 ANUBIS, 84 HORUS, 85 JESTER, 195 DARK_JESTER" }, // case 5
    { 0x1801410d6, "75 PLAIN_RUNNER, 76 LEAF_RUNNER, 77 SNOW_RUNNER, 78 DESERT_RUNNER" }, // case 6
    { 0x180141138, "103 FIRE_BEETLE, 104 SNOUT_BEETLE, 105 LEMON_BEETLE" }, // case 7
    { 0x180141188, "51 CAT, 52 BROWN_CAT, 53 WHITE_CAT" }, // case 8
    { 0x180141234, "25 TROLL, 202 DARK_TROLL" }, // case 9
    { 0x1801412aa, "8 LIZARDMAN, 9 LIZARDMAN_F" }, // case 10
    { 0x1801412f6, "12 FROGMAN, 13 FROGMAN_F" }, // case 11
    { 0x180141324, "62 GNOLL, 200 FOREST_SPIRIT" }, // case 12
    { 0x180141358, "10 UNDEAD, 11 UNDEAD_F" }, // case 13
    { 0x180141386, "14 ORC, 15 ORC_F" }, // case 14
    { 0x1801413c8, "40 COLLIE, 41 SHEPHERD_DOG" }, // case 15
    { 0x180141459, "110 YETI, 111 CYCLOPS" }, // case 16
    { 0x1801414c0, "116 SCRUB, 118 FIRE_SCRUB" }, // case 17
    { 0x18014151a, "43 ALPACA, 44 BROWN_ALPACA" }, // case 18
    { 0x1801415b6, "164 BABY_ELEPHANT, 165 BABY_MAMMOTH" }, // case 19
    { 0x1801415fc, "144 LION, 175 SNOW_LION" }, // case 20
    { 0x180141630, "108 EMBER_GOLEM, 109 SNOW_GOLEM" }, // case 21
    { 0x180141697, "145 LIONESS, 176 SNOW_LIONESS" }, // case 22
    { 0x1801416e5, "99 PONY, 147 SKELETON_HORSE" }, // case 23
    { 0x18014177c, "192 CATERPILLAR, 193 EARTH_CATERPILLAR" }, // case 24
    { 0x1801417a4, "127 BLUE_FISH, 128 YELLOW_FISH" }, // case 25
    { 0x180141865, "68 CROW, 71 PARROT" }, // case 26
    { 0x1801418ca, "181 DARK_CULTIST, 182 DARK_CULTIST_F" }, // case 27
    { 0x18014191f, "188 CHILING, 190 HABANERO" }, // case 28
    { 0x180141980, "161 ONIONLING, 162 DESERT_ONIONLING" }, // case 29
    { 0x1801419e3, "159 RADISH_CREATURE_SPROUT, 160 PLANT_CREATURE_SPROUT" }, // case 30
    { 0x180141a86, "72 FLY, 74 MOSQUITO" }, // case 31
    { 0x180141b2b, "66 INSECTOID, 156 MANTIS" }, // case 32
    { 0x180141b9d, "56 BUNNY, 57 PORCUPINE" }, // case 33
    { 0x180141c3a, "38 SKELETON, 146 SKELETON_KNIGHT" }, // case 34
    { 0x180141cc8, "27 BUSH" }, // case 35
    { 0x180141cec, "16 ZOMBIE" }, // case 36
    { 0x180141d4f, "61 ROCKLING" }, // case 37
    { 0x180141deb, "24 BAT" }, // case 38
    { 0x180141e2c, "54 PIG" }, // case 39
    { 0x180141e78, "81 DUCKBILL" }, // case 40
    { 0x180141f25, "106 HELL_DEMON" }, // case 41
    { 0x180141f8c, "82 CROCODILE" }, // case 42
    { 0x18014203d, "107 GOLEM" }, // case 43
    { 0x1801420c8, "21 HEDGEHOG" }, // case 44
    { 0x18014213b, "42 SKULL_BULL" }, // case 45
    { 0x1801421f1, "45 EGG" }, // case 46
    { 0x180142242, "95 OWL" }, // case 47
    { 0x18014231b, "70 SEAGULL" }, // case 48
    { 0x1801423f1, "120 CACTUS" }, // case 49
    { 0x180142425, "46 TURTLE" }, // case 50
    { 0x180142460, "113 LICH" }, // case 51
    { 0x1801424bc, "98 VAMPIRE" }, // case 52
    { 0x18014250f, "49 WOLF" }, // case 53
    { 0x1801425d7, "142 RHINO" }, // case 54
    { 0x1801426e2, "102 BARK_BEETLE" }, // case 55
    { 0x180142732, "89 IMP" }, // case 56
    { 0x1801427a8, "149 HYENA" }, // case 57
    { 0x180142879, "58 FRIGHTENER" }, // case 58
    { 0x1801428a9, "50 PANTHER" }, // case 59
    { 0x180142969, "124 DUMMY" }, // case 60
    { 0x18014299d, "115 COTTON_PLANT" }, // case 61
    { 0x1801429d1, "119 GINSENG" }, // case 62
    { 0x1801429fc, "139 ZEBRA" }, // case 63
    { 0x180142abc, "155 LAVA_TURTLE" }, // case 64
    { 0x180142b51, "133 LANTERN_FISH" }, // case 65
    { 0x180142bac, "158 RADISH_CREATURE" }, // case 66
    { 0x180142c3b, "157 PLANT_CREATURE" }, // case 67
    { 0x180142cbc, "121 THORN_TREE" }, // case 68
    { 0x180142d16, "168 PIRATE_CAPTAIN" }, // case 69
    { 0x180142daa, "123 AIM" }, // case 70
    { 0x180142dd3, "185 TREANT" }, // case 71
    { 0x180142e87, "73 MIDGE" }, // case 72
    { 0x180142f5f, "69 CHICKEN" }, // case 73
    { 0x180143022, "196 MEAN_MUSHROOM" }, // case 74
    { 0x18014309a, "143 OSTRICH" }, // case 75
    { 0x180143149, "126 BOMB" }, // case 76
    { 0x1801431a4, "189 CHILING_SPROUT" }, // case 77
    { 0x180143230, "187 MANA_DEER" }, // case 78
    { 0x1801432ea, "152 ANTELOPE" }, // case 79
    { 0x1801433ce, "198 DEMON_PORTAL" }, // case 80
    { 0x18014340d, "170 TOUCAN" }, // case 81
    { 0x18014349d, "171 SILVER_LION" }, // case 82
    { 0x180143553, "64 MONKEY" }, // case 83
    { 0x1801435e0, "183 CRAWLER" }, // case 84
    { 0x180143663, "48 SCOTTISH_TERRIER" }, // case 85
    { 0x180143710, "93 SQUIRREL" }, // case 86
    { 0x1801437e1, "197 MONSTROSITY" }, // case 87
    { 0x18014387b, "97 WEREWOLF" }, // case 88
    { 0x180143900, "199 ANGEL" }, // case 89
    { 0x180143970, "201 DEMONIC_IDOL" }, // case 90
    { 0x1801439af, "114 SNOW_BERRY_BUSH" }, // case 91
    { 0x1801439e0, "194 SNAIL" }, // case 92
    { 0x180143a16, "125 VASE" }, // case 93
    { 0x180143a70, "129 SEAHORSE" }, // case 94
    { 0x180143a96, "191 BLOOMLING" }, // case 95
    { 0x180143abc, "186 WRAITH" }, // case 96
    { 0x180143b55, "151 WARTHOG" }, // case 97
    { 0x180143be5, "178 ALPHA_DOG" }, // case 98
    { 0x180143c0f, "177 SNOW_LEOPARD" }, // case 99
    { 0x180143cd9, "163 SEEKER" }, // case 100
    { 0x180143d28, "180 DEMON_MARAUDER" }, // case 101
    { 0x180143db0, "26 OGRE" }, // case 102
    { 0x180143e26, "79 PEACOCK" }, // case 103
    { 0x180143ed5, "174 SAVAGE_DOG" }, // case 104
    { 0x180143f82, "63 POLAR_GNOLL" }, // case 105
    { 0x180143fc6, "153 MAKAKE" }, // case 106
    { 0x18014406c, "179 FLYING_EYE" }, // case 107
    { 0x1801440e6, "150 GIRAFFE" }, // case 108
    { 0x1801441cb, "172 BLUE_TURTLE" }, // case 109
    { 0x1801442bb, "154 SKELETON_DOG" }, // case 110
    { 0x180144371, "169 FLAMINGO" }, // case 111
    { 0x180144420, "138 MOOSE" }, // case 112
    { 0x1801444d5, "80 FROG" }, // case 113
    { 0x18014457b, "117 COBWEB_SCRUB" }, // case 114
    { 0x1801445df, "137 BEAVER" }, // case 115
    { 0x180144678, "140 ELEPHANT" }, // case 116
    { 0x1801447ab, "59 SAND_HORROR" }, // case 117
    { 0x180144827, "87 DJINN" }, // case 118
    { 0x1801448cb, "67 INSECT_GUARD" }, // case 119
    { 0x180144989, "88 MINOTAUR" }, // case 120
    { 0x180144a2f, "141 ICELING" }, // case 121
    { 0x180144afe, "112 MAMMOTH" }, // case 122
    { 0x180144bc4, "90 SQUID" }, // case 123
    { 0x180144c2e, "122 SCARE_CROW" }, // case 124
    { 0x180144c89, "96 PENGUIN" }, // case 125
    { 0x180144d11, "23 CRAB" }, // case 126
    { 0x180144d8b, "47 TERRIER" }, // case 127
    { 0x180144e41, "91 BITER" }, // case 128
    { 0x180144ee4, "100 CAMEL" }, // case 129
    { 0x180144f99, "101 COW" }, // case 130
    { 0x18014504e, "94 RACCOON" }, // case 131
    { 0x18014511f, "55 SHEEP" }, // case 132
    { 0x1801451d5, "92 KOALA" }, // case 133
    { 0x1801452a6, "22 HORNET" }, // case 134
    { 0x1801452f0, "28 SNOW_BUSH" }, // case 135
    { 0x180145314, "37 MOLE" }, // case 136
    { 0x1801453b9, "36 WATER_BUBBLE" }, // case 137
};

// Per-case render parameters. UNVERIFIED PLACEHOLDER - do not trust these values.
// This struct (scale / height / RGB / painterSet) is not the binary's record.
// The real per-species colour writes of FUN_180140e60 are the kColourWrites
// table in paint_params.cpp (byte-exact against the live 0.2.5 DLL). They are
// not represented here, and these rows were not filled from the binary.
static const SpeciesParams DEFAULT_PARAMS = { 1.0f, 0.0f, 0, 128, 128, 128, 0 };

static const SpeciesParams CASE_PARAMS[NUM_HANDLER_CASES] = {
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 0
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 1
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 2
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 3
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 4
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 5
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 6
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 7
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 8
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 9
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 10
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 11
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 12
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 13
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 14
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 15
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 16
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 17
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 18
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 19
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 20
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 21
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 22
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 23
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 24
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 25
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 26
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 27
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 28
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 29
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 30
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 31
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 32
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 33
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 34
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 35
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 36
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 37
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 38
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 39
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 40
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 41
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 42
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 43
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 44
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 45
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 46
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 47
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 48
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 49
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 50
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 51
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 52
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 53
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 54
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 55
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 56
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 57
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 58
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 59
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 60
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 61
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 62
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 63
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 64
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 65
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 66
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 67
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 68
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 69
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 70
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 71
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 72
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 73
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 74
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 75
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 76
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 77
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 78
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 79
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 80
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 81
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 82
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 83
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 84
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 85
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 86
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 87
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 88
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 89
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 90
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 91
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 92
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 93
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 94
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 95
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 96
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 97
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 98
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 99
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 100
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 101
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 102
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 103
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 104
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 105
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 106
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 107
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 108
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 109
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 110
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 111
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 112
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 113
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 114
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 115
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 116
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 117
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 118
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 119
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 120
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 121
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 122
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 123
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 124
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 125
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 126
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 127
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 128
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 129
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 130
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 131
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 132
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 133
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 134
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 135
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 136
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 137
};

const SpeciesParams& get_species_params(uint32_t species_id) {
    int case_idx = species_to_case(species_id);
    if (case_idx < 0 || case_idx >= static_cast<int>(NUM_HANDLER_CASES)) {
        return DEFAULT_PARAMS;
    }
    return CASE_PARAMS[case_idx];
}


/*
HANDLER GROUPS (decoded from jump table 0x180506c10 in the real 0.2.5 binary).
Format: case  handler target   species sharing that paint-param handler.

  case  target         species
    0  0x180140f41  39 Old Man, 60 Wizard, 65 Gnobold, 86 Spectrino, 130 Mermaid, 131 Merman, 148 Sorcerer, 166 Pirate, 167 Pirate F, 173 Snow Gnobold, 184 Necromancer
    1  0x180140f86  29 Iron Deposit, 30 Silver Deposit, 31 Gold Deposit, 32 Emerald Deposit, 33 Sapphire Deposit, 34 Ruby Deposit, 35 Diamond Deposit
    2  0x180140fc6  4 Dwarf, 5 Dwarf F, 6 Goblin, 7 Goblin F
    3  0x180140ff0  17 Green Slime, 18 Blue Slime, 19 Pink Slime, 20 Yellow Slime
    4  0x180141030  132 Shark, 134 Maw Fish, 135 Piranha, 136 Blow Fish
    5  0x180141060  83 Anubis, 84 Horus, 85 Jester, 195 Dark Jester
    6  0x1801410d6  75 Plain Runner, 76 Leaf Runner, 77 Snow Runner, 78 Desert Runner
    7  0x180141138  103 Fire Beetle, 104 Snout Beetle, 105 Lemon Beetle
    8  0x180141188  51 Cat, 52 Brown Cat, 53 White Cat
    9  0x180141234  25 Troll, 202 Dark Troll
   10  0x1801412aa  8 Lizardman, 9 Lizardman F
   11  0x1801412f6  12 Frogman, 13 Frogman F
   12  0x180141324  62 Gnoll, 200 Forest Spirit
   13  0x180141358  10 Undead, 11 Undead F
   14  0x180141386  14 Orc, 15 Orc F
   15  0x1801413c8  40 Collie, 41 Shepherd Dog
   16  0x180141459  110 Yeti, 111 Cyclops
   17  0x1801414c0  116 Scrub, 118 Fire Scrub
   18  0x18014151a  43 Alpaca, 44 Brown Alpaca
   19  0x1801415b6  164 Baby Elephant, 165 Baby Mammoth
   20  0x1801415fc  144 Lion, 175 Snow Lion
   21  0x180141630  108 Ember Golem, 109 Snow Golem
   22  0x180141697  145 Lioness, 176 Snow Lioness
   23  0x1801416e5  99 Pony, 147 Skeleton Horse
   24  0x18014177c  192 Caterpillar, 193 Earth Caterpillar
   25  0x1801417a4  127 Blue Fish, 128 Yellow Fish
   26  0x180141865  68 Crow, 71 Parrot
   27  0x1801418ca  181 Dark Cultist, 182 Dark Cultist F
   28  0x18014191f  188 Chiling, 190 Habanero
   29  0x180141980  161 Onionling, 162 Desert Onionling
   30  0x1801419e3  159 Radish Creature Sprout, 160 Plant Creature Sprout
   31  0x180141a86  72 Fly, 74 Mosquito
   32  0x180141b2b  66 Insectoid, 156 Mantis
   33  0x180141b9d  56 Bunny, 57 Porcupine
   34  0x180141c3a  38 Skeleton, 146 Skeleton Knight
   35  0x180141cc8  27 Bush
   36  0x180141cec  16 Zombie
   37  0x180141d4f  61 Rockling
   38  0x180141deb  24 Bat
   39  0x180141e2c  54 Pig
   40  0x180141e78  81 Duckbill
   41  0x180141f25  106 Hell Demon
   42  0x180141f8c  82 Crocodile
   43  0x18014203d  107 Golem
   44  0x1801420c8  21 Hedgehog
   45  0x18014213b  42 Skull Bull
   46  0x1801421f1  45 Egg
   47  0x180142242  95 Owl
   48  0x18014231b  70 Seagull
   49  0x1801423f1  120 Cactus
   50  0x180142425  46 Turtle
   51  0x180142460  113 Lich
   52  0x1801424bc  98 Vampire
   53  0x18014250f  49 Wolf
   54  0x1801425d7  142 Rhino
   55  0x1801426e2  102 Bark Beetle
   56  0x180142732  89 Imp
   57  0x1801427a8  149 Hyena
   58  0x180142879  58 Frightener
   59  0x1801428a9  50 Panther
   60  0x180142969  124 Dummy
   61  0x18014299d  115 Cotton Plant
   62  0x1801429d1  119 Ginseng
   63  0x1801429fc  139 Zebra
   64  0x180142abc  155 Lava Turtle
   65  0x180142b51  133 Lantern Fish
   66  0x180142bac  158 Radish Creature
   67  0x180142c3b  157 Plant Creature
   68  0x180142cbc  121 Thorn Tree
   69  0x180142d16  168 Pirate Captain
   70  0x180142daa  123 Aim
   71  0x180142dd3  185 Treant
   72  0x180142e87  73 Midge
   73  0x180142f5f  69 Chicken
   74  0x180143022  196 Mean Mushroom
   75  0x18014309a  143 Ostrich
   76  0x180143149  126 Bomb
   77  0x1801431a4  189 Chiling Sprout
   78  0x180143230  187 Mana Deer
   79  0x1801432ea  152 Antelope
   80  0x1801433ce  198 Demon Portal
   81  0x18014340d  170 Toucan
   82  0x18014349d  171 Silver Lion
   83  0x180143553  64 Monkey
   84  0x1801435e0  183 Crawler
   85  0x180143663  48 Scottish Terrier
   86  0x180143710  93 Squirrel
   87  0x1801437e1  197 Monstrosity
   88  0x18014387b  97 Werewolf
   89  0x180143900  199 Angel
   90  0x180143970  201 Demonic Idol
   91  0x1801439af  114 Snow Berry Bush
   92  0x1801439e0  194 Snail
   93  0x180143a16  125 Vase
   94  0x180143a70  129 Seahorse
   95  0x180143a96  191 Bloomling
   96  0x180143abc  186 Wraith
   97  0x180143b55  151 Warthog
   98  0x180143be5  178 Alpha Dog
   99  0x180143c0f  177 Snow Leopard
  100  0x180143cd9  163 Seeker
  101  0x180143d28  180 Demon Marauder
  102  0x180143db0  26 Ogre
  103  0x180143e26  79 Peacock
  104  0x180143ed5  174 Savage Dog
  105  0x180143f82  63 Polar Gnoll
  106  0x180143fc6  153 Makake
  107  0x18014406c  179 Flying Eye
  108  0x1801440e6  150 Giraffe
  109  0x1801441cb  172 Blue Turtle
  110  0x1801442bb  154 Skeleton Dog
  111  0x180144371  169 Flamingo
  112  0x180144420  138 Moose
  113  0x1801444d5  80 Frog
  114  0x18014457b  117 Cobweb Scrub
  115  0x1801445df  137 Beaver
  116  0x180144678  140 Elephant
  117  0x1801447ab  59 Sand Horror
  118  0x180144827  87 Djinn
  119  0x1801448cb  67 Insect Guard
  120  0x180144989  88 Minotaur
  121  0x180144a2f  141 Iceling
  122  0x180144afe  112 Mammoth
  123  0x180144bc4  90 Squid
  124  0x180144c2e  122 Scare Crow
  125  0x180144c89  96 Penguin
  126  0x180144d11  23 Crab
  127  0x180144d8b  47 Terrier
  128  0x180144e41  91 Biter
  129  0x180144ee4  100 Camel
  130  0x180144f99  101 Cow
  131  0x18014504e  94 Raccoon
  132  0x18014511f  55 Sheep
  133  0x1801451d5  92 Koala
  134  0x1801452a6  22 Hornet
  135  0x1801452f0  28 Snow Bush
  136  0x180145314  37 Mole
  137  0x1801453b9  36 Water Bubble
*/

// ---------------------------------------------------------------------------
// Procedural closure coverage (from FUN_180145690 in the real 0.2.5 DLL).
// One row per species that owns at least one procedural part; bit (1 << part)
// is set for each part with a non-null closure. Species not listed have none.
// ---------------------------------------------------------------------------
struct ProcRow { uint32_t species; uint16_t part_mask; };

static const ProcRow PROC_TABLE[] = {
    {   0, 0x034d },  // head, hands, body, feet          (races 0..3 share)
    {   1, 0x034d },  {   2, 0x034d },  {   3, 0x034d },
    {   4, 0x034d },  {   5, 0x034d },  {   6, 0x034d },  {   7, 0x034d },
    {   8, 0x034d },  {   9, 0x034d },  {  10, 0x034d },  {  11, 0x034d },
    {  12, 0x034d },  {  13, 0x034d },  {  14, 0x034d },  {  15, 0x034d },
    {  16, 0x034d },  // zombie
    {  17, 0x0040 },  // green slime: body only
    {  18, 0x0040 },  {  19, 0x0040 },  {  20, 0x0040 },
    {  21, 0x034c },  // hedgehog: hands, body, feet (no head)
    {  22, 0x0f41 },  // hornet: head, body, feet, wings
    {  23, 0x034d },  // crab
    {  24, 0x0f41 },  // bat
    {  25, 0x037d },  // troll: head, hands, shoulders, body, feet
    {  26, 0x034d },  // ogre
    {  27, 0x0040 },  {  28, 0x0040 },                     // bushes: body only
    {  29, 0x0040 },  {  30, 0x0040 },  {  31, 0x0040 },  {  32, 0x0040 },
    {  33, 0x0040 },  {  34, 0x0040 },  {  35, 0x0040 },  // deposits: body only
    { 130, 0x0001 },  { 131, 0x0001 },                     // mermaid/merman: head only
    { 202, 0x037f },  // dark troll: head, eyes, hands, shoulders, body, feet
};

bool procedural_species_has_part(uint32_t species_id, uint32_t part) {
    if (part > 12) return false;
    for (const ProcRow& r : PROC_TABLE) {
        if (r.species == species_id) return (r.part_mask >> part) & 1u;
    }
    return false;
}

} // namespace creaturegen
