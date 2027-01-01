# Simulation architecture

See the [engine lifecycle](EngineArchitecture.md) and [portable dependency policy](SubsystemDependencies.md) for Phase 9 boundaries.

## Local presentation

The [presentation subsystem](Presentation.md) shares optional assets within one game world. Live and replay presenters retain separate permitted views. The authority supplies a game ID through GameState. Clients resolve cosmetic overrides locally. The portable model never reads presentation state.

## Lobby and launch

The [lobby](Lobby.md) runs on the match authority. The portable [lobby rules](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSLobby.h) track the seated players, observers, leader, settings revision and approvals. The server resolves the caller through PlayerState and sends each controller its own button permissions. Only the authority can accept an action. The waiting world does not advance and gameplay requests are blocked.

The server constructs a candidate simulation using the existing faction assets and native economy. It validates the selected terrain, starting positions, diplomacy, visibility and first deployment tick. On success the authority installs the model, publishes the opening events and transfers control to the normal command interfaces. The lobby is transient and stays outside battle snapshots.

## Runtime boundaries

[Runtime contracts](Runtime.md) separate match-scoped identity from the network connection. The authority assigns owner keys, replicates the match GUID and registers the version tuple with Unreal. The portable model owns lifecycle guards, command stamps and state comparisons. Clients continue to compare their filtered snapshots independently.

[Simulation state serialization](Serialization.md) captures a detached authority state at a tick boundary. Restore validates a candidate and rebuilds navigation before publishing the state. The server keeps private intelligence, timers and queued commands out of client replication.

The [standalone save adapter](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMatchSave.cpp) writes a verified temporary file, rotates one backup and checks the world and seat before restoring a candidate. Startup and load share the authority snapshot seeding path. Fogged games publish public outcomes and rebuild private visibility for the local owner. [Match saves](SaveLoad.md) and [campaign checkpoints](CampaignPersistence.md) have independent formats and directories.

[Command history](CommandHistory.md) is optional and owned by the authority. The live and replay paths share the model tick and `MissionRuntime::advanceTick`. Unreal handles logging and presentation separately. The verifier restores a seed, submits external inputs through model admission, regenerates internal decisions and checks each completed tick without publishing replay events.

The standalone [replay viewer](ReplayViewer.md) validates the entire history with the same seed and tick checks as the verifier. It indexes simulation snapshots and stream offsets every ten simulated seconds, doubling the interval as needed to fit 128 snapshots and 32 MiB of archive data. Seeking restores a preceding snapshot when needed and runs forward to the requested tick. Playback accumulates fractional ticks at the recorded rate, counting at most one second of elapsed time per frame.

While the viewer owns the match clock, the live simulation stays frozen. The controller hides the live presenter and updates a separate presenter from seat-filtered reports. Closing or ending play releases that presenter and restores the live camera.

[Player sessions](PlayerSessions.md) live on the authority outside the portable simulation. The roster maps each public key to an owner and seat at initialization. A controller in a reserved match starts with owner -1. Only a verified challenge can transition it to gameplay admission. Orders continue to derive their issuer from the server’s PlayerState. Logout checks both profile and binding ID. The owner-only confirmation carries no private key or proof.

## Strategy setup

The [browser and editor](StrategyAuthoring.md) share faction catalog resolution and an isolated native deployment check. The game controller handles navigation before camera or field input. Practice and listen launches use Entry travel options. The server resolves the strategy ID against its local catalog and rejects conflicting setup arguments. Player connections do not choose the host's rules.

## Game modes

[Victory rules](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSGameMode.h) bind on the server before deployment. Elimination selects the existing all-assets survival rule. Hill scoring uses the same post-movement presence and ownership checks as territory capture. Score changes invalidate the public territory snapshot even on ticks with no entity changes. [Game modes](GameModes.md) describes priority and terminal behavior.

## Strategic AI

[Strategic profiles](StrategicAI.md) extend the server's fixed-tick scheduler. Base planning reads owned jobs and balances plus the live sight set, submits at most one paid action per cycle and leaves at least one tactical slot. The tactical planner switches from assembly to the authored attack destination when the deployed force reaches its threshold. Only the profile ID is public.

## AI framework

The server derives an [AI observation](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSAI.h) from the controlling seat's live sight set after each scheduled tick. The planner consumes a copy of eligible soldier and hostile contact data. Its intents become normal queued commands for the next tick. The snapshot carries the public profile ID. [Scheduling, validation and authority](AIFramework.md#decision-and-network-rules) remain independent of frame rate.

## Formations

[Slot assignment](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSFormation.h) runs on the simulation tick. The group consumes one command slot per member. The server checks ownership and plans all routes before committing any of them. Queued legs start at prior destinations. The snapshot carries the default pattern and spacing, while the order carries the commander's mode. [Formation rules](Formations.md#how-orders-resolve) describe traffic and member loss.

## Ground and air navigation

[Navigation rules](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSNavigation.h) select separate visibility graphs for the two planes. Both graphs rebuild when construction changes the shared footprint list. Each affected route replans its ordered destinations on the correct plane. During explicit travel the model checks same-owner traffic in entity ID order and can insert a temporary obstacle into a local graph. [Strategy examples and limits](Navigation.md) describe replanning and blocked goals.

## Territory control

[Territory rules](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSTerritory.h) bind to two faction seats before deployment. The model samples final positions once per live tick and credits the existing economy. Ownership, progress and contest changes advance a revision independent of entity movement. Public and private snapshot headers carry the same [objective facts](Territory.md). Only the owner receives a balance update.

## Visibility and fog of war

The simulation samples [sight](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSVisibility.h) for each participating seat after each fixed tick. Exact target checks use current positions and relationships during order processing. The map samples terrain separately. The model preserves a last observation until rediscovery, inspection of its former location or timeout.

Each seat tracks its own visibility revision, including expiry on otherwise idle ticks. The server uses the revision to update the private header and reconcile membership. Remote clients discard interpolation tracks on loss of sight. See [intelligence](Intelligence.md#what-travels-over-the-network).

## Diplomacy and teams

The authority binds [team rules](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSDiplomacy.h) to the two faction owners before deployment. The controller derives the player from its connection. The simulation queues offers alongside other commands, rechecks combat and ability targets, then resolves joint victory against the final headquarters set. TreatyChanged publishes the snapshot header even when no entity changed. The header carries a public treaty summary and a second winner ID for [joint outcomes](Diplomacy.md#rules-and-scope).

## Status effects

The [status schema](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSStatus.h) defines duration, stack cap, health pulses, speed and damage reduction. The authority tracks affected IDs in sorted order. At each tick it removes expired entries before processing due pulses and queued orders. Health changes use the existing damage and healing path. Movement applies temporary percentages to the current owner-specific speed. Clearing the entry immediately restores the current upgraded value.

Each entity carries its own sorted list. Changes publish an AttributesChanged event. Initial and incremental snapshots carry IDs, stack counts, absolute expiration ticks, polarity, speed and protection contributions. Only the authority schedules pulses. A client uses the replicated list for inspection and the selected-unit title. See [timing and stacking](StatusEffects.md#timing-and-stacking).

## Active and passive abilities

The [ability schema](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSAbility.h) defines fixed damage, targeted healing and reactive self-healing. The faction catalog resolves IDs and validates mobile caster keys and prices. The [controller](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSAbility.cpp) derives the player ID from the connection, checks the shared order sequence and submits a typed request. Only the server chooses effect parameters.

The model validates ownership and targets at execution. Each caster has at most one hold under its entity ID. After movement and ordinary combat, the model rechecks 3D range and target validity and resolves due casts by entity ID. Damage interrupts casting before a surviving unit checks its passives. Existing health events update snapshots. Cast receipts and cooldown queries go to the owner. Destroying a unit drops its cooldowns and refunds active work. See [rules and timing](Abilities.md#rules-and-timing).

## Attributes and upgrades

The [modifier types](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSUpgrade.h) separate signed flat and percent changes. The authority resolves upgrade IDs when it loads the technology catalog. On research completion or a validated toggle it recomputes the affected player and type from base values and active sources. Movement, combat, harvesting, construction and spawning use the effective definition. A maximum HP change clamps current health and emits AttributesChanged so idle units also reach the existing snapshot and presentation code. No controller can supply another owner or an arbitrary modifier value. See the [stacking rules](Upgrades.md#how-stacking-works).

## Research

The [technology catalog](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSResearch.h) validates dependency order before resolving each faction's subset. The model owns one research state per commander. The server derives the player from the controller and queues research alongside other orders. Production checks the owner's unlocks before reserving funds. Research advances after outcome resolution, so a terminal tick refunds unfinished work and a successful unlock applies to orders on the next tick. The ledger separates research holds from trades, construction and production. Owner-only messages report results and balances. Tree queries read server state on demand.

## Faction assignment

The [faction library](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSFaction.cpp) reads definitions through the asset registry only for opted-in games and explicit catalog queries. The authority resolves both seats against the native catalog before admitting players. It opens each player's ledger once and installs immutable allowlists in the [model](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSModel.h). Placement previews and build orders share the same check. Production checks the factory's configured product. Resource nodes belong to the arena. The owning controller receives its seat, faction ID and HUD accent through a reliable RPC. Existing entity snapshots still identify owners by player ID.

## Campaign integration

During seamless travel Unreal can expose both the retiring controller and its replacement in the world iterator. The match moves the seat reservation out of the previous controller before the engine swaps controllers. Only valid, connected commanders with seats enter the shared playback audience. Each mission starts its own clock and vote count. The [SignalChain regression](CampaignIntegration.md) checks for a fresh token and two participants after each transition.

## Campaign authoring

The editor tab holds a strong reference to the selected definition and binds a Details view to it. The editor checks package location and ID collisions. Both the editor and game call `URTSCampaignDefinition::BuildRuntime` to resolve missions, human seats and outcome links. The preview uses a temporary runtime and leaves gameplay and checkpoints untouched. Save & Test launches a separate process with the validated ID and chooses listen mode by human seat count.

## Shared openings

[Shared playback](MultiplayerCinematics.md) captures seated controllers at deployment. A fresh GUID identifies each opening. Reliable controller RPCs carry preparation, readiness, scheduled start, aggregate votes and termination. Server-side controller identity determines the seat. The [portable coordinator](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSSharedPlayback.h) rejects duplicate, premature and out-of-range input. One clock drives cuts, native transform evaluation and captions. The authority releases all cameras on completion, unanimous skip, timeout, disconnect or campaign termination. Local previews and existing campaigns keep their original clocks.

## Campaign decisions

The authority groups schema 2 links by source and outcome. A selectable group puts the result in AwaitingChoice with an empty destination. Confirmation stores the canonical choice ID on that result and moves the run to BetweenMissions. [Campaign decisions](CampaignDecisions.md) travel through the existing report and campaign summary. The controller owns only its local cursor and any pending standalone restore preview. Replay validates each choice against the installed graph before advancing. Carryover still reads the preceding result exactly once per deployment.

## Campaign reports

[Briefings](Briefings.md) belong to the campaign asset. The server sends orders to seated commanders after camera setup. Standalone deployment holds the simulation clock until acknowledgment. The server refreshes filtered mission views and derives each debrief from the recorded outcome, player ID and selected destination. The owning controller receives the selected summary through a reliable client RPC. Visibility stays local. Camera setup clears prior reports on travel and campaign abort releases a pending start.

## Opening dialogue

The authority validates the [dialogue track](Dialogue.md) with the campaign and sends bounded UTF-8 text converted to Unreal strings alongside the existing opening RPC. Clients sample the current cue by absolute local play time. Sequencer uses its native frame time relative to the playback start. Tactical shots accumulate the same delta used for cuts. The subtitle toggle affects only local drawing. Replay restarts the clock and camera release clears active text. Dialogue does not alter snapshots, checkpoints, orders or match results.

## Sequencer integration

The authority sends an optional Level Sequence identifier alongside validated fallback shots. The [local controller](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSSequencer.cpp) resolves the packaged asset, verifies its track layout and overrides its binding with a transient camera. The RTS camera manager reads that camera while the native sequence player advances. The existing tactical snapshot and input lock span playback. Completion, cancellation, skip, result, teardown and timeout share cleanup. The server neither waits for playback nor accepts simulation changes from the sequence.

## Cinematic playback

The authority validates [opening sequences](CinematicRuntime.md) as campaign data. After roster deployment it sends the bounded shot list to each seated controller by reliable client RPC. The local controller caches the opening for replay. Its camera override holds one tactical snapshot and consumes player tick time across cuts. A campaign result or abort clears replay and interrupts multi-shot playback. Camera setup clears the prior timeline. Playback state stays outside simulation snapshots, order processing and campaign saves.

## Campaign checkpoints

The [portable checkpoint codec](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSCampaignSave.h) bounds saves to 48 KiB and 64 results. The standalone authority decodes the file into temporary data and resolves the installed definition. It checks the campaign revision, layout and outcomes and replays the path through CampaignRuntime. Only a valid candidate enters the normal staged travel flow. Saved winner IDs describe old results and never assign new player ownership. See [persistence](CampaignPersistence.md).

## Campaign ownership

[Campaign definitions](Campaigns.md) are versioned Data Assets. The authority resolves the complete list through the same mission reader as standalone play. `ARTSMatch` stages a value copy and commits it to `URTSCampaignSubsystem` only after mission configuration succeeds. Each game instance owns its own session. No world pointers are retained.

Only a campaign world forwards a terminal simulation result. The [portable runtime](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSCampaign.h) accepts it once for the active mission, using the first human slot as the campaign player. `ARTSSnapshotState` replicates a public summary to clients. Simulation ownership and per-player victory displays stay with the mission.

Schema 1 advances in list order on victory. Schema 2 maps a mission and outcome rule to an automatic destination or a group of decision options. Requiring every non-entry mission to have an incoming link from an earlier row makes the graph reachable and acyclic. The retained path contains one result per resolved stage. A retry removes only the current record.

For standalone travel the commander stages a copy of the run in the game instance. The destination comes from the validated definition. The next world consumes the staged copy and commits it after mission configuration. Units and timers start fresh. [Carryover](MissionTransitions.md) augments the authored opening balances before the mission deploys. The server snapshots grants by human slot ID at the terminal tick. Seamless travel preserves each returning controller’s seat and the roster accepts each reserved ID only once. Clients receive the current mission and result count in the public summary and cannot advance the server.

[Mission actions](MissionActions.md#script-an-attack) dispatch named attacks through the simulation combat resolver. The server projects checkpoint markers only from permitted integer fields. [Integration examples](MissionIntegration.md) use schema 2 without changing existing asset defaults.

The server projects [mission UI state](MissionView.md) by seat using `MissionRuntime::visitView`. `ARTSMatch::RefreshMissionViews` updates the owning commander. The HUD reads only that projection.

The [mission runtime](MissionOutcomes.md) evaluates outcome rules on the server after trigger commits. It writes the selected rule ID into the match header and includes it in the snapshot digest. Private operands stay on the authority.

[RTSReference.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSReference.h) defines the extra headquarters type, deployment order and shared panel geometry. [RTSReference.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSReference.cpp) assigns the first two seats, configures local cameras and draws the [match HUD](Reference.md). Command buttons reuse existing server requests. The HUD reads entity snapshots and the local owner's balance messages. Only the server settles orders and publishes outcomes.

[Project home](../README.md) · [Console reference](Diagnostics.md)

## Ownership and control flow

The RTSmachine game loads the RTSCore plugin. Its RTSCoreRuntime module contains the portable model and Unreal adapters. Each authoritative match owns one model on the game thread.

```mermaid
flowchart TD
    Assets["Game and entity Data Assets"] -->|Initialize| Match
    Input["Local keyboard and mouse"] --> PC["ARTSCommander"]
    PC -->|Host commands or validated RPC| Match["ARTSMatch"]
    Match -->|Resolve issuer and queue command| Model["rts::Model"]
    Match -->|Advance or step| Model
    Model -->|Committed state and events| Publish["ARTSMatch publishes once"]
    Remote -->|Reconcile and smooth| ClientMesh["Client mesh batches"]
    ClientMesh -->|Owned hits| Select
    Publish -->|Changed IDs and final transforms| Mesh["ARTSVisuals mesh batches"]
    Publish -->|Committed records| State["ARTSSnapshotState"]
    State -->|Fast Array deltas| Remote["Remote entity records"]
    Publish -->|Events and counts| HUD["ARTSDebugHUD"]
    Publish -->|Removed and expired IDs| Select["Local selection and groups"]
    Match -->|Initial camera bounds and focus| Camera["Local camera rig"]
    PC -->|Pan, orbit and zoom| Camera
    Camera --> View["Player view and projection"]
    PC -->|Click, drag and group keys| Select
    Mesh -->|Part bounds for picking| Select
    View -->|Screen rays and projected positions| Select
    Select -->|IDs for orders| PC
    Model -->|Plan and advance| Routes["Fixed-tick routes, terrain and building footprints"]
    Routes -->|Selected paths| HUD
    Select -->|Focus selected IDs| Camera
    Select -->|Rings and count| HUD
    View -->|Grid and labels| HUD
```

**During a tick**, the match runs queued gameplay changes and publishes the results. The presenter reads final transforms. The HUD reads events and current state. An expiry also removes the ID from selection and saved groups.

**Between ticks**, the local camera and selection respond to input even during simulation pause. A click uses the current view and mesh bounds. Pressing F moves the camera to the selected entities without changing their positions.

The diagram shows standalone or listen-server host behavior. Remote controllers pick locally rendered entities and submit [validated requests](Multiplayer.md). See [design decisions](DesignDecisions.md) for the reasoning and [roadmap](Roadmap.md) for the planned dependencies.

## Source map

| Source | Responsibility |
| --- | --- |
| [RTSOutcome.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSOutcome.cpp) | Match commands, snapshot header updates, local result text and outcome tests. The model evaluates losses after movement. |
| [RTSCombat.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSCombat.cpp) | Attack and inspection commands, practice spawns and snapshot test. The server model resolves attacks after harvesting and before movement. |
| [RTSHealth.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSHealth.cpp) | Local HP inspection, host diagnostics and snapshot automation. Trusted health changes share the command queue without exposing a damage RPC. |
| [RTSProduction.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSProduction.cpp) | Factory commands, server validation, queue inspection and snapshot test. The model advances production after construction and before harvesting and movement. |
| [RTSConstruction.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSConstruction.cpp) | Builder selection, preview and site commands, server identity checks and snapshot test |
| [RTSNavigation.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSNavigation.h) | Clearance, visibility graph, route planning and heading |
| [RTSMovement.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMovement.cpp) | Order submission, projection, controller diagnostics and navigation overlay |
| [RTSPresentation.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSPresentation.h) | Event filtering and final-state lookup |
| [RTSVisuals.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSVisuals.cpp) | Mesh batches, transforms and visual automation test |
| [RTSCameraRig.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSCameraRig.h) | Portable camera math and input integration |
| [RTSCamera.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSCamera.cpp) | Local input, view manager, development grid and camera tests |
| [RTSSpatial.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSSpatial.h) | Portable vectors, quaternions, transforms, bounds and type constraints |
| [RTSMissionActions.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSMissionActions.h) | Validate [group and roster targets](MissionActions.md), commit orders and balance updates together, and deliver messages only after success |
| [RTSMissionTriggers.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSMissionTriggers.h) | Validate [event sources and actions](MissionTriggers.md), dispatch rules in order, bound the delay queue and commit each action list atomically |
| [RTSMissionRegions.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSMissionRegions.h) | Process accepted movement segments and lifecycle changes on each committed tick. Retain [region occupancy](MissionRegions.md), cumulative totals and the latest tick’s ordered crossings. |
| [RTSMissionState.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSMissionState.h) | Validated typed values, checked arithmetic, deterministic timer advancement and audience filtering |
| [RTSMissionState.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMissionState.cpp) | Server expiration logs, local authority controls and reports to the requesting controller |
| [RTSMission.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMission.cpp) | Asset lookup, player admission, camera focus, balance delivery and [roster diagnostics](MissionRosters.md) |
| [RTSMission.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSMission.h) | Portable mission schema, validation, slot admission, simulation tick origin and [objective tracking](MissionObjectives.md) by slot and target before event publication |
| [RTSModel.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSModel.h) | Pure C++ catalog, IDs, clock, state, command validation and events |
| [RTSMatch.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSMatch.h) | Data Assets, controller commands, HUD and game mode declarations |
| [RTSSnapshot.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSSnapshot.h) and [RTSSnapshot.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSSnapshot.cpp) | Replicated GameState, change tracking and client inspection |
| [RTSMatch.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMatch.cpp) | Match startup, RPC handling, event publication, HUD drawing and Unreal tests |
| [model.cpp](../Tests/model.cpp) | Standalone model regression tests |

## Network publication

With fog enabled, GameState contains only public match metadata. Each commander owns a replicated Fast Array with `COND_OwnerOnly`. The authority binds the viewer from PlayerState and runs `ProjectFor` on login and publication. A change in membership removes lost rows and refreshes references across live rows. Ordinary updates visit changed visible IDs. A [report policy](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSIntelligence.h) strips foreign orders and hidden references before serialization. Server comparison uses the calling controller's own array.

Without fog, `ARTSMatch::InitGameState` seeds the GameState from the model. After advancement or a manual step, `presentChanges` visits the final value for each changed ID once per publication. The match updates the Fast Array even on a dedicated server without a presenter. Position and rotation use Unreal FVector and FQuat values.

`RTSSnapshot.h` and `RTSSnapshot.cpp` implement the GameState, Fast Array and diagnostic commands. A server-only slot map supports updates in place and repairs the index after swap removal. New and changed rows use MarkItemDirty. Deletion uses MarkArrayDirty. An ID-zero header in the same array distinguishes a delivered empty set from a pending connection. The server indexes it first. Clients look it up by ID.

## Client presentation and order transport

[RTSClientView.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSClientView.h) maintains a separate map of displayed entities and tracks active blends. [RTSClientView.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSClientView.cpp) reconciles membership on receipt, advances displayed transforms and manages the local presenter. Every committed teleport stamps a persistent tick on its entity. A changed stamp bypasses smoothing even when deliveries coalesce.

The controller sends sorted unique IDs, a goal, an altitude mode, an action and a rising request number through ServerOrder. The host uses the same handler. Admission checks precede submission. Outcomes are grouped by player and request ID after execution. Server-owned routes stay private to the match. See [diagnostics and timing](Multiplayer.md).

### Gamepad input

[Phase 4.12](Gamepad.md#input-and-authority) translates local device input into the same selection, placement and order requests used by keyboard and mouse. Keep reticle position, menu focus and prompt preferences on the client.

## Tick contract

1. Accumulate frame time in tick units. Process at most eight due ticks per frame and carry the remainder forward. A pause preserves the existing fraction and ignores new elapsed time. A manual step runs one tick independently of that fraction.
2. Increment the tick number. Age existing entities in ID order. Expire those reaching a positive lifetime.
3. Apply pending commands in arrival order. New entities start at age zero. A full queue rejects further submissions at 1,024 pending commands.
4. Advance active routes in ID order. Spend speed divided by tick rate along the route, carrying unused distance into the next segment. Stops take effect before travel. Arrivals identify completed user destinations. Moved records refresh instanced meshes without flooding the event log.
5. After a frame or manual step, the match drains events. Add future listeners at publication time because draining consumes the batch.

IDs are unsigned 64-bit values starting at 1 per match and never reused within it. The removal console and RPC accept positive signed 32-bit IDs. Player IDs come from server-side PlayerState. Movement, removal and snapshot comparisons use controller RPCs. The server checks ownership at execution. The host's diagnostics expose the full match locally.

## Command scripts

`RTSScript.h` parses a bounded instruction list. `RTSScript.cpp` loads [script files](Scripts.md) and calls typed controller methods. The match holds a weak reference to the active host. After each fixed tick, the match publishes events before resuming a waiting script. Manual steps use the same continuation. A guard prevents a step inside a script from recursively dispatching instructions. Pausing during catch-up stops further ticks in that frame.

## Configure a match

Without a Rules asset, the native game mode uses 20 Hz and the prototype catalog. [Mission definitions](MissionDefinitions.md) select a starter type and position per named slot. The default sandbox still uses the first type. To test a custom catalog on a project-owned level, use the following steps.

1. Create a Data Asset of class `RTSEntityDefinition`. Set Key to 7 and LifetimeTicks to 40.
2. Create an `RTSmachineDefinition` Data Asset. Set Hertz to 20 and add the entity asset first in Types. The first entry determines the login starter.
3. Create a Blueprint subclass of `RTSMatch`. Assign the game definition to Rules in Class Defaults. Set the level's GameMode Override to that Blueprint.
4. Restart PIE. Check for Created at tick T and Expired at T+40. Restore the native mode for default-rule tests.

The model takes a snapshot at initialization. Hertz must be 1–120. Types must be nonempty, contain no nulls and use unique positive keys. Lifetimes must be nonnegative. Zero means persistent.

## Spatial state

Each entity owns a transform. The model validates default spawns when loading the catalog, then checks ownership and constraints on queued changes. The controller converts Unreal vectors and degree angles at the adapter boundary. Queries read committed transforms without consuming events. See the [3D guide](Spatial.md) for the full execution contract.

## Entity presentation

ARTSMatch drains events once. The presenter receives each affected ID once per batch and looks up its final committed entity. A missing record removes its instances. A denied operation produces no visual change. A spawn and expiry within one catch-up frame cannot leave a phantom entity.

One transient, non-ticking actor per authoritative game world owns instanced static mesh components grouped by mesh and palette. Each entity holds stable instance handles and local part transforms in the presentation layer. Transform updates compose those parts with the entity quaternion, position and visual scale. Collision, overlap, shadows and navigation are disabled. The portable model has no rendering dependency.

Dedicated servers skip rendering. In fog games the listen host presents its own permitted contacts and remote clients receive filtered snapshots. See [visible entities](Entities.md).

## Movement

The controller turns a selected group into individual move, append or stop commands. The model validates each owner, destination and type before changing a route. Dijkstra searches a cached visibility graph only when a direct segment is blocked. The graph uses expanded XY rectangles, while travel uses XYZ distance. The route map holds only active paths. Successful teleport, removal and expiry erase the matching route. See [movement and limits](Movement.md).

## Local selection

[RTSSelection.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSSelection.h) holds the ID sets, group operations, drag rectangle and ray intersection math. [RTSSelection.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSSelection.cpp) adapts viewport input to those operations. A click transforms the same unit world ray into each eligible mesh part's local space. Keeping the transformed direction unnormalized makes distances comparable across scales. The nearest hit wins, with ascending ID as the tie-breaker.

The local controller owns the selection. Removal and expiry events prune current and stored IDs before reuse. The HUD projects horizontal rings, a drag marquee and a count. Input continues during simulation pause. No model state or network messages change on selection. The model checks order ownership at execution. Click scans are linear in eligible mesh parts. Rectangle and same-type scans are linear in entities. Remote selection reads the interpolated view.

## Local camera

PostLogin sends the rules asset reference, world box and starting focus to the owning controller through ClientCameraSetup. This one-time reliable client RPC carries configuration only. ARTSCommander polls keys in PostProcessInput, separate from the fixed-step simulation. ARTSCameraManager builds the perspective view from the local rig without a replicated camera pawn. ARTSDebugHUD projects world-aligned grid lines onto the screen at the current focus elevation.

RTSPause leaves local camera input active. Dedicated servers require no viewport. The local view can inspect the map independently of ownership. Panning does not grant sight. See [camera controls](Camera.md) for limits and conventions.

## Decisions to revisit

The [RTSCoreEditor module](../Plugins/RTSCore/Source/RTSCoreEditor/Private/RTSCoreEditor.cpp) owns the [authoring tab](MissionAuthoring.md), editor selection, transaction and launch code. It depends on RTSCoreRuntime for conversion and validation. Game targets consume the saved data assets. Before choosing Mass, compare identical traces at 1k, 10k and 50k entities. Record hardware, p95 tick duration, memory and backlog. At 20 Hz each tick has a 50 ms interval. These are proposed benchmarks.

[Reconnection](Reconnection.md) replaces only a disconnected binding after checking the profile and original seat. Logout records the order counter only for the current binding. The wallet holds the trade counter. The new controller receives both privately. It initializes presentation from the existing simulation and projects the current sight set even if the world is paused. First-time admissions retain their deployment path.

Before public multiplayer, define per-player movement throttling and bandwidth limits for filtered snapshots. Ordered iteration alone gives no replay guarantee.
