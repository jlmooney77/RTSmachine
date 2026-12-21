# Change history

## Unreleased

### Phase 2.4.1 command scripts

- Added host script listing, execution and cancellation with preflight validation, tick waits, bounded repeats and messages.
- Added [examples](docs/Scripts.md), parser tests and Unreal tick scheduling coverage.

### Phase 2.4 movement and navigation

- Added right-click movement, queued destinations, stop orders and selected-route visualization.
- Added fixed-tick 3D travel, per-type speed, static XY navigation barriers and adjustable clearance.
- Added portable, Unreal and viewport checks. See [movement](docs/Movement.md).

## v0.2.3 — Selection, presentation and camera

### Phase 2.3 entity selection

- Added click and box selection, Shift modifiers, same-type selection, ten groups and camera centering.
- Added per-type selection eligibility, ownership filtering and cleanup on removal or expiry.
- Added gold rings, a selection count, six console commands and regression tests. See [selection](docs/Selection.md).

### Phase 2.2 visible entities

- Added instanced vehicles and beacons, owner colors, heading chevrons, optional custom meshes and visual scale.
- Added RTSLabels and RTSVisuals. Default rendering is local to standalone and listen-server hosts.
- Added portable presentation tests, RTS.Foundation.Visuals and an opt-in screenshot check. See [visible entities](docs/Entities.md).

### Phase 2.1 camera and input

- Added per-player pan, orbit, tilt, zoom, drag, optional edge scrolling and reset.
- Added a projected development grid, camera readout and five local console commands.
- Added standalone camera tests and RTS.Foundation.Camera. Rebuild the editor target and follow the [camera guide](docs/Camera.md).

## v0.2.0 — Phase 2.0 spatial simulation

- Added portable 3D transforms, per-match bounds and type restrictions. Existing types default to the origin.
- Added seven host commands for spawning, inspecting and changing transforms and querying XYZ or XY distances.
- Preserved result codes 0–5 and appended four spatial outcomes. Added standalone tests and RTS.Foundation.Spatial.
- Rebuild the editor target before opening the project. See the [3D guide](docs/Spatial.md).

## v0.1.5 — Phase 1.5 diagnostics

- Added a host HUD with simulation time, entity ownership markers, queue depth and recent events.
- Added RTSHelp, RTSHUD, RTSStats, RTSSpawn, RTSPause, RTSStep and RTSResume. RTSRemove retains server-side ownership checks.
- Added readable LogRTS events alongside existing numeric records.
- Added pause, step and resume coverage to the standalone suite and the Unreal automation group.

Existing default catalogs and fixed-step behavior continue to work. Close the editor and rebuild the editor target before using the new controller commands. See the [test checklist](docs/Testing.md).

## Phase 1 — Foundation

- Introduced the fixed-step model, configurable entity definitions, player ownership, removal RPC and lifecycle tests.
- Updated the project for UE 5.9 with V8 target settings and a Windows build wrapper that handles spaces in engine paths.
