# Change history

## Unreleased — Phase 1.5 diagnostics

- Added a host HUD with simulation time, entity ownership markers, queue depth and recent events.
- Added RTSHelp, RTSHUD, RTSStats, RTSSpawn, RTSPause, RTSStep and RTSResume. RTSRemove retains server-side ownership checks.
- Added readable LogRTS events alongside existing numeric records.
- Added pause, step and resume coverage to the standalone suite and the Unreal automation group.

Existing default catalogs and fixed-step behavior continue to work. Close the editor and rebuild the editor target before using the new controller commands. See the [test checklist](docs/Testing.md).

## Phase 1 — Foundation

- Introduced the fixed-step model, configurable entity definitions, player ownership, removal RPC and lifecycle tests.
- Updated the project for UE 5.9 with V8 target settings and a Windows build wrapper that handles spaces in engine paths.
