# Phase 2.4.1 regression checklist

[Project home](../README.md) · [Diagnostics](Diagnostics.md)

Record the commit, engine version, platform and results when using this checklist for a release. The manual checks below describe expected behavior.

## Automated checks

- [ ] Run `bash check.sh` from the repository root. Expect `RTS script tests passed`, `RTS movement tests passed`, `RTS selection tests passed`, `RTS presentation tests passed`, `RTS camera tests passed`, `RTS spatial tests passed`, `RTS diagnostics tests passed` and `RTS lifecycle tests passed`. These tests exercise the model without starting Unreal.
- [ ] Close the editor, set UE_ROOT and run `bash build.sh`. Verify the Development editor build succeeds.
- [ ] Open the editor. In the Output Log command field run `Automation RunTests RTS.Foundation`. Look for **Success** on `RTS.Foundation.Scripts`, `RTS.Foundation.Movement`, `RTS.Foundation.Selection`, `RTS.Foundation.Visuals`, `RTS.Foundation.Camera`, `RTS.Foundation.Spatial`, `RTS.Foundation.Diagnostics` and `RTS.Foundation.Lifecycle`. Confirm eight tests ran. The visual test creates an isolated world, removes a shared instance, then checks transform updates on the surviving entity and verifies cleanup. They do not verify the rendered HUD or network ownership.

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

## Command script acceptance

- [ ] Start fresh for each [example](Scripts.md). Check all three names with `RTSScripts` and compare LogRTS output to the example table.
- [ ] Run `RTSRun Square | RTSPause`. Try a second script and confirm it is refused. Step once and cancel with `RTSCancelScript`. Confirm the selected route remains.
- [ ] Verify `RTSRun ../Missing` is rejected. Syntax tests also cover invalid numeric arguments, console chaining, nested repeats and expansion limits.

## Movement acceptance

- [ ] Run the [25 cm step exercise](Movement.md). Confirm replace, append, stop and explicit vertical travel.
- [ ] Right-click with the console closed. Shift-right-click twice. Check cyan paths, gold destinations and X to stop. Deselecting must leave movement active.
- [ ] Select several entities. Confirm XY offsets are preserved at the destination. Check a stationary member rejects movement without preventing other units from proceeding.
- [ ] Try a blocked replacement and verify the old route continues. Confirm an expiring beacon leaves no route. Check the route overlay independently of RTSGrid.
- [ ] Verify foreign orders are rejected and a removed ID cannot resume a route.

To test viewport projection on the native entry map, launch the editor game at 1600 × 900 with these development arguments.

    -game -RTSNavigationDemo -RTSMovementSmoke -RTSVisualSmoke -ExecCmds="RTSPause,RTSStep,RTSSelect 1"

Look for "RTS movement viewport checks passed" in the log. This exercises the cursor order handler with synthetic coordinates, verifies both destinations within one screen pixel and checks clearance. The screenshot should show a route around a red rectangle. Physical input still needs a hands-on check.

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

Verify that the server controls the simulation and checks ownership on removal requests. Use a fresh Development session on one computer. Run commands manually in the indicated game window. Only the host can run scripts, so `RTSRun` cannot exercise the remote client's permissions.

### Set up Play In Editor (PIE)

1. Open `RTSmachine.uproject`. Note your current Play settings so you can restore them afterward.
2. Open the **⋮** menu beside **Play**. Select **New Editor Window (PIE)**, set **Number of Players** to **2** and choose **Net Mode → Play As Listen Server**. Enable **Run Under One Process** under Advanced Settings if available. See [Epic's multiplayer testing guide](https://dev.epicgames.com/documentation/unreal-engine/testing-multiplayer-in-unreal-engine?lang=en-US).
3. Open **Window → Output Log** and filter for `LogRTS`. Keep the log visible to check the server's responses.
4. Press **Play**. Arrange the **Server** (host) and **Client 1** (remote player) windows side by side. Click inside the intended game window and press **~** to open its console. Enter one command at a time.
5. Wait for both players to join. The client may lack vehicles and the diagnostics HUD until state synchronization is implemented. Use the server's log and HUD to judge the test.

### Identify the two starters

On the **server**, enter `RTSStats`. Confirm the summary says `Running` and `Active 2`. If the simulation is paused, enter `RTSResume` on the server. Look for two ownership rows in the Output Log, like these.

```text
#1 owner=P256 key=1 age=119
#2 owner=P257 key=1 age=118
```

Match the entity rows to the host HUD. A mint green marker identifies the host's entity and a gold marker identifies the client's. Use `RTSHUD` on the server if the panel is hidden.

- [ ] Record the host and client entity IDs. Use the number after `#` for `RTSRemove`. The number after `P` identifies the player.
- [ ] Confirm the starters have different owners. The steps below assume host entity **1** and client entity **2**. Substitute your actual IDs throughout.

### Check client permissions

1. On the **client**, enter `RTSPause`, then `RTSSpawn 1`. Each should display `Diagnostics require a local development host.`
2. On the **server**, run `RTSStats` twice a few seconds apart.
3. Check both summaries and the entity rows.

- [ ] The simulation stays `Running`, the tick increases and both original entities remain. The active count stays at 2.

### Check removal requests

Perform the rows in order. After each request, wait for the server's next simulation tick and check the event in `LogRTS`. Run `RTSStats` on the **server** before proceeding. The player in a removal event is the requester, even when the server denies the request.

| Done | Game window | Command | Expected server event | Remaining entities |
| --- | --- | --- | --- | --- |
| ☐ | Client | `RTSRemove 1` | `Forbidden` (result 5) for the host's ID | Both, active 2 |
| ☐ | Client | `RTSRemove 2` | `Removed` (result 1) for the client's ID | Host only, active 1 |
| ☐ | Client | `RTSRemove 2` again | `Missing` (result 4) for the same ID | Host only, active 1 |
| ☐ | Server | `RTSRemove 1` | `Removed` (result 1) for the host's ID | None, active 0 |

For example, if player P257 tries to remove the host's entity 1, the server should log a pair of lines like these. The tick will vary.

```text
T250   Forbidden   #1   P257
tick=250 player=257 entity=1 result=5
```

- [ ] Confirm the final server summary shows `Active 0` and `Queued 0`.
- [ ] Stop PIE and restore the original Play settings. For single-player development, use **Number of Players → 1** and **Net Mode → Play Offline**.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| External build reports Live Coding active | Save work and close the editor and game before rebuilding. |
| No panel | Use standalone or the listen-server host, confirm RTSMatch is active, then toggle RTSHUD. Check LogRTS for a starter event. |
| Queued commands stay pending | Use RTSStep while paused or RTSResume. |
| Unknown key | Inspect RTSStats and the assigned Rules catalog. |
| Fewer than eight tests appear | Rebuild the editor target with Phase 2.4.1 sources and reopen the project. |
| Headless startup fails before tests | Run the editor checks above. The successful UE 5.9 headless retry used a memory cache and omitted the earlier NoSound and NoShaderCompile flags. The exact cause remains undetermined. |
