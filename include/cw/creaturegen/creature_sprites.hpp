#pragma once
// Auto-generated from Omega binary decompilation (FUN_1803a4e20)
// Creature ID -> Body Part -> Sprite filename

#include <cstdint>
#include <string_view>
#include <unordered_map>

namespace cw::creaturegen {

// Part indices from param_4 in sprite resolution function
enum class BodyPart : uint8_t {
    Head = 0,
    Eyes = 1,
    LeftHand = 2,
    RightHand = 3,
    Body = 6,
    LeftFoot = 8,
    RightFoot = 9,
    LeftWing = 10,
    RightWing = 11,
    Tail = 12,
};

// Game's default part positions (Creature.h:285-304)
struct PartOffset {
    float x, y, z;  // Game coords: X=left/right, Y=depth, Z=height
    float scale;
};

constexpr PartOffset DEFAULT_HEAD   = {0.0f, 0.5f, 5.0f, 1.01f};
constexpr PartOffset DEFAULT_CHEST  = {0.0f, 0.0f, -5.0f, 1.0f};
constexpr PartOffset DEFAULT_HANDS  = {6.0f, 0.0f, 0.0f, 1.0f};
constexpr PartOffset DEFAULT_FEET   = {3.0f, 1.0f, -10.5f, 0.98f};
constexpr PartOffset DEFAULT_TAIL   = {0.0f, 0.0f, -6.0f, 0.8f};

// Creature sprite lookup table
// Returns sprite filename for a creature ID and part
inline std::string_view getCreatureSprite(uint32_t creatureId, BodyPart part) {
    // Data extracted from Omega binary
    static const std::unordered_map<uint32_t, std::unordered_map<BodyPart, std::string_view>> SPRITES = {
        {24, {{
            {BodyPart::Head, "bat-head.cub"},
            {BodyPart::Body, "bat-body.cub"},
            {BodyPart::LeftFoot, "bat-foot.cub"},
            {BodyPart::LeftWing, "bat-hand.cub"},
        }},
        {37, {{
            {BodyPart::Head, "mole-head.cub"},
            {BodyPart::LeftHand, "mole-hand.cub"},
            {BodyPart::Body, "mole-body.cub"},
            {BodyPart::LeftFoot, "mole-foot.cub"},
        }},
        {38, {{
            {BodyPart::Head, "skeleton-head.cub"},
            {BodyPart::LeftHand, "skeleton-hand.cub"},
            {BodyPart::Body, "skeleton-body.cub"},
            {BodyPart::LeftFoot, "skeleton-foot.cub"},
        }},
        {39, {{
            {BodyPart::Head, "old-head.cub"},
            {BodyPart::LeftHand, "hand2.cub"},
            {BodyPart::Body, "body2.cub"},
            {BodyPart::LeftFoot, "foot.cub"},
        }},
        {40, {{
            {BodyPart::Head, "collie-head.cub"},
            {BodyPart::LeftHand, "collie-hand.cub"},
            {BodyPart::Body, "collie-body.cub"},
            {BodyPart::LeftFoot, "collie-foot.cub"},
            {BodyPart::Tail, "collie-tail.cub"},
        }},
        {41, {{
            {BodyPart::Head, "shepherd-dog-head.cub"},
            {BodyPart::LeftHand, "shepherd-dog-hand.cub"},
            {BodyPart::Body, "shepherd-dog-body.cub"},
            {BodyPart::LeftFoot, "shepherd-dog-foot.cub"},
            {BodyPart::Tail, "shepherd-dog-tail.cub"},
        }},
        {42, {{
            {BodyPart::Head, "skull-bull-head.cub"},
            {BodyPart::LeftHand, "skull-bull-hand.cub"},
            {BodyPart::Body, "skull-bull-body.cub"},
            {BodyPart::LeftFoot, "skull-bull-foot.cub"},
            {BodyPart::Tail, "skull-bull-tail.cub"},
        }},
        {43, {{
            {BodyPart::Head, "alpaca-head.cub"},
            {BodyPart::LeftHand, "alpaca-hand.cub"},
            {BodyPart::Body, "alpaca-body.cub"},
            {BodyPart::LeftFoot, "alpaca-foot.cub"},
        }},
        {44, {{
            {BodyPart::Head, "alpaca-brown-head.cub"},
            {BodyPart::LeftHand, "alpaca-brown-hand.cub"},
            {BodyPart::Body, "alpaca-brown-body.cub"},
            {BodyPart::LeftFoot, "alpaca-brown-foot.cub"},
        }},
        {46, {{
            {BodyPart::Head, "turtle-head.cub"},
            {BodyPart::LeftFoot, "turtle-foot.cub"},
            {BodyPart::Body, "turtle-body.cub"},
        }},
        {47, {{
            {BodyPart::Head, "dog-head2.cub"},
            {BodyPart::LeftHand, "dog-hand2.cub"},
            {BodyPart::Body, "dog-body2.cub"},
            {BodyPart::LeftFoot, "dog-foot2.cub"},
            {BodyPart::Tail, "dog-tail2.cub"},
        }},
        {48, {{
            {BodyPart::Head, "scottish-terrier-head.cub"},
            {BodyPart::LeftHand, "scottish-terrier-hand.cub"},
            {BodyPart::Body, "scottish-terrier-body.cub"},
            {BodyPart::LeftFoot, "scottish-terrier-foot.cub"},
            {BodyPart::Tail, "scottish-terrier-tail.cub"},
        }},
        {49, {{
            {BodyPart::Head, "wolf-head.cub"},
            {BodyPart::LeftHand, "wolf-hand.cub"},
            {BodyPart::Body, "wolf-body.cub"},
            {BodyPart::LeftFoot, "wolf-foot.cub"},
            {BodyPart::Tail, "wolf-tail.cub"},
        }},
        {50, {{
            {BodyPart::Head, "panther-head.cub"},
            {BodyPart::LeftFoot, "panther-foot.cub"},
            {BodyPart::Body, "panther-body.cub"},
            {BodyPart::Tail, "panther-tail.cub"},
        }},
        {51, {{
            {BodyPart::Head, "cat-head.cub"},
            {BodyPart::LeftHand, "cat-hand.cub"},
            {BodyPart::Body, "cat-body.cub"},
            {BodyPart::LeftFoot, "cat-foot.cub"},
            {BodyPart::Tail, "cat-tail.cub"},
        }},
        {52, {{
            {BodyPart::Head, "cat-head2.cub"},
            {BodyPart::LeftHand, "cat-hand2.cub"},
            {BodyPart::Body, "cat-body2.cub"},
            {BodyPart::LeftFoot, "cat-foot2.cub"},
            {BodyPart::Tail, "cat-tail2.cub"},
        }},
        {53, {{
            {BodyPart::Head, "cat-head3.cub"},
            {BodyPart::LeftHand, "cat-hand3.cub"},
            {BodyPart::Body, "cat-body3.cub"},
            {BodyPart::LeftFoot, "cat-foot3.cub"},
            {BodyPart::Tail, "cat-tail3.cub"},
        }},
        {54, {{
            {BodyPart::Head, "pig-head.cub"},
            {BodyPart::LeftFoot, "pig-foot.cub"},
            {BodyPart::Body, "pig-body.cub"},
        }},
        {55, {{
            {BodyPart::Head, "sheep-head.cub"},
            {BodyPart::LeftFoot, "sheep-foot.cub"},
            {BodyPart::Body, "sheep-body.cub"},
        }},
        {60, {{
            {BodyPart::Head, "wizard-head.cub"},
            {BodyPart::Body, "wizard-body.cub"},
        }},
        {62, {{
            {BodyPart::Head, "gnoll-head.cub"},
            {BodyPart::LeftHand, "gnoll-hand.cub"},
            {BodyPart::Body, "gnoll-body.cub"},
            {BodyPart::LeftFoot, "gnoll-foot.cub"},
        }},
        {63, {{
            {BodyPart::Head, "polar-gnoll-head.cub"},
            {BodyPart::LeftHand, "polar-gnoll-hand.cub"},
            {BodyPart::Body, "polar-gnoll-body.cub"},
            {BodyPart::LeftFoot, "polar-gnoll-foot.cub"},
        }},
        {64, {{
            {BodyPart::Head, "monkey-head.cub"},
            {BodyPart::LeftHand, "monkey-hand.cub"},
            {BodyPart::Body, "monkey-body.cub"},
            {BodyPart::LeftFoot, "monkey-foot.cub"},
        }},
        {65, {{
            {BodyPart::Head, "gnobold-head.cub"},
            {BodyPart::LeftHand, "gnobold-hand.cub"},
            {BodyPart::Body, "zombie-body.cub"},
            {BodyPart::LeftFoot, "gnobold-foot.cub"},
        }},
        {66, {{
            {BodyPart::Head, "insectoid-head.cub"},
            {BodyPart::LeftHand, "insectoid-hand.cub"},
            {BodyPart::Body, "insectoid-body.cub"},
            {BodyPart::LeftFoot, "insectoid-foot.cub"},
        }},
        {67, {{
            {BodyPart::Head, "insect-guard-head.cub"},
            {BodyPart::LeftHand, "insect-guard-hand.cub"},
            {BodyPart::Body, "insect-guard-body.cub"},
            {BodyPart::LeftFoot, "insect-guard-foot.cub"},
            {BodyPart::LeftWing, "insect-guard-wing.cub"},
        }},
        {68, {{
            {BodyPart::Head, "crow-head.cub"},
            {BodyPart::Body, "crow-body.cub"},
            {BodyPart::LeftFoot, "crow-foot.cub"},
            {BodyPart::LeftWing, "crow-hand.cub"},
        }},
        {69, {{
            {BodyPart::Head, "chicken-head.cub"},
            {BodyPart::Body, "chicken-body.cub"},
            {BodyPart::LeftFoot, "chicken-foot.cub"},
            {BodyPart::LeftWing, "chicken-hand.cub"},
        }},
        {70, {{
            {BodyPart::Head, "seagull-head.cub"},
            {BodyPart::Body, "seagull-body.cub"},
            {BodyPart::LeftFoot, "seagull-foot.cub"},
            {BodyPart::LeftWing, "seagull-hand.cub"},
        }},
        {71, {{
            {BodyPart::Head, "parrot-blue-head.cub"},
            {BodyPart::Body, "parrot-blue-body.cub"},
            {BodyPart::LeftFoot, "parrot-blue-foot.cub"},
            {BodyPart::LeftWing, "parrot-blue-hand.cub"},
        }},
        {72, {{
            {BodyPart::Head, "fly-head.cub"},
            {BodyPart::Body, "fly-body.cub"},
            {BodyPart::LeftFoot, "fly-foot.cub"},
            {BodyPart::LeftWing, "fly-hand.cub"},
        }},
        {73, {{
            {BodyPart::Head, "midge-head.cub"},
            {BodyPart::Body, "midge-body.cub"},
            {BodyPart::LeftFoot, "midge-foot.cub"},
            {BodyPart::LeftWing, "midge-hand.cub"},
        }},
        {74, {{
            {BodyPart::Head, "mosquito-head.cub"},
            {BodyPart::Body, "mosquito-body.cub"},
            {BodyPart::LeftFoot, "mosquito-foot.cub"},
            {BodyPart::LeftWing, "mosquito-hand.cub"},
        }},
        {80, {{
            {BodyPart::Head, "frog-head.cub"},
            {BodyPart::LeftHand, "frog-hand.cub"},
            {BodyPart::Body, "frog-body.cub"},
            {BodyPart::LeftFoot, "frog-foot.cub"},
        }},
        {81, {{
            {BodyPart::Head, "duckbill-head.cub"},
            {BodyPart::LeftFoot, "duckbill-foot.cub"},
            {BodyPart::Body, "duckbill-body.cub"},
            {BodyPart::Tail, "duckbill-tail.cub"},
        }},
        {82, {{
            {BodyPart::Head, "crocodile-head.cub"},
            {BodyPart::LeftFoot, "crocodile-foot.cub"},
            {BodyPart::Body, "crocodile-body.cub"},
        }},
        {83, {{
            {BodyPart::Head, "anubis-head.cub"},
            {BodyPart::LeftHand, "anubis-hand.cub"},
            {BodyPart::Body, "anubis-body.cub"},
            {BodyPart::LeftFoot, "anubis-foot.cub"},
        }},
        {84, {{
            {BodyPart::Head, "horus-head.cub"},
            {BodyPart::LeftHand, "horus-hand.cub"},
            {BodyPart::Body, "horus-body.cub"},
            {BodyPart::LeftFoot, "horus-foot.cub"},
        }},
        {85, {{
            {BodyPart::Head, "jester-head.cub"},
            {BodyPart::LeftHand, "jester-hand.cub"},
            {BodyPart::Body, "jester-body.cub"},
            {BodyPart::LeftFoot, "jester-foot.cub"},
        }},
        {86, {{
            {BodyPart::Head, "spectrino-head.cub"},
            {BodyPart::LeftHand, "spectrino-hand.cub"},
            {BodyPart::Body, "spectrino-body.cub"},
            {BodyPart::LeftFoot, "spectrino-foot.cub"},
        }},
        {87, {{
            {BodyPart::Head, "djinn-head.cub"},
            {BodyPart::LeftHand, "djinn-hand.cub"},
            {BodyPart::Body, "djinn-body.cub"},
            {BodyPart::LeftFoot, "djinn-foot.cub"},
        }},
        {88, {{
            {BodyPart::Head, "minotaur-head.cub"},
            {BodyPart::LeftHand, "minotaur-hand.cub"},
            {BodyPart::Body, "minotaur-body.cub"},
            {BodyPart::LeftFoot, "minotaur-foot.cub"},
        }},
        {89, {{
            {BodyPart::Head, "imp-head.cub"},
            {BodyPart::LeftHand, "imp-hand.cub"},
            {BodyPart::Body, "imp-body.cub"},
            {BodyPart::LeftFoot, "imp-foot.cub"},
        }},
        {91, {{
            {BodyPart::Head, "biter-head.cub"},
            {BodyPart::LeftHand, "biter-hand.cub"},
            {BodyPart::Body, "biter-body.cub"},
            {BodyPart::LeftFoot, "biter-foot.cub"},
        }},
        {92, {{
            {BodyPart::Head, "koala-head.cub"},
            {BodyPart::LeftHand, "koala-hand.cub"},
            {BodyPart::Body, "koala-body.cub"},
            {BodyPart::LeftFoot, "koala-foot.cub"},
        }},
        {93, {{
            {BodyPart::Head, "squirrel-head.cub"},
            {BodyPart::LeftHand, "squirrel-hand.cub"},
            {BodyPart::Body, "squirrel-body.cub"},
            {BodyPart::LeftFoot, "squirrel-foot.cub"},
        }},
        {94, {{
            {BodyPart::Head, "raccoon-head.cub"},
            {BodyPart::LeftHand, "raccoon-hand.cub"},
            {BodyPart::Body, "raccoon-body.cub"},
            {BodyPart::LeftFoot, "raccoon-foot.cub"},
        }},
        {96, {{
            {BodyPart::Head, "penguin-head.cub"},
            {BodyPart::LeftHand, "penguin-hand.cub"},
            {BodyPart::Body, "penguin-body.cub"},
            {BodyPart::LeftFoot, "penguin-foot.cub"},
        }},
        {97, {{
            {BodyPart::Head, "werewolf-head.cub"},
            {BodyPart::LeftHand, "werewolf-hand.cub"},
            {BodyPart::Body, "werewolf-body.cub"},
            {BodyPart::LeftFoot, "werewolf-foot.cub"},
        }},
        {98, {{
            {BodyPart::Head, "camel-head.cub"},
            {BodyPart::LeftHand, "vampire-hand.cub"},
            {BodyPart::Body, "camel-body.cub"},
            {BodyPart::LeftFoot, "camel-foot.cub"},
            {BodyPart::Tail, "pony-tail.cub"},
        }},
        {101, {{
            {BodyPart::Head, "cow-head.cub"},
            {BodyPart::LeftFoot, "cow-foot.cub"},
            {BodyPart::Body, "cow-body.cub"},
        }},
        {106, {{
            {BodyPart::Head, "hell-demon-head.cub"},
            {BodyPart::LeftHand, "hell-demon-hand.cub"},
            {BodyPart::Body, "hell-demon-body.cub"},
            {BodyPart::LeftFoot, "hell-demon-foot.cub"},
        }},
        {107, {{
            {BodyPart::Head, "golem-head.cub"},
            {BodyPart::LeftHand, "golem-hand.cub"},
            {BodyPart::Body, "golem-body.cub"},
            {BodyPart::LeftFoot, "golem-foot.cub"},
        }},
        {108, {{
            {BodyPart::Head, "golem-ember-head.cub"},
            {BodyPart::LeftHand, "golem-ember-hand.cub"},
            {BodyPart::Body, "golem-ember-body.cub"},
            {BodyPart::LeftFoot, "golem-ember-foot.cub"},
        }},
        {109, {{
            {BodyPart::Head, "golem-snow-head.cub"},
            {BodyPart::LeftHand, "golem-snow-hand.cub"},
            {BodyPart::Body, "golem-snow-body.cub"},
            {BodyPart::LeftFoot, "golem-snow-foot.cub"},
        }},
        {110, {{
            {BodyPart::Head, "yeti-head.cub"},
            {BodyPart::LeftHand, "yeti-hand.cub"},
            {BodyPart::Body, "yeti-body.cub"},
            {BodyPart::LeftFoot, "yeti-foot.cub"},
        }},
        {111, {{
            {BodyPart::Head, "cyclops-head.cub"},
            {BodyPart::LeftHand, "cyclops-hand.cub"},
            {BodyPart::Body, "cyclops-body.cub"},
            {BodyPart::LeftFoot, "cyclops-foot.cub"},
        }},
        {112, {{
            {BodyPart::Head, "mammoth-head.cub"},
            {BodyPart::LeftFoot, "mammoth-foot.cub"},
            {BodyPart::Body, "mammoth-body.cub"},
        }},
        {137, {{
            {BodyPart::Head, "beaver-head.cub"},
            {BodyPart::LeftHand, "beaver-hand.cub"},
            {BodyPart::Body, "beaver-body.cub"},
            {BodyPart::LeftFoot, "beaver-foot.cub"},
        }},
        {138, {{
            {BodyPart::Head, "moose-head.cub"},
            {BodyPart::LeftFoot, "moose-foot.cub"},
            {BodyPart::Body, "moose-body.cub"},
        }},
        {139, {{
            {BodyPart::Head, "zebra-head.cub"},
            {BodyPart::LeftFoot, "zebra-foot.cub"},
            {BodyPart::Body, "zebra-body.cub"},
            {BodyPart::Tail, "zebra-tail.cub"},
        }},
        {140, {{
            {BodyPart::Head, "elephant-head.cub"},
            {BodyPart::LeftFoot, "elephant-foot.cub"},
            {BodyPart::Body, "elephant-body.cub"},
        }},
        {141, {{
            {BodyPart::Head, "iceling-head.cub"},
            {BodyPart::LeftHand, "iceling-hand.cub"},
            {BodyPart::Body, "iceling-body.cub"},
            {BodyPart::LeftFoot, "iceling-foot.cub"},
        }},
        {142, {{
            {BodyPart::Head, "rhino-head.cub"},
            {BodyPart::LeftFoot, "rhino-foot.cub"},
            {BodyPart::Body, "rhino-body.cub"},
        }},
        {144, {{
            {BodyPart::Head, "lion-head-male.cub"},
            {BodyPart::LeftFoot, "lion-foot.cub"},
            {BodyPart::Body, "lion-body.cub"},
            {BodyPart::Tail, "lion-tail.cub"},
        }},
        {145, {{
            {BodyPart::Head, "lion-head-female.cub"},
        }},
        {146, {{
            {BodyPart::LeftHand, "skeleton-knight-hand.cub"},
            {BodyPart::Body, "skeleton-knight-body.cub"},
            {BodyPart::LeftFoot, "skeleton-foot.cub"},
        }},
        {147, {{
            {BodyPart::Head, "skull-horse-head.cub"},
            {BodyPart::LeftFoot, "skull-horse-foot.cub"},
            {BodyPart::Body, "skull-horse-body.cub"},
            {BodyPart::Tail, "skull-horse-tail.cub"},
        }},
        {149, {{
            {BodyPart::Head, "hyena-head.cub"},
            {BodyPart::LeftHand, "hyena-hand.cub"},
            {BodyPart::Body, "hyena-body.cub"},
            {BodyPart::LeftFoot, "hyena-foot.cub"},
            {BodyPart::Tail, "hyena-tail.cub"},
        }},
        {150, {{
            {BodyPart::Head, "giraffe-head.cub"},
            {BodyPart::LeftFoot, "giraffe-foot.cub"},
            {BodyPart::Body, "giraffe-body.cub"},
        }},
        {151, {{
            {BodyPart::Head, "warthog-head.cub"},
            {BodyPart::LeftFoot, "warthog-foot.cub"},
            {BodyPart::Body, "warthog-body.cub"},
        }},
        {152, {{
            {BodyPart::Head, "antelope-head.cub"},
            {BodyPart::LeftFoot, "antelope-foot.cub"},
            {BodyPart::Body, "antelope-body.cub"},
        }},
        {153, {{
            {BodyPart::Head, "makake-head.cub"},
            {BodyPart::LeftHand, "makake-hand.cub"},
            {BodyPart::Body, "makake-body.cub"},
            {BodyPart::LeftFoot, "makake-foot.cub"},
        }},
        {154, {{
            {BodyPart::Head, "skeleton-dog-head.cub"},
            {BodyPart::LeftHand, "skeleton-dog-hand.cub"},
            {BodyPart::Body, "skeleton-dog-body.cub"},
            {BodyPart::LeftFoot, "skeleton-dog-foot.cub"},
        }},
        {155, {{
            {BodyPart::Head, "lava-turtle-head.cub"},
            {BodyPart::LeftFoot, "lava-turtle-foot.cub"},
            {BodyPart::Body, "lava-turtle-body.cub"},
        }},
        {156, {{
            {BodyPart::Head, "mantis-head.cub"},
            {BodyPart::LeftHand, "mantis-hand.cub"},
            {BodyPart::Body, "mantis-body.cub"},
            {BodyPart::LeftFoot, "mantis-foot.cub"},
        }},
        {157, {{
            {BodyPart::Head, "plant-creature-head.cub"},
            {BodyPart::LeftHand, "plant-creature-hand.cub"},
            {BodyPart::Body, "plant-creature-body.cub"},
            {BodyPart::LeftFoot, "plant-creature-foot.cub"},
        }},
        {163, {{
            {BodyPart::Head, "seeker-head.cub"},
            {BodyPart::LeftHand, "seeker-hand.cub"},
            {BodyPart::Body, "seeker-body.cub"},
            {BodyPart::LeftFoot, "seeker-foot.cub"},
        }},
        {164, {{
            {BodyPart::Head, "elephant-baby-head.cub"},
            {BodyPart::LeftFoot, "elephant-baby-foot.cub"},
            {BodyPart::Body, "elephant-baby-body.cub"},
        }},
        {165, {{
            {BodyPart::Head, "mammoth-baby-head.cub"},
            {BodyPart::LeftFoot, "mammoth-baby-foot.cub"},
            {BodyPart::Body, "mammoth-baby-body.cub"},
        }},
        {166, {{
            {BodyPart::LeftHand, "pirate-hand.cub"},
            {BodyPart::LeftFoot, "pirate-foot.cub"},
        }},
        {168, {{
            {BodyPart::LeftHand, "pirate-boss-hand.cub"},
            {BodyPart::Body, "pirate-boss-body.cub"},
            {BodyPart::LeftFoot, "pirate-boss-foot.cub"},
        }},
        {171, {{
            {BodyPart::Head, "silver-lion-head.cub"},
            {BodyPart::LeftFoot, "silver-lion-foot.cub"},
            {BodyPart::Body, "silver-lion-body.cub"},
            {BodyPart::Tail, "silver-lion-tail.cub"},
        }},
        {172, {{
            {BodyPart::Head, "blue-turtle-head.cub"},
            {BodyPart::LeftFoot, "blue-turtle-foot.cub"},
            {BodyPart::Body, "blue-turtle-body.cub"},
        }},
        {173, {{
            {BodyPart::Head, "snow-gnobold-head.cub"},
            {BodyPart::LeftHand, "snow-gnobold-hand.cub"},
            {BodyPart::Body, "snow-gnobold-Body.cub"},
            {BodyPart::LeftFoot, "snow-gnobold-foot.cub"},
        }},
        {174, {{
            {BodyPart::Head, "savage-dog-head.cub"},
            {BodyPart::LeftHand, "savage-dog-hand.cub"},
            {BodyPart::Body, "savage-dog-body.cub"},
            {BodyPart::LeftFoot, "savage-dog-foot.cub"},
            {BodyPart::Tail, "savage-dog-tail.cub"},
        }},
        {175, {{
            {BodyPart::Head, "snow-lion-head-male.cub"},
            {BodyPart::LeftFoot, "snow-lion-foot.cub"},
            {BodyPart::Body, "snow-lion-body.cub"},
            {BodyPart::Tail, "snow-lion-tail.cub"},
        }},
        {176, {{
            {BodyPart::Head, "snow-lion-head-female.cub"},
        }},
        {177, {{
            {BodyPart::Head, "snow-leopard-head.cub"},
            {BodyPart::LeftHand, "snow-leopard-hand.cub"},
            {BodyPart::Body, "snow-leopard-body.cub"},
            {BodyPart::LeftFoot, "snow-leopard-foot.cub"},
            {BodyPart::Tail, "snow-leopard-tail.cub"},
        }},
        {178, {{
            {BodyPart::Head, "alpha-dog-head.cub"},
            {BodyPart::LeftHand, "alpha-dog-hand.cub"},
            {BodyPart::Body, "alpha-dog-body.cub"},
            {BodyPart::LeftFoot, "alpha-dog-foot.cub"},
            {BodyPart::Tail, "alpha-dog-tail.cub"},
        }},
        {180, {{
            {BodyPart::Head, "demon-marauder-head2.cub"},
            {BodyPart::LeftHand, "demon-marauder-hand.cub"},
            {BodyPart::Body, "demon-marauder-body.cub"},
            {BodyPart::LeftFoot, "demon-marauder-foot.cub"},
        }},
        {181, {{
            {BodyPart::LeftHand, "dark-cultist-hand.cub"},
            {BodyPart::Body, "dark-cultist-body.cub"},
            {BodyPart::LeftFoot, "dark-cultist-foot.cub"},
        }},
        {184, {{
            {BodyPart::Head, "necromancer-head.cub"},
            {BodyPart::LeftHand, "hand2.cub"},
            {BodyPart::Body, "necromancer-body.cub"},
            {BodyPart::LeftFoot, "foot.cub"},
        }},
        {187, {{
            {BodyPart::Head, "mana-deer-head.cub"},
            {BodyPart::LeftHand, "mana-deer-hand.cub"},
            {BodyPart::Body, "mana-deer-body.cub"},
            {BodyPart::LeftFoot, "mana-deer-foot.cub"},
        }},
        {195, {{
            {BodyPart::Head, "dark-jester-head.cub"},
            {BodyPart::LeftHand, "dark-jester-hand.cub"},
            {BodyPart::Body, "dark-jester-body.cub"},
            {BodyPart::LeftFoot, "dark-jester-foot.cub"},
        }},
        {197, {{
            {BodyPart::Head, "angel-head.cub"},
            {BodyPart::LeftHand, "hand2.cub"},
            {BodyPart::Body, "angel-body.cub"},
            {BodyPart::LeftFoot, "monstrosity-foot.cub"},
            {BodyPart::LeftWing, "angel-wings.cub"},
        }},
    };
    
    auto creature_it = SPRITES.find(creatureId);
    if (creature_it == SPRITES.end()) return "";
    
    auto part_it = creature_it->second.find(part);
    if (part_it == creature_it->second.end()) return "";
    
    return part_it->second;
}

// Get all sprites for a creature
inline const std::unordered_map<BodyPart, std::string_view>* getCreatureSprites(uint32_t creatureId) {
    static const std::unordered_map<uint32_t, std::unordered_map<BodyPart, std::string_view>> SPRITES = {
        {24, {{
            {BodyPart::Head, "bat-head.cub"},
            {BodyPart::Body, "bat-body.cub"},
            {BodyPart::LeftFoot, "bat-foot.cub"},
            {BodyPart::LeftWing, "bat-hand.cub"},
        }},
        {37, {{
            {BodyPart::Head, "mole-head.cub"},
            {BodyPart::LeftHand, "mole-hand.cub"},
            {BodyPart::Body, "mole-body.cub"},
            {BodyPart::LeftFoot, "mole-foot.cub"},
        }},
        {38, {{
            {BodyPart::Head, "skeleton-head.cub"},
            {BodyPart::LeftHand, "skeleton-hand.cub"},
            {BodyPart::Body, "skeleton-body.cub"},
            {BodyPart::LeftFoot, "skeleton-foot.cub"},
        }},
        {39, {{
            {BodyPart::Head, "old-head.cub"},
            {BodyPart::LeftHand, "hand2.cub"},
            {BodyPart::Body, "body2.cub"},
            {BodyPart::LeftFoot, "foot.cub"},
        }},
        {40, {{
            {BodyPart::Head, "collie-head.cub"},
            {BodyPart::LeftHand, "collie-hand.cub"},
            {BodyPart::Body, "collie-body.cub"},
            {BodyPart::LeftFoot, "collie-foot.cub"},
            {BodyPart::Tail, "collie-tail.cub"},
        }},
        {41, {{
            {BodyPart::Head, "shepherd-dog-head.cub"},
            {BodyPart::LeftHand, "shepherd-dog-hand.cub"},
            {BodyPart::Body, "shepherd-dog-body.cub"},
            {BodyPart::LeftFoot, "shepherd-dog-foot.cub"},
            {BodyPart::Tail, "shepherd-dog-tail.cub"},
        }},
        {42, {{
            {BodyPart::Head, "skull-bull-head.cub"},
            {BodyPart::LeftHand, "skull-bull-hand.cub"},
            {BodyPart::Body, "skull-bull-body.cub"},
            {BodyPart::LeftFoot, "skull-bull-foot.cub"},
            {BodyPart::Tail, "skull-bull-tail.cub"},
        }},
        {43, {{
            {BodyPart::Head, "alpaca-head.cub"},
            {BodyPart::LeftHand, "alpaca-hand.cub"},
            {BodyPart::Body, "alpaca-body.cub"},
            {BodyPart::LeftFoot, "alpaca-foot.cub"},
        }},
        {44, {{
            {BodyPart::Head, "alpaca-brown-head.cub"},
            {BodyPart::LeftHand, "alpaca-brown-hand.cub"},
            {BodyPart::Body, "alpaca-brown-body.cub"},
            {BodyPart::LeftFoot, "alpaca-brown-foot.cub"},
        }},
        {46, {{
            {BodyPart::Head, "turtle-head.cub"},
            {BodyPart::LeftFoot, "turtle-foot.cub"},
            {BodyPart::Body, "turtle-body.cub"},
        }},
        {47, {{
            {BodyPart::Head, "dog-head2.cub"},
            {BodyPart::LeftHand, "dog-hand2.cub"},
            {BodyPart::Body, "dog-body2.cub"},
            {BodyPart::LeftFoot, "dog-foot2.cub"},
            {BodyPart::Tail, "dog-tail2.cub"},
        }},
        {48, {{
            {BodyPart::Head, "scottish-terrier-head.cub"},
            {BodyPart::LeftHand, "scottish-terrier-hand.cub"},
            {BodyPart::Body, "scottish-terrier-body.cub"},
            {BodyPart::LeftFoot, "scottish-terrier-foot.cub"},
            {BodyPart::Tail, "scottish-terrier-tail.cub"},
        }},
        {49, {{
            {BodyPart::Head, "wolf-head.cub"},
            {BodyPart::LeftHand, "wolf-hand.cub"},
            {BodyPart::Body, "wolf-body.cub"},
            {BodyPart::LeftFoot, "wolf-foot.cub"},
            {BodyPart::Tail, "wolf-tail.cub"},
        }},
        {50, {{
            {BodyPart::Head, "panther-head.cub"},
            {BodyPart::LeftFoot, "panther-foot.cub"},
            {BodyPart::Body, "panther-body.cub"},
            {BodyPart::Tail, "panther-tail.cub"},
        }},
        {51, {{
            {BodyPart::Head, "cat-head.cub"},
            {BodyPart::LeftHand, "cat-hand.cub"},
            {BodyPart::Body, "cat-body.cub"},
            {BodyPart::LeftFoot, "cat-foot.cub"},
            {BodyPart::Tail, "cat-tail.cub"},
        }},
        {52, {{
            {BodyPart::Head, "cat-head2.cub"},
            {BodyPart::LeftHand, "cat-hand2.cub"},
            {BodyPart::Body, "cat-body2.cub"},
            {BodyPart::LeftFoot, "cat-foot2.cub"},
            {BodyPart::Tail, "cat-tail2.cub"},
        }},
        {53, {{
            {BodyPart::Head, "cat-head3.cub"},
            {BodyPart::LeftHand, "cat-hand3.cub"},
            {BodyPart::Body, "cat-body3.cub"},
            {BodyPart::LeftFoot, "cat-foot3.cub"},
            {BodyPart::Tail, "cat-tail3.cub"},
        }},
        {54, {{
            {BodyPart::Head, "pig-head.cub"},
            {BodyPart::LeftFoot, "pig-foot.cub"},
            {BodyPart::Body, "pig-body.cub"},
        }},
        {55, {{
            {BodyPart::Head, "sheep-head.cub"},
            {BodyPart::LeftFoot, "sheep-foot.cub"},
            {BodyPart::Body, "sheep-body.cub"},
        }},
        {60, {{
            {BodyPart::Head, "wizard-head.cub"},
            {BodyPart::Body, "wizard-body.cub"},
        }},
        {62, {{
            {BodyPart::Head, "gnoll-head.cub"},
            {BodyPart::LeftHand, "gnoll-hand.cub"},
            {BodyPart::Body, "gnoll-body.cub"},
            {BodyPart::LeftFoot, "gnoll-foot.cub"},
        }},
        {63, {{
            {BodyPart::Head, "polar-gnoll-head.cub"},
            {BodyPart::LeftHand, "polar-gnoll-hand.cub"},
            {BodyPart::Body, "polar-gnoll-body.cub"},
            {BodyPart::LeftFoot, "polar-gnoll-foot.cub"},
        }},
        {64, {{
            {BodyPart::Head, "monkey-head.cub"},
            {BodyPart::LeftHand, "monkey-hand.cub"},
            {BodyPart::Body, "monkey-body.cub"},
            {BodyPart::LeftFoot, "monkey-foot.cub"},
        }},
        {65, {{
            {BodyPart::Head, "gnobold-head.cub"},
            {BodyPart::LeftHand, "gnobold-hand.cub"},
            {BodyPart::Body, "zombie-body.cub"},
            {BodyPart::LeftFoot, "gnobold-foot.cub"},
        }},
        {66, {{
            {BodyPart::Head, "insectoid-head.cub"},
            {BodyPart::LeftHand, "insectoid-hand.cub"},
            {BodyPart::Body, "insectoid-body.cub"},
            {BodyPart::LeftFoot, "insectoid-foot.cub"},
        }},
        {67, {{
            {BodyPart::Head, "insect-guard-head.cub"},
            {BodyPart::LeftHand, "insect-guard-hand.cub"},
            {BodyPart::Body, "insect-guard-body.cub"},
            {BodyPart::LeftFoot, "insect-guard-foot.cub"},
            {BodyPart::LeftWing, "insect-guard-wing.cub"},
        }},
        {68, {{
            {BodyPart::Head, "crow-head.cub"},
            {BodyPart::Body, "crow-body.cub"},
            {BodyPart::LeftFoot, "crow-foot.cub"},
            {BodyPart::LeftWing, "crow-hand.cub"},
        }},
        {69, {{
            {BodyPart::Head, "chicken-head.cub"},
            {BodyPart::Body, "chicken-body.cub"},
            {BodyPart::LeftFoot, "chicken-foot.cub"},
            {BodyPart::LeftWing, "chicken-hand.cub"},
        }},
        {70, {{
            {BodyPart::Head, "seagull-head.cub"},
            {BodyPart::Body, "seagull-body.cub"},
            {BodyPart::LeftFoot, "seagull-foot.cub"},
            {BodyPart::LeftWing, "seagull-hand.cub"},
        }},
        {71, {{
            {BodyPart::Head, "parrot-blue-head.cub"},
            {BodyPart::Body, "parrot-blue-body.cub"},
            {BodyPart::LeftFoot, "parrot-blue-foot.cub"},
            {BodyPart::LeftWing, "parrot-blue-hand.cub"},
        }},
        {72, {{
            {BodyPart::Head, "fly-head.cub"},
            {BodyPart::Body, "fly-body.cub"},
            {BodyPart::LeftFoot, "fly-foot.cub"},
            {BodyPart::LeftWing, "fly-hand.cub"},
        }},
        {73, {{
            {BodyPart::Head, "midge-head.cub"},
            {BodyPart::Body, "midge-body.cub"},
            {BodyPart::LeftFoot, "midge-foot.cub"},
            {BodyPart::LeftWing, "midge-hand.cub"},
        }},
        {74, {{
            {BodyPart::Head, "mosquito-head.cub"},
            {BodyPart::Body, "mosquito-body.cub"},
            {BodyPart::LeftFoot, "mosquito-foot.cub"},
            {BodyPart::LeftWing, "mosquito-hand.cub"},
        }},
        {80, {{
            {BodyPart::Head, "frog-head.cub"},
            {BodyPart::LeftHand, "frog-hand.cub"},
            {BodyPart::Body, "frog-body.cub"},
            {BodyPart::LeftFoot, "frog-foot.cub"},
        }},
        {81, {{
            {BodyPart::Head, "duckbill-head.cub"},
            {BodyPart::LeftFoot, "duckbill-foot.cub"},
            {BodyPart::Body, "duckbill-body.cub"},
            {BodyPart::Tail, "duckbill-tail.cub"},
        }},
        {82, {{
            {BodyPart::Head, "crocodile-head.cub"},
            {BodyPart::LeftFoot, "crocodile-foot.cub"},
            {BodyPart::Body, "crocodile-body.cub"},
        }},
        {83, {{
            {BodyPart::Head, "anubis-head.cub"},
            {BodyPart::LeftHand, "anubis-hand.cub"},
            {BodyPart::Body, "anubis-body.cub"},
            {BodyPart::LeftFoot, "anubis-foot.cub"},
        }},
        {84, {{
            {BodyPart::Head, "horus-head.cub"},
            {BodyPart::LeftHand, "horus-hand.cub"},
            {BodyPart::Body, "horus-body.cub"},
            {BodyPart::LeftFoot, "horus-foot.cub"},
        }},
        {85, {{
            {BodyPart::Head, "jester-head.cub"},
            {BodyPart::LeftHand, "jester-hand.cub"},
            {BodyPart::Body, "jester-body.cub"},
            {BodyPart::LeftFoot, "jester-foot.cub"},
        }},
        {86, {{
            {BodyPart::Head, "spectrino-head.cub"},
            {BodyPart::LeftHand, "spectrino-hand.cub"},
            {BodyPart::Body, "spectrino-body.cub"},
            {BodyPart::LeftFoot, "spectrino-foot.cub"},
        }},
        {87, {{
            {BodyPart::Head, "djinn-head.cub"},
            {BodyPart::LeftHand, "djinn-hand.cub"},
            {BodyPart::Body, "djinn-body.cub"},
            {BodyPart::LeftFoot, "djinn-foot.cub"},
        }},
        {88, {{
            {BodyPart::Head, "minotaur-head.cub"},
            {BodyPart::LeftHand, "minotaur-hand.cub"},
            {BodyPart::Body, "minotaur-body.cub"},
            {BodyPart::LeftFoot, "minotaur-foot.cub"},
        }},
        {89, {{
            {BodyPart::Head, "imp-head.cub"},
            {BodyPart::LeftHand, "imp-hand.cub"},
            {BodyPart::Body, "imp-body.cub"},
            {BodyPart::LeftFoot, "imp-foot.cub"},
        }},
        {91, {{
            {BodyPart::Head, "biter-head.cub"},
            {BodyPart::LeftHand, "biter-hand.cub"},
            {BodyPart::Body, "biter-body.cub"},
            {BodyPart::LeftFoot, "biter-foot.cub"},
        }},
        {92, {{
            {BodyPart::Head, "koala-head.cub"},
            {BodyPart::LeftHand, "koala-hand.cub"},
            {BodyPart::Body, "koala-body.cub"},
            {BodyPart::LeftFoot, "koala-foot.cub"},
        }},
        {93, {{
            {BodyPart::Head, "squirrel-head.cub"},
            {BodyPart::LeftHand, "squirrel-hand.cub"},
            {BodyPart::Body, "squirrel-body.cub"},
            {BodyPart::LeftFoot, "squirrel-foot.cub"},
        }},
        {94, {{
            {BodyPart::Head, "raccoon-head.cub"},
            {BodyPart::LeftHand, "raccoon-hand.cub"},
            {BodyPart::Body, "raccoon-body.cub"},
            {BodyPart::LeftFoot, "raccoon-foot.cub"},
        }},
        {96, {{
            {BodyPart::Head, "penguin-head.cub"},
            {BodyPart::LeftHand, "penguin-hand.cub"},
            {BodyPart::Body, "penguin-body.cub"},
            {BodyPart::LeftFoot, "penguin-foot.cub"},
        }},
        {97, {{
            {BodyPart::Head, "werewolf-head.cub"},
            {BodyPart::LeftHand, "werewolf-hand.cub"},
            {BodyPart::Body, "werewolf-body.cub"},
            {BodyPart::LeftFoot, "werewolf-foot.cub"},
        }},
        {98, {{
            {BodyPart::Head, "camel-head.cub"},
            {BodyPart::LeftHand, "vampire-hand.cub"},
            {BodyPart::Body, "camel-body.cub"},
            {BodyPart::LeftFoot, "camel-foot.cub"},
            {BodyPart::Tail, "pony-tail.cub"},
        }},
        {101, {{
            {BodyPart::Head, "cow-head.cub"},
            {BodyPart::LeftFoot, "cow-foot.cub"},
            {BodyPart::Body, "cow-body.cub"},
        }},
        {106, {{
            {BodyPart::Head, "hell-demon-head.cub"},
            {BodyPart::LeftHand, "hell-demon-hand.cub"},
            {BodyPart::Body, "hell-demon-body.cub"},
            {BodyPart::LeftFoot, "hell-demon-foot.cub"},
        }},
        {107, {{
            {BodyPart::Head, "golem-head.cub"},
            {BodyPart::LeftHand, "golem-hand.cub"},
            {BodyPart::Body, "golem-body.cub"},
            {BodyPart::LeftFoot, "golem-foot.cub"},
        }},
        {108, {{
            {BodyPart::Head, "golem-ember-head.cub"},
            {BodyPart::LeftHand, "golem-ember-hand.cub"},
            {BodyPart::Body, "golem-ember-body.cub"},
            {BodyPart::LeftFoot, "golem-ember-foot.cub"},
        }},
        {109, {{
            {BodyPart::Head, "golem-snow-head.cub"},
            {BodyPart::LeftHand, "golem-snow-hand.cub"},
            {BodyPart::Body, "golem-snow-body.cub"},
            {BodyPart::LeftFoot, "golem-snow-foot.cub"},
        }},
        {110, {{
            {BodyPart::Head, "yeti-head.cub"},
            {BodyPart::LeftHand, "yeti-hand.cub"},
            {BodyPart::Body, "yeti-body.cub"},
            {BodyPart::LeftFoot, "yeti-foot.cub"},
        }},
        {111, {{
            {BodyPart::Head, "cyclops-head.cub"},
            {BodyPart::LeftHand, "cyclops-hand.cub"},
            {BodyPart::Body, "cyclops-body.cub"},
            {BodyPart::LeftFoot, "cyclops-foot.cub"},
        }},
        {112, {{
            {BodyPart::Head, "mammoth-head.cub"},
            {BodyPart::LeftFoot, "mammoth-foot.cub"},
            {BodyPart::Body, "mammoth-body.cub"},
        }},
        {137, {{
            {BodyPart::Head, "beaver-head.cub"},
            {BodyPart::LeftHand, "beaver-hand.cub"},
            {BodyPart::Body, "beaver-body.cub"},
            {BodyPart::LeftFoot, "beaver-foot.cub"},
        }},
        {138, {{
            {BodyPart::Head, "moose-head.cub"},
            {BodyPart::LeftFoot, "moose-foot.cub"},
            {BodyPart::Body, "moose-body.cub"},
        }},
        {139, {{
            {BodyPart::Head, "zebra-head.cub"},
            {BodyPart::LeftFoot, "zebra-foot.cub"},
            {BodyPart::Body, "zebra-body.cub"},
            {BodyPart::Tail, "zebra-tail.cub"},
        }},
        {140, {{
            {BodyPart::Head, "elephant-head.cub"},
            {BodyPart::LeftFoot, "elephant-foot.cub"},
            {BodyPart::Body, "elephant-body.cub"},
        }},
        {141, {{
            {BodyPart::Head, "iceling-head.cub"},
            {BodyPart::LeftHand, "iceling-hand.cub"},
            {BodyPart::Body, "iceling-body.cub"},
            {BodyPart::LeftFoot, "iceling-foot.cub"},
        }},
        {142, {{
            {BodyPart::Head, "rhino-head.cub"},
            {BodyPart::LeftFoot, "rhino-foot.cub"},
            {BodyPart::Body, "rhino-body.cub"},
        }},
        {144, {{
            {BodyPart::Head, "lion-head-male.cub"},
            {BodyPart::LeftFoot, "lion-foot.cub"},
            {BodyPart::Body, "lion-body.cub"},
            {BodyPart::Tail, "lion-tail.cub"},
        }},
        {145, {{
            {BodyPart::Head, "lion-head-female.cub"},
        }},
        {146, {{
            {BodyPart::LeftHand, "skeleton-knight-hand.cub"},
            {BodyPart::Body, "skeleton-knight-body.cub"},
            {BodyPart::LeftFoot, "skeleton-foot.cub"},
        }},
        {147, {{
            {BodyPart::Head, "skull-horse-head.cub"},
            {BodyPart::LeftFoot, "skull-horse-foot.cub"},
            {BodyPart::Body, "skull-horse-body.cub"},
            {BodyPart::Tail, "skull-horse-tail.cub"},
        }},
        {149, {{
            {BodyPart::Head, "hyena-head.cub"},
            {BodyPart::LeftHand, "hyena-hand.cub"},
            {BodyPart::Body, "hyena-body.cub"},
            {BodyPart::LeftFoot, "hyena-foot.cub"},
            {BodyPart::Tail, "hyena-tail.cub"},
        }},
        {150, {{
            {BodyPart::Head, "giraffe-head.cub"},
            {BodyPart::LeftFoot, "giraffe-foot.cub"},
            {BodyPart::Body, "giraffe-body.cub"},
        }},
        {151, {{
            {BodyPart::Head, "warthog-head.cub"},
            {BodyPart::LeftFoot, "warthog-foot.cub"},
            {BodyPart::Body, "warthog-body.cub"},
        }},
        {152, {{
            {BodyPart::Head, "antelope-head.cub"},
            {BodyPart::LeftFoot, "antelope-foot.cub"},
            {BodyPart::Body, "antelope-body.cub"},
        }},
        {153, {{
            {BodyPart::Head, "makake-head.cub"},
            {BodyPart::LeftHand, "makake-hand.cub"},
            {BodyPart::Body, "makake-body.cub"},
            {BodyPart::LeftFoot, "makake-foot.cub"},
        }},
        {154, {{
            {BodyPart::Head, "skeleton-dog-head.cub"},
            {BodyPart::LeftHand, "skeleton-dog-hand.cub"},
            {BodyPart::Body, "skeleton-dog-body.cub"},
            {BodyPart::LeftFoot, "skeleton-dog-foot.cub"},
        }},
        {155, {{
            {BodyPart::Head, "lava-turtle-head.cub"},
            {BodyPart::LeftFoot, "lava-turtle-foot.cub"},
            {BodyPart::Body, "lava-turtle-body.cub"},
        }},
        {156, {{
            {BodyPart::Head, "mantis-head.cub"},
            {BodyPart::LeftHand, "mantis-hand.cub"},
            {BodyPart::Body, "mantis-body.cub"},
            {BodyPart::LeftFoot, "mantis-foot.cub"},
        }},
        {157, {{
            {BodyPart::Head, "plant-creature-head.cub"},
            {BodyPart::LeftHand, "plant-creature-hand.cub"},
            {BodyPart::Body, "plant-creature-body.cub"},
            {BodyPart::LeftFoot, "plant-creature-foot.cub"},
        }},
        {163, {{
            {BodyPart::Head, "seeker-head.cub"},
            {BodyPart::LeftHand, "seeker-hand.cub"},
            {BodyPart::Body, "seeker-body.cub"},
            {BodyPart::LeftFoot, "seeker-foot.cub"},
        }},
        {164, {{
            {BodyPart::Head, "elephant-baby-head.cub"},
            {BodyPart::LeftFoot, "elephant-baby-foot.cub"},
            {BodyPart::Body, "elephant-baby-body.cub"},
        }},
        {165, {{
            {BodyPart::Head, "mammoth-baby-head.cub"},
            {BodyPart::LeftFoot, "mammoth-baby-foot.cub"},
            {BodyPart::Body, "mammoth-baby-body.cub"},
        }},
        {166, {{
            {BodyPart::LeftHand, "pirate-hand.cub"},
            {BodyPart::LeftFoot, "pirate-foot.cub"},
        }},
        {168, {{
            {BodyPart::LeftHand, "pirate-boss-hand.cub"},
            {BodyPart::Body, "pirate-boss-body.cub"},
            {BodyPart::LeftFoot, "pirate-boss-foot.cub"},
        }},
        {171, {{
            {BodyPart::Head, "silver-lion-head.cub"},
            {BodyPart::LeftFoot, "silver-lion-foot.cub"},
            {BodyPart::Body, "silver-lion-body.cub"},
            {BodyPart::Tail, "silver-lion-tail.cub"},
        }},
        {172, {{
            {BodyPart::Head, "blue-turtle-head.cub"},
            {BodyPart::LeftFoot, "blue-turtle-foot.cub"},
            {BodyPart::Body, "blue-turtle-body.cub"},
        }},
        {173, {{
            {BodyPart::Head, "snow-gnobold-head.cub"},
            {BodyPart::LeftHand, "snow-gnobold-hand.cub"},
            {BodyPart::Body, "snow-gnobold-Body.cub"},
            {BodyPart::LeftFoot, "snow-gnobold-foot.cub"},
        }},
        {174, {{
            {BodyPart::Head, "savage-dog-head.cub"},
            {BodyPart::LeftHand, "savage-dog-hand.cub"},
            {BodyPart::Body, "savage-dog-body.cub"},
            {BodyPart::LeftFoot, "savage-dog-foot.cub"},
            {BodyPart::Tail, "savage-dog-tail.cub"},
        }},
        {175, {{
            {BodyPart::Head, "snow-lion-head-male.cub"},
            {BodyPart::LeftFoot, "snow-lion-foot.cub"},
            {BodyPart::Body, "snow-lion-body.cub"},
            {BodyPart::Tail, "snow-lion-tail.cub"},
        }},
        {176, {{
            {BodyPart::Head, "snow-lion-head-female.cub"},
        }},
        {177, {{
            {BodyPart::Head, "snow-leopard-head.cub"},
            {BodyPart::LeftHand, "snow-leopard-hand.cub"},
            {BodyPart::Body, "snow-leopard-body.cub"},
            {BodyPart::LeftFoot, "snow-leopard-foot.cub"},
            {BodyPart::Tail, "snow-leopard-tail.cub"},
        }},
        {178, {{
            {BodyPart::Head, "alpha-dog-head.cub"},
            {BodyPart::LeftHand, "alpha-dog-hand.cub"},
            {BodyPart::Body, "alpha-dog-body.cub"},
            {BodyPart::LeftFoot, "alpha-dog-foot.cub"},
            {BodyPart::Tail, "alpha-dog-tail.cub"},
        }},
        {180, {{
            {BodyPart::Head, "demon-marauder-head2.cub"},
            {BodyPart::LeftHand, "demon-marauder-hand.cub"},
            {BodyPart::Body, "demon-marauder-body.cub"},
            {BodyPart::LeftFoot, "demon-marauder-foot.cub"},
        }},
        {181, {{
            {BodyPart::LeftHand, "dark-cultist-hand.cub"},
            {BodyPart::Body, "dark-cultist-body.cub"},
            {BodyPart::LeftFoot, "dark-cultist-foot.cub"},
        }},
        {184, {{
            {BodyPart::Head, "necromancer-head.cub"},
            {BodyPart::LeftHand, "hand2.cub"},
            {BodyPart::Body, "necromancer-body.cub"},
            {BodyPart::LeftFoot, "foot.cub"},
        }},
        {187, {{
            {BodyPart::Head, "mana-deer-head.cub"},
            {BodyPart::LeftHand, "mana-deer-hand.cub"},
            {BodyPart::Body, "mana-deer-body.cub"},
            {BodyPart::LeftFoot, "mana-deer-foot.cub"},
        }},
        {195, {{
            {BodyPart::Head, "dark-jester-head.cub"},
            {BodyPart::LeftHand, "dark-jester-hand.cub"},
            {BodyPart::Body, "dark-jester-body.cub"},
            {BodyPart::LeftFoot, "dark-jester-foot.cub"},
        }},
        {197, {{
            {BodyPart::Head, "angel-head.cub"},
            {BodyPart::LeftHand, "hand2.cub"},
            {BodyPart::Body, "angel-body.cub"},
            {BodyPart::LeftFoot, "monstrosity-foot.cub"},
            {BodyPart::LeftWing, "angel-wings.cub"},
        }},
    };
    
    auto it = SPRITES.find(creatureId);
    return it != SPRITES.end() ? &it->second : nullptr;
}

} // namespace cw::creaturegen
