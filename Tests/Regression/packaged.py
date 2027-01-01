"""Exercise Development archives and share campaign scenarios with editor games."""
import ipaddress
import os
from pathlib import Path
import plistlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time

import desktop
import windows_firewall

EXAMPLES = ("IndustrialExpansion", "HoldTheLine", "OperationNorthernPass", "FinalStand", "ReliefColumn", "AlliedRelief", "SignalGate", "GateRun", "SupplyLine", "Construct", "CancelBuild", "Factory", "Produce", "BlockedExit", "Health", "FactoryLoss", "Combat", "CeaseFire", "Victory", "Draw", "Opening", "Reference", "Delivery", "Unload", "Harvest", "MovementTest", "PreciseMove", "SnapshotTest", "Square", "TickTrace", "BorderClash", "ArmsRace", "FieldTrials", "AbilityTrials", "StatusTrials", "TreatyTrials", "ScoutWatch", "SilentWatch", "RidgeControl", "TwinWells", "SkyPass", "StormFront", "LinePass", "WedgePass", "GuardPost", "RiverPatrol", "FirstStrike", "TwinSpear", "FortressDuel", "LastForce", "RidgeCrown", "SummitOpening", "Effects", "FieldOrders", "RuleTrial")
REFERENCE_GAMES = {"PolarField": ("Glacier", "SectorMap"), "CinderField": ("Ember", "SurveyMap")}
ASSETS = "RTS package assets loaded: Cube Cylinder Tint"
FAILURES = ("Fatal error:", "Assertion failed:", "Ensure condition failed", ": Error:",
            "BroadcastNetworkFailure", "RTS preview mesh or tint unavailable")


def validate_archive(folder, platform="Windows"):
    launcher, project = desktop.archive(folder, platform)
    files = [launcher]
    if platform == "Windows":
        files.append(project / "Binaries/Win64/RTSmachine.exe")
    elif platform == "Linux":
        files.append(project / "Binaries/Linux/RTSmachine")
    files.extend(project / "Scripts" / (name + ".rts") for name in EXAMPLES)
    for path in files:
        if not path.is_file() or not path.stat().st_size:
            raise ValueError(f"Missing or empty package file: {path}")
    if not any(p.stat().st_size for p in (project / "Content/Paks").glob("*.pak")):
        raise ValueError("Missing cooked game pak")
    if platform != "Windows" and not os.access(launcher, os.X_OK):
        raise ValueError(f"Launcher lacks execute permission: {launcher}")
    return launcher


def validate_capture(folder, platform="Windows"):
    for path in folder.glob(f"Saved/Screenshots/{platform}/*.png"):
        with path.open("rb") as stream:
            header = stream.read(24)
        if (header[:16] == b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" and
                len(header) == 24 and struct.unpack(">II", header[16:]) == (1600, 900)):
            return
    raise ValueError(f"Missing 1600 x 900 PNG under {folder}")


def check_interface(trace, entry):
    common = ["RTS interface controller row="]
    if entry == "Exchange":
        validate_log(trace, common + ["resources=15 page=5 lastCost=15 order=Recruit Surveyor enabled=1",
                                     "label=Recruit Surveyor", "RTS HUD action=Train unit=1",
                                     "Production completed | Ore 499/1000", "Ink 485/1000"])
    else:
        validate_log(trace, common + ["order=Recruit Field Rig enabled=0 hint=Requires rule licensed"])
        if "RTS HUD action=Train" in trace or "Production reserved" in trace:
            raise ValueError("Locked controller action reached production")


def check_planner(trace, profile):
    decisions = re.findall(rf"AI East={profile} decisions=(\d+) moves=(\d+) attacks=(\d+) rejected=(\d+)", trace)
    if (len(decisions) != 2 or decisions[0][0] != "2" or decisions[0][2:] != ("0", "0")
            or decisions[1][0] != "40" or int(decisions[1][1]) < 1 or decisions[1][3] != "0"):
        raise ValueError(f"{profile}: unexpected decisions, premature attack or rejected order {decisions}")
    if profile == "Prospector":
        economy = re.findall(r"Strategy East=Prospector .*?training=(\d+) gathers=(\d+)", trace)
        if len(economy) != 2 or economy[0][0] != "0" or not all(map(int, economy[1])):
            raise ValueError(f"Invalid Crystal opening {economy}")
    elif int(decisions[1][2]) == 0:
        raise ValueError("Patrol never engaged")


def validate_log(text, markers):
    for line in text.splitlines():
        if any(token in line for token in FAILURES):
            raise ValueError(line)
    for marker in markers:
        if marker not in text:
            raise ValueError(f"Missing game evidence: {marker}")


def faction_checks(launch, check, video):
    game = launch("factions", *video, "-seconds=10", "-RTSPractice", "-RTSStrategy=BorderClash",
                  "-ExecCmds=RTSPause,RTSStep,RTSFactions,RTSFactionValidate Fey,RTSRun BorderClash")
    check("factions", game, [ASSETS, "Faction available: Reference", "Faction validation passed: Fey",
                             "Faction assigned seat=West id=Fey", "Faction assigned seat=East id=Infernal",
                             "Faction seat=West id=Fey", "Restricted   #2", "Started   #17", "Script complete"])


def verify_chain(host, client):
    """Require the same ordered three results and fresh playback IDs across travel."""
    validate_log(host, ["Campaign opening seat=West metal=220 energy=90",
                        "Campaign opening seat=East metal=320 energy=115"])
    validate_log(client, ["Campaign decision requires host authority"])
    missions = ["LastScout", "CrossingGuard", "RidgeGuard"]
    if re.findall(r"Campaign server travel target=(\w+)", host) != missions[1:]:
        raise ValueError("Expected exactly two server travels via CrossingGuard")
    tokens = re.findall(r"Shared opening authority token=(\w+) players=2", host)
    if len(set(tokens)) != 3 or len(tokens) != 3:
        raise ValueError("Expected three distinct shared openings")
    owners = set()
    for seat in ("West", "East"):
        ids = re.findall(rf"Mission human slot={seat} player=(\d+)", host)
        if len(ids) != 3 or len(set(ids)) != 1 or ids[0] in owners:
            raise ValueError(f"Seat not retained: {seat}")
        owners.add(ids[0])
        if host.count(f"Campaign opening seat={seat} ") != 2:
            raise ValueError(f"Incorrect grant count for {seat}")
        validate_log(host, [f"Campaign opening seat={seat} metal=620 energy=290"])
    results = []
    for text, prefix, result in [(host, "", "Victory"), (client, "Remote ", "Defeat")]:
        validate_log(text, ["Decision mission=LastScout options=2", "Dialogue cue=2 speaker=Command",
                            "Dialogue cue=1 speaker=Engineer", "Dialogue cue=1 speaker=Keeper",
                            "current=CrossingGuard results=1 choice=Crossing",
                            "current=RidgeGuard results=2"])
        if text.count("Decision mission=LastScout options=0 selected=Crossing next=CrossingGuard") != 1:
            raise ValueError("Missing or repeated crossing decision")
        ends = re.findall(r"Shared opening end token=(\w+) state=(\w+)", text)
        if ends != [(token, "Completed") for token in tokens]:
            raise ValueError(f"Unexpected playback results: {ends}")
        for mission in missions:
            validate_log(text, [f"Briefing mission={mission} wait=0",
                                f"Debrief mission={mission} result={result} rule=EastLost"])
        final = re.findall(prefix + r"(Campaign id=SignalChain state=Completed entry=LastScout next=none "
                           r"rule=EastLost tick=\d+ winner=\d+ current=RidgeGuard results=3 choice=-)", text)
        if len(final) != 1:
            raise ValueError(f"Expected one completed SignalChain result on {result} peer")
        results.append(final[0])
    if results[0] != results[1] or client.count("Snapshot match") != 3:
        raise ValueError("Final campaign result or replicated snapshots disagree")


def campaign_integration(launch, check, read, video, port):
    host = launch("chain-host", "/Engine/Maps/Entry?listen", "-RTSCampaign=SignalChain",
                  "-NullRHI", f"-port={port}", "-MULTIHOME=127.0.0.1", "-seconds=90",
                  "-RTSTransitionSmoke", "-RTSDecisionSmoke")
    for _ in range(90):
        if "Mission waiting for players" in read("chain-host") or host.poll() is not None:
            break
        time.sleep(1)
    validate_log(read("chain-host"), ["Mission waiting for players"])
    client = launch("chain-client", f"127.0.0.1:{port}", *video, "-seconds=45",
                    "-RTSOutcomeSmoke", "-RTSCampaignSmoke", "-RTSWaitForOpening")
    # Wait for both finite runs even if one log is incomplete.
    client.wait()
    host.wait()
    check("chain-client", client, ["Remote Campaign id=SignalChain state=Completed"])
    check("chain-host", host, ["Campaign id=SignalChain state=Completed"])
    verify_chain(read("chain-host"), read("chain-client"))
    print("SignalChain completed on both peers", flush=True)


def dawn_checks(launch, check, video):
    first = launch("dawn", *video, "-seconds=10", "-RTSCampaign=PassageOfDawn",
                   "-ExecCmds=RTSBeginMission,RTSRun FinalStand,RTSCampaignSave Test,RTSCampaignChoose Defend,RTSCampaignNext")
    check("dawn", first, ["Campaign saved slot=Test id=PassageOfDawn state=AwaitingChoice",
                          "current=HoldTheLine results=1 choice=Defend"])
    second = launch("dawn-resume", *video, "-seconds=12",
                    "-ExecCmds=RTSCampaignResume Test,RTSCampaignChoose Supply")
    check("dawn-resume", second, ["Resuming campaign slot=Test id=PassageOfDawn",
                                  "Campaign opening seat=West metal=950 energy=360",
                                  "current=IndustrialExpansion results=1 choice=Supply"])


def decision_checks(launch, check, video):
    commands = "RTSBeginMission,RTSRun FinalStand,RTSCampaignChoices"
    for role, suffix, marker in [
        ("decision", "", "Campaign option Defend"),
        ("chosen", ",RTSCampaignChoose Supply", "selected=Supply next=IndustrialExpansion"),
    ]:
        game = launch(role, *video, "-seconds=9", "-RTSCampaign=Crossroads", "-ExecCmds=" + commands + suffix)
        check(role, game, [ASSETS, "state=AwaitingChoice", "Campaign option Supply", marker])


def briefing_checks(launch, check, video):
    game = launch("briefing", *video, "-seconds=9", "-RTSCampaign=FrontierOrders", "-ExecCmds=RTSStats")
    check("briefing", game, [ASSETS, "Briefing mission=FinalStand wait=1", "Paused | "])
    game = launch("debrief", *video, "-seconds=9", "-RTSCampaign=FrontierOrders",
                  "-ExecCmds=RTSBeginMission,RTSRun FinalStand,RTSDebrief")
    check("debrief", game, [ASSETS, "Mission underway FinalStand",
                            "Debrief mission=FinalStand result=Victory rule=Captured tick=",
                            "campaign=BetweenMissions next=IndustrialExpansion"])


def dialogue_checks(launch, check, video):
    for role, args, markers in [
        ("dialogue", [], ["Sequencer playing id=Approach", "Dialogue cue=1 speaker=Scout",
                          "Dialogue gap", "Dialogue cue=2 speaker=Command", "Sequencer release state=Completed"]),
        ("dialogue-travel", ["-ExecCmds=RTSRun FinalStand,RTSCampaignNext"],
         ["Sequencer release state=Interrupted", "current=IndustrialExpansion results=1",
          "Dialogue cue=1 speaker=Engineer", "Dialogue cue=2 speaker=Command"])]:
        process = launch(role, *video, "-seconds=13", "-RTSCampaign=CheckpointRadio", *args)
        check(role, process, [ASSETS, *markers, "Dialogue cleared", "Camera shot released"])


def sequencer_checks(launch, check, video):
    film = launch("sequencer", *video, "-seconds=13", "-RTSCampaign=HighApproach")
    check("sequencer", film, [ASSETS, "Sequencer playing id=Approach", "Sequencer camera moved",
                              "Sequencer release state=Completed", "Camera shot released"])
    fallback = launch("fallback", *video, "-seconds=10", "-RTSCampaign=SafeLanding")
    check("fallback", fallback, [ASSETS, "Sequencer fallback id=MissingApproach",
                                "Cinematic state=Completed shot=2/2", "Camera shot released"])


def standalone_checks(launch, check, video):
    game = launch("standalone", *video, "-seconds=7",
                  "-ExecCmds=RTSPause,RTSStep,RTSRun PreciseMove")
    check("standalone", game, [ASSETS, "XYZ (25.000, 0.000, 0.000)",
                               "XYZ (50.000, 0.000, 0.000)", "#1 idle", "Script complete"])

    mission = launch("mission", *video, "-seconds=7", "-RTSMission=FieldSurvey",
                     "-ExecCmds=RTSPause,RTSStep,RTSMissions,RTSMissionStatus,RTSMissionValidate,RTSPosition 1")
    check("mission", mission, [ASSETS, "Mission asset id=BorderPatrol ",
                               "Mission status id=FieldSurvey tick=1 slots=1/1",
                               "Mission validation passed", "K3 XYZ (0.000, 0.000, 0.000)"])

    campaign = launch("campaign", *video, "-seconds=9", "-RTSCampaign=TrainingCampaign",
                      "-ExecCmds=RTSCampaigns,RTSCampaignValidate NorthernFront,RTSRun FinalStand")
    check("campaign", campaign, [ASSETS, "Campaign asset id=BorderCommand ",
                                 "Campaign validation passed: NorthernFront",
                                 "Campaign id=TrainingCampaign state=Completed entry=FinalStand next=none rule=Captured"])

    sequencer_checks(launch, check, video)
    dialogue_checks(launch, check, video)
    briefing_checks(launch, check, video)
    decision_checks(launch, check, video)

    fork = launch("branch", *video, "-seconds=12", "-RTSCampaign=ForkedPass",
                  "-ExecCmds=RTSCampaignValidate FactoryRelief,RTSRun FinalStand,RTSCampaignNext")
    check("branch", fork, ["Campaign validation passed: FactoryRelief",
                           "next=OperationNorthernPass rule=Captured",
                           "RTS mission initialized id=OperationNorthernPass ",
                           "current=OperationNorthernPass results=1"])

    save = launch("checkpoint", *video, "-seconds=9", "-RTSCampaign=CheckpointTrail",
                  "-ExecCmds=RTSCampaignValidate ReliefWatch,RTSRun FinalStand,RTSCampaignSave Test")
    check("checkpoint", save, ["Campaign validation passed: ReliefWatch",
                               "Campaign saved slot=Test id=CheckpointTrail state=BetweenMissions"])
    resume = launch("resume", *video, "-seconds=12", "-ExecCmds=RTSCampaignResume Test")
    check("resume", resume, ["Resuming campaign slot=Test id=CheckpointTrail",
                             "current=IndustrialExpansion results=1"])

    convoy = launch("convoy", *video, "-seconds=12", "-RTSCampaign=SupplyConvoy",
                    "-ExecCmds=RTSCampaignValidate BorderRelay,RTSRun FinalStand,RTSCampaignNext")
    check("convoy", convoy, ["Campaign validation passed: BorderRelay",
                             "Campaign opening seat=West metal=950 energy=360",
                             "Base online | Metal 950/2000 (0 held) | Energy 360/1000 (0 held)",
                             "current=IndustrialExpansion results=1"])

    roster = launch("roster", *video, "-seconds=7", "-RTSMission=Frontier",
                    "-ExecCmds=RTSPause,RTSMissions,RTSMissionRoster,RTSMissionValidate,RTSCamera")
    check("roster", roster, [ASSETS, "Mission asset id=TwinBases ", "Mission deployed entities=19",
                             "Mission validation passed", "Mission binding eastfactory #17",
                             "Metal 800/2000 (0 held)", "Focus 20.0 -1750.0 0.0"])

    state = launch("state", *video, "-seconds=7", "-RTSMission=WatchPost",
                   "-ExecCmds=RTSPause,RTSMissions,RTSAddVariable Supplies 2,RTSStartTimer Countdown 1,RTSStep,RTSTimer Countdown")
    check("state", state, [ASSETS, "Mission asset id=SignalRelay ", "Mission variable Supplies=12",
                           "Mission expiration id=Countdown tick=2 count=1",
                           "Mission timer Countdown expired remaining=0 period=1 fires=1"])

    for mission_id, duration, rule, evidence in (
            ("IndustrialExpansion", 30, "IndustryOnline", "Mission objective Recruit completed 1/1"),
            ("HoldTheLine", 38, "LineHeld", "Mission trigger Assault fired tick=1"),
            ("OperationNorthernPass", 18, "PassSecured", "Mission trigger Extraction fired tick=")):
        process = launch(mission_id, *video, f"-seconds={duration}", f"-RTSMission={mission_id}",
                         f"-ExecCmds=RTSPause,RTSMissionValidate,RTSRun {mission_id}")
        check(mission_id, process, [ASSETS, "Mission validation passed", "Script complete",
                                    evidence, "Victory | Match ended", "rule=" + rule])

    for index, (rule, order, duration) in enumerate((
            ("IndustryOnline", "Gather", 40), ("LineHeld", "Attack", 44), ("PassSecured", "Move", 25)), 1):
        role = f"pad-{index}"
        game = launch(role, *video, f"-RTSPadTest={index}", f"-seconds={duration}")
        markers = [ASSETS, "Gamepad mission ", "Gamepad order " + order,
                   "Victory | Match ended", "rule=" + rule]
        if index == 1:
            markers.append("Gamepad remap verified")
        check(role, game, markers)

    authoring = launch("authoring", *video, "-seconds=14", "-RTSMission=FoundryRush",
                       "-ExecCmds=RTSPause,RTSMissions,RTSMissionValidate,RTSSelect 1,RTSBuild 4 500 0 0,RTSResume")
    check("authoring", authoring, [ASSETS, "Mission asset id=FoundryLesson ", "Mission validation passed",
                                   "Mission objective Factory1 completed 1/1", "Mission notice Objective complete.",
                                   "Victory | Match ended", "rule=FactoryOnline"])

    view = launch("mission-view", *video, "-seconds=9", "-RTSMission=Waypoints",
                  "-RTSMissionViewSmoke", "-ExecCmds=RTSPause,RTSMissions")
    check("mission-view", view, [ASSETS, "Mission asset id=SplitOrders ",
                                 "Mission view Waypoints PAUSED rows=4",
                                 "View row Stockpile Active  0/100 marker=1",
                                 "View row Workshop Locked  0/1 marker=0"])

    outcomes = launch("mission-outcomes", *video, "-seconds=8", "-RTSMission=FinalStand",
                      "-ExecCmds=RTSPause,RTSMissions,RTSRun FinalStand")
    check("mission-outcomes", outcomes, [ASSETS, "Mission asset id=LastScout ",
                                         "Victory | Match ended", "rule=Captured", "Script complete"])

    actions = launch("actions", *video, "-seconds=12", "-RTSMission=ReliefColumn",
                     "-ExecCmds=RTSPause,RTSMissions,RTSRun ReliefColumn")
    check("actions", actions, [ASSETS, "Mission asset id=BlockedPass ", "Mission asset id=AlliedRelief ",
                               "Mission notice Escort dispatched. Received 100 Metal.",
                               "Mission balance | Metal 600/2000", "Mission trigger Dispatch skipped",
                               "K5 XYZ (400.000, 1000.000, 0.000)", "Script complete"])

    triggers = launch("triggers", *video, "-seconds=7", "-RTSMission=SignalGate",
                      "-ExecCmds=RTSPause,RTSMissions,RTSRun SignalGate,RTSTriggers,RTSVariable Score")
    check("triggers", triggers, [ASSETS, "Mission asset id=PulseChain ", "Script complete",
                                 "Mission trigger Bonus scheduled tick=2 due=5",
                                 "Mission trigger Bonus fired tick=5", "Mission variable Score=12"])

    regions = launch("regions", *video, "-seconds=7", "-RTSMission=GateRun",
                     "-ExecCmds=RTSPause,RTSMissions,RTSRun GateRun,RTSRegions")
    check("regions", regions, [ASSETS, "Mission asset id=HighPass ", "Script complete",
                               "Mission crossing Beam enter entity=1 tick=2 cause=travel",
                               "Mission crossing Beam exit entity=1 tick=2 cause=travel",
                               "Mission region Overlook occupants=1 entries=2 exits=1 #1"])

    goals = launch("objectives", *video, "-seconds=32", "-RTSMission=SupplyLine",
                   "-ExecCmds=RTSPause,RTSMissions,RTSRun SupplyLine")
    check("objectives", goals, [ASSETS, "Mission asset id=RushOrder ", "Script complete",
                               "Mission objective Stockpile completed 100/100",
                               "Mission objective Workshop completed 1/1",
                               "Mission objective Recruit completed 1/1"])


def peer_address(value):
    ip = ipaddress.IPv4Address(value)
    networks = ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")
    if not ip.is_loopback and not any(ip in ipaddress.ip_network(n) for n in networks):
        raise ValueError("Set RTS_HOST_IP to the listen host's private LAN IPv4 address")
    return str(ip)


def main(mode="package"):
    address = peer_address(os.environ.get("RTS_HOST_IP", "")) if mode not in ("integration-editor", "integration-package", "package", "sequencer", "dialogue", "briefing", "decisions", "shared-playback", "campaign-integration", "editor-chain", "editor-dawn", "factions", "research", "upgrades", "abilities", "status-effects", "diplomacy", "visibility", "intelligence", "territory", "navigation", "formations", "ai-framework", "strategic-ai", "game-modes", "game-definitions", "strategy-ui", "strategy-integration", "runtime") else "127.0.0.1"
    folder = Path(os.environ.get("RTS_ARCHIVE") or ".out/Packages").resolve() / desktop.HOST
    editor = mode in ("editor-chain", "editor-dawn", "integration-editor")
    if editor:
        folder = Path.cwd()
        launcher = Path(os.environ["RTS_EDITOR"]).resolve()
    else:
        launcher = validate_archive(folder, desktop.HOST)
    logs = Path(os.environ["RTS_CASE_DIR"]).resolve()
    port = int(os.environ.get("RTS_TEST_PORT", "17860"))
    if not 1 <= port <= 65535:
        raise ValueError("Invalid RTS_TEST_PORT")
    print(f"Testing {launcher}", flush=True)

    if desktop.HOST == "Mac" and not editor:
        with (launcher.parent.parent / "Info.plist").open("rb") as stream:
            bundle_id = plistlib.load(stream)["CFBundleIdentifier"]
        container = Path.home() / "Library/Containers" / bundle_id / "Data/tmp"
        container.mkdir(parents=True, exist_ok=True)
        # Sandboxed apps can write to their own container. Copy the resulting
        # logs and captures back to the regression report directory.
        with tempfile.TemporaryDirectory(prefix="RTSRegression-", dir=container) as temporary:
            runtime = Path(temporary)
            try:
                run_checks(mode, folder, launcher, logs, runtime, address, port)
            finally:
                for path in runtime.glob("*.log"):
                    shutil.copy2(path, logs / path.name)
                for path in runtime.glob("*/Saved/Screenshots/**/*.png"):
                    destination = logs / path.relative_to(runtime)
                    destination.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(path, destination)
    elif desktop.HOST == "Windows" and not editor:
        with windows_firewall.stage(folder, lan=mode == "lan-host", port=port) as staged:
            run_checks(mode, staged, staged / launcher.name, logs, logs, address, port)
    else:
        run_checks(mode, folder, launcher, logs, logs, address, port)


def run_checks(mode, folder, launcher, logs, runtime, address, port):

    editor = mode in ("editor-chain", "editor-dawn", "integration-editor")

    def read(role):
        path = runtime / (role + ".log")
        return path.read_text(encoding="utf-8", errors="replace") if path.exists() else ""

    def launch(role, *args):
        profile = runtime / role
        profile.mkdir(parents=True, exist_ok=True)
        if role in ("resume", "dawn-resume"):
            # Copy just the slot into a fresh profile so screenshots and logs stay independent.
            slot = Path("Saved/SaveGames/Campaigns/slot_test.rts")
            (profile / slot.parent).mkdir(parents=True, exist_ok=True)
            shutil.copyfile(runtime / ("checkpoint" if role == "resume" else "dawn") / slot, profile / slot)
        if editor:
            args = (os.environ["RTS_PROJECT"], *args, "-game", "-NoAutoConnect",
                    "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
        return subprocess.Popen([str(launcher), *args, "-NoSound", "-NoSplash", "-Unattended",
                                 "-NoP4", "-NoPause", "-RTSPackageSmoke",
                                 f"-UserDir={runtime / role}", f"-abslog={runtime / (role + '.log')}"],
                                cwd=folder, stdout=subprocess.DEVNULL if desktop.HOST == "Mac" else None)

    def check(role, process, markers):
        if process.wait() != 0:
            raise RuntimeError(f"{role} exited with {process.returncode}")
        validate_log(read(role), markers)
        if not editor and role not in ("host", "shared-host", "chain-host"):
            validate_capture(runtime / role, desktop.HOST)
        print(f"{role} passed", flush=True)

    video = ["-windowed", "-ForceRes", "-ResX=1600", "-ResY=900",
             "-RTSVisualSmoke"]
    if desktop.HOST != "Mac":
        video.append("-RenderOffscreen")
    if desktop.HOST == "Windows":
        video.append("-dx11")
    if mode in ("integration-editor", "integration-package"):
        target = "editor" if editor else "package"
        if desktop.HOST != "Windows" and os.getenv("RTS_ARCHITECTURE_PROBE") == "1":
            # Independent cooks are Win64 only. Exercise the same manifests in the native library.
            import reference_games
            for name, (manifest, _, _, script, _, _) in reference_games.CASES.items():
                role = f"{target}-Reference-{name}"
                process = launch(role, "/Engine/Maps/Entry?RTSManifest=" + manifest, "-NullRHI",
                                 "-seconds=9", f"-ExecCmds=RTSRun {script},RTSStateHash")
                if process.wait() != 0:
                    raise RuntimeError(f"{role} exited with {process.returncode}")
                reference_games.validate(name, read(role))
        for game in REFERENCE_GAMES:
            legacy = "/Engine/Maps/Entry?RTSGame=" + game
            manifest = "ReferenceCore" if game == "PolarField" else "ReferencePair"
            url = "/Engine/Maps/Entry?RTSManifest=" + manifest
            if game == "CinderField":
                url += "?RTSEntry=Patrol"
            role = f"{target}-{game}-Patrol"
            probe = os.getenv("RTS_ARCHITECTURE_PROBE") == "1"
            flags = ["-seconds=21", "-RTSTacticalSmoke", "-RTSPatrolTiming"]
            if probe:
                flags.append("-RTSNoticeProbe")
            process = launch(role, url, *video, *flags)
            check(role, process, ["RTS Patrol timing", "rule=PassSecured",
                                  f"RTS manifest id={manifest} game={game} entry=Patrol"])
            if probe:
                control = role + "-control"
                args = [arg for arg in video if arg != "-RTSVisualSmoke"]
                process = launch(control, legacy, *args, *flags)
                if process.wait() != 0:
                    raise RuntimeError(f"{control} exited with {process.returncode}")
                validate_log(read(control), ["RTS Patrol timing", "rule=PassSecured"])
            role = f"{target}-{game}-Ridge"
            pack = "NorthPack" if game == "PolarField" else "SouthPack"
            url = f"/Engine/Maps/Entry?RTSManifest=AllianceKit?RTSGame={pack}.Arena?RTSEntry=Ridge"
            process = launch(role, url, "-NullRHI", "-seconds=8",
                             "-ExecCmds=RTSRun Effects,RTSStateHash,RTSStep,RTSStateHash")
            if process.wait() != 0:
                raise RuntimeError(f"{role} exited with {process.returncode}")
            validate_log(read(role), ["Script complete", "RTS state tick=23",
                                      f"RTS manifest id=AllianceKit game={game} entry=Ridge"])
        role = target + "-QuietWorkshop"
        process = launch(role, "/Engine/Maps/Entry?RTSManifest=QuietWorkshop", "-NullRHI", "-seconds=8",
                         "-ExecCmds=RTSPause,RTSStep,RTSSpawnAt 102 -250 -1050 0,RTSSpawnEnemy 102 250 -1050 0,"
                         "RTSStep,RTSSelect 2,RTSAttack 3,RTSDamage 3 20,RTSCast Shot 3,RTSStep,RTSHealth 3,"
                         "RTSCombat,RTSSnapshotCheck,RTSSave Quiet,RTSStep,RTSLoad Quiet,RTSSelect 2,"
                         "RTSAttack 3,RTSStep,RTSCombat")
        if process.wait() != 0:
            raise RuntimeError(f"{role} exited with {process.returncode}")
        evidence = read(role)
        validate_log(evidence, ["RTS systems combat=0 abilities=0 ai=0", "Abilities disabled by manifest",
                                "Health #3 HP 90/90", "RTS snapshot verified schema=4 tick=3"])
        hashes = re.findall(r"RTS (?:saved|loaded) slot=quiet tick=3 hash=([0-9A-F]+)", evidence)
        if (len(hashes) != 2 or hashes[0] != hashes[1] or
                evidence.count("Combat disabled by manifest") != 3 or
                evidence.count("Combat #2 target=0 nextFireTick=0") != 2 or
                not re.search(r"RTS loaded slot=quiet.*?Order [0-9]+: Combat disabled by manifest", evidence, re.S)):
            raise ValueError(f"{role}: disabled combat or policy restore failed")
        role = f"{target}-ExtensionLab"
        process = launch(role, "/Engine/Maps/Entry?RTSManifest=ExtensionKit",
                         "-NullRHI", "-seconds=8", "-ExecCmds=RTSPause,RTSHistoryStart,RTSConvert 41,RTSStep,"
                         "RTSHistoryStop,RTSHistoryVerify,RTSStateHash,RTSSave Exchange,RTSStep,RTSLoad Exchange,"
                         "RTSStateHash,RTSSnapshotCheck,RTSResources")
        if process.wait() != 0:
            raise RuntimeError(f"{role} exited with {process.returncode}")
        validate_log(read(role), ["Trade 1 type -41: Converted | Ore 460/1000 (0 held) | Water 514/1000 (0 held)",
                                  "RTS history verified tick=1 inputs=1", "RTS saved slot=exchange tick=1",
                                  "RTS loaded slot=exchange tick=1", "RTS snapshot verified schema=33 tick=1"])
        if editor:
            role = "editor-ExtensionAbsent"
            process = launch(role, "/Engine/Maps/Entry?RTSManifest=ExtensionKit", "-DisablePlugins=RTSExchange",
                             "-NullRHI", "-seconds=7", "-ExecCmds=RTSPause,RTSConvert 41,RTSStep,RTSResources,RTSSnapshotCheck")
            if process.wait() != 0:
                raise RuntimeError(f"{role} exited with {process.returncode}")
            validate_log(read(role), ["Trade rejected: unavailable type, stale request or queue full | Ore 500/1000 (0 held) | Water 500/1000",
                                      "RTS snapshot verified schema=1 tick=1"])
        for entry in ("Exchange", "Research"):
            role = f"{target}-InterfaceLab-{entry}"
            process = launch(role, "/Engine/Maps/Entry?RTSManifest=InterfaceKit?RTSEntry=" + entry,
                             *video, "-RTSInterfaceSmoke", "-seconds=12")
            if process.wait() != 0:
                raise RuntimeError(f"{role} exited with {process.returncode}")
            check_interface(read(role), entry)
        for entry, profile in (("Harvest", "Prospector"), ("Patrol", "DeckPatrol")):
            role = f"{target}-PlannerLab-{entry}"
            process = launch(role, "/Engine/Maps/Entry?RTSManifest=PlannerKit?RTSEntry=" + entry,
                             "-NullRHI", "-seconds=9", "-ExecCmds=RTSRun PlannerTrial,RTSStateHash,"
                             "RTSSave Planner,RTSStep,RTSLoad Planner,RTSStateHash,RTSSnapshotCheck")
            if process.wait() != 0:
                raise RuntimeError(f"{role} exited with {process.returncode}")
            trace = read(role)
            validate_log(trace, [f"RTS scenario AI={profile} sight=1200", "Script complete",
                                 "RTS saved slot=planner tick=161", "RTS loaded slot=planner tick=161",
                                 "RTS snapshot verified schema=17 tick=161"])
            check_planner(trace, profile)
        for entry, mission, catalog, layout, first, second in (
            ("CrossSupply", "SupplyLine", "FieldOrders", "CrossDeck", (407, 0, -1500), (509, 400, -1500)),
            ("LongSupply", "SupplyLine", "FieldOrders", "LongDeck", (407, -2500, 0), (509, -2100, 0)),
            ("CrossRush", "RushOrder", "Workshop", "CrossDeck", (103, 0, -1500), (104, 400, -1500)),
            ("SplitWatch", "SplitOrders", "FieldOrders", "LongDeck", (407, -2500, 0), (407, 2500, 0)),
        ):
            role = f"{target}-ScenarioLab-{entry}"
            process = launch(role, "/Engine/Maps/Entry?RTSManifest=ScenarioKit?RTSEntry=" + entry,
                             "-NullRHI", "-seconds=7", "-ExecCmds=RTSPause,RTSMissionValidate,RTSPosition 1,"
                             "RTSPosition 2,RTSStateHash,RTSSave Route,RTSStep,RTSLoad Route,RTSStateHash,RTSSnapshotCheck")
            if process.wait() != 0:
                raise RuntimeError(f"{role} exited with {process.returncode}")
            trace = read(role)
            validate_log(trace, [f"RTS scenario entry={entry} mission={mission} catalog={catalog} map={layout}",
                                 "Mission validation passed", "RTS saved slot=route", "RTS loaded slot=route",
                                 "RTS snapshot verified"])
            for index, (key, x, y) in enumerate((first, second), 1):
                owner = 2147483646 if entry == "SplitWatch" and index == 2 else 1
                if f"#{index} P{owner} K{key} XYZ ({x:.3f}, {y:.3f}, 0.000)" not in trace:
                    raise ValueError(f"{role}: wrong placement for #{index}")
        role = target + "-RuleLab"
        process = launch(role, "/Engine/Maps/Entry?RTSManifest=RuleKit", "-NullRHI", "-seconds=8",
                         "-ExecCmds=RTSPause,RTSRun RuleTrial,RTSOutcome,RTSStateHash,RTSSnapshotCheck")
        if process.wait() != 0:
            raise RuntimeError(f"{role} exited with {process.returncode}")
        trial = read(role)
        validate_log(trial, ["Rule opening fail tick=1", "Research requires opening", "Production requires licensed",
                             "Rule opening pass tick=4", "Research completed permit", "Rule licensed pass tick=7",
                             "Production completed | Metal 425/2000", "Rule firstrig pass tick=15",
                             "Victory | Match ended winner=P1 tick=15 objective=301 rule=firstrig",
                             "RTS snapshot verified schema=9 tick=15", "Script complete"])
        order_hashes = []
        native = ("RTSSelect 1,RTSProduce," + "RTSStep," * 10 +
                  "RTSSelect 2,RTSMove 900 400 0,RTSStep,RTSStop,RTSStep,RTSPosition 2")
        for name, commands in (("native", native), ("script", "RTSRun FieldOrders")):
            role = f"{target}-OrderLab-{name}"
            process = launch(role, "/Engine/Maps/Entry?RTSManifest=OrderKit", "-NullRHI", "-seconds=8",
                             "-ExecCmds=RTSPause,RTSStep,RTSHistoryStart,RTSOrder Unknown,"
                             "RTSOrderOn Deploy 1,RTSOrder Advance," + commands +
                             ",RTSHistoryStop,RTSHistoryVerify,RTSStateHash")
            if process.wait() != 0:
                raise RuntimeError(f"{role} exited with {process.returncode}")
            trace = read(role)
            validate_log(trace, ["Unknown catalog order Unknown", "Wrong target for order Deploy",
                                 "Wrong target for order Advance", "Production completed | Metal 450/2000",
                                 "K407 XYZ", "RTS history verified tick=13 inputs=3"])
            if name == "script":
                validate_log(trace, ["Script complete", "Type 301 order RTSOrder Deploy -> Produce",
                                     "Type 407 order RTSOrderAt Advance X Y Z -> Move"])
                if "Type 407 order RTSOrder Deploy" in trace:
                    raise ValueError("Factory action listed for a worker")
            hashes = re.findall(r"RTS state tick=13 hash=([0-9A-F]{16})", trace)
            if len(hashes) != 1:
                raise ValueError(f"{role}: missing final state")
            order_hashes.append(hashes[0])
        if order_hashes[0] != order_hashes[1]:
            raise ValueError(f"{target}: native and scripted order states differ")
        role = target + "-AssemblyLab"
        process = launch(role, "/Engine/Maps/Entry?RTSManifest=AssemblyKit", "-NullRHI", "-seconds=9",
                         "-ExecCmds=RTSPause,RTSStep,RTSType 301,RTSType 407,RTSSelect 1,RTSProduce,"
                         + "RTSStep," * 10 + "RTSPosition 2,RTSStateHash,RTSSave Fleet,RTSStep,"
                         "RTSLoad Fleet,RTSStateHash,RTSSnapshotCheck")
        if process.wait() != 0:
            raise RuntimeError(f"{role} exited with {process.returncode}")
        trace = read(role)
        validate_log(trace, ["RTS catalog id=ComposedFleet types=4 starter=301",
                             "Type 301: Produce Attack TrainingTicks=8", "Product=407 Damage=9",
                             "Type 407: Move Gather Build Attack", "K407 XYZ", "RTS loaded slot=fleet",
                             "RTS snapshot verified"])
        states = re.findall(r"RTS state tick=([0-9]+) hash=([0-9A-F]{16})", trace)
        if len(states) != 2 or states[0] != states[1]:
            raise ValueError(f"{role}: composition restore mismatch {states}")
        if not editor:
            role = "package-Market15"
            process = launch(role, "/Engine/Maps/Entry?RTSManifest=ExchangeKit?RTSEntry=Market15",
                             "-NullRHI", "-seconds=8",
                             "-ExecCmds=RTSPause,RTSStep,RTSBuy 102,RTSStep,RTSSave Ledger,RTSStep,"
                             "RTSLoad Ledger,RTSCost 102,RTSRefund 102,RTSStep")
            if process.wait() != 0:
                raise RuntimeError(f"{role} exited with {process.returncode}")
            validate_log(read(role), ["RTS loaded slot=ledger tick=2", "Reserved=1 | Ore 499/1000 (1 held)",
                                      "Ink 485/1000 (15 held)", "Trade 2 type 102: Refunded",
                                      "Ink 500/1000 (0 held)"])
        return
    if mode in ("package", "runtime"):
        game = launch("runtime", *video, "-seconds=12", "-RTSPractice", "-RTSStrategy=SummitRush",
                      "-ExecCmds=RTSPause,RTSVersion,RTSCompatibility 1 5 1,RTSMatchInfo,RTSStep,"
                      "RTSSimulationInfo,RTSStateHash,RTSSnapshotCheck,RTSSave Package,RTSResume")
        check("runtime", game, [ASSETS, "RTS version simulation=1 protocol=5 content=1 wire=327937",
                                "RTS compatible", " owner=1 seat=West", "RTS phase=Paused tick=1 hz=20",
                                "RTS state tick=1 hash=", "RTS snapshot verified schema=1 tick=1 bytes=", "AI assigned East profile=Marshal"])
        slot = Path("Saved/SaveGames/Matches/slot_package.rtsg")
        target = runtime / "restore" / slot
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(runtime / "runtime" / slot, target)
        restored = launch("restore", *video, "-seconds=12", "-RTSPractice", "-RTSStrategy=SummitRush",
                          "-ExecCmds=RTSPause,RTSLoad Package,RTSHistoryStart,RTSStateHash,RTSStep,RTSHistoryVerify,RTSSimulationInfo,"
                          + "RTSStep," * 120 + "RTSHistoryStop,RTSReplay,RTSReplaySeek 61")
        check("restore", restored, ["RTS replay paused tick=61 range=1-122 speed=1.00 seat=West visible=",
                                    "RTS loaded slot=package tick=1 ", "RTS history verified tick=2 inputs=0 ",
                                    "RTS phase=Paused tick=2 hz=20"])
        expected = re.findall(r"RTS state tick=1 hash=([0-9A-F]{16})", read("runtime"))
        if len(expected) != 1 or expected != re.findall(r"RTS state tick=1 hash=([0-9A-F]{16})", read("restore")):
            raise RuntimeError("Restored practice state diverged")
        if mode == "runtime":
            return
    if mode in ("package", "strategy-integration"):
        for strategy, tick, hold, rule in (("SummitRush", 341, 100, "KingOfTheHill"),
                                           ("SummitSiege", 704, 0, "Stronghold")):
            game = launch(strategy, *video, "-seconds=50", "-RTSPractice", "-RTSStrategy=" + strategy,
                          f"-ExecCmds=RTSPause,RTSStep,RTSBalance {strategy},RTSRun SummitOpening")
            check(strategy, game, [ASSETS, "Script complete", "AI assigned East profile=Marshal",
                                   f"Balance {strategy} result=East tick={tick} research=101 capture=97 "
                                   f"assault=301 training=2 rejected=0 hold={hold} peak=20",
                                   f"Defeat | Match ended winner=P2147483647 tick={tick} objective=12 mode={rule}",
                                   *([" hold=100/100"] if hold else [])])
        if mode == "strategy-integration":
            return
    if mode in ("package", "game-definitions"):
        for name, marker in (("IronFront", "Strategy configured BastionWatch practice=1"),
                             ("NorthernExpedition", "Campaign id=NorthernFront state=Active entry=IndustrialExpansion")):
            game = launch(name, "/Engine/Maps/Entry?RTSGame=" + name, *video, "-seconds=14",
                          "-ExecCmds=RTSCampaignStatus" if name == "NorthernExpedition" else "-ExecCmds=RTSGames")
            check(name, game, [ASSETS, "RTS game selected id=" + name, marker])
        game = launch("FoundryLab", "/Engine/Maps/Entry?RTSGame=FoundryLab", *video, "-seconds=14",
                      "-ExecCmds=RTSPause,RTSStep,RTSSpawn 102,RTSSpawn 103,RTSSpawn 104,RTSSpawn 105,RTSStep,RTSVisuals,RTSAnimation 1,RTSAnimation 2")
        check("FoundryLab", game, [ASSETS, "RTS catalog id=Workshop types=5 starter=101", "Presented 5 entities",
                                   "Animation #1 FactoryMotion state=Rest", "Animation #2 ScoutMotion state=Idle"])
        game = launch("AtlasLab", "/Engine/Maps/Entry?RTSGame=AtlasLab", *video, "-seconds=14",
                      "-ExecCmds=RTSPause,RTSStep,RTSMap,RTSPosition 1,RTSVisuals")
        check("AtlasLab", game, [ASSETS, "RTS level=/Game/Levels/RelayDeck home=(0,-1350,0)",
                                 "#1 P1 K101 XYZ (0.000, -1500.000, 0.000)"])
        game = launch("TerrainLab", "/Engine/Maps/Entry?RTSGame=TerrainLab", *video, "-seconds=14",
                      "-ExecCmds=RTSPause,RTSStep,RTSTerrain 0 0,RTSTerrain 2500 -1000")
        check("TerrainLab", game, ["RTS terrain=HighRidge grid=20x20 barriers=1",
                                   "Terrain HighRidge height=550.0 walk=0 build=0",
                                   "Terrain HighRidge height=150.0 walk=1 build=0"])
        game = launch("EffectsLab", "/Engine/Maps/Entry?RTSGame=EffectsLab", *video, "-seconds=14",
                      "-ExecCmds=RTSPause,RTSStep,RTSDamage 1 15,RTSStep,RTSEffectStats,RTSEffects 0")
        check("EffectsLab", game, [ASSETS, "Effects enabled=1 active=1 fire=0 impact=1",
                                  "Effects enabled=0 active=0"])
        game = launch("NetworkPlay", "/Engine/Maps/Entry?RTSMenu=Library", *video, "-seconds=15",
                      "-RTSRoomSmoke", "-RTSRoomHost", "-MULTIHOME=127.0.0.1", f"-RTSRoomPort={port}")
        check("NetworkPlay", game, [f"RTS multiplayer host Arena port={port}", "RTS lobby P1"])
        game = launch("Settings", "/Engine/Maps/Entry?RTSGame=SurveyLab", *video, "-seconds=12",
                      "-RTSSettingsSmoke", "-ExecCmds=RTSSettings")
        check("Settings", game, [ASSETS, "RTS settings draft discarded", "RTS settings saved 1,75,0,0,0,2,1,1,150"])
        game = launch("TacticalMap", "/Engine/Maps/Entry?RTSGame=TacticalLab", *video, "-seconds=21", "-RTSTacticalSmoke")
        check("TacticalMap", game, [ASSETS, "RTS tactical SectorMap", "rule=PassSecured"])
        game = launch("CommandHUD", "/Engine/Maps/Entry?RTSGame=CommandLab", *video, "-seconds=40", "-RTSHUDSmoke")
        check("CommandHUD", game, [ASSETS, "RTS HUD ready id=FieldOrders", "RTS HUD action=Attack unit=1 target=4",
                                    "RTS HUD action=Attack unit=2 target=5", "RTS HUD finished locked=1 Victory",
                                    "rule=LineHeld"])
        game = launch("FrontEnd", "/Engine/Maps/Entry?RTSMenu=Showcase", *video, "-seconds=18", "-RTSMenuSmoke")
        check("FrontEnd", game, ["RTS library ready menu=Showcase games=3 game=AudioLab entry=Ridge",
                                 "RTS game selected id=AudioLab host=0", "RTS library resumed",
                                 "RTS library ready menu=Showcase games=3 game=AudioLab entry=Pass"])
        game = launch("AudioLab", "/Engine/Maps/Entry?RTSGame=AudioLab", *video, "-seconds=14",
                      "-ExecCmds=RTSPause,RTSStep,RTSDamage 1 15,RTSStep,RTSAudio")
        check("AudioLab", game, [ASSETS, "Audio routed fire=0 impact=1 heal=0 complete=0"])
        for theme in ("Glacier", "Ember"):
            name = theme + "Demo"
            game = launch(name, "/Engine/Maps/Entry?RTSGame=" + name, *video, "-seconds=14")
            check(name, game, [ASSETS, "RTS theme id=" + theme + " library=BasicForms models=1",
                               "Strategy configured BastionWatch practice=1"])
        if mode == "game-definitions":
            return
    if mode in ("package", "strategy-ui"):
        game = launch("browser", *video, "-seconds=18", "-RTSPadTest=7",
                      "-ExecCmds=RTSStrategyValidate CrownCrossing")
        check("browser", game, [ASSETS, "Strategy validation passed: CrownCrossing", "2 workers, 1 soldier",
                                "Strategy browser opened", "Strategy configured BastionWatch practice=1",
                                "AI assigned East profile=Sentinel", "mode=Stronghold"])
        if mode == "strategy-ui":
            return
    if mode in ("package", "game-modes"):
        for strategy, rule, extra in (("FortressDuel", "Stronghold", []),
                                      ("LastForce", "Elimination", ["Playing | objective=0 remaining=2"]),
                                      ("RidgeCrown", "KingOfTheHill", [" hold=1/100", " hold=100/100"])):
            game = launch(strategy, *video, "-seconds=14", "-RTSPractice", "-RTSStrategy=" + strategy,
                          "-ExecCmds=RTSPause,RTSStep,RTSRun " + strategy)
            check(strategy, game, [ASSETS, "mode=" + rule, "Victory | Match ended", "Script complete", *extra])
        if mode == "game-modes":
            return
    if mode in ("package", "strategic-ai"):
        for strategy, profile, wave in (("FirstStrike", "Raider", 1), ("TwinSpear", "Marshal", 2)):
            game = launch(strategy, *video, "-seconds=65", "-RTSPractice", "-RTSStrategy=" + strategy,
                          "-ExecCmds=RTSPause,RTSStep,RTSRun " + strategy)
            check(strategy, game, [ASSETS, f"Strategy East={profile} research=2 builds=2 training={wave}",
                                   "assault=1", "Script complete", "Victory   #0   P2147483647"])
        if mode == "strategic-ai":
            return
    if mode in ("package", "ai-framework"):
        for strategy in ("GuardPost", "RiverPatrol"):
            game = launch(strategy, *video, "-seconds=16", "-RTSPractice", "-RTSStrategy=" + strategy,
                          "-ExecCmds=RTSPause,RTSStep,RTSRun " + strategy)
            markers = (["AI East=Sentinel decisions=11 moves=1 attacks=1 rejected=0", "Health #4 HP 135/150"]
                       if strategy == "GuardPost" else ["AI East=Outrider decisions=14 moves=3 attacks=0 rejected=0"])
            check(strategy, game, [ASSETS, *markers, "Script complete"])
        if mode == "ai-framework":
            return
    if mode in ("package", "formations"):
        for shape, front, wing in (("Line", 900, 900), ("Wedge", 1100, 800)):
            strategy = shape + "Pass"
            game = launch(strategy, *video, "-seconds=24", "-RTSPractice", "-RTSStrategy=" + strategy,
                          "-ExecCmds=RTSPause,RTSStep,RTSRun " + strategy)
            check(strategy, game, [ASSETS, f"Formation {shape} slots=3 spacing=300",
                                   f"XYZ (0.000, {front}.000, 0.000)", f"XYZ (-300.000, {wing}.000, 0.000)",
                                   f"XYZ (300.000, {wing}.000, 0.000)", "Script complete"])
        if mode == "formations":
            return
    if mode in ("package", "navigation"):
        for strategy in ("SkyPass", "StormFront"):
            game = launch(strategy, *video, "-seconds=18", "-RTSPractice", "-RTSStrategy=" + strategy,
                          "-ExecCmds=RTSPause,RTSStep,RTSRun " + strategy)
            extra = ["#2 via("] if strategy == "SkyPass" else ["#4 via(", "Traffic detour #3"]
            check(strategy, game, [ASSETS, *extra, "XYZ (0.000, 700.000, 0.000)",
                                   "XYZ (0.000, 700.000, 600.000)", "Script complete"])
        if mode == "navigation":
            return
    if mode in ("package", "territory"):
        for strategy in ("RidgeControl", "TwinWells"):
            game = launch(strategy, *video, "-seconds=14", "-RTSPractice", "-RTSStrategy=" + strategy,
                          "-ExecCmds=RTSPause,RTSStep,RTSRun " + strategy)
            extra = "contested=1 +10 Energy" if strategy == "TwinWells" else "Territory Ridge owner=-1"
            check(strategy, game, [ASSETS, extra, "Territory Ridge +25 Metal | Metal 525/2000", "Script complete"])
        if mode == "territory":
            return
    if mode in ("package", "intelligence"):
        game = launch("intelligence", *video, "-seconds=14", "-RTSPractice", "-RTSStrategy=SilentWatch",
                      "-ExecCmds=RTSPause,RTSStep,RTSRun SilentWatch")
        check("intelligence", game, [ASSETS, "Intelligence rows=8 maps=1 remembered=0 shared=0",
                                     "Intelligence rows=16 maps=1 remembered=0 shared=0",
                                     "Status #12 none", "Visibility #12 remembered", "Script complete"])
        if mode == "intelligence":
            return
    if mode in ("package", "visibility"):
        game = launch("visibility", *video, "-seconds=14", "-RTSPractice", "-RTSStrategy=ScoutWatch",
                      "-ExecCmds=RTSPause,RTSStep,RTSRun ScoutWatch")
        check("visibility", game, [ASSETS, "Visibility #12 hidden", "Ability invalid target VenomDart #4",
                                   "Visibility #12 visible", "Health #12 HP 150/150",
                                   "Visibility #12 remembered K5 at 0 2050 0", "Health target missing", "Script complete"])
        if mode == "visibility":
            return
    if mode in ("package", "diplomacy"):
        game = launch("diplomacy", *video, "-seconds=14", "-RTSPractice", "-RTSStrategy=TreatyTrials",
                      "-ExecCmds=RTSPause,RTSStep,RTSRun TreatyTrials")
        check("diplomacy", game, [ASSETS, "Diplomacy Neutral West=Dawn", "Ability invalid target VenomDart #4",
                                  "Diplomacy Allied West=Dawn", "Status #12 Sanctuary stacks=1",
                                  "Script complete", "Victory | Match ended winner=P"])
        if mode == "diplomacy":
            return
    if mode in ("package", "status-effects"):
        game = launch("status-effects", *video, "-seconds=16", "-RTSPractice", "-RTSStrategy=StatusTrials",
                      "-ExecCmds=RTSPause,RTSStep,RTSRun StatusTrials")
        check("status-effects", game, [ASSETS, "Status #12 Venom stacks=2", "Status #12 Chill stacks=1",
                                       "Status #4 Sanctuary stacks=1", "Health #4 HP 140/150", "Status #4 none",
                                       "Status #12 none", "Health #12 HP 110/150", "Energy 200/1000 (0 held)",
                                       "Script complete"])
        if mode == "status-effects":
            return
    if mode in ("package", "abilities"):
        game = launch("abilities", *video, "-seconds=15", "-RTSPractice", "-RTSStrategy=AbilityTrials",
                      "-ExecCmds=RTSPause,RTSStep,RTSRun AbilityTrials")
        check("abilities", game, [ASSETS, "Ability invalid target ArcShot #4", "Ability interrupted ArcShot #4",
                                  "Ability cooldown ArcShot #4", "Health #12 HP 75/150", "Ability triggered SecondWind #4",
                                  "Ability completed Mend #2", "Health #4 HP 105/150", "Energy 190/1000 (0 held)",
                                  "Script complete"])
        if mode == "abilities":
            return
    if mode in ("package", "upgrades"):
        game = launch("upgrades", *video, "-seconds=25", "-RTSPractice", "-RTSStrategy=FieldTrials",
                      "-ExecCmds=RTSPause,RTSStep,RTSRun FieldTrials")
        check("upgrades", game, [ASSETS, "Upgrade unavailable SteelKit", "Upgrade enabled FieldTraining",
                                 "Attributes K5 MaxHealth=216 Damage=25 Speed=550", "Health #4 HP 150/216",
                                 "Health #12 HP 150/150", "Health #18 HP 216/216", "Health #18 HP 180/216",
                                 "Script complete"])
        if mode == "upgrades":
            return
    if mode in ("package", "research"):
        game = launch("research", *video, "-seconds=25", "-RTSPractice", "-RTSStrategy=ArmsRace",
                      "-ExecCmds=RTSPause,RTSStep,RTSRun ArmsRace")
        check("research", game, [ASSETS, "Research prerequisites missing Armaments", "Restricted   #17",
                                 "Research refunded Metallurgy", "Research completed Armaments",
                                 "Production completed | Metal 50/2000 (0 held) | Energy 25/1000 (0 held)",
                                 "Script complete"])
        if mode == "research":
            return
    if mode in ("package", "factions"):
        faction_checks(launch, check, video)
        if mode == "factions":
            return
    if mode == "editor-chain":
        return campaign_integration(launch, check, read, ["-NullRHI"], port)
    if mode == "editor-dawn":
        return dawn_checks(launch, check, ["-NullRHI"])
    if mode in ("package", "campaign-integration"):
        campaign_integration(launch, check, read, video, port)
        dawn_checks(launch, check, video)
        if mode == "campaign-integration":
            return
    if mode in ("package", "shared-playback"):
        # One host vote must leave both peers playing until the shared deadline.
        host = launch("shared-host", "/Engine/Maps/Entry?listen", "-RTSCampaign=SharedApproach",
                      "-NullRHI", f"-port={port}", "-MULTIHOME=127.0.0.1",
                      "-seconds=50", "-RTSVoteSmoke")
        for _ in range(90):
            if "Mission waiting for players" in read("shared-host") or host.poll() is not None:
                break
            time.sleep(1)
        validate_log(read("shared-host"), ["Mission waiting for players"])
        peer = launch("shared", f"127.0.0.1:{port}", *video, "-seconds=15")
        markers = ["Shared opening prepared", "Sequencer camera moved", "votes=1/2",
                   "Dialogue cue=2 speaker=East", "Sequencer release state=Completed", "Camera shot released"]
        check("shared", peer, markers)
        check("shared-host", host, markers)
        if mode == "shared-playback":
            return
    if mode == "decisions":
        return decision_checks(launch, check, video)
    if mode == "briefing":
        return briefing_checks(launch, check, video)
    if mode == "dialogue":
        return dialogue_checks(launch, check, video)
    if mode == "sequencer":
        return sequencer_checks(launch, check, video)
    if mode == "package":
        standalone_checks(launch, check, video)

    if mode != "lan-client":
        host = launch("host", "/Engine/Maps/Entry?listen", "-NullRHI", "-FORCELOGFLUSH", f"-port={port}",
                      f"-MULTIHOME={address}", "-RTSWorkers", "-RTSHarvestSmoke", "-seconds=150" if mode == "lan-host" else "-seconds=80",
                      "-ExecCmds=RTSPause,RTSStep,RTSSelect 1,RTSMove 600 0 0,RTSResume")
        for _ in range(120):
            if "T2   Moving" in read("host"):
                break
            if host.poll() is not None:
                break
            time.sleep(1)
        validate_log(read("host"), ["T2   Moving"])
        print(f"Host ready at {address}:{port}", flush=True)
    if mode != "lan-host":
        client = launch("client", f"{address}:{port}", *video, "-seconds=40",
                        "-RTSEconomySmoke", "-RTSMultiplayerSmoke", "-RTSSnapshotSmoke")
        check("client", client, [ASSETS, "Remote viewport pick passed",
                                "Remote presentation and owned selection passed",
                                "Independent movement converged", "Remote harvest converged", "Remote delivery converged", "Remote construction converged", "Remote production converged",
                                "Remote attack replicated", "Remote combat converged",
                                "Health #7 HP 105/150", "Remote lethal damage cleanup passed", "Snapshot match",
                                "Remote removal and group cleanup passed"])
    if mode != "lan-client":
        check("host", host, ["Stopped   #2", "Queued   #2", "Removed   #2", "Killed   #1", "Killed   #7", "Removed   #7"])


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "package")
