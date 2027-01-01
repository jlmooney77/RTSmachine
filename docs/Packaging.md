# Windows executables and multiplayer builds

For one manifest and its dependencies, use [independent packages](IndependentPackages.md). Run `bash package-game.sh Desk Field` for the Win64 examples. The instructions below build the full library.

On Windows, [development firewall setup](DevelopmentFirewall.md) reuses fixed test paths for packaged regression runs. Check the current policy with `bash firewall.sh status`.

Use the [release workflow](ReleaseEngineering.md) for versioned ZIPs from annotated tags. The commands below operate on the working copy.

[Authoring previews](Authoring.md) live under `/Game/Editor/Previews`. Keep this folder in **Directories to never cook**. The referenced game and settings assets retain their normal runtime cooking rules.

[Network play](MultiplayerUI.md) presets cook under `/Game/Multiplayer`. The Development package check opens the library and hosts Arena on loopback. Verify separate machines with matching packages before distribution.

Cook [settings definitions](Settings.md) under `/Game/Settings` using the existing always-cook rule. The packaged game check opens Survey Lab, discards a draft and saves Comfort.

The [tactical map](TacticalMap.md) definitions cook under `/Game/TacticalMaps`. Packaged game checks run Tactical Lab through Patrol and require `PassSecured`. Rebuild the archive after adding or changing definitions.

The [command HUD](HUD.md) definitions cook under `/Game/HUDs`. The packaged game definition checks launch CommandLab and require the Defense victory through the rendered controls.

[Front ends](FrontEnd.md) cook under `/Game/FrontEnds`. Use `bash play.sh menu` with `RTS_ARCHIVE` set, or pass `"/Engine/Maps/Entry?RTSMenu=Showcase"` to the Development game executable. The packaged game definition checks include launching AudioLab and returning to Showcase.

[AudioLab](Audio.md) uses cooked clips under `/Game/Audio` and definitions under `/Game/AudioDefinitions`. The packaged smoke test checks impact routing. Verify stereo output separately with the [listening checklist](Testing.md#phase-87-audio).

[EffectsLab](Effects.md) uses the cooked `/Game/Effects` directory. The packaged game check damages a starter, verifies a single impact and clears the burst locally.

Game packages cook `/Game/Games` alongside the referenced scenarios. Use [game launch commands](GameDefinitions.md) with a fresh archive. The same executable can launch several games. [AtlasLab](Worlds.md) requires the cooked Levels, Worlds and MapDefinitions folders. The package suite checks that RelayDeck loads with the CrossDeck camera and starter. [TerrainLab](Terrain.md) also cooks `/Game/Terrains` and uses the Procedural Mesh Component plugin. The package suite samples the ridge and walkable hill. Rebuild the package after changing profiles and deploy identical content to peers.

Packaging now builds the editor and runs [content validation](ContentValidation.md) before cooking. Save your assets and close Unreal Editor first. A validation failure leaves any previous archive in place.

[Project home](../README.md) · [Regression suite](Regression.md) · [Multiplayer](Multiplayer.md)

**[Match saves](SaveLoad.md).** The Development package runtime test writes a SummitRush slot, copies it to a fresh profile, loads it in a second process and compares hashes. To resume your own slot with `RTS_ARCHIVE` set, run `bash play.sh load Battle strategy SummitRush`.

**[Strategy integration](StrategyIntegration.md).** Development archives include SummitOpening.rts. The `strategy-integration` check verifies both cooked strategies through victory against the isolated results.

**[Strategy browser](StrategyAuthoring.md).** Launch the packaged executable without arguments to see Strategies. The browser discovers cooked definitions under `/Game/Strategies`. Save dependencies and repackage after editing. Use `strategy-ui` for the focused package check. A failed Windows build can leave a previous executable in the archive. Check the packaging exit status before testing.

**[Game modes](GameModes.md).** Cook `/Game/GameModes` with the strategy assets. Development packages stage FortressDuel, LastForce and RidgeCrown scripts. Run the focused `game-modes` package check with matching client and host builds.

**[Strategic AI](StrategicAI.md).** Development packages stage FirstStrike and TwinSpear scripts. Run the focused `strategic-ai` package check to verify both profiles through victory.

**[AI framework](AIFramework.md).** Development packages cook data assets under `/Game/AI` and strategies under `/Game/Strategies`. They stage GuardPost and RiverPatrol scripts. Use `ai-framework` in the [focused package check](CampaignIntegration.md#regression-coverage). Rebuild both peers for the updated snapshot header.

**[Formations](Formations.md).** Development packages cook LinePass and WedgePass and stage their scripts. Use `formations` for the [focused package check](CampaignIntegration.md#regression-coverage). Both peers need the updated movement RPC and snapshot format.

**[Navigation](Navigation.md).** Development packages cook SkyPass and StormFront and stage their matching scripts. Use `navigation` for the [focused package check](CampaignIntegration.md#regression-coverage). Rebuild both peers for the updated snapshot layout.

**[Territory](Territory.md).** Development packages cook RidgeControl and TwinWells and stage their matching scripts. Use `territory` for the [focused package check](CampaignIntegration.md#regression-coverage). Both peers need the updated snapshot header.

**[Intelligence](Intelligence.md).** Development packages include SilentWatch and FieldReports under Strategies and stage `Scripts/SilentWatch.rts`. Use `intelligence` for the [focused package check](CampaignIntegration.md#regression-coverage). Rebuild both peers for the owner-only snapshot layout.

**[Visibility](Visibility.md).** The strategy cook includes ScoutWatch and HighPass. Development packages stage `Scripts/ScoutWatch.rts`. Use `visibility` for the [focused package check](CampaignIntegration.md#regression-coverage).

**[Diplomacy](Diplomacy.md).** Both strategies cook under `/Game/Strategies`. Development builds stage `Scripts/TreatyTrials.rts`. Use `diplomacy` in the [focused package check](CampaignIntegration.md#regression-coverage).

**[Status effects](StatusEffects.md).** The cook includes `/Game/StatusEffects` and Development packages stage `Scripts/StatusTrials.rts`. For an existing archive follow the [focused verification procedure](CampaignIntegration.md#regression-coverage) with `status-effects` as the argument to packaged.py.

**[Abilities](Abilities.md).** Cook `/Game/Abilities` alongside factions and strategies. Development packages stage `Scripts/AbilityTrials.rts`. Follow the [archive procedure](CampaignIntegration.md#regression-coverage) with `abilities` as the argument to packaged.py.

**[Upgrade definitions](Upgrades.md).** The cook includes `/Game/Upgrades`. Development packages stage `Scripts/FieldTrials.rts`. Follow the [archive testing procedure](CampaignIntegration.md#regression-coverage) using `upgrades` as the argument to packaged.py.

**[Technology definitions](Research.md).** Cook `/Game/Technologies` with the faction and strategy directories. Development builds stage `Scripts/ArmsRace.rts`. Test a fresh package with `bash play.sh strategy ArmsRace` after setting `RTS_ARCHIVE` to the archive root.

**[Faction presets](Factions.md).** The cook includes `/Game/Factions` and `/Game/Strategies`. Development packages stage `Scripts/BorderClash.rts`. Run `bash play.sh strategy BorderClash` with `RTS_ARCHIVE` set to the rebuilt archive. For a focused check use the [existing archive procedure](CampaignIntegration.md#regression-coverage) with `factions` as the argument to packaged.py.

**[Campaign integration](CampaignIntegration.md).** The package suite checks a complete three-mission SignalChain run with a listen server and rendered client. It also tests both PassageOfDawn choices across profiles. See [focused verification](CampaignIntegration.md#regression-coverage) for an existing archive.

**[Multiplayer cinematics](MultiplayerCinematics.md).** The package suite launches a loopback SharedApproach listen host and rendered client. A single host vote should leave both cameras playing through the second caption and normal release.

**[Campaign decisions](CampaignDecisions.md).** Rebuild after editing links. Launch `RTSmachine.exe -RTSCampaign=Crossroads` from a Windows archive. Package checks capture pending and confirmed debriefs.

**[Mission reports](Briefings.md).** Launch `RTSmachine.exe -RTSCampaign=FrontierOrders` from a rebuilt Windows archive. The standalone package tests check the initial pause and the captured checkpoint debrief.

**[Dialogue](Dialogue.md).** Cues are stored in campaign assets. Rebuild after editing lines. The package checks launch CheckpointRadio twice to test native playback and travel to the factory.

**[Sequencer](Sequencer.md).** The cook includes `/Game/Cinematics` through DefaultGame.ini. Rebuild the archive after editing a sequence. The packaged regression launches HighApproach and SafeLanding and checks movement, completion and missing-asset recovery.

**Campaign assets.** The cook includes `/Game/Campaigns`. Rebuild the archive after changing definitions. With `RTS_ARCHIVE` set, run `bash play.sh campaign TrainingCampaign` and promptly enter `RTSRun FinalStand`. Check `RTSCampaignStatus` for Completed. See [campaign launches](Campaigns.md).

For the [shared desktop workflow](CrossPlatform.md), run `bash package.sh` on each target machine. The Windows branch uses `package.cmd`. The native Mac and Linux branches invoke RunUAT.sh.

For a native Mac application, see [Build RTSmachine on macOS](macOS.md). It covers packaging through Unreal Editor or RunUAT.sh and finding the resulting app bundle.

The Win64 Development package runs the prototype without opening Unreal Editor. The same Game executable can host a listen server or join one. Keep the complete Windows folder together.

## Phase 8 integration

Development game packages include `Scripts/Effects.rts` for the Ridge comparison. An older archive without this file needs rebuilding. Use the [integration suite](PresentationIntegration.md) to test the packaged game against the editor on the same machine.

## Find the executable

Close running editor and game processes first. In MSYS or Git Bash, start in the repository root and set `UE_ROOT` to the engine folder containing `Engine`. Use a server-capable source engine for the dedicated targets.

| Build and test | Default launcher relative to the repository |
| --- | --- |
| `bash regression.sh package` | `.out/Packages/Windows/RTSmachine.exe` |
| `bash regression.sh dedicated` | `.out/Dedicated/WindowsServer/RTSmachineServer.exe` and `.out/Dedicated/WindowsClient/RTSmachineClient.exe` |

`bash build.sh` compiles the editor target. Raw binaries in `Binaries/Win64` are build products. Distribute the entire archived Windows, WindowsServer or WindowsClient directory with its assets and dependencies. `RTS_ARCHIVE` and `RTS_DEDICATED_ARCHIVE` override these defaults. For isolated test archives use the path printed by the build or recorded in the regression report. The [source build workflow](Dedicated.md) generates a fresh `.out/Native-*` directory.

## Packaged missions

[DefaultGame.ini](../Config/DefaultGame.ini) includes `/Game/Missions` in the cook. Save mission assets there and include any additional world packages in the map list. Rebuild the archive after editing assets. Run `./RTSmachine.exe -RTSMission=FieldSurvey` inside the staged Windows folder. The package suite checks all twenty-four example IDs through selection and discovery. It runs the three [integrated missions](MissionIntegration.md) with staged scripts and checks their victory rules. It discovers FoundryLesson and runs [FoundryRush](MissionAuthoring.md) to victory without the editor module. It checks [Waypoints](MissionView.md) for a paused view with the Stockpile marker and discovers SplitOrders. It checks [FinalStand](MissionOutcomes.md) for Captured victory and discovers LastScout. It runs [ReliefColumn](MissionActions.md), checks the message, resources and orders, and discovers BlockedPass and AlliedRelief. It runs [SignalGate](MissionTriggers.md) through the delayed bonus and discovers PulseChain. It checks [GateRun](MissionRegions.md) for a same-tick entry and exit, verifies Overlook occupancy and discovers HighPass. It runs [SupplyLine](MissionObjectives.md) through the completed Recruit goal and discovers RushOrder. It adds two Supplies in WatchPost, checks [countdown expiration](MissionTimers.md) at tick 2 and discovers SignalRelay. It also launches FieldSurvey and Frontier and checks the starter, clock, factory, balance and camera. See [mission launch options](Missions.md).

## Build and test from Bash

Close Unreal Editor and running copies of the game. Use the [regression prerequisites](Regression.md) and run from the repository root.

```bash
export UE_ROOT="$HOME/Epic Games/UE_5.9"
bash regression.sh package
./.out/Packages/Windows/RTSmachine.exe -windowed -ResX=1600 -ResY=900
```

The package suite runs framework checks, calls [package.cmd](../package.cmd) and tests the archive. A failed build skips the smoke test to avoid using stale output. The default build limit is one hour. The packaged game checks get another 20 minutes. For slower first cooks use `bash regression.sh package --timeout package-build=7200`. To retest a current archive use `bash regression.sh package --skip-build`. Set `RTS_ARCHIVE` to an absolute Windows path such as `D:\Builds\RTSmachine` to override the destination. The launcher will be under its `Windows` subdirectory. Use a fresh directory for a release candidate to avoid leftover files.

The [packaged-game checks](../Tests/Regression/packaged.py) verify both executables, a cooked pak and thirty script files including [Opening and Reference](Reference.md). To use the packaged launcher set `RTS_ARCHIVE` to the directory containing `Windows` and run `bash play.sh practice`. The standalone run loads the default map, verifies the meshes and tint, executes PreciseMove and checks a 1600 × 900 capture. A second test starts a headless listen host and rendered remote player on loopback port 17860 (override with RTS_TEST_PORT). It checks viewport selection, independent movement, remote harvesting, delivery, construction and production through rally arrival, matching snapshots, replicated HP, remote attacks and lethal damage cleanup.

Look under `Saved/Regression/<run>/` for results.json, package-build.log and package-smoke.log. The package-smoke directory contains process logs and isolated user directories. Inspect the images for visual defects. A local check cannot verify prerequisites on a clean PC.

## Which build do I need?

| Goal | Target | Output |
| --- | --- | --- |
| Work in Unreal Editor | [RTSmachineEditor](../Source/RTSmachineEditor.Target.cs) | Editor modules used by build.sh and the regression suite |
| Run without Unreal Editor, host a listen server or join one | [RTSmachine](../Source/RTSmachine.Target.cs) | Packaged Game executable and cooked content |
| Run a dedicated server without a local player | [RTSmachineServer](../Source/RTSmachineServer.Target.cs) | Requires a server-capable engine build |
| Distribute a client-only build | [RTSmachineClient](../Source/RTSmachineClient.Target.cs) | Requires a client-capable engine build |

## Package the current game

Use **Development** for the prototype. Shipping excludes the diagnostic HUD and development commands used in the current acceptance checks.

1. Open RTSmachine.uproject in Unreal Editor. In Project Settings → Maps & Modes check the Game Default Map. The native prototype uses `/Engine/Maps/Entry` with RTSMatch as the default game mode.
2. In the toolbar choose **Platforms → Windows**. Under Binary Configuration select **Development**.
3. Select **Package Project** and choose a staging directory, for example `D:\Builds\RTSmachine`. Check the Output Log if packaging fails.
4. Open the staged Windows directory and run `RTSmachine.exe`. Keep the entire staged directory together, including Engine, content and binary subdirectories. Copy that directory to a test machine to verify prerequisites.
5. Confirm the starter vehicle appears, select it and issue a movement order. The prototype loads engine Cube, Cylinder and LevelColorationUnlitMaterial assets by path. If the packaged view lacks meshes, check the packaged log for missing cooked assets. Verify the packaged map and asset inclusion before distributing.

Epic's [Windows packaging instructions](https://dev.epicgames.com/documentation/unreal-engine/packaging-your-project?lang=en-US) cover the build, cook and stage operations.

### Package from Git Bash

Use [package.cmd](../package.cmd) from the repository root. Close the editor and game first. The helper builds, cooks, stages and archives a Win64 Development Game with Unreal Automation Tool. It defaults to the ignored `.out/Packages` directory. Override RTS_ARCHIVE to use a different output location.

```bash
export UE_ROOT="$(cygpath -aw "$HOME/Epic Games/UE_5.9")"
export RTS_ARCHIVE='D:\Builds\RTSmachine'
MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c package.cmd
```

From a Windows Command Prompt, set UE_ROOT to the Windows path and execute `package.cmd` directly. Check for an Automation Tool exit code of zero, then look for `Windows/RTSmachine.exe` in the archive directory. [Development staging rules](../Source/RTSmachine/RTSmachine.Build.cs) copy IndustrialExpansion, HoldTheLine, OperationNorthernPass, FinalStand, ReliefColumn, AlliedRelief, SignalGate, GateRun, SupplyLine, Construct, CancelBuild, Factory, Produce, BlockedExit, Health, FactoryLoss, Combat, CeaseFire, Victory, Draw, Opening, Reference, Delivery, Unload, Harvest, MovementTest, PreciseMove, SnapshotTest, Square and TickTrace into Windows/RTSmachine/Scripts as loose files. Other local scripts stay outside the package. The [cook settings](../Config/DefaultGame.ini) include the entry map and the engine directories used by the prototype visuals.

### Try a listen server

From the packaged folder, use separate Bash terminals on the same PC. Start the host first, then the client. Use an unused port. These commands assume the default map was cooked.

```bash
MSYS2_ARG_CONV_EXCL='*' ./RTSmachine.exe '/Engine/Maps/Entry?listen' -port=7777 -MULTIHOME=127.0.0.1 -windowed -log
```

```bash
./RTSmachine.exe 127.0.0.1:7777 -windowed -log
```

Both processes use the Game executable. The host plays and runs the authoritative simulation. Verify that both windows can independently select and move their own vehicles.

## Separate dedicated server and client

The [dedicated workflow](Dedicated.md) uses separate Win64 Development Server and Client targets. The standard Game package remains the listen-server option. See [Epic’s dedicated server guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine) for the source-engine workflow.
