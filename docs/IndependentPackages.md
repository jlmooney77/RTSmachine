# Phase 9.13 — Independent packages

[Phase 9](Phase9.md) · [Windows packaging](Packaging.md) · [Manifests](GameManifests.md) · [Tests](Testing.md#phase-913-independent-packages)

See [Reference games](ReferenceGames.md) for four more definitions and a step-by-step package authoring exercise.

On Windows, [development firewall setup](DevelopmentFirewall.md) reuses fixed test paths for packaged regression runs. Check the current policy with `bash firewall.sh status`.

## Build and play

Use a UE 5.9 Win64 development machine with the [Windows build prerequisites](Packaging.md), Python 3.10 or newer and MSYS Bash. Close the editor before compiling. From the repository root run

```bash
export UE_ROOT="C:/Users/JohnM/Epic Games/UE_5.9"
bash package-game.sh Desk Field
```

The command prints a fresh directory under `.out/Independent/run_…`. Wait for `Verified independent packages`. Distribute the entire `Windows` directory for each game separately. You can rename the outer folder. Keep its contents together.

| Definition | Launcher relative to the run | Default game | Quick check |
| --- | --- | --- | --- |
| [Those Infernal Fey](../Games/ThoseInfernalFey/Documentation/Project.md) | `thoseinfernalfey/Windows/RTSmachine.exe` | ThoseInfernalFey / ProvingGround | `RTSRun TIFPatrol` moves the Trustee east |
| [Desk](../Packages/Desk.json) | `desk/Windows/RTSmachine.exe` | ExtensionLab / Desk | `RTSConvert 41` exchanges 40 Ore for 14 Water |
| [Field](../Packages/Field.json) | `field/Windows/RTSmachine.exe` | OrderLab / Field | In a fresh match run `RTSPause`, `RTSStep` and `RTSRun FieldOrders` |

Each executable opens its own default entry without URL arguments. The shared native runtime and engine resources are present in each package. The two games can be installed independently. `bash package.sh` still builds the full development library.

## Define another package

Create `Packages/MyDemo.json` and run `bash package-game.sh MyDemo`. This example selects the existing resource markets.

```json
{
  "schema": 1,
  "profile": "DemoMarkets",
  "manifest": "ExchangeKit",
  "scripts": []
}
```

- Give each game a stable, unique profile. Use an ASCII letter followed by letters, digits or underscores, up to 48 characters. Profile matching ignores case. Duplicate profiles in one invocation fail. Reusing a profile in separate builds intentionally shares player data, so reserve a different ID for a fork.
- Choose a valid manifest with a standalone default entry. Its full import graph and all its games and entries are included. To exclude an entry, author a narrower game and manifest.
- List up to 64 script names from `Scripts` without the `.rts` suffix. Script names and manifest IDs use the same identifier rules. Include all scripts the game needs.
- Use `--skip-build` only with matching editor and game binaries. It still cooks both content and configuration into a fresh sandbox for each definition.

## What gets installed

The [editor commandlet](../Plugins/RTSCore/Source/RTSCoreEditor/Private/RTSPackagePlanCommandlet.cpp) checks the manifest registry and follows logical IDs for imports, games, scenarios, worlds via map definitions, themes, campaigns, strategies and faction research. It also follows Unreal package references, including soft references. Optional missing campaign sequences keep their existing fallback. New dependencies stored only as strings need an explicit edge in the planner.

The [builder](../Tests/Regression/independent.py) copies only planned project assets into a temporary project and replaces the script list in its local target receipt. The source project, full-library config and native receipt stay intact. Each archive includes `Package.json` with the profile, root, registry fingerprint, scripts and planned packages. UnrealPak lists the cooked project assets for comparison with the plan. Missing and extra assets or scripts fail verification. Logs stay under the run directory.

The cooked configuration pins the root and expected registry fingerprint. A different or invalid registry fails startup. This is a compatibility check for trusted project content. The build uses the same compiled modules for both games.

## Profiles and regression

Under the active Unreal Saved directory, `Profiles/game_desk` and `Profiles/game_field` hold separate match and campaign slots, command histories and player identities. RTS accessibility, audio and controller preferences use profile-specific sections of GameUserSettings.ini. Engine-wide graphics preferences still follow Unreal defaults. Changing profile IDs does not migrate earlier saves. Full-library launches retain their existing paths.

The builder runs both packages against one temporary user directory. Each writes the same match and history slot names with a distinct master volume. Each game saves one tick after recording starts. A scenario can already have advanced its initialization tick. Fresh processes then load both slots, compare the saved, restored and replayed ticks and hashes, and read their own volume. Run `bash regression.sh architecture` for the complete Windows workflow. The architecture suite omits the independent cook when `--skip-build` is supplied.

This workflow targets Windows Development builds. Native macOS and Linux package generation, signed installers and clean-machine prerequisite testing remain outside this verification.
