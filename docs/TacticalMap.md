# Phase 8.10 — Tactical map

[Phase 8](Phase8.md) · [Command HUD](HUD.md) · [Testing](Testing.md#phase-810-tactical-map)

## Finish Patrol from the map

With a built UE 5.9 Development Editor and `UE_ROOT` configured, run the following from the repository root.

```bash
bash play.sh game TacticalLab Patrol
```

1. Click **Next** in the bottom panel to select vehicle #1. Find its white outline on the map at the upper right.
2. Left-click the gold diamond to look at **Ridge**. The white wedge points in the camera's viewing direction. Rotating the camera leaves +Y up and +X right on the map.
3. Right-click the same diamond to move. The brief accent diamond is a local request marker. Watch the vehicle move and wait for the objective to change.
4. Repeat for **Beacon** and **Extraction**. Expect victory under `PassSecured`. The tactical map closes when play ends.

![Patrol at 960×540 with the camera and order centered on Beacon](images/SectorMap.png)

Run `bash play.sh game SurveyLab Patrol` to try the same route with a wider extent and compact controls. The grid keeps the same distance per pixel on both axes. Blank margins around it consume pointer input.

![Survey Map at 1024×768 with the rectangular grid fitted inside its panel](images/SurveyMap.png)

## Read and use the map

| Mark or input | Meaning |
| --- | --- |
| Accent square, pale square, coral square | Own entity, unowned entity, other player. Color alone does not establish hostility. |
| White diamond, white wedge | Selected entity and camera focus with heading |
| Gold diamond | Active mission marker provided to this player |
| Dark, dim and bright cells | Unknown, explored and currently visible ground when sight data is available |
| Hollow pale diamond | Last reported position while the player's intelligence feed retains it |
| Left-click | Center the camera on the grid point. With **Move** or **Set rally** armed, issue that order instead. |
| Right-click | Move the selected units or set the selected producer's rally point. An armed command or placement takes precedence and cancels. |
| Shift + move | Append to the movement queue |

All map orders refer to ground coordinates. Clicking a contact never supplies its ID as a target. Use the command panel for attacks, gathering, delivery or construction. Movement retains normal altitude handling. Terrain supplies ground elevation for focus and rally points. The host still validates ownership, capabilities, bounds and routes. The tactical map is a pointer control and hides during controller play and locked HUD states.

## Configure a game

Create a **Data Asset** of class `RTSTacticalMapDefinition` under `/Game/TacticalMaps`. Select it under **Presentation → Tactical Map** alongside a **Command HUD** on a [game definition](GameDefinitions.md). An empty map reference keeps the existing HUD. Use **Window → RTS Workspace → Related** to check links, then **Validate all**.

| Setting | Authoring guidance |
| --- | --- |
| Tactical Id | Use a unique mission-style identifier. |
| Size | Set the longest grid edge to 140–280 logical pixels. The command HUD scale and viewport determine the displayed size. |
| Use World Bounds | Fit the full camera bounds. For a small mission in a large world, leave this off. |
| Lower and Upper | Supply finite XY limits in centimeters, at least one centimeter apart on each axis. The view clips to camera limits. A disjoint extent hides the panel. |
| Show Memory | Display available last-known positions. This does not change what the server remembers or sends. |

| Game | Definition | Extent in cm | HUD | Memory |
| --- | --- | --- | --- | --- |
| [Tactical Lab](../Content/Games/TacticalLab.uasset) | [SectorMap](../Content/TacticalMaps/SectorMap.uasset) | ±1,800 on both axes, size 224 | Field Orders | On |
| [Survey Lab](../Content/Games/SurveyLab.uasset) | [SurveyMap](../Content/TacticalMaps/SurveyMap.uasset) | ±4,000 X and ±2,400 Y, size 266 | Compact Orders | Off |

Both games offer **Patrol**, **Defense**, **Industry**, **Ridge** and **Pass**. In two terminals run `bash play.sh host-game SurveyLab Ridge` and then `bash play.sh join 127.0.0.1`. The joining player should initially see only their unit. Restart both with **Pass** on the host to see both starting units. The terrain changes line of sight. The map reads each player's existing filtered entity and sight views.

## Automated coverage

Run `bash regression.sh presentation`. Portable tests cover clipping, orientation, padding, world bounds and pixel rounding. `RTS.Foundation.TacticalMap` loads both games and checks invalid settings. [Rendered Patrol](../Tests/Regression/full/tactical-map.sh) routes rounded screen coordinates through HUD input and checks camera accuracy within half a pixel per axis. [Network sight](../Tests/Regression/full/tactical-sight.sh) counts contacts drawn by a remote client. See the [acceptance checklist](Testing.md#phase-810-tactical-map) for physical input and packaged checks.
