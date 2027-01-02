# Change history

## Unreleased

### Phase 7.8 — Dedicated Server Deployment

- Package a [Win64 server bundle](Deployment/Deployment.md) with payload verification, guest or reserved configuration and a local supervisor.
- Report game-thread health, request orderly shutdown and recover unexpected exits with a bounded number of fresh matches.
- Add framework checks, native two-client deployment regression and a clean-host checklist.

### Phase 4.12 — Gamepad Support

- Add [gamepad controls](docs/Gamepad.md), Xbox and PlayStation prompts, button swaps and saved camera and selection settings.
- Add a targeting reticle, group selection, contextual orders, a radial command menu and standalone mission navigation.
- Test controller input in the model, editor, packaged missions and dedicated multiplayer sessions.

## v0.10.2

- Replace the Proving Ground cylinder with the [Trustee](Games/ThoseInfernalFey/Documentation/Art.md). Include the geometry source, editor import, painted mesh and rigid animation profile.
- Support an optional `TeamColor` material slot and test player colors, silhouette, movement and content isolation in Win64 editor and packaged runs.

## v0.10.1.1

- Check editor module build IDs before launching and after building. Document engine switching and recovery.

## v0.10.1

- Launch the [Those Infernal Fey Proving Ground](Games/ThoseInfernalFey/Documentation/Project.md) with a dedicated profile, standalone manifest, starter catalog and Trustee patrol.
- Add a Win64 independent package and `bash regression.sh fey` to check content boundaries, editor and package parity, same-slot saves and rejection of foreign histories and saves.
- Exclude standalone-only manifest roots from the 20 automatic multiplayer login offers.

## v0.10.0

### Those Infernal Fey — game design foundation

- Record Trustee and Shade construction and repair, automatic Brazier refinement and Fairy Ring purchases of up to five visual Pixies.
- Add [opening dependencies, decisions and the engine audit](Games/ThoseInfernalFey/Documentation/GameDesign.md).
- Add `bash regression.sh fey-design` to test both factions, the eleven Fey profiles, purchase bounds and technology progression before runtime integration.

## v0.9.15

### Phase 9.15 — Integration

- Add the [Track A integration suite](docs/Phase9Integration.md) and a native report for compatibility, package contents and repeatable simulation checkpoints.
- Exercise four foreign save and replay pairs in isolated Windows profiles. Compare the four configurations in the shared library on other desktop hosts.
- Support the stock macOS Bash compiler invocation for movement benchmarks. Keep simulated controller selection and confirmation in one frame when a test window loses focus.
- Retry Windows test directory cleanup while handles close. Preserve directory identity checks and existing firewall rules.

## v0.9.14

### Phase 9.14 — Reference Games

- Add Courier, Intercept and Rolling Mill as independently packaged examples of movement, AI combat and industrial production.
- Document [a fourth configuration](docs/ReferenceGames.md) that packages RuleKit with its research trial.
- Check launch scopes, script outcomes, isolated contents and editor versus packaged simulation hashes.

## v0.9.13

### Phase 9.13 — Independent Packages

- Resolve manifest imports, logical IDs and Unreal references into per-game cook plans.
- Build [Desk and Field](docs/IndependentPackages.md) with dedicated launch defaults and isolated RTS data.
- Compare archived assets and scripts with the plan and verify same-name saves, histories and audio settings across restarts.

## v0.9.12

### Phase 9.12 — Extensions

- Register trusted, versioned conversion providers and validate catalog recipes before play.
- Settle exchanges on the authority and preserve rates in saves, history and compatibility checks.
- Raise the automatic registry offer to 20 roots so clients can advertise all 17 installed manifests.
- Add [ExtensionKit](docs/Extensions.md), the optional RTSExchange plugin and enabled and disabled regression cases.

## v0.9.11

### Phase 9.11 — Dynamic Interfaces

- Add configurable command captions and explanations, catalog-aware building selection and paged balances and prices.
- Share command slots between mouse and controller input and reject unavailable actions.
- Add [InterfaceKit](docs/DynamicInterfaces.md), Ledger, three example entries and automated interface checks.

## v0.9.10

### Phase 9.10 — Generalized AI

- Assign a tactical or strategic AI profile to the second seat in a two-player headquarters scenario.
- Discover capabilities, prices and visible deposits from the catalog. Check research and production rules and use the authority command queue.
- Add [PlannerKit](docs/GeneralizedAI.md), two AI profiles, CrystalFleet, a demonstration script and save and restore comparisons across targets.

## v0.9.9

### Phase 9.9 — Scenario and World Composition

- Bind schema 2 missions to named map starts and catalog entities, including passive seats, camera homes and relative placements.
- Validate the composed roster in a temporary simulation and include resolved content in manifest compatibility checks.
- Add [ScenarioKit](docs/Scenarios.md), four example entries, portable and Unreal tests, and editor/package comparisons across save and load.

## v0.9.8

- Evaluate bounded, named conditions for production, research and victory in entity catalogs.
- Include rules in registry compatibility, saves, state hashes and replay. Preserve existing schemas for catalogs without rules.
- Add RuleKit, the RuleTrial script, authoring instructions, validation tests and editor and package comparisons.

## v0.9.7

- Share target and capability rules across gameplay orders, controller requests and command panel checks.
- Bind 12 actions by catalog-local ID, validate building references and include bindings in manifest compatibility.
- Add OrderKit, a packaged FieldOrders script, replay comparisons, automated validation and an authoring guide.

## v0.9.6

- Compose catalog entities from reusable capability assets and link products by entity reference. Keep flat definitions and reference gameplay available.
- Validate capability combinations, discover links in RTS Workspace and include resolved composition in manifest compatibility checks.
- Add AssemblyKit, portable production tests, Unreal validation and paired editor and packaged save checks.

## v0.9.5

### Phase 9.5 — Resources and Economy

- Support catalog-specific prices for shared entities, include effective prices and resource metadata in manifest compatibility checks and wrap the sandbox balance display across rows.
- Add keyed campaign grants, bounded checkpoint migration and extended simulation archives for additional resources.
- Add [ExchangeKit and ReserveRoute](docs/Economy.md#resource-catalogs) with automated checks of reservations, refunds, private updates, restoration and travel.

## v0.9.4

### Phase 9.4 — Configurable Systems

- Add manifest settings for combat, abilities and AI with dependency validation and authoritative command checks.
- Preserve system choices through multiplayer admission, simulation snapshots, saves and replay. Keep legacy all-enabled encodings.
- Add QuietWorkshop, ManualDefense and BasicBattle with [authoring guidance](docs/Systems.md), portable tests and editor and packaged checks.

## v0.9.3

### Phase 9.3 — Registries and Dependencies

- Resolve qualified game names across versioned imports and reject conflicting local bindings.
- Compare registry fingerprints during multiplayer admission while keeping direct game launches compatible.
- Add NorthPack, SouthPack and AllianceKit, [authoring instructions](docs/Registries.md) and automated editor, network and package checks.

## v0.9.2

### Phase 9.2 — Game Manifests and Configuration

- Add [versioned manifests](docs/GameManifests.md) with default selection, runtime compatibility and minimum dependency revisions.
- Integrate manifest launches with authority setup, map travel, editor validation, saved preview and cooking.
- Add three example assets and test invalid configurations, editor and packaged launches and legacy controls.

## v0.9.1

### Phase 9.1 — Modular Engine Architecture

- Extract the portable model, rules and persistence headers into [RTSCoreSimulation](docs/Modules.md). Preserve Unreal consumer include names.
- Separate runtime version registration from match startup. Gate authority snapshots, ticking and admission on explicit lifecycle transitions.
- Compile an isolated C++17 authority test, check module dependencies and exercise dedicated startup and local world travel.

## v0.9.0

### Phase 9.0 — Architecture Audit and Generalization Foundation

- Document [engine ownership](docs/EngineArchitecture.md), portable dependencies and the [migration plan](docs/GeneralizationAudit.md).
- Check module roles, portable includes, cycles, source version declarations and the Phase 8 Ridge hashes.
- Refresh filtered mission views before text notices and verify the active checkpoint at local delivery.
- Compare Patrol timing with and without screenshots on both editor and packaged targets.

## v0.8.15

### Phase 8.15 — Integration

- Exercise Polar Field and Cinder Field in editor games and a native Development archive with the [integration suite](docs/PresentationIntegration.md).
- Check HUD and tactical map colors, Patrol orders and victories, and Ridge simulation hashes. Record HUD frame intervals and paired comparisons in JSON.
- Include the Effects script in Development game packages and add regression tests for missing or inconsistent evidence.

## v0.8.14

### Phase 8.14 — Reference Content and Validation

- Add the [ReferenceField menu](docs/ReferenceContent.md) with PolarField and CinderField, two standalone examples sharing Patrol and Ridge.
- Check for accidental changes to the scenarios, themes and interface bindings in editor automation.
- Exercise menu travel, compare scripted simulation hashes at two ticks and complete both rendered Patrol missions through the tactical map.

## v0.8.13

### Phase 8.13 — Authoring

- Add [RTS Workspace previews](docs/Authoring.md) for draft assets and inspect map coordinates and command slots with the runtime layout.
- Validate linked definitions before launching a saved game with its own user directory.
- Include PatrolWide and RidgeContrast, test both launches and capture ten rendered previews.

## v0.8.12

### Phase 8.12 — Multiplayer Interface

- Add [Network play](docs/MultiplayerUI.md) to the library with direct IPv4 hosting, joining, observing and retry.
- Provide Open arena and Hidden crossing presets for the existing two-player headquarters lobby.
- Confirm online exits without pausing play and return disconnected clients to the connection screen.
- Test endpoint validation, preset discovery, a two-process match, matching outcomes and retry into another lobby.

## v0.8.11

### Phase 8.11 — Settings and Accessibility

- Add a [settings panel](docs/Settings.md) with keyboard, mouse and controller navigation, draft changes and local persistence.
- Provide Standard and Comfort data assets, high-contrast map symbols, HUD sizing, camera controls and adjustable subtitles.
- Add asset validation, portable tests, four-process settings regression and a packaged game check.

## v0.8.10

### Phase 8.10 — Tactical Map

- Add an optional [tactical map](docs/TacticalMap.md) with visible units, last-known contacts, fog, active objectives and camera heading.
- Support camera focus, movement queues and rally points through the command HUD.
- Add Tactical Lab and Survey Lab, asset validation, coordinate tests, rendered mission and multiplayer coverage.

## v0.8.9

### Phase 8.9 — HUD

- Add an optional [command HUD](docs/HUD.md) with selection, visible targets, resource balances, objective progress, placement previews and match results.
- Route contextual actions through existing orders and check for changed selections, targets and production queues before submitting.
- Include Field Orders and Compact Orders, two example games, workspace links, portable and Unreal tests and rendered mission playthroughs.

## v0.8.8

### Phase 8.8 — Front End

- Browse standalone games and scenarios through the [Library and Showcase menus](docs/FrontEnd.md) using mouse, keyboard or controller.
- Launch through the existing game resolver. Pause to confirm leaving, resume or return to the selected scenario.
- Add front-end definitions, workspace links, cook settings and tests covering discovery, validation, navigation, restart and return.

## v0.8.7

### Phase 8.7 — Audio

- Add [AudioLab](docs/Audio.md), four original mono sound effects and a timed listening demo.
- Route positional cues from visible changes and save local master and channel levels and mute choices.
- Validate game bindings and test stereo output, replay cleanup, simulation hashes and multiplayer visibility.

## v0.8.6

### Phase 8.6 — Effects

- Add [visual effect definitions](docs/Effects.md) for fire, damage, healing and completed construction to game presentation profiles.
- Use permitted local reports, clear bursts on sight loss and keep live and replay controls independent.
- Add EffectsLab, four example assets, two scripts, editor validation and automated rendering, multiplayer and state hash checks.

## v0.8.5

### Phase 8.5 — Terrain

- Add optional [height grids](docs/Terrain.md) to catalog maps. Use the same triangles for rendering, cursor picking, movement, construction and sight.
- Include terrain in snapshots and content checks while preserving existing maps and archives.
- Add TerrainLab, Ridge and Pass, two terrain profiles, a command script, editor validation and regression coverage.

## v0.8.4

### Phase 8.4 — Worlds and Maps

- Load [authored levels and layouts](docs/Worlds.md) from catalog game entries. Apply bounds and seat-specific starts and camera positions.
- Validate content and workspace links. Check the layout ID when restoring saves, verifying command history and opening replays.
- Add AtlasLab, RelayWorld, RelayDeck, CrossDeck and LongDeck, a demonstration script and automated standalone, multiplayer and packaged launch checks.

## v0.8.3

### Phase 8.3 — Animation

- Add [animation profiles](docs/Animation.md) for catalog models, with looping activity and interruptible recoil and impact clips.
- Keep animation local to each presenter, preserve selection bounds and reset transient motion on seeks and removal.
- Add ScoutMotion, FactoryMotion, the Motion script, workspace validation and paired combat regression tests.

## v0.8.2

### Phase 8.2 — Entity Definitions and Visual Models

- Select an [entity catalog](docs/EntityCatalogs.md) from a game entry. Configure attributes, prices, products, starts and static models in reusable assets.
- Inspect names and descriptions with `RTSType`, follow workspace references and validate content before launch.
- Add FoundryLab, five example types, the Workshop script and regression checks for rendering, production, replay and persistence.

## v0.8.1

### Phase 8.1 — Game Themes and Asset Libraries

- Add reusable [themes and typed libraries](docs/Themes.md), team colors, per-type mesh settings and game overrides.
- Connect games, themes and libraries in RTS Workspace and check missing, mismatched and private assets during validation.
- Add GlacierDemo and EmberDemo, a shared BasicForms library, Unreal tests, simulation hash comparisons and packaged launch checks.

## v0.8.0

### Phase 8.0 — Presentation Architecture

- Add [game presentation profiles](docs/Presentation.md), world-scoped async mesh caching and separate local view events for live and replay presenters.
- Replicate the game ID using network protocol 5. Preserve simulation archives and history formats.
- Add a focused presentation regression suite and a generic authoring example.

## v0.7.15

### Phase 7.15 — Production Integration

- Add a [production regression suite](docs/ProductionIntegration.md) covering the editor build, saved content, authoring, multiplayer and endurance.
- Compare uninterrupted gameplay with a corrupted save, backup recovery and recorded input replay in three isolated game processes.
- Check the run plan, project fingerprint, peer outcomes and scale evidence before producing a combined report.

## v0.7.14

### Phase 7.14 — Release Engineering

- Build desktop or dedicated Development packages from an annotated tag in a clean export.
- Produce [versioned archives](docs/ReleaseEngineering.md) with a manifest, per-file checksums and an archive digest. Verify repeatability from the same staged payload and preserve existing releases.
- Add isolated release tests and a desktop smoke check that extracts the archive and runs both example games.

## v0.7.13

### Phase 7.13 — Game Definitions

- Add [game definitions](docs/GameDefinitions.md) with named entries and standalone or hosted launches for strategies, campaigns and missions.
- Ship IronFront and NorthernExpedition. Add game selection to play.sh and Development console commands for listing and launching games.
- Include games in workspace navigation, content validation and cooking. Test selection, access policy, runtime launches and packaged defaults.

## v0.7.12

### Phase 7.12 — Content Validation

- Add [project-wide validation](docs/ContentValidation.md) in RTS Workspace and a headless Unreal commandlet with a saved report.
- Check AI research dependencies, asset locations, cook coverage and gameplay rules. Keep optional sequence fallback available.
- Stop desktop and dedicated packaging on validation failure. Exercise invalid content in isolation and test that failed checks prevent cooking.

## v0.7.11

### Phase 7.11 — Advanced Editor Tools

- Combine mission, campaign and strategy authoring in [RTS Workspace](docs/Editor.md) with searchable definitions, forward and reverse links and supporting asset editing.
- Check saved dependencies before campaign and strategy playtests, including launches from the original tabs.
- Require the EditorTools automation test in the regression suite.

## v0.7.10

### Phase 7.10 — Large-Scale Simulation

- Replace the single-axis traffic index with a temporary XY grid. Preserve altitude, owner and entity priority checks during each move.
- Add the [scale regression](docs/Scale.md) for stationary units, marches, packed rows, contested arrivals and a simulated hour of continuous movement.
- Exercise full command queues, restore across cell boundaries and move two opposing armies in Unreal automation.

## v0.7.9

### Phase 7.9 — Profiling and Optimization

- Index nearby traffic during large movement orders and preserve deterministic blocker selection and same-tick movement.
- Add Unreal Insights CPU scopes, advance-time percentiles and [repeated performance comparisons](docs/Performance.md).
- Test indexed and linear routes side by side and verify the movement workload and comparison reports.

## v0.7.7

### Phase 7.7 — Multiplayer Lobby and Match Configuration

- Add a [skirmish lobby](docs/Lobby.md) for guest and reserved matches with two arena layouts, faction choices, diplomacy, fog and observer settings.
- Require both players to approve the current settings. Validate the opening before deploying either side.
- Move to network protocol 4, retain archive compatibility and add lobby and launcher tests.

## v0.7.6

### Phase 7.6 — Reconnection and Late Join

- Allow a disconnected player to [rejoin a reserved match](docs/Reconnection.md) with a fresh challenge and session ID.
- Restore the existing seat, order and trade numbering, economy, faction, mission state and private intelligence without deploying new units.
- Update the session confirmation for protocol 3. Cover recovery, duplicate connections and filtered late join in automated tests.

## v0.7.5

### Phase 7.5 — Player Identity and Sessions

- Add opt-in [profile enrollment and reserved sessions](docs/PlayerSessions.md), signed admission challenges and owner-specific session diagnostics.
- Bind roster positions independently of arrival order. Keep disconnected seats reserved until the match ends.
- Move network traffic to protocol 2 while preserving existing save and history framing. Add portable, automation, launcher and network coverage.

## v0.7.4

### Phase 7.4 — Replay Viewer

- Watch stopped and saved [recordings](docs/ReplayViewer.md) with a scrub bar, single-tick stepping, camera controls and adjustable playback speed.
- Verify each recording before display and filter entities by the recorded seat's visibility.
- Cover rewind, live state isolation, file playback, network restrictions and packaged playback in regression tests.

## v0.7.3

### Phase 7.3 — Command History and Determinism

- Record admitted authority inputs and per-tick fingerprints in [command histories](docs/CommandHistory.md).
- Replay from a snapshot in a detached simulation and report the first differing tick and stage.
- Add history files, host commands and portable, Unreal, multiplayer and packaged regression checks.

## v0.7.2

### Phase 7.2 — Save and Load

- Add [standalone match saves](docs/SaveLoad.md), quicksave, quickload, timed autosaves and backup recovery.
- Validate the selected scenario before restoring simulation state, local visibility, snapshots and mission displays. Keep campaign checkpoints separate.
- Add a launcher shortcut and tests for cross-process continuation, incompatible files, backup recovery and packaged games.

## v0.7.1

### Phase 7.1 — Simulation State Serialization

- Capture and restore [versioned authority snapshots](docs/Serialization.md) in memory, including pending commands, mission and campaign state, AI and navigation.
- Add the host command `RTSSnapshotCheck`, corruption and continuation tests, and editor and packaged runtime checks.
- Enable large object files for the Windows portable test build.

## v0.7.0

### Phase 7.0 — Runtime architecture hardening

- Assign match GUIDs, owner keys and seats on the server. Register a versioned network contract and sequence model orders.
- Add [runtime diagnostics](docs/Runtime.md), lifecycle safeguards, portable and Unreal tests, fresh-process comparisons, multiplayer identity verification and a packaged smoke test.

## v0.6.15

### Phase 6.15 — Strategy integration and balancing

- Add [SummitRush and SummitSiege](docs/StrategyIntegration.md), the SummitOpening demonstration and RTSBalance for isolated strategic AI simulations.
- Check complete match outcomes, observer privacy, packaged playback and simulation cost at 16, 64 and 256 starting entities.

## v0.6.14

### Phase 6.14 — Strategy UI and authoring

- Add a standalone strategy browser with mouse, keyboard and controller support, previews, practice and listen hosting.
- Add [RTS Strategy Authoring](docs/StrategyAuthoring.md), shared deployment validation, BastionWatch and CrownCrossing, plus editor, input, network and packaged tests.
- Report Windows packaging failures even when a previous executable remains in the archive.

## v0.6.13

### Phase 6.13 — Game modes

- Add [Stronghold, Elimination and KingOfTheHill](docs/GameModes.md) as reusable victory rules with matching strategies and demonstration scripts.
- Publish mode objectives and hill progress to the HUD and snapshots. Cover victory precedence, contested control, remote wins and packaged matches in automated tests.

## v0.6.12

### Phase 6.12 — Strategic AI

- Add paid research, gathering, construction, production and headquarters assaults to optional East AI profiles.
- Include [FirstStrike and TwinSpear](docs/StrategicAI.md), example scripts, automated match tests and observer checks.

## v0.6.11

### Phase 6.11 — AI framework

- Assign an optional AI profile to East and schedule decisions from live, permitted contacts.
- Apply move and attack orders through the simulation queue and show host diagnostics.
- Add [Sentinel and Outrider](docs/AIFramework.md), two strategies, demonstration scripts and automated simulation, editor, multiplayer and packaged checks.

## v0.6.10

### Phase 6.10 — Formations

- Assign line, wedge and column slots on the server and validate group routes together.
- Follow moving traffic through narrow passes and reform at the destination.
- Add [LinePass and WedgePass](docs/Formations.md), selection and formation commands, scripts and automated simulation, editor, multiplayer and packaged checks.

## v0.6.9

### Phase 6.9 — Navigation

- Plan ground and air routes separately for movement, pursuit and factory rallies.
- Yield to same-owner traffic and replan interrupted legs while preserving queued destinations.
- Add [SkyPass and StormFront](docs/Navigation.md), public obstacle overlays, scripts, authoring guidance and simulation, editor, multiplayer and packaged regression checks.

## v0.6.8

### Phase 6.8 — Territory control

- Capture and contest 3D regions, transfer ownership and earn storage-limited Metal or Energy.
- Show objective outlines, progress and public status under fog. Send payments privately.
- Add [RidgeControl and TwinWells](docs/Territory.md), scripts and simulation, automation, multiplayer and packaged regression checks.

## v0.6.7

### Phase 6.7 — Intelligence and networking

- Publish owner-only snapshots for fog matches. Limit observers to public match facts, remove hidden rows and redact references to unseen contacts.
- Configure cargo and status reporting on visible foreign units. Compare each client against its own server publication.
- Add [SilentWatch and FieldReports](docs/Intelligence.md), an example script and automated simulation, editor, multiplayer and packaged checks.

## v0.6.6

### Phase 6.6 — Visibility and fog of war

- Add height-aware sight, last sightings, explored terrain, optional allied vision and server validation of visible targets.
- Filter local meshes and interactions and draw the reference sight map. The wire snapshot remains shared until Phase 6.7.
- Add [ScoutWatch and HighPass](docs/Visibility.md), an example script and simulation, editor, multiplayer and packaged checks.

## v0.6.5

### Phase 6.5 — Diplomacy and teams

- Add opt-in team definitions, bilateral offers, allied support and joint victory to two-seat strategy games.
- Replicate treaty state and outcomes. Add [TreatyTrials and BorderTruce](docs/Diplomacy.md), a script and automated simulation, editor, multiplayer and packaged checks.

## v0.6.4

### Phase 6.4 — Status effects

- Add temporary movement changes, damage prevention, periodic damage and healing, capped stacking, refresh, cleansing and expiration.
- Replicate status changes, add [Alchemists and StatusTrials](docs/StatusEffects.md) and cover simulation, editor, multiplayer and packaged gameplay.

## v0.6.3

### Phase 6.3 — Active and passive abilities

- Validate server-owned casts, costs, targets, cooldowns, interruption refunds and automatic healing.
- Add [Wardens and AbilityTrials](docs/Abilities.md), three ability assets, script and console controls, automated simulation, editor, multiplayer and packaged checks.

## v0.6.2

### Phase 6.2 — Attributes, modifiers and upgrades

- Recompute unit stats from active research grants and update existing and future units. Support removal and reactivation without healing.
- Add [Vanguard and FieldTrials](docs/Upgrades.md), two upgrade assets, two technologies, script and console controls, automated simulation, editor, multiplayer and package checks.

## v0.6.1

### Phase 6.1 — Technology trees and research

- Validate technology graphs and faction unlocks. Reserve resources, refund cancelled work and unlock training on the simulation clock.
- Add [Academy and ArmsRace](docs/Research.md), two example technologies, console and script commands, portable tests, editor automation, multiplayer checks and packaged coverage.

## v0.6.0

### Phase 6.0 — Faction definitions and strategy foundation

- Add [Reference, Fey and Infernal](docs/Factions.md) plus the BorderClash strategy for headquarters matches.
- Validate starting resources, mobile forces and catalogs. Enforce player-specific construction and production rights before reserving funds.
- Add launch options, HUD identity, faction diagnostics, a practice script and portable, editor, multiplayer and package regressions.

## v0.5.12

Phase 5.12 — Campaign integration

- Add [SignalChain and PassageOfDawn](docs/CampaignIntegration.md) with mission orders, scripted openings, decisions and resource carryover.
- Transfer campaign seats during seamless travel so retired controllers cannot interrupt the next shared opening.
- Verify multiplayer completion and pending checkpoint recovery in editor and packaged games.

## v0.5.11

Phase 5.11 — Campaign authoring

- Create, duplicate, validate, preview and launch campaigns in [RTS Campaign Authoring](docs/CampaignAuthoring.md).
- Add ConvoyRoad and RiverPatrol, editor automation and a standalone launch check.
- Include the shared playback header first to satisfy Unreal build checks.

## v0.5.10

Phase 5.10 — Multiplayer cinematic playback

- Add optional server-coordinated openings with a readiness timeout, shared clock, unanimous skip voting and interruption cleanup.
- Add [SharedApproach and JointWatch](docs/MultiplayerCinematics.md) plus portable, Unreal, multiplayer and packaged tests.

## v0.5.9

Phase 5.9 — Campaign decisions

- Offer two to four routes for an outcome, record one choice and restore pending or selected routes from checkpoints.
- Add [Crossroads and ScoutCouncil](docs/CampaignDecisions.md), the RidgeGuard mission and automated validation, save, multiplayer and packaged tests.

## v0.5.8

Phase 5.8 — Mission briefings and debriefings

- Add optional orders, player-specific results and host continuation controls. Multiplayer briefings leave the shared clock running.
- Add [FrontierOrders and ScoutOrders](docs/Briefings.md) with validation, standalone, two-player and packaged regression coverage.

## v0.5.7

Phase 5.7 — Dialogue and subtitles

- Present timed speaker captions during Sequencer and fallback playback. Clear them on skip, cancellation, interruption and travel.
- Add [CheckpointRadio and SilentRelay](docs/Dialogue.md), local subtitle controls and automated timing, multiplayer and packaging checks.

## v0.5.6

Phase 5.6 — Sequencer integration

- Play camera transform tracks from cooked Level Sequences. Restore tactical controls after completion, cancellation, interruption or timeout.
- Add [HighApproach, RelayApproach and SafeLanding](docs/Sequencer.md), the Approach sequence and automated playback, recovery and multiplayer checks.

## v0.5.5

Phase 5.5 — Cinematic runtime

- Play bounded camera sequences and restore the tactical view on completion, skip, cancellation or interruption.
- Add [SignalHeights and TwinVigil](docs/CinematicRuntime.md), playback commands and standalone and multiplayer regression coverage.

## v0.5.4

Phase 5.4 — Cinematic cameras

- Add optional campaign opening shots and restore tactical view, cursor and controls on timeout or local skip.
- Add [Ridgeline and CrossingWatch](docs/CinematicCameras.md), camera commands, validation and regression tests.

## v0.5.3

Phase 5.3 — Mission transitions and state carryover

- Coordinate campaign travel for listen and dedicated servers and preserve connected players’ assigned seats.
- Carry capped available Metal and Energy into fresh mission openings. Restore grants on retry and standalone checkpoint resume.
- Add [SupplyConvoy and BorderRelay](docs/MissionTransitions.md), the CrossingGuard mission, automated transition tests and authoring instructions.

## v0.5.2

Phase 5.2 — Campaign persistence

- Add versioned [campaign checkpoints](docs/CampaignPersistence.md), automatic and named saves, a controller menu and a resume launcher.
- Replay saved history against the installed campaign and reject damaged or incompatible slots before travel.
- Add CheckpointTrail and ReliefWatch, portable tests, cross-process resume checks and multiplayer permission checks.

## v0.5.1

Phase 5.1 — Campaign progression and branching

- Advance through linear campaigns or follow named outcomes in ForkedPass and FactoryRelief. Validate every route before deployment.
- Continue or retry the current mission in standalone using the console or gamepad. Retain earlier results and publish current progress.
- Add portable, editor, multiplayer and packaged regression coverage and [branching examples](docs/Campaigns.md#play-a-branch).

## v0.5.0

Phase 5.0 — Campaign definitions and runtime foundation

- Add [campaign assets](docs/Campaigns.md), validation of all mission references and three playable examples.
- Launch the entry mission from the shell, standalone console or controller menu. Record the authoritative result and replicate a next-mission preview.
- Cover lifecycle, invalid launches, standalone play, multiplayer authority and cooked assets in regression tests.

## v0.4.11

Phase 4.11 — Cross-platform Compatibility

- Add [desktop build and play commands](docs/CrossPlatform.md) with shared native packaging and host-specific editor paths.
- Exercise archive discovery, platform-specific screenshots and paired multiplayer sessions. Add macOS and Linux portable CI checks.
- Verify native Windows x64 and macOS (Apple silicon) builds, packages and regression suites. Both Windows–Mac LAN host roles passed.
- Defer [Phase 4.11.1 — Native Linux verification](docs/Testing.md#phase-4111-native-linux-verification) until a suitable Linux machine is available. Retain the Linux scripts and portable CI coverage.

## v0.4.10

### Documentation

- Schedule [Phase 4.12 — Gamepad Support](docs/Gamepad.md) after cross-platform compatibility and document proposed bindings and acceptance tests.

### Phase 4.10 — Mission integration

- Add [Industrial Expansion, Hold the Line and Operation Northern Pass](docs/MissionIntegration.md) with playable definitions and three command scripts.
- Support scripted attacks against named opponents and checkpoint markers driven by visible integer variables.
- Exercise success and failure paths, packaged play and a dedicated client completing the route after the two-player compatibility session.

## v0.4.9

### Phase 4.9 — Mission authoring

- Add an [editor tab](docs/MissionAuthoring.md) to create and duplicate definitions, edit objectives and triggers, copy level positions, validate, save and launch a test game.
- Add FoundryLesson and FoundryRush, editor automation, game scenarios, package checks and an authoring walkthrough.
- Include the script parser fix for macOS and a [Mac build guide](docs/macOS.md). Native Mac verification remains pending.

## v0.4.8

### Phase 4.8 — UI and networking

- Add the [mission panel](docs/MissionView.md), progress, countdowns and active world markers.
- Filter replicated views for each player and late spectator. Add local inspection and paging.
- Include Waypoints, SplitOrders and portable, editor, network and standalone checks.

## v0.4.7

### Phase 4.7 — Mission outcomes

- Resolve [mission outcomes](docs/MissionOutcomes.md) after trigger actions. Break simultaneous matches by priority and definition order.
- Freeze play and publish the rule ID with victory, defeat or draw through the existing match snapshot.
- Add FinalStand, LastScout, a checkpoint script and portable, Unreal, multiplayer and package coverage.

## v0.4.6

### Phase 4.6 — Actions

- Add [reinforcement groups, movement orders, balance changes and player notices](docs/MissionActions.md) to schema 2 trigger lists.
- Reject blocked waves without partial changes. Track living members with `RTSGroups` and defer action-generated crossings to the next tick.
- Include ReliefColumn, BlockedPass and AlliedRelief, two command scripts, authoring guidance and automated tests for solo, multiplayer and packaged play.

## v0.4.5

### Phase 4.5 — Triggers

- Add [mission triggers](docs/MissionTriggers.md) for startup, region crossings, objective results and timer expirations.
- Evaluate typed conditions and ordered variable and timer actions. Bound delayed work, reserve one-shots and trace rejected actions on the host.
- Include SignalGate, PulseChain, the SignalGate script and portable, Unreal, in-game and packaged tests.

## v0.4.4

### Phase 4.4 — Regions

- Add [named 3D regions](docs/MissionRegions.md) with optional slot and entity type filters, occupancy and ordered entry and exit events.
- Track narrow crossings, altitude limits, teleport destinations and removals. Inspect with `RTSRegions` and `RTSRegion ID`.
- Include GateRun and HighPass, the GateRun command script and portable, Unreal, in-game and packaged regression checks.

## v0.4.3

### Phase 4.3 — Mission objectives

- Add [schema 2 objectives](docs/MissionObjectives.md) with validated dependencies, per-slot progress, optional goals and deadlines.
- Track delivered resources, finished structures and produced units. Inspect the chain with `RTSObjectives` or `RTSObjective ID`.
- Include SupplyLine, RushOrder, a playable command script and portable, Unreal, in-game and packaging tests.

## v0.4.2

### Phase 4.2 — Mission variables and timers

- Add [six variable types](docs/MissionVariables.md), checked arithmetic and per-slot visibility to schema 2.
- Advance [one-shot and repeating timers](docs/MissionTimers.md) on authoritative simulation ticks. Support console inspection and host controls.
- Include WatchPost and SignalRelay, portable and Unreal tests, stepped expiry checks, client visibility checks and packaged discovery.

## v0.4.1

### Phase 4.1 — Mission initialization and player configuration

- Add [schema 2 rosters](docs/MissionRosters.md) with named placements, balances, stock, camera homes and human or passive seats. Keep schema 1 startup available.
- Wait for all human players and deploy a validated first tick. Add observer controls and `RTSMissionRoster`.
- Include TwinBases and Frontier, snapshot parity checks, multiplayer gameplay tests and packaged roster verification.

## v0.4.0

### Phase 4.0 — Mission definitions and runtime foundation

- Discover versioned [mission assets](docs/MissionDefinitions.md) and initialize named slots and a tick clock on the authority.
- Add [FieldSurvey and BorderPatrol](docs/Missions.md), launcher options and host diagnostics. Block gameplay when a requested mission fails validation.
- Cover mission definitions, startup, failed loading, two-player joins and cooked assets in regression tests.

## v0.3.9

### Phase 3.9 — Integration and UI

- Launch [practice or two-player matches](docs/Reference.md) with mirrored bases and a headquarters objective.
- Add a clickable command panel, resource and reservation totals, placement feedback, progress bars and synchronized outcomes.
- Stage Opening and Reference scripts. Cover the full match in portable, Unreal and rendered multiplayer tests.

### Phase 3.8 — Defeat and match outcome

- Start elimination or objective matches manually or automatically. Preserve sandbox play by default.
- Evaluate all losses together, resolve draws and freeze the final tick. Replicate the result to players and observers.
- Add [Victory and Draw](docs/Outcome.md) and regression coverage for defeat, cleanup, multiplayer agreement and post-match rejection.

### Phase 3.7 — Basic combat

- Order a soldier to pursue an enemy and fire within 3D range. Preserve weapon cooldown across orders.
- Replicate targets and firing ticks. Stop pursuit on destruction and reject friendly fire.
- Add [Combat and CeaseFire](docs/Combat.md), host practice targets and portable, Unreal, multiplayer and packaged checks.

### Phase 3.6 — Health and damage

- Track and replicate current and maximum HP. Show health in labels and the console.
- Process host damage and healing in tick order. Release unfinished work and clear selection and occupied space on lethal damage.
- Include [Health and FactoryLoss](docs/Health.md) in Development builds and test snapshots, refunds, multiplayer cleanup and healing limits.

### Phase 3.5 — Unit production

- Queue soldiers at owned factories and send them to a rally point.
- Reserve prices per order, refund cancellations and factory losses, and retry blocked deployments.
- Replicate progress, order IDs and rally state. Add [two examples](docs/Production.md), portable tests, Unreal automation and multiplayer checks.

### Phase 3.4 — Construction

- Preview, reserve, construct and cancel outposts and factories with one owned worker.
- Replicate site progress, refund unfinished sites and replan routes when completed buildings become obstacles.
- Add [construction examples](docs/Construction.md) and cover placement, refunds, progress, navigation and multiplayer spending in regression tests.

### Phase 3.3 — Storage and delivery

- Add player-owned depots, automatic return trips and manual delivery with a right click or `RTSDeliver`.
- Credit the worker owner's account, respect held funds and retain excess cargo when storage fills up.
- Replicate depot roles and delivery targets. Notify the owner when cargo arrives or a depot is lost.
- Add [Delivery](Scripts/Delivery.rts) and [Unload](Scripts/Unload.rts) examples, include them in Development game staging and extend model, Unreal and multiplayer tests.

### Phase 3.2 — Resource harvesting

- Add finite, shared Metal and Energy deposits, worker cargo and server-validated gather orders.
- Support right-click harvesting, `RTSGather`, `RTSHarvest` and the [Harvest example](Scripts/Harvest.rts).
- Replicate stock, cargo and worker targets. Cover contention, interruption, late snapshot seeding and remote harvesting in regression tests.
- Stage the example in Development game packages and correct the economy source include order.

### Phase 3.1 — Resources and economy

- Configure resource limits, starting balances and multi-resource prices on existing Data Assets.
- Add a server-controlled [reservation ledger](docs/Economy.md), private balance display, quotes and full refunds.
- Test double purchases, atomic price checks, cap enforcement and multiplayer receipt delivery.

### Phase 3.0 — Capabilities and attributes

- Add validated [entity capabilities](docs/Capabilities.md), configurable gameplay attributes and three native role examples.
- Inspect static definitions with RTSType. Preserve existing movement and stationary restrictions.
- Add portable, Unreal and console regression checks.

## v0.2.11 — Dedicated server and client

### Phase 2.9.1 — Source build and native verification

- Add [source setup and build automation](docs/Dedicated.md#phase-291-source-workflow) and isolate each native archive.
- Check distinct binary digests, cooked paks and individual client evidence. Verify the source-built UE 5.9.0 server and two client instances on Windows loopback.
- Allow 24 hours for initial native builds and 150 seconds for the native server so clients can exit before shutdown.

### Phase 2.9 — Dedicated server and client

- Declare Win64 Server and Client targets and add independent [archive commands](docs/Dedicated.md).
- Set a server default map, separate native starter positions and test authority with two remote players.
- Add regression coverage for ownership, rejected orders, movement convergence and native executable layout.

## v0.2.10 — Standalone packaging

### Phase 2.8 — Standalone packaging

- Cook the entry map and engine assets for the Win64 Development game and stage five example scripts.
- Add a [package suite](docs/Packaging.md) for archive integrity, standalone movement, rendered asset loading and two-process multiplayer.
- Block stale archive tests after a packaging failure and retain per-process diagnostics.

## v0.2.9 — Performance baseline

### Phase 2.7.3 — Performance baseline

- Add an opt-in [listen-server benchmark](docs/Performance.md) with a headless client and three population levels.
- Record simulation timing, rendered frame intervals, resident memory and outbound connection data in JSON.
- Test report validation, client population evidence and benchmark isolation from standard suites.

## v0.2.8 — Display validation

### Phase 2.7.2 — Display validation

- Add [eight rendered cases](docs/Display.md) to the full regression suite. Check actual resolution, camera projection, selection and HUD bounds.
- Move the network overlay above the camera caption while the grid is visible.

## v0.2.7 — Regression framework hardening

### Phase 2.7.1 — Regression framework hardening

- Add a [framework self-test suite](Tests/Regression/test_runner.py), required-stage checks and configurable timeouts with process-tree cleanup.
- Support a fresh Win64 Development Editor build with `bash regression.sh full --rebuild`.
- Write per-stage logs, isolated multiplayer artifacts, a TSV summary and machine-readable JSON under Saved/Regression.
- Keep the Bash entry point. The runner now uses Python 3.9+ and its standard library. Direct `bash check.sh` remains independent of Python.

## v0.2.6 — Playable multiplayer prototype

Two players can select and command their own vehicles in a listen-server match. This version combines Phases 2.5.0–2.6 with regression tooling and a Windows packaging helper. See the [verification record](docs/DevelopmentStatus.md#verification-record) for test coverage and outstanding checks.

### Regression, packaging and documentation

- Add the [regression runner](regression.sh) with automatic test discovery, staged reports and headless and rendered multiplayer checks.
- Add [package.cmd](package.cmd) for Win64 Development packaging. Argument handling was checked with a mock tool. A cooked game still needs validation.
- Document [development status](docs/DevelopmentStatus.md), [release steps](docs/ReleaseProcess.md), [viewport targets](docs/Display.md) and the [Phase 3 proposal](docs/Phase3.md).

### Phases 2.5.1 through 2.6 — Playable multiplayer

- Smooth received poses, snap teleports and reconcile removed IDs with meshes, selections and groups.
- Render client vehicles with owner colors and support local picking, camera focus and control groups.
- Add snapshot comparison, overlay and presentation reset commands.
- Validate remote movement, queue and stop requests on the server and return admission and execution results.
- Add standalone, Unreal and [two-process multiplayer checks](docs/Testing.md#multiplayer-integration).

### Phase 2.5.0 authoritative entity snapshots

- Replicate the current entity set to late joiners and publish changed transforms, creation, removal and expiry through GameState.
- Add [snapshot diagnostics](docs/Snapshots.md), standalone and Unreal tests, and a two-process loopback check.

## v0.2.4 — Movement, navigation and command scripts

### Phase 2.4.1 command scripts

- Added host script listing, execution and cancellation with preflight validation, tick waits, bounded repeats and messages.
- Added [examples](docs/Scripts.md), parser tests and Unreal tick scheduling coverage.

### Phase 2.4 movement and navigation

- Added right-click movement, queued destinations, stop orders and selected-route visualization.
- Added fixed-tick 3D travel, per-type speed, static XY navigation barriers and adjustable clearance.
- Added portable, Unreal and viewport checks. See [movement](docs/Movement.md).

## v0.2.3 — Selection, presentation and camera

### Phase 2.3 entity selection

- Added click and box selection, Shift modifiers, same-type selection, ten groups and camera centering.
- Added per-type selection eligibility, ownership filtering and cleanup on removal or expiry.
- Added gold rings, a selection count, six console commands and regression tests. See [selection](docs/Selection.md).

### Phase 2.2 visible entities

- Added instanced vehicles and beacons, owner colors, heading chevrons, optional custom meshes and visual scale.
- Added RTSLabels and RTSVisuals. Default rendering is local to standalone and listen-server hosts.
- Added portable presentation tests, RTS.Foundation.Visuals and an opt-in screenshot check. See [visible entities](docs/Entities.md).

### Phase 2.1 camera and input

- Added per-player pan, orbit, tilt, zoom, drag, optional edge scrolling and reset.
- Added a projected development grid, camera readout and five local console commands.
- Added standalone camera tests and RTS.Foundation.Camera. Rebuild the editor target and follow the [camera guide](docs/Camera.md).

## v0.2.0 — Phase 2.0 spatial simulation

- Added portable 3D transforms, per-match bounds and type restrictions. Existing types default to the origin.
- Added seven host commands for spawning, inspecting and changing transforms and querying XYZ or XY distances.
- Preserved result codes 0–5 and appended four spatial outcomes. Added standalone tests and RTS.Foundation.Spatial.
- Rebuild the editor target before opening the project. See the [3D guide](docs/Spatial.md).

## v0.1.5 — Phase 1.5 diagnostics

- Added a host HUD with simulation time, entity ownership markers, queue depth and recent events.
- Added RTSHelp, RTSHUD, RTSStats, RTSSpawn, RTSPause, RTSStep and RTSResume. RTSRemove retains server-side ownership checks.
- Added readable LogRTS events alongside existing numeric records.
- Added pause, step and resume coverage to the standalone suite and the Unreal automation group.

Existing default catalogs and fixed-step behavior continue to work. Close the editor and rebuild the editor target before using the new controller commands. See the [test checklist](docs/Testing.md).

## Phase 1 — Foundation

- Introduced the fixed-step model, configurable entity definitions, player ownership, removal RPC and lifecycle tests.
- Updated the project for UE 5.9 with V8 target settings and a Windows build wrapper that handles spaces in engine paths.
