"""Build a trusted UE 5.9 checkout and run the native deployment suite."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

REPO = "https://github.com/EpicGames/UnrealEngine.git"


def check_source(root):
    build = root / "Engine/Build"
    if (build / "InstalledBuild.txt").exists():
        raise ValueError("Installed engine detected. Supply an Unreal Engine source checkout.")
    for rel in ("Setup.bat", "GenerateProjectFiles.bat", "Engine/Build/Build.version",
                "Engine/Build/BatchFiles/Build.bat", "Engine/Build/BatchFiles/RunUAT.bat"):
        if not (root / rel).is_file():
            raise ValueError(f"Missing source prerequisite: {root / rel}")
    version = json.loads((build / "Build.version").read_text(encoding="utf-8-sig"))
    if (version["MajorVersion"], version["MinorVersion"]) != (5, 9):
        raise ValueError("RTSmachine requires a UE 5.9 checkout")


def run(root, ref=None, check_only=False):
    project = Path(__file__).resolve().parents[2]
    root = root.resolve()
    if root == project or project in root.parents:
        raise ValueError("Choose an engine directory outside the project")
    if ref:
        if root.exists() or check_only:
            raise ValueError("Clone requires a new destination and cannot be combined with --check")
        subprocess.run(["git", "clone", "--single-branch", "--depth=1", "--branch", ref,
                        REPO, str(root)], check=True)
    check_source(root)
    if check_only:
        print("UE 5.9 source layout verified")
        return
    env = dict(os.environ, UE_ROOT=str(root), MSYS2_ARG_CONV_EXCL="*")
    for args in (["Setup.bat"], ["GenerateProjectFiles.bat"],
                 ["Build.bat", "UnrealEditor", "Win64", "Development", "-WaitMutex"],
                 ["Build.bat", "ShaderCompileWorker", "Win64", "Development", "-WaitMutex"]):
        cwd = root if args[0] != "Build.bat" else root / "Engine/Build/BatchFiles"
        subprocess.run(["cmd.exe", "/d", "/c", *args], cwd=cwd, env=env, check=True)
    # Use a fresh destination so previously staged files cannot satisfy this run.
    output = project / ".out"
    output.mkdir(exist_ok=True)
    env["RTS_DEDICATED_ARCHIVE"] = tempfile.mkdtemp(prefix="Native-", dir=output)
    print("Native archive:", env["RTS_DEDICATED_ARCHIVE"], flush=True)
    subprocess.run([sys.executable, "-B", "Tests/Regression/runner.py", "dedicated"],
                   cwd=project, env=env, check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("root", type=Path)
    parser.add_argument("--clone", metavar="BRANCH_OR_TAG")
    parser.add_argument("--check", action="store_true")
    options = parser.parse_args()
    try:
        run(options.root, options.clone, options.check)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
