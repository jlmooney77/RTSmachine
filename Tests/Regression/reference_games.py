"""Compare reference games in the full editor library and isolated Win64 installs."""
import json
import os
from pathlib import Path
import re

import independent
import windows_firewall

# Package, launch identity, script, final tick and expected active systems.
CASES = {
    "Courier": ("CourierKit", "Courier", "Route", "CartRoute", 23, (0, 0, 0)),
    "Intercept": ("InterceptKit", "Intercept", "Crossfire", "GuardLine", 161, (1, 0, 1)),
    "Mill": ("MillKit", "RollingMill", "Shift", "RollCart", 12, (0, 0, 0)),
    "Permit": ("RuleKit", "RuleLab", "Trial", "RuleTrial", 15, (1, 1, 1)),
}


def validate(name, text):
    root, game, entry, script, tick, systems = CASES[name]
    markers = [f"RTS manifest id={root} game={game} entry={entry}",
               "RTS systems combat=%d abilities=%d ai=%d" % systems,
               f"Running script {script}", "Script complete"]
    if name == "Courier":
        markers += ["K801 XYZ (260.000, 0.000, 0.000)", "K801 XYZ (260.000, 260.000, 0.000)"]
    elif name == "Intercept":
        markers += ["RTS scenario AI=DeckPatrol sight=1600"]
        if not re.search(r"AI East=DeckPatrol decisions=40 moves=[1-9]\d* attacks=[1-9]\d* rejected=0", text):
            raise ValueError("Patrol did not engage cleanly")
    elif name == "Mill":
        markers += ["Order 1: Rejected #1", "Production reserved | Scrap 50/100 (0 held) | Plate 0/100 (20 held)",
                    "Scrap 100/100 (0 held) | Plate 0/100", "Scrap 50/100 (0 held) | Plate 20/100",
                    "Production completed | Scrap 50/100 (0 held) | Plate 0/100", "#2 P1 K801 XYZ"]
        if text.count("type -71: Converted") != 2:
            raise ValueError("Expected two material conversions")
    else:
        markers += ["Metal 425/2000", "Victory | Match ended winner=P1 tick=15 objective=301 rule=firstrig"]
    for marker in markers:
        if marker not in text:
            raise ValueError(f"{name} missing {marker}")
    states = re.findall(r"RTS state tick=(\d+) hash=([A-F0-9]{16})\b", text)
    if len(states) != 1 or states[0][0] != str(tick) or re.search(
            r": Error:|Fatal error:|Assertion failed|Ensure condition failed", text):
        raise ValueError(f"{name} failed or incorrect final state {states}")
    return states[0][1]


def play(name, target, work, output):
    root, _, _, script, _, _ = CASES[name]
    role = target + "-" + name
    log = output / (role + ".log")
    if target == "editor":
        args = [Path(os.environ["UE_ROOT"]) / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe",
                independent.ROOT / independent.PROJECT, "/Engine/Maps/Entry?RTSManifest=" + root,
                "-game", "-NoAutoConnect",
                "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"]
        return execute(name, args, role, log, output, script)
    with windows_firewall.stage(work / name.lower() / "Windows") as game:
        return execute(name, [game / "RTSmachine.exe"], role, log, output, script)


def execute(name, args, role, log, output, script):
    independent.run([*args, "-UserDir=" + str(output / role), "-abslog=" + str(log), "-NullRHI",
                     "-NoSound", "-Unattended", "-NoSplash", "-NoP4", "-seconds=9",
                     f"-ExecCmds=RTSRun {script},RTSStateHash"], log.with_suffix(".stdout"), 180)
    return validate(name, log.read_text(encoding="utf8", errors="replace"))


def main():
    output = Path(os.environ["RTS_CASE_DIR"]).resolve()
    output.mkdir(parents=True, exist_ok=True)
    work = independent.build(list(CASES), skip_build=True)
    hashes = {}
    for name in CASES:
        report = json.loads((work / name.lower() / "Windows/Package.json").read_text(encoding="utf8"))
        root, game, _, script, _, _ = CASES[name]
        games = [p for p in report["packages"] if p.startswith("/Game/Games/")]
        if games != ["/Game/Games/" + game] or report["manifest"] != root or report["scripts"] != [script]:
            raise ValueError("Unexpected content in " + name)
        hashes[name] = play(name, "editor", work, output)
        if play(name, "package", work, output) != hashes[name]:
            raise ValueError("Editor/package mismatch in " + name)
    if len(set(hashes.values())) != len(CASES):
        raise ValueError("Expected distinct outcomes")
    (output / "games.json").write_text(json.dumps(dict(archive=str(work), hashes=hashes), indent=2) + "\n")
    print(hashes)


if __name__ == "__main__":
    main()
