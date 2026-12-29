"""Phase 7 integration evidence, independently cross-checking one runner directory."""
import hashlib
import json
import os
from pathlib import Path
import re
import sys

import scale

STAGES = ("portable", "framework", "build", "content", "quick-automation",
          "continuity", "full-game-definitions", "scale", "audit")


def inputs():
    """Include working edits and new files, excluding generated binary/build folders."""
    paths = [Path("RTSmachine.uproject"), Path("Plugins/RTSCore/RTSCore.uplugin"),
             Path("check.sh"), Path("regression.sh"), Path("build.sh")]
    for folder in ("Config", "Content", "Scripts", "Source", "Plugins/RTSCore/Source", "Tests"):
        paths.extend(p for p in Path(folder).rglob("*") if p.is_file()
                     and not {"__pycache__", "Developers", "Collections"}.intersection(p.parts))
    digest = hashlib.sha256()
    for path in sorted(paths, key=lambda p: p.as_posix()):
        digest.update(path.as_posix().encode() + b"\0")
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def ordered(text, *markers):
    pos = 0
    for marker in markers:
        index = text.find(marker, pos)
        require(index >= 0, "Missing or out of order: " + marker)
        pos = index + len(marker)


def continuity(baseline, recovery, playback):
    def states(text):
        ordered(text, "RTS game selected id=IronFront host=0", "Strategy configured BastionWatch practice=1")
        return re.findall(r"RTS state tick=(\d+) hash=([0-9A-F]{16})\b", text)

    original = states(baseline)
    require([s[0] for s in original] == ["1", "21"], "Expected two baseline checkpoints")
    start, end = (s[1] for s in original)
    ordered(baseline, "RTS saved slot=drill tick=1 hash=" + start, "Trade 1 type 5: Reserved", "RTS saved slot=drill tick=21 hash=" + end)
    restored = states(recovery)
    require(len(restored) == 4 and restored[0][0] == "0" and restored[0] == restored[1]
            and restored[2:] == original, "Rejected save mutated state or backup replay diverged")
    backup = f"RTS loaded slot=drill tick=1 hash={start} backup=1"
    verified = f"RTS history verified tick=21 inputs=1 hash={end}"
    ordered(recovery, "RTS load rejected: corrupt or incompatible match", backup,
            "RTS history recording tick=1", "Trade 1 type 5: Reserved", "RTS history stopped start=1 end=21 inputs=1",
            verified, "RTS history saved slot=drill", "RTS snapshot verified schema=1 tick=21 ")
    require(states(playback) == [original[0], original[0]], "Playback mutated the live match")
    ordered(playback, backup, verified, "RTS replay paused tick=11 range=1-21", "RTS replay read-only",
            "RTS replay paused tick=21 range=1-21", "RTS replay closed")
    return dict(backup_tick=1, backup_hash=start, final_tick=21, final_hash=end, recorded_inputs=1)


def duel(host, client):
    ordered(host, "RTS game selected id=IronFront host=1", "Strategy configured CrownCrossing practice=0",
            "Faction seat=West id=Alchemists")
    ordered(client, "Faction seat=East id=Infernal", "Snapshot match")
    require("Snapshot mismatch" not in host + client, "Snapshot mismatch")
    def outcome(text, result):
        rows = re.findall(result + r" \| Match ended winner=P(\d+) tick=(\d+) objective=12 mode=KingOfTheHill holder=(\d+) hold=100/100", text)
        require(len(set(rows)) == 1 and rows[0][0] == rows[0][2], "Missing or inconsistent " + result)
        return rows[0]
    winner, tick, holder = outcome(host, "Defeat")
    require((winner, tick, holder) == outcome(client, "Victory"), "Peers disagree on winner or tick")
    return dict(game="IronFront", entry="Duel", winner=int(winner), tick=int(tick))


def read(folder, name):
    return (folder / name).read_text(encoding="utf-8", errors="replace")


def recovery_evidence(folder):
    return continuity(*(read(folder, name + ".txt") for name in ("baseline", "recovery", "playback")))


def check_plan(report):
    require(report["suite"] == "production" and report["build"] in ("incremental", "rebuild")
            and report["planned"] == list(STAGES), "Incorrect production plan")
    require([s["stage"] for s in report["stages"]] == list(STAGES[:-1])
            and all(s["result"] == "PASS" and s["exit_code"] == 0 for s in report["stages"]),
            "Production prerequisites incomplete")


def audit(folder):
    report = json.loads(read(folder, "results.json"))
    check_plan(report)
    require(report["inputs"] == inputs(), "Project inputs changed during production run")
    validation = re.findall(r"RTS validation passed \| (\d+) definitions \| 0 errors \| (\d+) warnings",
                            read(folder, "content/output.txt"))
    require(len(validation) == 1 and int(validation[0][0]) > 0, "Missing content validation")
    automation = read(folder, "quick-automation/output.txt")
    tests = re.findall(r"Test Completed\. Result=\{Success\}.*Path=\{RTS\.Foundation\.(\w+)\}", automation)
    for name in ("GameDefinitions", "EditorTools", "MissionAuthoring", "CampaignAuthoring",
                 "StrategyAuthoring", "ContentValidation", "Reconnection", "LargeScale"):
        require(tests.count(name) == 1, "Missing or repeated automation test " + name)
    capacity = scale.report(read(folder, "scale/first.txt"), read(folder, "scale/second.txt"))
    require(capacity == json.loads(read(folder, "scale/capacity.json")), "Capacity report differs from raw runs")
    endurance = next(row for row in capacity["runs"][0] if row["scenario"] == "endurance")
    return dict(schema=1, inputs=report["inputs"], platform=report["platform"],
                definitions=int(validation[0][0]), warnings=int(validation[0][1]), foundation_tests=len(tests),
                recovery=recovery_evidence(folder / "continuity"),
                multiplayer=duel(read(folder, "full-game-definitions/host.txt"),
                                 read(folder, "full-game-definitions/client.txt")),
                endurance={key: endurance[key] for key in ("units", "ticks", "moved", "arrived", "checkpoints")},
                largest_march_within_p95_budget=capacity["largest_march_within_p95_budget"])


if __name__ == "__main__":
    case = Path(os.environ["RTS_CASE_DIR"])
    if sys.argv[1:] == ["recovery"]:
        print(recovery_evidence(case))
    else:
        result = audit(case.parent)
        (case / "production.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf8")
        print(json.dumps(result, indent=2))
