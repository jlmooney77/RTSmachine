# Windows executables and multiplayer builds

[Project home](../README.md) · [Regression suite](Regression.md) · [Multiplayer](Multiplayer.md)

**Verification status.** The helper passed an argument and path-quoting check using a mock Automation Tool. A Windows package has yet to be cooked, launched and checked for asset inclusion and multiplayer connectivity. See [development status](DevelopmentStatus.md).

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

From a Windows Command Prompt, set UE_ROOT to the Windows path and execute `package.cmd` directly. Check for an Automation Tool exit code of zero, then look for `Windows/RTSmachine.exe` in the archive directory. If the console scripts are needed during development, copy the project's Scripts folder into the staged RTSmachine project directory. These loose files are outside the Content folder.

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
