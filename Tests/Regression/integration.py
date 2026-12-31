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
    # Count accents along the top bar, tactical panel and order strip. Exclude
    # the moving world centre. Different HUD scales place these in broad bands.
    regions = {"header": (0, 0, 1600, 95), "map": (1050, 95, 1600, 480),
               "orders": (0, 690, 1600, 900)}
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
            rows[key] = row
    data = dict(platform=desktop.HOST, resolution=[1600, 900], runs=rows,
                package_minus_editor_p95_ms=compare(rows))
    result = json.dumps(data, indent=2)
    (root / "comparison.json").write_text(result + "\n", encoding="utf8")
    print(result)


if __name__ == "__main__":
    try:
        import PIL.Image
    except ImportError:
        sys.exit("Install Pillow in the regression Python environment for capture analysis")
    for target in TARGETS:
        packaged.main("integration-" + target)
    report(Path(os.environ["RTS_CASE_DIR"]))
