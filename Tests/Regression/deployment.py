"""Exercise a copied Win64 bundle outside its build archive on loopback."""
import json
import os
from pathlib import Path
import subprocess
import sys
import time

import dedicated


def wait_for(procs, read, predicate, seconds=120):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        for proc in procs:
            if proc.poll() is not None:
                raise RuntimeError(f"Unexpected exit {proc.args[0]} code {proc.returncode}")
        value = read()
        if predicate(value):
            return value
        time.sleep(.5)
    raise RuntimeError(f"Timed out waiting for {read}")


def main():
    root = Path(os.environ["RTS_CASE_DIR"]).resolve()
    archive = Path(os.environ.get("RTS_DEDICATED_ARCHIVE") or ".out/Dedicated").resolve()
    _, client = dedicated.archive_commands(archive)
    bundle = root / "server copy"
    subprocess.run([sys.executable, "Deployment/server.py", "pack", archive / "WindowsServer", bundle], check=True)
    config = bundle / "server.json"
    port = int(os.environ.get("RTS_TEST_PORT", "17878"))
    settings = dict(json.loads(config.read_text()), port=port, restarts=1)
    config.write_text(json.dumps(settings))
    tool = [sys.executable, str(bundle / "server.py")]
    subprocess.run(tool + ["verify"], check=True, cwd=root)
    state = bundle / "state/status.json"

    def status():
        return json.loads(state.read_text()) if state.exists() else {}

    host = subprocess.Popen(tool + ["run"], cwd=root)
    peers = []
    try:
        first = wait_for([host], status, lambda s: s.get("status") == "ready")
        if first["attempt"] != 0 or first["mode"] != "lobby":
            raise RuntimeError(first)
        subprocess.run(tool + ["status"], check=True)
        if subprocess.run(tool + ["run"], timeout=10).returncode == 0:
            raise RuntimeError("Duplicate supervisor admitted")
        for count, role in enumerate(("Leader", "Peer"), 1):
            log = root / (role + ".log")
            peers.append(subprocess.Popen(client + [f"127.0.0.1:{port}", "-NullRHI", "-NoSound",
                "-Unattended", "-NoSplash", "-NoP4", "-NoAutoConnect", "-nopause",
                "-RTSLobby" + role, "-seconds=55",
                "-abslog=" + str(log), "-UserDir=" + str(root / role)]))
            wait_for([host, *peers], lambda: log.read_text(errors="replace") if log.exists() else "",
                     lambda text: f"RTS lobby P{count}" in text)
        game = wait_for([host, *peers], status, lambda s: s.get("mode") == "game" and s["players"] == 2)
        log = Path(first["log"])
        if game["match"] != first["match"] or log.read_text(errors="replace").count("RTS lobby launched") != 1:
            raise RuntimeError("Unexpected deployment")
        for peer in peers:
            if peer.wait(timeout=90):
                raise RuntimeError("Native client failed")
        # Stop only the engine. The supervisor must treat even exit code zero as unexpected.
        log.with_name("stop.request").touch()
        replacement = wait_for([host], status, lambda s: s.get("attempt") == 1 and s["status"] == "ready")
        if replacement["match"] == first["match"] or replacement["mode"] != "lobby" or replacement["players"]:
            raise RuntimeError(replacement)
        subprocess.run(tool + ["stop"], check=True)
        if host.wait(timeout=45) or status()["status"] != "stopped":
            raise RuntimeError("Failed orderly stop")
        for path in (log, Path(replacement["log"])):
            dedicated.validate_log(path.read_text(errors="replace"), ["Dedicated authority ready", "RTS deployment stopping"])
        subprocess.run(tool + ["verify"], check=True)
        print("Native lobby, two clients, fresh match recovery and orderly shutdown verified")
    finally:
        if host.poll() is None and state.exists():
            subprocess.run(tool + ["stop"])
            host.wait(timeout=45)


if __name__ == "__main__":
    main()
