"""Dedicated server and client checks. The regression supervisor owns all children."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

import desktop
from packaged import validate_log


def archive_commands(folder):
    commands = []
    for role in ("Server", "Client"):
        directory = folder / ("Windows" + role)
        name = "RTSmachine" + role + ".exe"
        launcher = directory / name
        for exe in (launcher, directory / "RTSmachine/Binaries/Win64" / name):
            if not exe.is_file() or not exe.stat().st_size:
                raise ValueError(f"Missing native executable: {exe}")
        paks = directory / "RTSmachine/Content/Paks"
        if not any(p.is_file() and p.stat().st_size for p in paks.glob("*.pak")):
            raise ValueError(f"Missing cooked {role} pak")
        commands.append([str(launcher)])
    return commands


def fingerprints(commands):
    result = {}
    for command in commands:
        launcher = Path(command[0])
        binary = launcher.parent / "RTSmachine/Binaries/Win64" / launcher.name
        digest = hashlib.sha256()
        with binary.open("rb") as stream:
            for block in iter(lambda: stream.read(1048576), b""):
                digest.update(block)
        result[binary.name] = digest.hexdigest()
    if len(set(result.values())) != 2:
        raise ValueError("Server and Client binaries must differ")
    return result


def validate(server, clients):
    validate_log(server, ["Dedicated authority ready", "Arrived   #1", "Arrived   #2"])
    joins = re.findall(r"Dedicated join player=(-?\d+) slot=(\d+) local=(\d+)", server)
    if (len(joins) != 2 or len({j[0] for j in joins}) != 2 or
            [j[1:] for j in joins] != [("0", "0"), ("1", "0")]):
        raise ValueError(f"Expected two distinct remote players: {joins}")
    if len(clients) != 2:
        raise ValueError("Expected two client logs")
    owned = []
    for text in clients:
        validate_log(text, ["Order 1: Forbidden or missing target", "Order 2: Accepted",
                            "Dedicated moves converged", "Snapshot match"])
        claims = re.findall(r"Dedicated owned starter (\d+)", text)
        if len(claims) != 1 or "Snapshot mismatch" in text:
            raise ValueError("Expected one starter and consistent snapshots per client")
        owned.extend(claims)
    if sorted(owned) != ["1", "2"]:
        raise ValueError(f"Expected different owned starters: {owned}")


def validate_pass(server, client):
    validate_log(server, ["Dedicated authority ready", "RTS mission initialized id=OperationNorthernPass",
                          "Mission human slot=West", "Mission outcome rule=PassSecured"])
    validate_log(client, ["Pass route complete", "Victory | Match ended", "Snapshot match"])
    if "Snapshot mismatch" in client:
        raise ValueError("Pass snapshot diverged")
    gates = re.findall(r"Mission trigger (Ridge|Beacon|Extraction) fired tick=", server)
    if gates != ["Ridge", "Beacon", "Extraction"]:
        raise ValueError(f"Unexpected route: {gates}")
    pattern = r"Match ended winner=P(\d+) tick=(\d+) objective=0 rule=PassSecured"
    authority = re.search(pattern, server)
    received = re.search(pattern, client)
    if not authority or not received or authority.groups() != received.groups():
        raise ValueError("Missing or inconsistent pass outcome")


def main(mode):
    logs = Path(os.environ["RTS_CASE_DIR"]).resolve()
    port = int(os.environ.get("RTS_TEST_PORT", "17861"))
    if not 1 <= port <= 65535:
        raise ValueError("Invalid RTS_TEST_PORT")
    if mode == "dedicated-editor":
        editor = desktop.editor(Path(os.environ["UE_ROOT"]) / "Engine")
        server = client = [str(editor.resolve()), str(Path("RTSmachine.uproject").resolve())]
        roles = ["-server", "-game"]
    elif mode == "dedicated":
        server, client = archive_commands(Path(os.environ.get("RTS_DEDICATED_ARCHIVE")
                                               or ".out/Dedicated").resolve())
        hashes = fingerprints([server, client])
        roles = ["", ""]
    else:
        raise ValueError(mode)

    def read(name):
        if mode == "dedicated":
            path = logs / (name + ".log")
            return path.read_text(encoding="utf-8", errors="replace") if path.exists() else ""
        return (logs / (name + ".txt")).read_text(encoding="utf-8", errors="replace")

    def launch(name, command, url, flag, *args):
        print(name, command[0], url, flush=True)
        if mode == "dedicated":
            args = (*args, "-abslog=" + str(logs / (name + ".log")), "-FORCELOGFLUSH")
        with (logs / (name + ".txt")).open("wb") as output:
            return subprocess.Popen(command + [url] + ([flag] if flag else []) + [
                "-NullRHI", "-NoSound", "-Unattended", "-NoSplash", "-NoP4", "-stdout",
                "-NoAutoConnect", "-nopause", f"-UserDir={logs / name}",
                "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False",
                *args], stdout=output, stderr=subprocess.STDOUT)

    host = launch("server", server, "/Engine/Maps/Entry", roles[0], f"-port={port}",
                  "-MULTIHOME=127.0.0.1", "-seconds=150" if mode == "dedicated" else "-seconds=75")
    for _ in range(120):
        if "Dedicated authority ready" in read("server") or host.poll() is not None:
            break
        time.sleep(1)
    validate_log(read("server"), ["Dedicated authority ready"])
    peers = {name: launch(name, client, f"127.0.0.1:{port}", roles[1],
                          "-RTSDedicatedSmoke", "-seconds=35",
                          *(["-RTSPadTest=5"] if name == "first" else [])) for name in ("first", "second")}
    for name, proc in [*peers.items(), ("server", host)]:
        if proc.wait():
            raise RuntimeError(f"{name} exited with {proc.returncode}")
    validate(read("server"), [read(name) for name in peers])
    validate_log(read("first"), ["Gamepad order Move"])
    print("Two independent remote players converged on dedicated authority", flush=True)

    # Reuse the port only after the compatibility session has exited.
    host = launch("pass-server", server, "/Engine/Maps/Entry", roles[0], f"-port={port}",
                  "-MULTIHOME=127.0.0.1", "-RTSMission=OperationNorthernPass",
                  "-seconds=120" if mode == "dedicated" else "-seconds=75")
    for _ in range(120):
        if "Dedicated authority ready" in read("pass-server") or host.poll() is not None:
            break
        time.sleep(1)
    validate_log(read("pass-server"), ["Dedicated authority ready"])
    peer = launch("pass-client", client, f"127.0.0.1:{port}", roles[1], "-RTSPassSmoke", "-RTSPadTest=4", "-seconds=35")
    for name, proc in (("pass-client", peer), ("pass-server", host)):
        if proc.wait():
            raise RuntimeError(f"{name} exited with {proc.returncode}")
    validate_pass(read("pass-server"), read("pass-client"))
    validate_log(read("pass-client"), ["Gamepad order Move"])
    if mode == "dedicated":
        (logs / "verified-binaries.json").write_text(json.dumps(hashes, indent=2), encoding="utf-8")
    print("Dedicated mission route, winner, end tick and snapshot verified")


if __name__ == "__main__":
    main(sys.argv[1])
