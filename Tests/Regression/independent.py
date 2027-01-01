"""Build manifest-scoped Win64 Development games from a single native build."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

import windows_firewall

ROOT = Path(__file__).resolve().parents[2]
PROJECT = "RTSmachine.uproject"
ID = re.compile(r"[A-Za-z][A-Za-z0-9_]{0,47}")


def definition(data):
    if (not isinstance(data, dict) or set(data) != {"schema", "profile", "manifest", "scripts"}
            or type(data["schema"]) is not int or data["schema"] != 1):
        raise ValueError("Expected version 1 package definition")
    names = data["scripts"]
    if not isinstance(names, list) or len(names) > 64:
        raise ValueError("Invalid script list")
    for name in [data["profile"], data["manifest"], *names]:
        if not isinstance(name, str) or not ID.fullmatch(name):
            raise ValueError(f"Invalid package identifier {name!r}")
    if len({name.lower() for name in names}) != len(names):
        raise ValueError("Duplicate script")
    return data


def profiles(rows):
    result = {}
    for spec in rows:
        key = definition(spec)["profile"].lower()
        if key in result:
            raise ValueError("Duplicate package profile " + key)
        result[key] = spec
    if not result:
        raise ValueError("Select at least one package")
    return result


def plan(lines, content):
    if len(lines) < 2 or not re.fullmatch(r"[a-fA-F0-9]{32}", lines[0]):
        raise ValueError("Invalid package registry")
    assets = {}
    for item in lines[1:]:
        if not re.fullmatch(r"/Game/(?:[\w-]+/)*[\w-]+", item) or item in assets:
            raise ValueError("Invalid package path " + item)
        base = content / item[6:]
        choices = [base.with_suffix(ext) for ext in (".uasset", ".umap")]
        matches = [path for path in choices if path.is_file() and path.resolve().is_relative_to(content.resolve())]
        if len(matches) != 1:
            raise ValueError("Missing or ambiguous package " + item)
        assets[item] = matches[0].relative_to(content)
    return lines[0], assets


def run(args, log, timeout=1800):
    print(log.name, flush=True)
    with log.open("wb") as out:
        process = subprocess.run(args, stdout=out, stderr=subprocess.STDOUT, timeout=timeout)
    if process.returncode:
        raise RuntimeError(f"Exit {process.returncode}, inspect {log}")


def stage_project(dst, spec, registry, assets):
    # UAT sees a separate project, receipts, cook sandbox and staging directory.
    shutil.copy2(ROOT / PROJECT, dst / PROJECT)
    shutil.copytree(ROOT / "Source", dst / "Source")
    shutil.copytree(ROOT / "Config", dst / "Config")
    for plugin in (ROOT / "Plugins").glob("*/*.uplugin"):
        target = dst / plugin.parent.relative_to(ROOT)
        shutil.copytree(plugin.parent, target, ignore=shutil.ignore_patterns("Intermediate", "Binaries"))
        if (plugin.parent / "Binaries/Win64").exists():
            shutil.copytree(plugin.parent / "Binaries/Win64", target / "Binaries/Win64",
                            ignore=shutil.ignore_patterns("*.pdb", "*.lib", "*.exp"))
    binary = Path("Binaries/Win64")
    shutil.copytree(ROOT / binary, dst / binary, ignore=shutil.ignore_patterns(
        "*.pdb", "*.exp", "*.lib", "RTSmachineServer*", "RTSmachineClient*"))
    receipt = dst / binary / "RTSmachine.target"
    data = json.loads(receipt.read_text(encoding="utf-8-sig"))
    data["RuntimeDependencies"] = [row for row in data["RuntimeDependencies"]
                                   if not row["Path"].lower().endswith(".rts")]
    for name in spec["scripts"]:
        rel = Path("Scripts") / (name + ".rts")
        (dst / "Scripts").mkdir(exist_ok=True)
        shutil.copy2(ROOT / rel, dst / rel)
        data["RuntimeDependencies"].append({"Path": "$(ProjectDir)/" + rel.as_posix(), "Type": "NonUFS"})
    receipt.write_text(json.dumps(data), encoding="utf8")
    for rel in assets.values():
        path = dst / "Content" / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / "Content" / rel, path)
    ini = dst / "Config/DefaultGame.ini"
    lines = [line for line in ini.read_text().splitlines()
             if not line.startswith('+DirectoriesToAlwaysCook=(Path="/Game/')]
    lines += ['+DirectoriesToAlwaysCook=(Path="/Game")', '', '[RTS.Package]',
              'Profile=' + spec["profile"], 'Manifest=' + spec["manifest"], 'Registry=' + registry]
    ini.write_text("\n".join(lines) + "\n", encoding="utf8")


def audit(listing, assets, scripts, expected_scripts):
    actual = set(re.findall(r'RTSmachine/Content/([^"]+\.(?:uasset|umap))"', listing, re.I))
    expected = {path.as_posix() for path in assets.values()}
    if actual != expected:
        raise ValueError(f"Cooked assets differ. Missing {expected-actual}, unexpected {actual-expected}")
    if set(scripts) != {name + ".rts" for name in expected_scripts}:
        raise ValueError("Staged scripts differ from package definition")


def cook(engine, spec, work, output):
    logs = work / ("logs_" + spec["profile"])
    logs.mkdir()
    binaries = engine / "Binaries/Win64"
    run([binaries / "UnrealEditor-Cmd.exe", ROOT / PROJECT, "-run=RTSPackagePlan",
         "-Root=" + spec["manifest"], "-UserDir=" + str(logs), "-NullRHI", "-NoP4",
         "-unattended", "-NoSound", "-nopause", "-stdout"], logs / "plan.log", 300)
    lines = (logs / "Saved/PackagePlan.txt").read_text(encoding="utf8").splitlines()
    registry, assets = plan(lines, ROOT / "Content")
    with tempfile.TemporaryDirectory(dir=work, prefix="cook_") as sandbox:
        dst = Path(sandbox)
        stage_project(dst, spec, registry, assets)
        run([engine / "Build/BatchFiles/RunUAT.bat", "BuildCookRun", "-project=" + str(dst / PROJECT),
             "-noP4", "-platform=Win64", "-clientconfig=Development", "-unattended", "-utf8output",
             "-skipbuildeditor", "-cook", "-map=/Engine/Maps/Entry", "-stage", "-pak", "-nodebuginfo",
             "-archive", "-archivedirectory=" + str(output)], logs / "cook.log")
    game = output / "Windows"
    paks = game / "RTSmachine/Content/Paks"
    listing = ""
    for container in sorted([*paks.glob("*.utoc"), *paks.glob("*.pak")]):
        if container.name == "global.utoc":
            continue
        log = logs / (container.name + ".log")
        run([binaries / "UnrealPak.exe", container, "-List"], log)
        listing += log.read_text(encoding="utf8", errors="replace")
    audit(listing, assets, [f.name for f in game.rglob("*.rts")], spec["scripts"])
    report = dict(spec, registry=registry, packages=sorted(assets))
    (game / "Package.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf8")
    return report


def checkpoint(saved, loaded=None):
    def single(pattern, text):
        hits = re.findall(pattern, text)
        if len(hits) != 1:
            raise ValueError(f"Expected one match for {pattern}, got {hits}")
        return hits[0]

    start = single(r"RTS history recording tick=(\d+)\b", saved)
    state = r"tick=(\d+) hash=([0-9A-F]{16})\b"
    expected = single("RTS saved slot=shared " + state, saved)
    if int(expected[0]) != int(start) + 1:
        raise ValueError("Expected one simulation step before saving")
    if loaded is not None:
        restored = single("RTS loaded slot=shared " + state, loaded)
        replay = single(r"RTS history verified tick=(\d+) inputs=0 hash=([0-9A-F]{16})\b", loaded)
        if restored != expected or replay != expected:
            raise ValueError(f"Save {expected}, restore {restored} and replay {replay} disagree")


def smoke(game, report, shared, logs, load, volume):
    profile = report["profile"].lower()
    log = logs / (profile + ("-load.log" if load else "-save.log"))
    commands = ("RTSPause,RTSLoad Shared,RTSHistoryVerifyFile Shared,RTSAudio" if load else
                f"RTSPause,RTSHistoryStart,RTSStep,RTSHistoryStop,RTSHistorySave Shared,RTSSave Shared,RTSVolume Master {volume}")
    exe = game / "RTSmachine/Binaries/Win64/RTSmachine.exe"
    if not (game / "RTSmachine.exe").is_file():
        raise ValueError("Missing launch executable")
    run([exe, "-UserDir=" + str(shared), "-abslog=" + str(log), "-NullRHI", "-NoSound", "-Unattended",
         "-NoSplash", "-NoP4", "-seconds=8", "-ExecCmds=" + commands], log.with_suffix(".stdout"), 120)
    text = log.read_text(encoding="utf8", errors="replace")
    root = report["manifest"]
    markers = [f"RTS package root={root} profile=game_{profile} registry={report['registry']}",
               f"RTS manifest id={root} game=", f"Master={volume}"]
    if load:
        checkpoint((logs / (profile + "-save.log")).read_text(encoding="utf8", errors="replace"), text)
    else:
        checkpoint(text)
        markers.append("RTS history saved slot=shared")
    for marker in markers:
        if marker not in text:
            raise ValueError(f"{log} missing {marker}")
    if re.search(r": Error:|Fatal error:|Assertion failed|Ensure condition failed", text):
        raise ValueError(f"Runtime errors in {log}")
    folder = shared / "Saved/Profiles" / ("game_" + profile)
    for rel in ("SaveGames/Matches/slot_shared.rtsg", "CommandHistory/history_shared.rtsh"):
        if not (folder / rel).stat().st_size:
            raise ValueError("Empty profile file " + rel)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("names", nargs="+")
    parser.add_argument("--skip-build", action="store_true", help="Reuse current editor and game binaries")
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("Independent package builds currently target Win64")
    if any(not ID.fullmatch(name) for name in args.names):
        parser.error("Use a definition name in Packages")
    build(args.names, args.skip_build)


def build(names, skip_build):
    if any(not ID.fullmatch(name) for name in names):
        raise ValueError("Invalid package name")
    specs = profiles(json.loads((ROOT / "Packages" / (name + ".json")).read_text()) for name in names)
    engine = Path(os.environ["UE_ROOT"]) / "Engine"
    base = ROOT / ".out/Independent"
    base.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(dir=base, prefix="run_"))
    print(work, flush=True)
    if not skip_build:
        for target in ("RTSmachineEditor", "RTSmachine"):
            run([engine / "Build/BatchFiles/Build.bat", target, "Win64", "Development",
                 "-Project=" + str(ROOT / PROJECT), "-WaitMutex"], work / (target + ".log"))
    results = {}
    for key, spec in specs.items():
        results[key] = cook(engine, spec, work, work / key)
    for load in (False, True):
        for index, (key, report) in enumerate(results.items()):
            with windows_firewall.stage(work / key / "Windows") as game:
                smoke(game, report, work / "shared", work, load, 20 + index % 70)
    print("Verified independent packages in", work)
    return work


if __name__ == "__main__":
    main()
