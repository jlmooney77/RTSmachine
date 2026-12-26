"""Shared native desktop paths for development, packaging and regression."""
import os
from pathlib import Path
import sys


def platform_name(host):
    if host.startswith("linux"):
        return "Linux"
    if host == "darwin":
        return "Mac"
    if host == "win32":
        return "Windows"
    raise ValueError(f"Unsupported desktop host: {host}")


HOST = platform_name(sys.platform)


def editor(engine, platform=HOST):
    folder = engine / "Binaries"
    if platform == "Mac":
        return folder / "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
    if platform == "Linux":
        return folder / "Linux/UnrealEditor"
    return folder / "Win64/UnrealEditor-Cmd.exe"


def archive(folder, platform=HOST):
    """Return launcher and data directory, including bundled Mac layouts."""
    project = folder / "RTSmachine"
    if platform == "Windows":
        return folder / "RTSmachine.exe", project
    if platform == "Linux":
        return folder / "RTSmachine.sh", project
    app = folder / "RTSmachine.app"
    if not app.exists():
        app = project / "Binaries/Mac/RTSmachine.app"
    launcher = app / "Contents/MacOS/RTSmachine"
    for data in (app / "Contents/UE/RTSmachine", app / "Contents/Resources/RTSmachine", project):
        if (data / "Content/Paks").is_dir():
            return launcher, data
    return launcher, project


def main(args):
    root = os.environ.get("RTS_ARCHIVE")
    if root:
        binary, _ = archive(Path(root).resolve() / HOST)
        command = [str(binary)]
    elif args[0] == "play" and os.environ.get("UE_ROOT"):
        binary = editor(Path(os.environ["UE_ROOT"]).resolve() / "Engine")
        command = [str(binary), str(Path("RTSmachine.uproject").resolve())]
        args = [*args, "-game"]
    else:
        raise ValueError("Set UE_ROOT or RTS_ARCHIVE")
    if not binary.is_file() or not os.access(binary, os.X_OK):
        raise ValueError(f"Missing or non-executable launcher: {binary}")
    if args[0] == "archive":
        print(f"Game ready: {binary}")
    else:
        os.execv(str(binary), command + args[1:])


if __name__ == "__main__":
    try:
        main(sys.argv[1:])
    except (OSError, ValueError) as error:
        sys.exit(str(error))
