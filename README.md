# RTSmachine

RTSmachine is a C++ real-time strategy simulation for Unreal Engine 5.9. Phase 2.4.1 adds [command scripts](docs/Scripts.md). Try `RTSRun TickTrace` after the starter appears. Phase 2.4 lets standalone players and listen-server hosts issue movement orders, queue destinations and navigate around static barriers. The starter is a tracked vehicle. Temporary beacons expire after 40 simulation ticks by default.

## Development status

| Milestone | Status | What you can try |
| --- | --- | --- |
| 1.0–1.5 Foundation and diagnostics | Implemented through `v0.1.5` | [Pause and step the simulation](docs/Diagnostics.md) |
| 2.0 Spatial simulation | Tagged `v0.2.0` | [Compare sphere and horizontal queries](docs/Spatial.md) |
| 2.1–2.2 Camera and presentation | Implemented, unreleased | [Move the camera](docs/Camera.md) and [inspect entities](docs/Entities.md) |
| 2.3 Entity selection | Tagged `v0.2.3` | [Select units and store groups](docs/Selection.md) |
| 2.4.1 Command scripts | Implemented | [Run batches with waits and repeats](docs/Scripts.md) |
| 2.4 Movement and navigation | Implemented, acceptance pending | [Queue and stop movement](docs/Movement.md) |
| 2.5–2.6 Multiplayer | Planned | Synchronize views and verify independent control |

See the [full roadmap](docs/Roadmap.md) for dependencies and later phases or the [changelog](CHANGELOG.md) for release history.

## Find your way around

- **Play** — [Keyboard, mouse and console reference](docs/Controls.md)
- **Develop** — [Architecture diagram](docs/Architecture.md) · [Design decisions](docs/DesignDecisions.md)
- **Verify a change** — [Contributing](CONTRIBUTING.md) · [Regression checklist](docs/Testing.md)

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
RTSSpawnAt 2 240 420 0
RTSStep
```

A beacon should appear beside the starter. Use `RTSVisuals` to inspect mesh counts and `RTSStats` to list IDs under `LogRTS`. Try selecting both while paused. Enter `RTSResume` to continue. The beacon expires after 40 simulation ticks, about two seconds at the default rate. The starter remains.

## Move the camera

Click the game viewport and close the console. Use WASD to pan, Q/E to orbit and the mouse wheel to zoom. Home resets the view. Try `RTSFocus 500 300 100` and `RTSCamera` in the console. The grid moves independently of simulation time. See [camera and input](docs/Camera.md) for the full controls.

## Select units

Click the vehicle to see a gold ring. Drag around multiple units or Shift-click to toggle one. Store a group with Ctrl+1 and recall it with 1. F centers the camera and C clears the selection. See the [three-entity walkthrough](docs/Selection.md).

## Move a selection

With the console closed, select the vehicle and right-click an open spot on the grid. Shift-right-click to append another destination. Press X to stop. If paused, use `RTSStep` to process an order or `RTSResume` to watch continuous travel. See [movement and navigation](docs/Movement.md) for the obstacle demo and 3D orders.

## Inspect the starter

Enter `RTSPosition 1` to inspect the starter and `RTSBounds` to see world limits. Try the [vertical separation test](docs/Spatial.md) to compare sphere and XY searches.

## Before extending the engine

Run the [regression checks](docs/Testing.md). Keep authoritative state changes in the model and UI code in the HUD. The next planned milestone adds multiplayer state synchronization. Current remote clients have no replicated entity view.
