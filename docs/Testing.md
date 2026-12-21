# Phase 2.3 regression checklist

[Project home](../README.md) · [Diagnostics](Diagnostics.md)

Record the commit, engine version, platform and results when using this checklist for a release. The manual checks below describe expected behavior.

## Automated checks

- [ ] Run `bash check.sh` from the repository root. Expect `RTS selection tests passed`, `RTS presentation tests passed`, `RTS camera tests passed`, `RTS spatial tests passed`, `RTS diagnostics tests passed` and `RTS lifecycle tests passed`. These tests exercise the model without starting Unreal.
- [ ] Close the editor, set UE_ROOT and run `bash build.sh`. Verify the Development editor build succeeds.
- [ ] Open the editor. In the Output Log command field run `Automation RunTests RTS.Foundation`. Look for **Success** on `RTS.Foundation.Selection`, `RTS.Foundation.Visuals`, `RTS.Foundation.Camera`, `RTS.Foundation.Spatial`, `RTS.Foundation.Diagnostics` and `RTS.Foundation.Lifecycle`. Confirm six tests ran. The visual test creates an isolated world, removes a shared instance, then checks transform updates on the surviving entity and verifies cleanup. They do not verify the rendered HUD or network ownership.

## Standalone smoke test

Start a fresh single-player session with the native game mode. Use the in-game console one line at a time.

| Check | Action | Expected observation |
| --- | --- | --- |
| [ ] | Press Play | One persistent starter. Record its ID. |
| [ ] | RTSPause | Record tick T. It stays fixed. |
| [ ] | RTSSpawn 2 | Active 1, Queued 1. |
| [ ] | RTSStep | Tick T+1, Active 2, Queued 0. New entity age 0. |
| [ ] | RTSStep | Tick T+2. Temporary entity age 1. |
| [ ] | RTSStats | LogRTS lists both owners and keys. |
| [ ] | RTSResume | Temporary entity expires at T+41. Active returns to 1. |
| [ ] | RTSRemove followed by the starter ID, twice on separate lines | Removed followed by Missing. Active 0. |
| [ ] | RTSHUD twice | Panel hides and returns. |

## Selection acceptance

- [ ] Follow the [selection walkthrough](Selection.md). Verify click, empty-space clear, Shift toggle, reverse drag, additive drag and Ctrl-click type filtering.
- [ ] Save a group containing a vehicle and a beacon. Resume, wait for expiry and recall. Verify only the vehicle returns. Remove it and check the recalled set is empty.
- [ ] Turn off Selectable on one type and restart. Check that clicking, dragging and RTSSelect skip it. Verify a listen-server host cannot select a remote owner's entity.
- [ ] Check Home, F, C and group keys while paused. Verify opening the console mid-drag cancels the gesture. Check camera movement and zoom after release.

For the optional rendered smoke check, launch the default editor game with a rendering device, a 1600 by 900 viewport and the arguments below. The test invokes the viewport picking path with synthetic screen coordinates. It does not exercise hardware input.

    -game -RTSSelectionSmoke -RTSVisualSmoke -ExecCmds="RTSPause,RTSStep,RTSSpawnAt 1 420 550 0,RTSSpawnAt 2 -430 580 0,RTSStep,RTSRotate 2 0 40 0,RTSStep"

Check for "RTS selection viewport checks passed" in the log and two selected vehicles in the screenshot.

## Presentation acceptance

- [ ] Run the [two-type demo](Entities.md). Check team colors, headings and IDs. Check the vehicle moves and keeps its rotation after teleporting.
- [ ] Toggle RTSLabels, RTSHUD and RTSGrid separately. Meshes should remain visible.
- [ ] Verify a denied command leaves the visual unchanged. Check the beacon disappears on expiry. Remove all remaining entities and verify RTSVisuals reports zero entities and zero instances.
- [ ] Assign a custom mesh and scale to a Data Asset. Start a new session, inspect its orientation, and verify the simulation position is unchanged. Restart PIE to check for stale instances.
- [ ] In a listen-server session inspect both owners from the host. Move the host's starter aside if both players started at the same point. Remote clients do not receive entity visuals yet.

For a repeatable screenshot, launch a development editor game with `-game -RTSVisualSmoke` and a rendering device. The presenter requests a screenshot with UI two seconds after first use. Check Saved/Screenshots for the result. The timer is a capture aid. Inspect the image for actual geometry after shader compilation.

## Camera acceptance

- [ ] Click inside the viewport. Verify the perspective grid, central cross and bottom readout. Toggle RTSGrid and RTSHUD independently.
- [ ] Hold W, then D. Check pan follows the current heading after E rotates the view. Try the arrows and Shift. Press Home.
- [ ] Check middle-button dragging, wheel zoom and Page Up/Down tilt. Verify the distance stops at 300 and 12000 and the pitch stops at −85° and −25°.
- [ ] Enable RTSEdgeScroll, move to each edge and verify the direction. Move the pointer outside the viewport, open the console or switch windows. Verify input stops. Disable edge scrolling afterward.
- [ ] Use RTSPause, then RTSFocus 123 -456 789. Check RTSCamera. With default limits, RTSFocus 0 0 100001 should fail without changing the view. Reset the camera and check that entity #1 and the simulation tick have not changed. Resume.
- [ ] In separate listen-server and client windows move the client's camera. Verify the host view and entity positions stay unchanged. Test a custom world with a nonzero starter and check Home on both players.

The portable tests cover diagonal speed, timestep behavior, orientation, drag, zoom, bounds and edge thresholds. RTS.Foundation.Camera verifies that Unreal's view direction points at the expected focus. Physical input, viewport focus and multiplayer behavior require the checks above.

## Spatial regression

- [ ] Follow the [3D exercise](Spatial.md). Verify one sphere hit and two horizontal hits. Check negative Z and all three angles after the second step.
- [ ] With default rules and a live starter, enter `RTSPause`, `RTSTeleport 1 0 0 100001` and `RTSStep`. Expect OutsideBounds. Confirm the position is unchanged with `RTSPosition 1`. Resume.
- [ ] Configure a stationary type. Confirm rotation and teleport produce Restricted while owner removal still succeeds.
- [ ] From a remote client try RTSSpawnAt and verify no new entity appears. From the host try teleporting the client's entity and verify Forbidden.

## Two-player authority test

- [ ] Start two PIE players using a listen server. Use the host's RTSStats output to match the two starter IDs to their owners.
- [ ] On the remote client, try RTSPause and RTSSpawn 1. The host clock continues and the active count stays at two.
- [ ] On the client, request removal of the host's ID. Verify Forbidden on the server and both entities still present.
- [ ] Remove the client's own ID from the client. Expect Removed, then Missing on retry. Verify the host can still remove its own entity.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| External build reports Live Coding active | Save work and close the editor and game before rebuilding. |
| No panel | Use standalone or the listen-server host, confirm RTSMatch is active, then toggle RTSHUD. Check LogRTS for a starter event. |
| Queued commands stay pending | Use RTSStep while paused or RTSResume. |
| Unknown key | Inspect RTSStats and the assigned Rules catalog. |
| Fewer than six tests appear | Rebuild the editor target with Phase 2.3 sources and reopen the project. |
| Headless startup fails before tests | Run the editor checks above. The successful UE 5.9 headless retry used a memory cache and omitted the earlier NoSound and NoShaderCompile flags. The exact cause remains undetermined. |
