# Phase 2.4.1 | Command scripts

The [reference game scripts](ReferenceGames.md) are `CartRoute` for Courier, `GuardLine` for Intercept, `RollCart` for Rolling Mill and `RuleTrial` for Permit. Run the matching script in a fresh game.

`RTSConvert 41` queues one [ExchangeDesk conversion](Extensions.md) in ExtensionKit. While paused, follow it with `RTSStep` and `RTSResources`.

Run `RTSRun PlannerTrial` in a fresh [PlannerKit match](GeneralizedAI.md) to advance 160 ticks and inspect decisions with [PlannerTrial](../Scripts/PlannerTrial.rts).

Run [RuleTrial](../Scripts/RuleTrial.rts) in a fresh [RuleKit match](Rules.md). Use `RTSRules` to inspect conditions on the host.

In OrderKit, pause and step once, then run `RTSRun FieldOrders`. The [order guide](Orders.md) covers `RTSOrders`, `RTSOrder`, `RTSOrderAt` and `RTSOrderOn`.

Run [FortressDuel](../Scripts/FortressDuel.rts), [LastForce](../Scripts/LastForce.rts) or [RidgeCrown](../Scripts/RidgeCrown.rts) with `RTSRun` in the matching fresh [game mode](GameModes.md). Each demonstrates a terminal result.

Run [FirstStrike](../Scripts/FirstStrike.rts) or [TwinSpear](../Scripts/TwinSpear.rts) in the matching [strategic AI](StrategicAI.md) game to sample East's opening and attack.

Run `RTSRun SupplyLine` in a fresh [Waypoints mission](MissionView.md) to exercise the marker transitions.

Use [Opening](../Scripts/Opening.rts) and [Reference](../Scripts/Reference.rts) only in a fresh [practice match](Reference.md). They assume the mirrored 16-entity setup. Run [SupplyLine](../Scripts/SupplyLine.rts) in a fresh [SupplyLine or RushOrder mission](MissionObjectives.md). Run [GateRun](../Scripts/GateRun.rts) in a fresh [GateRun mission](MissionRegions.md). Use [SignalGate](../Scripts/SignalGate.rts) in a fresh [SignalGate mission](MissionTriggers.md). For [mission actions](MissionActions.md), use the script matching the mission ID on the host. The other examples use the ordinary sandbox.

[Controls](Controls.md) · [Movement](Movement.md) · [Testing](Testing.md)

## Run a script

In a Development standalone game or on the listen-server host, wait for the starter vehicle to appear. Open the game console with **~**. Enter `RTSScripts` to list files, then `RTSRun TickTrace`. Check **Output Log** filtered by `LogRTS`.

On a fresh default map, the trace prints positions at X = 50, 100, 150 and 200 cm and pauses. Enter `RTSResume` to continue playing. Start each example in a fresh match with entity 1 at the origin and no barriers.

| Console command | Expected result |
| --- | --- |
| [`RTSRun Victory`](../Scripts/Victory.rts) | Destroy an enemy outpost and check the [final state](Outcome.md). |
| [`RTSRun Draw`](../Scripts/Draw.rts) | Remove both last units together and confirm the clock stays frozen. |
| [`RTSRun Combat`](../Scripts/Combat.rts) | Watch a [soldier](Combat.md) close to range, fire six times and disengage. |
| [`RTSRun CeaseFire`](../Scripts/CeaseFire.rts) | Reject friendly fire and verify that stopping and restarting preserves cooldown. |
| [`RTSRun Health`](../Scripts/Health.rts) | Damage and heal a vehicle, then verify [lethal damage](Health.md). |
| [`RTSRun FactoryLoss`](../Scripts/FactoryLoss.rts) | Destroy a training factory and verify a single refund. |
| [`RTSRun Produce`](../Scripts/Produce.rts) | Queue two soldiers, refund one and send the other to a [rally point](Production.md). |
| [`RTSRun BlockedExit`](../Scripts/BlockedExit.rts) | Hold a finished order until the exit clears and verify the final balance. |
| [`RTSRun Construct`](../Scripts/Construct.rts) | Preview and construct an outpost. |
| [`RTSRun CancelBuild`](../Scripts/CancelBuild.rts) | Reject overlap, cancel after progress and verify the refund. |
| [`RTSRun IndustrialExpansion`](../Scripts/IndustrialExpansion.rts) | Deliver, build and train in IndustrialExpansion. |
| [`RTSRun HoldTheLine`](../Scripts/HoldTheLine.rts) | Assign guards to raiders immediately in HoldTheLine. |
| [`RTSRun OperationNorthernPass`](../Scripts/OperationNorthernPass.rts) | Queue the three checkpoints in OperationNorthernPass. |
| [`RTSRun FinalStand`](../Scripts/FinalStand.rts) | Capture the checkpoint and inspect the [mission result](MissionOutcomes.md). |
| [`RTSRun ReliefColumn`](../Scripts/ReliefColumn.rts) | Cross twice and verify one two-soldier escort. |
| [`RTSRun AlliedRelief`](../Scripts/AlliedRelief.rts) | Move the host scout to dispatch an escort for East. |
| [`RTSRun SignalGate`](../Scripts/SignalGate.rts) | Cross twice, advance to the delayed bonus, and leave the simulation paused at Score 12. |
| [`RTSRun GateRun`](../Scripts/GateRun.rts) | Cross a beam, change altitude and leave the vehicle paused in Overlook. |
| [`RTSRun SupplyLine`](../Scripts/SupplyLine.rts) | Deliver Metal, build a factory and train a soldier using the mission roster. |
| [`RTSRun Factory`](../Scripts/Factory.rts) | Gather and deliver enough resources to construct a factory. |
| [`RTSRun Delivery`](../Scripts/Delivery.rts) | Deliver 125 Metal in three trips and report the new balance. |
| [`RTSRun Unload`](../Scripts/Unload.rts) | Spawn storage after gathering and deliver 32 Energy once. |
| [`RTSRun Harvest`](../Scripts/Harvest.rts) | Gather 50 Metal, report 75 remaining and leave the simulation running. |
| [`RTSRun TickTrace`](../Scripts/TickTrace.rts) | Sample every two simulation ticks, four times. |
| [`RTSRun PreciseMove`](../Scripts/PreciseMove.rts) | Step through move, queue and stop. End paused at X = 50 with an idle route. |
| [`RTSRun Square`](../Scripts/Square.rts) | Travel a 10 m square and log position after 160 ticks. Leave simulation running. |

For a one-off batch, use `RTSPause | RTSStep | RTSStats` in the game console. For a startup test, add `-game -ExecCmds="RTSPause,RTSStep,RTSRun TickTrace"` to the editor launch arguments. The initial step creates the starter if its spawn is still pending.

The [SnapshotTest](../Scripts/SnapshotTest.rts) fixture is reserved for the [two-process network test](Testing.md#network-snapshot-test). It changes and removes the host starter. Run it only in a fresh test session.

## Write a script

Save a UTF-8 text file as `Scripts/MyTrace.rts` under the project root. Use 1–64 letters (ASCII), digits, underscores or hyphens for the base name. Run it with `RTSRun MyTrace`. Edits take effect on the next run without rebuilding.

```text
# Read the position twice, one second apart at 20 Hz
RTSResume
RTSRepeat 2
    RTSWait 20
    RTSPosition 1
RTSEnd
RTSEcho Samples complete
```

Use one command per line with the exact capitalization in [Controls](Controls.md). Blank lines and whole lines starting with `#` after indentation are ignored. Enter plain numeric arguments without punctuation between them. For technology orders use one identifier, for example `RTSResearch Metallurgy`. The [ArmsRace script](../Scripts/ArmsRace.rts) also demonstrates `RTSTechTree` and `RTSCancelResearch`. Script management, RTSNetCompare, RTSNetOverlay, RTSNetReset, arbitrary engine commands, pipes and nested scripts are unavailable inside files.

| Script directive | Behavior |
| --- | --- |
| `RTSWait N` | Continue after N subsequent simulation ticks, from 1 to 1,000,000. |
| `RTSRepeat N` | Execute the following block 1 to 100 times. Blocks cannot nest. |
| `RTSEnd` | Close a nonempty repeat block. |
| `RTSEcho text` | Print the rest of the line as a message to the host and LogRTS. |

[GuardPost](../Scripts/GuardPost.rts) demonstrates engagement and withdrawal. [RiverPatrol](../Scripts/RiverPatrol.rts) samples patrol orders with `RTSAIStatus`. Start each in its [matching AI strategy](AIFramework.md).

[LinePass](../Scripts/LinePass.rts) and [WedgePass](../Scripts/WedgePass.rts) use `RTSAddSelection` and `RTSFormation Default` in the [matching practice strategy](Formations.md). They assemble three workers, cross the pass and print final positions.

[SkyPass](../Scripts/SkyPass.rts) and [StormFront](../Scripts/StormFront.rts) print initial routes and final XYZ positions. Start the [corresponding navigation strategy](Navigation.md) in a fresh practice game.

[RidgeControl](../Scripts/RidgeControl.rts) and [TwinWells](../Scripts/TwinWells.rts) use `RTSTerritory` to inspect captures, income and contests. Launch the [matching practice strategy](Territory.md) before running each script.

[SilentWatch](../Scripts/SilentWatch.rts) uses `RTSIntelligence` and `RTSNetEntities` to check live rows, remembered contacts and allied vision. Run in fresh [SilentWatch or FieldReports practice](Intelligence.md).

[ScoutWatch](../Scripts/ScoutWatch.rts) uses `RTSVisibility 12` to inspect a contact before scouting, after withdrawal and during an alliance. Run it in fresh [ScoutWatch practice](Visibility.md).

[TreatyTrials](../Scripts/TreatyTrials.rts) uses `RTSDiplomacy` and `RTSTreaty 0` through `RTSTreaty 3`. Run in fresh [TreatyTrials practice](Diplomacy.md). In multiplayer the other player must make their own offer.

[StatusTrials](../Scripts/StatusTrials.rts) uses `RTSStatus 12` to inspect effects on an entity. Use `RTSWait` or a paused step to advance the simulation after casting. Reapplying the same effect resets its expiration and preserves the next pulse.

[AbilityTrials](../Scripts/AbilityTrials.rts) uses `RTSSelect 4`, `RTSAbilities`, `RTSCast ArcShot 12` and `RTSCancelCast`. Supply one ability ID and a positive target entity ID. Wait the cast duration before inspecting the result.

[FieldTrials](../Scripts/FieldTrials.rts) demonstrates `RTSAttributes 5`, `RTSDisableUpgrade SteelKit` and `RTSEnableUpgrade SteelKit`. Use a unit type key for attributes and an entity ID for `RTSHealth`. Wait a tick or step after changing activation.

## Timing and recovery

- Commands run in order until a wait or the end of the file. Simulation orders still apply on the next tick. Insert a wait or a paused step before reading their results.
- A match ending during a wait stops the script. Use `RTSOutcome` to inspect the final state.
- A paused wait stays pending until you issue `RTSStep` or `RTSResume` from the console. A later resume inside the file cannot release an earlier wait.
- Only one script can run in a match. `RTSCancelScript` discards the remaining instructions. Earlier actions, submitted orders, routes and the pause state persist. Use `RTSStop` on selected units to stop movement.
- The loader validates syntax before executing any line. Limits are 64 KiB per file, 512 bytes per line and 256 commands after expansion. Correct the reported line and rerun. Gameplay failures such as blocked destinations still use the ordinary [diagnostics](Diagnostics.md) and execution continues.
- Script completion means all instructions were dispatched. A route can continue afterward. These examples use default speeds and tick rates. Files are read from the project directory in development. Remote clients and Shipping builds cannot run scripts.
