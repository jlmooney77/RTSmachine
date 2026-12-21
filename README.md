# RTSmachine

RTSmachine is a C++ real-time strategy simulation for Unreal Engine 5.9. Phase 2.0 adds XYZ positions, quaternion rotations, configurable world bounds and radius queries. The host sees a diagnostics panel. World rendering comes later.

[3D spatial guide](docs/Spatial.md) · [Console and HUD](docs/Diagnostics.md) · [Architecture and configuration](docs/Architecture.md) · [Test checklist](docs/Testing.md) · [Change history](CHANGELOG.md)

## Build on Windows

Use Unreal Engine 5.9, Visual Studio 2022 C++ build tools, a Windows SDK and Git Bash. The validated editor build used MSVC 14.44 and Windows SDK 10.0.26100.0. The game and editor targets use V8 build settings and UE 5.9 include order.

1. Close the editor and running game instances so Live Coding releases the binaries.
2. From the repository root in Git Bash, set the engine path to the directory containing `Engine`. Adjust the example for your installation.

```bash
export UE_ROOT="$HOME/Epic Games/UE_5.9"
bash build.sh
```

3. Look for `Result: Succeeded` or an up-to-date target. Open `RTSmachine.uproject` with UE 5.9. The build produces editor modules. Launching the project is a separate step.

For the standalone C++17 tests, run `bash check.sh` from a shell with a compiler on PATH. With MSVC, start Git Bash from an x64 Visual Studio developer prompt. The build script also has a native Linux target, which remains unverified.

## First session

Choose one player in Standalone mode and press Play. The default game mode queues a starter entity. After the first simulation tick, look for **Active 1** and a **Created** event. Open the in-game console with the tilde key and enter each command separately.

```text
RTSPause
RTSSpawn 2
RTSStep
RTSResume
```

The queued type 2 becomes a new entity on the step. Its marker disappears 40 simulation ticks later, about two seconds at the default rate. The starter remains. Use `RTSStats` and filter the Output Log for `LogRTS` to see all active entities.

## Inspect the starter

Enter `RTSPosition 1` to inspect the starter and `RTSBounds` to see world limits. Try the [vertical separation test](docs/Spatial.md) to compare sphere and XY searches.

## Before extending the engine

Run the [regression checks](docs/Testing.md). Keep authoritative state changes in the model and UI code in the HUD. The next planned milestone covers camera controls, selection, movement and multiplayer presentation. Current remote clients have no replicated entity view.
