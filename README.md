# RTSmachine

RTSmachine is a C++ real-time strategy simulation for Unreal Engine 5.9. In the [Phase 2 multiplayer prototype](docs/Multiplayer.md), two players can select their own vehicles, issue orders and see both vehicles move. Start two PIE windows using Play As Listen Server.

The [module guide](docs/Modules.md) describes how to build the portable simulation without an Unreal include path and how the runtime starts and stops an authority world.

**[Phase 9.15 — Integration](docs/Phase9Integration.md) (v0.9.15).** Run `bash regression.sh phase9` to check compatibility with earlier games, replay and save isolation on Win64, and deterministic movement at scale. Each host produces its own evidence report.

**[Phase 10.2 — Those Infernal Fey](Games/ThoseInfernalFey/Documentation/Project.md) (v0.10.2).** After building the editor, run `bash play.sh ThoseInfernalFey` and enter `RTSRun TIFPatrol` to move the [animated Trustee](Games/ThoseInfernalFey/Documentation/Art.md). Run `bash regression.sh fey` for integration checks or `bash regression.sh fey-design` for the [design](Games/ThoseInfernalFey/Documentation/GameDesign.md) alone.

## Launch a game manifest

Run `bash play.sh manifest ReferencePair` for CinderField on Ridge or `bash play.sh manifest ReferencePair PolarField` for Patrol. See [game manifests](docs/GameManifests.md) for dependencies, configuration and hosting.

See [registries and dependencies](docs/Registries.md) for scoped game names and multiplayer compatibility. Try `bash play.sh manifest AllianceKit NorthPack.Arena Ridge`.

Run `bash play.sh manifest QuietWorkshop` to try a match without combat, abilities or AI. See [configurable systems](docs/Systems.md) for dependency rules and other examples.

Try `bash play.sh manifest ExchangeKit Markets Market15` to reserve and refund a 15-resource price. See [resource catalogs](docs/Economy.md#resource-catalogs) for the four examples and campaign carryover.

Run `bash play.sh manifest AssemblyKit` to train an armed worker from a factory that shares its weapon. See [entity composition](docs/EntityComposition.md) for the eight capability definitions.

Run `bash play.sh manifest OrderKit` to compare named orders with native commands. Follow the [orders walkthrough](docs/Orders.md) to record and verify the example.

Run `bash play.sh manifest RuleKit` and use `RTSRun RuleTrial` to see research unlock production and a worker complete the match. See [rules and conditions](docs/Rules.md).

Run `bash play.sh manifest ScenarioKit` to play SupplyLine on CrossDeck. Compare it with `bash play.sh manifest ScenarioKit ScenarioLab LongSupply` on LongDeck. See [scenario and world composition](docs/Scenarios.md) for roster and type bindings.

Run `bash play.sh manifest PlannerKit` to face an opponent that mines Crystal and trains FieldRigs. See [generalized AI](docs/GeneralizedAI.md) for the patrol alternative and profile settings.

Try the [reference games](docs/ReferenceGames.md) with `bash play.sh manifest CourierKit` or build the four Windows examples with `bash package-game.sh Courier Intercept Mill Permit`.

Run `bash package-game.sh Desk Field` on Windows to build [two independently installable games](docs/IndependentPackages.md) with separate content and player profiles.

Run `bash play.sh manifest ExtensionKit` to try the [optional conversion plugin](docs/Extensions.md). Use `RTSConvert 41` to exchange 40 Ore for 14 Water.

Run `bash play.sh manifest InterfaceKit` to try the [dynamic interface](docs/DynamicInterfaces.md). Select the Assembly Bay and use the top arrows to inspect all 15 Surveyor costs.

## Check engine boundaries

Start with the [Phase 9 plan](docs/Phase9.md) and [generalization audit](docs/GeneralizationAudit.md). From the project root, run `python -B Tests/Regression/architecture.py` for source checks or `bash regression.sh architecture` for the [complete baseline](docs/Regression.md#architecture).

## Compare the editor and packaged game

The [Phase 8 integration suite](docs/PresentationIntegration.md) compares both reference games across the editor and a Development archive. Run `bash regression.sh integration` with UE 5.9 and Pillow available.

## Try the reference games

With `UE_ROOT` configured and the editor built, run `bash play.sh menu ReferenceField`. Play Patrol or Ridge in Polar Field and Cinder Field to compare the same scenarios with different themes, HUD layouts and tactical maps. See [Reference content](docs/ReferenceContent.md).

## Preview a game in Unreal Editor

Open **Window → RTS Workspace**, search for **RidgeContrast** and select **Preview** to check the HUD and tactical map. **Test saved** launches the saved game in a separate window. See [Authoring](docs/Authoring.md) for the example definitions and controls.

## Host or join a match

Run `bash play.sh menu` on both computers and select **Multiplayer**. Choose **Host lobby** on one. Enter that computer's LAN IPv4 address and the matching port on the other, then choose **Join**. Both players select **Ready** before the leader chooses **Start match**. See [Network play](docs/MultiplayerUI.md) for local testing, observation and recovery.

## Adjust controls and readability

Press **F7** during gameplay. Choose **Comfort → Apply & save** for a slower camera, full-size command HUD, higher contrast, larger subtitles and a hidden grid. See [Settings and accessibility](docs/Settings.md) for controls, screenshots and authoring.

## Play from the tactical map

Run `bash play.sh game TacticalLab Patrol`. Select **Next**, left-click the gold diamond on the upper-right map to center the camera, then right-click it to move. Follow all three checkpoints to win. The [tactical map guide](docs/TacticalMap.md) covers both layouts, fog of war and multiplayer.

## Play with the command HUD

In `bash play.sh menu` select **Command Lab** or **Compact Lab**. In **Defense**, click **Next**, **Attack**, **Next**, **Next target**, then **Attack** to assign one guard to each raider. Protect the factory for 30 seconds. See the [HUD guide](docs/HUD.md) for screenshots, Industry and Patrol walkthroughs and profile authoring.

## Browse games

With `UE_ROOT` set, run `bash build.sh` and `bash play.sh menu`. Choose a game, select a scenario and click **Play scenario**. Use **F10** or **Library** to return. Try `bash play.sh menu Showcase` for a curated example. See the [front-end guide](docs/FrontEnd.md) for controls, screenshots and authoring.

## Try positional audio

Run `bash play.sh game AudioLab Pass` and enter `RTSRun Audio` in the game console. Listen for impacts on the left and right, a recovery sound, combat and a factory completing. Use `RTSAudio` to inspect levels and counts. The [audio guide](docs/Audio.md) covers channel settings and authoring.

## Try visual effects

Run `bash play.sh game EffectsLab`. Open the console with **~** and enter `RTSRun Effects` to pause during combat and healing. Use `RTSRun Assembly` in a fresh game to see the construction ring. The [effects guide](docs/Effects.md) includes screenshots and authoring instructions.

## Compare terrain layouts

Run `bash play.sh game TerrainLab` and enter `RTSRun Terrain` in the console. Repeat with `bash play.sh game TerrainLab Pass`. Compare how the ridge changes the route and hides the opponent in the [terrain guide](docs/Terrain.md).

## Load an authored map

Run `bash play.sh game AtlasLab` for CrossDeck or `bash play.sh game AtlasLab LongDeck` for different starting positions on the same level. Enter `RTSMap` to inspect bounds and camera home. See [Worlds and maps](docs/Worlds.md) for hosting, joining and authoring.

## See animation in action

Run `bash play.sh game FoundryLab`, then enter `RTSRun Motion` in the console. The demonstration pauses during a shot. Try `RTSAnimations 0` to inspect the same scene at rest. The [animation guide](docs/Animation.md) covers the profiles and controls.

## Try the entity catalog

Launch `bash play.sh game FoundryLab` and enter `RTSRun Workshop` in the console to inspect five example models. The [entity catalog guide](docs/EntityCatalogs.md) shows how to add a type and configure its gameplay and appearance.

## Compare game themes

Run `bash play.sh game GlacierDemo` and `bash play.sh game EmberDemo` separately. Both use BastionWatch with different worker meshes and team colors. The [theme and library guide](docs/Themes.md) explains how to create another variation without changing gameplay.

## Configure local presentation

[Phase 8](docs/Phase8.md) focuses on reusable engine systems. Set optional per-type mesh and scale overrides on a game definition. Follow the [presentation guide](docs/Presentation.md) and run `bash regression.sh presentation`. Multiplayer requires matching protocol 5 builds.

## Verify production integration

Run `bash regression.sh production` to exercise content validation, authoring, recovery, replay, a two-player match and endurance in one run. See [production integration](docs/ProductionIntegration.md) for the required evidence.

## Build a versioned package

Use `bash release.sh build v0.7.13` with UE_ROOT configured to build a local Development archive from an annotated tag. The [release engineering guide](docs/ReleaseEngineering.md) covers verification, repeatable ZIP creation, desktop smoke tests and dedicated targets.

## Launch a game

Run `bash play.sh game IronFront` for a defensive strategy match or `bash play.sh game NorthernExpedition` for a campaign. The [game definitions guide](docs/GameDefinitions.md) explains how to add another game with data assets and host the Duel entry.

## Validate content

Run `bash validate-content.sh` to check saved definitions before cooking. The [validation guide](docs/ContentValidation.md) covers the report and the **Validate all** button in RTS Workspace. Desktop and dedicated packaging scripts run the check automatically.

## Author game content

Open **Window → RTS Workspace** in Unreal Editor to create missions, campaigns and strategies, inspect linked assets and launch a test game. Follow the [workspace tutorial](docs/Editor.md) to build a campaign from a mission copy.

## Test army capacity

Run `bash regression.sh scale` to exercise up to 4,096 moving units and a separate simulated hour of orders for 1,024 workers. The [scale guide](docs/Scale.md) explains how to read timing, congestion and repeatability results. This suite runs without Unreal Engine.

## Profile simulation and rendering

Run `bash regression.sh performance` to sample a rendered host with a remote client and measure a separate movement workload. See [profiling and optimization](docs/Performance.md) for repeated comparisons and Unreal Insights scopes.

## Deploy an independent server

Follow the [Win64 deployment guide](Deployment/Deployment.md) to build, copy and operate a server without an editor on the host. Run `python server.py run` from the copied bundle and check `python server.py status` in another terminal. An automatic restart creates a fresh match.

## Configure a multiplayer match

Run `bash play.sh lobby` on the host. Use `bash play.sh join HOST` to play or `bash play.sh observe HOST` to watch. In the [match lobby](docs/Lobby.md), choose a layout, team relationship, fog settings and factions. Both commanders must ready up before the leader starts the match.

## Reserve multiplayer seats

Use `bash play.sh profile` to create a local player key. Follow [player identity and sessions](docs/PlayerSessions.md) to configure the host roster, then use `bash play.sh reserved host` and `bash play.sh reserved join HOST`. Existing launches remain guest games. Upgrade the host and clients together for protocol 5. To [reconnect](docs/Reconnection.md), repeat the reserved join command with the same profile once the server has registered the disconnect.

## Save and resume a battle

In a standalone Development game use `RTSSave Battle`, `RTSSaves` and `RTSLoad Battle`. To resume a SummitRush match after exiting, run `bash play.sh load Battle strategy SummitRush`. See [save and load](docs/SaveLoad.md) for quicksaves, autosaves, recovery and scenario requirements.

## Verify a recorded match

Run `RTSHistoryStart` in a Development game, issue orders, let several ticks complete, then use `RTSHistoryStop` and `RTSHistoryVerify`. See [command history and determinism](docs/CommandHistory.md) to save a recording, verify it in a different process and locate a divergence.

In standalone Development play, stop recording and run `RTSReplay` to [watch the battle](docs/ReplayViewer.md). Press Space to play, drag the timeline to seek and press End to return. Use `RTSReplayOpen Trial` to watch a saved history.

## Inspect the Phase 7 runtime

In a Development sandbox use `RTSVersion`, `RTSMatchInfo`, `RTSSimulationInfo` and `RTSStateHash` to inspect a session. Run `RTSSnapshotCheck` to verify an in-memory [simulation snapshot](docs/Serialization.md) without changing the game. See [runtime contracts](docs/Runtime.md) and the [Phase 7 roadmap](docs/Phase7.md).

## Compare two victory rules

Play **SummitRush** to contest Ridge or **SummitSiege** to defend your headquarters against the same Marshal opening. Use `RTSBalance SummitRush` in a Development console to measure an isolated match. See [strategy integration and balancing](docs/StrategyIntegration.md).

## Browse and author strategies

Open **Strategies** in the standalone sandbox with a click, **F6** or Xbox **View**. Pick **BastionWatch** for AI practice or **CrownCrossing** to host a hill match. Use **Window → RTS Strategy Authoring** in Unreal Editor to create and test your own matchups. See the [strategy guide](docs/StrategyAuthoring.md).

## Choose a game mode

Run `bash play.sh strategy RidgeCrown` to capture and hold the center, `FortressDuel` for headquarters destruction or `LastForce` for complete elimination. See [game modes](docs/GameModes.md) for console demonstrations and multiplayer setup.

## Play against the AI

Play against [strategic AI](docs/StrategicAI.md) with `bash play.sh strategy FirstStrike` or `bash play.sh strategy TwinSpear`. East gathers, researches, expands and trains an assault force. Defend your headquarters.

Launch `bash play.sh strategy GuardPost` with the editor built and `UE_ROOT` set. East automatically guards the approach. Enter `RTSRun GuardPost` after deployment for a short demonstration. See [AI framework](docs/AIFramework.md) for patrols, profile authoring and diagnostics.

## Try formations

Launch `bash play.sh strategy LinePass` with the editor built and `UE_ROOT` configured. Enter `RTSRun LinePass` after deployment. Watch three workers narrow through the opening and reform. See [Formations](docs/Formations.md) for the wedge example and manual controls.

## Try ground and air navigation

Run `bash play.sh strategy SkyPass` with the editor built and `UE_ROOT` set, then enter `RTSRun SkyPass` in the console. Compare the ground detour with the direct flight. Try [StormFront](docs/Navigation.md) to reverse the obstacle layers and see a worker avoid traffic.

## Try territory control

Run `bash play.sh strategy RidgeControl` with the editor built and `UE_ROOT` set. After deployment enter `RTSRun RidgeControl` in the console. Watch the central ridge change hands and earn Metal. See [Territory control](docs/Territory.md) for TwinWells, contest rules and authoring.

## Try intelligence and networking

With UE_ROOT configured and the editor built, run `bash play.sh strategy SilentWatch`. Enter `RTSRun SilentWatch` after deployment. Inspect live rows and last sightings with `RTSIntelligence`. See [Intelligence](docs/Intelligence.md) for the two-player test and the FieldReports variant.

## Try visibility and fog of war

With UE_ROOT configured and the editor built, run `bash play.sh strategy ScoutWatch`. After deployment, enter `RTSRun ScoutWatch` and watch the sight map. See [Visibility](docs/Visibility.md) for a manual walkthrough, HighPass and allied vision.

## Try diplomacy and teams

Run `bash play.sh strategy TreatyTrials` with UE_ROOT configured and the editor built. After deployment enter `RTSRun TreatyTrials` to test neutrality, allied protection and a shared victory. See [Diplomacy](docs/Diplomacy.md) for two-player commands and team definitions.

## Try timed status effects

With UE_ROOT set and the editor built, run `bash play.sh strategy StatusTrials`. After deployment, enter `RTSRun StatusTrials` in the console. The [status guide](docs/StatusEffects.md) covers stacking, healing, protection and cleansing.

## Try active and passive abilities

With UE_ROOT set and the editor built, run `bash play.sh strategy AbilityTrials`. After deployment, enter `RTSRun AbilityTrials` in the console to try ranged damage, automatic recovery and worker healing. See [Abilities](docs/Abilities.md) for manual controls and asset authoring.

## Upgrade your soldiers

With UE_ROOT set and the editor built, launch `bash play.sh strategy FieldTrials`. Enter `RTSRun FieldTrials` in the console on a fresh map. See the [upgrade guide](docs/Upgrades.md) for stacking rules, manual commands and example assets.

## Research a unit

With UE_ROOT set and the editor target built, run `bash play.sh strategy ArmsRace`. Open the console and enter `RTSRun ArmsRace` on a fresh practice map. The [research guide](docs/Research.md) explains the two technologies, costs and manual commands.

## Try a faction matchup

Set `UE_ROOT`, build with `bash build.sh` and run `bash play.sh strategy BorderClash`. West plays Fey against passive Infernal units. For multiplayer run `bash play.sh host-strategy BorderClash` and join with `bash play.sh join`. See the [faction guide](docs/Factions.md) and [Phase 6 roadmap](docs/Phase6.md).

## Start a campaign

With `UE_ROOT` configured, run `bash build.sh` and `bash play.sh campaign NorthernFront`. Open the console, enter `RTSRun IndustrialExpansion` and wait for victory. Use `RTSCampaignNext` to play HoldTheLine. Try `bash play.sh campaign ForkedPass` for a route that changes when you miss a deadline. See the [campaign examples](docs/Campaigns.md) and [Phase 5 roadmap](docs/Phase5.md).

## Play a complete multiplayer campaign

Run `bash play.sh host-campaign SignalChain` and join from a second terminal with `bash play.sh join`. Follow the [campaign walkthrough](docs/CampaignIntegration.md) to test all three openings and travel through the ford to the ridge. For a solo checkpoint and alternate routes, launch `bash play.sh campaign PassageOfDawn`.

## Author a campaign

Open **Window → RTS Campaign Authoring** in Unreal Editor. Select ConvoyRoad, click **Validate & Preview** and inspect the two routes. Follow the [authoring guide](docs/CampaignAuthoring.md) to duplicate and play it.

## Watch an opening together

Run `bash play.sh host-campaign SharedApproach` and launch `bash play.sh join 127.0.0.1` in another terminal. Press Space on both peers to skip. See [multiplayer cinematics](docs/MultiplayerCinematics.md).

## Choose a campaign route

Run `bash play.sh campaign Crossroads`, press Enter and use `RTSRun FinalStand` to capture the checkpoint. Choose a route with Up or Down, confirm with Enter, then press Enter again to travel. See [campaign decisions](docs/CampaignDecisions.md).

## Try a mission briefing

Run `bash play.sh campaign FrontierOrders`. Press Enter to begin and move the scout to the checkpoint or run `RTSRun FinalStand`. Read the result and press Enter to continue. See [both routes and the multiplayer example](docs/Briefings.md).

## Try dialogue and subtitles

Run `bash play.sh campaign CheckpointRadio`. Watch the Scout and Command exchange, then enter `RTSCinematicPlay` to replay. Use `RTSSubtitles` to toggle the text. See [dialogue and subtitles](docs/Dialogue.md).

## Try Unreal Sequencer

Run `bash play.sh campaign HighApproach` for a six-second camera move. Try `bash play.sh campaign SafeLanding` to see recovery when the sequence is unavailable. See [Sequencer integration](docs/Sequencer.md).

## Play a cinematic sequence

Run `bash play.sh campaign SignalHeights` for a three-shot opening. Use `RTSCinematicPlay` to replay or `RTSCinematicCancel` to return early. See the [cinematic runtime guide](docs/CinematicRuntime.md).

## Try a cinematic opening

Run `bash play.sh campaign Ridgeline`. The camera frames the checkpoint for four seconds. Press Space or Xbox A to return early. See [cinematic cameras](docs/CinematicCameras.md).

## Carry resources between missions

Try `bash play.sh campaign SupplyConvoy` for standalone carryover or `bash play.sh host-campaign BorderRelay` for two-player travel. See the [transition walkthroughs](docs/MissionTransitions.md).

## Resume a campaign

Use `RTSCampaignSave Trail` in a standalone campaign and run `bash play.sh resume Trail` after exiting. Use `bash play.sh resume Auto` for the latest automatic checkpoint. See [save slots and recovery](docs/CampaignPersistence.md).

## Load a mission

Start a full base with `bash play.sh mission Frontier` or a two-player match with `bash play.sh host-mission TwinBases` and `bash play.sh join`. The [roster guide](docs/MissionRosters.md) covers camera focus, human and passive players, units, deposits and starting balances.

After building with `UE_ROOT` configured, run `bash play.sh mission FieldSurvey` for one worker or `bash play.sh host-mission BorderPatrol` and `bash play.sh join` for two vehicles. See [missions](docs/Missions.md), [definition fields](docs/MissionDefinitions.md) and the [Phase 4 roadmap](docs/Phase4.md).

## Play the reference match

Set `UE_ROOT` to your UE 5.9 installation and run `bash build.sh`. Start `bash play.sh practice` for a passive opponent, or run `bash play.sh host` and `bash play.sh join` in separate shells for two players. See the [match walkthrough](docs/Reference.md) for packaged play, controls and examples.

## Development status

**[Phase 4.12 — Gamepad Support](docs/Gamepad.md) (unreleased).** Launch a standalone Development game without arguments and press Menu / Options for missions and controller settings. Physical device checks remain open.

**[Phase 4.11 — Cross-platform Compatibility](docs/CrossPlatform.md) (v0.4.11).** Verified on Windows x64 and macOS (Apple silicon). Native builds, packaging, regression suites and Windows–Mac multiplayer passed with each platform hosting.

**[Phase 4.11.1 — Native Linux verification](docs/Testing.md#phase-4111-native-linux-verification) (deferred).** Linux build scripts and portable CI checks remain available. Native Unreal testing will resume when a suitable Linux machine is available.

**Phase 4.10 — Mission integration (v0.4.10).** [Play three missions](docs/MissionIntegration.md) covering economic expansion, timed defense and ordered checkpoints. Try `bash play.sh mission HoldTheLine` and enter `RTSRun HoldTheLine` promptly.

**Phase 4.9 — Mission authoring (v0.4.9).** Open **Window → RTS Mission Authoring** to [create and test a mission](docs/MissionAuthoring.md). Try `bash play.sh mission FoundryLesson` for the saved example.

**Phase 4.8 — UI and networking (v0.4.8).** Launch `bash play.sh mission Waypoints` and run `RTSRun SupplyLine` to follow [objective markers and progress](docs/MissionView.md). Press **O** to cycle the panel.

**Phase 4.7 — Mission outcomes (v0.4.7).** Launch `bash play.sh mission FinalStand` and enter `RTSRun FinalStand` to [capture the checkpoint](docs/MissionOutcomes.md). Inspect the result with `RTSOutcome`.

**Phase 4.6 — Actions (v0.4.6).** Launch `bash play.sh mission ReliefColumn` and enter `RTSRun ReliefColumn` to [dispatch an escort](docs/MissionActions.md).

**Phase 4.5 — Triggers (v0.4.5).** Run `bash play.sh mission SignalGate` and enter `RTSRun SignalGate` followed by `RTSTriggers` to [inspect a delayed bonus](docs/MissionTriggers.md).

**Phase 4.4 — Regions (v0.4.4).** Run `bash play.sh mission GateRun` and enter `RTSRun GateRun` followed by `RTSRegions` to [inspect 3D crossings](docs/MissionRegions.md).

**Phase 4.3 — Mission objectives (v0.4.3).** Run `bash play.sh mission SupplyLine` to [complete a production chain](docs/MissionObjectives.md) or let RushOrder expire to inspect failed prerequisites.

**Phase 4.2 — Mission variables and timers (v0.4.2).** Try `bash play.sh mission WatchPost` to inspect [typed values](docs/MissionVariables.md) and [step a countdown](docs/MissionTimers.md). Use SignalRelay to test two-player visibility.

**Phase 4.1 — Mission initialization and player configuration (v0.4.1).** Configure and validate entire starting bases in Unreal Data Assets.

**Phase 4.0 — Mission definitions and runtime foundation (v0.4.0).** Load versioned Unreal assets and validate the map, roster and starter types on the server.

**Phase 3.9 — Integration and UI (v0.3.9).** The [command panel](docs/Reference.md) connects harvesting, construction, unit production and combat through the final headquarters result. The default sandbox remains available.

**Phase 3.8 — Defeat and match outcome (unreleased).** Try `RTSRun Victory` or `RTSRun Draw` in separate fresh games. See [match rules and automatic start](docs/Outcome.md).

**Phase 3.7 — Basic combat (unreleased).** Try `RTSRun Combat` or `RTSRun CeaseFire` in separate fresh matches. See [orders, pursuit and firing rules](docs/Combat.md).

**Phase 3.6 — Health and damage (unreleased).** Try `RTSRun Health` or `RTSRun FactoryLoss` in fresh Development matches. See [health, healing and destruction](docs/Health.md).

**Phase 3.5 — Unit production (unreleased).** Try `RTSRun Produce` or `RTSRun BlockedExit` in separate fresh matches. See [factory controls, refunds and rally points](docs/Production.md).

**Phase 3.4 — Construction (unreleased).** Try `RTSRun Construct` in a fresh match or use [placement controls](docs/Construction.md). The Factory example gathers enough Metal before construction.

**Phase 3.3 — Storage and delivery (unreleased).** Run `RTSRun Delivery` in a fresh default match to collect 125 Metal in three trips. See the [delivery guide](docs/Delivery.md) for manual unloading and multiplayer setup.

**Phase 3.2 — Resource harvesting (unreleased).** Run `RTSRun Harvest` in a fresh default match to watch a worker collect 50 Metal. See [harvesting controls and cargo](docs/Harvesting.md).

**Phase 3.1 — Resources and economy (unreleased).** Inspect your balance with `RTSResources`. Try the [two-purchase example](docs/Economy.md#try-a-double-purchase) to see how reservations and refunds work.

**Phase 3.0 — Capabilities and attributes (unreleased).** Try `RTSType 3`, `RTSType 4` and `RTSType 5` in the console. See [worker, factory and soldier examples](docs/Capabilities.md).

**v0.2.11 — Source build and native deployment.** See the [UE 5.9 source workflow](docs/Dedicated.md#phase-291-source-workflow).

**Phase 2.9 — Dedicated server and client.** Run `bash regression.sh dedicated-editor` to exercise two remote players. [Separate binaries](docs/Dedicated.md) require Server and Client support in the engine.

**v0.2.10 — Standalone packaging (Phase 2.8).** Run `bash regression.sh package` to build and test the [Windows game](docs/Packaging.md). Start `.out/Packages/Windows/RTSmachine.exe` and keep the whole Windows directory together.

**v0.2.9 — Performance baseline (Phase 2.7.3).** Run `bash regression.sh performance` to [measure a listen server](docs/Performance.md) at 2, 64 and 256 vehicles.

**v0.2.8 — Display validation (Phase 2.7.2).** The [display matrix](docs/Display.md) exercises eight rendered viewport sizes from 720p through 4K and ultrawide. Run it with `bash regression.sh full`.

**v0.2.7 — Regression framework hardening.** The [runner](docs/Regression.md) checks dependencies, limits stage runtime and saves logs, artifacts and JSON results for each run.

**v0.2.6 — Playable multiplayer prototype.** This version includes the [regression suite](docs/Regression.md) and a [Windows packaging helper](docs/Packaging.md).

| Milestone | Status | What you can try |
| --- | --- | --- |
| 1.0–1.5 Foundation and diagnostics | Implemented through `v0.1.5` | [Pause and step the simulation](docs/Diagnostics.md) |
| 2.0 Spatial simulation | Tagged `v0.2.0` | [Compare sphere and horizontal queries](docs/Spatial.md) |
| 2.1–2.2 Camera and presentation | Included in `v0.2.3` | [Move the camera](docs/Camera.md) and [inspect entities](docs/Entities.md) |
| 2.3 Entity selection | Tagged `v0.2.3` | [Select units and store groups](docs/Selection.md) |
| 2.4 Movement and navigation | Tagged `v0.2.4` | [Queue and stop movement](docs/Movement.md) |
| 2.4.1 Command scripts | Included in `v0.2.4` | [Run batches with waits and repeats](docs/Scripts.md) |
| 2.5.0 Replication | Included in `v0.2.6` | [Compare host and client snapshots](docs/Snapshots.md) |
| 2.5.1–2.6 Multiplayer | Included in `v0.2.6` | [Issue independent orders and compare views](docs/Multiplayer.md) |

See [development status](docs/DevelopmentStatus.md) for verification results and open work, the [full roadmap](docs/Roadmap.md) for dependencies and later phases or the [changelog](CHANGELOG.md) for release history.

## Find your way around

- **Play** — [Keyboard, mouse and console reference](docs/Controls.md)
- **Develop** — [Architecture diagram](docs/Architecture.md) · [Design decisions](docs/DesignDecisions.md)
- **Verify a change** — [Contributing](CONTRIBUTING.md) · [Regression checklist](docs/Testing.md)
- **Plan** — [Phase 3 proposal](docs/Phase3.md) · [Display targets](docs/Display.md)
- **Release** — [Release process](docs/ReleaseProcess.md) · [Windows packaging](docs/Packaging.md)

## Build on Linux

Native Linux builds are unverified. The [desktop build guide](docs/CrossPlatform.md) describes the planned Phase 4.11.1 setup and tests. Use `bash build.sh` for the editor and `bash package.sh` for a standalone Development archive.

## Build on macOS

Follow the [macOS setup and packaging guide](docs/macOS.md) for Xcode selection, the UE 5.9 Mac editor build and a standalone app launch check.

## Build on Windows

Use Unreal Engine 5.9, Visual Studio 2022 C++ build tools, a Windows SDK and Git Bash. The validated editor build used MSVC 14.44 and Windows SDK 10.0.26100.0. The game and editor targets use V8 build settings and UE 5.9 include order.

1. Close the editor and running game instances so Live Coding releases the binaries.
2. From the repository root in Git Bash, set the engine path to the directory containing `Engine`. Adjust the example for your installation.

```bash
export UE_ROOT="$HOME/Epic Games/UE_5.9"
bash build.sh
```

3. Look for `Result: Succeeded` or an up-to-date target. Open `RTSmachine.uproject` with UE 5.9. The build produces editor modules. Launching the project is a separate step.

Use the same `UE_ROOT` for `bash build.sh` and `bash play.sh ThoseInfernalFey`. The scripts check editor module build IDs, including both project plugins. If you see a mismatch, follow [Switching Unreal installations](docs/CrossPlatform.md#switching-unreal-installations). A source checkout and a Launcher installation can both report UE 5.9 and still require different binaries.

For the standalone C++17 tests, run `bash check.sh` from a shell with a compiler on PATH. With MSVC, start Git Bash from an x64 Visual Studio developer prompt. See the [shared desktop checks](docs/CrossPlatform.md#automated-verification) for other platforms.

## Regression and packaging

The runner requires Python 3.9+ with no additional packages. Run `bash regression.sh selftest` to check the framework, `bash regression.sh quick` during development or `bash regression.sh full --rebuild` on Windows for a fresh editor build and multiplayer coverage. The [regression guide](docs/Regression.md) explains how to add cases and read reports. To run outside the editor, see [Windows packaging and server targets](docs/Packaging.md).

## First session

Choose one player in Standalone mode and press Play. The default game mode queues a starter entity. After the first simulation tick, look for **Active 1** and a **Created** event. Open the in-game console with the tilde key and enter each command separately.

```text
RTSPause
RTSSpawnAt 2 240 420 0
RTSStep
```

A beacon should appear beside the starter. Use `RTSVisuals` to inspect mesh counts and `RTSStats` to list IDs under `LogRTS`. Try selecting both while paused. Enter `RTSResume` to continue. The beacon expires after 40 simulation ticks, about two seconds at the default rate. The starter remains.

## Move the camera

Click the game viewport and close the console. Use WASD to pan, Q/E to orbit and the mouse wheel to zoom. Home resets the view. Try `RTSFocus 500 300 100` and `RTSCamera` in the console. The grid moves independently of simulation time. See [camera and input](docs/Camera.md) for the full controls.

## Select units

Click the vehicle to see a gold ring. Drag around multiple units or Shift-click to toggle one. Store a group with Ctrl+1 and recall it with 1. F centers the camera and C clears the selection. See the [three-entity walkthrough](docs/Selection.md).

## Move a selection

With the console closed, select the vehicle and right-click an open spot on the grid. Shift-right-click to append another destination. Press X to stop. If paused, use `RTSStep` to process an order or `RTSResume` to watch continuous travel. See [movement and navigation](docs/Movement.md) for the obstacle demo and 3D orders.

## Inspect the starter

Enter `RTSPosition 1` to inspect the starter and `RTSBounds` to see world limits. Try the [vertical separation test](docs/Spatial.md) to compare sphere and XY searches.

## Before extending the engine

Run the [regression checks](docs/Testing.md). Keep authoritative state changes in the model and UI code in the HUD. Use the two-process tests to verify replication and independent control.
