"""Writes Source/AfterbellRules/Private/GearTable.cpp from the weapon catalog.

The game never reads the catalog itself. Run this again after the catalog changes:
    python Tools/make_gear_table.py
"""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
RARITY = ["Common", "Uncommon", "Rare", "Epic", "Legendary"]
GROUPS = {
    "Blades": "Sword, Saber, Cutlass, Greatsword, Longsword, Rapier, Twin swords, Twin sabers, Hook sword, Curved sword, Needle sword, Flute blade, Ribbon blade, Wheel blade, Hook blade, Cleaver",
    "Knives": "Twin knives, Dagger, Twin daggers, Claw blades, Gauntlets, Sickle, War fan",
    "Polearms": "Glaive, Spear, Trident, Halberd, Poleaxe, Pike, Lance, Staff, Chime staff, Hook staff, Lens staff, Lantern staff, Oar blade",
    "Heavy": "Polehammer, Tuning fork, Axe, Hatchet, Twin axes, Maul, Hammer, War hammer, Mace, Cudgel, Paired clubs, War pick, Ice axe, Twin picks, Ram, Scales",
    "Chains": "Flail, Whip, Thorn whip, Rope dart, Chain sickle, Chain hammer, Chain staff, Chain blade",
    "Shields": "Shield, Tower shield, Buckler, Kite shield",
    "Bows": "Shortbow, Longbow, Bow, Greatbow",
    "Crossbows": "Crossbow",
    "Muskets": "Musket",
    "Thrown": "Throwing knives, Sling, Coin sling, Chakram, Dart tube",
}


def key(name):
    return re.sub("[^a-z0-9]", "", name.lower())


def main():
    data = json.loads((ROOT / "Content/Afterbell/Data/Afterbell-Weapons.json").read_text(encoding="utf-8"))
    home = {f.strip(): g for g, fs in GROUPS.items() for f in fs.split(",")}
    rows, seen = [], set()
    for w in data["weapons"]:
        if w["family"] not in home:
            sys.exit(f"{w['id']}: no perk family for {w['family']}")
        if w["baseRarity"] not in RARITY or not re.fullmatch(r"W\d{3}", w["id"]) or key(w["name"]) in seen:
            sys.exit(f"{w['id']}: bad rarity, id or a name used twice")
        seen.add(key(w["name"]))
        plain = lambda s: s.replace("\u2019", "'").replace('"', "")
        rows.append(f'\t{{"{w["id"].lower()}", "{key(w["name"])}", "{plain(w["family"])}", "{plain(w["region"])}", "{plain(w["source"])}", Home::{home[w["family"]]}, Rarity::{w["baseRarity"]}}},')
    out = ROOT / "Source/AfterbellRules/Private/GearTable.cpp"
    out.write_text(
        "// Made by Tools/make_gear_table.py from Content/Afterbell/Data/Afterbell-Weapons.json. Do not edit by hand.\n"
        '#include "ab/Perks.h"\n\nnamespace ab\n{\nstatic const ArmDef kArms[] = {\n' + "\n".join(rows) +
        "\n};\nint ArmCount() { return static_cast<int>(sizeof(kArms) / sizeof(kArms[0])); }\n"
        "const ArmDef& ArmAt(int i) { return kArms[i]; }\n} // namespace ab\n", encoding="utf-8", newline="\n")
    print(len(rows), "weapons")


if __name__ == "__main__":
    main()
