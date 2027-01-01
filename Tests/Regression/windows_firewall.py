"""One-time, opt-in Windows firewall setup for the two fixed development test paths."""
import argparse
import contextlib
import ctypes
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import time

BINARY = Path("RTSmachine/Binaries/Win64/RTSmachine.exe")
BASE = Path(os.environ.get("LOCALAPPDATA", ".")) / "RTSmachineTests"
OWNER = "RTSmachine-Tests-v1"
MARK = BASE / "active"
NETSH = Path(os.environ.get("SystemRoot", "C:/Windows")) / "System32/netsh.exe"


def rules(base):
    # Program, profile, protocol, action, remote scope and local port.
    local = base / "Local" / BINARY
    host = base / "LanHost" / BINARY
    key = hashlib.sha256(str(base).lower().encode()).hexdigest()[:12]
    prefix = OWNER + "-" + key + "-"
    return {
        prefix + "local": (local, "any", "any", "block", "any", "any"),
        prefix + "external": (host, "domain,public", "any", "block", "any", "any"),
        prefix + "tcp": (host, "private", "tcp", "block", "any", "any"),
        prefix + "game": (host, "private", "udp", "allow", "localsubnet", "17860"),
    }


def command(name, spec, remove=False):
    app, profile, protocol, action, remote, port = spec
    if not re.fullmatch(r"[A-Za-z]:\\[A-Za-z0-9_. \\-]+", str(app)) or not re.fullmatch(r"[\w-]+", name):
        raise ValueError("Unsupported firewall path or name")
    op = "delete" if remove else "add"
    line = f'advfirewall firewall {op} rule name={name} dir=in program="{app}" profile={profile} protocol={protocol}'
    if not remove:
        line += f" action={action} enable=yes edge=no description={OWNER}"
    if remote != "any":
        line += " remoteip=" + remote
    if port != "any":
        line += " localport=" + port
    return line


def check_policy():
    result = subprocess.run([NETSH, "advfirewall", "show", "allprofiles"], timeout=30,
                            check=True, capture_output=True)
    text = result.stdout.decode("oem", errors="replace")
    if (len(re.findall(r"^State +ON\s*$", text, re.M)) != 3 or
            len(re.findall(r"^Firewall Policy +BlockInbound,", text, re.M)) != 3):
        raise RuntimeError("Requires enabled firewall with default inbound block on all profiles")


def show():
    result = subprocess.run([NETSH, "advfirewall", "firewall", "show", "rule", "name=all", "verbose"],
                            check=True, capture_output=True, timeout=60)
    text = result.stdout.decode("oem", errors="replace")
    if "Rule Name:" not in text:
        raise RuntimeError("Cannot verify firewall rules. English Windows netsh output required.")
    return [dict((key, val.strip()) for key, val in re.findall(r"^([A-Za-z ]+):[ \t]*(.*)$", row, re.M))
            for row in re.split(r"(?m)(?=^Rule Name:)", text) if row.startswith("Rule Name:")]


def inspect(rows, base):
    expected = rules(base)
    paths = {str(spec[0]).lower() for spec in expected.values()}
    found = set()
    for row in rows:
        name = row.get("Rule Name")
        app = row.get("Program", "").lower()
        if name not in expected:
            if app in paths and row.get("Direction") == "In" and row.get("Enabled") == "Yes":
                raise RuntimeError("Conflicting inbound rule " + name)
            continue
        program, profile, protocol, action, remote, port = expected[name]
        profiles = set(row["Profiles"].lower().replace(" ", "").split(","))
        if profile == "any":
            profile = "domain,private,public"
        if (name in found or row.get("Description") != OWNER or app != str(program).lower()
                or row.get("Direction") != "In" or row.get("Enabled") != "Yes"
                or profiles != set(profile.split(",")) or row["Action"].lower() != action
                or row["RemoteIP"].lower() != remote or row["Protocol"].lower() != protocol
                or row.get("LocalPort", "any").lower() != port or row.get("Edge traversal") != "No"):
            raise RuntimeError("Modified or duplicate firewall rule " + name)
        found.add(name)
    return found


def check_dir(path):
    if path.is_symlink() or path.resolve() != path.absolute() or getattr(path, "is_junction", lambda: False)():
        raise ValueError(f"Refusing redirected directory {path}")


@contextlib.contextmanager
def stage(game, lan=False, port=17860):
    """Run the exact archive from one reusable path. Never replace a pre-existing directory."""
    if os.name != "nt" or not MARK.is_file():
        yield game
        return
    if lan and port != 17860:
        raise ValueError("Managed LAN tests require port 17860")
    check_dir(BASE)
    if inspect(show(), BASE) != set(rules(BASE)):
        raise RuntimeError("Incomplete test firewall policy. Run bash firewall.sh status")
    if lan:
        check_policy()
    slot = BASE / ("LanHost" if lan else "Local")
    if game.resolve().is_relative_to(BASE) or BASE.is_relative_to(game.resolve()):
        raise ValueError("Overlapping staging and source directories")
    if not (game / BINARY).is_file() or not (game / "RTSmachine.exe").is_file():
        raise FileNotFoundError("Missing Windows game binary")
    if lan:
        # Only the local project's native build may use the LAN exception.
        import filecmp
        built = Path(__file__).resolve().parents[2] / "Binaries/Win64/RTSmachine.exe"
        if not filecmp.cmp(game / BINARY, built, shallow=False):
            raise ValueError("LAN package must match the local Development executable")
    if slot.exists() or slot.is_symlink():
        raise FileExistsError(f"Test directory already in use: {slot}")
    with tempfile.TemporaryDirectory(dir=BASE, prefix="stage_") as work:
        copy = Path(work) / "Windows"
        for path in game.rglob("*"):
            if path.lstat().st_file_attributes & 0x400:
                raise ValueError("Reparse points are not supported in development packages")
        shutil.copytree(game, copy, symlinks=True)
        for path in copy.rglob("*"):
            if path.lstat().st_file_attributes & 0x400:
                raise ValueError("Redirected path in staged game")
        identity = copy.stat()
        # On Windows rename refuses an occupied slot, including a concurrent test.
        copy.rename(slot)
        try:
            yield slot
        finally:
            # Windows can briefly retain an image handle after the launcher exits.
            for attempt in range(121):
                check_dir(slot)
                if not os.path.samestat(slot.stat(), identity):
                    raise RuntimeError("Test directory changed during execution")
                try:
                    slot.rename(copy)
                    break
                except PermissionError:
                    if attempt == 120:
                        raise
                    time.sleep(1)


def obsolete(rows, output):
    """Select only the exact legacy Windows consent pair for an absent project build."""
    grouped = {}
    for row in rows:
        if row.get("Rule Name", "").lower() == "unrealgame":
            grouped.setdefault(row.get("Program", "").lower(), []).append(row)
    for app, pair in grouped.items():
        path = Path(app)
        if len(pair) != 2 or not path.is_absolute() or not path.is_relative_to(output):
            continue
        if not re.fullmatch(r"(?:[a-z0-9_-]+/)+windows/rtsmachine/binaries/win64/rtsmachine\.exe",
                            path.relative_to(output).as_posix().lower()):
            continue
        if path.resolve() != path or not output.is_dir():
            continue
        try:
            path.stat()
            continue
        except FileNotFoundError:
            pass
        except OSError:
            continue
        match = {"Rule Name": "UnrealGame", "Description": "UnrealGame", "Rule source": "Local Setting",
                 "Enabled": "Yes", "Direction": "In", "Action": "Allow", "Grouping": "",
                 "Profiles": "Private,Public", "LocalIP": "Any", "RemoteIP": "Any",
                 "LocalPort": "Any", "RemotePort": "Any", "Edge traversal": "Defer to user"}
        if ({r.get("Protocol") for r in pair} == {"UDP", "TCP"}
                and all(all(row.get(k) == v for k, v in match.items()) for row in pair)):
            yield path


def apply(lines, verified):
    """Ask Windows to elevate only the native firewall utility for a reviewed command file."""
    from ctypes import wintypes as w
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    shell = ctypes.WinDLL("shell32", use_last_error=True)
    kernel.CreateFileW.restype = w.HANDLE
    kernel.CreateFileW.argtypes = (w.LPCWSTR, w.DWORD, w.DWORD, w.LPVOID, w.DWORD, w.DWORD, w.HANDLE)
    kernel.CloseHandle.argtypes = (w.HANDLE,)
    shell.ShellExecuteW.restype = ctypes.c_ssize_t
    with tempfile.TemporaryDirectory(dir=BASE, prefix="setup_") as tmp:
        path = Path(tmp) / "rules.txt"
        content = ("\r\n".join(lines) + "\r\n").encode("ascii")
        path.write_bytes(content)
        # Deny writes and deletion from verification until the admin command completes.
        handle = kernel.CreateFileW(str(path), 0x80000000, 1, None, 3, 0, None)
        if handle == w.HANDLE(-1).value:
            raise ctypes.WinError(ctypes.get_last_error())
        try:
            if path.read_bytes() != content:
                raise ValueError("Firewall input changed")
            result = shell.ShellExecuteW(None, "runas", str(NETSH), f'-f "{path}"', str(NETSH.parent), 0)
            if result <= 32:
                raise RuntimeError("Windows did not authorize the firewall command")
            for _ in range(30):
                time.sleep(1)
                if verified(show()):
                    return
            raise RuntimeError("Incomplete policy. Inspect with bash firewall.sh status")
        finally:
            kernel.CloseHandle(handle)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("operation", choices=("status", "install", "remove", "prune"))
    args = parser.parse_args()
    if os.name != "nt" or not BASE.is_absolute():
        parser.error("Requires Windows and a local user profile")
    check_dir(BASE)
    specs = rules(BASE)
    rows = show()
    installed = inspect(rows, BASE)
    if args.operation in ("status", "prune"):
        output = Path(__file__).resolve().parents[2] / ".out"
        old = list(obsolete(rows, output))
        for path in old:
            print("Obsolete UnrealGame allow pair:", path)
        if args.operation == "prune":
            if old:
                lines = [command("UnrealGame", (path, "private,public", proto, "allow", "any", "any"), True)
                         for path in old for proto in ("tcp", "udp")]
                print("\n".join(lines), flush=True)
                apply(lines, lambda current: not any(
                    row.get("Rule Name") == "UnrealGame" and Path(row.get("Program", "")) in old
                    for row in current))
            print("Removed obsolete pairs:", len(old))
            return
    print(f"Verified {len(installed)}/{len(specs)} rules. Staging enabled: {MARK.is_file()}", flush=True)
    if args.operation == "status":
        return
    BASE.mkdir(exist_ok=True)
    remove = args.operation == "remove"
    if not remove:
        check_policy()
    if remove:
        MARK.unlink(missing_ok=True)
    order = reversed(specs) if remove else specs
    lines = [command(name, specs[name], remove) for name in order if (name in installed) == remove]
    if lines:
        print("\n".join(lines), flush=True)
        apply(lines, lambda current: inspect(current, BASE) == (set() if remove else set(specs)))
    if inspect(show(), BASE) != (set() if remove else set(specs)):
        raise RuntimeError("Could not verify the firewall changes")
    if not remove and not MARK.exists():
        with MARK.open("x") as stream:
            stream.write("v1\n")
    print("Removed test rules" if remove else "Test firewall rules verified and active")


if __name__ == "__main__":
    main()
