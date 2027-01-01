"""Compare reference scenarios across the editor and a Development archive."""
import json
import os
from pathlib import Path
import re
import sys

import desktop
import packaged

GAMES = packaged.REFERENCE_GAMES
TARGETS = ("editor", "package")


def profile(text, game):
    theme, _ = GAMES[game]
    packaged.validate_log(text, [f"RTS game selected id={game} host=0",
                                 f"RTS presentation game={game} overrides=0",
                                 f"RTS theme id={theme} library=BasicForms models=1"])
    if re.search(r"RTS theme fallback|RTS presentation using fallback|Order \d+: (?!Accepted|Submitted)", text):
        raise ValueError(f"{game}: fallback or unsuccessful order")


def patrol(text, game):
    profile(text, game)
    _, radar = GAMES[game]
    packaged.validate_log(text, ["RTS mission initialized id=OperationNorthernPass "])
    route = re.findall(rf"RTS tactical {radar} 1600x900 checkpoint (\w+)", text)
    if route != ["Ridge", "Beacon", "Extraction"] or len(re.findall(r"Order \d+: Accepted", text)) != 3:
        raise ValueError(f"{game}: unexpected route or order count")
    wins = re.findall(r"Victory \| Match ended winner=P1 tick=(\d+) .*rule=PassSecured\b", text)
    timing = re.findall(r"RTS Patrol timing frames=(\d+) p50_ms=([\d.]+) p95_ms=([\d.]+) max_ms=([\d.]+)", text)
    if len(wins) != 1 or len(timing) != 1:
        raise ValueError(f"{game}: expected one victory and one timing record")
    frames, median, p95, worst = timing[0]
    if not (30 <= int(frames) < 4096 and 0 < float(median) <= float(p95) <= float(worst)):
        raise ValueError(f"{game}: incomplete or invalid timing window")
    return dict(route=route, victory_tick=int(wins[0]), frames=int(frames),
                p50_ms=float(median), p95_ms=float(p95), max_ms=float(worst))


def ridge(text, game):
    profile(text, game)
    packaged.validate_log(text, ["RTS map=Ridge world=RelayWorld level=/Game/Levels/RelayDeck",
                                 "Script complete", "Order 1: Accepted"])
    samples = re.findall(r"RTS state tick=(\d+) hash=([0-9A-F]{16})\b", text)
    if [tick for tick, _ in samples] != ["22", "23"] or samples[0][1] == samples[1][1]:
        raise ValueError(f"{game}: missing, duplicate or frozen Ridge samples")
    return dict(samples)


def coverage(path, game):
    from PIL import Image
    with Image.open(path) as png:
        if png.format != "PNG" or png.size != (1600, 900):
            raise ValueError(f"Wrong capture format or dimensions in {path}")
        image = png.convert("RGB")
    # Sample fixed panel interiors at 1600x900. Wider bands include moving
    # grid lines and pings, which can dominate the accents during camera travel.
    if game == "PolarField":
        regions = {"header": (23, 17, 1577, 90), "map": (1234, 104, 1577, 140),
                   "orders": (23, 696, 1577, 883)}
    else:
        regions = {"header": (139, 15, 1461, 78), "map": (1118, 89, 1461, 140),
                   "orders": (139, 726, 1461, 886)}
    def accent(r, g, b):
        if game == "PolarField":
            return g > 145 and b > 135 and min(g, b) - r > 45
        return r > 165 and g > 105 and r - b > 75 and g - b > 35
    result = {}
    for key, box in regions.items():
        colors = image.crop(box).getcolors(1600 * 900)
        count = sum(n for n, rgb in colors if accent(*rgb))
        if count < 80 or count > (box[2]-box[0]) * (box[3]-box[1]) // 4:
            raise ValueError(f"{path}: unexpected {game} accent coverage in {key} ({count})")
        result[key] = count
    return result


def compare(rows):
    base = rows["editor-PolarField"]["hashes"]
    deltas = {}
    for game in GAMES:
        a, b = (rows[f"{target}-{game}"] for target in TARGETS)
        if a["hashes"] != base or b["hashes"] != base:
            raise ValueError(f"{game}: divergent Ridge simulation")
        for region, count in a["accents"].items():
            if not 0.5 <= b["accents"][region] / count <= 2:
                raise ValueError(f"{game}: inconsistent {region} coverage")
        deltas[game] = round(b["p95_ms"] - a["p95_ms"], 3)
    return deltas


def notice_markers(text):
    events = re.findall(r"RTS notice view markers=\[(.*?)\] message=([^\r\n]*)", text)
    expected = [("Ridge,", "Take scout"), ("Beacon,", "Ridge clear."),
                ("Extraction,", "Beacon active."), ("", "Scout extracted.")]
    if len(events) != len(expected) or any(
            seen != marker or not message.startswith(prefix)
            for (seen, message), (marker, prefix) in zip(events, expected)):
        raise ValueError(f"Stale objective at mission notice: {events}")
    return [marker.rstrip(",") for marker, _ in events]


def order_parity(logs):
    hashes = set()
    for trace in logs:
        state = re.findall(r"RTS state tick=13 hash=([0-9A-F]{16})\b", trace)
        replay = re.findall(r"RTS history verified tick=13 inputs=3 hash=([0-9A-F]{16})\b", trace)
        if len(state) != 1 or state != replay:
            raise ValueError("OrderLab replay differs from live orders or evidence is incomplete")
        hashes.add(state[0])
    if len(hashes) != 1:
        raise ValueError("OrderLab editor and package states differ")
    return hashes.pop()


def scenario_parity(root):
    scenario_hashes = {}
    for entry in ("CrossSupply", "LongSupply", "CrossRush", "SplitWatch"):
        for target in TARGETS:
            trace = (root / f"{target}-ScenarioLab-{entry}.log").read_text(encoding="utf8", errors="replace")
            states = re.findall(r"RTS state tick=1 hash=([0-9A-F]{16})\b", trace)
            if len(states) != 2 or states[0] != states[1]:
                raise ValueError(f"{target}: {entry} restore evidence missing or inconsistent")
            if scenario_hashes.setdefault(entry, states[0]) != states[0]:
                raise ValueError(f"{target}: {entry} state mismatch across restore or builds")
    if scenario_hashes["CrossSupply"] == scenario_hashes["LongSupply"]:
        raise ValueError("SupplyLine layouts produced identical state")
    return scenario_hashes


def extension_parity(root):
    extension_hash = None
    for target in TARGETS:
        trace = (root / f"{target}-ExtensionLab.log").read_text(encoding="utf8", errors="replace")
        states = re.findall(r"RTS state tick=1 hash=([0-9A-F]{16})\b", trace)
        if len(states) != 2 or states[0] != states[1] or extension_hash not in (None, states[0]):
            raise ValueError(f"{target}: extension restore or cross-build mismatch")
        extension_hash = states[0]
    return extension_hash


def report(root):
    rows = {}
    for target in TARGETS:
        for game in GAMES:
            key = f"{target}-{game}"
            role = key + "-Patrol"
            def log(name):
                return (root / (name + ".log")).read_text(encoding="utf8", errors="replace")
            row = patrol(log(role), game)
            row["hashes"] = ridge(log(key + "-Ridge"), game)
            shots = list((root / role / "Saved/Screenshots").glob("*/*.png"))
            if len(shots) != 1:
                raise ValueError(f"{key}: expected one fresh capture")
            row["capture"] = shots[0].relative_to(root).as_posix()
            row["accents"] = coverage(shots[0], game)
            if os.getenv("RTS_ARCHITECTURE_PROBE") == "1":
                row["notice_markers"] = notice_markers(log(role))
                control = role + "-control"
                raw = log(control)
                if "taken with size:" in raw or list((root / control).glob("Saved/Screenshots/*/*.png")):
                    raise ValueError(f"{control}: unexpected screenshot")
                row["no_capture"] = patrol(raw, game)
                notice_markers(raw)
                row["capture_minus_control_max_ms"] = round(row["max_ms"] - row["no_capture"]["max_ms"], 3)
                if row["hashes"] != {"22": "2431A0AFA0405475", "23": "E19DF80A7AAB1FAE"}:
                    raise ValueError(f"{key}: Ridge changed since v0.8.15")
            rows[key] = row
    extension_hash = extension_parity(root)
    planner_hashes = {}
    for entry in ("Harvest", "Patrol"):
        for target in TARGETS:
            trace = (root / f"{target}-PlannerLab-{entry}.log").read_text(encoding="utf8", errors="replace")
            states = re.findall(r"RTS state tick=161 hash=([0-9A-F]{16})\b", trace)
            if len(states) != 2 or states[0] != states[1] or planner_hashes.setdefault(entry, states[0]) != states[0]:
                raise ValueError(f"{target}: {entry} AI restore or cross-build mismatch")
    scenario_hashes = scenario_parity(root)
    trial_hashes = []
    for target in TARGETS:
        trace = (root / f"{target}-RuleLab.log").read_text(encoding="utf8", errors="replace")
        hashes = re.findall(r"RTS state tick=15 hash=([0-9A-F]{16})", trace)
        if len(hashes) != 1:
            raise ValueError(f"{target}: missing terminal RuleLab state")
        trial_hashes.append(hashes[0])
    if trial_hashes[0] != trial_hashes[1]:
        raise ValueError("RuleLab editor and package outcomes diverged")
    data = dict(platform=desktop.HOST, rule_hash=trial_hashes[0], scenario_hashes=scenario_hashes,
                extension_hash=extension_hash, planner_hashes=planner_hashes, resolution=[1600, 900], runs=rows,
                package_minus_editor_p95_ms=compare(rows))
    if desktop.HOST == "Windows":
        data["order_hash"] = order_parity(
            (root / f"{target}-OrderLab-{source}.log").read_text(encoding="utf8", errors="replace")
            for target in TARGETS for source in ("native", "script"))
    result = json.dumps(data, indent=2)
    (root / "comparison.json").write_text(result + "\n", encoding="utf8")
    print(result)


if __name__ == "__main__":
    try:
        import PIL.Image
    except ImportError:
        sys.exit("Install Pillow in the regression Python environment for capture analysis")
    archive = Path(os.environ.get("RTS_ARCHIVE") or ".out/Packages").resolve()
    packaged.validate_archive(archive / desktop.HOST, desktop.HOST)
    for target in TARGETS:
        packaged.main("integration-" + target)
    report(Path(os.environ["RTS_CASE_DIR"]))
