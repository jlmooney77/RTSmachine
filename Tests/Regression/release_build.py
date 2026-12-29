"""Build Development packages from an immutable annotated tag in a fresh directory."""
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import zipfile

import desktop

ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / ".out/Releases"


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def source(tag):
    if not re.fullmatch(r"v(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)", tag):
        raise ValueError("Use an annotated vMAJOR.MINOR.PATCH tag")
    ref = "refs/tags/" + tag
    if git("cat-file", "-t", ref) != "tag":
        raise ValueError("Expected an annotated tag")
    # Resolve once so a moving ref cannot change which tree gets built.
    obj = git("rev-parse", ref)
    return dict(version=tag, tag_object=obj, commit=git("rev-parse", obj + "^{commit}"))


def check_build(meta):
    version = meta["engine"]
    if (version["MajorVersion"], version["MinorVersion"]) != (5, 9):
        raise ValueError("Expected Unreal Engine 5.9")
    report = meta["validation"]
    if (not report or not all(line.startswith("WARNING ") for line in report[:-1])
            or not re.fullmatch(rf"RTS validation passed \| [1-9]\d* definitions \| 0 errors \| {len(report)-1} warnings", report[-1])):
        raise ValueError("No successful content validation report")


def build(tag, dedicated=False):
    meta = source(tag)
    if dedicated and desktop.HOST != "Windows":
        raise ValueError("Dedicated packages require the Windows source engine")
    engine = Path(os.environ["UE_ROOT"]).resolve()
    version = json.loads((engine / "Engine/Build/Build.version").read_text(encoding="utf-8-sig"))
    if (version["MajorVersion"], version["MinorVersion"]) != (5, 9):
        raise ValueError("Expected Unreal Engine 5.9")
    meta.update(engine=version, configuration="Development",
                targets=["WindowsServer", "WindowsClient"] if dedicated else [desktop.HOST])
    scratch = ROOT / ".out"
    scratch.mkdir(exist_ok=True)
    job = Path(tempfile.mkdtemp(prefix="rel-", dir=scratch))
    project = job / "src"
    print(f"Building {tag} at {meta['commit']} in {job}", flush=True)
    archive = job / "source.zip"
    subprocess.run(["git", "archive", "--format=zip", "-o", str(archive), meta["commit"]], cwd=ROOT, check=True)
    with zipfile.ZipFile(archive) as files:
        files.extractall(project)
    env = dict(os.environ, UE_ROOT=engine.as_posix(), RTS_ARCHIVE=(job / "archive").as_posix(),
               RTS_DEDICATED_ARCHIVE=str(job / "archive"), RTS_PYTHON=sys.executable)
    command = [env["RTS_BASH"], "package.sh"]
    if dedicated:
        env["UE_ROOT"] = str(engine)
        command = ["cmd.exe", "/d", "/c", "dedicated.cmd"]
    subprocess.run(command, cwd=project, env=env, check=True)
    report = (project / "Saved/ContentValidation.txt").read_text(encoding="utf-8-sig").splitlines()
    meta["validation"] = report
    check_build(meta)
    (job / "build.json").write_text(json.dumps(meta, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    return job
