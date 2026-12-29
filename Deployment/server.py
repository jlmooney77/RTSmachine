"""Operate one independent Win64 RTSmachine server. Standard library only."""
import argparse
import hashlib
import ipaddress
import json
import os
from pathlib import Path
import re
import shutil
import signal
import socket
import subprocess
import sys
import time
import uuid

ROOT = Path(__file__).resolve().parent
EXE = Path("RTSmachine/Binaries/Win64/RTSmachineServer.exe")
PULSE = re.compile(rb"LogRTS: Display: RTS deployment pulse match=([0-9A-Fa-f]{32}) port=(\d+) mode=(lobby|game) players=(\d+)")
DEFAULT = dict(bind="127.0.0.1", port=7777, mode="lobby", reserved=False, restarts=2)


def settings(data):
    if not isinstance(data, dict) or data.keys() != DEFAULT.keys():
        raise ValueError(f"Expected exactly {list(DEFAULT)}")
    for key, value in DEFAULT.items():
        if type(data[key]) is not type(value):
            raise ValueError(f"Invalid type for {key}")
    addr = ipaddress.IPv4Address(data["bind"])
    if addr.is_multicast or addr.is_unspecified or str(addr) == "255.255.255.255":
        raise ValueError("Choose one local IPv4 interface")
    if not 1 <= data["port"] <= 65535 or not 0 <= data["restarts"] <= 5:
        raise ValueError("Expected port 1–65535 and restarts 0–5")
    if data["mode"] not in ("lobby", "sandbox"):
        raise ValueError("Expected lobby or sandbox")
    return data


def inventory(folder):
    pak = folder / "RTSmachine/Content/Paks"
    for path in [folder / EXE, folder / "RTSmachineServer.exe"]:
        if not path.is_file() or not path.stat().st_size:
            raise ValueError(f"Missing or empty {path}")
    if not any(p.is_file() and p.stat().st_size for p in pak.glob("*.pak")):
        raise ValueError("Missing server pak")
    files = {}
    for path in sorted(folder.rglob("*")):
        if path.is_symlink():
            raise ValueError(f"Unexpected link {path}")
        if path.is_file():
            digest = hashlib.sha256()
            with path.open("rb") as stream:
                for block in iter(lambda: stream.read(1048576), b""):
                    digest.update(block)
            files[path.relative_to(folder).as_posix()] = digest.hexdigest()
    return files


def save(path, data):
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(data, indent=2) + "\n", encoding="utf8")
    # A Windows status reader can briefly hold the previous file open.
    for retry in range(10):
        try:
            tmp.replace(path)
            return
        except PermissionError:
            if retry == 9:
                raise
            time.sleep(.02)


def pack(source, destination):
    source, destination = source.resolve(), destination.resolve()
    if source in destination.parents or source == destination:
        raise ValueError("Keep the bundle outside WindowsServer")
    destination.mkdir(parents=True)
    target = destination / "WindowsServer"
    shutil.copytree(source, target, ignore=shutil.ignore_patterns(
        "Saved", "Identity", "*.key", "*.pub", "roster.txt", "*.pdb", "*.log", "Manifest_DebugFiles*"))
    save(destination / "manifest.json", inventory(target))
    save(destination / "server.json", DEFAULT)
    shutil.copy2(__file__, destination / "server.py")
    shutil.copy2(ROOT / "Deployment.md", destination / "Deployment.md")


def verify(root):
    config = settings(json.loads((root / "server.json").read_text(encoding="utf-8-sig")))
    if inventory(root / "WindowsServer") != json.loads((root / "manifest.json").read_text(encoding="utf8")):
        raise ValueError("Server payload differs from manifest. Restore the trusted bundle.")
    if config["reserved"]:
        keys = [k.strip().lower() for k in (root / "roster.txt").read_text(encoding="utf-8-sig").splitlines() if k.strip()]
        if (not 1 <= len(keys) <= 64 or len(keys) != len(set(keys)) or
                (config["mode"] == "lobby" and len(keys) != 2) or
                any(not re.fullmatch("[a-f0-9]{64}", key) for key in keys)):
            raise ValueError("Invalid public roster")
        config["roster"] = "\n".join(keys) + "\n"
    return config


def command(root, run, config):
    args = [str(root / "WindowsServer" / EXE), "/Engine/Maps/Entry",
            "-NullRHI", "-NoSound", "-Unattended", "-NoSplash", "-NoP4", "-NoCrashDialog",
            "-FORCELOGFLUSH", "-MULTIHOME=" + config["bind"], f"-port={config['port']}",
            "-UserDir=" + str(run), "-abslog=" + str(run / "server.log"),
            "-RTSStopFile=" + str(run / "stop.request")]
    if config["mode"] == "lobby":
        args.append("-RTSLobby")
    if config["reserved"]:
        identity = run / "Saved/Identity"
        identity.mkdir(parents=True)
        (identity / "roster.txt").write_text(config["roster"], encoding="ascii")
        args.append("-RTSProfiles")
    return args


def pulses(log):
    """Read only new complete records, including when the writer splits a line."""
    offset = 0
    while True:
        last = None
        if log.exists():
            with log.open("rb") as stream:
                stream.seek(offset)
                for line in stream:
                    if not line.endswith(b"\n"):
                        break
                    offset += len(line)
                    match = PULSE.search(line)
                    if match:
                        last = match.groups()
        yield last


def monitor(child, run, config, report, stopping):
    events = pulses(run / "server.log")
    deadline = time.monotonic() + 120
    active = False
    while child.poll() is None:
        if stopping():
            return
        pulse = next(events)
        if pulse:
            guid, port, mode, players = pulse
            if int(port) != config["port"]:
                raise RuntimeError("Unexpected listening port")
            if not active and config["mode"] == "lobby" and mode != b"lobby":
                raise RuntimeError("Expected an initial lobby")
            active = True
            deadline = time.monotonic() + 20
            report("ready", match=guid.decode(), mode=mode.decode(), players=int(players))
        if time.monotonic() > deadline:
            raise RuntimeError("Lost heartbeat" if active else "Startup timeout")
        time.sleep(0.4)
    raise RuntimeError(f"Unexpected server exit {child.returncode}")


def shutdown(child, run):
    if child.poll() is not None:
        return
    try:
        (run / "stop.request").touch()
        child.wait(timeout=30)
    except (OSError, subprocess.TimeoutExpired):
        child.kill()
        child.wait()
        raise RuntimeError("Forced shutdown after stop failure or timeout")


def supervise(root):
    import msvcrt
    state = root / "state"
    state.mkdir(exist_ok=True)
    with (state / "lock").open("a+b") as lock:
        msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        config = verify(root)
        token = uuid.uuid4().hex
        stop = state / (token + ".stop")
        signal.signal(signal.SIGINT, lambda *_: stop.touch())
        info = dict(instance=token, bind=config["bind"], port=config["port"])

        last_status = None

        def report(status, **extra):
            nonlocal last_status
            row = dict(info, status=status, updated=time.time(), **extra)
            save(state / "status.json", row)
            if status != last_status:
                print(json.dumps(row), flush=True)
            last_status = status

        for attempt in range(config["restarts"] + 1):
            run = state / f"{token}-{attempt}"
            run.mkdir()
            info.update(attempt=attempt, log=str(run / "server.log"), pid=None)
            report("starting")
            try:
                with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                    probe.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
                    probe.bind((config["bind"], config["port"]))
                child = subprocess.Popen(command(root, run, config), cwd=root / "WindowsServer",
                                         creationflags=subprocess.CREATE_NEW_PROCESS_GROUP)
                try:
                    info.update(pid=child.pid)
                    report("starting")
                    monitor(child, run, config, report, stop.exists)
                    report("stopping")
                finally:
                    shutdown(child, run)
                if child.returncode:
                    raise RuntimeError(f"Shutdown returned {child.returncode}")
                report("stopped")
                return 0
            except (RuntimeError, OSError) as exc:
                if attempt == config["restarts"] or stop.exists():
                    report("failed", reason=str(exc))
                    return 1
                report("retrying", reason=str(exc))
                for _ in range(10 * (attempt + 1)):
                    if stop.exists():
                        report("stopped")
                        return 0
                    time.sleep(.2)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    build = sub.add_parser("pack")
    build.add_argument("source", type=Path)
    build.add_argument("destination", type=Path)
    for name in ("verify", "run", "status", "stop"):
        sub.add_parser(name)
    args = parser.parse_args()
    if args.action == "pack":
        pack(args.source, args.destination)
    elif args.action == "verify":
        verify(ROOT)
        print("Server payload and configuration verified")
    elif args.action == "run":
        return supervise(ROOT)
    else:
        state = ROOT / "state"
        row = json.loads((state / "status.json").read_text(encoding="utf8"))
        if args.action == "stop":
            if not re.fullmatch("[0-9a-f]{32}", row["instance"]):
                raise ValueError("Invalid instance")
            (state / (row["instance"] + ".stop")).touch()
        else:
            if row["status"] == "ready" and not 0 <= time.time() - row["updated"] <= 20:
                row["status"] = "stale"
            print(json.dumps(row, indent=2))
            return int(row["status"] != "ready")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        sys.exit(str(error))
