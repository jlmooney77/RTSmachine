# Phase 6.9 — Ground and air navigation

[Phase 6 roadmap](Phase6.md) · [Movement commands](Movement.md) · [Acceptance checks](Testing.md#phase-69-navigation)

For catalog maps with [height grids](Terrain.md), the planner adds steep cells to the ground barriers and samples elevation during movement. The ground and air strategies below use separate flight rules.

## Compare two routes

From the project root, set `UE_ROOT` to your UE 5.9 installation and build the editor target. To use a Development package instead, set `RTS_ARCHIVE` to its archive root. Start each example in a fresh game and open the console with **~** after deployment.

| Launch | Console command | What to watch |
| --- | --- | --- |
| `bash play.sh strategy SkyPass` | [RTSRun SkyPass](../Scripts/SkyPass.rts) | Worker 2 goes around the central ground obstacle. Soldier 4 flies straight over it. |
| `bash play.sh strategy StormFront` | [RTSRun StormFront](../Scripts/StormFront.rts) | The central obstacle is now a no-fly zone. Soldier 4 flies around it. Worker 3 heads straight north, encounters worker 2 and takes a short detour. |

Both strategies use the Alchemists loadout. The soldier is the example airborne unit and retains its existing model and abilities. Amber crosses mark ground obstacles and blue crosses mark air obstacles at flight height. The two rectangles exchange layers between the examples. Their raw XY corners are (−250, −120) to (250, 120) and (650, −120) to (1100, 120) cm. The native planner adds 160 cm of clearance on each side.

The scripts print the initial routes and final positions in **LogRTS**. Both units arrive at X 0, Y 700. The worker arrives at Z 0 and the soldier at Z 600. Look for `Traffic detour #3` in StormFront.

## Issue orders manually

In fresh SkyPass practice, enter each command separately.

```text
RTSPause
RTSNavigation
RTSSelect 2
RTSMove 0 700 0
RTSStep
RTSRoutes
RTSSelect 4
RTSMove 0 700 0
RTSStep
RTSRoutes
RTSResume
```

The worker route includes two `via` points. The airborne route shows only the goal. Use `RTSPosition 2` and `RTSPosition 4` after arrival. The host's `RTSNavigation` overlay adds paths and the ground planner's barriers. Both peers see the strategy's colored exclusions without enabling diagnostics.

For a group, select several units by dragging a box and right-click open ground. Each unit retains its XY offset from the group's original center. The server resolves the destination on each unit's plane. Position offsets can put just one member inside an obstacle. An invalid replacement leaves that member's valid route intact.

## Author a strategy

Duplicate [SkyPass](../Content/Strategies/SkyPass.uasset) or [StormFront](../Content/Strategies/StormFront.uasset) under `/Game/Strategies`, assign a unique strategy ID, then edit **Navigation**. Use a faction with the chosen mobile type in its roster.

| Field | Meaning |
| --- | --- |
| Enabled | Opt into two fixed movement planes. Disabled strategies keep existing XYZ movement. |
| Air Type | Native vehicle key 1 or soldier key 5. All other mobile types use the ground plane. |
| Altitude Cm | Flight Z from 100 to 5,000 cm, within world bounds. |
| Spacing Cm | Same-owner traffic exclusion half-width from 25 to 150 cm. |
| Yield Ticks | Wait 1–20 simulation ticks before trying a detour. |
| Ground, Air | Up to 12 rectangles per plane. Use finite, strictly increasing Lower and Upper XY corners inside the world. |

Keep the padded obstacles clear of starting units, ground depots and resource nodes. Invalid strategies are rejected before deployment. Headquarters columns and completed construction footprints constrain both planes. The strategy reserves one graph obstacle slot for traffic recovery. Recook after editing the assets. The editor automation test `RTS.Foundation.Navigation` can generate missing examples with `-RTSCreateNavigationExamples`.

## Movement and traffic rules

With at least 16 active routes, lane-enabled games group mobile units into 256 cm XY cells. Each mover checks cells across its full segment with a margin of twice the spacing. Travel across more than nine cells on either axis uses a full scan. Exact checks retain the same owner, altitude, overlap and lowest-ID rules. Each unit changes cells before the next mover is processed. The temporary grid is rebuilt each tick and stays outside saves, replays and snapshots. Dense stacks within a single cell can still require many checks. See [large-scale simulation](Scale.md).

- Spawns, movement orders, queued moves and factory rallies use the configured plane. The console still requires a valid world-space XYZ target. Teleports require the exact plane height and an unobstructed point. Combat still measures 3D range.
- The server tests each travel segment against friendly mobile units belonging to the same player on the same plane. Auto-approach for combat, gathering and construction uses its existing arrival rules. An enemy hidden by fog cannot cause a traffic notification.
- Units wait for a moving obstruction to clear. If it persists, the planner tries to go around the blocker and rejoins the current destination. Later queued legs remain intact. Each destination permits eight attempts. On the ninth failed yield interval the route stops with `Blocked`. Move the obstruction or issue a new order.
- Group members can arrive at different times. Enable [formations](Formations.md) to assign slots. In those strategies units wait for moving traffic heading toward a common exit before attempting a detour. The two fixed planes do not support mid-route altitude changes.
- Snapshots expose the static lane rectangles and flight setting. Paths and traffic decisions stay on the server. Only the commander receives a detour notice.
