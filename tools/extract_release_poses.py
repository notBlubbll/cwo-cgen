#!/usr/bin/env python3
"""
Extract exact per-race part positions, scales, rotations, and flags from
Cube World 2019 release decompilation (Infinite-Cubes/release/src/cube/Creature.cpp)
and merge them into cwo-cgen/web/sprites/creature-sprites.json.
"""

import json
import re
from pathlib import Path

CREATURE_CPP = Path(r"C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\Infinite-Cubes\release\src\cube\Creature.cpp")
SPRITES_JSON = Path(r"C:\Users\User\Desktop\EXPERIMENTS\CWO\cwo-cgen\web\sprites\creature-sprites.json")

# Default Appearance values from release/include/cube/Creature.h:285-305
DEFAULTS = {
    "chestPos": [0.0, 0.0, -5.0],
    "headPos": [0.0, 0.5, 5.0],
    "handsPos": [6.0, 0.0, 0.0],
    "feetPos": [3.0, 1.0, -10.5],
    "tailPos": [0.0, 0.0, -6.0],
    "wingsPos": [0.0, 0.0, 0.0],
    "headScale": 1.01,
    "chestScale": 1.0,
    "handsScale": 1.0,
    "feetScale": 0.98,
    "tailScale": 0.8,
    "wingsScale": 1.0,
    "tailRot": 0.0,
    "chestRot": 0.0,
    "handsRot": [0.0, 0.0, 0.0],
    "quadruped": False,
    "flying": False,
    "spiritForm": False,
}

# Normalize race enum name -> comparable key
def norm(s: str) -> str:
    s = s.replace("Race", "")
    s = re.sub(r"([a-z])([A-Z])", r"\1 \2", s)
    s = s.lower().replace("(f)", "female").replace("-", " ").replace("_", " ")
    return re.sub(r"\s+", " ", s).strip()


# Explicit name aliases between Omega 0.2.5 names and 2019 Release Race enums
ALIASES = {
    "elf": "elf male",
    "human": "human male",
    "dwarf": "dwarf male",
    "goblin": "goblin male",
    "lizardman": "lizardman male",
    "undead": "undead male",
    "frogman": "frogman male",
    "orc": "orc male",
    "pirate": "pirate male",
    "dark cultist": "cultist male",
    "dark cultist female": "cultist female",
    "scare crow": "scarecrow",
    "blow fish": "blowfish",
    "maw fish": "mawfish",
    "snow berry bush": "berry bush",
    "bush": "berry bush",
    "snow bush": "berry bush",
    "brown alpaca": "alpaca brown",
    "terrier": "dog",
    "brown cat": "cat brown",
    "white cat": "cat white",
    "polar gnoll": "gnoll polar",
    "skeleton horse": "skull horse",
    "dark troll": "troll",
    "lion": "lion male",
    "lioness": "lion female",
    "snow lion": "snow lion male",
    "snow lioness": "snow lion female",
    "pony": "horse",
    "pirate captain": "pirate boss",
    "blue fish": "fish blue",
    "yellow fish": "fish yellow",
    "hedgehog": "porcupine",
    "mean mushroom": "mushroom",
}


def parse_vec3(expr: str):
    m = re.search(r"Vector<3,\s*float>\s*\(\s*([-+]?[0-9.]+)f?\s*,\s*([-+]?[0-9.]+)f?\s*,\s*([-+]?[0-9.]+)f?\s*\)", expr)
    if m:
        return [float(m.group(1)), float(m.group(2)), float(m.group(3))]
    return None


def parse_float(expr: str):
    m = re.search(r"=\s*([-+]?[0-9.]+)f?\s*;", expr)
    if m:
        return float(m.group(1))
    return None


def extract_races():
    text = CREATURE_CPP.read_text(encoding="utf-8", errors="replace")
    # Isolate fillAppearance switch
    m_start = text.find("void fillAppearance(")
    m_end = text.find("\n}\n", m_start + 500)
    # Actually find the end of the function (next top-level function)
    body = text[m_start:]
    m_next = re.search(r"\n(?:void|bool|int|float|std::)\s+Creature::", body)
    if m_next:
        body = body[:m_next.start()]

    # Split by case Race...:
    cases = re.split(r"(?=^\s*case\s+Race[A-Za-z0-9_]+:)", body, flags=re.M)
    races = {}
    pending_names = []

    for chunk in cases[1:]:
        m_name = re.match(r"^\s*case\s+(Race[A-Za-z0-9_]+):", chunk)
        if not m_name:
            continue
        rname = m_name.group(1)
        pending_names.append(rname)
        if "break;" not in chunk and "return;" not in chunk:
            continue  # fallthrough case

        pose = {k: (list(v) if isinstance(v, list) else v) for k, v in DEFAULTS.items()}
        for line in chunk.splitlines():
            if "appearance.headPosition" in line:
                v = parse_vec3(line)
                if v: pose["headPos"] = v
            elif "appearance.chestPosition" in line:
                v = parse_vec3(line)
                if v: pose["chestPos"] = v
            elif "appearance.handsPosition" in line:
                v = parse_vec3(line)
                if v: pose["handsPos"] = v
            elif "appearance.feetPosition" in line:
                v = parse_vec3(line)
                if v: pose["feetPos"] = v
            elif "appearance.tailPosition" in line:
                v = parse_vec3(line)
                if v: pose["tailPos"] = v
            elif "appearance.wingsPosition" in line:
                v = parse_vec3(line)
                if v: pose["wingsPos"] = v
            elif "appearance.handsRotation" in line:
                v = parse_vec3(line)
                if v: pose["handsRot"] = v
            elif "appearance.headScale" in line:
                v = parse_float(line)
                if v is not None: pose["headScale"] = v
            elif "appearance.chestScale" in line:
                v = parse_float(line)
                if v is not None: pose["chestScale"] = v
            elif "appearance.handsScale" in line:
                v = parse_float(line)
                if v is not None: pose["handsScale"] = v
            elif "appearance.feetScale" in line:
                v = parse_float(line)
                if v is not None: pose["feetScale"] = v
            elif "appearance.tailScale" in line:
                v = parse_float(line)
                if v is not None: pose["tailScale"] = v
            elif "appearance.wingsScale" in line:
                v = parse_float(line)
                if v is not None: pose["wingsScale"] = v
            elif "appearance.tailRotation" in line:
                v = parse_float(line)
                if v is not None: pose["tailRot"] = v
            elif "appearance.chestRotation" in line:
                v = parse_float(line)
                if v is not None: pose["chestRot"] = v
            if "AppearanceFlagQuadruped" in line:
                pose["quadruped"] = True
            if "AppearanceFlagFlying" in line:
                pose["flying"] = True
            if "AppearanceFlagSpiritForm" in line:
                pose["spiritForm"] = True

        for pn in pending_names:
            races[norm(pn)] = pose
        pending_names = []

    return races


def main():
    races = extract_races()
    print(f"Extracted {len(races)} race poses from 2019 release Creature.cpp")

    cat = json.loads(SPRITES_JSON.read_text(encoding="utf-8"))
    matched = 0
    unmatched = []
    for k, sp in sorted(cat.items(), key=lambda kv: int(kv[0])):
        key = norm(sp["name"])
        pose = races.get(key) or races.get(ALIASES.get(key, ""))
        if not pose:
            # try removing spaces
            compact = key.replace(" ", "")
            for rk, rv in races.items():
                if rk.replace(" ", "") == compact:
                    pose = rv
                    break
        if pose:
            sp["pose"] = pose
            matched += 1
        else:
            sp["pose"] = dict(DEFAULTS)
            unmatched.append((sp["id"], sp["name"], key))

    SPRITES_JSON.write_text(json.dumps(cat, indent=2), encoding="utf-8")
    print(f"Matched {matched} / {len(cat)} species with exact 2019 release poses")
    if unmatched:
        print(f"Fallback default pose ({len(unmatched)}):")
        for cid, name, key in unmatched[:30]:
            print(f"  #{cid:3d} {name:26s} (key={key})")


if __name__ == "__main__":
    main()
