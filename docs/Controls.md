# Controls and console quick reference

**[Network play](MultiplayerUI.md).** In the library press M, then H to host, J to join or O to observe. R retries after a lost connection. Press F10 to resume or leave without pausing online play.

**[Settings and accessibility](Settings.md).** Press F7 during play. Use the arrows to navigate, Enter to select and Apply & save to persist the draft. F7 closes without applying.

**[Tactical map](TacticalMap.md).** Left-click the grid to look, right-click to move or set a rally point. Shift queues moves. Left-click confirms an armed Move or Set rally and right-click cancels it.

**[Command HUD](HUD.md).** Click Next to select an owned unit. Cycle eligible targets with Next target and choose an action. Move and Build require a ground click. Right-click cancels the active tool. Press O to page through objectives.

**[Game library](FrontEnd.md).** Start `bash play.sh menu`. Use Up and Down to pick a game, Left and Right for a scenario and Enter to play. Click Library or press F10 to return. Esc cancels a prompt.

**[Strategy browser](StrategyAuthoring.md).** Click Strategies, press F6 or use Xbox View in the standalone sandbox. `RTSStrategies` toggles the menu. `RTSStrategyValidate BastionWatch` checks a definition.

**[Game modes](GameModes.md).** Use `RTSOutcome` to check the mode and result. In KingOfTheHill compare `RTSTerritory` capture progress with the separate continuous hold count.

**[Strategic AI](StrategicAI.md).** `RTSAIStatus` reports East's economic orders and assault state on the Development host. Use `RTSOutcome` to check the result.

**[Network campaign travel](MissionTransitions.md).** The listen host uses `RTSCampaignNext` to continue and `RTSCampaignRetry` to replay. A dedicated server advances after an eligible result.

**[Save commands](CampaignPersistence.md).** Enter `RTSCampaignSave Trail`, `RTSCampaignSaves` or `RTSCampaignResume Trail`. Resume the latest automatic checkpoint with `RTSCampaignResume Auto`.

**[Campaign commands](Campaigns.md#inspect-or-start-from-the-console).** Use `RTSCampaigns` to list assets, `RTSCampaignStart NorthernFront` in an ordinary standalone game to start over, and `RTSCampaignStatus` to inspect the host's result. In standalone, use `RTSCampaignNext` to continue and `RTSCampaignRetry` to replay the current stage. Inspect retained outcomes with `RTSCampaignHistory` on the authority.

**Gamepad controls.** Press Menu / Options in a standalone game to choose a mission or edit controller settings. See [Xbox and PlayStation bindings](Gamepad.md#default-bindings).

Press **O** to cycle [mission panel](MissionView.md) pages, hide the panel or reopen it. `RTSMissionPanel` does the same.

Use `RTSOutcome` to see your result and the selected rule in [FinalStand or LastScout](MissionOutcomes.md).

In ReliefColumn, enter `RTSGroups` on the host to list [reinforcements](MissionActions.md) and surviving entity IDs.

In SignalGate, enter `RTSTriggers` or `RTSTrigger Bonus` on the host to inspect [trigger activity](MissionTriggers.md).

Use `RTSRegions` on the host for [occupancy totals](MissionRegions.md). In GateRun, `RTSRegion Beam` also shows its bounds and filters.

In SupplyLine, use `RTSObjectives` for the full list or `RTSObjective Recruit` for one [objective](MissionObjectives.md) on the host.

Use `RTSVariables` and `RTSTimers` for visible mission state. On the host, [change variables](MissionVariables.md) or [start, pause, resume, stop and reset timers](MissionTimers.md).

Use `RTSMissionRoster` on the development host to inspect [schema 2 rosters](MissionRosters.md). Home restores the local seat’s camera focus.

For [missions](Missions.md), the local development host can use `RTSMissions`, `RTSMissionInfo`, `RTSMissionStatus` and `RTSMissionValidate`. Use `bash play.sh mission FieldSurvey` for a one-worker start.

In a [reference match](Reference.md), **Base** returns home, **Worker** cycles owned workers and **View enemy** centers the opposing headquarters. The two middle actions change with selection. Choose **Factory**, click a site and **Confirm**. Select the finished factory for **Train soldier** and **Refund last**. Click the mesh below a label to select or target it.

[Project home](../README.md) · [Camera](Camera.md) · [Selection](Selection.md) · [Event codes](Diagnostics.md)

Click the game viewport to give it focus. Use the tilde key to open the console. Close it before navigating or selecting. Camera and selection still work while the simulation is paused.

## Camera

| Input | Action |
| --- | --- |
| W / S or up / down | Pan forward or backward relative to the current yaw |
| A / D or left / right | Strafe left or right |
| Shift plus pan | Increase keyboard or edge speed by 2.4 times |
| Middle mouse drag | Pull the grid with the cursor |
| Wheel forward / back | Zoom in / out around the focus |
| Q / E | Orbit left / right at 90 degrees per second |
| Page Up / Page Down | Tilt toward the horizon / toward overhead |
| Home | Reset focus, range, pitch and yaw |
| Cursor within 16 px of an edge | Pan when edge scrolling is enabled. It starts off. |

## Status effects

Enter `RTSVisibility 12` to inspect the current or remembered contact for entity 12 in a [visibility strategy](Visibility.md). The lower-left sight map shows explored ground and last sightings.

Use `RTSDiplomacy` to inspect both offers. In [team strategies](Diplomacy.md) use `RTSTreaty 0` for hostility, 1 for neutrality, 2 for alliance or 3 for joint victory. Inspect the result with `RTSOutcome`.

Use `RTSStatus 12` to inspect an entity's stacks and expiration ticks. In [StatusTrials](StatusEffects.md), select West soldier 4 and enter `RTSCast VenomDart 12` or `RTSCast FrostBolt 12`. Worker 2 can cast Safeguard or Purify on friendly units.

## Abilities

Select one owned unit. Use `RTSAbilities` to inspect cast and cooldown ticks, `RTSCast ArcShot 12` to target entity 12 or `RTSCancelCast` to interrupt. A worker can use `RTSCast Mend 4` on a wounded friendly. SecondWind activates automatically. See [AbilityTrials](Abilities.md).

## Attributes and upgrades

Use `RTSAttributes 5` for your effective soldier stats and `RTSTechTree` for grant sources and activation state. After Tempering completes, use `RTSDisableUpgrade SteelKit` and `RTSEnableUpgrade SteelKit`. See [FieldTrials](Upgrades.md).

## Technology and research

Use `RTSTechTree` for your current tree, `RTSResearch ID` to begin a project and `RTSCancelResearch` for a full refund before completion. All three work in scripts. See [ArmsRace](Research.md).

## Factions

Use `RTSFactionStatus` to check your seat. Inspect available definitions with `RTSFactions`, `RTSFactionInfo ID`, `RTSFactionValidate ID`, `RTSFactionUnits ID` and `RTSFactionBuildings ID`. See [launch options](Factions.md#launch-options).

## Match outcome

[Start a match](Outcome.md) once each side has its objectives. Start a new session after the result.

| Command | Scope | Effect |
| --- | --- | --- |
| `RTSStartMatch key` | Development host | Request a match on the next tick. Use 0 for elimination or a stationary objective type key. |
| `RTSOutcome` | Local | Read the current rule and status or the final winner and tick. |

## Basic combat

Select an owned soldier and right-click an enemy. **X** stops the attack. See [combat](Combat.md) for examples and cooldown rules.

| Command | Scope | Effect |
| --- | --- | --- |
| `RTSAttack id` | Host or client | Send the selected attackers after an enemy. |
| `RTSCombat` | Local | Inspect target IDs and next firing ticks. |
| `RTSSpawnEnemy key X Y Z` | Development host | Spawn a passive practice opponent. |

## Health and damage

[Health examples](Health.md) use entity IDs. The host can affect any owner.

| Command | Scope | Effect |
| --- | --- | --- |
| `RTSHealth id` | Local | Inspect current and maximum HP. |
| `RTSDamage id amount` | Development host | Apply positive damage on the next tick. |
| `RTSHeal id amount` | Development host | Restore HP up to the maximum. |

## Unit production

Select one owned operational factory. Press **P** to train one unit. Right-click to set its rally point. See [production](Production.md) for blocked exits and refunds.

| Command | Scope | Effect |
| --- | --- | --- |
| `RTSProduce` | Host or client | Queue the selected factory's product. |
| `RTSProduction` | Local | Inspect order IDs, work, exit status and rally point. |
| `RTSCancelProduction order` | Host or client | Cancel one order and refund its price. |
| `RTSRally X Y Z` | Host or client | Set the destination for future deployments. |
| `RTSClearRally` | Host or client | Leave units at the exit. |

## Construction

Select one owned worker. **V** previews an outpost at the cursor, **Shift+V** previews a factory, **B** confirms a green preview and **C** clears it and the selection. **X** cancels unfinished work and refunds the site. See [construction](Construction.md).

## Selection

| Input | Effect |
| --- | --- |
| Left-click | Select one eligible entity. Empty space clears the selection. |
| Shift-click | Toggle one entity. An empty click leaves the set intact. |
| Left-drag in any direction | Select eligible entities whose projected origins lie inside the rectangle. |
| Shift-drag | Add the rectangle's hits. |
| Ctrl-click | Select the clicked type across the current viewport. |
| Ctrl+Shift-click | Add that type to the existing selection. |
| Ctrl+0 through Ctrl+9 | Replace the numbered group with the current selection. Save an empty set to clear a group. |
| 0 through 9 | Replace the selection with that group. An empty group clears it. |
| Shift+number | Add a group without duplicates. |
| F | Focus the camera at the mean XYZ of selected entities. Zoom and orbit angles are preserved. |
| C | Clear selection and cancel any pending drag. |

Use the top number row. Hold modifiers through mouse release. A drag starts at five pixels.

## Movement

| Input | Effect |
| --- | --- |
| Right-click | Click an enemy to [attack](Combat.md), a deposit to [gather](Harvesting.md), an owned depot to [deliver](Delivery.md), or open ground to move. |
| Shift+right-click | Append a destination. |
| X | Stop selected units and discard their routes on the next tick. |

[Movement guide](Movement.md) · Mouse orders preserve altitude. Use console orders for explicit XYZ.

## Console

Chain commands with `|` in the game console or use [command scripts](Scripts.md) for repeatable batches. Replace placeholders with numbers and omit angle brackets. Coordinates and radii use centimeters. Angles use degrees. A type key chooses a definition, an ID addresses a live entity and a slot identifies a control group.

**Host** means standalone or listen-server host. **Local** affects your own view. Removal requests are checked by the server. Use a development build for the diagnostic controls.

### Time and diagnostics

| Command | Access | Effect |
| --- | --- | --- |
| `RTSHelp` | Local player | Show a short command reminder. |
| `RTSHUD` | Host | Toggle the legacy diagnostics panel. The command HUD is selected by the game definition. |
| `RTSTerritory` | Host or client | Inspect public [territory bounds, capture progress and rewards](Territory.md). |
| `RTSAIStatus` | Development host | Show the [East AI profile](AIFramework.md), decisions, accepted moves and attacks, rejections and last decision tick. |
| `RTSIntelligence` | Host or client | Count private live rows, maps and remembered contacts in [fog matches](Intelligence.md). |
| `RTSNetCompare` | Host or client | Compare the caller's snapshot tick and fingerprint with the matching server view. |
| `RTSNetOverlay` | Local | Toggle publication and smoothing counters. |
| `RTSNetReset` | Client | Rebuild the local view from received records and clear groups. |
| `RTSNetStats` | Host or client | Show local [snapshot](Snapshots.md) readiness, publication tick and entity count. |
| `RTSNetEntities` | Host or client | List received IDs, owners, types, transforms and change ticks in LogRTS. |
| `RTSStats` | Host | Show a summary and write the type catalog and every active entity to LogRTS. |
| `RTSPause` | Host | Freeze the simulation clock. The game console remains usable. |
| `RTSStep` | Host | Run exactly one tick while paused, then remain paused. |
| `RTSResume` | Host | Continue ticking without accumulating the time spent paused. |

### Camera and overlays

| Command | Access | Effect |
| --- | --- | --- |
| `RTSBriefing` / `RTSDebrief` | Local | Read [orders or results](Briefings.md). |
| `RTSReportPanel` / I | Local | Toggle the current report after starting. |
| `RTSCampaignChoices` | Local | Show available [decision IDs and destinations](CampaignDecisions.md). |
| `RTSCampaignChoose id` | Host | Confirm one route. Use Up / Down and Enter, or D-pad and A / Cross. |
| `RTSBeginMission` | Standalone | Start after reading orders. Enter or A / Cross also starts and can continue a resolved branch as host. |
| `RTSSettings` | Local | Toggle the settings panel. |
| `RTSSettingsPreset ID` | Local | Apply and save a preset immediately, for example `RTSSettingsPreset Comfort`. |
| `RTSSubtitles` | Local | Toggle [opening captions](Dialogue.md) without stopping the clock. |
| `RTSDialogueStatus` | Local | Print the current cue, speaker and line, including when hidden. |
| `RTSSequencePreview id` | Local | Preview a [Level Sequence](Sequencer.md) while idle, e.g. `RTSSequencePreview Approach`. |
| `RTSCinematicSkip` | Local or vote | Skip locally or vote once in a [shared opening](MultiplayerCinematics.md). Space and A / Cross do the same. |
| `RTSCinematicPlay` | Local | Replay an [independent opening](CinematicRuntime.md) from the current focus when idle. |
| `RTSCinematicCancel` | Local | Cancel local playback or vote to skip shared playback. |
| `RTSCinematicStatus` | Local | Show state, shot and shared vote progress. |
| `RTSCameraShot seconds yaw pitch distance fov` | Local | Preview a [cinematic camera](CinematicCameras.md) at the current focus. |
| `RTSCameraReturn` | Local | Return from a local shot or vote to skip a shared opening. |
| `RTSCamera` | Local | Print the view under LogRTSCamera. |
| `RTSFocus X Y Z` | Local | Move focus within the world box. |
| `RTSResetCamera` | Local | Restore initial pose. |
| `RTSEdgeScroll` | Local | Toggle 16-pixel edge panning. |
| `RTSGrid` | Local | Toggle the development grid and camera readout. |
| `RTSLabels` | Host or client | Toggle projected ID, owner and type labels. |
| `RTSVisuals` | Host or client | Print entity and mesh instance counts under LogRTS. |

### Entities and position

| Command | Access | Effect |
| --- | --- | --- |
| `RTSSpawn <key>` | Host | Queue a new entity owned by the host. Use a configured type key. |
| `RTSSpawnAt <key> X Y Z` | Host | Queue a spawn in centimeters. |
| `RTSPosition <id>` | Host | Print XYZ and orientation. |
| `RTSTeleport <id> X Y Z` | Host | Queue an absolute position for an owned entity. |
| `RTSRotate <id> Pitch Yaw Roll` | Host | Queue absolute angles in degrees. |
| `RTSRemove <id>` | Owning player | Ask the server to remove an entity. Ownership is checked when the command executes. |

### Queries and bounds

| Command | Access | Effect |
| --- | --- | --- |
| `RTSNearby X Y Z Radius` | Host | List entities inside a sphere including its boundary. |
| `RTSNearby2D X Y Radius` | Host | List entities within horizontal distance regardless of Z. |
| `RTSBounds` | Host | Show world limits. |

### Movement orders

| Command | Access | Effect |
| --- | --- | --- |
| `RTSScripts` | Host | List available command scripts. |
| `RTSRun <name>` | Host | Run a [script](Scripts.md) by base name. |
| `RTSCancelScript` | Host | Cancel remaining script instructions. |
| `RTSGather ID` | Host or client | Order selected workers to gather from a deposit. |
| `RTSPreview key X Y Z` | Host or client | Check placement without reserving funds. |
| `RTSBuild key X Y Z` | Host or client | Start construction. |
| `RTSCancelBuild` | Host or client | Cancel the selected worker's job. |
| `RTSSites` | Local | Inspect site IDs, builders and work. |
| `RTSDeliver ID` | Host or client | Unload selected workers at an owned depot once. |
| `RTSHarvest` | Host or client | Inspect stock, worker cargo, depots, sources and destinations. |
| `RTSMove X Y Z` | Host or client | Replace routes using the group target in centimeters. |
| `RTSQueueMove X Y Z` | Host or client | Append a group destination in centimeters. |
| `RTSStop` | Host or client | Cancel selected routes on the next tick. |
| `RTSRoutes` | Host | Log selected routes, ground barrier count and [navigation settings](Navigation.md). |
| `RTSNavigation` | Host | Toggle paths, goals and ground barriers. Strategy lane markers remain visible. |

### Selection and groups

| Command | Access | Effect |
| --- | --- | --- |
| `RTSAddSelection <id>` | Host or client | Add one owned ID to the selection. |
| `RTSFormation <mode>` | Host or client | Set [future group moves](Formations.md) to Default, Line, Wedge, Column or Free in an enabled strategy. |
| `RTSSelect <id>` | Host or client | Replace selection with one eligible owned ID. |
| `RTSSelection` | Host or client | Print selected IDs in LogRTS. |
| `RTSClearSelection` | Host or client | Clear the current set. |
| `RTSSaveGroup <slot>` | Host or client | Save the current set in slot 0–9. |
| `RTSRecallGroup <slot>` | Host or client | Replace selection with a saved group. |
| `RTSFocusSelection` | Host or client | Move camera focus to the selection centroid. |

## Example in a fresh standalone session

Wait for the starter, then enter each line separately.

```text
RTSPause
RTSSpawnAt 1 420 550 0
RTSStep
RTSSelect 2
RTSSaveGroup 1
RTSClearSelection
RTSRecallGroup 1
RTSFocusSelection
RTSResume
```

Expect entity 2 to have a gold ring and the camera to center on it. If IDs differ, use `RTSStats` to find the new ID.
