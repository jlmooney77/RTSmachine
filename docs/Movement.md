# Phase 2.4 | Movement and navigation

[Project home](../README.md) · [Controls](Controls.md) · [Selection](Selection.md) · [Testing](Testing.md)

[Formation strategies](Formations.md) assign individual destinations for group moves. Use `RTSFormation Free` to keep the original offsets.

For an opt-in strategy with [ground and air navigation](Navigation.md), movement and rally targets project onto the unit's assigned plane. Same-owner traffic can delay or redirect a route. The free XYZ controls below describe the default rules.

## First order

Start a standalone session with the default game mode. Click the starter vehicle, then right-click an open point on the grid. The vehicle turns to face travel and advances over successive simulation ticks. Shift-right-click another point to add a destination. Press **X** to stop all selected entities and discard their routes on the next tick.

On the host, a cyan line shows the remaining path for each selected entity. Small cyan squares mark automatic detours. Gold squares mark destinations. Red crossed rectangles show exclusion columns. Use `RTSNavigation` to toggle this overlay independently of the grid and selection rings.

## Reproduce a precise move

Start a fresh session with no barriers. Wait for the starter to appear. Run [`RTSRun PreciseMove`](Scripts.md) or enter each command on its own line.

```text
RTSPause
RTSSelect 1
RTSMove 100 0 0
RTSStep
RTSPosition 1
RTSQueueMove 100 100 0
RTSStep
RTSRoutes
RTSStop
RTSStep
RTSPosition 1
RTSRoutes
```

At the default 500 cm/s and 20 Hz, each step allows 25 cm of travel. The first position is (25, 0, 0). The second step reaches (50, 0, 0) with two goals remaining. The stop executes before travel on the third step, leaving the unit at (50, 0, 0) with no route. Enter `RTSMove 50 0 50` and step twice to climb 50 cm. Use `RTSResume` for continuous motion.

## How destinations work

- **Right-click an enemy** to [attack](Combat.md). A move or appended move replaces pursuit. Stopping also ends the attack.
- **Right-click on a deposit** issues a [gather order](Harvesting.md). Right-click an owned depot for a [single delivery](Delivery.md). A new move or appended move cancels gathering or delivery while retaining cargo.
- **Right-click on open ground** intersects the cursor ray with the horizontal plane at the camera's focus Z. Its XY coordinates set the group target. Each unit keeps its own altitude. When appending, the previous route endpoint supplies that altitude.
- **Console** orders take absolute X, Y and Z in centimeters. All selected units receive the specified Z. Fixed-altitude types must receive their configured elevation. Out-of-band targets are rejected.
- **Groups** preserve each member's current XY offset from the selected centroid at submission. Spacing is a destination offset only. Units plan independently, can cross and may arrive at different times. Coincident starts can yield coincident destinations.
- **Timing** follows the simulation. While paused, orders wait in the command queue. Step once to validate and see the new path. Changing the selection afterward does not cancel submitted orders. The host's Queued count measures pending commands, not remaining waypoints.
- **Replacement** takes effect only after validation and successful planning. An invalid replacement leaves existing travel intact. A successful teleport cancels travel. A rotation during travel is superseded by the next movement heading. Removal and expiry discard the route.

## Configure navigation

Use the [game definition setup](Architecture.md). Set **Speed Cm Per Second** on each entity definition. The default is 500. Use **Stationary** to prohibit movement. On the game definition add **Blocked Areas** using Lower and Upper XY corners. Restart the match after editing the assets.

For a small test, set Lower to (-250, 300) and Upper to (250, 650). Select the starter at the origin and issue `RTSMove 0 1050 0`. The route bends around the red rectangle. Try `RTSMove 0 500 0` to see a Blocked result. Native rules have no obstacles by default. A development game launched with `-RTSNavigationDemo` uses this example when no custom Rules asset is assigned.

## Limits and diagnostics

The planner routes entity origins around closed XY rectangles spanning all heights. Navigation Clearance expands each side by 160 cm by default. The red overlay shows the original rectangle. Adjust clearance to suit the largest vehicle. It uses precomputed corner visibility and a shortest path search over that graph. Each corner is offset by 1 cm. Narrow passages may have no usable corner. Z changes linearly with horizontal distance on detours. Vertical travel is supported in clear space.

[Construction](Construction.md) adds an obstacle when the work is finished and the area is clear. The server replans affected routes through their remaining destinations. If a goal is covered or the replacement exceeds the waypoint limit, the unit stops. Removing a building frees the area. Diagnostic spawns and teleports reject positions inside completed buildings including clearance, but still allow positions inside authored terrain barriers.

There is no terrain sampling, unit collision avoidance, acceleration or network replication of routes.

The game accepts up to 32 total authored barriers, building footprints and pending sites and 256 remaining route points per entity including detours. A group must fit the 1,024-command admission queue. Each admitted member is validated separately, so a stationary or blocked member can fail while others move. Check `LogRTS` for each ID and use `RTSRoutes` for the selected routes. The [event table](Diagnostics.md) lists outcomes.

[Both players](Multiplayer.md) can move, queue and stop their own units. Route geometry and the barrier overlay are host diagnostics.
