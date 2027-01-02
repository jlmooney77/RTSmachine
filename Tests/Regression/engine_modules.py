"""Check the active Unreal editor's module ABI before launch and after builds."""
import json
from pathlib import Path
import sys


# Development Editor modules loaded by this project, including default-enabled plugins.
MODULES = {
    Path("."): ("RTSmachine",),
    Path("Plugins/RTSCore"): ("RTSCoreRuntime", "RTSCoreEditor"),
    Path("Plugins/RTSExchange"): ("RTSExchange",),
}


def manifest(folder, platform):
    directory = folder / "Binaries" / platform
    if platform == "Mac":
        bundled = directory / "UnrealEditor.app/Contents/MacOS/UnrealEditor.modules"
        if bundled.is_file():
            return bundled
    return directory / "UnrealEditor.modules"


def read(path):
    try:
        data = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, ValueError) as exc:
        raise ValueError(f"{path}: {exc}") from exc
    build = data.get("BuildId") if isinstance(data, dict) else None
    if not isinstance(build, str) or not build.strip():
        raise ValueError(f"{path}: missing or invalid BuildId")
    return build, data.get("Modules")


def check(mode, platform, root):
    engine = manifest(root / "Engine", platform)
    try:
        expected, _ = read(engine)
    except ValueError as exc:
        # A source checkout may need its first build to generate the engine manifest.
        if mode == "before":
            print(f"Cannot check the editor yet. {exc}\nContinuing with the requested build.", file=sys.stderr)
            return 0
        if platform != "Win64" and not engine.exists():
            print(f"No standard editor manifest at {engine}. Skipping BuildId verification.", file=sys.stderr)
            return 0
        print(f"Cannot verify UE_ROOT. {exc}\nSelect a built Unreal Editor installation.", file=sys.stderr)
        return 2

    problems = []
    for folder, names in MODULES.items():
        path = manifest(folder, platform)
        try:
            actual, modules = read(path)
        except ValueError as exc:
            problems.append(str(exc))
            continue
        if actual != expected:
            problems.append(f"{path}: BuildId {actual} differs from the selected editor")
        for name in names:
            binary = modules.get(name) if isinstance(modules, dict) else None
            if not isinstance(binary, str) or not binary or not (path.parent / binary).is_file():
                problems.append(f"{path}: missing binary for {name} ({binary!r})")

    if not problems:
        if mode == "after":
            print(f"Verified RTSmachine editor modules against {root} (BuildId {expected}).")
        return 0
    print(f"Unreal editor binary mismatch or missing modules. UE_ROOT={root} (BuildId {expected})",
          *problems, sep="\n  ", file=sys.stderr)
    if mode == "before":
        print("Continuing with the requested editor build. The resulting modules will be checked again.",
              file=sys.stderr)
        return 0
    if mode == "play":
        print("Launch stopped before starting Unreal Editor.", file=sys.stderr)
    else:
        print("The build returned success but its editor modules failed verification.", file=sys.stderr)
    print("Check UE_ROOT. Different installations of UE 5.9 can have different BuildIds.\n"
          "Select the original engine, or close editor and game instances and run bash build.sh "
          "with the intended UE_ROOT.", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(check(sys.argv[1], sys.argv[2], Path(sys.argv[3]).resolve()))
