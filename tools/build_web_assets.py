#!/usr/bin/env python3
"""
Build complete 203-species web viewer data for cwo-cgen GitHub Pages.

Outputs:
  web/sprites/creature-sprites.json   — Metadata + sprite mapping for ALL 203 models (IDs 0..202)
  web/sprites/creature-bundles.json   — Compact palette-indexed voxel data for all .cub-backed models

Compact part format:
  { "d": [sizeX, sizeY, sizeZ], "p": [0xRRGGBB, ...], "v": [x, y, z, palIdx, ...] }
"""

import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPRITES_DIR = Path(
    r"C:\Users\User\Desktop\EXPERIMENTS\CWO\game-lib\releases"
    r"\c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2\sprites"
)

# Explicit verified .cub overrides (replaces any broken/bleed-through entries)
OVERRIDE_CUB_MAP = {
    38:  {"head": "skeleton-head.cub", "eyes": "skeleton-eyes.cub", "body": "skeleton-body.cub", "hand": "skeleton-hand.cub", "foot": "skeleton-foot.cub"},
    60:  {"head": "wizard-head.cub", "body": "wizard-body.cub", "hand": "hand2.cub", "foot": "foot.cub"},
    89:  {"head": "imp-head.cub", "eyes": "imp-eyes.cub", "body": "imp-body.cub", "hand": "imp-hand.cub", "foot": "imp-foot.cub"},
    95:  {"head": "owl-head.cub", "wing": "owl-hand.cub", "foot": "owl-foot.cub"},
    98:  {"head": "vampire-head.cub", "eyes": "vampire-eyes.cub", "body": "body2.cub", "hand": "vampire-hand.cub", "foot": "foot.cub", "wing": "bat-hand.cub"},
    133: {"head": "lantern-fish.cub", "eyes": "lantern-fish-eyes.cub"},
    145: {"head": "lion-head-female.cub", "body": "lion-body.cub", "foot": "lion-foot.cub", "tail": "lion-tail.cub"},
    146: {"head": "skeleton-knight-head1.cub", "eyes": "skeleton-eyes.cub", "body": "skeleton-knight-body.cub", "hand": "skeleton-hand.cub", "foot": "skeleton-foot.cub"},
    147: {"head": "skull-horse-head.cub", "eyes": "skull-horse-eyes.cub", "body": "skull-horse-body.cub", "foot": "skull-horse-foot.cub", "tail": "skull-horse-tail.cub"},
    158: {"body": "radish-creature-head.cub", "hand": "radish-creature-hand.cub", "foot": "radish-creature-foot.cub"},
    159: {"body": "radish-creature-sprout-head.cub", "hand": "radish-creature-sprout-hand.cub", "foot": "radish-creature-sprout-foot.cub"},
    160: {"body": "plant-creature-sprout-head.cub", "hand": "plant-creature-sprout-hand.cub", "foot": "plant-creature-sprout-foot.cub"},
    161: {"body": "onionling-head.cub", "foot": "onionling-foot.cub"},
    163: {"head": "seeker-head.cub", "eyes": "seeker-eyes.cub", "body": "seeker-body.cub", "hand": "seeker-hand.cub", "foot": "seeker-foot.cub"},
    166: {"head": "pirate-head1.cub", "body": "pirate-body1.cub", "hand": "pirate-hand.cub", "foot": "pirate-foot.cub"},
    168: {"head": "pirate-boss-head.cub", "body": "pirate-boss-body.cub", "hand": "pirate-boss-hand.cub", "foot": "pirate-boss-foot.cub"},
    176: {"head": "snow-lion-head-female.cub", "body": "snow-lion-body.cub", "foot": "snow-lion-foot.cub", "tail": "snow-lion-tail.cub"},
    179: {"body": "flying-eye-head.cub", "wing": "flying-eye-hand.cub"},
    181: {"head": "dark-cultist-head1.cub", "body": "dark-cultist-body.cub", "hand": "dark-cultist-hand.cub", "foot": "dark-cultist-foot.cub"},
    182: {"head": "dark-cultist-female-head1.cub", "body": "dark-cultist-body.cub", "hand": "dark-cultist-hand.cub", "foot": "dark-cultist-foot.cub"},
    188: {"body": "chiling-head.cub", "hand": "chiling-hand.cub"},
    190: {"body": "habanero-head.cub", "hand": "habanero-hand.cub"},
    191: {"body": "bloomling-head.cub"},
    194: {"body": "snail-head.cub", "eyes": "snail-house.cub"},
    197: {"head": "monstrosity-head.cub", "eyes": "monstrosity-head-feature.cub", "body": "monstrosity-body.cub", "hand": "monstrosity-hand.cub", "foot": "monstrosity-foot.cub"},
}

# Explicit verified .cub mappings for models missing from the original 97-entry dump
EXTRA_CUB_MAP = {
    16:  {"body": "zombie-body.cub"},
    27:  {"main": "berry-bush.cub"},
    29:  {"main": "iron-deposit.cub"},
    45:  {"main": "egg1.cub"},
    56:  {"body": "bunny-body.cub", "foot": "bunny-foot.cub"},
    57:  {"body": "porcupine-body.cub", "foot": "porcupine-foot.cub"},
    58:  {"head": "frightener-head.cub", "eyes": "frightener-eyes.cub"},
    59:  {"head": "sand-horror-head.cub", "hand": "sand-horror-hand.cub"},
    61:  {"head": "rockling-head.cub", "hand": "rockling-hand.cub", "foot": "rockling-foot.cub"},
    75:  {"body": "plainrunner-body.cub", "foot": "plainrunner-foot.cub"},
    76:  {"body": "leafrunner-body.cub", "foot": "leafrunner-foot.cub"},
    77:  {"body": "snowrunner-body.cub", "foot": "snowrunner-foot.cub"},
    78:  {"body": "desertrunner-body.cub", "foot": "desertrunner-foot.cub"},
    79:  {"head": "peacock-head.cub", "body": "peacock-body.cub", "foot": "peacock-foot.cub"},
    90:  {"body": "squid-body.cub", "foot": "squid-foot.cub"},
    95:  {"head": "owl-head.cub", "hand": "owl-hand.cub", "foot": "owl-foot.cub"},
    99:  {"head": "pony-head.cub", "body": "pony-body.cub", "foot": "pony-foot.cub", "tail": "pony-tail.cub"},
    100: {"head": "camel-head.cub", "body": "camel-body.cub", "foot": "camel-foot.cub"},
    102: {"head": "barkbeetle-head.cub", "foot": "barkbeetle-foot.cub"},
    103: {"head": "firebeetle-head.cub", "foot": "firebeetle-foot.cub"},
    104: {"head": "snoutbeetle-head.cub", "foot": "snoutbeetle-foot.cub"},
    105: {"head": "lemonbeetle-head.cub", "foot": "lemonbeetle-foot.cub"},
    113: {"head": "lich-head.cub", "body": "lich-body.cub", "hand": "lich-hand.cub"},
    114: {"main": "berry-bush.cub"},
    115: {"main": "cotton-plant.cub"},
    116: {"main": "scrub.cub"},
    117: {"main": "cobwebscrub.cub"},
    118: {"main": "fire-scrub.cub"},
    119: {"main": "ginseng.cub"},
    120: {"main": "cactus1.cub"},
    121: {"main": "thorn-tree.cub"},
    122: {"main": "scarecrow.cub"},
    123: {"main": "aim.cub"},
    124: {"main": "dummy.cub"},
    125: {"main": "vase.cub"},
    126: {"main": "bomb1.cub"},
    127: {"main": "fish1.cub"},
    128: {"main": "fish2.cub"},
    129: {"main": "seahorse.cub"},
    130: {"head": "mermaid-head-f01.cub", "body": "mermaid-body.cub", "hand": "mermaid-hand.cub"},
    131: {"head": "merman-head-m01.cub", "body": "merman-body.cub", "hand": "mermaid-hand.cub"},
    132: {"main": "shark.cub"},
    133: {"body": "lantern-fish.cub", "eyes": "lantern-fish-eyes.cub"},
    134: {"main": "mawfish.cub"},
    135: {"main": "piranha.cub"},
    136: {"main": "blowfish.cub"},
    143: {"head": "ostrich-head.cub", "body": "ostrich-body.cub", "foot": "ostrich-foot.cub"},
    148: {"head": "sorcerer-head.cub", "body": "sorcerer-body.cub", "hand": "sorcerer-hand.cub", "eyes": "sorcerer-eyes.cub"},
    158: {"head": "radish-creature-head.cub", "hand": "radish-creature-hand.cub", "foot": "radish-creature-foot.cub"},
    159: {"head": "radish-creature-sprout-head.cub", "hand": "radish-creature-sprout-hand.cub", "foot": "radish-creature-sprout-foot.cub"},
    160: {"head": "plant-creature-sprout-head.cub", "hand": "plant-creature-sprout-hand.cub", "foot": "plant-creature-sprout-foot.cub"},
    161: {"head": "onionling-head.cub", "foot": "onionling-foot.cub"},
    162: {"body": "desert-onionling.cub", "foot": "desert-onionling-foot.cub"},
    167: {"head": "pirate-female-head1.cub", "body": "pirate-body2.cub", "hand": "hand2.cub", "foot": "foot.cub"},
    169: {"head": "flamingo-head.cub", "body": "flamingo-body.cub", "foot": "flamingo-foot.cub"},
    170: {"head": "toucan-head.cub", "body": "toucan-body.cub", "foot": "toucan-foot.cub"},
    179: {"head": "flying-eye-head.cub", "hand": "flying-eye-hand.cub"},
    183: {"head": "crawler-head.cub", "body": "crawler-body.cub", "foot": "crawler-foot.cub"},
    185: {"body": "treant-body.cub", "hand": "treant-hand.cub", "foot": "treant-foot.cub"},
    186: {"head": "wraith-head.cub", "eyes": "wraith-eyes.cub"},
    188: {"head": "chiling-head.cub", "hand": "chiling-hand.cub"},
    189: {"body": "chiling-sprout.cub", "hand": "chiling-sprout-hand.cub"},
    190: {"head": "habanero-head.cub", "hand": "habanero-hand.cub"},
    191: {"head": "bloomling-head.cub"},
    192: {"head": "caterpillar-head.cub"},
    193: {"head": "earth-caterpillar-head.cub"},
    194: {"head": "snail-head.cub", "body": "snail-house.cub"},
    196: {"body": "mean-mushroom.cub", "hand": "mean-mushroom-hand.cub"},
    198: {"main": "demon-portal.cub"},
    199: {"head": "angel-head.cub", "body": "angel-body.cub", "wing": "angel-wings.cub"},
    200: {"body": "forest-spirit-body.cub", "hand": "forest-spirit-hand.cub", "foot": "forest-spirit-foot.cub"},
    201: {"main": "ambient-cult-idol-01.cub"},
}


def parse_cub_compact(filepath: Path):
    data = filepath.read_bytes()
    if len(data) < 12:
        raise ValueError(f"Truncated .cub: {filepath.name}")
    sx, sz, sy = struct.unpack_from("<III", data, 0)
    expected = 12 + sx * sy * sz * 3
    if len(data) < expected:
        raise ValueError(f"Size mismatch in {filepath.name}: {len(data)} < {expected}")

    palette = []
    pal_map = {}
    voxels = []
    off = 12
    for y in range(sy):
        for z in range(sz):
            for x in range(sx):
                r = data[off]
                g = data[off + 1]
                b = data[off + 2]
                off += 3
                # Sprite.cpp:95-97: with showMarkers=false, pure R/G/B (255,0,0), (0,255,0), (0,0,255) are invisible markers
                if (r or g or b) and (r, g, b) not in ((255, 0, 0), (0, 255, 0), (0, 0, 255)):
                    rgb = (r << 16) | (g << 8) | b
                    idx = pal_map.get(rgb)
                    if idx is None:
                        idx = len(palette)
                        pal_map[rgb] = idx
                        palette.append(rgb)
                    voxels.extend((x, y, z, idx))
    return {"d": [sx, sy, sz], "p": palette, "v": voxels}


def classify_species(cid: int, name: str):
    n = name.upper()
    if cid <= 15:
        return "Playable Races", "humanoid"
    if cid in (17, 18, 19, 20):
        return "Monsters & Slimes", "slime"
    if cid in (27, 28, 114, 115, 116, 117, 118, 119, 120, 121):
        return "Plants & Flora", "plant"
    if cid in (29, 30, 31, 32, 33, 34, 35, 36, 45, 122, 123, 124, 125, 126, 198, 201):
        return "Ores & Objects", "prop"
    if any(k in n for k in ("FISH", "SHARK", "SEAHORSE", "PIRANHA", "SQUID")):
        return "Aquatic", "aquatic"
    if n in ("MERMAID", "MERMAN"):
        return "Aquatic", "humanoid"
    if any(k in n for k in ("CROW", "CHICKEN", "SEAGULL", "PARROT", "OWL", "PENGUIN", "PEACOCK", "OSTRICH", "FLAMINGO", "TOUCAN", "RUNNER")):
        return "Birds & Flying", "bird"
    if any(k in n for k in ("BAT", "FLY", "MIDGE", "MOSQUITO", "HORNET", "FLYING EYE")):
        return "Birds & Flying", "flying"
    if any(k in n for k in ("BEETLE", "CRAB", "MANTIS", "INSECT", "CATERPILLAR", "SNAIL", "CRAWLER")):
        return "Insects & Crawlers", "insect"
    if any(k in n for k in ("TROLL", "OGRE", "GOLEM", "YETI", "CYCLOPS", "MAMMOTH", "ELEPHANT", "TREANT", "MONSTROSITY", "HELL DEMON")):
        return "Humanoids & Bosses", "giant"
    if any(k in n for k in ("SKELETON", "ZOMBIE", "WIZARD", "SORCERER", "LICH", "NECROMANCER", "PIRATE", "CULTIST", "DEMON", "ANGEL", "JESTER", "WEREWOLF", "VAMPIRE", "GNOLL", "GNOBOLD", "ANUBIS", "HORUS", "DJINN", "IMP", "MINOTAUR", "OLD MAN", "WRAITH", "FRIGHTENER", "SAND HORROR", "FOREST SPIRIT", "SPECTRINO")):
        if any(k in n for k in ("DOG", "HORSE")):
            return "Beasts & Pets", "quadruped"
        return "Humanoids & Bosses", "humanoid"
    if any(k in n for k in ("PLANT CREATURE", "RADISH", "ONIONLING", "CHILING", "HABANERO", "BLOOMLING", "MUSHROOM", "ROCKLING", "ICELING", "SEEKER")):
        return "Monsters & Slimes", "humanoid"
    return "Beasts & Pets", "quadruped"


def main():
    models = json.loads((ROOT / "creaturegen" / "creature_models.json").read_text(encoding="utf-8"))
    old_map_path = ROOT / "web" / "sprites" / "creature-sprites.json"
    old_map = json.loads(old_map_path.read_text(encoding="utf-8")) if old_map_path.exists() else {}
    # If old_map was already upgraded to new schema, extract parts dict
    base_parts = {}
    for k, v in old_map.items():
        if isinstance(v, dict) and "parts" in v:
            base_parts[int(k)] = v["parts"]
        elif isinstance(v, dict):
            base_parts[int(k)] = v

    catalog = {}
    bundles = {}
    cub_count = 0
    proc_count = 0
    missing_files = []

    for entry in sorted(models, key=lambda x: x["m"] * 2 + x["g"]):
        cid = entry["m"] * 2 + entry["g"]
        name = entry["n"]
        category, archetype = classify_species(cid, name)

        if cid in OVERRIDE_CUB_MAP:
            parts = {}
            for slot, fname in OVERRIDE_CUB_MAP[cid].items():
                if (SPRITES_DIR / fname).is_file():
                    parts[slot] = fname
                else:
                    missing_files.append((cid, name, slot, fname))
        else:
            # Strip bogus 'partXX' bleed-through keys from the old binary scrape
            parts = {k: v for k, v in base_parts.get(cid, {}).items() if not k.startswith("part")}
            if cid in EXTRA_CUB_MAP:
                for slot, fname in EXTRA_CUB_MAP[cid].items():
                    if (SPRITES_DIR / fname).is_file():
                        parts[slot] = fname
                    else:
                        missing_files.append((cid, name, slot, fname))

        # Parse .cub parts that exist
        parsed_parts = {}
        for slot, fname in parts.items():
            fpath = SPRITES_DIR / fname
            if fpath.is_file():
                try:
                    parsed_parts[slot] = parse_cub_compact(fpath)
                except Exception as exc:
                    print(f"  WARN #{cid} {fname}: {exc}")

        if parsed_parts:
            mode = "hybrid" if cid == 16 else "cub"
            bundles[str(cid)] = parsed_parts
            cub_count += 1
        else:
            mode = "procedural"
            proc_count += 1

        catalog[str(cid)] = {
            "id": cid,
            "m": entry["m"],
            "g": entry["g"],
            "name": name,
            "category": category,
            "archetype": archetype,
            "mode": mode,
            "parts": {k: parts[k] for k in parsed_parts.keys()},
        }

    out_dir = ROOT / "web" / "sprites"
    out_dir.mkdir(parents=True, exist_ok=True)

    sprites_out = out_dir / "creature-sprites.json"
    sprites_out.write_text(json.dumps(catalog, indent=2), encoding="utf-8")

    bundles_out = out_dir / "creature-bundles.json"
    bundles_out.write_text(json.dumps(bundles, separators=(",", ":")), encoding="utf-8")

    print(f"Total species cataloged : {len(catalog)} / {len(models)}")
    print(f"  .cub-backed models    : {cub_count}")
    print(f"  procedural models     : {proc_count}")
    print(f"  creature-sprites.json : {sprites_out.stat().st_size / 1024:.1f} KB")
    print(f"  creature-bundles.json : {bundles_out.stat().st_size / (1024*1024):.2f} MB")
    if missing_files:
        print("Missing expected .cub files:")
        for m in missing_files:
            print(" ", m)


if __name__ == "__main__":
    main()
