# Windows executables and multiplayer builds

[Project home](../README.md) · [Regression suite](Regression.md) · [Multiplayer](Multiplayer.md)

The Win64 Development package runs the prototype without opening Unreal Editor. The same Game executable can host a listen server or join one. Keep the complete Windows folder together.

## Build and test from Bash

Close Unreal Editor and running copies of the game. Use the [regression prerequisites](Regression.md) and run from the repository root.

```bash
export UE_ROOT="$HOME/Epic Games/UE_5.9"
bash regression.sh package
./.out/Packages/Windows/RTSmachine.exe -windowed -ResX=1600 -ResY=900
```

The package suite runs framework checks, calls [package.cmd](../package.cmd) and tests the archive. A failed build skips the smoke test to avoid using stale output. The default packaging limit is one hour. For slower first cooks use `bash regression.sh package --timeout package-build=7200`. To retest a current archive use `bash regression.sh package --skip-build`. Set `RTS_ARCHIVE` to an absolute Windows path such as `D:\Builds\RTSmachine` to override the destination. The launcher will be under its `Windows` subdirectory. Use a fresh directory for a release candidate to avoid leftover files.

The [packaged-game checks](../Tests/Regression/packaged.py) verify both executables, a cooked pak and five script files. The standalone run loads the default map, verifies the meshes and tint, executes PreciseMove and checks a 1600 × 900 capture. A second test starts a headless listen host and rendered remote player on loopback port 17860 (override with RTS_TEST_PORT). It checks viewport selection, independent movement, matching snapshots and removal cleanup.

Look under `Saved/Regression/<run>/` for results.json, package-build.log and package-smoke.log. The package-smoke directory contains process logs and isolated user directories. Inspect the images for visual defects. A local check cannot verify prerequisites on a clean PC.

## Which build do I need?

| Goal | Target | Output |
| --- | --- | --- |
| Work in Unreal Editor | [RTSmachineEditor](../Source/RTSmachineEditor.Target.cs) | Editor modules used by build.sh and the regression suite |
| Run without Unreal Editor, host a listen server or join one | [RTSmachine](../Source/RTSmachine.Target.cs) | Packaged Game executable and cooked content |
| Run a dedicated server without a local player | Proposed RTSmachineServer | Requires a Server target and server-capable engine build |
| Distribute a client-only build | Proposed RTSmachineClient | Requires a Client target and client-capable engine build |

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

From a Windows Command Prompt, set UE_ROOT to the Windows path and execute `package.cmd` directly. Check for an Automation Tool exit code of zero, then look for `Windows/RTSmachine.exe` in the archive directory. [Development staging rules](../Source/RTSmachine/RTSmachine.Build.cs) copy MovementTest, PreciseMove, SnapshotTest, Square and TickTrace into Windows/RTSmachine/Scripts as loose files. Other local scripts stay outside the package. The [cook settings](../Config/DefaultGame.ini) include the entry map and the engine directories used by the prototype visuals.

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

This repository currently declares Game and Editor targets. The inspected Windows UE 5.9 installation lists Game and Editor configurations. Epic's [dedicated server guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine) uses a source build of Unreal Engine.

For that workflow, associate the project with a server-capable source build. Create `Source/RTSmachineServer.Target.cs` and `Source/RTSmachineClient.Target.cs` with matching target class names and TargetType.Server and TargetType.Client. Keep the RTSmachine module, V8 defaults and UE 5.9 include order. Regenerate project files, build Development Server and Development Client, then cook and stage content for each target.

The existing loopback tests exercise a listen server. A dedicated server needs a separate acceptance test with two connecting clients, including distinct spawn positions, ownership and disconnect behavior. A dedicated host has no local player to run host-only diagnostics.
