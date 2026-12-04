# cwo-cgen viewer parity report (re-measured)

Oracle: `cubeworld-avx2.dll` sha256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17`  
WASM: `C:\Users\User\Desktop\EXPERIMENTS\CWO\cwo-cgen\web\wasm\omega-025.wasm` sha256 `50738b940dbeb4c5d5afcc05ee1af403ff05c798e8b336b022ae0b02e2275c97`  
Seeds per (species, slot): 12  `62B3F1E4/111C2121, 00000000/00000000, 12345678/9ABCDEF0, 00000001/00000001, CAFEBABE/DEADBEEF, 20261129/000007EB, 62B3F109/111C3121, 40000000/00000000, 0BADF00D/C0FFEE00, FFFFFFFF/00000001, 13579BDF/2468ACE0, 00000007/00000007`

Headline (procedural comparisons only; static .cub has nothing to compare):
- WASM-lifted species: 39; (species,slot,seed) tests: 1956; exact: 1956
- hand-ported cgen.js species: 0; tests: 0; exact: 0
- species with every test exact: 39 / 39
- static .cub species: 163; approximated (no real painter): 1
- classes: {'a-wasm': 39, 'd-approx': 1, 'c-cub': 163}

| # | species | class | seeds | exact/tests | mismatch summary |
|---|---|---|---|---|---|
| 0 | ELF | WASM | 12 | 72/72 | all slots byte-identical |
| 1 | ELF (f) | WASM | 12 | 72/72 | all slots byte-identical |
| 2 | HUMAN | WASM | 12 | 72/72 | all slots byte-identical |
| 3 | HUMAN (f) | WASM | 12 | 72/72 | all slots byte-identical |
| 4 | DWARF | WASM | 12 | 72/72 | all slots byte-identical |
| 5 | DWARF (f) | WASM | 12 | 72/72 | all slots byte-identical |
| 6 | GOBLIN | WASM | 12 | 72/72 | all slots byte-identical |
| 7 | GOBLIN (f) | WASM | 12 | 72/72 | all slots byte-identical |
| 8 | LIZARDMAN | WASM | 12 | 72/72 | all slots byte-identical |
| 9 | LIZARDMAN (f) | WASM | 12 | 72/72 | all slots byte-identical |
| 10 | UNDEAD | WASM | 12 | 72/72 | all slots byte-identical |
| 11 | UNDEAD (f) | WASM | 12 | 72/72 | all slots byte-identical |
| 12 | FROGMAN | WASM | 12 | 72/72 | all slots byte-identical |
| 13 | FROGMAN (f) | WASM | 12 | 72/72 | all slots byte-identical |
| 14 | ORC | WASM | 12 | 72/72 | all slots byte-identical |
| 15 | ORC (f) | WASM | 12 | 72/72 | all slots byte-identical |
| 16 | ZOMBIE | WASM | 12 | 72/72 | all slots byte-identical |
| 17 | GREEN SLIME | WASM | 12 | 12/12 | all slots byte-identical |
| 18 | BLUE SLIME | WASM | 12 | 12/12 | all slots byte-identical |
| 19 | PINK SLIME | WASM | 12 | 12/12 | all slots byte-identical |
| 20 | YELLOW SLIME | WASM | 12 | 12/12 | all slots byte-identical |
| 21 | HEDGEHOG | WASM | 12 | 60/60 | all slots byte-identical |
| 22 | HORNET | WASM | 12 | 72/72 | all slots byte-identical |
| 23 | CRAB | WASM | 12 | 72/72 | all slots byte-identical |
| 24 | BAT | WASM | 12 | 72/72 | all slots byte-identical |
| 25 | TROLL | WASM | 12 | 96/96 | all slots byte-identical |
| 26 | OGRE | WASM | 12 | 72/72 | all slots byte-identical |
| 27 | BUSH | WASM | 12 | 12/12 | all slots byte-identical |
| 28 | SNOW BUSH | WASM | 12 | 12/12 | all slots byte-identical |
| 29 | IRON DEPOSIT | WASM | 12 | 12/12 | all slots byte-identical |
| 30 | SILVER DEPOSIT | WASM | 12 | 12/12 | all slots byte-identical |
| 31 | GOLD DEPOSIT | WASM | 12 | 12/12 | all slots byte-identical |
| 32 | EMERALD DEPOSIT | WASM | 12 | 12/12 | all slots byte-identical |
| 33 | SAPPHIRE DEPOSIT | WASM | 12 | 12/12 | all slots byte-identical |
| 34 | RUBY DEPOSIT | WASM | 12 | 12/12 | all slots byte-identical |
| 35 | DIAMOND DEPOSIT | WASM | 12 | 12/12 | all slots byte-identical |
| 36 | WATER BUBBLE | d-approx | 0 | - | no real painter |
| 37 | MOLE | .cub | 0 | - | bundle == game .cub files |
| 38 | SKELETON | .cub | 0 | - | bundle == game .cub files |
| 39 | OLD MAN | .cub | 0 | - | bundle == game .cub files |
| 40 | COLLIE | .cub | 0 | - | bundle == game .cub files |
| 41 | SHEPHERD DOG | .cub | 0 | - | bundle == game .cub files |
| 42 | SKULL BULL | .cub | 0 | - | bundle == game .cub files |
| 43 | ALPACA | .cub | 0 | - | bundle == game .cub files |
| 44 | BROWN ALPACA | .cub | 0 | - | bundle == game .cub files |
| 45 | EGG | .cub | 0 | - | bundle == game .cub files |
| 46 | TURTLE | .cub | 0 | - | bundle == game .cub files |
| 47 | TERRIER | .cub | 0 | - | bundle == game .cub files |
| 48 | SCOTTISH TERRIER | .cub | 0 | - | bundle == game .cub files |
| 49 | WOLF | .cub | 0 | - | bundle == game .cub files |
| 50 | PANTHER | .cub | 0 | - | bundle == game .cub files |
| 51 | CAT | .cub | 0 | - | bundle == game .cub files |
| 52 | BROWN CAT | .cub | 0 | - | bundle == game .cub files |
| 53 | WHITE CAT | .cub | 0 | - | bundle == game .cub files |
| 54 | PIG | .cub | 0 | - | bundle == game .cub files |
| 55 | SHEEP | .cub | 0 | - | bundle == game .cub files |
| 56 | BUNNY | .cub | 0 | - | bundle == game .cub files |
| 57 | PORCUPINE | .cub | 0 | - | bundle == game .cub files |
| 58 | FRIGHTENER | .cub | 0 | - | bundle == game .cub files |
| 59 | SAND HORROR | .cub | 0 | - | bundle == game .cub files |
| 60 | WIZARD | .cub | 0 | - | bundle == game .cub files |
| 61 | ROCKLING | .cub | 0 | - | bundle == game .cub files |
| 62 | GNOLL | .cub | 0 | - | bundle == game .cub files |
| 63 | POLAR GNOLL | .cub | 0 | - | bundle == game .cub files |
| 64 | MONKEY | .cub | 0 | - | bundle == game .cub files |
| 65 | GNOBOLD | .cub | 0 | - | bundle == game .cub files |
| 66 | INSECTOID | .cub | 0 | - | bundle == game .cub files |
| 67 | INSECT GUARD | .cub | 0 | - | bundle == game .cub files |
| 68 | CROW | .cub | 0 | - | bundle == game .cub files |
| 69 | CHICKEN | .cub | 0 | - | bundle == game .cub files |
| 70 | SEAGULL | .cub | 0 | - | bundle == game .cub files |
| 71 | PARROT | .cub | 0 | - | bundle == game .cub files |
| 72 | FLY | .cub | 0 | - | bundle == game .cub files |
| 73 | MIDGE | .cub | 0 | - | bundle == game .cub files |
| 74 | MOSQUITO | .cub | 0 | - | bundle == game .cub files |
| 75 | PLAIN RUNNER | .cub | 0 | - | bundle == game .cub files |
| 76 | LEAF RUNNER | .cub | 0 | - | bundle == game .cub files |
| 77 | SNOW RUNNER | .cub | 0 | - | bundle == game .cub files |
| 78 | DESERT RUNNER | .cub | 0 | - | bundle == game .cub files |
| 79 | PEACOCK | .cub | 0 | - | bundle == game .cub files |
| 80 | FROG | .cub | 0 | - | bundle == game .cub files |
| 81 | DUCKBILL | .cub | 0 | - | bundle == game .cub files |
| 82 | CROCODILE | .cub | 0 | - | bundle == game .cub files |
| 83 | ANUBIS | .cub | 0 | - | bundle == game .cub files |
| 84 | HORUS | .cub | 0 | - | bundle == game .cub files |
| 85 | JESTER | .cub | 0 | - | bundle == game .cub files |
| 86 | SPECTRINO | .cub | 0 | - | bundle == game .cub files |
| 87 | DJINN | .cub | 0 | - | bundle == game .cub files |
| 88 | MINOTAUR | .cub | 0 | - | bundle == game .cub files |
| 89 | IMP | .cub | 0 | - | bundle == game .cub files |
| 90 | SQUID | .cub | 0 | - | bundle == game .cub files |
| 91 | BITER | .cub | 0 | - | bundle == game .cub files |
| 92 | KOALA | .cub | 0 | - | bundle == game .cub files |
| 93 | SQUIRREL | .cub | 0 | - | bundle == game .cub files |
| 94 | RACCOON | .cub | 0 | - | bundle == game .cub files |
| 95 | OWL | .cub | 0 | - | bundle == game .cub files |
| 96 | PENGUIN | .cub | 0 | - | bundle == game .cub files |
| 97 | WEREWOLF | .cub | 0 | - | bundle == game .cub files |
| 98 | VAMPIRE | .cub | 0 | - | bundle == game .cub files |
| 99 | PONY | .cub | 0 | - | bundle == game .cub files |
| 100 | CAMEL | .cub | 0 | - | bundle == game .cub files |
| 101 | COW | .cub | 0 | - | bundle == game .cub files |
| 102 | BARK BEETLE | .cub | 0 | - | bundle == game .cub files |
| 103 | FIRE BEETLE | .cub | 0 | - | bundle == game .cub files |
| 104 | SNOUT BEETLE | .cub | 0 | - | bundle == game .cub files |
| 105 | LEMON BEETLE | .cub | 0 | - | bundle == game .cub files |
| 106 | HELL DEMON | .cub | 0 | - | bundle == game .cub files |
| 107 | GOLEM | .cub | 0 | - | bundle == game .cub files |
| 108 | EMBER GOLEM | .cub | 0 | - | bundle == game .cub files |
| 109 | SNOW GOLEM | .cub | 0 | - | bundle == game .cub files |
| 110 | YETI | .cub | 0 | - | bundle == game .cub files |
| 111 | CYCLOPS | .cub | 0 | - | bundle == game .cub files |
| 112 | MAMMOTH | .cub | 0 | - | bundle == game .cub files |
| 113 | LICH | .cub | 0 | - | bundle == game .cub files |
| 114 | SNOW BERRY BUSH | .cub | 0 | - | bundle == game .cub files |
| 115 | COTTON PLANT | .cub | 0 | - | bundle == game .cub files |
| 116 | SCRUB | .cub | 0 | - | bundle == game .cub files |
| 117 | COBWEB SCRUB | .cub | 0 | - | bundle == game .cub files |
| 118 | FIRE SCRUB | .cub | 0 | - | bundle == game .cub files |
| 119 | GINSENG | .cub | 0 | - | bundle == game .cub files |
| 120 | CACTUS | .cub | 0 | - | bundle == game .cub files |
| 121 | THORN TREE | .cub | 0 | - | bundle == game .cub files |
| 122 | SCARE CROW | .cub | 0 | - | bundle == game .cub files |
| 123 | AIM | .cub | 0 | - | bundle == game .cub files |
| 124 | DUMMY | .cub | 0 | - | bundle == game .cub files |
| 125 | VASE | .cub | 0 | - | bundle == game .cub files |
| 126 | BOMB | .cub | 0 | - | bundle == game .cub files |
| 127 | BLUE FISH | .cub | 0 | - | bundle == game .cub files |
| 128 | YELLOW FISH | .cub | 0 | - | bundle == game .cub files |
| 129 | SEAHORSE | .cub | 0 | - | bundle == game .cub files |
| 130 | MERMAID | WASM | 12 | 12/12 | all slots byte-identical |
| 131 | MERMAN | WASM | 12 | 12/12 | all slots byte-identical |
| 132 | SHARK | .cub | 0 | - | bundle == game .cub files |
| 133 | LANTERN FISH | .cub | 0 | - | bundle == game .cub files |
| 134 | MAW FISH | .cub | 0 | - | bundle == game .cub files |
| 135 | PIRANHA | .cub | 0 | - | bundle == game .cub files |
| 136 | BLOW FISH | .cub | 0 | - | bundle == game .cub files |
| 137 | BEAVER | .cub | 0 | - | bundle == game .cub files |
| 138 | MOOSE | .cub | 0 | - | bundle == game .cub files |
| 139 | ZEBRA | .cub | 0 | - | bundle == game .cub files |
| 140 | ELEPHANT | .cub | 0 | - | bundle == game .cub files |
| 141 | ICELING | .cub | 0 | - | bundle == game .cub files |
| 142 | RHINO | .cub | 0 | - | bundle == game .cub files |
| 143 | OSTRICH | .cub | 0 | - | bundle == game .cub files |
| 144 | LION | .cub | 0 | - | bundle == game .cub files |
| 145 | LIONESS | .cub | 0 | - | bundle == game .cub files |
| 146 | SKELETON KNIGHT | .cub | 0 | - | bundle == game .cub files |
| 147 | SKELETON HORSE | .cub | 0 | - | bundle == game .cub files |
| 148 | SORCERER | .cub | 0 | - | bundle == game .cub files |
| 149 | HYENA | .cub | 0 | - | bundle == game .cub files |
| 150 | GIRAFFE | .cub | 0 | - | bundle == game .cub files |
| 151 | WARTHOG | .cub | 0 | - | bundle == game .cub files |
| 152 | ANTELOPE | .cub | 0 | - | bundle == game .cub files |
| 153 | MAKAKE | .cub | 0 | - | bundle == game .cub files |
| 154 | SKELETON DOG | .cub | 0 | - | bundle == game .cub files |
| 155 | LAVA TURTLE | .cub | 0 | - | bundle == game .cub files |
| 156 | MANTIS | .cub | 0 | - | bundle == game .cub files |
| 157 | PLANT CREATURE | .cub | 0 | - | bundle == game .cub files |
| 158 | RADISH CREATURE | .cub | 0 | - | bundle == game .cub files |
| 159 | RADISH CREATURE SPROUT | .cub | 0 | - | bundle == game .cub files |
| 160 | PLANT CREATURE SPROUT | .cub | 0 | - | bundle == game .cub files |
| 161 | ONIONLING | .cub | 0 | - | bundle == game .cub files |
| 162 | DESERT ONIONLING | .cub | 0 | - | bundle == game .cub files |
| 163 | SEEKER | .cub | 0 | - | bundle == game .cub files |
| 164 | BABY ELEPHANT | .cub | 0 | - | bundle == game .cub files |
| 165 | BABY MAMMOTH | .cub | 0 | - | bundle == game .cub files |
| 166 | PIRATE | .cub | 0 | - | bundle == game .cub files |
| 167 | PIRATE (f) | .cub | 0 | - | bundle == game .cub files |
| 168 | PIRATE CAPTAIN | .cub | 0 | - | bundle == game .cub files |
| 169 | FLAMINGO | .cub | 0 | - | bundle == game .cub files |
| 170 | TOUCAN | .cub | 0 | - | bundle == game .cub files |
| 171 | SILVER LION | .cub | 0 | - | bundle == game .cub files |
| 172 | BLUE TURTLE | .cub | 0 | - | bundle == game .cub files |
| 173 | SNOW GNOBOLD | .cub | 0 | - | bundle == game .cub files |
| 174 | SAVAGE DOG | .cub | 0 | - | bundle == game .cub files |
| 175 | SNOW LION | .cub | 0 | - | bundle == game .cub files |
| 176 | SNOW LIONESS | .cub | 0 | - | bundle == game .cub files |
| 177 | SNOW LEOPARD | .cub | 0 | - | bundle == game .cub files |
| 178 | ALPHA DOG | .cub | 0 | - | bundle == game .cub files |
| 179 | FLYING EYE | .cub | 0 | - | bundle == game .cub files |
| 180 | DEMON MARAUDER | .cub | 0 | - | bundle == game .cub files |
| 181 | DARK CULTIST | .cub | 0 | - | bundle == game .cub files |
| 182 | DARK CULTIST (f) | .cub | 0 | - | bundle == game .cub files |
| 183 | CRAWLER | .cub | 0 | - | bundle == game .cub files |
| 184 | NECROMANCER | .cub | 0 | - | bundle == game .cub files |
| 185 | TREANT | .cub | 0 | - | bundle == game .cub files |
| 186 | WRAITH | .cub | 0 | - | bundle == game .cub files |
| 187 | MANA DEER | .cub | 0 | - | bundle == game .cub files |
| 188 | CHILING | .cub | 0 | - | bundle == game .cub files |
| 189 | CHILING SPROUT | .cub | 0 | - | bundle == game .cub files |
| 190 | HABANERO | .cub | 0 | - | bundle == game .cub files |
| 191 | BLOOMLING | .cub | 0 | - | bundle == game .cub files |
| 192 | CATERPILLAR | .cub | 0 | - | bundle == game .cub files |
| 193 | EARTH CATERPILLAR | .cub | 0 | - | bundle == game .cub files |
| 194 | SNAIL | .cub | 0 | - | bundle == game .cub files |
| 195 | DARK JESTER | .cub | 0 | - | bundle == game .cub files |
| 196 | MEAN MUSHROOM | .cub | 0 | - | bundle == game .cub files |
| 197 | MONSTROSITY | .cub | 0 | - | bundle == game .cub files |
| 198 | DEMON PORTAL | .cub | 0 | - | bundle == game .cub files |
| 199 | ANGEL | .cub | 0 | - | bundle == game .cub files |
| 200 | FOREST SPIRIT | .cub | 0 | - | bundle == game .cub files |
| 201 | DEMONIC IDOL | .cub | 0 | - | bundle == game .cub files |
| 202 | DARK TROLL | WASM | 12 | 108/108 | all slots byte-identical |
