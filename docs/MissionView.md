# Phase 4.8 — Mission UI and networking

Use the [Goal marker button](MissionAuthoring.md#place-from-the-level) to place a marker from a level actor.

## Follow a marker

Start `bash play.sh mission Waypoints`. The upper-right panel lists objectives in author order followed by visible timers. Gold indicates an active objective, green a completed one, and red a failed or blocked one. Optional goals and remaining simulation ticks appear on the second line. The gold chevron labeled Stockpile points to the ore deposit.

Run `RTSRun SupplyLine` on a fresh launch. The existing [script](../Scripts/SupplyLine.rts) gathers Metal, builds a factory and produces a soldier. At 100 Metal the Stockpile marker disappears. Workshop unlocks and points to the build site. Its marker clears when construction completes.

- Press **O** with the game focused or enter `RTSMissionPanel` to page through five rows at a time. After the last page, the next press hides the panel and its markers. Press again to reopen.
- Enter `RTSMissionView` to print the local snapshot, including variables and marker flags. It works on clients and the host. Allow a refresh after changing state.
- Use `RTSPause`, `RTSStep` and `RTSResume` on the host. Remaining times advance with simulation ticks. The panel shows WAITING during roster assembly, PAUSED during a simulation pause, LIVE during play and FINISHED after an outcome. An empty panel disappears after deployment.

[Checkpoint markers](MissionRegions.md#guide-a-player-through-a-route) use the center of a region while its visible integer variable matches the configured value. They clear at match end.

Markers show authored positions on the current page. They are hints, not placement restrictions. Pan the camera if the point is off screen or covered by the HUD. Locked and terminal objectives have no marker.

## Compare three views

1. Start `bash play.sh host-mission SplitOrders`. West waits for East.
2. Run `bash play.sh join` in a second shell. Once both are in play, run `RTSMissionView` on each.
3. Join again in a third shell after deployment. Both seats are occupied, so this player observes. The automated scenario also exercises the explicit `?SpectatorOnly=1` option.
4. Compare each snapshot against the table. The one-time OpeningGrant adds five to the initial ten Supplies. It must still be 15 after the observer connects.

| Recipient | Visible examples | Excluded examples |
| --- | --- | --- |
| West | Shared, WestPlan, WestClock, WestScore | EastPlan, EastClock, EastScore |
| East | Shared, EastPlan, EastClock, EastScore | WestPlan, WestClock, WestScore |
| Observer | Shared, Countdown, Pulse, Supplies | Both private plans, scores and clocks |
| All three | Supplies=15 | Audit, InternalClock, Reserve |

The listen host's **player view** uses West's permissions. Host administration commands such as `RTSObjectives` and `RTSVariables` still inspect authoritative state. A player's panel is separate from the shared entity snapshot and the server log.

## Author a view

Duplicate [Waypoints](../Content/Missions/Waypoints.uasset) or [SplitOrders](../Content/Missions/SplitOrders.uasset) using the [definition guide](MissionDefinitions.md). Give the copy its own ID. In each schema 2 objective, choose Visibility.

| Visibility | Recipient |
| --- | --- |
| Everyone | All players and observers. Default for existing objectives. |
| SlotOwner | The human occupying the objective's Slot Id. |
| ServerOnly | Authority diagnostics only. |

Enable Show Marker and set Marker Position in world centimeters inside map bounds. The panel uses the first 80 characters of each title. Keep titles short and avoid overlapping authored points. [Variables](MissionVariables.md) and [timers](MissionTimers.md) retain their own visibility settings. Review public labels, references and outcome IDs for indirect disclosures. Cooked mission assets contain authored definitions, so keep secrets out of distributed content.

## Network behavior

The server samples schema 2 state every 0.25 seconds of game-world time, including while the simulation is paused or finished. It filters before replication, compares the projected rows and updates an owner-only controller property when they change. Intermediate values can be skipped. Clients display current state and never execute triggers from snapshots. An observer joining late receives current public progress and timer values without replaying grants or notifications. This does not restore a disconnected player's slot.

See [regression coverage](Regression.md) and [manual checks](Testing.md).
