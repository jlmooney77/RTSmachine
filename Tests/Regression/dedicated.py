"""Three-process Win64 test. The regression supervisor owns all children."""
import os
from pathlib import Path
import re
import subprocess
import sys
import time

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
        commands.append([str(launcher)])
    return commands


def validate(server, clients):
    validate_log(server, ["Dedicated authority ready", "Arrived   #1", "Arrived   #2"])
    joins = re.findall(r"Dedicated join player=(-?\d+) slot=(\d+) local=(\d+)", server)
    if (len(joins) != 2 or len({j[0] for j in joins}) != 2 or
            [j[1:] for j in joins] != [("0", "0"), ("1", "0")]):
        raise ValueError(f"Expected two distinct remote players: {joins}")
    owned = []
    for text in clients:
        validate_log(text, ["Order 1: Forbidden or missing target", "Order 2: Accepted",
                            "Dedicated moves converged", "Snapshot match"])
        owned.extend(re.findall(r"Dedicated owned starter (\d+)", text))
    if sorted(owned) != ["1", "2"]:
        raise ValueError(f"Expected different owned starters: {owned}")


def main(mode):
    logs = Path(os.environ["RTS_CASE_DIR"]).resolve()
    port = int(os.environ.get("RTS_TEST_PORT", "17861"))
    if not 1 <= port <= 65535:
        raise ValueError("Invalid RTS_TEST_PORT")
    if mode == "dedicated-editor":
        editor = Path(os.environ["UE_ROOT"]) / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
        server = client = [str(editor.resolve()), str(Path("RTSmachine.uproject").resolve())]
        roles = ["-server", "-game"]
    elif mode == "dedicated":
        server, client = archive_commands(Path(os.environ.get("RTS_DEDICATED_ARCHIVE")
                                               or ".out/Dedicated").resolve())
        roles = ["", ""]
    else:
        raise ValueError(mode)

    def read(name):
        return (logs / (name + ".txt")).read_text(encoding="utf-8", errors="replace")

    def launch(name, command, url, flag, *args):
        print(name, command[0], url, flush=True)
        with (logs / (name + ".txt")).open("wb") as output:
            return subprocess.Popen(command + [url] + ([flag] if flag else []) + [
                "-NullRHI", "-NoSound", "-Unattended", "-NoSplash", "-NoP4", "-stdout",
                "-NoAutoConnect", "-nopause", f"-UserDir={logs / name}",
                "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False",
                *args], stdout=output, stderr=subprocess.STDOUT)

    host = launch("server", server, "/Engine/Maps/Entry", roles[0], f"-port={port}",
                  "-MULTIHOME=127.0.0.1", "-seconds=75")
    for _ in range(120):
        if "Dedicated authority ready" in read("server") or host.poll() is not None:
            break
        time.sleep(1)
    validate_log(read("server"), ["Dedicated authority ready"])
    peers = {name: launch(name, client, f"127.0.0.1:{port}", roles[1],
                          "-RTSDedicatedSmoke", "-seconds=35") for name in ("first", "second")}
    for name, proc in [*peers.items(), ("server", host)]:
        if proc.wait():
            raise RuntimeError(f"{name} exited with {proc.returncode}")
    validate(read("server"), [read(name) for name in peers])
    print("Two independent remote players converged on dedicated authority")


if __name__ == "__main__":
    main(sys.argv[1])
