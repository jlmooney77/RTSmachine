# Console and HUD

`RTSMissionView` prints the [local player snapshot](MissionView.md). Use `-RTSMissionViewSmoke` in automated Development launches to log each changed view.

Search server logs for `Mission outcome rule=`. Compare tick and rule with `RTSOutcome` on each player in the [two-player check](MissionOutcomes.md#check-both-players).

Use `RTSGroups` and `RTSTrigger Dispatch` in the [action examples](MissionActions.md). Check the server log for `spawn-blocked` and the recipient log for `Mission notice`.

Run `RTSTriggers` or `RTSTrigger ID` on the host. Search server logs for `Mission trigger` to diagnose [scheduled, skipped or rejected actions](MissionTriggers.md).

Run `RTSRegions` or `RTSRegion ID` on the host. Search server logs for `Mission crossing` to trace [entries and exits](MissionRegions.md), including crossings that leave a region empty within the same tick.

The host can inspect [mission objectives](MissionObjectives.md) with `RTSObjectives` or `RTSObjective ID`. Search server logs for `Mission objective` to follow progress, deadlines and blocked dependencies.

Run `RTSVariable Supplies` or `RTSTimer Countdown` in WatchPost. The [variable guide](MissionVariables.md) explains filtered reports and the [timer guide](MissionTimers.md) covers server expiration logs. Refresh with another query.

In a [schema 2 game](MissionRosters.md), `RTSMissionRoster` lists seats and owner IDs, then name-to-ID bindings after deployment. At tick zero check for a missing human connection.

[Mission diagnostics](Missions.md#development-diagnostics) list saved assets, show definition metadata and report elapsed simulation ticks and slots. If startup is blocked, search the server log for `RTS mission rejected`.

[Reference games](Reference.md) replace the diagnostic canvas with the command panel. `RTSLabels` toggles ordinary labels. Active progress and selected units remain visible. Use `RTSOutcome`, `RTSResources` and `RTSNetCompare` for detailed checks.

[Project home](../README.md) · [Testing](Testing.md)

Start Play in Editor (PIE) and focus the game window. Use the in-game console for player commands. The host is the local player in standalone mode or on a listen server. The diagnostics controls require a non-shipping build.

| Command | Access | Effect |
| --- | --- | --- |
| `RTSVersion` | Local | Show the simulation, protocol and content versions. |
| `RTSCompatibility 1 5 1` | Local | Compare a candidate version tuple. |
| `RTSLobby Status` | Lobby | Inspect seats, settings and the current revision. See [lobby controls](Lobby.md#controls) for settings, readiness and launch commands. |
| `RTSSessionInfo` | Local | Show guest or verified status, owner, seat and [session ID](PlayerSessions.md). A [recovered seat](Reconnection.md) shows `rejoined=1`. |
| `RTSMatchInfo` | Local | Show the match GUID and player key. The authority also shows its seat. |
| `RTSSimulationInfo` | Development host | Show phase, tick, rate, next entity key, admitted and processed sequences and pending gameplay slots. |
| `RTSSave slot` / `RTSLoad slot` | Standalone Development | [Save or replace a live match](SaveLoad.md) in a matching scenario. |
| `RTSSaves` / `RTSLoadBackup slot` | Standalone Development | List primary slots or recover the previous generation. |
| `RTSQuickSave` / `RTSQuickLoad` | Standalone Development | Write or restore Quick. Use `RTSLoad Auto` for the timed save. |
| `RTSReplay` / `RTSReplayOpen slot` | Standalone Development | Watch the latest stopped history or a saved [replay](ReplayViewer.md). |
| `RTSReplayStatus` / `RTSReplayPlay` / `RTSReplayPause` / `RTSReplayClose` | Viewer | Inspect playback, play, pause or return to the match. |
| `RTSReplaySeek tick` / `RTSReplayStep direction` / `RTSReplaySpeed rate` | Viewer | Seek to an absolute tick, step by -1 or 1, or set 0.25–4× speed. |
| `RTSHistoryStart` / `RTSHistoryStop` | Development host | Start or stop a [command recording](CommandHistory.md). |
| `RTSHistory` / `RTSHistoryVerify` | Development host | Inspect recent inputs or check the completed ticks for divergence. |
| `RTSHistorySave slot` / `RTSHistoryVerifyFile slot` | Development host | Export a private history or verify a trusted local file in a matching scenario. |
| `RTSSnapshotCheck` | Development host | [Round-trip the authority state](Serialization.md) in memory and report schema, tick and byte count. |
| `RTSStateHash` | Development host | Compare [simulation fingerprints](Runtime.md#interpreting-a-state-hash) at a common tick. |
| `RTSGather <id>` | Player | Send selected workers to a [deposit](Harvesting.md). |
| `RTSPreview key X Y Z` | Player | Check [placement](Construction.md) and draw a local outline. |
| `RTSBuild key X Y Z` | Player | Commit a site after authoritative validation. |
| `RTSCancelBuild` | Player | Cancel work on the selected builder. |
| `RTSStartMatch key` | Development host | Request a match on the next tick. Use 0 for elimination or a stationary objective type key. |
| `RTSOutcome` | Local | Read the current rule and status or the final winner and tick. |
| `RTSAttack id` | Host or client | Send the selected attackers after an enemy. |
| `RTSCombat` | Local | Inspect target IDs and next firing ticks. |
| `RTSSpawnEnemy key X Y Z` | Development host | Spawn a passive practice opponent. |
| `RTSHealth id` | Local | Inspect current and maximum HP. |
| `RTSDamage id amount` | Development host | Apply positive damage on the next tick. |
| `RTSHeal id amount` | Development host | Restore HP up to the maximum. |
| `RTSProduce` | Host or client | Queue the selected factory's product. |
| `RTSProduction` | Local | Inspect order IDs, work, exit status and rally point. |
| `RTSCancelProduction order` | Host or client | Cancel one order and refund its price. |
| `RTSRally X Y Z` | Host or client | Set the destination for future deployments. |
| `RTSClearRally` | Host or client | Leave units at the exit. |
| `RTSSites` | Local | Show progress and completed buildings. |
| `RTSDeliver <id>` | Player | Unload once at an owned [depot](Delivery.md). |
| `RTSHarvest` | Local player | Show stock, cargo, source and destination IDs, and depot ownership. |
| `RTSResources` | Local player | Show the latest confirmed [resource balances](Economy.md). |
| `RTSCost <key>` | Player | Request a quote and your reservation count. |
| `RTSBuy <key>` | Player | Reserve one type price on the next tick. |
| `RTSRefund <key>` | Player | Return one held price on the next tick. |
| `RTSType <key>` | Local player | Inspect [capabilities and attributes](Capabilities.md) by type key. |
| `RTSScripts` | Host | List available command scripts. |
| `RTSRun <name>` | Host | Run a [script](Scripts.md) by base name. |
| `RTSCancelScript` | Host | Cancel remaining script instructions. |
| `RTSMove X Y Z` | Host or client | Replace routes using the group target in centimeters. |
| `RTSQueueMove X Y Z` | Host or client | Append a group destination in centimeters. |
| `RTSStop` | Host or client | Cancel selected routes on the next tick. |
| `RTSRoutes` | Host | Log selected routes and barrier count. |
| `RTSNavigation` | Host | Toggle paths, goals and blocked areas. |
| `RTSSelect <id>` | Host or client | Replace selection with one eligible owned ID. |
| `RTSSelection` | Host or client | Print selected IDs in LogRTS. |
| `RTSClearSelection` | Host or client | Clear the current set. |
| `RTSSaveGroup <slot>` | Host or client | Save the current set in slot 0–9. |
| `RTSRecallGroup <slot>` | Host or client | Replace selection with a saved group. |
| `RTSFocusSelection` | Host or client | Move camera focus to the selection centroid. |
| `RTSLabels` | Host or client | Toggle projected ID, owner and type labels. |
| `RTSAnimation <id>` | Local player | Inspect the visible instance’s [animation](Animation.md), state age and offset. |
| `RTSAnimations 0` / `RTSAnimations 1` | Local player | Disable or enable motion in the current live or replay view. |
| `RTSAudio` | Local or replay | Show [mix settings](Audio.md#mix-controls) and routed, started and active sounds. |
| `RTSVolume Combat 35` | Local or replay | Set Master, Combat, Support or Construction to 0–100. |
| `RTSMute Combat 1` | Local or replay | Mute a channel. Use 0 to unmute it at its saved level. |
| `RTSEffectStats` | Local or replay | Count active [visual effects](Effects.md) by cue. |
| `RTSEffects 0` / `RTSEffects 1` | Local or replay | Clear and disable bursts or enable future bursts on this view. |
| `RTSVisuals` | Host or client | Print entity and mesh instance counts under LogRTS. |
| `RTSGames` | Local | List installed games, targets, access policies and any map IDs. |
| `RTSPlayGame <game> <entry>` | Standalone sandbox | Open a game entry such as `RTSPlayGame AtlasLab LongDeck`. |
| `RTSTerrain X Y` | Local | Report [terrain](Terrain.md) ID, interpolated height and walk and build grade checks at XY in cm. |
| `RTSMap` | Local | Print the [level package, camera home and XYZ bounds](Worlds.md). |
| `RTSCamera` | Local | Print the view under LogRTSCamera. |
| `RTSFocus X Y Z` | Local | Move focus within the world box. |
| `RTSResetCamera` | Local | Restore initial pose. |
| `RTSEdgeScroll` | Local | Toggle 16-pixel edge panning. |
| `RTSGrid` | Local | Toggle the development grid and camera readout. |
| `RTSSpawnAt <key> X Y Z` | Host | Queue a spawn in centimeters. |
| `RTSPosition <id>` | Host | Print XYZ and orientation. |
| `RTSTeleport <id> X Y Z` | Host | Queue an absolute position for an owned entity. |
| `RTSRotate <id> Pitch Yaw Roll` | Host | Queue absolute angles in degrees. |
| `RTSNearby X Y Z Radius` | Host | List entities inside a sphere including its boundary. |
| `RTSNearby2D X Y Radius` | Host | List entities within horizontal distance regardless of Z. |
| `RTSBounds` | Host | Show world limits. |
| `RTSHelp` | Local player | Show a short command reminder. |
| `RTSHUD` | Host | Toggle the panel. Simulation continues while hidden. |
| `RTSNetCompare` | Host or client | Compare snapshot tick and fingerprint with the server. |
| `RTSNetOverlay` | Local | Toggle publication and smoothing counters. |
| `RTSNetReset` | Client | Rebuild the local view from received records and clear groups. |
| `RTSNetStats` | Host or client | Show local [snapshot](Snapshots.md) readiness, publication tick and entity count. |
| `RTSNetEntities` | Host or client | List received IDs, owners, types, transforms and change ticks in LogRTS. |
| `RTSStats` | Host | Show a summary and write the type catalog and every active entity to LogRTS. |
| `RTSSpawn <key>` | Host | Queue a new entity owned by the host. Use a configured type key. |
| `RTSRemove <id>` | Owning player | Ask the server to remove an entity. Ownership is checked when the command executes. |
| `RTSPause` | Host | Freeze the simulation clock. The game console remains usable. |
| `RTSStep` | Host | Run exactly one tick while paused, then remain paused. |
| `RTSResume` | Host | Continue ticking without accumulating the time spent paused. |

[Camera controls](Camera.md) are independent of the host panel. Close the console to resume navigation.

**Type keys and IDs differ.** With default rules, `RTSSpawn 1` creates a persistent entity. If its new ID is 5, use `RTSRemove 5` to remove it. Type 2 expires after 40 ticks. Custom rules can redefine both keys.

## Read the panel

- **Tick, seconds and Hz** show completed steps, simulated elapsed time and configured frequency. Hz is the target rate, not a performance measurement.
- **Active and Queued** count live entities and pending commands. A paused spawn changes Queued first.
- **Entity rows** show the first eight IDs in ascending order. A row such as `#5 P256 K1 17` means entity 5, owner 256, type 1 and age 17 ticks. Mint squares mark local ownership and amber squares mark other owners. The squares occupy fixed screen slots.
- **Recent events** show six records, newest first. A rejected request identifies the requester. Expiry identifies the owner. The development log prints a readable line and a numeric line for the same event.

| Result | Meaning |
| --- | --- |
| 0 Created | The model assigned a new ID. |
| 1 Removed | The owner's request succeeded. |
| 2 Expired | The configured lifetime elapsed. |
| 3 Invalid | The model rejected a malformed command. |
| 4 Missing | The ID was absent when the command ran. |
| 5 Forbidden | The requester did not own the entity. |
| 6 Teleported | Position updated. |
| 7 Rotated | Orientation updated. |
| 8 OutsideBounds | Position exceeded the world box. |
| 9 Restricted | A stationary flag or altitude constraint prevented the operation. |
| 10 Moving | A new route started. |
| 11 Queued | A destination was appended. |
| 12 Stopped | The route was cleared. |
| 13 Arrived | The entity reached its final destination. |
| 14 Blocked | Navigation could not find a clear route. |
| 15 RouteFull | The route would exceed 256 points. |
| 16 Moved | A travel tick updated the transform. |
| 17 Gathering | The worker received a gathering route. |
| 18 StockChanged | Cargo, stock or harvest activity changed. |
| 19 CargoFull | The worker reached its carry limit. |
| 20 Depleted | The deposit is empty. |
| 21 SourceLost | The deposit disappeared during the order. |
| 22 WrongResource | A partial load cannot mix resources. |
| 23 Delivering | The worker is heading to storage. |
| 24 Delivered | Some or all of the cargo entered the account. |
| 25 StorageFull | The worker retains any undelivered cargo. |
| 26 StorageLost | The depot disappeared during the trip. |
| 27 EmptyCargo | The selected worker has nothing to deliver. |
| 28 Returning | The worker is going back to its resource deposit. |
| 29 Started | Site accepted or valid preview. |
| 30 Progress | Worker contributed work. |
| 31 Completed | Building finished and funds spent. |
| 32 Cancelled | Unfinished site removed and funds restored. |
| 33 Occupied | Placement overlaps an obstacle or entity. |
| 34 Unaffordable | Insufficient available resources. |
| 35 Busy | Worker already has a job. |
| 36 NoSite | No active site for this worker. |
| 37 Training | Production order accepted and price reserved. |
| 38 TrainingProgress | Front order advanced one tick. |
| 39 ProductionCancelled | Order removed and refunded. |
| 40 Produced | A unit deployed and consumed its reservation. |
| 41 ExitBlocked | Waiting for exit clearance or a reachable rally. |
| 42 QueueFull | Five active and waiting orders combined. |
| 43 UnknownOrder | This factory has no such pending order. |
| 44 RallySet | Rally updated. |
| 45 RallyCleared | Rally removed. |
| 46 Damaged | A nonlethal hit reduced HP. |
| 47 Healed | HP increased. |
| 48 FullHealth | Target already at maximum HP. |
| 49 Killed | Lethal damage. Removed or Cancelled follows. |
| 50 Attacking | Attack accepted, possibly starting pursuit. |
| 51 Fired | Weapon fired and cooldown advanced. |
| 52 AttackEnded | Target lost or attack replaced or stopped. |
| 53 InvalidTarget | Friendly entity or resource deposit. |
| 54 MatchStarted | The server locked the roster. |
| 55 MatchNotReady | Fewer than two owners qualify or some owner lacks an objective. |
| 56 Defeated | An owner lost all qualifying objectives. |
| 57 Victory | One owner remains. |
| 58 Draw | No owner remains. |

TrainingProgress, Progress, StockChanged and Moved update presentation without writing a log entry every tick. See [Movement](Movement.md) for a stepped example.

See the [3D examples](Spatial.md). A rejected spatial spawn reports ID 0 because no entity was allocated.

An unknown spawn key is rejected before enqueueing. A nonpositive removal ID is ignored. Neither case produces a model event. If an entity expires on the tick when removal runs, expect Expired followed by Missing.
