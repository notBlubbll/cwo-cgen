#pragma once
// Species dispatch system for the REAL Cube World Omega 0.2.5 build.
// Species ID range handled by the creaturegen species switch: 4..202 (199 entries).
// Regenerated 2026-12-03 from the binary's own jump table at VA 0x180506c10
// (consumed by FUN_180140e60). The earlier "jump table at RVA 0x4ECB14" note
// was wrong for 0.2.5 -- 0x1804ECB14 is code, not a table.
//
// Two different things are often confused under "dispatch":
//   * paint-params / transform switch  -> FUN_180140e60 + table 0x180506c10 (this file)
//   * per-(species, part) voxel closure -> FUN_180145690 (39 species, 74 closures;
//     see procedural_species_has_part() below)

#include <cstdint>
#include <string_view>
#include <array>

namespace creaturegen {

// Species IDs (model numbers 0-202, but creaturegen only handles 4-200)
enum class SpeciesId : uint32_t {
    ELF = 0,
    ELF_F = 1,
    HUMAN = 2,
    HUMAN_F = 3,
    DWARF = 4,
    DWARF_F = 5,
    GOBLIN = 6,
    GOBLIN_F = 7,
    LIZARDMAN = 8,
    LIZARDMAN_F = 9,
    UNDEAD = 10,
    UNDEAD_F = 11,
    FROGMAN = 12,
    FROGMAN_F = 13,
    ORC = 14,
    ORC_F = 15,
    ZOMBIE = 16,
    GREEN_SLIME = 17,
    BLUE_SLIME = 18,
    PINK_SLIME = 19,
    YELLOW_SLIME = 20,
    HEDGEHOG = 21,
    HORNET = 22,
    CRAB = 23,
    BAT = 24,
    TROLL = 25,
    OGRE = 26,
    BUSH = 27,
    SNOW_BUSH = 28,
    IRON_DEPOSIT = 29,
    SILVER_DEPOSIT = 30,
    GOLD_DEPOSIT = 31,
    EMERALD_DEPOSIT = 32,
    SAPPHIRE_DEPOSIT = 33,
    RUBY_DEPOSIT = 34,
    DIAMOND_DEPOSIT = 35,
    WATER_BUBBLE = 36,
    MOLE = 37,
    SKELETON = 38,
    OLD_MAN = 39,
    COLLIE = 40,
    SHEPHERD_DOG = 41,
    SKULL_BULL = 42,
    ALPACA = 43,
    BROWN_ALPACA = 44,
    EGG = 45,
    TURTLE = 46,
    TERRIER = 47,
    SCOTTISH_TERRIER = 48,
    WOLF = 49,
    PANTHER = 50,
    CAT = 51,
    BROWN_CAT = 52,
    WHITE_CAT = 53,
    PIG = 54,
    SHEEP = 55,
    BUNNY = 56,
    PORCUPINE = 57,
    FRIGHTENER = 58,
    SAND_HORROR = 59,
    WIZARD = 60,
    ROCKLING = 61,
    GNOLL = 62,
    POLAR_GNOLL = 63,
    MONKEY = 64,
    GNOBOLD = 65,
    INSECTOID = 66,
    INSECT_GUARD = 67,
    CROW = 68,
    CHICKEN = 69,
    SEAGULL = 70,
    PARROT = 71,
    FLY = 72,
    MIDGE = 73,
    MOSQUITO = 74,
    PLAIN_RUNNER = 75,
    LEAF_RUNNER = 76,
    SNOW_RUNNER = 77,
    DESERT_RUNNER = 78,
    PEACOCK = 79,
    FROG = 80,
    DUCKBILL = 81,
    CROCODILE = 82,
    ANUBIS = 83,
    HORUS = 84,
    JESTER = 85,
    SPECTRINO = 86,
    DJINN = 87,
    MINOTAUR = 88,
    IMP = 89,
    SQUID = 90,
    BITER = 91,
    KOALA = 92,
    SQUIRREL = 93,
    RACCOON = 94,
    OWL = 95,
    PENGUIN = 96,
    WEREWOLF = 97,
    VAMPIRE = 98,
    PONY = 99,
    CAMEL = 100,
    COW = 101,
    BARK_BEETLE = 102,
    FIRE_BEETLE = 103,
    SNOUT_BEETLE = 104,
    LEMON_BEETLE = 105,
    HELL_DEMON = 106,
    GOLEM = 107,
    EMBER_GOLEM = 108,
    SNOW_GOLEM = 109,
    YETI = 110,
    CYCLOPS = 111,
    MAMMOTH = 112,
    LICH = 113,
    SNOW_BERRY_BUSH = 114,
    COTTON_PLANT = 115,
    SCRUB = 116,
    COBWEB_SCRUB = 117,
    FIRE_SCRUB = 118,
    GINSENG = 119,
    CACTUS = 120,
    THORN_TREE = 121,
    SCARE_CROW = 122,
    AIM = 123,
    DUMMY = 124,
    VASE = 125,
    BOMB = 126,
    BLUE_FISH = 127,
    YELLOW_FISH = 128,
    SEAHORSE = 129,
    MERMAID = 130,
    MERMAN = 131,
    SHARK = 132,
    LANTERN_FISH = 133,
    MAW_FISH = 134,
    PIRANHA = 135,
    BLOW_FISH = 136,
    BEAVER = 137,
    MOOSE = 138,
    ZEBRA = 139,
    ELEPHANT = 140,
    ICELING = 141,
    RHINO = 142,
    OSTRICH = 143,
    LION = 144,
    LIONESS = 145,
    SKELETON_KNIGHT = 146,
    SKELETON_HORSE = 147,
    SORCERER = 148,
    HYENA = 149,
    GIRAFFE = 150,
    WARTHOG = 151,
    ANTELOPE = 152,
    MAKAKE = 153,
    SKELETON_DOG = 154,
    LAVA_TURTLE = 155,
    MANTIS = 156,
    PLANT_CREATURE = 157,
    RADISH_CREATURE = 158,
    RADISH_CREATURE_SPROUT = 159,
    PLANT_CREATURE_SPROUT = 160,
    ONIONLING = 161,
    DESERT_ONIONLING = 162,
    SEEKER = 163,
    BABY_ELEPHANT = 164,
    BABY_MAMMOTH = 165,
    PIRATE = 166,
    PIRATE_F = 167,
    PIRATE_CAPTAIN = 168,
    FLAMINGO = 169,
    TOUCAN = 170,
    SILVER_LION = 171,
    BLUE_TURTLE = 172,
    SNOW_GNOBOLD = 173,
    SAVAGE_DOG = 174,
    SNOW_LION = 175,
    SNOW_LIONESS = 176,
    SNOW_LEOPARD = 177,
    ALPHA_DOG = 178,
    FLYING_EYE = 179,
    DEMON_MARAUDER = 180,
    DARK_CULTIST = 181,
    DARK_CULTIST_F = 182,
    CRAWLER = 183,
    NECROMANCER = 184,
    TREANT = 185,
    WRAITH = 186,
    MANA_DEER = 187,
    CHILING = 188,
    CHILING_SPROUT = 189,
    HABANERO = 190,
    BLOOMLING = 191,
    CATERPILLAR = 192,
    EARTH_CATERPILLAR = 193,
    SNAIL = 194,
    DARK_JESTER = 195,
    MEAN_MUSHROOM = 196,
    MONSTROSITY = 197,
    DEMON_PORTAL = 198,
    ANGEL = 199,
    FOREST_SPIRIT = 200,
    DEMONIC_IDOL = 201,
    DARK_TROLL = 202,
};

// Number of paint-param handler cases in the real 0.2.5 species switch:
// 137 distinct handler targets + 1 default (species 36 WATER_BUBBLE and any
// out-of-range id both take the default path). Decoded from table 0x180506c10.
constexpr size_t NUM_HANDLER_CASES = 138;
constexpr int CASE_DEFAULT = static_cast<int>(NUM_HANDLER_CASES) - 1;  // 137

// Species ID bounds for dispatch (binary: 0xc6 < (species - 4) -> default)
constexpr uint32_t SPECIES_MIN = 4;
constexpr uint32_t SPECIES_MAX = 202;
constexpr uint32_t SPECIES_COUNT = 199;

// Get species name
const char* species_name(SpeciesId id);

// Get the handler case index for a species (species that share a paint-param
// handler have the same case). Out-of-range ids return CASE_DEFAULT (137),
// exactly like the binary's range check; they are NOT rejected.
int species_to_case(uint32_t species_id);

// Which (species, part) pairs have a real procedural voxel closure in 0.2.5.
// Determined 2026-12-03 by calling the DLL's own closure factory
// FUN_180145690(species, part, body, detail, variant) for all 203 x 13 slots:
// 39 species, 163 pairs, 74 distinct closures. Every other species is a
// static .cub model. Part ids follow the binary: 0 head, 1 eyes, 2/3 hands,
// 4/5 shoulders, 6 body, 8/9 feet, 10/11 wings, 12 tail (7 is unused).
bool procedural_species_has_part(uint32_t species_id, uint32_t part);

// UNVERIFIED placeholder. These fields are not the binary's 252-byte paint
// record. Proven colour writes live in paint_params.cpp (kColourWrites).
struct SpeciesParams {
    float scale;        // Body scale factor
    float height;       // Height offset
    uint32_t flags;     // Rendering flags
    uint8_t colorR, colorG, colorB;  // Base color
    uint8_t painterSet; // Which painter set to use
};

// Get parameters for a species
const SpeciesParams& get_species_params(uint32_t species_id);

// Check if species ID is inside the creaturegen species switch range (4..202).
// NOTE: this is NOT the same as "is procedurally generated" -- 163 of these
// species are static .cub models with no closure (use procedural_species_has_part).
inline bool is_valid_species(uint32_t id) {
    return id >= SPECIES_MIN && id <= SPECIES_MAX;
}

} // namespace creaturegen
