// Auto-generated species dispatch implementation
// See species_dispatch.h for documentation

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
static const int16_t SPECIES_CASE_TABLE[197] = {
    127, // species 4: DWARF
     83, // species 5: DWARF_F
     99, // species 6: GOBLIN
    134, // species 7: GOBLIN_F
    162, // species 8: LIZARDMAN
    153, // species 9: LIZARDMAN_F
     48, // species 10: UNDEAD
     80, // species 11: UNDEAD_F
    137, // species 12: FROGMAN
    102, // species 13: FROGMAN_F
     60, // species 14: ORC
    134, // species 15: ORC_F
    162, // species 16: ZOMBIE
    153, // species 17: GREEN_SLIME
     48, // species 18: BLUE_SLIME
     79, // species 19: PINK_SLIME
     43, // species 20: YELLOW_SLIME
     43, // species 21: HEDGEHOG
     43, // species 22: HORNET
    141, // species 23: CRAB
    140, // species 24: BAT
    172, // species 25: TROLL
     33, // species 26: OGRE
    146, // species 27: BUSH
      1, // species 28: SNOW_BUSH
    117, // species 29: IRON_DEPOSIT
    123, // species 30: SILVER_DEPOSIT
     42, // species 31: GOLD_DEPOSIT
     96, // species 32: EMERALD_DEPOSIT
     59, // species 33: SAPPHIRE_DEPOSIT
     15, // species 34: RUBY_DEPOSIT
     73, // species 35: DIAMOND_DEPOSIT
     60, // species 36: WATER_BUBBLE
    124, // species 37: MOLE
    111, // species 38: SKELETON
    135, // species 39: OLD_MAN
     85, // species 40: COLLIE
     26, // species 41: SHEPHERD_DOG
     65, // species 42: SKULL_BULL
     37, // species 43: ALPACA
    144, // species 44: BROWN_ALPACA
    112, // species 45: EGG
     16, // species 46: TURTLE
     95, // species 47: TERRIER
     49, // species 48: SCOTTISH_TERRIER
    105, // species 49: WOLF
     25, // species 50: PANTHER
     86, // species 51: CAT
    100, // species 52: BROWN_CAT
     28, // species 53: WHITE_CAT
      5, // species 54: PIG
      9, // species 55: SHEEP
     74, // species 56: BUNNY
     57, // species 57: PORCUPINE
     47, // species 58: FRIGHTENER
     75, // species 59: SAND_HORROR
     55, // species 60: WIZARD
    145, // species 61: ROCKLING
    122, // species 62: GNOLL
     35, // species 63: POLAR_GNOLL
     98, // species 64: MONKEY
    154, // species 65: GNOBOLD
    120, // species 66: INSECTOID
     24, // species 67: INSECT_GUARD
     81, // species 68: CROW
    128, // species 69: CHICKEN
     23, // species 70: SEAGULL
     82, // species 71: PARROT
     32, // species 72: FLY
     64, // species 73: MIDGE
    110, // species 74: MOSQUITO
     53, // species 75: PLAIN_RUNNER
     56, // species 76: LEAF_RUNNER
     52, // species 77: SNOW_RUNNER
     78, // species 78: DESERT_RUNNER
     51, // species 79: PEACOCK
     77, // species 80: FROG
      3, // species 81: DUCKBILL
    119, // species 82: CROCODILE
     97, // species 83: ANUBIS
     36, // species 84: HORUS
     44, // species 85: JESTER
      4, // species 86: SPECTRINO
    159, // species 87: DJINN
     21, // species 88: MINOTAUR
    132, // species 89: IMP
      6, // species 90: SQUID
     34, // species 91: BITER
     62, // species 92: KOALA
     45, // species 93: SQUIRREL
    115, // species 94: RACCOON
     60, // species 95: OWL
    173, // species 96: PENGUIN
     31, // species 97: WEREWOLF
     69, // species 98: VAMPIRE
     76, // species 99: PONY
    129, // species 100: CAMEL
     16, // species 101: COW
    103, // species 102: BARK_BEETLE
    108, // species 103: FIRE_BEETLE
      2, // species 104: SNOUT_BEETLE
    118, // species 105: LEMON_BEETLE
    116, // species 106: HELL_DEMON
     42, // species 107: GOLEM
     91, // species 108: EMBER_GOLEM
     60, // species 109: SNOW_GOLEM
     14, // species 110: YETI
     71, // species 111: CYCLOPS
     61, // species 112: MAMMOTH
     30, // species 113: LICH
    107, // species 114: SNOW_BERRY_BUSH
     41, // species 115: COTTON_PLANT
     88, // species 116: SCRUB
      0, // species 117: COBWEB_SCRUB
    101, // species 118: FIRE_SCRUB
    139, // species 119: GINSENG
    147, // species 120: CACTUS
     22, // species 121: THORN_TREE
     89, // species 122: SCARE_CROW
     29, // species 123: AIM
     70, // species 124: DUMMY
    169, // species 125: VASE
    121, // species 126: BOMB
    136, // species 127: BLUE_FISH
    104, // species 128: YELLOW_FISH
    174, // species 129: SEAHORSE
    142, // species 130: MERMAID
     39, // species 131: MERMAN
     38, // species 132: SHARK
    133, // species 133: LANTERN_FISH
    126, // species 134: MAW_FISH
      7, // species 135: PIRANHA
     19, // species 136: BLOW_FISH
    130, // species 137: BEAVER
     16, // species 138: MOOSE
     50, // species 139: ZEBRA
     58, // species 140: ELEPHANT
     40, // species 141: ICELING
     27, // species 142: RHINO
    145, // species 143: OSTRICH
      8, // species 144: LION
     20, // species 145: LIONESS
     90, // species 146: SKELETON_KNIGHT
     10, // species 147: SKELETON_HORSE
     70, // species 148: SORCERER
    157, // species 149: HYENA
    148, // species 150: GIRAFFE
    149, // species 151: WARTHOG
    150, // species 152: ANTELOPE
    151, // species 153: MAKAKE
    152, // species 154: SKELETON_DOG
    155, // species 155: LAVA_TURTLE
    156, // species 156: MANTIS
    158, // species 157: PLANT_CREATURE
    160, // species 158: RADISH_CREATURE
    161, // species 159: RADISH_CREATURE_SPROUT
    163, // species 160: PLANT_CREATURE_SPROUT
    164, // species 161: ONIONLING
    165, // species 162: DESERT_ONIONLING
    166, // species 163: SEEKER
    143, // species 164: BABY_ELEPHANT
    106, // species 165: BABY_MAMMOTH
     11, // species 166: PIRATE
     67, // species 167: PIRATE_F
    109, // species 168: PIRATE_CAPTAIN
     63, // species 169: FLAMINGO
     41, // species 170: TOUCAN
     92, // species 171: SILVER_LION
     60, // species 172: BLUE_TURTLE
     12, // species 173: SNOW_GNOBOLD
     68, // species 174: SAVAGE_DOG
    125, // species 175: SNOW_LION
    145, // species 176: SNOW_LIONESS
    113, // species 177: SNOW_LEOPARD
     16, // species 178: ALPHA_DOG
     87, // species 179: FLYING_EYE
     12, // species 180: DEMON_MARAUDER
     72, // species 181: DARK_CULTIST
    131, // species 182: DARK_CULTIST_F
    168, // species 183: CRAWLER
    114, // species 184: NECROMANCER
     24, // species 185: TREANT
     94, // species 186: WRAITH
     10, // species 187: MANA_DEER
     66, // species 188: CHILING
    170, // species 189: CHILING_SPROUT
    171, // species 190: HABANERO
    167, // species 191: BLOOMLING
     54, // species 192: CATERPILLAR
     17, // species 193: EARTH_CATERPILLAR
     93, // species 194: SNAIL
     13, // species 195: DARK_JESTER
     84, // species 196: MEAN_MUSHROOM
    138, // species 197: MONSTROSITY
    167, // species 198: DEMON_PORTAL
     46, // species 199: ANGEL
     18, // species 200: FOREST_SPIRIT
};

int species_to_case(uint32_t species_id) {
    if (species_id < SPECIES_MIN || species_id > SPECIES_MAX) return -1;
    return SPECIES_CASE_TABLE[species_id - SPECIES_MIN];
}

// Handler case descriptions (species grouped by shared rendering preset)
// Handler addresses from cubeworld-avx2.dll (image base 0x180000000)
struct HandlerInfo {
    uint64_t handler_va;    // Virtual address in original DLL
    const char* description;
};

static const HandlerInfo HANDLER_INFO[NUM_HANDLER_CASES] = {
    { 0x1004ECB14, "COBWEB_SCRUB" },
    { 0x1007377A1, "SNOW_BUSH" },
    { 0x100D4545C, "SNOUT_BEETLE" },
    { 0x1014D4C5C, "DUCKBILL" },
    { 0x103268148, "SPECTRINO" },
    { 0x1034ECB78, "PIG" },
    { 0x1034EE2F6, "SQUID" },
    { 0x10396CB14, "PIRANHA" },
    { 0x10397A39D, "LION" },
    { 0x1055DCD0C, "SHEEP" },
    { 0x105D81314, "SKELETON_HORSE, MANA_DEER" },
    { 0x105D81404, "PIRATE" },
    { 0x105DC1314, "SNOW_GNOBOLD, DEMON_MARAUDER" },
    { 0x105DC1414, "DARK_JESTER" },
    { 0x106161314, "YETI" },
    { 0x106161413, "RUBY_DEPOSIT" },
    { 0x10996CB14, "TURTLE, COW, MOOSE, ALPHA_DOG" },
    { 0x10996CB1F, "EARTH_CATERPILLAR" },
    { 0x10996CB2B, "FOREST_SPIRIT" },
    { 0x10996F2D6, "BLOW_FISH" },
    { 0x109974BFC, "LIONESS" },
    { 0x10997B50B, "MINOTAUR" },
    { 0x10B978E9D, "THORN_TREE" },
    { 0x10B9ACB14, "SEAGULL" },
    { 0x10D96CB14, "INSECT_GUARD, TREANT" },
    { 0x10D96E589, "PANTHER" },
    { 0x10DD81314, "SHEPHERD_DOG" },
    { 0x110EC545C, "RHINO" },
    { 0x11236CB14, "WHITE_CAT" },
    { 0x115DA1314, "AIM" },
    { 0x130D4925C, "LICH" },
    { 0x1355FDB0A, "WEREWOLF" },
    { 0x135DA1714, "FLY" },
    { 0x1393B4C5C, "OGRE" },
    { 0x13C8FD70C, "BITER" },
    { 0x13FCECB14, "POLAR_GNOLL" },
    { 0x140BA1314, "HORUS" },
    { 0x140D4585C, "ALPACA" },
    { 0x14178140C, "SHARK" },
    { 0x141D2140C, "MERMAN" },
    { 0x146501326, "ICELING" },
    { 0x1474ECB14, "COTTON_PLANT, TOUCAN" },
    { 0x14796CB14, "GOLD_DEPOSIT, GOLEM" },
    { 0x14D1B97E0, "YELLOW_SLIME, HEDGEHOG, HORNET" },
    { 0x15C081378, "JESTER" },
    { 0x16091DA58, "SQUIRREL" },
    { 0x1612750A1, "ANGEL" },
    { 0x1684ECB21, "FRIGHTENER" },
    { 0x1686F35A1, "UNDEAD, BLUE_SLIME" },
    { 0x169084B14, "SCOTTISH_TERRIER" },
    { 0x169101404, "ZEBRA" },
    { 0x16915545C, "PEACOCK" },
    { 0x1694DFC59, "SNOW_RUNNER" },
    { 0x16B4ECB23, "PLAIN_RUNNER" },
    { 0x170B750A1, "CATERPILLAR" },
    { 0x170D4545C, "WIZARD" },
    { 0x17680101A, "LEAF_RUNNER" },
    { 0x178DC585C, "PORCUPINE" },
    { 0x17F101353, "ELEPHANT" },
    { 0x1804EC914, "SAPPHIRE_DEPOSIT" },
    { 0x1804ECB14, "ORC, WATER_BUBBLE, OWL, SNOW_GOLEM, BLUE_TURTLE" },
    { 0x1804ECB1B, "MAMMOTH" },
    { 0x1804ECB1E, "KOALA" },
    { 0x1804ECB22, "FLAMINGO" },
    { 0x1804ED0AC, "MIDGE" },
    { 0x1804ED90C, "SKULL_BULL" },
    { 0x1804ED944, "CHILING" },
    { 0x1804ED97C, "PIRATE_F" },
    { 0x1804ED98C, "SAVAGE_DOG" },
    { 0x1804ED994, "VAMPIRE" },
    { 0x1804ED9B4, "DUMMY, SORCERER" },
    { 0x1804ED9BC, "CYCLOPS" },
    { 0x1804ED9CC, "DARK_CULTIST" },
    { 0x1804EDA04, "DIAMOND_DEPOSIT" },
    { 0x1804EDCF0, "BUNNY" },
    { 0x1804EE040, "SAND_HORROR" },
    { 0x1804EEBCD, "PONY" },
    { 0x1804F2EBC, "FROG" },
    { 0x1804F2ED4, "DESERT_RUNNER" },
    { 0x1804F3430, "PINK_SLIME" },
    { 0x1804F3450, "UNDEAD_F" },
    { 0x180545BA9, "CROW" },
    { 0x180545BD1, "PARROT" },
    { 0x18054C9A0, "DWARF_F" },
    { 0x1805ABBCC, "MEAN_MUSHROOM" },
    { 0x1805C8B99, "COLLIE" },
    { 0x1805C8BA1, "CAT" },
    { 0x1805CE399, "FLYING_EYE" },
    { 0x1805D4399, "SCRUB" },
    { 0x1805D5BA1, "SCARE_CROW" },
    { 0x1805D6399, "SKELETON_KNIGHT" },
    { 0x1805D6B99, "EMBER_GOLEM" },
    { 0x1805D8399, "SILVER_LION" },
    { 0x1805D8B99, "SNAIL" },
    { 0x1805DBB99, "WRAITH" },
    { 0x1805DD3A1, "TERRIER" },
    { 0x1805DDB99, "EMERALD_DEPOSIT" },
    { 0x1805EEF99, "ANUBIS" },
    { 0x18066ACFC, "MONKEY" },
    { 0x1806DDAE0, "GOBLIN" },
    { 0x1806F8514, "BROWN_CAT" },
    { 0x180CF8453, "FIRE_SCRUB" },
    { 0x180D2EA23, "FROGMAN_F" },
    { 0x180D813DB, "BARK_BEETLE" },
    { 0x181494C5C, "YELLOW_FISH" },
    { 0x1814EE2F5, "WOLF" },
    { 0x18197AB9D, "BABY_MAMMOTH" },
    { 0x1884ECB22, "SNOW_BERRY_BUSH" },
    { 0x1888F545C, "FIRE_BEETLE" },
    { 0x188D4925C, "PIRATE_CAPTAIN" },
    { 0x1890C565C, "MOSQUITO" },
    { 0x18E1F503D, "SKELETON" },
    { 0x18E4F509D, "EGG" },
    { 0x18E5750A1, "SNOW_LEOPARD" },
    { 0x18E77789D, "NECROMANCER" },
    { 0x18EC750DB, "RACCOON" },
    { 0x18EDF8025, "HELL_DEMON" },
    { 0x18F4ECB14, "IRON_DEPOSIT" },
    { 0x18F4ECB22, "LEMON_BEETLE" },
    { 0x18F4F63AA, "CROCODILE" },
    { 0x18F5658A1, "INSECTOID" },
    { 0x18F57789F, "BOMB" },
    { 0x18F57889F, "GNOLL" },
    { 0x18F6F803D, "SILVER_DEPOSIT" },
    { 0x1900F2223, "MOLE" },
    { 0x190D4545C, "SNOW_LION" },
    { 0x191164E23, "MAW_FISH" },
    { 0x1964DCB19, "DWARF" },
    { 0x198B1B314, "CHICKEN" },
    { 0x19ED9B314, "CAMEL" },
    { 0x19EF1B3D5, "BEAVER" },
    { 0x1A0D4545C, "DARK_CULTIST_F" },
    { 0x1A0D656EA, "IMP" },
    { 0x1A1484E5C, "LANTERN_FISH" },
    { 0x1A4A3545C, "GOBLIN_F, ORC_F" },
    { 0x1A95DCB14, "OLD_MAN" },
    { 0x1AAC2CB14, "BLUE_FISH" },
    { 0x1AEB531E0, "FROGMAN" },
    { 0x1B8D4545C, "MONSTROSITY" },
    { 0x1BE36CB14, "GINSENG" },
    { 0x1C1A40C6A, "BAT" },
    { 0x1C1A60C69, "CRAB" },
    { 0x1C1DA1330, "MERMAID" },
    { 0x1C4C7469D, "BABY_ELEPHANT" },
    { 0x1C84ECB21, "BROWN_ALPACA" },
    { 0x1C84ECB22, "ROCKLING, OSTRICH, SNOW_LIONESS" },
    { 0x1C84ECB23, "BUSH" },
    { 0x1C84ECB32, "CACTUS" },
    { 0x1C857469D, "GIRAFFE" },
    { 0x1C85F469D, "WARTHOG" },
    { 0x1C867469D, "ANTELOPE" },
    { 0x1C86F469D, "MAKAKE" },
    { 0x1C877469D, "SKELETON_DOG" },
    { 0x1C877B797, "LIZARDMAN_F, GREEN_SLIME" },
    { 0x1C8794015, "GNOBOLD" },
    { 0x1C87F469D, "LAVA_TURTLE" },
    { 0x1C887469D, "MANTIS" },
    { 0x1C88A545C, "HYENA" },
    { 0x1C88F469D, "PLANT_CREATURE" },
    { 0x1C891E6F2, "DJINN" },
    { 0x1C897469D, "RADISH_CREATURE" },
    { 0x1C89F469D, "RADISH_CREATURE_SPROUT" },
    { 0x1C8A52024, "LIZARDMAN, ZOMBIE" },
    { 0x1C8A7469D, "PLANT_CREATURE_SPROUT" },
    { 0x1C8AF469D, "ONIONLING" },
    { 0x1C8B7469D, "DESERT_ONIONLING" },
    { 0x1C8BF469D, "SEEKER" },
    { 0x1C94ECB22, "BLOOMLING, DEMON_PORTAL" },
    { 0x1CC4ECB22, "CRAWLER" },
    { 0x1CD18F45C, "VASE" },
    { 0x1D094585D, "CHILING_SPROUT" },
    { 0x1D0D4545C, "HABANERO" },
    { 0x1D3A62168, "TROLL" },
    { 0x1D75DCB14, "PENGUIN" },
    { 0x1F24ECB24, "SEAHORSE" },
};

// Default species parameters (placeholder - actual values need RE work)
static const SpeciesParams DEFAULT_PARAMS = { 1.0f, 0.0f, 0, 128, 128, 128, 0 };

// Species parameters by case (TODO: fill with actual RE data)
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
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 138
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 139
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 140
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 141
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 142
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 143
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 144
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 145
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 146
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 147
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 148
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 149
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 150
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 151
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 152
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 153
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 154
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 155
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 156
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 157
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 158
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 159
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 160
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 161
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 162
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 163
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 164
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 165
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 166
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 167
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 168
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 169
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 170
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 171
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 172
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 173
    { 1.0f, 0.0f, 0, 128, 128, 128, 0 }, // case 174
};

const SpeciesParams& get_species_params(uint32_t species_id) {
    int case_idx = species_to_case(species_id);
    if (case_idx < 0 || case_idx >= static_cast<int>(NUM_HANDLER_CASES)) {
        return DEFAULT_PARAMS;
    }
    return CASE_PARAMS[case_idx];
}

// Handler groups: species that share the same rendering preset
/*
HANDLER GROUPS (species sharing same parameters):
============================================================

Case   0 @ 0x1004ECB14:
  - Species 117: COBWEB_SCRUB

Case   1 @ 0x1007377A1:
  - Species  28: SNOW_BUSH

Case   2 @ 0x100D4545C:
  - Species 104: SNOUT_BEETLE

Case   3 @ 0x1014D4C5C:
  - Species  81: DUCKBILL

Case   4 @ 0x103268148:
  - Species  86: SPECTRINO

Case   5 @ 0x1034ECB78:
  - Species  54: PIG

Case   6 @ 0x1034EE2F6:
  - Species  90: SQUID

Case   7 @ 0x10396CB14:
  - Species 135: PIRANHA

Case   8 @ 0x10397A39D:
  - Species 144: LION

Case   9 @ 0x1055DCD0C:
  - Species  55: SHEEP

Case  10 @ 0x105D81314:
  - Species 147: SKELETON_HORSE
  - Species 187: MANA_DEER

Case  11 @ 0x105D81404:
  - Species 166: PIRATE

Case  12 @ 0x105DC1314:
  - Species 173: SNOW_GNOBOLD
  - Species 180: DEMON_MARAUDER

Case  13 @ 0x105DC1414:
  - Species 195: DARK_JESTER

Case  14 @ 0x106161314:
  - Species 110: YETI

Case  15 @ 0x106161413:
  - Species  34: RUBY_DEPOSIT

Case  16 @ 0x10996CB14:
  - Species  46: TURTLE
  - Species 101: COW
  - Species 138: MOOSE
  - Species 178: ALPHA_DOG

Case  17 @ 0x10996CB1F:
  - Species 193: EARTH_CATERPILLAR

Case  18 @ 0x10996CB2B:
  - Species 200: FOREST_SPIRIT

Case  19 @ 0x10996F2D6:
  - Species 136: BLOW_FISH

Case  20 @ 0x109974BFC:
  - Species 145: LIONESS

Case  21 @ 0x10997B50B:
  - Species  88: MINOTAUR

Case  22 @ 0x10B978E9D:
  - Species 121: THORN_TREE

Case  23 @ 0x10B9ACB14:
  - Species  70: SEAGULL

Case  24 @ 0x10D96CB14:
  - Species  67: INSECT_GUARD
  - Species 185: TREANT

Case  25 @ 0x10D96E589:
  - Species  50: PANTHER

Case  26 @ 0x10DD81314:
  - Species  41: SHEPHERD_DOG

Case  27 @ 0x110EC545C:
  - Species 142: RHINO

Case  28 @ 0x11236CB14:
  - Species  53: WHITE_CAT

Case  29 @ 0x115DA1314:
  - Species 123: AIM

Case  30 @ 0x130D4925C:
  - Species 113: LICH

Case  31 @ 0x1355FDB0A:
  - Species  97: WEREWOLF

Case  32 @ 0x135DA1714:
  - Species  72: FLY

Case  33 @ 0x1393B4C5C:
  - Species  26: OGRE

Case  34 @ 0x13C8FD70C:
  - Species  91: BITER

Case  35 @ 0x13FCECB14:
  - Species  63: POLAR_GNOLL

Case  36 @ 0x140BA1314:
  - Species  84: HORUS

Case  37 @ 0x140D4585C:
  - Species  43: ALPACA

Case  38 @ 0x14178140C:
  - Species 132: SHARK

Case  39 @ 0x141D2140C:
  - Species 131: MERMAN

Case  40 @ 0x146501326:
  - Species 141: ICELING

Case  41 @ 0x1474ECB14:
  - Species 115: COTTON_PLANT
  - Species 170: TOUCAN

Case  42 @ 0x14796CB14:
  - Species  31: GOLD_DEPOSIT
  - Species 107: GOLEM

Case  43 @ 0x14D1B97E0:
  - Species  20: YELLOW_SLIME
  - Species  21: HEDGEHOG
  - Species  22: HORNET

Case  44 @ 0x15C081378:
  - Species  85: JESTER

Case  45 @ 0x16091DA58:
  - Species  93: SQUIRREL

Case  46 @ 0x1612750A1:
  - Species 199: ANGEL

Case  47 @ 0x1684ECB21:
  - Species  58: FRIGHTENER

Case  48 @ 0x1686F35A1:
  - Species  10: UNDEAD
  - Species  18: BLUE_SLIME

Case  49 @ 0x169084B14:
  - Species  48: SCOTTISH_TERRIER

Case  50 @ 0x169101404:
  - Species 139: ZEBRA

Case  51 @ 0x16915545C:
  - Species  79: PEACOCK

Case  52 @ 0x1694DFC59:
  - Species  77: SNOW_RUNNER

Case  53 @ 0x16B4ECB23:
  - Species  75: PLAIN_RUNNER

Case  54 @ 0x170B750A1:
  - Species 192: CATERPILLAR

Case  55 @ 0x170D4545C:
  - Species  60: WIZARD

Case  56 @ 0x17680101A:
  - Species  76: LEAF_RUNNER

Case  57 @ 0x178DC585C:
  - Species  57: PORCUPINE

Case  58 @ 0x17F101353:
  - Species 140: ELEPHANT

Case  59 @ 0x1804EC914:
  - Species  33: SAPPHIRE_DEPOSIT

Case  60 @ 0x1804ECB14:
  - Species  14: ORC
  - Species  36: WATER_BUBBLE
  - Species  95: OWL
  - Species 109: SNOW_GOLEM
  - Species 172: BLUE_TURTLE

Case  61 @ 0x1804ECB1B:
  - Species 112: MAMMOTH

Case  62 @ 0x1804ECB1E:
  - Species  92: KOALA

Case  63 @ 0x1804ECB22:
  - Species 169: FLAMINGO

Case  64 @ 0x1804ED0AC:
  - Species  73: MIDGE

Case  65 @ 0x1804ED90C:
  - Species  42: SKULL_BULL

Case  66 @ 0x1804ED944:
  - Species 188: CHILING

Case  67 @ 0x1804ED97C:
  - Species 167: PIRATE_F

Case  68 @ 0x1804ED98C:
  - Species 174: SAVAGE_DOG

Case  69 @ 0x1804ED994:
  - Species  98: VAMPIRE

Case  70 @ 0x1804ED9B4:
  - Species 124: DUMMY
  - Species 148: SORCERER

Case  71 @ 0x1804ED9BC:
  - Species 111: CYCLOPS

Case  72 @ 0x1804ED9CC:
  - Species 181: DARK_CULTIST

Case  73 @ 0x1804EDA04:
  - Species  35: DIAMOND_DEPOSIT

Case  74 @ 0x1804EDCF0:
  - Species  56: BUNNY

Case  75 @ 0x1804EE040:
  - Species  59: SAND_HORROR

Case  76 @ 0x1804EEBCD:
  - Species  99: PONY

Case  77 @ 0x1804F2EBC:
  - Species  80: FROG

Case  78 @ 0x1804F2ED4:
  - Species  78: DESERT_RUNNER

Case  79 @ 0x1804F3430:
  - Species  19: PINK_SLIME

Case  80 @ 0x1804F3450:
  - Species  11: UNDEAD_F

Case  81 @ 0x180545BA9:
  - Species  68: CROW

Case  82 @ 0x180545BD1:
  - Species  71: PARROT

Case  83 @ 0x18054C9A0:
  - Species   5: DWARF_F

Case  84 @ 0x1805ABBCC:
  - Species 196: MEAN_MUSHROOM

Case  85 @ 0x1805C8B99:
  - Species  40: COLLIE

Case  86 @ 0x1805C8BA1:
  - Species  51: CAT

Case  87 @ 0x1805CE399:
  - Species 179: FLYING_EYE

Case  88 @ 0x1805D4399:
  - Species 116: SCRUB

Case  89 @ 0x1805D5BA1:
  - Species 122: SCARE_CROW

Case  90 @ 0x1805D6399:
  - Species 146: SKELETON_KNIGHT

Case  91 @ 0x1805D6B99:
  - Species 108: EMBER_GOLEM

Case  92 @ 0x1805D8399:
  - Species 171: SILVER_LION

Case  93 @ 0x1805D8B99:
  - Species 194: SNAIL

Case  94 @ 0x1805DBB99:
  - Species 186: WRAITH

Case  95 @ 0x1805DD3A1:
  - Species  47: TERRIER

Case  96 @ 0x1805DDB99:
  - Species  32: EMERALD_DEPOSIT

Case  97 @ 0x1805EEF99:
  - Species  83: ANUBIS

Case  98 @ 0x18066ACFC:
  - Species  64: MONKEY

Case  99 @ 0x1806DDAE0:
  - Species   6: GOBLIN

Case 100 @ 0x1806F8514:
  - Species  52: BROWN_CAT

Case 101 @ 0x180CF8453:
  - Species 118: FIRE_SCRUB

Case 102 @ 0x180D2EA23:
  - Species  13: FROGMAN_F

Case 103 @ 0x180D813DB:
  - Species 102: BARK_BEETLE

Case 104 @ 0x181494C5C:
  - Species 128: YELLOW_FISH

Case 105 @ 0x1814EE2F5:
  - Species  49: WOLF

Case 106 @ 0x18197AB9D:
  - Species 165: BABY_MAMMOTH

Case 107 @ 0x1884ECB22:
  - Species 114: SNOW_BERRY_BUSH

Case 108 @ 0x1888F545C:
  - Species 103: FIRE_BEETLE

Case 109 @ 0x188D4925C:
  - Species 168: PIRATE_CAPTAIN

Case 110 @ 0x1890C565C:
  - Species  74: MOSQUITO

Case 111 @ 0x18E1F503D:
  - Species  38: SKELETON

Case 112 @ 0x18E4F509D:
  - Species  45: EGG

Case 113 @ 0x18E5750A1:
  - Species 177: SNOW_LEOPARD

Case 114 @ 0x18E77789D:
  - Species 184: NECROMANCER

Case 115 @ 0x18EC750DB:
  - Species  94: RACCOON

Case 116 @ 0x18EDF8025:
  - Species 106: HELL_DEMON

Case 117 @ 0x18F4ECB14:
  - Species  29: IRON_DEPOSIT

Case 118 @ 0x18F4ECB22:
  - Species 105: LEMON_BEETLE

Case 119 @ 0x18F4F63AA:
  - Species  82: CROCODILE

Case 120 @ 0x18F5658A1:
  - Species  66: INSECTOID

Case 121 @ 0x18F57789F:
  - Species 126: BOMB

Case 122 @ 0x18F57889F:
  - Species  62: GNOLL

Case 123 @ 0x18F6F803D:
  - Species  30: SILVER_DEPOSIT

Case 124 @ 0x1900F2223:
  - Species  37: MOLE

Case 125 @ 0x190D4545C:
  - Species 175: SNOW_LION

Case 126 @ 0x191164E23:
  - Species 134: MAW_FISH

Case 127 @ 0x1964DCB19:
  - Species   4: DWARF

Case 128 @ 0x198B1B314:
  - Species  69: CHICKEN

Case 129 @ 0x19ED9B314:
  - Species 100: CAMEL

Case 130 @ 0x19EF1B3D5:
  - Species 137: BEAVER

Case 131 @ 0x1A0D4545C:
  - Species 182: DARK_CULTIST_F

Case 132 @ 0x1A0D656EA:
  - Species  89: IMP

Case 133 @ 0x1A1484E5C:
  - Species 133: LANTERN_FISH

Case 134 @ 0x1A4A3545C:
  - Species   7: GOBLIN_F
  - Species  15: ORC_F

Case 135 @ 0x1A95DCB14:
  - Species  39: OLD_MAN

Case 136 @ 0x1AAC2CB14:
  - Species 127: BLUE_FISH

Case 137 @ 0x1AEB531E0:
  - Species  12: FROGMAN

Case 138 @ 0x1B8D4545C:
  - Species 197: MONSTROSITY

Case 139 @ 0x1BE36CB14:
  - Species 119: GINSENG

Case 140 @ 0x1C1A40C6A:
  - Species  24: BAT

Case 141 @ 0x1C1A60C69:
  - Species  23: CRAB

Case 142 @ 0x1C1DA1330:
  - Species 130: MERMAID

Case 143 @ 0x1C4C7469D:
  - Species 164: BABY_ELEPHANT

Case 144 @ 0x1C84ECB21:
  - Species  44: BROWN_ALPACA

Case 145 @ 0x1C84ECB22:
  - Species  61: ROCKLING
  - Species 143: OSTRICH
  - Species 176: SNOW_LIONESS

Case 146 @ 0x1C84ECB23:
  - Species  27: BUSH

Case 147 @ 0x1C84ECB32:
  - Species 120: CACTUS

Case 148 @ 0x1C857469D:
  - Species 150: GIRAFFE

Case 149 @ 0x1C85F469D:
  - Species 151: WARTHOG

Case 150 @ 0x1C867469D:
  - Species 152: ANTELOPE

Case 151 @ 0x1C86F469D:
  - Species 153: MAKAKE

Case 152 @ 0x1C877469D:
  - Species 154: SKELETON_DOG

Case 153 @ 0x1C877B797:
  - Species   9: LIZARDMAN_F
  - Species  17: GREEN_SLIME

Case 154 @ 0x1C8794015:
  - Species  65: GNOBOLD

Case 155 @ 0x1C87F469D:
  - Species 155: LAVA_TURTLE

Case 156 @ 0x1C887469D:
  - Species 156: MANTIS

Case 157 @ 0x1C88A545C:
  - Species 149: HYENA

Case 158 @ 0x1C88F469D:
  - Species 157: PLANT_CREATURE

Case 159 @ 0x1C891E6F2:
  - Species  87: DJINN

Case 160 @ 0x1C897469D:
  - Species 158: RADISH_CREATURE

Case 161 @ 0x1C89F469D:
  - Species 159: RADISH_CREATURE_SPROUT

Case 162 @ 0x1C8A52024:
  - Species   8: LIZARDMAN
  - Species  16: ZOMBIE

Case 163 @ 0x1C8A7469D:
  - Species 160: PLANT_CREATURE_SPROUT

Case 164 @ 0x1C8AF469D:
  - Species 161: ONIONLING

Case 165 @ 0x1C8B7469D:
  - Species 162: DESERT_ONIONLING

Case 166 @ 0x1C8BF469D:
  - Species 163: SEEKER

Case 167 @ 0x1C94ECB22:
  - Species 191: BLOOMLING
  - Species 198: DEMON_PORTAL

Case 168 @ 0x1CC4ECB22:
  - Species 183: CRAWLER

Case 169 @ 0x1CD18F45C:
  - Species 125: VASE

Case 170 @ 0x1D094585D:
  - Species 189: CHILING_SPROUT

Case 171 @ 0x1D0D4545C:
  - Species 190: HABANERO

Case 172 @ 0x1D3A62168:
  - Species  25: TROLL

Case 173 @ 0x1D75DCB14:
  - Species  96: PENGUIN

Case 174 @ 0x1F24ECB24:
  - Species 129: SEAHORSE
*/

} // namespace creaturegen
