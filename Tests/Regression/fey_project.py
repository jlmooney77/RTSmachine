"""Those Infernal Fey launch and independent package acceptance."""
import json
import os
from pathlib import Path
import re
import sys

import independent
import phase9
import reference_games
import windows_firewall

GAME = "ThoseInfernalFey"
SPEC = dict(schema=1, profile=GAME, manifest="TIFCore", scripts=["TIFPatrol"])
ASSETS = sorted(f"/Game/{family}/{GAME}/{name}" for family, name in (
    ("Manifests", "TIFCore"), ("Games", GAME), ("EntityCatalogs", "TIFOpening"), ("Entities", "TIFTrustee"),
    ("Animations", "TrusteeMotion"), ("Models", "SM_Trustee"), ("Models", "M_Facet")))


def patrol(text):
    for marker in ("RTS manifest id=TIFCore game=ThoseInfernalFey entry=ProvingGround",
                   "RTS systems combat=0 abilities=0 ai=0", "Running script TIFPatrol",
                   "Script complete", "K1001 XYZ (520.000, 0.000, 0.000)"):
        if marker not in text:
            raise ValueError("Missing " + marker)
    roots = re.findall(r"RTS registry root=TIFCore id=([a-fA-F0-9]{32})\b", text)
    states = re.findall(r"RTS state tick=(\d+) hash=([A-F0-9]{16})\b", text)
    if len(roots) != 1 or len(states) != 1 or states[0][0] != "23" or re.search(
            r": Error:|Fatal error:|Assertion failed|Ensure condition failed|Order 1: Rejected", text):
        raise ValueError(f"Invalid patrol {roots} {states}")
    return dict(registry=roots[0], hash=states[0][1])


def launch(args, out, role, commands):
    log = out / (role + ".log")
    independent.run([*args, "-UserDir=" + str(out / "user"), "-abslog=" + str(log), "-NullRHI",
                     "-NoSound", "-NoSplash", "-NoP4", "-Unattended", "-seconds=9",
                     "-ExecCmds=" + commands], log.with_suffix(".stdout"), 240)
    return log.read_text(encoding="utf8", errors="replace")


def silhouette(path):
    from PIL import Image
    with Image.open(path) as png:
        if png.format != "PNG" or png.size != (1280, 720):
            raise ValueError("Expected a 1280 x 720 Trustee comparison")
        frame = png.convert("RGB")
    # Exclude ground chevrons and HUD. Require a broad, detailed body and its own cap band.
    for left, local in ((370, False), (670, True)):
        body = frame.crop((left, 250, left + 220, 455))
        bounds = body.convert("L").point(lambda v: 255 if v > 30 else 0).getbbox()
        if not bounds or not (125 <= bounds[2]-bounds[0] <= 190 and 100 <= bounds[3]-bounds[1] <= 160):
            raise ValueError(f"Trustee silhouette out of scale: {bounds}")
        pixels = body.getcolors(220*205)
        leather = sum(n for n, (r,g,b) in pixels if r > g > b and r-b > 25 and r < 239)
        band = sum(n for n, (r,g,b) in pixels if
                   (min(g,b)-r > 45 and g > 165 if local else r > 215 and g > 145 and g-b > 70))
        if leather < 600 or band < 120:
            raise ValueError(f"Incorrect Trustee paint or player color: {local=} {leather=} {band=}")


def render(args, out):
    commands = ("RTSHUD,RTSLabels,RTSGrid,RTSPause,RTSSpawnEnemy 1001 130 320 0,RTSStep,"
                "RTSSelect 1,RTSAnimation 1,RTSOrderAt Travel 520 0 0,RTSStep,RTSStep,RTSStep,"
                "RTSStep,RTSStep,RTSAnimation 1,RTSSelection,RTSPosition 1,RTSFocus 130 160 75,"
                "RTSCameraShot 12 -175 -48 1000 58")
    # A cold shader cache can leave the paint black on the first capture.
    for attempt in range(2):
        user = out / f"art-{attempt}"
        log = user.with_suffix(".log")
        independent.run([*args, "-UserDir=" + str(user), "-abslog=" + str(log), "-NoSound",
                         "-NoSplash", "-NoP4", "-Unattended", "-seconds=12", "-RenderOffscreen", "-dx11",
                         "-windowed", "-ForceRes", "-ResX=1280", "-ResY=720", "-RTSVisualSmoke",
                         "-ExecCmds=" + commands], log.with_suffix(".stdout"), 300)
        text = log.read_text(encoding="utf8", errors="replace")
        for marker in ("Selected 1 #1", "Animation #1 TrusteeMotion state=Idle",
                       "Animation #1 TrusteeMotion state=Move age=4 offset=4.85",
                       "#1 P1 K1001 XYZ (130.000, 0.000, 0.000)"):
            if marker not in text:
                raise ValueError(f"Missing {marker} in {log}")
        if re.search(r": Error:|Fatal error:|Assertion failed|Ensure condition failed|Failed to compile Material", text):
            raise ValueError(f"Render failed in {log}")
        files = list((user / "Saved/Screenshots").glob("*/*.png"))
        if len(files) != 1:
            raise ValueError(f"Expected one Trustee capture under {user}, got {files}")
        capture = files[0]
        try:
            silhouette(capture)
        except ValueError:
            if attempt:
                raise
            continue
        print("Verified Trustee player colors", capture, flush=True)
        return


def editor(out):
    automation = (out.parent / "quick-automation/output.txt").read_text(encoding="utf8", errors="replace")
    if not re.search(r"Test Completed\. Result=\{Success\}.*Path=\{RTS\.Game\.ThoseInfernalFey\.Launch\}", automation):
        raise ValueError("Missing native game launch test")
    if not re.search(r"Test Completed\. Result=\{Success\}.*Path=\{RTS\.Game\.ThoseInfernalFey\.Art\}", automation):
        raise ValueError("Missing Trustee art verification")
    args = [os.environ["RTS_EDITOR"], os.environ["RTS_PROJECT"]]
    flags = ["-game", "-NoAutoConnect",
             "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"]
    entry = "/Engine/Maps/Entry?RTSManifest="
    fey = [*args, entry + "TIFCore", *flags, "-ini:Game:[RTS.Package]:Profile=ThoseInfernalFey"]
    log = launch(fey, out, GAME, "RTSRun TIFPatrol,RTSStateHash,RTSSave Shared")
    result = patrol(log)
    if os.name == "nt":
        render(fey, out)
    slot = out / "user/Saved/Profiles/game_thoseinfernalfey/SaveGames/Matches/slot_shared.rtsg"
    if not slot.stat().st_size or "RTS saved slot=shared tick=23 hash=" + result["hash"] not in log:
        raise ValueError("Patrol save failed")
    courier = launch([*args, entry + "CourierKit", *flags], out, "Courier", "RTSRun CartRoute,RTSStateHash,RTSSave Shared")
    result["courier"] = reference_games.validate("Courier", courier)
    if "RTS saved slot=shared tick=23 hash=" + result["courier"] not in courier:
        raise ValueError("Courier save failed")
    restored = launch(fey, out, "reload", "RTSPause,RTSLoad Shared,RTSStateHash")
    for marker in ("RTS loaded slot=shared", "RTS state"):
        if marker + " tick=23 hash=" + result["hash"] not in restored:
            raise ValueError("Profile restore failed")
    return result


def receipt(report, registry):
    phase9.require_equal(GAME, report, dict(SPEC, registry=registry, packages=ASSETS))


def packages(out):
    expected = phase9.read(out.parent / "fey-editor/editor.json")
    work = independent.build([GAME, "Courier"], False)
    folder = work / GAME.lower() / "Windows"
    report = phase9.read(folder / "Package.json")
    receipt(report, expected["registry"])
    courier = phase9.read(work / "courier/Windows/Package.json")
    phase9.require_equal("Courier", courier, phase9.BASELINE["packages"]["Courier"])
    with windows_firewall.stage(folder) as game:
        result = patrol(launch([game / "RTSmachine.exe"], out, GAME, "RTSRun TIFPatrol,RTSStateHash"))
        render([game / "RTSmachine.exe"], out)
    result["courier"] = reference_games.play("Courier", "package", work, out)
    phase9.require_equal("Editor and package", result, expected)
    result["archive"] = str(work)
    result["rejected"] = {GAME: phase9.probe(work, out, "Courier", GAME, report),
                          "Courier": phase9.probe(work, out, GAME, "Courier", courier)}
    return result


if __name__ == "__main__":
    folder = Path(os.environ["RTS_CASE_DIR"])
    stage = sys.argv[1]
    data = {"editor": editor, "packages": packages}[stage](folder)
    (folder / (stage + ".json")).write_text(json.dumps(data, indent=2) + "\n", encoding="utf8")
    print(data)
