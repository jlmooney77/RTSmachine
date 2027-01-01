"""Track A release evidence from a single native phase9 suite."""
import json
import os
from pathlib import Path
import re
import shutil
import sys

import desktop
import independent
import reference_games
import scale
import windows_firewall


def read(path):
    return json.loads(path.read_text(encoding="utf8"))


BASELINE = read(Path(__file__).with_name("phase9_baseline.json"))


def require_equal(label, actual, expected):
    if actual != expected:
        raise ValueError(f"{label}: expected {expected}, got {actual}")


def rejection(text, receipt):
    identity = (f"RTS package root={receipt['manifest']} profile=game_{receipt['profile'].lower()} "
                f"registry={receipt['registry']}")
    if identity not in text or re.search(
            r": Error:|Fatal error:|Assertion failed|Ensure condition failed|RTS loaded slot=|RTS history verified", text):
        raise ValueError("Wrong package, runtime error or unexpected foreign import")
    state = r"RTS state tick=(\d+) hash=([A-F0-9]{16})\b"
    load = "RTS load rejected: corrupt or incompatible match"
    history = "RTS history rejected: invalid or incompatible recording"
    states = re.findall(state, text)
    if len(states) != 3 or len(set(states)) != 1 or not re.search(
            state + ".*?" + load + ".*?" + state + ".*?" + history + ".*?" + state, text, re.S):
        raise ValueError(f"Expected two explicit rejections with unchanged state, got {states}")
    return dict(tick=int(states[0][0]), hash=states[0][1])


def probe(work, out, source, target, receipt):
    user = out / ("foreign-" + target)
    folder = Path("Saved/Profiles")
    for item in ("SaveGames/Matches/slot_shared.rtsg", "CommandHistory/history_shared.rtsh"):
        original = work / "shared" / folder / ("game_" + source.lower()) / item
        copied = user / folder / ("game_" + target.lower()) / item.replace("shared", "foreign")
        copied.parent.mkdir(parents=True, exist_ok=True)
        if not original.stat().st_size:
            raise ValueError(f"Empty fixture {original}")
        shutil.copyfile(original, copied)
    log = user.with_suffix(".log")
    with windows_firewall.stage(work / target.lower() / "Windows") as game:
        independent.run([game / "RTSmachine/Binaries/Win64/RTSmachine.exe", "-UserDir=" + str(user),
                         "-abslog=" + str(log), "-NullRHI", "-NoSound", "-Unattended", "-NoSplash",
                         "-NoP4", "-seconds=8", "-ExecCmds=RTSPause,RTSStep,RTSStateHash,RTSLoad Foreign,"
                         "RTSStateHash,RTSHistoryVerifyFile Foreign,RTSStateHash"], log.with_suffix(".stdout"), 120)
    return dict(source=source, **rejection(log.read_text(encoding="utf8", errors="replace"), receipt))


def stages(report, host):
    names = ("portable framework scale boundaries build content quick-automation modules continuity "
             "full-mission-view quick-systems full-registries quick-markets full-markets package-build").split()
    if host == "Windows":
        names.extend(["independent-packages", "reference-games"])
    names.append("presentation-compare")
    require_equal("platform", report["platform"], host)
    require_equal("suite", report["suite"], "phase9")
    require_equal("plan", report["planned"], names + ["phase9-evidence"])
    rows = report["stages"]
    require_equal("completed checks", [row["stage"] for row in rows], names)
    for row in rows:
        require_equal(row["stage"], row["result"], "PASS")
    return names


def controls(comparison, host):
    require_equal("comparison host", comparison["platform"], host)
    expected = BASELINE["controls"].copy()
    if host != "Windows":
        del expected["order_hash"]
    if host == "Mac":
        expected["planner_hashes"] = dict(expected["planner_hashes"], Harvest=BASELINE["native_differences"][host]["Harvest"])
    for key, value in expected.items():
        require_equal(key, comparison.get(key), value)
    fields = {k: row["hashes"] for k, row in comparison["runs"].items()}
    require_equal("legacy Ridge", fields, BASELINE["fields"])
    return dict(fields=fields, **{k: comparison[k] for k in expected})


def packages(games, out):
    require_equal("reference outcomes", games["hashes"], BASELINE["hashes"])
    work = Path(games["archive"])
    names = list(BASELINE["packages"])
    receipts = {}
    for name in names:
        receipt = read(work / name.lower() / "Windows/Package.json")
        require_equal(name, receipt, BASELINE["packages"][name])
        receipts[name] = receipt
    rejected = {n: probe(work, out, names[i-1], n, receipts[n]) for i, n in enumerate(names)}
    return dict(archive=str(work), receipts=receipts, hashes=games["hashes"], rejected=rejected)


def checkpoints(capacity):
    values = {f"{row['scenario']}{row['units']}": row["checkpoints"] for row in capacity["runs"][0]}
    require_equal("scale checkpoints", values, BASELINE["checkpoints"])


def reference_hashes(host):
    hashes = BASELINE["hashes"].copy()
    if host == "Mac":
        hashes["Courier"] = BASELINE["native_differences"][host]["Courier"]
    return hashes


def shared_games(folder, hashes):
    for target in ("editor", "package"):
        for name, expected in hashes.items():
            log = folder / f"{target}-Reference-{name}.log"
            actual = reference_games.validate(name, log.read_text(encoding="utf8", errors="replace"))
            require_equal(f"{target} {name}", actual, expected)


def collect(out, host, recheck=False):
    root = out.parent
    report = read(root / "results.json")
    if recheck:
        # Re-evaluate an analysis-only failure without altering the runner's verdict.
        if host == "Windows" or report["status"] != "FAIL" or report["failures"] != 1:
            raise ValueError("Expected a single non-Windows analysis failure")
        last = report["stages"][-1]
        require_equal("analysis failure", (last["stage"], last["result"]), ("phase9-evidence", "FAIL"))
        report = dict(report, stages=report["stages"][:-1])
    checks = stages(report, host)
    architecture = read(root / "boundaries/architecture.json")
    require_equal("boundaries", architecture["errors"], [])
    require_equal("contracts", architecture["contracts"], BASELINE["contracts"])
    folder = root / "scale"
    capacity = scale.report(*((folder / name).read_text(encoding="ascii") for name in ("first.txt", "second.txt")))
    require_equal("capacity", read(folder / "capacity.json"), capacity)
    checkpoints(capacity)
    parity = controls(read(root / "presentation-compare/comparison.json"), host)
    games = packages(read(root / "reference-games/games.json"), out) if host == "Windows" else None
    hashes = reference_hashes(host)
    if host != "Windows":
        shared_games(root / "presentation-compare", hashes)
    return dict(reference_hashes=hashes, native_differences=BASELINE["native_differences"].get(host, {}),
                platform=host, stages=checks, contracts=architecture["contracts"], controls=parity,
                capacity=capacity, independent_win64=games)


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--recheck":
        output = Path(sys.argv[2]).resolve() / "phase9-evidence"
        filename = "recheck.json"
    elif len(sys.argv) == 1:
        output = Path(os.environ["RTS_CASE_DIR"]).resolve()
        filename = "integration.json"
    else:
        sys.exit("Usage: phase9.py [--recheck RUN_DIRECTORY]")
    result = collect(output, desktop.HOST, filename == "recheck.json")
    (output / filename).write_text(json.dumps(result, indent=2) + "\n", encoding="utf8")
    print("Phase 9 compatibility and scale verified on", desktop.HOST)
    print("Independent Win64 coverage:", "verified" if result["independent_win64"] else "not applicable")
