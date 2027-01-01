"""Track A source boundaries. Run at repository root with Python 3.9+."""
import json
import os
from pathlib import Path
import re

PLUGIN = Path("Plugins/RTSCore")
SIMULATION = "RTSCoreSimulation"
RUNTIME = "RTSCoreRuntime"
EDITOR = "RTSCoreEditor"
# Closed list so an Unreal include cannot silently reclassify a portable header.
GROUPS = {
    "model": "AuthorityLifecycle Runtime Spatial Economy MissionState Navigation Terrain Upgrade Research Conditions Ability Status Diplomacy Visibility Territory GameMode Formation AI Model ModelDigest",
    "rules": "Reference Faction Lobby MissionRegions MissionActions MissionTriggers Mission Campaign SharedPlayback CameraRig Balance Intelligence Script PlayerSessions Endpoint",
    "state": "SimulationArchive CommandHistory MatchSave CampaignSave ReplayViewer",
    "view": "Presentation ClientView Selection CommandPanel Gamepad TacticalMap Preferences StrategyMenu",
}
LAYERS = {"RTS" + name + (".inl" if name == "ModelDigest" else ".h"): group
          for group, names in GROUPS.items() for name in names.split()}
ALLOWED = {"model": {"model"}, "rules": {"model", "rules"}, "state": {"model", "rules", "state"},
           "view": {"model", "rules", "view"}}
STANDARD = set("algorithm array charconv cmath cstdint cstring deque functional limits locale map memory set sstream string type_traits unordered_map utility variant vector".split())
FORBIDDEN = {"RTSCoreEditor", "RTSmachine", "UnrealEd", "PropertyEditor", "AssetTools", "LevelEditor", "Blutility"}
INCLUDE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]', re.M)
SAMPLES = re.compile(r'\b(?:Metal|Energy|RouteStage|OperationNorthernPass|IndustrialExpansion|HoldTheLine|BastionWatch|IronFront|Workshop|ReferenceField|PolarField|CinderField)\b', re.I)


def clean(text):
    return re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: '\n' * m[0].count('\n'), text, flags=re.S)


def inspect(files, descriptor, build):
    errors, edges, findings = [], {}, {}
    modules = {m["Name"]: m["Type"] for m in descriptor["Modules"]}
    if modules.get(RUNTIME) != "Runtime" or modules.get(EDITOR) != "Editor":
        errors.append("Plugin must retain distinct Runtime and Editor roles")
    deps = {name: sorted(set(re.findall(r'"(\w+)"', clean(text)))) for name, text in build.items()}
    for dep in sorted(FORBIDDEN.intersection(deps[RUNTIME])):
        errors.append(f"{RUNTIME}.Build.cs: forbidden dependency {dep}")
    if RUNTIME not in deps[EDITOR]:
        errors.append("Missing editor dependency on runtime")
    public_deps = re.findall(r'\bPublicDependencyModuleNames\s*\.\s*Add(?:Range)?\s*\(([^;]+)\);',
                             clean(build[RUNTIME]))
    if not any(f'"{SIMULATION}"' in call for call in public_deps) or SIMULATION in modules:
        errors.append("Runtime must depend on a non-loadable simulation library")
    rules = clean(build[SIMULATION])
    if (not re.search(r'\bType\s*=\s*ModuleType\.External\s*;', rules)
            or "DependencyModuleNames" in rules
            or not re.search(r'\bPublicIncludePaths\.Add\(\s*Path\.Combine\(\s*ModuleDirectory,\s*"Public"\s*\)\s*\)', rules)
            or set(deps[SIMULATION]) != {"Public"}):
        errors.append("Simulation must expose only its header root and have no module dependencies")
    public = {Path(path).name for path in files if "/Public/" in path}
    for missing in sorted(LAYERS.keys() - public):
        errors.append("Missing classified header " + missing)
    for path, text in sorted(files.items()):
        name = Path(path).name
        source = clean(text)
        layer = LAYERS.get(name) if "/Public/" in path else None
        if layer:
            owner = RUNTIME if layer == "view" else SIMULATION
            if path != f"{owner}/Public/{name}":
                errors.append(f"{path}: expected {owner}/Public/{name}")
        if path.startswith(SIMULATION + "/") and (not layer or layer == "view"):
            errors.append(f"{path}: simulation accepts classified non-view headers only")
        if "/Public/" in path and not layer and ".generated.h" not in source:
            errors.append(f"{path}: classify new portable or adapter header")
        if layer:
            edges[name] = []
        for match in INCLUDE.finditer(source):
            delimiter, token = match.groups()
            token = token.replace("\\", "/")
            leaf = token.split("/")[-1]
            where = f"{path}:{source.count(chr(10), 0, match.start()) + 1}"
            if set(token.split("/")) & FORBIDDEN or leaf.split(".")[0] in FORBIDDEN:
                errors.append(f"{where}: forbidden include {token}")
            if not layer:
                continue
            if token in STANDARD and delimiter == "<":
                continue
            if token != leaf or LAYERS.get(leaf) not in ALLOWED[layer]:
                errors.append(f"{where}: {layer} cannot include {token}")
            else:
                edges[name].append(leaf)
        if layer and re.search(r'\b(?:UCLASS|USTRUCT|UPROPERTY|UFUNCTION|UObject|FString|TArray|UWorld)\b', source):
            errors.append(f"{path}: Unreal symbol in portable header")
        if layer == "model" and re.search(r'["\']/?(?:Game/|PolarField\b|CinderField\b)', source):
            errors.append(f"{path}: content dependency in simulation")
        for n, line in enumerate(source.splitlines(), 1):
            for term in set(SAMPLES.findall(line)):
                findings.setdefault(term.lower(), []).append(f"{path}:{n}")
    visited = set()

    def visit(name, chain):
        if name in chain:
            errors.append("Portable include cycle: " + " -> ".join(chain + [name]))
        elif name not in visited:
            visited.add(name)
            for child in edges.get(name, []):
                visit(child, chain + [name])
    for name in edges:
        visit(name, [])
    return dict(modules=modules, dependencies=deps, layers=LAYERS, includes=edges,
                simulation_headers=sum(path.startswith(SIMULATION + "/") for path in files),
                runtime_files=len(files), review_sites=findings, errors=errors)


CONTRACTS = (
    ("simulation_protocol_content", SIMULATION + "/Public/RTSRuntime.h",
     r"simulation\s*=\s*(\d+)\s*,\s*protocol\s*=\s*(\d+)\s*,\s*content\s*=\s*(\d+)", [1, 5, 1]),
    ("flat_and_terrain_archive", SIMULATION + "/Public/RTSSimulationArchive.h",
     r"schema\s*=\s*(\d+)\s*,\s*terrainSchema\s*=\s*(\d+)", [1, 2]),
)


def audit():
    src = PLUGIN / "Source"
    files = {f.relative_to(src).as_posix(): f.read_text(encoding="utf-8-sig")
             for module in (SIMULATION, RUNTIME) for f in (src / module).rglob("*")
             if f.suffix in (".h", ".cpp", ".inl")}
    build = {n: (src / n / (n + ".Build.cs")).read_text(encoding="utf-8-sig") for n in (SIMULATION, RUNTIME, EDITOR)}
    result = inspect(files, json.loads((PLUGIN / "RTSCore.uplugin").read_text(encoding="utf-8-sig")), build)
    result["contracts"] = {}
    # A deliberate change must update the compatibility baseline and tests.
    for label, path, pattern, expected in CONTRACTS:
        match = re.search(pattern, clean(files[path]))
        actual = list(map(int, match.groups())) if match else None
        result["contracts"][label] = actual
        if actual != expected:
            result["errors"].append(f"{path}: review {label} compatibility {expected} -> {actual}")
    return result


if __name__ == "__main__":
    result = audit()
    if "RTS_CASE_DIR" in os.environ:
        (Path(os.environ["RTS_CASE_DIR"]) / "architecture.json").write_text(
            json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf8")
    print(f"{result['runtime_files']} runtime files, {len(result['includes'])} portable headers")
    for error in result["errors"]:
        print(error)
    raise SystemExit(bool(result["errors"]))
