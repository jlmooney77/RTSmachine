"""Deterministic archives of staged Unreal Development builds. Python 3.9+."""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import stat
import subprocess
import sys
import tempfile
import zipfile

import dedicated
import desktop
import packaged
from release_build import build, check_build, OUTPUT, ROOT, source

CHUNK = 1024 * 1024
TARGETS = ("Windows", "Mac", "Linux", "WindowsServer", "WindowsClient")


def transfer(stream, destination=None):
    digest = hashlib.sha256()
    for block in iter(lambda: stream.read(CHUNK), b""):
        digest.update(block)
        if destination is not None:
            destination.write(block)
    return digest.hexdigest()


def digest(path):
    with path.open("rb") as stream:
        return transfer(stream)


def check_name(name, target):
    parts = name.split("/")
    if (parts[0] != target or len(parts) < 2 or any(s in ("", ".", "..") for s in parts)
            or any(c in name for c in "\\\r\n\x00:")):
        raise ValueError(f"Invalid release path {name!r}")


def check_link(name, link):
    if not link or PurePosixPath(link).is_absolute() or "\\" in link or ":" in link:
        raise ValueError(f"Unsupported link in {name}")
    depth = len(name.split("/")) - 2
    for part in PurePosixPath(link).parts:
        depth += -1 if part == ".." else 1
        if depth < 0:
            raise ValueError(f"Link escapes target in {name}")


def info(name, mode, size):
    entry = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
    entry.create_system = 3
    entry.external_attr = mode << 16
    entry.file_size = size
    return entry


def label(meta):
    check_build(meta)
    target = meta["target"]
    if (meta["schema"] != 1 or target not in TARGETS or meta["configuration"] != "Development"
            or not re.fullmatch(r"v(?:0|[1-9]\d*)\.(?:0|[1-9]\d*)\.(?:0|[1-9]\d*)", meta["version"])
            or not all(re.fullmatch("[0-9a-f]{40}", meta[key]) for key in ("commit", "tag_object"))):
        raise ValueError("Invalid release metadata")
    return f"RTSmachine-{meta['version']}-{target}-Development"


def write_bundle(folder, payload, meta):
    name = label(meta)
    archive = folder / (name + ".zip")
    inventory = []
    seen = set()
    # ZIP_STORED avoids compressor version differences and streams large cooked files.
    with zipfile.ZipFile(archive, "x", allowZip64=True) as out:
        for path in sorted(payload.rglob("*"), key=lambda p: p.as_posix()):
            relative = path.relative_to(payload.parent).as_posix()
            check_name(relative, meta["target"])
            if relative.casefold() in seen:
                raise ValueError(f"Case collision at {relative}")
            seen.add(relative.casefold())
            attributes = path.lstat()
            if stat.S_ISLNK(attributes.st_mode):
                link = os.readlink(path)
                check_link(relative, link)
                path.resolve(strict=True).relative_to(payload.resolve())
                data = link.encode("utf-8")
                mode = stat.S_IFLNK | 0o777
                out.writestr(info(relative, mode, len(data)), data)
                checksum = hashlib.sha256(data).hexdigest()
                size = len(data)
            elif stat.S_ISDIR(attributes.st_mode):
                continue
            elif stat.S_ISREG(attributes.st_mode):
                executable = (path.suffix.lower() == ".exe" if meta["target"].startswith("Windows")
                              else attributes.st_mode & 0o111)
                mode = stat.S_IFREG | (0o755 if executable else 0o644)
                size = attributes.st_size
                with path.open("rb") as stream, out.open(info(relative, mode, size), "w") as dest:
                    checksum = transfer(stream, dest)
            else:
                raise ValueError(f"Unsupported file {relative}")
            inventory.append(dict(path=relative, size=size, mode=mode, sha256=checksum))
        if not inventory:
            raise ValueError("Empty release")
        data = (json.dumps(dict(meta, files=inventory), indent=2, sort_keys=True) + "\n").encode()
        out.writestr(info("manifest.json", stat.S_IFREG | 0o644, len(data)), data)
    (folder / "manifest.json").write_bytes(data)
    (folder / "SHA256SUMS").write_bytes(f"{digest(archive)}  {archive.name}\n".encode())


def verify(folder):
    raw = (folder / "manifest.json").read_bytes()
    meta = json.loads(raw)
    archive = folder / (label(meta) + ".zip")
    if (folder / "SHA256SUMS").read_bytes() != f"{digest(archive)}  {archive.name}\n".encode():
        raise ValueError("Archive checksum mismatch")
    with zipfile.ZipFile(archive) as z:
        names = [item["path"] for item in meta["files"]]
        if not names or names != sorted(names) or len(set(n.casefold() for n in names)) != len(names):
            raise ValueError("Invalid file inventory")
        if z.namelist() != names + ["manifest.json"] or z.read("manifest.json") != raw:
            raise ValueError("Archive and manifest disagree")
        links = set()
        for item in meta["files"]:
            name = item["path"]
            check_name(name, meta["target"])
            entry = z.getinfo(name)
            mode = entry.external_attr >> 16
            if mode != item["mode"] or entry.file_size != item["size"]:
                raise ValueError(f"Metadata mismatch for {name}")
            if any(str(parent).casefold() in links for parent in PurePosixPath(name).parents):
                raise ValueError(f"Path underneath a link: {name}")
            if stat.S_ISLNK(mode):
                check_link(name, z.read(entry).decode("utf-8"))
                links.add(name.casefold())
            elif not stat.S_ISREG(mode):
                raise ValueError(f"Unexpected file type in {name}")
            with z.open(entry) as stream:
                if transfer(stream) != item["sha256"]:
                    raise ValueError(f"File checksum mismatch for {name}")
    print(f"Verified {archive} ({len(names)} files, {meta['commit']})", flush=True)
    return archive


def publish(payload, meta, output):
    output.mkdir(parents=True, exist_ok=True)
    destination = output / label(meta)
    if payload.is_symlink() or not payload.is_dir():
        raise ValueError("Expected a local target directory")
    # Rename the complete set only after verifying it. Regeneration is idempotent.
    with tempfile.TemporaryDirectory(dir=output) as temp:
        candidate = Path(temp) / "candidate"
        candidate.mkdir()
        write_bundle(candidate, payload, meta)
        verify(candidate)
        if destination.exists():
            verify(destination)
            if (candidate / "SHA256SUMS").read_bytes() != (destination / "SHA256SUMS").read_bytes():
                raise ValueError(f"Existing release differs: {destination}")
            print("Identical archive reproduced")
        else:
            candidate.rename(destination)
        print(f"Release directory: {destination}", flush=True)
    return destination


def bundle(job):
    meta = json.loads((job / "build.json").read_bytes())
    check_build(meta)
    if any(meta[k] != v for k, v in source(meta["version"]).items()):
        raise ValueError("Tag no longer matches build")
    targets = meta.pop("targets")
    archive = job / "archive"
    if targets == ["WindowsServer", "WindowsClient"]:
        dedicated.fingerprints(dedicated.archive_commands(archive))
    elif len(targets) == 1 and targets[0] in ("Windows", "Linux", "Mac"):
        packaged.validate_archive(archive / targets[0], targets[0])
    else:
        raise ValueError("Unexpected build targets")
    for target in targets:
        publish(archive / target, dict(meta, schema=1, target=target), OUTPUT)


def smoke(folder):
    """Explicitly run trusted desktop builds after verification, with isolated user data."""
    archive = verify(folder)
    meta = json.loads((folder / "manifest.json").read_bytes())
    if meta["target"] != desktop.HOST:
        raise ValueError("Smoke requires a native desktop release for this host")
    base = ROOT / "Saved/ReleaseTests"
    base.mkdir(parents=True, exist_ok=True)
    logs = Path(tempfile.mkdtemp(prefix=meta["version"] + "-", dir=base))
    print(f"Release smoke logs: {logs}", flush=True)
    (logs / "SHA256SUMS").write_bytes((folder / "SHA256SUMS").read_bytes())
    with tempfile.TemporaryDirectory(dir=logs) as tmp:
        if desktop.HOST == "Mac":
            subprocess.run(["ditto", "-x", "-k", str(archive), tmp], check=True)
        elif desktop.HOST == "Linux":
            subprocess.run(["unzip", "-q", str(archive.resolve()), "-d", tmp], check=True)
        else:
            with zipfile.ZipFile(archive) as z:
                z.extractall(tmp)
        env = dict(os.environ, RTS_ARCHIVE=tmp, RTS_CASE_DIR=str(logs))
        subprocess.run([sys.executable, "-B", str(Path(packaged.__file__).resolve()), "game-definitions"],
                       env=env, check=True, timeout=360)
    (logs / "result.txt").write_text("PASS\n", encoding="ascii")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    make = actions.add_parser("build", help="Export an annotated tag, build and archive it")
    make.add_argument("tag")
    make.add_argument("--dedicated", action="store_true", help="Build Windows server and client instead")
    actions.add_parser("bundle", help="Reproduce a completed build's archives").add_argument("job", type=Path)
    actions.add_parser("verify", help="Verify a release directory offline").add_argument("folder", type=Path)
    actions.add_parser("smoke", help="Extract a trusted desktop release and run both games").add_argument("folder", type=Path)
    args = parser.parse_args()
    if args.action == "verify":
        verify(args.folder)
    elif args.action == "smoke":
        smoke(args.folder)
    else:
        bundle(build(args.tag, args.dedicated) if args.action == "build" else args.job)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, TypeError, OSError, zipfile.BadZipFile, subprocess.SubprocessError) as error:
        sys.exit(f"Release failed: {error}")
