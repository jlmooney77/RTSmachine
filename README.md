# RTSmachine

RTSmachine is a C++ real-time strategy simulation for Unreal Engine 5.9. Phase 2.2 displays live 3D entities in standalone and on the listen-server host. The starter is a tracked vehicle. Temporary beacons expire after 40 simulation ticks by default.

[Visible entities](docs/Entities.md) · [Camera controls](docs/Camera.md) · [3D spatial guide](docs/Spatial.md) · [Console and HUD](docs/Diagnostics.md) · [Architecture and configuration](docs/Architecture.md) · [Test checklist](docs/Testing.md) · [Change history](CHANGELOG.md)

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

## See the starter and beacon together

In a fresh session enter `RTSPause`, `RTSSpawnAt 2 240 420 0`, then `RTSStep`. Look for a beacon beside the starter. Use `RTSVisuals` to check the instance count. Resume with `RTSResume`. See [visible entities](docs/Entities.md) to configure custom meshes.

## Move the camera

Click the game viewport and close the console. Use WASD to pan, Q/E to orbit and the mouse wheel to zoom. Home resets the view. Try `RTSFocus 500 300 100` and `RTSCamera` in the console. The grid moves independently of simulation time. See [camera and input](docs/Camera.md) for the full controls.

## Inspect the starter

Enter `RTSPosition 1` to inspect the starter and `RTSBounds` to see world limits. Try the [vertical separation test](docs/Spatial.md) to compare sphere and XY searches.

## Before extending the engine

Run the [regression checks](docs/Testing.md). Keep authoritative state changes in the model and UI code in the HUD. The next planned milestone adds entity selection. Current remote clients have no replicated entity view.
