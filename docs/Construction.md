# Phase 3.4 — Construction

[Controls](Controls.md) · [Economy](Economy.md) · [Movement](Movement.md) · [Testing](Testing.md)

## Build your first outpost

Start a fresh Development match on Entry with default rules. Wait for the starter vehicle and open the console with **~**. Run `RTSRun Construct` and close the console. A worker appears, the proposed footprint turns green and the worker approaches it. Watch the building rise and the work counter reach 60. The new outpost keeps its site ID. Use `RTSSites` to inspect it and `RTSResources` to see 400 Metal and 200 Energy available with nothing held.

Each [example script](Scripts.md) assumes a fresh default match with starter #1 and no startup flags. Scripts run on the host and resume the simulation.

| Command | Expected result |
| --- | --- |
| [RTSRun Construct](../Scripts/Construct.rts) | Preview and finish outpost #3 in about six seconds. |
| [RTSRun CancelBuild](../Scripts/CancelBuild.rts) | Reject overlap with #1. Cancel a partially built outpost, restore 500 Metal and 250 Energy, and reject a duplicate cancellation. |
| [RTSRun Factory](../Scripts/Factory.rts) | Reject the initial unaffordable preview, [deliver](Delivery.md) 125 Metal, then build factory #5. After about 15 seconds 25 Metal and 50 Energy remain. |

## Place with the mouse and keyboard

In a new match enter `RTSSpawnAt 3 -550 500 0` on the host. Wait a tick and select the worker by left-clicking it. In multiplayer, launch the authority with `-RTSWorkers` to give each player a builder.

1. Point to open ground. Press **V** for an outpost or **Shift+V** for a factory. This samples the cursor once on the camera focus plane. Move and press the key again to change the location.
2. A green square means the server accepted the preview. Red indicates a rejected location, insufficient funds or an ineligible builder. The console reports the [result code](Diagnostics.md). A preview reserves neither land nor funds.
3. Press **B** with the same worker selected to confirm a green preview. The server validates the request again on the next simulation tick. Press **C** to clear selection and the preview. Closing a preview has no cost.
4. Watch the worker travel to an accessible side. Work starts on the tick after arrival. If the simulation is paused, use `RTSStep` or `RTSResume`. **X** stops the selected worker and cancels its unfinished site.

For a repeatable coordinate example use these commands in another fresh session. Coordinates are in centimeters.

```text
RTSPause
RTSSpawnAt 3 -550 500 0
RTSStep
RTSSelect 2
RTSPreview 11 450 500 0
RTSBuild 11 450 500 0
RTSStep
RTSSites
RTSResources
RTSResume
```

`RTSBuild` can also be issued directly. Select exactly one owned builder. Use `RTSCancelBuild` on that worker for an explicit cancellation. The worker stays assigned until completion or cancellation. Move, gather and additional build orders return Busy during the job.

## Prices and placement

| Native structure | Type key | Metal | Energy | Footprint | Work | Work time at 20 Hz |
| --- | ---: | ---: | ---: | --- | ---: | ---: |
| Outpost | 11 | 100 | 50 | 260 × 260 cm | 60 | 1.5 s |
| Factory | 4 | 600 | 200 | 360 × 360 cm | 100 | 2.5 s |

The native worker contributes two work units per tick. Travel and waiting for clearance add time. The outpost is a stationary structure. Completed factories can [train soldiers](Production.md) once you have enough Metal and Energy.

- The footprint is an axis-aligned square. It must fit the world and respect the builder and structure altitude rules. Clearance expands the square for occupancy and navigation. Overlap checks apply across heights. A site must have a reachable work position and cannot overlap a barrier, another site, a stationary footprint or a unit center within clearance.
- The full price moves from available to held on acceptance. Do not issue `RTSBuy` first. Construction has its own hold per site. `RTSRefund` releases only ordinary trade reservations. Finishing spends the hold once. Cancelling unfinished work, losing the builder or removing the site refunds the full amount including partial progress. Removing a finished building gives no refund.
- Pending sites reserve placement space but leave routes open. At full work a site waits for occupants to leave the exclusion area. Completion adds an obstacle, preserving the site ID. Affected routes are replanned through their queued destinations. A route with an unreachable destination stops. Removing a building frees its footprint. Diagnostic spawns do not create construction obstacles.
- The server publishes builder ID, work done and work required to all clients. Builder zero on a site means complete. Only the owner receives balance updates. Preview outlines are local.

## Configure a type

On the entity Data Asset set Stationary, zero Lifetime Ticks, positive Build Work, positive Footprint Half Width in centimeters and a valid price. Deposit and Storage types are excluded. Zero in both construction fields disables building that type. A builder must be mobile with positive Build Rate. Use `RTSType` to inspect a definition. Custom keys work with coordinate commands. The shortcuts use native keys 11 and 4.

The navigation model supports 32 total authored barriers, pending sites and completed buildings. It does not sample terrain or simulate physical collisions. The host overlay shows completed footprints. Press `RTSNavigation` to toggle it.
