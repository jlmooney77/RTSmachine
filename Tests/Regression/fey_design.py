"""Verify the Those Infernal Fey design contract without loading Unreal."""
import json
import os
from pathlib import Path
import re

GAME = "ThoseInfernalFey"
DESIGN = Path("Games") / GAME / "Design.json"
THEME = Path("Themes") / GAME


def require(valid, message):
    if not valid:
        raise ValueError(message)


def unique(pairs):
    result = {}
    for key, value in pairs:
        require(key not in result, f"duplicate property {key}")
        result[key] = value
    return result


def index(rows):
    result = unique((row["id"], row) for row in rows)
    for key in result:
        require(re.fullmatch("[a-z][a-z0-9]*", key), f"invalid id {key}")
    return result


def check_profiles(units, root):
    theme = root / THEME
    profiles = theme / "unit_profiles"
    require({p.stem for p in profiles.glob("*.md")} == set(units), "profile inventory")
    roster = (theme / "Fey_Faction.md").read_text(encoding="utf8")
    table = [line for line in roster.splitlines() if re.match(r"^\| \d+ \|", line)]
    require(len(table) == len(units) == 11, "expected eleven Fey")
    roadmap = (root / "docs/Phase10.md").read_text(encoding="utf8")
    for tier, count in enumerate((3, 5, 3), 1):
        names = [row["title"] for row in units.values() if row["tier"] == tier]
        require(len(names) == count and f"| {tier} | {', '.join(names)} |" in roadmap, f"roadmap tier {tier}")
    for i, (key, row) in enumerate(units.items(), 1):
        name, tier = row["title"], row["tier"]
        profile = (profiles / (key + ".md")).read_text(encoding="utf8")
        require(f"Position {i} · Tier {tier}" in profile, f"profile {key}")
        fields = [part.strip() for part in table[i-1].split("|")[1:-1]]
        require(len(fields) == 7 and fields[:2] == [str(i), f"[{name}](unit_profiles/{key}.md)"]
                and fields[5] == str(tier), f"roster {key}")
        records = [line.split("\t") for line in profile.splitlines() if line.startswith(f"{i}\t{name}\t")]
        require(len(records) == 1 and records[0][:6] == [str(i), name, fields[2], fields[4],
                                                        fields[6], str(tier)], f"TSV {key}")


def opening(faction):
    side = faction["id"]
    units, sites = index(faction["units"]), index(faction["sites"])
    worker, product, installation = faction["worker"], faction["refined"], faction["installation"]
    require(worker in units and installation in sites, f"{side} missing worker or installation")
    base = units[worker]["site"]
    require(base in sites, f"{side} starting site")
    require(faction["workerDuties"] == ["mine", "deliver", "build", "repair"], f"{side} worker capabilities")
    require(faction["start"] == [base, worker] and sites[base]["tier"] == units[worker]["tier"] == 1,
            f"{side} starting assets")
    require(sites[installation]["tier"] == 1 and installation != base, f"{side} installation")
    rules = faction["requirements"]
    expected = {"build", "repair", "gems", product, "tier2", "tier3"}
    if side == "fey":
        expected.add("ritual")
    require(set(rules) == expected, f"{side} rule inventory")
    require(rules["gems"] == [worker, base] and worker in rules["build"] and worker in rules["repair"],
            f"{side} worker duties")
    require({installation, "resin"} <= set(rules[product]), f"{side} refinement")
    military = "court" if side == "fey" else "hall"
    require({military, "gems", product} <= set(rules["tier2"])
            and {"tier2", "gems", product} <= set(rules["tier3"]), f"{side} progression")
    require(military in sites and sites[military]["tier"] == 1, f"{side} opening military site")

    # A starting HQ and worker are granted. Site and recruitment rules still
    # describe their replacements. Only resources available to this side exist.
    graph = dict(rules)
    require(len(set(graph) | set(units) | set(sites) | {"tier1", "resin"}) ==
            len(graph) + len(units) + len(sites) + 2, f"{side} conflicting ids")
    for key, row in [*sites.items(), *units.items()]:
        level = row["tier"]
        require(type(level) is int and 1 <= level <= 3, f"{key} tier")
        dependencies = ["gems", f"tier{level}"]
        if key in units:
            require(row["site"] in sites and sites[row["site"]]["tier"] <= level, f"{key} producer")
            dependencies.append(row["site"])
        else:
            dependencies.append("build")
        graph[key] = dependencies
    known = set(graph) | {"tier1", "resin"}
    for key, needs in graph.items():
        require(isinstance(needs, list) and needs and len(set(needs)) == len(needs)
                and set(needs) <= known, f"{side} invalid requirements for {key}")
    reached = set(faction["start"]) | {"tier1", "resin"}
    result = {}
    for tier in (1, 2, 3):
        waves = []
        while True:
            ready = sorted(k for k, needs in graph.items() if k not in reached
                           and k not in ("tier2", "tier3") and set(needs) <= reached)
            if not ready:
                break
            reached.update(ready)
            waves.append(ready)
        targets = {k for k, row in units.items() if row["tier"] == tier}
        if tier == 1:
            targets.update({"build", "repair", product})
        if tier < 3:
            advance = f"tier{tier+1}"
            targets.update(rules[advance])
        require(targets <= reached, f"{side} blocked at tier {tier}: {sorted(targets - reached)}")
        result[f"tier{tier}"] = waves
        if tier < 3:
            reached.add(advance)
    require(reached == known, f"{side} unreachable {sorted(known - reached)}")
    return result


def ritual_level(ritual, count, completed, operational=True):
    """Design oracle only. Return an efficiency rank, never a production rate."""
    require(type(count) is int and 0 <= count <= ritual["maximum"], "invalid Ring count")
    require(completed or count == 0, "unfinished Ring")
    return count if operational and count >= ritual["minimum"] else 0


def purchase(ritual, count, amount, completed):
    ritual_level(ritual, count, completed)
    require(completed and type(amount) is int and amount > 0, "invalid purchase")
    return ritual_level(ritual, count + amount, completed)


def validate(data, root=Path(".")):
    require(type(data["schema"]) is int and data["schema"] == 1 and data["game"] == GAME, "design version")
    factions = index(data["factions"])
    require(set(factions) == {"fey", "infernal"}, "faction inventory")
    resources = index(data["resources"])
    require({k: (v["source"], v["owner"]) for k, v in resources.items()} == {
        "gems": ("finite", "both"), "resin": ("renewable", "neutral"),
        "dust": ("refined", "fey"), "flame": ("refined", "infernal")}, "resource contract")
    units = index([row for side in factions.values() for row in side["units"]])
    require(len({u["title"].casefold() for u in units.values()}) == len(units), "duplicate title")
    abilities = index(data["abilities"])
    for key, skill in abilities.items():
        require(skill["unit"] in units and skill["status"] in {"approved-name", "proposed", "experimental"},
                f"ability {key}")
    for key, title in (("rainbow", "Rainbow Transmission"), ("charmed", "Charmed Worker")):
        require(abilities[key] == dict(id=key, unit="wishwright", name=title, status="approved-name"), key)
    fey = factions["fey"]
    ritual = fey["ritual"]
    require(ritual == dict(visual="Pixie", representation="effect", initial=0, minimum=1, maximum=5,
                           efficiency="strictly-increasing", purchaseCurrency="gems")
            and all(type(ritual[k]) is int for k in ("initial", "minimum", "maximum")), "Ring contract")
    require(fey["requirements"]["ritual"] == ["ring", ritual["purchaseCurrency"]]
            and "ritual" in fey["requirements"]["dust"], "Ring purchase")
    enemy = factions["infernal"]
    require(enemy["refinement"] == "automatic" and enemy["requirements"]["flame"] == ["brazier", "resin"],
            "automatic Brazier")
    require(not {"pixie", "brownie", "lemur"} & {x["title"].casefold() for x in units.values()},
            "excluded recruit")
    require({k for k, skill in abilities.items() if skill["unit"] == "balorite"} ==
            {"gaze", "ruin", "eye", "reinforce"}, "Balorite abilities")
    require(units.get("wishwright", {}).get("tier") == 2
            and units.get("balorite", {}).get("tier") == 3, "Fey tiers")
    require({row["id"] for row in enemy["units"]} == {
        "shade", "hysmine", "archer", "alastor", "lampad", "ker", "ram", "hound",
        "oneiros", "giantguard", "ferry"}, "Infernal candidates")
    result = {}
    for side, role in (("fey", ("trustee", "ring", "dust")), ("infernal", ("shade", "brazier", "flame"))):
        faction = factions[side]
        for unit in faction["units"]:
            require(unit["site"] != faction["installation"], "harvesting sites do not recruit")
        require(tuple(faction[k] for k in ("worker", "installation", "refined")) == role, f"{side} economy")
        result[side] = opening(faction)
    check_profiles(index(fey["units"]), root)
    return result


def load():
    return json.loads(DESIGN.read_text(encoding="utf8"), object_pairs_hook=unique)


if __name__ == "__main__":
    evidence = validate(load())
    if "RTS_CASE_DIR" in os.environ:
        output = Path(os.environ["RTS_CASE_DIR"]) / "openings.json"
        output.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf8")
    print("Verified 11 Fey profiles and three tiers for both factions. Structural checks only.")
