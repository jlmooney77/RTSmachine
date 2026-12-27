# Running missions

[Phase 4 roadmap](Phase4.md) · [Create a definition](MissionDefinitions.md) · [Testing](Testing.md)

Choose [schema 2 rosters](MissionRosters.md) for complete bases or schema 1 for single starters. The new headquarters examples use the Phase 3 command panel and victory rule. WatchPost and SignalRelay demonstrate tick events in the console. Follow the [objective walkthrough](MissionObjectives.md) for delivery, construction and production.

## Try a mission

From MSYS or Git Bash at the repository root, close the editor and build once after pulling the changes.

```bash
export UE_ROOT="C:/Users/JohnM/Epic Games/UE_5.9"
bash build.sh
bash play.sh mission FieldSurvey
```

Select the worker and right-click the grid to move it. Open the console with the tilde key and run `RTSMissionInfo`. Use `RTSPosition 1` to inspect the first starter.

| Mission | Players | Expected start on /Engine/Maps/Entry |
| --- | --- | --- |
| [IndustrialExpansion](MissionIntegration.md#industrial-expansion) | 1 human | `bash play.sh mission IndustrialExpansion`. Deliver Metal, build and train within 90 seconds. |
| [HoldTheLine](MissionIntegration.md#hold-the-line) | 1 human + passive attackers | `bash play.sh mission HoldTheLine`. Defend factory #3 for 30 seconds. |
| [OperationNorthernPass](MissionIntegration.md#operation-northern-pass) | 1 human | `bash play.sh mission OperationNorthernPass`. Follow the ordered checkpoints within 60 seconds. |
| [FoundryLesson](../Content/Missions/FoundryLesson.uasset) | 1 human | `bash play.sh mission FoundryLesson`. [Build a factory](MissionAuthoring.md) to receive a completion notice. |
| [FoundryRush](../Content/Missions/FoundryRush.uasset) | 1 human | `bash play.sh mission FoundryRush`. Finish the factory within 600 ticks to win. |
| [Waypoints](../Content/Missions/Waypoints.uasset) | 1 human | `bash play.sh mission Waypoints` then `RTSRun SupplyLine` to [follow the markers](MissionView.md). |
| [SplitOrders](../Content/Missions/SplitOrders.uasset) | 2 humans | `bash play.sh host-mission SplitOrders` then `bash play.sh join` to compare private and shared goals. |
| [FinalStand](../Content/Missions/FinalStand.uasset) | 1 human | `bash play.sh mission FinalStand` then `RTSRun FinalStand` to [beat the deadline](MissionOutcomes.md). |
| [LastScout](../Content/Missions/LastScout.uasset) | 2 humans | `bash play.sh host-mission LastScout` and `bash play.sh join`. Losing a scout ends the match. |
| [ReliefColumn](../Content/Missions/ReliefColumn.uasset) | 1 human | `bash play.sh mission ReliefColumn` starts a scout. Run `RTSRun ReliefColumn` to [call the escort](MissionActions.md). |
| [BlockedPass](../Content/Missions/BlockedPass.uasset) | 1 human | `bash play.sh mission BlockedPass` places a blocker at the second spawn point. [Clear and retry](MissionActions.md#recover-from-a-blocked-spawn). |
| [AlliedRelief](../Content/Missions/AlliedRelief.uasset) | 2 humans | `bash play.sh host-mission AlliedRelief` and `bash play.sh join`. West calls a wave for East. |
| [SignalGate](../Content/Missions/SignalGate.uasset) | 1 human | `bash play.sh mission SignalGate` starts a vehicle beside the gate. [Earn a delayed bonus](MissionTriggers.md) with `RTSRun SignalGate`. |
| [PulseChain](../Content/Missions/PulseChain.uasset) | 1 human | `bash play.sh mission PulseChain` starts a clock that stops after three pulses. |
| [GateRun](../Content/Missions/GateRun.uasset) | 1 human | `bash play.sh mission GateRun` starts a vehicle in StartPad. [Cross the beam](MissionRegions.md) with `RTSRun GateRun`. |
| [HighPass](../Content/Missions/HighPass.uasset) | 1 human | `bash play.sh mission HighPass` starts a vehicle 150 cm above Valley. |
| [SupplyLine](../Content/Missions/SupplyLine.uasset) | 1 human | `bash play.sh mission SupplyLine` starts a worker, ore and depot. Enter `RTSRun SupplyLine`. |
| [RushOrder](../Content/Missions/RushOrder.uasset) | 1 human | `bash play.sh mission RushOrder` adds a 300-tick deadline for the first 100 Metal. |
| [WatchPost](../Content/Missions/WatchPost.uasset) | 1 human | `bash play.sh mission WatchPost` starts one worker, a countdown and a repeating timer. |
| [SignalRelay](../Content/Missions/SignalRelay.uasset) | 2 humans | `bash play.sh host-mission SignalRelay` waits for `bash play.sh join`. Check per-player fields after both vehicles deploy. |
| [Frontier](../Content/Missions/Frontier.uasset) | 1 human, 1 passive | `bash play.sh mission Frontier` starts an asymmetric 19-entity match. |
| [TwinBases](../Content/Missions/TwinBases.uasset) | 2 humans | `bash play.sh host-mission TwinBases` waits for `bash play.sh join` before deploying both bases. |
| [FieldSurvey](../Content/Missions/FieldSurvey.uasset) | 1 | West receives a worker (key 3) at (0, 0, 0). |
| [BorderPatrol](../Content/Missions/BorderPatrol.uasset) | 2 | West and East receive one vehicle each (key 1) at (0, −600, 0) and (0, 600, 0) cm. |

For multiplayer, configure `UE_ROOT` in each terminal. In the first run `bash play.sh host-mission BorderPatrol`. In the second run `bash play.sh join`. The server chooses the mission. A remote client joins by host address as in [reference play](Reference.md). To test a packaged archive, set `RTS_ARCHIVE` to the directory containing `Windows/RTSmachine.exe` in each shell.

## Launch options

Use `-RTSMission=FieldSurvey` on the game or server, or specify `/Engine/Maps/Entry?listen?RTSMission=BorderPatrol` as the map URL. Supply the ID once. The level must already match the asset. The Bash shortcuts use Entry. For a different level, launch its map directly and include it in the cook.

Do not combine a mission with practice, reference, worker, depot, automatic match player or objective overrides. With no mission selection the existing startup modes remain available. Restart to change the mission. Invalid startup blocks gameplay. Check the log for `RTS mission rejected` and correct the ID, catalog or map.

## Development diagnostics

Remote players can query variables and timers. The remaining commands in this table are host diagnostics.

| Console command | Result |
| --- | --- |
| `RTSMissions` | List mission IDs and asset package paths, including in a normal sandbox. |
| `RTSMissionView` | Inspect your filtered goals, timers and variables. |
| `RTSMissionPanel` | Cycle pages and hide or reopen the panel. |
| `RTSOutcome` | Inspect the replicated result and selected rule ID. |
| `RTSGroups` | List [reinforcement groups](MissionActions.md), owners and surviving IDs on the host. |
| `RTSTriggers` or `RTSTrigger ID` | Inspect [trigger counts, errors and delays](MissionTriggers.md) on the host. |
| `RTSRegions` or `RTSRegion ID` | Inspect [occupants, entry and exit counts](MissionRegions.md) on the host. |
| `RTSObjectives` or `RTSObjective ID` | Report [objective progress and failure reasons](MissionObjectives.md) on the host. |
| `RTSVariables` or `RTSVariable ID` | Request [visible values and bindings](MissionVariables.md). |
| `RTSTimers` or `RTSTimer ID` | Request [clock states and fire counts](MissionTimers.md). |
| `RTSMissionRoster` | Inspect schema 2 seats, starting IDs and current balances on the host. |
| `RTSMissionInfo` | Inspect the active ID, schema, map, title and description. |
| `RTSMissionStatus` | Read elapsed simulation ticks and occupied slots. |
| `RTSMissionValidate` | Recheck the loaded definition against the current map and catalog. Restart to load edits. |

Use `RTSPause`, `RTSMissionStatus`, `RTSStep` and `RTSMissionStatus` in sequence. The second tick count should be exactly one greater. Use `RTSResume` to continue.

Schema 1 starts immediately and accepts observers. Schema 2 waits for all human seats and honors the observer policy. A disconnect leaves its slot assigned. Ordinary Phase 3 entity replication makes starters visible to clients. The host reports mission metadata and elapsed ticks. Each player can request the timer fields visible to their slot.
