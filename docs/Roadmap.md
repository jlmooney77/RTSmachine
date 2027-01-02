# Development roadmap

[Project home](../README.md) · [Change history](../CHANGELOG.md) · [Test checklist](Testing.md)

**[Phase 10.2 — Those Infernal Fey](../Games/ThoseInfernalFey/Documentation/Project.md) (v0.10.2).** After building the editor, run `bash play.sh ThoseInfernalFey` and enter `RTSRun TIFPatrol` to move the [animated Trustee](../Games/ThoseInfernalFey/Documentation/Art.md). Run `bash regression.sh fey` for integration checks or `bash regression.sh fey-design` for the [design](../Games/ThoseInfernalFey/Documentation/GameDesign.md) alone.

**[Phase 9.15 — Integration](Phase9Integration.md) (v0.9.15).** Run `bash regression.sh phase9` to check compatibility with earlier games, replay and save isolation on Win64, and deterministic movement at scale. Each host produces its own evidence report.

**[Phase 9.14 — Reference Games](ReferenceGames.md) (v0.9.14).** Courier, Intercept and Rolling Mill demonstrate movement, combat and production. Permit demonstrates a fourth package using existing rules. Phase 9.15 covers integration.

**[Phase 9.13 — Independent Packages](IndependentPackages.md) (v0.9.13).** Build Desk and Field separately from shared native code with isolated player profiles. Phase 9.14 covers reference games.

**[Phase 9.12 — Extensions](Extensions.md) (v0.9.12).** ExchangeDesk uses a versioned plugin to convert resources. Phase 9.13 covers independent packages.

**[Phase 9.11 — Dynamic Interfaces](DynamicInterfaces.md) (v0.9.11).** Ledger adapts to catalog orders, production requirements and resource prices. Phase 9.12 covers extensions.

**[Phase 9.10 — Generalized AI](GeneralizedAI.md) (v0.9.10).** PlannerKit demonstrates a strategic opening and a patrol with catalog-defined units and resources. Phase 9.11 covers dynamic interfaces.

**[Phase 9.9 — Scenario and World Composition](Scenarios.md) (v0.9.9).** ScenarioKit combines three missions, two layouts and two catalogs in four entries. Phase 9.10 covers generalized AI.

**[Phase 9.8 — Rules and Conditions](Rules.md) (v0.9.8).** RuleKit uses tick, available resource, owned entity and completed research checks to control production, study access and victory. Phase 9.9 covers scenario and world composition.

**[Phase 9.7 — Actions and Orders](Orders.md) (v0.9.7).** OrderKit exposes 12 named orders on the composed fleet. Players and scripts submit the same typed requests. The AI and replay use the same simulation rules. Phase 9.8 covers rules and conditions.

**[Phase 9.6 — Entity Composition](EntityComposition.md) (v0.9.6).** AssemblyKit combines eight shared capability assets into four types. A factory references its mobile product directly. Phase 9.7 covers actions and orders.

**[Phase 9.5 — Resources and Economy](Economy.md#resource-catalogs) (v0.9.5).** Four markets reuse one set of entity types with different resource catalogs and prices. ReserveRoute carries a third resource across missions. Phase 9.6 covers entity composition.

**[Phase 9.4 — Configurable Systems](Systems.md) (v0.9.4).** A launch manifest selects a fixed combat, ability and AI policy. Three examples cover a peaceful workshop, passive opposition and AI with abilities disabled. Phase 9.5 covers resources and economy.

**[Phase 9.3 — Registries and Dependencies](Registries.md) (v0.9.3).** Scoped game names and deterministic registry fingerprints support versioned imports and pre-login compatibility checks. Phase 9.4 covers configurable systems.

**[Phase 9.2 — Game Manifests and Configuration](GameManifests.md) (v0.9.2).** Three examples demonstrate inherited defaults, entry overrides, versioned imports and host access. Existing game URLs remain supported. Phase 9.3 covers scoped registries and dependencies.

**[Phase 9.1 — Modular Engine Architecture](Modules.md) (v0.9.1).** RTSCoreSimulation provides the portable authority code. RTSCoreRuntime owns Unreal world integration and RTSCoreEditor owns authoring.

**[Phase 9.0 — Architecture Audit and Generalization Foundation](Phase9.md) (v0.9.0).** Track A establishes [dependency checks](SubsystemDependencies.md), a compatibility baseline and a list of [game-specific assumptions](GeneralizationAudit.md) for later milestones.

**[Phase 8.15 — Integration](PresentationIntegration.md) (v0.8.15).** The Track A integration suite compares editor and packaged gameplay, HUD captures and timing for both reference games.

**[Phase 8.14 — Reference Content and Validation](ReferenceContent.md) (v0.8.14).** ReferenceField pairs two standalone game definitions for repeatable comparisons of presentation and simulation.

**[Phase 8.13 — Authoring](Authoring.md) (v0.8.13).** RTS Workspace previews draft presentation assets and launches saved games with a chosen entry, viewport and settings preset.

**[Phase 8.12 — Multiplayer Interface](MultiplayerUI.md) (v0.8.12).** Network play links the library to two-player lobbies, observation, match results and connection recovery.

**[Phase 8.11 — Settings and Accessibility](Settings.md) (v0.8.11).** F7 opens local camera, HUD and subtitle preferences. Standard and Comfort demonstrate two presets.

**[Phase 8.10 — Tactical Map](TacticalMap.md) (v0.8.10).** Tactical Lab and Survey Lab share a pointer-operated map for camera focus, movement and rally orders. Each player sees their filtered contacts and mission markers.

**[Phase 8.9 — HUD](HUD.md) (v0.8.9).** Command Lab and Compact Lab demonstrate contextual orders, objectives, visible targets and results in three playable missions.

**[Phase 8.8 — Front End](FrontEnd.md) (v0.8.8).** Library discovers standalone games. Showcase demonstrates a curated menu. Players can select a scenario, launch, resume after a leave prompt and return to their selection.

**[Phase 8.7 — Audio](Audio.md) (v0.8.7).** AudioLab demonstrates positional combat, recovery and construction sounds with persistent local mix controls.

**[Phase 8.6 — Effects](Effects.md) (v0.8.6).** EffectsLab demonstrates four reusable local effects from visible reports.

**[Phase 8.5 — Terrain](Terrain.md) (v0.8.5).** TerrainLab compares a solid ridge and a pass using the same catalog and level. Height grids govern routes, construction, sight and cursor orders.

**[Phase 8.4 — Worlds and maps](Worlds.md) (v0.8.4).** AtlasLab loads RelayDeck with two layouts, independent starts and camera positions. The host selects the layout.

**[Phase 8.3 — Animation](Animation.md) (v0.8.3).** ScoutMotion and FactoryMotion demonstrate local model movement, work cycles, recoil and hit reactions.

**[Phase 8.2 — Entity definitions and visual models](EntityCatalogs.md) (v0.8.2).** FoundryLab selects the Workshop catalog. Five generic types demonstrate production, combat attributes, harvesting and storage using static meshes.

**[Phase 8.1 — Game themes and asset libraries](Themes.md) (v0.8.1).** GlacierDemo and EmberDemo style the same scenario with different palettes and models from a shared library. The engine remains on protocol 5.

**[Phase 8.0 — Presentation architecture](Presentation.md) (v0.8.0).** Begin [Track A engine presentation](Phase8.md) with game-level mesh and scale overrides and a world-local cache.

**[Phase 7.15 — Production integration](ProductionIntegration.md) (v0.7.15).** Verify recovery, replay, multiplayer, authoring and endurance together. This is the final planned Phase 7 milestone. Track native platform, gamepad and clean-host acceptance separately.

**[Phase 7.14 — Release engineering](ReleaseEngineering.md) (v0.7.14).** Build from an annotated tag, reproduce and verify the archive, then smoke-test an extracted desktop copy.

**[Phase 7.13 — Game definitions](GameDefinitions.md) (v0.7.13).** Select a game and named entry to run an existing strategy, mission or campaign.

**[Phase 7.12 — Content validation](ContentValidation.md) (v0.7.12).** Check definitions in RTS Workspace and reject invalid saved dependencies before packaging.

**[Phase 7.11 — Advanced editor tools](Editor.md) (v0.7.11).** Create missions, campaigns and strategies in one workspace, follow references and check saved dependencies before testing.

**[Phase 7.10 — Large-scale simulation](Scale.md) (v0.7.10).** Test movement, congestion and sustained orders at 20 Hz.

**[Phase 7.9 — Profiling and optimization](Performance.md) (v0.7.9).** Compare repeated runs and narrow traffic checks for large movement orders.

**[Phase 7.8 — Dedicated server deployment](../Deployment/Deployment.md) (unreleased).** Operate a Win64 server with a verified payload, local health checks and bounded restart.

**[Phase 7.7 — Multiplayer lobby and match configuration](Lobby.md) (v0.7.7).** Configure seats and match rules before starting the simulation.

**[Phase 7.6 — Reconnection and late join](Reconnection.md) (v0.7.6).** Reauthenticate a disconnected profile and restore its existing owner, request numbers and permitted view.

**[Phase 7.5 — Player identity and sessions](PlayerSessions.md) (v0.7.5).** Reserve human seats using enrolled public keys and verify a new challenge for each connection. Guest matches remain available.

**[Phase 7.4 — Replay viewer](ReplayViewer.md) (v0.7.4).** Watch a verified recording from the local seat, seek in either direction and return to the live game.

**[Phase 7.3 — Command history and determinism](CommandHistory.md) (v0.7.3).** Record authority commands and verify them against per-tick fingerprints in an independent simulation.

**[Phase 7.2 — Save and load](SaveLoad.md) (v0.7.2).** Resume a standalone match in a fresh process using a named slot, quicksave or autosave.

**[Phase 7.1 — Simulation state serialization](Serialization.md) (v0.7.1).** Restore authority state into a detached simulation and verify continued play.

**[Phase 7.0 — Runtime architecture hardening](Runtime.md) (v0.7.0).** Match-scoped identity, compatibility, lifecycle, command ordering and diagnostics.

**[Phase 6.15 — Strategy integration and balancing](StrategyIntegration.md) (v0.6.15).** Compare Marshal's opening in SummitRush and SummitSiege with RTSBalance and measure simulation cost at three populations.

**[Phase 6.14 — Strategy UI and authoring](StrategyAuthoring.md) (v0.6.14).** Browse, validate, edit and launch matchups.

**[Phase 6.13 — Game modes](GameModes.md) (v0.6.13).** Play three victory conditions on Entry.

**[Phase 6.12 — Strategic AI](StrategicAI.md) (v0.6.12).** Play against Raider or Marshal from the opening economy through headquarters victory.

**[Phase 6.11 — AI framework](AIFramework.md) (v0.6.11).** Play against an East guard or patrol using seat visibility and ordinary validated orders.

**[Phase 6.10 — Formations](Formations.md) (v0.6.10).** Assign line, wedge or column slots and regroup beyond a narrow pass.

**[Phase 6.9 — Navigation](Navigation.md) (v0.6.9).** Route ground and air groups around separate obstacles and recover from friendly traffic.

**[Phase 6.8 — Territory control](Territory.md) (v0.6.8).** Capture the ridge for Metal, contest Spring for Energy and follow ownership under fog.

**[Phase 6.7 — Intelligence and networking](Intelligence.md) (v0.6.7).** Filter fog-enabled snapshots per commander before replication. Compare foreign unit detail in SilentWatch and FieldReports. Observers receive public match facts only.

**[Phase 6.6 — Visibility and fog of war](Visibility.md) (v0.6.6).** Scout unseen units, remember last contacts and share allied sight in ScoutWatch. Use HighPass for height-dependent occlusion.

**[Phase 6.5 — Diplomacy and teams](Diplomacy.md) (v0.6.5).** Negotiate a truce or alliance, support allies and agree on a shared victory in TreatyTrials. Try BorderTruce for a neutral opening with elimination victory.

**[Phase 6.4 — Status effects](StatusEffects.md) (v0.6.4).** Play StatusTrials to stack poison, slow a soldier, mitigate damage and regenerate health. Use Purify to remove harmful effects.

**[Phase 6.3 — Active and passive abilities](Abilities.md) (v0.6.3).** Play AbilityTrials to cast ArcShot and Mend, trigger SecondWind and inspect interruptions, costs and cooldowns.

**[Phase 6.2 — Attributes, modifiers and upgrades](Upgrades.md) (v0.6.2).** Research two soldier upgrades in FieldTrials. Compare existing and future units and remove one source without changing the other.

**[Phase 6.1 — Technology trees and research](Research.md) (v0.6.1).** Try ArmsRace, pay for two technologies and unlock soldier production independently for each player.

**[Phase 6.0 — Faction definitions and strategy foundation](Factions.md) (v0.6.0).** Launch BorderClash with Fey and Infernal, choose per-seat loadouts and enforce faction permissions in headquarters matches.

**[Phase 5.12 — Campaign integration](CampaignIntegration.md) (v0.5.12).** Follow SignalChain through two multiplayer transitions and replay a saved PassageOfDawn decision in a fresh profile.

**[Phase 5.11 — Campaign authoring](CampaignAuthoring.md) (v0.5.11).** Create or duplicate campaigns, validate routes, preview openings and launch standalone or listen-server games from the editor.

**[Phase 5.10 — Multiplayer cinematic playback](MultiplayerCinematics.md) (v0.5.10).** Coordinate starts, synchronize shots and dialogue, and require unanimous votes to skip shared openings.

**[Phase 5.9 — Campaign decisions](CampaignDecisions.md) (v0.5.9).** Select a route from the debrief, preserve the choice through checkpoints and follow the host's decision across network travel.

**[Phase 5.8 — Mission briefings and debriefings](Briefings.md) (v0.5.8).** Read orders before a standalone deadline begins, review personal results and follow the selected campaign route.

**[Phase 5.7 — Dialogue and subtitles](Dialogue.md) (v0.5.7).** Add timed speaker lines to campaign openings, follow the local camera clock and toggle subtitles per player.

**[Phase 5.6 — Sequencer integration](Sequencer.md) (v0.5.6).** Campaigns can animate a local camera using a cooked Level Sequence and fall back to authored shots when the sequence is unavailable.

**[Phase 5.5 — Cinematic runtime](CinematicRuntime.md) (v0.5.5).** Play, skip, cancel or replay a mission opening locally. The server continues simulation and interrupts multi-shot playback on a result or abort.

**[Phase 5.4 — Cinematic cameras](CinematicCameras.md) (v0.5.4).** Ridgeline and CrossingWatch demonstrate optional opening views, local skip and automatic restoration of tactical controls.

**[Phase 5.3 — Mission transitions and state carryover](MissionTransitions.md) (v0.5.3).** Transfer limited available resources and coordinate network travel between missions.

**[Phase 5.2 — Campaign persistence](CampaignPersistence.md) (v0.5.2).** Resume a standalone mission checkpoint across launches. Verify the installed route and retained results before loading.

**[Phase 5.1 — Campaign progression and branching](Campaigns.md#play-a-branch) (v0.5.1).** Continue linear campaigns, retry the current stage or take a recovery branch after a loss.

**[Phase 5.0 — Campaign definitions and runtime foundation](Campaigns.md) (v0.5.0).** Start a validated mission list and inspect the first result. See the [Phase 5 milestones](Phase5.md) for advancement, persistence and cinematics.

**[Phase 4.11 — Cross-platform compatibility](CrossPlatform.md) (v0.4.11).** Windows x64 and macOS on Apple silicon passed native builds, packaging, regression tests and both LAN host roles.

**[Phase 4.11.1 — Native Linux verification](Testing.md#phase-4111-native-linux-verification) (deferred).** No Linux development machine is available. Resume when a Linux x86-64 host with UE 5.9 and Vulkan is available. Phase 4.12 hardware acceptance and Phase 5 development can proceed independently.

**[Phase 4.12 — Gamepad Support](Gamepad.md) (unreleased).** Desktop controller input, mission menus and automated playthroughs are implemented. Hardware and cross-platform acceptance remain open.

**Phase 4.10 — Mission integration (v0.4.10).** [Play three missions](MissionIntegration.md) covering economic expansion, timed defense and ordered checkpoints. Try `bash play.sh mission HoldTheLine` and enter `RTSRun HoldTheLine` promptly.

**Phase 4.9 — Mission authoring (v0.4.9).** Open **Window → RTS Mission Authoring** to [create and test a mission](MissionAuthoring.md). Try `bash play.sh mission FoundryLesson` for the saved example.

**Phase 4.8 — UI and networking (v0.4.8).** Launch `bash play.sh mission Waypoints` and run `RTSRun SupplyLine` to follow [objective markers and progress](MissionView.md). Press **O** to cycle the panel.

**Phase 4.7 — Mission outcomes (v0.4.7).** Launch `bash play.sh mission FinalStand` and enter `RTSRun FinalStand` to [capture the checkpoint](MissionOutcomes.md). Inspect the result with `RTSOutcome`.

**Phase 4.6 — Actions (v0.4.6).** Launch `bash play.sh mission ReliefColumn` and enter `RTSRun ReliefColumn` to [dispatch an escort](MissionActions.md).

**Phase 4.5 — Triggers (v0.4.5).** Run `bash play.sh mission SignalGate` and enter `RTSRun SignalGate` followed by `RTSTriggers` to [inspect a delayed bonus](MissionTriggers.md).

**Phase 4.4 — Regions (v0.4.4).** Run `bash play.sh mission GateRun` and enter `RTSRun GateRun` followed by `RTSRegions` to [inspect 3D crossings](MissionRegions.md).

**Phase 4.3 — Mission objectives (v0.4.3).** Run `bash play.sh mission SupplyLine` to [complete a production chain](MissionObjectives.md) or let RushOrder expire to inspect failed prerequisites.

**Phase 4.2 — Mission variables and timers (v0.4.2).** Set [typed variables](MissionVariables.md), verify remote visibility and [step through timer expiration](MissionTimers.md).

**[Phase 4.1 — Mission initialization and player configuration](MissionRosters.md) (v0.4.1).** Play TwinBases or Frontier and [configure starting rosters](MissionRosters.md#create-a-variant).

**[Phase 4.0 — Mission framework](Phase4.md) (v0.4.0).** [Load and inspect](Missions.md) examples on Entry or [create a definition](MissionDefinitions.md).

**Phase 3.9 — Integration and UI (v0.3.9).** Workers use [delivered resources](Delivery.md) to [construct buildings](Construction.md). Factories [train soldiers](Production.md). [Health and damage](Health.md) apply to all entities. [Soldiers pursue and fire on enemies](Combat.md). [Match rules](Outcome.md) determine the winner or draw. [Practice and two-player play](Reference.md) bring the systems together in a headquarters match.

**v0.2.11, native server and client.** See [dedicated verification](Dedicated.md).

**v0.2.6, playable multiplayer prototype.** Phases 2.5.0–2.6 deliver [independent player control](Multiplayer.md). The [regression suite](Regression.md) and [packaging helper](Packaging.md) are included as development tools. See [development status](DevelopmentStatus.md) for verification results.

The numbered milestones below divide the Phase 2 multiplayer prototype into smaller increments. Tags identify releases. An implemented milestone can be tested before it is tagged. The proposed checks for future work describe how to recognize completion.

## Foundation and playable multiplayer

| Phase | Status | Dependency | Deliverable and observable result |
| --- | --- | --- | --- |
| 1.0 Foundation | Implemented | UE C++ project | The server creates a starter, checks ownership and processes removal on a fixed tick. |
| 1.5 Diagnostics | Tagged `v0.1.5` | Lifecycle events | Pause, enqueue a spawn and step once. The HUD reports the new entity and an empty queue. |
| 2.0 Spatial model | Tagged `v0.2.0` | Stable IDs and commands | [3D and horizontal queries](Spatial.md) return different hits for vertically separated entities. |
| 2.1 Camera | Included in `v0.2.3` | Spatial bounds | [Pan, zoom and orbit](Camera.md) work while the simulation is paused. |
| 2.2 Presentation | Included in `v0.2.3` | Transforms and camera | [Instanced meshes](Entities.md) follow committed transforms and disappear on expiry. |
| 2.3 Selection | Tagged `v0.2.3` | Local view and mesh bounds | [Click, drag and recall groups](Selection.md). Removed IDs disappear from every group. |
| 2.4 Movement and navigation | Tagged `v0.2.4` | Owned selection and spatial limits | A right-click order moves eligible entities over time. Test destinations, queue order, blocked routes and denied commands. |
| 2.4.1 Command scripts | Included in `v0.2.4` | Fixed clock and host diagnostics | [Run repeatable commands](Scripts.md) with tick waits and bounded loops. |
| 2.5.0 Authoritative snapshots | Included in `v0.2.6` | Stable IDs and committed events | Late clients inspect current records, changes and deletions. |
| 2.5.1 Movement synchronization | Included in `v0.2.6` | Replicated poses | Interpolate movement between updates. |
| 2.5.2 Client presentation | Included in `v0.2.6` | Client pose history | Render units and enable local selection by ownership. |
| 2.5.3 Network diagnostics | Included in `v0.2.6` | Synchronized views | Check convergence under latency and loss. |
| 2.6 Multiplayer integration | Included in `v0.2.6` | Movement and synchronized views | Two players independently command their own units on the same map. Verify ownership and state convergence under latency. |
| 2.7.0 Regression infrastructure | Included in `v0.2.6` | Portable and Unreal automation | Discover cases and run quick or full checks. |
| 2.7.1 Regression hardening | Tagged `v0.2.7` | Regression runner | Verify a fresh build, detect missing cases and retain failure evidence in [structured reports](Regression.md#read-the-report). |
| 2.7.2 Display validation | Tagged `v0.2.8` | Rendered regression runner | Check [eight viewport sizes](Display.md) and review captures. |
| 2.7.3 Performance baseline | Tagged `v0.2.9` | Rendered listen server and loopback client | Collect [performance samples](Performance.md) at 2, 64 and 256 vehicles. |
| 2.8 Standalone packaging | Tagged `v0.2.10` | Win64 Development Game | [Build and launch](Packaging.md) the game and connect a remote player using two copies of the archive executable. |

### Multiplayer follow-up

Test visibility filtering, reconnect ownership and large matches before production use. Routes remain server-side. See [multiplayer limits](Multiplayer.md).

## Proposed engineering work

The runner and packaging helper are part of `v0.2.6`. The milestone numbers below describe a possible sequence before Phase 3. They do not designate approved releases or prerequisites for gameplay development.

| Proposal | Current state | Next verification |
| --- | --- | --- |
| 2.9 Dedicated server and client | Editor and native topology tested | Run the [native suite](Dedicated.md) with a Server and Client capable engine. |
| 2.9.1 Source build and deployment | [Source workflow](Dedicated.md#phase-291-source-workflow) verified locally | Repeat on clean machines before distribution. |

## Longer-term plan

| Phase | Builds on | Intended outcome |
| --- | --- | --- |
| [3 Core RTS gameplay](Phase3.md) | Multiplayer orders, entity capabilities | A playable loop from resource gathering through construction, production, combat and defeat. |
| [4 Mission framework](Phase4.md) | Gameplay events and objectives | Designers use variables, regions, triggers and a basic mission editor to create distinct missions without C++ changes. |
| [4.11 Cross-platform compatibility](CrossPlatform.md) | Windows and macOS toolchains | Verified native builds, packages and Windows–Mac multiplayer in both directions. |
| [4.11.1 Native Linux verification](Testing.md#phase-4111-native-linux-verification) | Linux x86-64, UE 5.9 and Vulkan | Deferred until hardware is available. Verify the native editor, packaged game and regression suites. |
| [4.12 Gamepad Support](Gamepad.md) | Phase 4.11 desktop builds and existing gameplay orders | Complete all three integrated missions using a gamepad and verify mixed-input multiplayer. |
| [5 Cinematics and campaigns](Phase5.md) | Missions, camera ownership and progression | Linked missions support briefings, dialogue, branching, Sequencer and coordinated skipping. |
| [6 Advanced strategy](Phase6.md) | Gameplay rules and visibility | Different configurations exercise technology, abilities, status effects, diplomacy, fog of war, territory, AI and formations. |
| [7 Production readiness](Phase7.md) | All prior systems | Validate persistence, replay, dedicated deployment, reconnection, late join, scale, editor tooling and content checks. |
| [8 Engine presentation](Phase8.md) | Filtered views and game definitions | Reusable world presentation, interfaces and generic reference fixtures. |
| [9 Engine generalization](Phase9.md) | Shared gameplay and presentation fixtures | Independently configurable systems, game content and packaging. 9.0 establishes the baseline. |

Persistence, replay and performance affect earlier choices. Record decisions about command order, identity and snapshot formats as they arise. See [design decisions](DesignDecisions.md) for the current trade-offs.

When a milestone changes status, update the [README summary](../README.md), this table and the [changelog](../CHANGELOG.md) together. Keep acceptance results separate from planned checks.
