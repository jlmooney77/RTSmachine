# Phase 2.6 | Playable multiplayer prototype

Use [Network play](MultiplayerUI.md) to host, join, observe or retry from the game library.

**Phase 8 compatibility.** Update the host and clients together. Phase 8.0 uses network protocol 5 for the presentation game ID. Phase 7.15 uses protocol 4. For an independent host see [dedicated server deployment](../Deployment/Deployment.md). Start a [multiplayer lobby](Lobby.md) with `bash play.sh lobby` or launch a configured game directly. See [reconnection and late join](Reconnection.md) for returning players and observers. Use [reserved sessions](PlayerSessions.md) to assign seats before players connect. Without reservations, players join as guests. Check `RTSVersion` and [match identity](Runtime.md) on both sides when troubleshooting.

Choose **CrownCrossing → Host match** in the [standalone browser](StrategyAuthoring.md) for an Alchemists versus Infernal hill match.

For [game modes](GameModes.md#demonstrations-and-multiplayer), the host selects the victory rules. Clients receive the public objective and hill progress. Use matching builds for the updated snapshot fields.

In [AI strategies](AIFramework.md), the first human plays West and later connections observe. The computer occupies East. Try `bash play.sh host-strategy TwinSpear` for a [strategic match](StrategicAI.md) with a remote observer.

For fog-enabled strategies see [per-connection intelligence](Intelligence.md). The following sandbox instructions assume shared replication.

See [shared cinematic playback](MultiplayerCinematics.md) for the two-process setup, dedicated-server behavior and skip rules.

Use the [two-machine regression procedure](CrossPlatform.md#windowsmac-match) to verify packaged clients across desktop platforms.

[BorderRelay](MissionTransitions.md#two-player-walkthrough) uses two separate games to test listen-server campaign travel, returning seats and resource carryover.

[SplitOrders](MissionView.md#compare-three-views) demonstrates the owner-only mission snapshot and a public spectator joining after deployment.

For two commanders with full bases and a headquarters objective, use [host and join](Reference.md). The vehicle setup below applies to default sandbox sessions.

[Project home](../README.md) · [Controls](Controls.md) · [Snapshots](Snapshots.md) · [Testing](Testing.md)

## Shared deposits

Launch a native listen server with `-RTSWorkers` for a worker per player. After both have joined, run `RTSSpawnAt 7 600 450 0` on the host. Use `RTSHarvest` to find the deposit ID. Select the remote player's own worker in its window and right-click the deposit. Both windows should show 32 Energy carried and zero remaining. The host still owns the deposit. Without a depot neither balance changes. In a new match use `-RTSWorkers -RTSDepots` on the host and repeat. The remote worker now delivers automatically. Expect 282 Energy on the remote player and 250 on the host. Both windows should show an empty worker at its own [depot](Delivery.md). See [harvesting](Harvesting.md).

## Match outcome

1. Start [two PIE windows](Testing.md#two-player-authority-test) in a fresh default match. Do not add extra units. On the host use `RTSStats` to identify each starter.
2. On the host issue `RTSStartMatch 0`. Wait for a tick or use `RTSStep` if paused. Both windows should show Playing with two owners.
3. In the remote window run `RTSRemove id` with **that player's own** starter ID. Advance one tick if paused.
4. Run `RTSOutcome` in both windows. Check Victory on the host, Defeat on the remote and identical winner and tick. On the remote run `RTSNetCompare` once replication settles.
5. Try moving the surviving unit on the host. The order must be rejected. New connections can inspect the final board without adding a starter.

The [automated scenario](../Tests/Regression/full/outcome.sh) starts on the second owner, compares the result and snapshot, then tests rejection of a remote movement request. See [match rules](Outcome.md).

## Basic combat

On a fresh two-player listen server, run `RTSStats` on the host to identify the remote starter. Use `RTSSpawnAt 5 -1000 500 0` on the host and select the resulting soldier. Right-click the remote starter or use `RTSAttack id` with its entity ID. Both players should see pursuit, the target label and decreasing HP. Use X to stop, then resume attacking. Verify that the soldier survives, its target clears and the enemy mesh disappears on both screens.

In the automated scenario the remote player sends soldier #7 against host worker #1 after reaching the rally. The headless client uses `RTSAttack` and the rendered client uses a projected right-click. Both require replicated attack state, a damaged worker, target removal and a matching snapshot. The host verifies six shots. [Combat rules](Combat.md) describe allowed targets.

## Health and damage

In a fresh two-player listen session, find the client's starter ID in the host's `RTSStats` output. On the client select that entity and save group 1. Run `RTSHealth id` in both windows using its actual ID. Attempt `RTSDamage id 1` on the client and verify HP stays unchanged. On the host apply 35 damage, then heal 10. Allow a tick and replication after each change. Expect matching HP in both windows. Deal the remaining HP on the host. Recall group 1 on the client and verify an empty selection and a missing entity.

The automated fixture wounds the remote player's soldier on the way to its rally. It checks 105/150 HP and a matching snapshot. After worker removal the host kills the selected soldier. The client verifies removal of its mesh and saved group member. See [health rules](Health.md).

## Unit production

The automated two-player fixture gives the remote player factory #5 at (-900, -600, 0). After finishing outpost #6, that player releases a trade hold, sets a rally and trains a soldier. The client must see the queue in progress, soldier #7 arrive at (500, -600, 0), 100 Metal and 132 Energy with nothing held, and a matching snapshot. Both the headless and rendered checks require `Remote production converged`.

For a manual check, start a fresh two-player listen session. On the host use `RTSSpawnAt 4 -900 -600 0`. Find the factory ID with `RTSStats`. On the client clear selection and try selecting that ID. Selection must stay empty. On the host select the factory, set a rally and press P. Check the new soldier and factory labels on both screens. Only the host pays. See [production](Production.md).

## Construction

Start a native listen server with `-RTSWorkers`. Select the remote player's worker on that client and run `RTSPreview 11 500 600 0`. Only the requester sees the outline. Confirm with B or enter `RTSBuild 11 500 600 0`. Use `RTSSites` on both machines to compare the site and work. Only the owner pays 100 Metal and 50 Energy. The server validates the selected worker, coordinates and available resources again when processing the order. See [construction rules](Construction.md).

## Player balances

Each server PlayerState ID has its own [resource account](Economy.md). The server sends the opening balance, deliveries and trade updates through the owning controller. In a two-player test, run `RTSBuy 5` twice on one client, then `RTSResources` on both players. Only the buyer should have 300 Metal and 100 Energy held.

## Play a two-player match

1. Follow [the PIE setup](Testing.md#two-player-authority-test). Use **Play As Listen Server**, two players and separate game windows. Give each window focus before issuing commands. Close the console for mouse input.
2. Wait until both starters appear. On a default listen server, the host starts at the origin and the remote starter at (−480, 0, 0) cm. Custom rules retain the configured spawn point. Mint labels mark your own entities. Amber labels mark the other player's entities. The same vehicle should have different ownership colors in the two windows. If vehicles overlap, select your own and send it to open ground.
3. In the host window, click the mint vehicle and right-click open ground. Switch windows while it moves. On the client select the other vehicle and issue a different order. Both players should see both movements. Only the local selection has a gold ring.
4. Shift-right-click to append, X to stop, Ctrl+1 to save a group, 1 to recall it and F to focus. Moving a camera or changing selection never changes the other player's camera or selection.
5. For a repeatable console check, identify IDs with `RTSNetEntities`. Assuming the host owns 1 and the client owns 2, run the following in their respective game consoles.

**Host**

```text
RTSSelect 1 | RTSMove 600 0 0
```

**Client**

```text
RTSSelect 2 | RTSMove 0 300 0 | RTSQueueMove 0 450 100
```

Wait for arrival. Each window should list the host at (600, 0, 0) and the client at (0, 450, 100) cm on the default unobstructed map. Use `RTSNetCompare` from the client once the units stop.

## What each player controls

- The host can pause, resume, step, create test entities and run scripts. Pausing holds both players' accepted orders until a step or resume.
- Both players can select their own eligible entities and submit move, append, stop, gather, delivery, construction, production, rally, attack and removal requests. Clicking an opponent cannot take control of it. An invalid console selection leaves your previous selection intact.
- Movement requests include an increasing request number, action, selected IDs, target and altitude mode. The server obtains the sender from PlayerState, verifies ownership and selection eligibility, and computes group offsets. It rejects stale requests and malformed or oversized groups before queueing.
- A submission message confirms queue admission. The tick result confirms execution or identifies a rejected ID and [result code](Diagnostics.md). A gameplay restriction can reject one member while other members move. The server validates bounds, altitude, mobility and path availability at execution.
- Route points and barrier overlays remain host diagnostics. Remote players see movement through the replicated transforms. All players currently see every entity.

## Diagnose a client

| Command | What to check |
| --- | --- |
| `RTSNetStats` | Publication tick and entity count. Idle simulations may have an older publication tick. |
| `RTSNetEntities` | Latest authoritative records received at this window. |
| `RTSVisuals` | Local entity and mesh-instance counts. |
| `RTSNetOverlay` | Local publication tick, entity count, received batches and active interpolation count. The server publishes locally and receives no batches. |
| `RTSNetCompare` | Compare an order-independent fingerprint with the server at the same publication tick. Different ticks during travel are expected. Retry when idle. The server limits checks to one every half second per controller. |
| `RTSNetReset` | Clear the client's selection and groups and recreate meshes from the latest local snapshot. Server orders continue. This does not fetch missing data. |

The comparison checks replicated values. It uses the three transmitted quaternion components rounded to seven decimal places after sign adjustment. Unreal reconstructs W locally. It does not compare pixels or intermediate displayed positions. For a persistent mismatch, compare the individual records after traffic settles and retain both process logs.

## Movement and reconciliation

Initial poses appear immediately. A new movement sample starts a 100 ms blend from the currently displayed transform. The presentation uses linear XYZ interpolation and normalized quaternion interpolation along the shorter arc. It stops at the latest server pose without extrapolating. A teleport changes a persistent discontinuity marker, so it still snaps if a subsequent movement update was combined with it.

Each received batch reconciles the complete ID set. Missing entities disappear from the scene, selection and groups. Hit testing follows the displayed mesh. A movement order is resolved from the server position even while the displayed vehicle is still catching up.

This is a prototype for one local player per world. Fog depends on the scenario. Seat recovery requires reserved play. Prediction and large-match bandwidth guarantees remain outside this prototype.
