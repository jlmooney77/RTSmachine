"""Framework regressions run in temporary projects and never launch the real editor."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

import desktop
import runner
import scale
import production
import performance
import packaged
import integration
import independent
import reference_games
import windows_firewall as fw
import architecture
import phase9
import modules
import dedicated
import source_engine
from test_release import ReleaseTests

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Deployment"))
import server
sys.path.pop(0)

CHECKER = Path(__file__).with_name("automation.awk").resolve()


class FirewallTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.base = Path(self.tmp.name).resolve() / "private"
        self.base.mkdir()
        self.rows = []
        for name, (app, profiles, protocol, action, remote, port) in fw.rules(self.base).items():
            self.rows.append({"Rule Name": name, "Description": fw.OWNER, "Program": str(app),
                              "Direction": "In", "Enabled": "Yes", "Action": action.title(),
                              "Profiles": "Domain,Private,Public" if profiles == "any" else profiles,
                              "Protocol": protocol.upper(), "RemoteIP": remote, "LocalPort": port,
                              "Edge traversal": "No"})

    def test_private_only(self):
        self.assertEqual(len(fw.inspect(self.rows, self.base)), 4)
        allows = [row for row in self.rows if row["Action"] == "Allow"]
        self.assertEqual(len(allows), 1)
        allow = allows[0]
        self.assertEqual((allow["Profiles"], allow["RemoteIP"], allow["Protocol"], allow["LocalPort"]),
                         ("private", "localsubnet", "UDP", "17860"))
        self.assertEqual(Path(allow["Program"]), self.base / "LanHost" / fw.BINARY)
        for key, value in (("Profiles", "Domain,Private,Public"), ("RemoteIP", "Any"),
                           ("LocalPort", "Any"), ("Edge traversal", "Yes"), ("Program", "other.exe")):
            with self.assertRaises(RuntimeError):
                fw.inspect(self.rows[:-1] + [{**allow, key: value}], self.base)
        with self.assertRaises(RuntimeError):
            fw.inspect(self.rows + [allow], self.base)
        with self.assertRaises(RuntimeError):
            fw.inspect(self.rows + [{**allow, "Rule Name": "other"}], self.base)

    @unittest.skipUnless(os.name == "nt", "Windows application paths")
    def test_prune_is_scoped(self):
        exe = self.base / "game" / "Windows" / fw.BINARY
        rows = [{"Rule Name": "UnrealGame", "Description": "UnrealGame", "Rule source": "Local Setting",
                 "Enabled": "Yes", "Direction": "In", "Action": "Allow", "Grouping": "",
                 "Profiles": "Private,Public", "LocalIP": "Any", "RemoteIP": "Any",
                 "LocalPort": "Any", "RemotePort": "Any", "Edge traversal": "Defer to user",
                 "Protocol": proto, "Program": str(exe)} for proto in ("TCP", "UDP")]
        self.assertEqual(list(fw.obsolete(rows, self.base)), [exe])
        for invalid in (rows[:1], rows + rows, [rows[0], dict(rows[1], Action="Block")]):
            self.assertFalse(list(fw.obsolete(invalid, self.base)))
        self.assertFalse(list(fw.obsolete(rows, self.base / "other")))
        exe.parent.mkdir(parents=True)
        exe.touch()
        self.assertFalse(list(fw.obsolete(rows, self.base)))

    @unittest.skipUnless(os.name == "nt", "Windows staging paths")
    def test_stage_cleanup_and_conflict(self):
        source = self.base.parent / "package"
        (source / fw.BINARY).parent.mkdir(parents=True)
        (source / fw.BINARY).write_bytes(b"test")
        (source / "RTSmachine.exe").touch()
        marker = self.base / "active"
        with patch.object(fw, "BASE", self.base), patch.object(fw, "MARK", marker), patch.object(
                fw, "show", return_value=self.rows):
            with fw.stage(source) as game:
                self.assertEqual(game, source)
            marker.touch()
            with self.assertRaises(ValueError):
                with fw.stage(source, True, 7777):
                    self.fail()
            with self.assertRaisesRegex(RuntimeError, "simulated"):
                with fw.stage(source) as game:
                    self.assertEqual(game, self.base / "Local")
                    self.assertEqual((game / fw.BINARY).read_bytes(), b"test")
                    with self.assertRaises(FileExistsError):
                        with fw.stage(source):
                            self.fail()
                    raise RuntimeError("simulated failure")
            self.assertFalse(game.exists())
            self.assertTrue((source / fw.BINARY).exists())
            with patch.object(fw.time, "sleep") as delay:
                rename = Path.rename
                attempts = []

                def transient(path, destination):
                    if path == game:
                        attempts.append(path)
                        if len(attempts) == 1:
                            raise PermissionError("image in use")
                    return rename(path, destination)

                with patch.object(Path, "rename", transient), fw.stage(source):
                    self.assertTrue(game.exists())
                self.assertEqual(len(attempts), 2)
                delay.assert_called_once_with(1)
                self.assertFalse(game.exists())


class DeploymentTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = Path(self.tmp.name)
        self.bundle = root / "test bundle"
        self.source = root / "WindowsServer"
        for name in (server.EXE, "RTSmachineServer.exe", "RTSmachine/Content/Paks/content.pak",
                     "RTSmachine/Saved/Identity/profile.key", "debug.pdb", "roster.txt"):
            path = self.source / name
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_bytes(b"example")
        server.pack(self.source, self.bundle)

    def test_delivery(self):
        self.assertEqual(server.verify(self.bundle), server.DEFAULT)
        self.assertEqual(len(server.inventory(self.bundle / "WindowsServer")), 3)
        with self.assertRaises(FileExistsError):
            server.pack(self.source, self.bundle)
        with self.assertRaises(ValueError):
            server.pack(self.source, self.source / "recursive")
        (self.bundle / "WindowsServer" / server.EXE).write_bytes(b"changed")
        with self.assertRaises(ValueError):
            server.verify(self.bundle)

    def test_strict_config(self):
        for invalid in (dict(port=True), dict(port=0), dict(port=65536), dict(mode="lobby -exec"),
                        dict(bind="0.0.0.0"), dict(bind="localhost"), dict(reserved=1),
                        dict(restarts=6), dict(args=""), dict(restarts=-1)):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                server.settings(dict(server.DEFAULT, **invalid))

    def test_reserved(self):
        server.save(self.bundle / "server.json", dict(server.DEFAULT, reserved=True))
        roster = self.bundle / "roster.txt"
        for bad in ("", "a"*64, "a"*64 + "\n" + "A"*64, "z"*64 + "\n" + "b"*64):
            roster.write_text(bad)
            with self.assertRaises(ValueError):
                server.verify(self.bundle)
        roster.write_text("a"*64 + "\n" + "b"*64 + "\n")
        run = self.bundle / "run"
        args = server.command(self.bundle, run, server.verify(self.bundle))
        self.assertIn("-RTSProfiles", args)
        self.assertIn("-RTSLobby", args)
        self.assertEqual((run / "Saved/Identity/roster.txt").read_text(), roster.read_text())
        self.assertNotIn("a"*64, " ".join(args))
        plain = server.command(self.bundle, run, dict(server.DEFAULT, mode="sandbox"))
        self.assertFalse({"-RTSLobby", "-RTSProfiles"}.intersection(plain))

    def test_deployment_plan(self):
        _, stages, limits = runner.options(["deployment"])
        self.assertEqual(list(stages), ["framework", "dedicated-build", "deployment"])
        self.assertEqual(limits["deployment"], 480)
        _, stages, _ = runner.options(["deployment", "--skip-build"])
        self.assertEqual(list(stages), ["framework", "deployment"])

    @unittest.skipUnless(os.name == "nt", "Win64 deployment lock")
    def test_occupied_port_exhausts_budget(self):
        import socket
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.bind(("127.0.0.1", 0))
            server.save(self.bundle / "server.json", dict(server.DEFAULT, port=sock.getsockname()[1], restarts=1))
            with patch.object(server.signal, "signal"), patch.object(server.time, "sleep"), patch.object(server.subprocess, "Popen") as spawn:
                self.assertEqual(server.supervise(self.bundle), 1)
                spawn.assert_not_called()
            result = json.loads((self.bundle / "state/status.json").read_text())
            self.assertEqual((result["attempt"], result["status"]), (1, "failed"))

    def test_health_records(self):
        log = self.bundle / "server.log"
        stream = server.pulses(log)
        self.assertIsNone(next(stream))
        log.write_bytes(b"Dedicated authority ready\nLogRTS: Display: RTS deployment pulse match=" + b"A"*32)
        self.assertIsNone(next(stream))
        with log.open("ab") as output:
            output.write(b" port=7777 mode=lobby players=2\r\n")
        self.assertEqual(next(stream), (b"A"*32, b"7777", b"lobby", b"2"))
        self.assertIsNone(next(stream))

    def test_health_timeouts(self):
        child = unittest.mock.Mock()
        child.poll.return_value = None
        with patch.object(server.time, "monotonic", side_effect=[0, 121]), self.assertRaisesRegex(RuntimeError, "Startup"):
            server.monitor(child, self.bundle, server.DEFAULT, None, lambda: False)
        (self.bundle / "server.log").write_bytes(b"LogRTS: Display: RTS deployment pulse match=" +
                                                b"A"*32 + b" port=7777 mode=lobby players=0\n")
        with patch.object(server.time, "monotonic", side_effect=[0, 1, 22]), self.assertRaisesRegex(RuntimeError, "heartbeat"):
            server.monitor(child, self.bundle, server.DEFAULT, unittest.mock.Mock(), lambda: False)
        with self.assertRaisesRegex(RuntimeError, "port"):
            server.monitor(child, self.bundle, dict(server.DEFAULT, port=8888), None, lambda: False)
        child.wait.side_effect = [subprocess.TimeoutExpired("server", 30), 0]
        with self.assertRaisesRegex(RuntimeError, "Forced"):
            server.shutdown(child, self.bundle)
        child.kill.assert_called_once()
        self.assertTrue((self.bundle / "stop.request").exists())


class ArchitectureTests(unittest.TestCase):
    def setUp(self):
        self.files = {"Public/" + name: "" for name in architecture.LAYERS}
        self.modules = {"Modules": [{"Name": "RTSCoreEditor", "Type": "Editor"},
                                    {"Name": "RTSCoreRuntime", "Type": "Runtime"}]}
        self.build = {"RTSCoreRuntime": 'PublicDependencyModuleNames.AddRange(new[] { "Engine", "RTSCoreSimulation" });', "RTSCoreEditor": '"RTSCoreRuntime"',
                      "RTSCoreSimulation": 'Type = ModuleType.External; PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));'}

    def errors(self):
        files = {}
        for key, value in self.files.items():
            layer = architecture.LAYERS.get(Path(key).name)
            owner = architecture.SIMULATION if layer and layer != "view" else architecture.RUNTIME
            files[owner + "/" + key] = value
        return architecture.inspect(files, self.modules, self.build)["errors"]

    def test_private_simulation_dependency(self):
        self.build[architecture.RUNTIME] = 'PrivateDependencyModuleNames.Add("RTSCoreSimulation");'
        self.assertTrue(any("non-loadable" in error for error in self.errors()))

    def test_wrong_module_root(self):
        files = {"RTSCoreRuntime/Public/RTSModel.h": "", "RTSCoreSimulation/Public/RTSSelection.h": ""}
        errors = architecture.inspect(files, self.modules, self.build)["errors"]
        self.assertTrue(any("expected RTSCoreSimulation/Public/RTSModel.h" in error for error in errors))
        self.assertTrue(any("expected RTSCoreRuntime/Public/RTSSelection.h" in error for error in errors))

    def test_simulation_is_header_only(self):
        self.build["RTSCoreSimulation"] += ' PublicDependencyModuleNames.Add("Engine");'
        self.assertTrue(any("no module dependencies" in error for error in self.errors()))

    def test_simulation_cannot_be_loadable(self):
        self.modules["Modules"].append({"Name": "RTSCoreSimulation", "Type": "Runtime"})
        self.assertTrue(any("non-loadable" in error for error in self.errors()))

    def test_dependency_direction(self):
        self.files["Public/RTSPresentation.h"] = '#include "RTSModel.h"'
        self.assertEqual(self.errors(), [])
        for token in ("CoreMinimal.h", "RTSMatch.h", "RTSPresentation.h", "RTSCampaign.h",
                      "RTSCommandHistory.h", "Widgets/SWidget.h"):
            self.files["Public/RTSModel.h"] = f'# include "{token}"'
            self.assertTrue(any("cannot include" in e for e in self.errors()), token)

    def test_runtime_roles(self):
        self.build["RTSCoreRuntime"] += ', "UnrealEd"'
        self.assertTrue(self.errors())
        self.build["RTSCoreRuntime"] = 'PublicDependencyModuleNames.AddRange(new[] { "Engine", "RTSCoreSimulation" });'
        self.modules["Modules"][0]["Type"] = "Runtime"
        self.assertTrue(self.errors())

    def test_runtime_editor_include(self):
        self.files["Private/New.cpp"] = '// #include "UnrealEd.h"'
        self.assertEqual(self.errors(), [])
        self.files["Private/New.cpp"] = '#include "RTSCoreEditor/Private/RTSWorkspace.h"'
        self.assertTrue(self.errors())

    def test_cycle(self):
        self.files["Public/RTSModel.h"] = '#include "RTSEconomy.h"'
        self.files["Public/RTSEconomy.h"] = '#include "RTSModel.h"'
        self.assertTrue(any("cycle" in e for e in self.errors()))

    def test_model_independence(self):
        for snippet in ("UObject* Owner;", 'auto x = "/Game/Games/Example";'):
            self.files["Public/RTSModel.h"] = snippet
            self.assertTrue(self.errors())

    def test_architecture_plan(self):
        _, plan, _ = runner.options(["architecture"])
        self.assertEqual(list(plan), ["portable", "framework", "boundaries", "build", "content",
                                      "quick-automation", "modules", "continuity", "full-mission-view", "quick-systems", "full-registries", "quick-markets", "full-markets",
                                      "package-build"] + (["independent-packages", "reference-games"] if desktop.HOST == "Windows" else [])
                         + ["presentation-compare"])
        _, plan, _ = runner.options(["architecture", "--skip-build"])
        self.assertNotIn("package-build", plan)
        self.assertNotIn("independent-packages", plan)
        self.assertNotIn("reference-games", plan)
        self.assertIn("boundaries", plan)

    def test_adapter_lifetimes(self):
        run = "RTS authority lifecycle=ready\nRTS authority lifecycle=stopped\n"
        server = "Dedicated authority ready\n" + run
        local = "RTS presentation lifecycle=started\nRTS presentation lifecycle=stopped\n"
        travel = local + run + "RTS presentation game=PolarField\nRTS library return RTSMenu=ReferenceField\n" + local
        modules.verify(server, travel)
        reversed_pair = "RTS presentation lifecycle=stopped\nRTS presentation lifecycle=started\n"
        for s, t in ((server + local, travel), (server, travel + run),
                     (server, travel.replace(local, reversed_pair)),
                     (server, travel + "RTS presentation lifecycle=started"),
                     (server.replace("ready", "failed"), travel)):
            with self.assertRaises(ValueError):
                modules.verify(s, t)

    def test_notice_sequence(self):
        notices = ["Ridge,] message=Take scout", "Beacon,] message=Ridge clear.",
                   "Extraction,] message=Beacon active.", "] message=Scout extracted."]
        log = "\n".join("RTS notice view markers=[" + row for row in notices)
        self.assertEqual(integration.notice_markers(log), ["Ridge", "Beacon", "Extraction", ""])
        for broken in ("", log.replace("Beacon,", "Ridge,"), log + "\n" + log):
            with self.assertRaises(ValueError):
                integration.notice_markers(broken)


class RunnerTests(unittest.TestCase):
    def test_campaign_chain_rejects_partial_and_divergent_runs(self):
        missions = ["LastScout", "CrossingGuard", "RidgeGuard"]
        common = ["Decision mission=LastScout options=2",
                  "Decision mission=LastScout options=0 selected=Crossing next=CrossingGuard",
                  "Dialogue cue=2 speaker=Command", "Dialogue cue=1 speaker=Engineer",
                  "Dialogue cue=1 speaker=Keeper", "current=CrossingGuard results=1 choice=Crossing",
                  "current=RidgeGuard results=2"]
        for i, mission in enumerate(missions):
            common.extend([f"Briefing mission={mission} wait=0",
                           f"Shared opening end token={i} state=Completed",
                           f"Debrief mission={mission} result=Victory rule=EastLost"])
        final = ("Campaign id=SignalChain state=Completed entry=LastScout next=none "
                 "rule=EastLost tick=82 winner=256 current=RidgeGuard results=3 choice=-")
        host = "\n".join(common + [final, "Campaign opening seat=West metal=220 energy=90",
            "Campaign opening seat=East metal=320 energy=115",
            "Campaign opening seat=West metal=620 energy=290",
            "Campaign opening seat=East metal=620 energy=290",
            *[f"Campaign server travel target={m}" for m in missions[1:]],
            *[f"Shared opening authority token={i} players=2" for i in range(3)],
            *(["Mission human slot=West player=256", "Mission human slot=East player=257"] * 3)])
        client = "\n".join(common + ["Remote " + final, "Campaign decision requires host authority",
                                     "Snapshot match" * 3]).replace("Victory", "Defeat")
        packaged.verify_chain(host, client)
        for before, after in [("tick=82", "tick=83"), ("token=2", "token=1"),
                              ("results=3", "results=2"), ("Snapshot match", ""),
                              ("state=Completed", "state=Interrupted")]:
            with self.subTest(before=before), self.assertRaises(ValueError):
                packaged.verify_chain(host, client.replace(before, after, 1))
        with self.assertRaises(ValueError):
            packaged.verify_chain(host.replace("player=257", "player=256", 1), client)
        with self.assertRaises(ValueError):
            packaged.verify_chain(host + "\nCampaign server travel target=RidgeGuard", client)

    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="RTS runner ")
        self.addCleanup(tmp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(tmp.name)
        self.write("Tests/model.cpp", "")
        self.write("Tests/authority.cpp", "")
        self.write("check.sh", "echo portable")
        self.write("Tests/Regression/ue.sh", "")
        self.write("RTSmachine.uproject", "")
        self.write("Mock engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe", "")
        env = patch.dict(os.environ, CXX=sys.executable, UE_ROOT=str(Path("Mock engine").resolve()))
        env.start()
        self.addCleanup(env.stop)

    @staticmethod
    def write(name, text):
        path = Path(name)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text + "\n", encoding="utf-8")
        return path

    def test_editor_module_checks(self):
        # Exercise both wrappers without starting UE or requiring a native toolchain.
        root = CHECKER.parents[2]
        for script in ("build.sh", "play.sh", "Tests/Regression/engine_modules.sh",
                       "Tests/Regression/engine_modules.py"):
            self.write(script, (root / script).read_text(encoding="utf8"))
        self.write("Tests/Regression/desktop.py", 'print("launcher invoked")')
        build = "Mock engine/Engine/Build/BatchFiles/Linux/Build.sh"
        self.write(build, "echo compiler")
        engine = "Mock engine/Engine/Binaries/Linux/UnrealEditor.modules"
        self.write(engine, '\ufeff{"BuildId":"source-id"}')

        def run(script, archive=""):
            env = dict(os.environ, RTS_PYTHON=Path(sys.executable).as_posix(), RTS_ARCHIVE=archive,
                       UE_ROOT="Mock engine")
            return subprocess.run([env["RTS_BASH"], "-c", 'OSTYPE=linux-gnu; source "$@"', "test",
                                   script, "ThoseInfernalFey"], env=env, capture_output=True, text=True,
                                  timeout=20)

        def blocked(reason):
            result = run("play.sh")
            self.assertEqual(result.returncode, 2, result.stderr)
            self.assertIn(reason, result.stderr)
            self.assertNotIn("launcher invoked", result.stdout)

        blocked("RTSCore")
        self.assertIn("launcher invoked", run("play.sh", "package").stdout)
        modules = {"": ["RTSmachine"], "Plugins/RTSCore": ["RTSCoreRuntime", "RTSCoreEditor"],
                   "Plugins/RTSExchange": ["RTSExchange"]}
        for folder, names in modules.items():
            base = Path(folder) / "Binaries/Linux"
            for name in names:
                self.write(base / (name + ".so"), "fixture")
            self.write(base / "UnrealEditor.modules", json.dumps(
                dict(BuildId="source-id", Modules={name: name + ".so" for name in names})))
        self.assertIn("launcher invoked", run("play.sh").stdout)
        self.assertEqual(run("build.sh").returncode, 0)
        plugin = Path("Plugins/RTSCore/Binaries/Linux/UnrealEditor.modules")
        good = plugin.read_text()
        self.write(plugin, good.replace("source-id", "61469031"))
        blocked("61469031")
        stale = run("build.sh")
        self.assertIn("compiler", stale.stdout)
        self.assertEqual(stale.returncode, 2)
        self.assertIn("failed verification", stale.stderr)
        self.write(build, "exit 17")
        self.assertEqual(run("build.sh").returncode, 17)
        self.write(build, 'cp fixed.modules "' + plugin.as_posix() + '"')
        self.write("fixed.modules", good)
        repaired = run("build.sh")
        self.assertEqual(repaired.returncode, 0, repaired.stderr)
        self.assertIn("Continuing", repaired.stderr)
        self.assertIn("Verified", repaired.stderr)
        self.write(plugin, "{")
        blocked("UnrealEditor.modules")
        self.write(plugin, good)
        (plugin.parent / "RTSCoreEditor.so").unlink()
        blocked("missing binary for RTSCoreEditor")
        self.write(engine, '{"BuildId":""}')
        blocked("invalid BuildId")

    def test_source_engine_validation(self):
        root = Path("source engine")
        for name in ("Setup.bat", "GenerateProjectFiles.bat", "Engine/Build/BatchFiles/Build.bat",
                     "Engine/Build/BatchFiles/RunUAT.bat"):
            self.write(root / name, "mock")
        version = root / "Engine/Build/Build.version"
        self.write(version, '{"MajorVersion":5,"MinorVersion":8}')
        with self.assertRaisesRegex(ValueError, "5.9"):
            source_engine.check_source(root)
        self.write(version, '{"MajorVersion":5,"MinorVersion":9}')
        source_engine.check_source(root)
        self.write(root / "Engine/Build/InstalledBuild.txt", "")
        with self.assertRaisesRegex(ValueError, "Installed"):
            source_engine.check_source(root)

    def test_source_engine_stops_on_failure(self):
        with patch.object(source_engine, "check_source"), patch.object(subprocess, "run") as launch:
            launch.side_effect = subprocess.CalledProcessError(1, "Setup.bat")
            with self.assertRaises(subprocess.CalledProcessError):
                source_engine.run(Path("source"))
            self.assertEqual(launch.call_count, 1)

    def test_source_engine_pipeline(self):
        with patch.object(source_engine, "check_source"), patch.object(subprocess, "run") as launch, \
                patch.object(tempfile, "mkdtemp", return_value="fresh"), patch.object(Path, "mkdir"):
            source_engine.run(Path("source with spaces"))
        calls = [call.args[0] for call in launch.call_args_list]
        self.assertEqual([args[3] for args in calls[:-1]],
                         ["Setup.bat", "GenerateProjectFiles.bat", "Build.bat", "Build.bat"])
        self.assertEqual(calls[-1][-1], "dedicated")
        self.assertEqual(launch.call_args.kwargs["env"]["RTS_DEDICATED_ARCHIVE"], "fresh")

    def test_dedicated_plans(self):
        _, native, limits = runner.options(["dedicated"])
        self.assertEqual(list(native), ["framework", "dedicated-build", "dedicated"])
        self.assertEqual(limits["dedicated-build"], 86400)
        self.assertEqual(list(runner.options(["dedicated-editor"])[1]),
                         ["framework", "build", "dedicated-editor"])
        self.assertNotIn("dedicated-build", runner.options(["dedicated", "--skip-build"])[1])

    def test_dedicated_requires_separate_binaries(self):
        folder = Path("Native builds")
        for role in ("Server", "Client"):
            base = folder / ("Windows" + role)
            exe = "RTSmachine" + role + ".exe"
            self.write(base / exe, "launcher")
            self.write(base / "RTSmachine/Binaries/Win64" / exe, role)
            self.write(base / "RTSmachine/Content/Paks/game.pak", "cooked")
        commands = dedicated.archive_commands(folder)
        self.assertEqual(len(dedicated.fingerprints(commands)), 2)
        self.write(base / "RTSmachine/Binaries/Win64" / exe, "Server")
        with self.assertRaisesRegex(ValueError, "must differ"):
            dedicated.fingerprints(commands)
        pak = base / "RTSmachine/Content/Paks/game.pak"
        pak.write_bytes(b"")
        with self.assertRaisesRegex(ValueError, "cooked"):
            dedicated.archive_commands(folder)
        self.write(pak, "restored")
        (folder / "WindowsClient/RTSmachineClient.exe").rename(folder / "RTSmachine.exe")
        with self.assertRaisesRegex(ValueError, "RTSmachineClient"):
            dedicated.archive_commands(folder)

    def test_dedicated_mission(self):
        result = "Match ended winner=P256 tick=110 objective=0 rule=PassSecured"
        server = ("Dedicated authority ready\nRTS mission initialized id=OperationNorthernPass\n"
                  "Mission human slot=West\nMission outcome rule=PassSecured\n"
                  "Mission trigger Ridge fired tick=30\nMission trigger Beacon fired tick=75\n"
                  "Mission trigger Extraction fired tick=110\n" + result)
        client = "Pass route complete\nVictory | " + result + "\nSnapshot match"
        dedicated.validate_pass(server, client)
        for invalid in ("Ridge", "Beacon", "Extraction", "P256", "tick=110", "Dedicated authority ready"):
            with self.assertRaises(ValueError):
                dedicated.validate_pass(server.replace(invalid, "invalid"), client)
        with self.assertRaises(ValueError):
            dedicated.validate_pass(server, client + "\nSnapshot mismatch")

    def test_dedicated_authority(self):
        server = ("Dedicated authority ready\nDedicated join player=256 slot=0 local=0\n"
                  "Dedicated join player=257 slot=1 local=0\nArrived   #1\nArrived   #2")
        clients = [f"Dedicated owned starter {n}\nOrder 1: Forbidden or missing target\n"
                   "Order 2: Accepted\nDedicated moves converged\nSnapshot match" for n in (1, 2)]
        dedicated.validate(server, clients)
        with self.assertRaises(ValueError):
            dedicated.validate(server, [clients[0] + clients[1]])
        for invalid in (server.replace("257", "256"), server.replace("local=0", "local=1"),
                        server.replace("slot=1", "slot=0")):
            with self.assertRaises(ValueError):
                dedicated.validate(invalid, clients)
        for invalid in (clients[0], clients[1].replace("Snapshot match", "Snapshot mismatch"),
                        clients[1].replace("Forbidden", "Accepted")):
            with self.assertRaises(ValueError):
                dedicated.validate(server, [clients[0], invalid])

    def test_development_script_dependencies(self):
        root = CHECKER.parents[2]
        rules = (root / "Source/RTSmachine/RTSmachine.Build.cs").read_text(encoding="utf-8")
        for name in packaged.EXAMPLES:
            with self.subTest(script=name):
                self.assertIn(f'"{name}"', rules)
                self.assertTrue((root / "Scripts" / (name + ".rts")).is_file())

    def test_desktop_editors(self):
        for host, platform, relative in (
                ("win32", "Windows", "Win64/UnrealEditor-Cmd.exe"),
                ("darwin", "Mac", "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"),
                ("linux", "Linux", "Linux/UnrealEditor")):
            self.assertEqual(desktop.platform_name(host), platform)
            engine = Path(os.environ["UE_ROOT"]) / "Engine"
            self.assertEqual(desktop.editor(engine, platform), engine / "Binaries" / relative)
            self.write(engine / "Binaries" / relative, "mock")
            path = self.write("probe.sh", "exit 0")
            env = dict(os.environ)
            with patch.object(desktop, "HOST", platform), patch("runner.shutil.which", return_value="tool"):
                runner.prepare("probe", path, None, env)
            self.assertEqual(env["RTS_EDITOR"], (engine / "Binaries" / relative).as_posix())
            self.assertEqual(env["RTS_RENDER_API"], "-dx11" if platform == "Windows" else "")
        with self.assertRaises(ValueError):
            desktop.platform_name("unknown")

    @unittest.skipUnless(os.name == "nt", "Windows batch wrapper")
    def test_windows_package_rejects_stale_launcher(self):
        self.write("package.cmd", (CHECKER.parents[2] / "package.cmd").read_text(encoding="utf-8"))
        self.write("validate-content.cmd", "exit /b 0")
        self.write("Archive/Windows/RTSmachine.exe", "previous package")
        env = dict(os.environ, RTS_ARCHIVE=str(Path("Archive").resolve()))
        for code in (-532462766, 1, 0):
            self.write("Mock engine/Engine/Build/BatchFiles/RunUAT.bat", f"exit /b {code}")
            result = subprocess.run(["cmd.exe", "/d", "/c", "package.cmd"], env=env,
                                    capture_output=True, text=True, timeout=15)
            self.assertEqual(result.returncode == 0, code == 0, result.stderr)
            self.assertEqual("Game ready" in result.stdout, code == 0)

    @unittest.skipUnless(os.name == "nt", "Windows preflight")
    def test_packaging_stops_before_cook(self):
        root = CHECKER.parents[2]
        for name in ("package.cmd", "dedicated.cmd"):
            self.write(name, (root / name).read_text(encoding="utf-8"))
        wrapper = (root / "validate-content.cmd").read_text(encoding="utf-8")
        self.write("validate-content.cmd", wrapper.replace("UnrealEditor-Cmd.exe", "probe.cmd")
                   .replace('"%EDITOR%" "%PROJECT%"', 'call "%EDITOR%" "%PROJECT%"'))
        self.write("Mock engine/Engine/Build/BatchFiles/Build.bat", "exit /b 0")
        self.write("Mock engine/Engine/Build/BatchFiles/RunUAT.bat", "echo started > cook.txt\nexit /b 1")
        for probe in ("echo RTS validation passed\nexit /b 1", "exit /b 0", "exit /b -1"):
            self.write("Mock engine/Engine/Binaries/Win64/probe.cmd", probe)
            for cmd in ("package.cmd", "dedicated.cmd server", "dedicated.cmd client"):
                self.write("Saved/ContentValidation.log", "RTS validation passed")
                result = subprocess.run(["cmd.exe", "/d", "/c", cmd], capture_output=True, timeout=15)
                self.assertNotEqual(result.returncode, 0)
                self.assertFalse(Path("cook.txt").exists())
        self.write("Mock engine/Engine/Binaries/Win64/probe.cmd", "echo RTS validation passed\nexit /b 0")
        subprocess.run(["cmd.exe", "/d", "/c", "package.cmd"], capture_output=True, timeout=15)
        self.assertTrue(Path("cook.txt").exists())

    def test_native_shell_commands(self):
        # Stub UE and Python, exercising the real wrappers with spaces in paths.
        root = CHECKER.parents[2]
        for script in ("build.sh", "package.sh", "play.sh", "Tests/Regression/engine_modules.sh"):
            self.write(script, (root / script).read_text(encoding="utf-8"))
        for shell, platform in (("darwin23", "Mac"), ("linux-gnu", "Linux")):
            # The native wrappers start child shells. Keep the simulated host there too.
            for name in ("build.sh", "validate-content.sh"):
                self.write(name, "OSTYPE=" + shell + "\n" + (root / name).read_text(encoding="utf-8"))
            editor = desktop.editor(Path("Mock engine/Engine"), platform)
            self.write(editor, '#!/usr/bin/env bash\n[[ "$2" == -run=RTSValidateContent ]] || exit 2\necho "RTS validation passed"').chmod(0o755)
            batch = "Mock engine/Engine/Build/BatchFiles/"
            echo_args = 'for arg in "$@"; do echo "$arg"; done'
            self.write(batch + platform + "/Build.sh", echo_args)
            self.write(batch + "RunUAT.sh", echo_args)
            self.write("Mock engine/python", '#!/usr/bin/env bash\n' + echo_args).chmod(0o755)
            if platform == "Mac":
                Path("Games with spaces/Mac/RTSmachine.app/Contents").mkdir(parents=True)
                Path("Saved/StagedBuilds/Mac/RTSmachine/Content/Paks").mkdir(parents=True)
                Path("Saved/StagedBuilds/Mac/Engine").mkdir(parents=True)
                self.write("Games with spaces/Mac/RTSmachine.app/Contents/UE/old.txt", "old")
                self.write("Saved/StagedBuilds/Mac/RTSmachine/Scripts/New.rts", "new")
                self.write("Saved/StagedBuilds/Mac/UECommandLine.txt", "mock")
                self.write("Mock engine/bin/ditto", '#!/usr/bin/env bash\ncp -R "$1" "$2"').chmod(0o755)
                self.write("Mock engine/bin/codesign", '#!/usr/bin/env bash\nexit 0').chmod(0o755)

            def invoke(script, *args, failure=False):
                env = dict(os.environ, UE_ROOT="Mock engine", RTS_ARCHIVE="Games with spaces",
                           RTS_PYTHON="Mock engine/python")
                env["PATH"] = str(Path("Mock engine/bin").resolve()) + os.pathsep + env["PATH"]
                result = subprocess.run([env["RTS_BASH"], "-c", 'OSTYPE=$1; shift; source "$@"',
                                         "probe", shell, script, *args], env=env, text=True,
                                        capture_output=True)
                if failure:
                    self.assertNotEqual(result.returncode, 0)
                    if script == "play.sh":
                        self.assertEqual(result.returncode, 2)
                        self.assertIn("manifest", result.stderr)
                    else:
                        self.assertIn("Content validation failed", result.stderr)
                    self.assertNotIn("BuildCookRun", result.stdout)
                else:
                    self.assertEqual(result.returncode, 0, result.stderr)
                return result.stdout.splitlines()

            build = invoke("build.sh")
            self.assertEqual(build[:3], ["RTSmachineEditor", platform, "Development"])
            self.assertTrue(build[3].endswith("/RTSmachine.uproject"))
            if platform == "Mac":
                def mock_archive(prefix):
                    self.write(batch + "RunUAT.sh", echo_args + '\n' +
                               'for arg in "$@"; do case "$arg" in -archivedirectory=*) '
                               'dir="${arg#*=}/' + prefix + 'RTSmachine.app/Contents"; '
                               'mkdir -p "$dir"; echo "' + prefix + '" > "$dir/layout";; esac; done')
                mock_archive("")
            package = invoke("package.sh")
            self.assertIn("RTS validation passed", package)
            self.assertIn("-platform=" + platform, package)
            archive = next(a for a in package if a.startswith("-archivedirectory="))
            if platform == "Linux":
                self.assertTrue(archive.endswith("/Games with spaces"))
            if platform == "Mac":
                data = Path("Games with spaces/Mac/RTSmachine.app/Contents/UE")
                self.assertTrue((data / "RTSmachine/Scripts/New.rts").is_file())
                self.assertFalse((data / "old.txt").exists())
                layout = data.parent / "layout"
                self.assertEqual(layout.read_text().strip(), "")
                mock_archive("Mac/")
                invoke("package.sh")
                self.assertEqual(layout.read_text().strip(), "Mac/")
            self.write(editor, "#!/usr/bin/env bash\nexit 0").chmod(0o755)
            invoke("package.sh", failure=True)
            self.write(editor, "#!/usr/bin/env bash\necho 'RTS validation passed'\nexit 1").chmod(0o755)
            invoke("package.sh", failure=True)
            launch = invoke("play.sh", "ThoseInfernalFey")
            self.assertIn("/Engine/Maps/Entry?RTSManifest=TIFCore", launch)
            self.assertIn("-ini:Game:[RTS.Package]:Profile=ThoseInfernalFey", launch)
            self.assertEqual(launch, invoke("play.sh", "manifest", "TIFCore"))
            self.assertIn("-ExecCmds=RTSLoad Shared", invoke("play.sh", "load", "Shared", "ThoseInfernalFey"))
            invoke("play.sh", "ThoseInfernalFey", "Courier", failure=True)
            self.assertIn("/Engine/Maps/Entry?RTSMenu=Library", invoke("play.sh", "menu"))
            self.assertIn("/Engine/Maps/Entry?RTSMenu=Showcase", invoke("play.sh", "menu", "Showcase"))
            self.assertIn("/Engine/Maps/Entry?RTSManifest=ReferencePair",
                          invoke("play.sh", "manifest", "ReferencePair"))
            self.assertIn("/Engine/Maps/Entry?listen?RTSManifest=StrategyKit?RTSGame=IronFront?RTSEntry=Duel",
                          invoke("play.sh", "host-manifest", "StrategyKit", "IronFront", "Duel"))
            self.assertIn("/Engine/Maps/Entry?RTSManifest=AllianceKit?RTSGame=NorthPack.Arena",
                          invoke("play.sh", "manifest", "AllianceKit", "NorthPack.Arena"))
            self.assertIn("127.0.0.1?RTSJoinManifest=AllianceKit", invoke("play.sh", "join-manifest", "AllianceKit"))
            for args in ((), ("../Pair",), ("Kit", "A..B"), ("Kit", ".B"), ("Kit", ""), ("Kit", "Game", "A?listen"), ("A", "B", "C", "D")):
                invoke("play.sh", "manifest", *args, failure=True)
            self.assertIn("/Engine/Maps/Entry?RTSGame=IronFront", invoke("play.sh", "game", "IronFront"))
            self.assertIn("/Engine/Maps/Entry?listen?RTSGame=IronFront?RTSEntry=Duel",
                          invoke("play.sh", "host-game", "IronFront", "Duel"))
            self.assertIn("-RTSStrategy=BorderClash", invoke("play.sh", "strategy", "BorderClash"))
            self.assertIn("-RTSLobby", invoke("play.sh", "lobby"))
            self.assertIn("-RTSProfiles", invoke("play.sh", "reserved", "lobby"))
            self.assertIn("127.0.0.1?RTSObserve", invoke("play.sh", "observe"))
            self.assertIn("-RTSCreateProfile", invoke("play.sh", "profile"))
            self.assertIn("-RTSProfiles", invoke("play.sh", "reserved", "host"))
            self.assertIn("-RTSUseProfile", invoke("play.sh", "reserved", "join", "127.0.0.1"))
            host_args = invoke("play.sh", "host-strategy", "BorderClash")
            self.assertIn("/Engine/Maps/Entry?listen", host_args)
            self.assertIn("-RTSReference", host_args)
            self.assertIn("-RTSStrategy=BorderClash", host_args)
            self.assertIn("-RTSMission=HoldTheLine", invoke("play.sh", "mission", "HoldTheLine"))
            self.assertIn("-ExecCmds=RTSCampaignResume Quick", invoke("play.sh", "resume", "Quick"))

            load = invoke("play.sh", "load", "Battle", "strategy", "SummitRush")
            self.assertIn("-ExecCmds=RTSLoad Battle", load)
            self.assertIn("-RTSStrategy=SummitRush", load)
            self.assertIn("-RTSPractice", load)

    def test_menu_rejects_invalid_ids_and_extra_arguments(self):
        self.write("play.sh", (CHECKER.parents[2] / "play.sh").read_text(encoding="utf-8"))
        for args in (("Library?listen",), ("Showcase", "Extra"), ("",), ("../Library",), ("A" * 65,)):
            result = subprocess.run([os.environ["RTS_BASH"], "play.sh", "menu", *args],
                                    text=True, capture_output=True)
            self.assertEqual(result.returncode, 2)
            self.assertIn("Supply one optional front end ID", result.stderr)

    def test_match_load_rejects_invalid_slot_or_network(self):
        self.write("play.sh", (CHECKER.parents[2] / "play.sh").read_text(encoding="utf-8"))
        for args in (("../Battle", "practice"), ("slot,RTSPause", "sandbox"),
                     ("Quick", "host"), ("Auto", "join"), ("Test", "resume", "Campaign")):
            result = subprocess.run([os.environ["RTS_BASH"], "play.sh", "load", *args], capture_output=True)
            self.assertEqual(result.returncode, 2, (args, result.stderr))

    def test_native_archives(self):
        for platform, entry, data in (
                ("Linux", "RTSmachine.sh", "RTSmachine"),
                ("Mac", "RTSmachine.app/Contents/MacOS/RTSmachine", "RTSmachine.app/Contents/UE/RTSmachine"),
                ("Mac", "RTSmachine/Binaries/Mac/RTSmachine.app/Contents/MacOS/RTSmachine", "RTSmachine")):
            folder = Path("With spaces") / data.replace("/", "-") / platform
            launcher = self.write(folder / entry, "launcher")
            launcher.chmod(0o755)
            project = folder / data
            if platform == "Linux":
                self.write(project / "Binaries/Linux/RTSmachine", "game")
            self.write(project / "Content/Paks/test.pak", "pak")
            for name in packaged.EXAMPLES:
                self.write(project / "Scripts" / (name + ".rts"), "RTSStats")
            self.assertEqual(packaged.validate_archive(folder, platform), launcher)
            (project / "Scripts/IndustrialExpansion.rts").unlink()
            with self.assertRaisesRegex(ValueError, "IndustrialExpansion"):
                packaged.validate_archive(folder, platform)

    def test_lan_profiles(self):
        for role in ("lan-host", "lan-client"):
            args, stages, _ = runner.options([role])
            self.assertEqual(list(stages), [role])
            path = self.write("packaged.py", "")
            self.assertEqual(runner.prepare(role, path, args, dict(os.environ))[-1], role)
        for ip in ("127.0.0.1", "192.168.0.7", "10.1.0.1", "172.16.2.3"):
            self.assertEqual(packaged.peer_address(ip), ip)
        for bad in ("", "0.0.0.0", "8.8.8.8", "172.32.0.1", "192.168.1.1:42"):
            with self.assertRaises(ValueError):
                packaged.peer_address(bad)

    def test_package_plan(self):
        _, stages, limits = runner.options(["package"])
        self.assertEqual(list(stages), ["framework", "package-build", "package-smoke"])
        self.assertEqual(limits["package-build"], 3600)
        self.assertEqual(limits["package-smoke"], 1200)
        self.assertEqual(runner.options(["quick"])[2]["quick-campaign"], 600)
        self.assertNotIn("package-build", runner.options(["package", "--skip-build"])[1])
        self.assertNotIn("package-smoke", runner.options(["full"])[1])

    def test_package_build_failure_blocks_archive_reuse(self):
        with patch.object(runner, "plan", return_value={
                "package-build": Path("missing.cmd"), "package-smoke": Path("packaged.py")}):
            self.assertEqual(runner.main(["package"]), 1)
        report = json.loads(next(Path("Saved").rglob("results.json")).read_text())
        self.assertEqual([r["result"] for r in report["stages"]], ["ERROR", "SKIP"])

    def test_package_layout(self):
        folder = Path("Archive with spaces/Windows")
        launcher = self.write(folder / "RTSmachine.exe", "launcher")
        project = folder / "RTSmachine"
        self.write(project / "Binaries/Win64/RTSmachine.exe", "game")
        for name in packaged.EXAMPLES:
            self.write(project / "Scripts" / (name + ".rts"), "RTSStats")
        with self.assertRaisesRegex(ValueError, "pak"):
            packaged.validate_archive(folder)
        self.write(project / "Content/Paks/game.pak", "cooked")
        self.assertEqual(packaged.validate_archive(folder), launcher)
        (project / "Scripts/PreciseMove.rts").write_bytes(b"")
        with self.assertRaisesRegex(ValueError, "PreciseMove"):
            packaged.validate_archive(folder)

    def test_package_capture(self):
        folder = Path("game")
        path = self.write(folder / "Saved/Screenshots/Windows/shot.png", "invalid")
        with self.assertRaises(ValueError):
            packaged.validate_capture(folder)
        prefix = b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR"
        path.write_bytes(prefix + bytes.fromhex("00000500000002d0"))
        with self.assertRaises(ValueError):
            packaged.validate_capture(folder)
        path.write_bytes(prefix + bytes.fromhex("0000064000000384"))
        packaged.validate_capture(folder)
        for platform in ("Mac", "Linux"):
            with self.assertRaises(ValueError):
                packaged.validate_capture(folder, platform)
            native = self.write(folder / "Saved/Screenshots" / platform / "shot.png", "")
            native.write_bytes(path.read_bytes())
            packaged.validate_capture(folder, platform)

    def test_package_evidence(self):
        markers = [packaged.ASSETS, "Snapshot match"]
        good = "\n".join(markers)
        packaged.validate_log(good, markers)
        for bad in (markers[0], markers[1], good + "\nBroadcastNetworkFailure",
                    good + "\nLogTemp: Error: failed", good + "\nRTS preview mesh or tint unavailable"):
            with self.assertRaises(ValueError):
                packaged.validate_log(bad, markers)

    def test_integration_plan(self):
        _, stages, _ = runner.options(["integration"])
        self.assertEqual(list(stages), ["portable", "framework", "build", "content", "quick-automation",
                                        "package-build", "presentation-compare"])
        self.assertEqual(list(runner.options(["integration", "--skip-build"])[1]),
                         ["portable", "framework", "content", "quick-automation", "presentation-compare"])

    def test_patrol_evidence(self):
        text = ("RTS game selected id=PolarField host=0\nRTS presentation game=PolarField overrides=0\n"
                "RTS theme id=Glacier library=BasicForms models=1\nRTS mission initialized id=OperationNorthernPass version=2\n"
                "RTS Patrol timing frames=130 p50_ms=5.000 p95_ms=12.000 max_ms=70.000\n"
                "Victory | Match ended winner=P1 tick=99 objective=0 rule=PassSecured\n")
        for i, marker in enumerate(("Ridge", "Beacon", "Extraction"), 1):
            text += f"RTS tactical SectorMap 1600x900 checkpoint {marker}\nOrder {i}: Submitted 1\nOrder {i}: Accepted\n"
        self.assertEqual(integration.patrol(text, "PolarField")["p95_ms"], 12)
        for a, b in (("p95_ms=12", "p95_ms=2"), ("130", "12"), ("Beacon", "Ridge"),
                     ("Accepted", "Forbidden"), ("P1", "P2"), ("Glacier", "Ember")):
            with self.assertRaises(ValueError):
                integration.patrol(text.replace(a, b), "PolarField")

    def test_interface_evidence(self):
        trace = ("RTS interface controller row=2 label=Recruit Surveyor\n"
                 "resources=15 page=5 lastCost=15 order=Recruit Surveyor enabled=1\n"
                 "RTS HUD action=Train unit=1\nProduction completed | Ore 499/1000 | Ink 485/1000")
        packaged.check_interface(trace, "Exchange")
        blocked = ("RTS interface controller row=2\n"
                   "order=Recruit Field Rig enabled=0 hint=Requires rule licensed")
        packaged.check_interface(blocked, "Research")
        for entry, broken in (("Exchange", trace.replace("page=5", "page=1")),
                              ("Research", blocked + "\nProduction reserved")):
            with self.assertRaises(ValueError):
                packaged.check_interface(broken, entry)

    def test_planner_evidence(self):
        trace = ("AI East=Prospector decisions=2 moves=1 attacks=0 rejected=0\n"
                 "Strategy East=Prospector research=0 builds=0 training=0 gathers=2\n"
                 "AI East=Prospector decisions=40 moves=4 attacks=1 rejected=0\n"
                 "Strategy East=Prospector research=0 builds=0 training=3 gathers=2\n")
        packaged.check_planner(trace, "Prospector")
        for bad in ("", trace + trace, trace.replace("training=3", "training=0"),
                    trace.replace("attacks=0", "attacks=1"), trace.replace("rejected=0", "rejected=1")):
            with self.assertRaises(ValueError):
                packaged.check_planner(bad, "Prospector")

    def test_reference_suite(self):
        with patch.object(desktop, "HOST", "Windows"):
            _, plan, _ = runner.options(["reference-games", "--skip-build"])
            self.assertEqual(list(plan), ["framework", "independent-packages", "reference-games"])
            _, plan, _ = runner.options(["reference-games"])
            self.assertEqual(list(plan), ["framework", "build", "package-build", "independent-packages", "reference-games"])

    def test_package_checkpoint(self):
        for start in (0, 1):
            state = f"tick={start+1} hash=123456789ABCDEF0"
            saved = f"RTS history recording tick={start}\nRTS saved slot=shared {state}"
            loaded = (f"RTS loaded slot=shared {state}\n"
                      f"RTS history verified tick={start+1} inputs=0 hash=123456789ABCDEF0")
            independent.checkpoint(saved, loaded)
            for bad in ("", loaded + "\n" + loaded, loaded.replace("ABC", "FFF", 1),
                        loaded.replace("inputs=0", "inputs=1"), loaded.replace("tick=", "tick=9")):
                with self.assertRaises(ValueError):
                    independent.checkpoint(saved, bad)
            with self.assertRaises(ValueError):
                independent.checkpoint(saved.replace("shared tick=", "shared tick=8"))

    def test_reference_game_evidence(self):
        trace = ("RTS manifest id=CourierKit game=Courier entry=Route\n"
                 "RTS systems combat=0 abilities=0 ai=0\nRunning script CartRoute\n"
                 "K801 XYZ (260.000, 0.000, 0.000)\nK801 XYZ (260.000, 260.000, 0.000)\n"
                 "Script complete\nRTS state tick=23 hash=AA55EF671EA5905C\n")
        self.assertEqual(reference_games.validate("Courier", trace), "AA55EF671EA5905C")
        for bad in (trace + trace, trace.replace("tick=23", "tick=24"), trace.replace("combat=0", "combat=1"),
                    trace.replace("260.000", "259.000"), trace + "LogTemp: Error: broken"):
            with self.assertRaises(ValueError):
                reference_games.validate("Courier", bad)

    def test_reference_game_profiles(self):
        configs = []
        for name, (root, _, _, script, _, _) in reference_games.CASES.items():
            spec = json.loads((independent.ROOT / "Packages" / (name + ".json")).read_text())
            self.assertEqual((spec["manifest"], spec["scripts"]), (root, [script]))
            self.assertTrue((independent.ROOT / "Scripts" / (script + ".rts")).is_file())
            configs.append(spec)
        self.assertEqual(len(independent.profiles(configs)), 4)

    def test_independent_definitions(self):
        spec = {"schema": 1, "manifest": "Sample", "profile": "Desk", "scripts": ["Demo"]}
        self.assertEqual(independent.profiles([spec]), {"desk": spec})
        for change in ({"schema": True}, {"schema": 2}, {"extra": 0}, {"profile": "../Desk"},
                       {"manifest": ""}, {"scripts": ["Test", "test"]}, {"scripts": ["Bad/Path"]}):
            with self.assertRaises(ValueError):
                independent.definition(dict(spec, **change))
        with self.assertRaises(ValueError):
            independent.profiles([spec, dict(spec, profile="DESK", manifest="Other")])

    def test_independent_package_plan(self):
        with tempfile.TemporaryDirectory() as name:
            folder = Path(name)
            (folder / "One.uasset").touch()
            key = "1" * 32
            self.assertEqual(independent.plan([key, "/Game/One"], folder),
                             (key, {"/Game/One": Path("One.uasset")}))
            for rows in ([], [key], ["abc", "/Game/One"], [key, "/Game/../One"],
                         [key, "/Game/Missing"], [key, "/Game/One", "/Game/One"]):
                with self.assertRaises(ValueError):
                    independent.plan(rows, folder)

    def test_package_container_audit(self):
        entry = 'LogIoStore: Display: "../../../RTSmachine/Content/Worlds/A.umap" offset: 7'
        assets = {"A": Path("Worlds/A.umap")}
        independent.audit(entry, assets, ["One.rts"], ["One"])
        for listing, scripts in (("", ["One.rts"]), (entry, []), (entry, ["One.rts", "Extra.rts"]),
                                 (entry + entry.replace("A.umap", "Other.uasset"), ["One.rts"])):
            with self.assertRaises(ValueError):
                independent.audit(listing, assets, scripts, ["One"])

    def test_extension_parity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            row = "RTS state tick=1 hash=123456789ABCDEF0\n"
            for target in integration.TARGETS:
                (root / f"{target}-ExtensionLab.log").write_text(row * 2)
            self.assertEqual(integration.extension_parity(root), "123456789ABCDEF0")
            other = row.replace("ABC", "DEF")
            for broken in ("", row, row * 3, row + other, other * 2):
                (root / "package-ExtensionLab.log").write_text(broken)
                with self.assertRaises(ValueError):
                    integration.extension_parity(root)

    def test_scenario_parity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            def state(value):
                return f"RTS state tick=1 hash={value:016X}\n"
            for index, entry in enumerate(("CrossSupply", "LongSupply", "CrossRush", "SplitWatch")):
                for target in integration.TARGETS:
                    (root / f"{target}-ScenarioLab-{entry}.log").write_text(state(index) * 2)
            self.assertEqual(len(integration.scenario_parity(root)), 4)
            for broken in ("", state(0), state(0) + state(1), state(2) * 2):
                (root / "package-ScenarioLab-CrossSupply.log").write_text(broken)
                with self.assertRaises(ValueError):
                    integration.scenario_parity(root)
            for target in integration.TARGETS:
                (root / f"{target}-ScenarioLab-CrossSupply.log").write_text(state(1) * 2)
            with self.assertRaises(ValueError):
                integration.scenario_parity(root)

    def test_order_parity(self):
        trace = ("RTS state tick=13 hash=0123456789ABCDEF\n"
                 "RTS history verified tick=13 inputs=3 hash=0123456789ABCDEF\n")
        self.assertEqual(integration.order_parity([trace] * 4), "0123456789ABCDEF")
        for bad in ("", trace + trace, trace.replace("inputs=3", "inputs=2"),
                    trace.replace("ABCDEF", "ABCDE0", 1), trace.replace("ABCDEF", "ABCDE0")):
            with self.assertRaises(ValueError):
                integration.order_parity([trace, bad])

    def test_ridge_evidence(self):
        text = ("RTS game selected id=CinderField host=0\nRTS presentation game=CinderField overrides=0\n"
                "RTS theme id=Ember library=BasicForms models=1\nRTS map=Ridge world=RelayWorld level=/Game/Levels/RelayDeck\n"
                "Script complete\nOrder 1: Accepted\nRTS state tick=22 hash=0123456789ABCDEF\n"
                "RTS state tick=23 hash=0123456789ABCDE0\n")
        self.assertEqual(len(integration.ridge(text, "CinderField")), 2)
        for bad in (text + text, text.replace("23 hash", "22 hash"), text.replace("ABCDE0", "ABCDEF"),
                    text + "RTS theme fallback"):
            with self.assertRaises(ValueError):
                integration.ridge(bad, "CinderField")

    def test_presentation_divergence(self):
        rows = {f"{t}-{g}": dict(hashes={"22": "A", "23": "B"}, p95_ms=10, accents={"map": 500})
                for t in integration.TARGETS for g in integration.GAMES}
        row = rows["package-CinderField"]
        row["p95_ms"] = 15
        self.assertEqual(integration.compare(rows)["CinderField"], 5)
        row["accents"]["map"] = 100
        with self.assertRaises(ValueError):
            integration.compare(rows)
        row["accents"]["map"] = 500
        row["hashes"]["23"] = "C"
        with self.assertRaises(ValueError):
            integration.compare(rows)

    def test_presentation_capture(self):
        try:
            from PIL import Image
        except ImportError:
            self.skipTest("Pillow needed for integration only")
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "shot.png"
            image = Image.new("RGB", (1600, 900), "black")
            image.save(path)
            with self.assertRaises(ValueError):
                integration.coverage(path, "PolarField")
            Image.new("RGB", (1600, 900), (40, 220, 200)).save(path)
            with self.assertRaises(ValueError):
                integration.coverage(path, "PolarField")
            # A line through the world outside the tactical panel must not pass.
            image.paste((40, 220, 200), (1200, 0, 1210, 900))
            image.save(path)
            with self.assertRaises(ValueError):
                integration.coverage(path, "PolarField")
            image.paste((40, 220, 200), (1250, 0, 1260, 900))
            image.save(path)
            self.assertGreater(integration.coverage(path, "PolarField")["map"], 80)
            with self.assertRaises(ValueError):
                integration.coverage(path, "CinderField")

    def test_presentation_plan(self):
        _, stages, _ = runner.options(["presentation"])
        expected = ["portable", "framework", "build", "content", "quick-automation",
                    "quick-runtime", "quick-game-definitions", "quick-entity-catalog", "quick-animation", "quick-worlds", "quick-terrain", "quick-effects", "quick-audio", "quick-front-end", "quick-themes", "quick-replay", "full-game-definitions", "full-worlds", "full-terrain", "full-effects", "full-audio", "full-reference-content", "full-authoring", "full-multiplayer-ui", "full-settings", "full-tactical-map", "full-tactical-sight", "full-hud"]
        self.assertEqual(list(stages), expected)
        expected.remove("build")
        self.assertEqual(list(runner.options(["presentation", "--skip-build"])[1]), expected)

    def test_production_plan(self):
        args, stages, limits = runner.options(["production"])
        self.assertEqual(list(stages), list(production.STAGES))
        self.assertFalse(args.skip_build)
        self.assertEqual(limits["scale"], 900)
        with self.assertRaises(SystemExit):
            runner.options(["production", "--skip-build"])
        rows = [dict(stage=name, result="PASS", exit_code=0) for name in production.STAGES[:-1]]
        report = dict(suite="production", build="incremental", planned=list(stages), stages=rows)
        production.check_plan(report)
        for invalid in (rows[:-1], rows[::-1], rows + rows[:1], [dict(rows[0], result="SKIP")] + rows[1:]):
            with self.assertRaises(ValueError):
                production.check_plan(dict(report, stages=invalid))

    def test_production_duel(self):
        host = ("RTS game selected id=IronFront host=1\nStrategy configured CrownCrossing practice=0\n"
                "Faction seat=West id=Alchemists\nDefeat")
        client = "Faction seat=East id=Infernal\nSnapshot match\nVictory"
        end = " | Match ended winner=P2 tick=475 objective=12 mode=KingOfTheHill holder=2 hold=100/100"
        self.assertEqual(production.duel(host + end, client + end)["tick"], 475)
        for bad in (end.replace("475", "476"), end.replace("P2", "P1"), end + "\nSnapshot mismatch",
                    end.replace("100/100", "99/100")):
            with self.assertRaises(ValueError):
                production.duel(host + end, client + bad)

    def test_production_recovery(self):
        start, finish = "A" * 16, "B" * 16
        prefix = "RTS game selected id=IronFront host=0\nStrategy configured BastionWatch practice=1\n"
        first = "RTS state tick=1 hash=" + start + "\n"
        last = "RTS state tick=21 hash=" + finish + "\n"
        empty = "RTS state tick=0 hash=" + "C" * 16 + "\n"
        trade = "Trade 1 type 5: Reserved\n"
        baseline = (prefix + "RTS saved slot=drill tick=1 hash=" + start + "\n" + first + trade + last +
                    "RTS saved slot=drill tick=21 hash=" + finish)
        backup = f"RTS loaded slot=drill tick=1 hash={start} backup=1\n"
        verified = f"RTS history verified tick=21 inputs=1 hash={finish}\n"
        recovery = (prefix + empty + "RTS load rejected: corrupt or incompatible match\n" + empty + backup + first +
                    "RTS history recording tick=1\n" + trade + "RTS history stopped start=1 end=21 inputs=1\n" +
                    verified + "RTS history saved slot=drill\n" + last + "RTS snapshot verified schema=1 tick=21 bytes=12")
        replay = (prefix + backup + first + verified + "RTS replay paused tick=11 range=1-21\nRTS replay read-only\n"
                  "RTS replay paused tick=21 range=1-21\nRTS replay closed\n" + first)
        self.assertEqual(production.continuity(baseline, recovery, replay)["final_hash"], finish)
        for bad in (recovery.replace(finish, start), recovery.replace(empty, first, 1),
                    recovery.replace("backup=1", "backup=0"), recovery.replace(trade, ""),
                    recovery.replace("inputs=1", "inputs=0")):
            with self.assertRaises(ValueError):
                production.continuity(baseline, bad, replay)
        for bad in (replay.replace(first, last, 1), replay.replace("read-only", "open"), replay.replace(finish, start)):
            with self.assertRaises(ValueError):
                production.continuity(baseline, recovery, bad)

    def test_scale_plan(self):
        _, stages, limits = runner.options(["scale"])
        self.assertEqual(list(stages), ["portable", "framework", "scale"])
        self.assertEqual(limits["scale"], 900)
        self.assertNotIn("scale", runner.options(["quick"])[1])

    def test_scale_reports(self):
        rows = [f"{name} {units} {' '.join(map(str, totals))} 0 20 30 40 0123456789abcdef"
                for (name, units), totals in scale.EXPECTED.items()]
        text = "\n".join(rows)
        self.assertEqual(scale.report(text, text)["largest_march_within_p95_budget"], 4096)
        slow = text.replace("4096 243 983040 4096 0 0 20 30 40", "4096 243 983040 4096 0 20 20 51000 60000")
        self.assertEqual(scale.report(text, slow)["largest_march_within_p95_budget"], 1024)
        for bad in ("", text+"\n"+rows[0], text.replace("72000", "71999"),
                    text.replace("512 512", "511 513"), text.replace("30 40", "nan 40"),
                    text.replace("30 40", "30 60000"), text.replace("abcdef", "abcdfe")):
            with self.assertRaises(ValueError):
                scale.report(text, bad)

    def test_movement_profile(self):
        text = "".join(f"{n} {traffic} 12 20\n" for n in (2, 64, 256) for traffic in (0, 1))
        self.assertEqual(performance.movement(text)[64]["traffic_p95_us"], 20)
        for invalid in ("", text+text, text.replace("12", "nan"), text.replace("20", "11"),
                        text.replace("64", "65"), text.replace("20", "inf")):
            with self.assertRaises(ValueError):
                performance.movement(invalid)

    def test_repeat_comparison(self):
        sizes = (2, 64, 256)
        client = "".join(f"Received Snapshot tick=8 entities={n}\n" for n in sizes)
        host = 'Metadata set : platform="Windows"\\ntaken with size: 1600 x 900\\n' + "".join(
            f"RTS_PERF count={n} seconds=5 ticks=100 tick_us=5 frames=300 p95_ms=10 "
            f"resident_bytes=2097152 out_bytes=300 ramp_bytes={0 if n==2 else n} advances=98 advance_p95_us=12\n"
            for n in sizes)
        for invalid in ("advances=101", "advances=1", "advances=0"):
            with self.assertRaises(ValueError):
                performance.summarize(host.replace("advances=98", invalid), client)
        with self.assertRaises(ValueError):
            performance.summarize(host, client + "Snapshot mismatch")
        with tempfile.TemporaryDirectory() as tmp:
            paths = [Path(tmp) / str(i) for i in range(6)]
            for path, timing in zip(paths, (10, 12, 200, 5, 6, 7)):
                path.mkdir()
                (path / "host.txt").write_text(host)
                (path / "client.txt").write_text(client)
                (path / "movement.txt").write_text("".join(
                    f"{n} {flag} {timing} 250\n" for n in sizes for flag in (0, 1)))
            report = performance.compare(paths[:3], paths[3:])
            self.assertEqual(report["medians"][2]["traffic_median_us"]["change_pct"], -50)
            self.assertIsNone(report["medians"][0]["ramp_bytes"]["change_pct"])
            for other in (paths[:3], paths[3:5]):
                with self.assertRaises(ValueError):
                    performance.compare(paths[:3], other)

            (paths[-1] / "host.txt").write_text(host.replace("Windows", "Mac"))
            with self.assertRaisesRegex(ValueError, "metadata"):
                performance.compare(paths[:3], paths[3:])

    def test_performance_plan(self):
        _, stages, _ = runner.options(["performance"])
        self.assertEqual(list(stages), ["portable", "framework", "build", "performance"])
        self.assertNotIn("performance", runner.options(["full"])[1])
        self.assertNotIn("build", runner.options(["performance", "--skip-build"])[1])

    def test_performance_samples(self):
        counts = (2, 64, 256)
        host = "taken with size: 1600 x 900\n" + "".join(
            f"RTS_PERF count={n} seconds=5 ticks=100 tick_us=3.5 frames=300 "
            "p95_ms=19 resident_bytes=1048576 out_bytes=500 ramp_bytes=25\n"
            for n in counts)
        client = "".join(f"Received Snapshot tick=12 entities={n}\n" for n in counts)
        sample = performance.summarize(host, client)["samples"][1]
        self.assertEqual((sample["fps"], sample["resident_mib"], sample["out_bytes_per_second"]),
                         (60, 1, 100))
        for broken in ("", host + host, host.replace("1600", "800"),
                       host.replace("tick_us=3.5", "tick_us=nan"),
                       host.replace("ticks=100", "ticks=50 ticks=100"),
                       host.replace("seconds=5", "seconds=4"),
                       host.replace("ramp_bytes=25", "ramp_bytes=0")):
            with self.assertRaises(ValueError):
                performance.summarize(broken, client)
        with self.assertRaises(ValueError):
            performance.summarize(host, client.replace("entities=64", "entities=6"))

    def test_display_evidence(self):
        stage = Path(__file__).resolve().parent / "full/display.sh"
        self.write("Tests/Regression/ue.sh", """
run_editor() {
  local width height arg
  for arg in "$@"; do
    case "$arg" in
      -ResX=*) width=${arg#*=} ;;
      -ResY=*) height=${arg#*=} ;;
    esac
  done
  {
    echo "RTS actual viewport ${width}x${height}"
    if [[ $MOCK != missing ]]; then echo "RTS HUD bounds passed ${width}x${height}"; fi
    echo "RTS selection viewport checks passed"
  } > "$RTS_CASE_DIR/output.txt"
  if [[ $MOCK == resized ]]; then echo "RTS actual viewport 1x1" > "$RTS_CASE_DIR/output.txt"; fi
}
""")
        for mode in ("ok", "resized", "missing"):
            with self.subTest(mode=mode):
                result = subprocess.run(
                    [os.environ["RTS_BASH"], "-euo", "pipefail", stage.as_posix()],
                    env=dict(os.environ, RTS_CASE_DIR=mode, MOCK=mode),
                    capture_output=True, text=True)
                self.assertEqual(result.returncode == 0, mode == "ok", result.stderr)
                if mode == "ok":
                    self.assertEqual(len(list(Path(mode).glob("*/output.txt"))), 8)
                else:
                    self.assertIn("Missing RTS", result.stderr)

    def test_discovery_and_timeout_precedence(self):
        self.write("Tests/Regression/quick/new case.sh", "exit 0")
        self.write("Tests/Regression/full/other.sh", "exit 0")
        _, stages, limits = runner.options(["quick", "--timeout", "25", "--timeout", "build=90"])
        self.assertIn("quick-new case", stages)
        self.assertNotIn("full-other", stages)
        self.assertEqual((limits["build"], limits["portable"]), (90, 25))
        self.assertIn("full-other", runner.options(["full"])[1])

    def test_invalid_configuration(self):
        for args in (["--timeout", "0"], ["--timeout", "unknown=5"],
                     ["--rebuild", "--skip-build"], ["portable", "--rebuild"]):
            with self.subTest(args=args), self.assertRaises(SystemExit) as error:
                runner.options(args)
            self.assertEqual(error.exception.code, 2)

    def test_success_and_unique_reports(self):
        for _ in range(2):
            self.assertEqual(runner.main(["portable"]), 0)
        reports = list(Path("Saved").rglob("results.json"))
        self.assertEqual(len(reports), 2)
        for path in reports:
            report = json.loads(path.read_text())
            self.assertEqual(report["status"], "PASS")
            self.assertEqual(report["stages"][0]["exit_code"], 0)

    def test_missing_dependency_retains_report(self):
        Path("Tests/model.cpp").unlink()
        self.assertEqual(runner.main(["portable"]), 1)
        report = json.loads(next(Path("Saved").rglob("results.json")).read_text())
        self.assertEqual(report["status"], "FAIL")
        self.assertEqual(report["stages"][0]["result"], "ERROR")
        self.assertIn("Tests/model.cpp", report["stages"][0]["reason"])

    def test_failed_build_blocks_stale_binaries(self):
        with patch.object(runner, "plan", return_value={"build": None, "quick-next": Path("next.sh")}):
            self.assertEqual(runner.main(["quick", "--rebuild"]), 1)
        report = json.loads(next(Path("Saved").rglob("results.json")).read_text())
        self.assertEqual([r["result"] for r in report["stages"]], ["ERROR", "SKIP"])
        self.assertIn("Rebuild.bat", report["stages"][0]["reason"])

    def test_failed_stage_preserves_artifacts_and_continues(self):
        first = self.write("first.sh", 'echo trace > "$RTS_CASE_DIR/proof"; echo why; exit 7')
        second = self.write("second.sh", "echo continued")
        def bash_stage(name, path, args, env):
            return [env["RTS_BASH"], "-euo", "pipefail", str(path)]

        with patch.object(runner, "prepare", bash_stage), \
                patch.object(runner, "plan", return_value={"first": first, "second": second}):
            self.assertEqual(runner.main(["quick", "--skip-build"]), 1)
        path = next(Path("Saved").rglob("results.json"))
        rows = json.loads(path.read_text())["stages"]
        self.assertEqual([r["result"] for r in rows], ["FAIL", "PASS"])
        self.assertEqual(rows[0]["exit_code"], 7)
        self.assertIn("why", (path.parent / "first.log").read_text())
        self.assertTrue((path.parent / "first/proof").exists())
        self.assertIn("PASS", (path.parent / "results.tsv").read_text())

    def test_timeout_contains_descendants(self):
        self.write("check.sh", 'echo started; (sleep 2; echo leaked > orphan) & wait')
        self.assertEqual(runner.main(["portable", "--timeout", "1"]), 1)
        path = next(Path("Saved").rglob("results.json"))
        row = json.loads(path.read_text())["stages"][0]
        self.assertEqual(row["result"], "TIMEOUT")
        self.assertIn("started", (path.parent / row["log"]).read_text())
        time.sleep(1.5)
        self.assertFalse(Path("orphan").exists())

    def test_automation_results(self):
        names = "AIFramework Abilities Animation Briefing Camera Campaign CampaignAuthoring Capabilities ClientView Combat CommandHistory Construction ContentValidation Delivery Diagnostics Dialogue Diplomacy Economy EditorTools EntityCatalog Factions Formations GameDefinitions GameModes Gamepad Harvest Health Intelligence LargeScale Lifecycle Lobby Mission MissionActions MissionAuthoring MissionIntegration MissionObjectives MissionOutcomes MissionRegions MissionRoster MissionState MissionTriggers MissionView Movement Navigation Outcome PlayerSessions Presentation Production Reconnection Reference ReplayViewer Research RuntimeContract SaveLoad Scripts Selection Serialization SharedPlayback Snapshots Spatial StatusEffects StrategicAI StrategyAuthoring StrategyBrowser StrategyIntegration Territory Themes Upgrades Visibility Visuals Worlds Terrain Effects Audio FrontEnd CommandHUD TacticalMap Settings MultiplayerUI Authoring ReferenceContent GameManifests Registries Systems ResourceCatalogs Composition Orders Conditions Scenarios CatalogAI DynamicInterfaces Extensions IndependentPackages ReferenceGames".split()
        lines = ["Test Completed. Result={Success} Path={RTS.Foundation." + name + "}" for name in names]
        def passes(records, count):
            text = f"Found {count} automation tests based on '^RTS.'\n" + "\n".join(records) + "\n"
            return subprocess.run(["awk", "-f", CHECKER.as_posix()], input=text, text=True,
                                  capture_output=True).returncode == 0
        self.assertTrue(passes(lines, len(names)))
        self.assertTrue(passes(lines + ["Test Completed. Result={Success} Path={RTS.Other.New}"], len(names)+1))
        self.assertFalse(passes([], 0))
        self.assertFalse(passes(lines[1:], len(names)-1))
        self.assertFalse(passes(lines, len(names)+1))
        self.assertFalse(passes(lines + lines[:1], len(names)+1))
        self.assertFalse(passes([lines[0].replace("Success", "Fail")] + lines[1:], len(names)))


class PhaseNineTests(unittest.TestCase):
    def test_native_plans(self):
        for host in ("Mac", "Linux", "Windows"):
            with patch.object(desktop, "HOST", host):
                _, plan, _ = runner.options(["phase9"])
            report = dict(platform=host, suite="phase9", planned=list(plan),
                          stages=[dict(stage=k, result="PASS") for k in list(plan)[:-1]])
            self.assertIn("scale", phase9.stages(report, host))
            self.assertEqual("reference-games" in plan, host == "Windows")
            report["stages"][0]["result"] = "SKIP"
            with self.assertRaises(ValueError):
                phase9.stages(report, host)
            report["stages"].pop(0)
            with self.assertRaises(ValueError):
                phase9.stages(report, host)
        with self.assertRaises(SystemExit):
            runner.options(["phase9", "--skip-build"])

    def test_outcome_drift(self):
        data = dict(platform="Windows", runs={k: dict(hashes=v) for k, v in phase9.BASELINE["fields"].items()},
                    **phase9.BASELINE["controls"])
        phase9.controls(data, "Windows")
        data["rule_hash"] = "0" * 16
        with self.assertRaisesRegex(ValueError, "rule_hash"):
            phase9.controls(data, "Windows")
        with self.assertRaisesRegex(ValueError, "reference outcomes"):
            phase9.packages(dict(hashes={}), None)

    def test_repeatable_but_changed_simulation(self):
        with self.assertRaisesRegex(ValueError, "scale checkpoints"):
            phase9.checkpoints({"runs": [[dict(scenario="march", units=4096, checkpoints="0"*16)]] * 2})

    def test_native_fingerprints_stay_scoped(self):
        windows = phase9.reference_hashes("Windows")
        mac = phase9.reference_hashes("Mac")
        self.assertEqual([k for k in windows if mac[k] != windows[k]], ["Courier"])
        self.assertEqual(windows, phase9.BASELINE["hashes"])
        data = dict(platform="Mac", runs={k: dict(hashes=v) for k, v in phase9.BASELINE["fields"].items()},
                    **phase9.BASELINE["controls"])
        with self.assertRaisesRegex(ValueError, "planner_hashes"):
            phase9.controls(data, "Mac")
        data["planner_hashes"] = dict(data["planner_hashes"], Harvest="970A92101830F30B")
        phase9.controls(data, "Mac")
        data["platform"] = "Windows"
        with self.assertRaisesRegex(ValueError, "planner_hashes"):
            phase9.controls(data, "Windows")

    def test_recheck_cannot_skip_runtime_failure(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            report = dict(status="FAIL", failures=1, stages=[dict(stage="quick-markets", result="FAIL")])
            (root / "results.json").write_text(json.dumps(report), encoding="utf8")
            with self.assertRaisesRegex(ValueError, "analysis failure"):
                phase9.collect(root / "phase9-evidence", "Mac", True)
            with self.assertRaisesRegex(ValueError, "non-Windows"):
                phase9.collect(root / "phase9-evidence", "Windows", True)

    def test_receipt_drift(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for name, receipt in phase9.BASELINE["packages"].items():
                path = root / name.lower() / "Windows/Package.json"
                path.parent.mkdir(parents=True)
                path.write_text(json.dumps(dict(receipt, registry="0"*32)), encoding="utf8")
            with self.assertRaisesRegex(ValueError, "Courier"):
                phase9.packages(dict(archive=temp, hashes=phase9.BASELINE["hashes"]), root)

    def test_foreign_state(self):
        receipt = phase9.BASELINE["packages"]["Courier"]
        line = "RTS state tick=1 hash=0123456789ABCDEF"
        trace = "\n".join(["RTS package root=CourierKit profile=game_courier registry=" + receipt["registry"],
                           line, "RTS load rejected: corrupt or incompatible match", line,
                           "RTS history rejected: invalid or incompatible recording", line])
        self.assertEqual(phase9.rejection(trace, receipt)["tick"], 1)
        for invalid in (trace.replace("corrupt", "missing"), trace.replace("tick=1", "tick=2", 1),
                        trace[:-1], trace + "\nRTS history verified", trace.replace("CourierKit", "Other")):
            with self.assertRaises(ValueError):
                phase9.rejection(invalid, receipt)


if __name__ == "__main__":
    unittest.main(buffer=True)
