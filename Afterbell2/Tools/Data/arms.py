"""Writes Source/AfterbellRules/Public/ab/Arms.inc from the weapon catalogue, so that no list of 150 names is ever typed by hand.
Refrain comes first, then the 24 trophies in boss order, then every other weapon in catalogue order.   python3 Tools/Data/arms.py"""
import json, os, re
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
arms = json.load(open(os.path.join(root, "Content", "Afterbell", "Data", "Afterbell-Weapons.json"), encoding="utf-8"))["weapons"]
region = {"Crownreach": "Crownreach", "Cedar Vale": "CedarVale", "Drowned Harbor": "DrownedHarbor", "The Ash Steps": "AshSteps", "White Crown": "WhiteCrown", "The Hanging Court": "HangingCourt",
          "Reed Delta": "ReedDelta", "Ochre Expanse": "OchreExpanse", "Basalt March": "BasaltMarch", "Orchard of Names": "OrchardOfNames", "Mirror Coast": "MirrorCoast", "Stillwater Reach": "StillwaterReach"}
kind = {"Local quest": "Quest", "Bounty hunt": "Hunt", "Smith commission": "Commission", "Hidden cache": "Cache", "Marksman trial": "Marksman", "Regional trial": "Trial"}
rare = ["Common", "Uncommon", "Rare", "Epic", "Legendary"]
plain = lambda s: s.replace("\u2019", "'").replace("\u2014", "-")
first = [a for a in arms if a["category"] == "Starter"] + [a for a in arms if a["category"] == "Boss trophy"]
rest = [a for a in arms if a not in first]
assert len(first) == 25 and len(arms) == 150
out = ["// Written by Tools/Data/arms.py from Afterbell-Weapons.json: name in code, catalogue number, id, name, family, region, where it is found, how, rarity, ranged, signature."]
seen = set()
for a in first + rest:
    name = plain(a["name"]); code = "".join(w[0].upper() + w[1:] for w in re.sub(r"[^A-Za-z ]", "", name).split()); slug = re.sub(r"[^a-z]+", "_", name.lower().replace("'", "")).strip("_")
    assert code not in seen; seen.add(code)
    how = {"Starter": "Start", "Boss trophy": "Trophy", "Core ranged": "Core", "Outpost": "Outpost"}.get(a["category"]) or kind[a["source"]]
    out.append('AB_ARM(%s, "%s", "%s", "%s", "%s", %s, "%s", %s, %d, %s, "%s")' % (code, a["id"], slug, name, plain(a["family"]), region[a["region"]], plain(a["source"]), how,
        rare.index(a["baseRarity"]), "true" if a["slot"] == "Ranged" else "false", plain(a["signature"])))
text = "\n".join(out) + "\n"
assert text.isascii(), [c for c in text if ord(c) > 127]
open(os.path.join(root, "Source", "AfterbellRules", "Public", "ab", "Arms.inc"), "w", newline="\n").write(text)
print(len(first + rest), "weapons")
