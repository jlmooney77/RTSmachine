# Automated regression suite

[Project home](../README.md) · [Manual acceptance](Testing.md) · [Windows packaging](Packaging.md)

## Those Infernal Fey project

With UE 5.9 configured and the editor closed, run `bash regression.sh fey`. This includes the design checks below, framework and package contract tests, editor build, content validation and Unreal automation. The editor stage requires `RTS.Game.ThoseInfernalFey.Launch`, saves a patrol, runs Courier in the same user directory and verifies the original state after reloading. See `fey-editor/editor.json` in the run directory.

On Windows install Pillow for the rendered [Trustee checks](../Games/ThoseInfernalFey/Documentation/Art.md). The native Art test checks scale, pivot, material slots and looping motion. Win64 compares the local and opposing silhouettes and team bands in both editor and packaged captures and verifies selection and movement. The suite also builds two [independent packages](IndependentPackages.md), audits their cooked assets and scripts, compares editor and package hashes and checks separate settings, saves and command histories. It copies foreign saves and histories in both directions and requires explicit rejection with no simulation change. `fey-packages/packages.json` records the archive location and results. Other hosts omit the package stage. For just the Python project contract run `python -B Tests/Regression/test_fey_project.py`.

## Those Infernal Fey design

`bash regression.sh fey-design` uses Bash and Python 3.9+ without an editor build. It runs design mutation tests, validates the [design data](../Games/ThoseInfernalFey/Design.json) against the roster, profiles and roadmap, and checks engine architecture boundaries. See `Saved/Regression/<run>/results.json` and `design/openings.json`. Run `bash regression.sh selftest` for runner changes. The design suite checks dependency availability and efficiency ranks. It does not simulate time, affordability, graphics or networking.

## Integration suites

**[Phase 9.15 — Integration](Phase9Integration.md) (v0.9.15).** Run `bash regression.sh phase9` to check compatibility with earlier games, replay and save isolation on Win64, and deterministic movement at scale. Each host produces its own evidence report.

Run `bash regression.sh reference-games` for the Windows packaging tests alone. With current editor and Development binaries, `bash regression.sh reference-games --skip-build` still cooks the individual packages. It runs framework checks, Desk and Field isolation and all four reference games.

The Windows `reference-games` stage builds [four games](ReferenceGames.md), checks script and game isolation and compares final simulation hashes between the editor and each package. It has a 3,600 second timeout. `--skip-build` omits this stage.

On Windows, the architecture suite adds [independent-packages](IndependentPackages.md) after package-build. It checks both archive inventories and shared-user profile isolation. Its timeout is 3,600 seconds. `--skip-build` skips this stage.

[Extension checks](Extensions.md) compare editor and package hashes after conversion and reload. An editor run disables RTSExchange and checks unchanged balances and the legacy snapshot schema.

On Windows, [development firewall setup](DevelopmentFirewall.md) reuses fixed test paths for packaged regression runs. Check the current policy with `bash firewall.sh status`.

## Architecture

The [dynamic interface](DynamicInterfaces.md) checks render Exchange and Research with `-RTSInterfaceSmoke` in the editor and Development package. The checks exercise resource paging, controller dispatch, a completed 15-resource purchase and an unmet production rule.

The [PlannerKit](GeneralizedAI.md) launches test Harvest and Patrol on both targets. The suite checks decision counts, spending and combat evidence, then records `planner_hashes` from tick 161 across a save and restore.

The [ScenarioKit](Scenarios.md) checks launch four entries on both targets. `comparison.json` records `scenario_hashes`. Each entry must restore the same state on both builds, and the two SupplyLine layouts must differ. The default `presentation-compare` timeout is 960 seconds.

The eight reference launches use [game manifests](GameManifests.md). Patrol checks the inherited PolarField default and an explicit CinderField entry. Ridge resolves [NorthPack.Arena and SouthPack.Arena](Registries.md) through AllianceKit. Architecture controls launch directly with `RTSGame`.

Use the [integration prerequisites](PresentationIntegration.md#run-on-one-desktop-host), including Pillow. Run `RTS_ARCHIVE="$PWD/.out/Phase90" bash regression.sh architecture`. With matching editor and Development builds already verified, add `--skip-build` to reuse them. The suite runs portable, framework, [boundary](SubsystemDependencies.md), validation, Unreal automation, [module lifecycles](Modules.md), save and replay continuity, multiplayer mission visibility, [system activation](Systems.md), [registry admission](Registries.md), [market save and campaign checks](../Tests/Regression/quick/markets.sh), [owner-only market updates](../Tests/Regression/full/markets.sh) and paired presentation checks. Both targets run [RuleTrial](Rules.md) and compare the final state in `rule_hash`. Both targets compare direct and [scripted orders](Orders.md) and verify each recorded history. On Windows, `comparison.json` also records `order_hash` and requires all four OrderLab logs to agree. Both targets run [AssemblyKit](EntityComposition.md), train FieldRig and compare state hashes across a save and restore. The package also restores and refunds a 15-resource reservation.

Inspect `boundaries/architecture.json` and `presentation-compare/comparison.json` under the run directory. In addition to the eight integration launches, the architecture suite runs four rendered Patrol controls without screenshot capture. Each row records `notice_markers`, `no_capture` intervals and the difference in peak milliseconds. Each Ridge run must match the two hashes from `v0.8.15`. Keep the general integration suite available for comparisons across intentional simulation revisions.

## Editor and package comparison

`bash regression.sh integration` builds the editor, validates saved assets, runs automation, packages the game and compares eight reference launches. Set `RTS_ARCHIVE` to a separate output root for a clean archive. `--skip-build` reuses both binaries. See [integration](PresentationIntegration.md) for prerequisites and report interpretation. Keep running `presentation` for the broader editor and multiplayer checks.

## Presentation

Run `bash regression.sh presentation` to check [local game profiles](Presentation.md), runtime compatibility, replay and game selection on both peers. The automation checker requires `RTS.Foundation.Presentation`, `RTS.Foundation.Themes`, `RTS.Foundation.EntityCatalog`, `RTS.Foundation.Animation`, `RTS.Foundation.Worlds`, `RTS.Foundation.Terrain`, `RTS.Foundation.Effects`, `RTS.Foundation.Audio`, `RTS.Foundation.FrontEnd`, `RTS.Foundation.CommandHUD` and the existing visuals test. The [theme stage](../Tests/Regression/quick/themes.sh) compares GlacierDemo and EmberDemo at the same simulation tick and launches a headless server.

The [catalog stage](../Tests/Regression/quick/entity-catalog.sh) trains a Surveyor, checks the production charge, seeks to the end of the replay and compares state hashes across a save and load with five types. A second launch checks that the native sandbox rejects that save without changing its state. The packaged game checks launch FoundryLab and require both animation profiles.

The [animation stage](../Tests/Regression/quick/animation.sh) compares two Surveyor fights. One interrupts recoil. Inspect `quick-animation/normal/hashes` and `quick-animation/interrupted/hashes` for identical state at ticks 5 and 19. The catalog stage also inspects factory activity and separate live and replay animation settings.

The [worlds stage](../Tests/Regression/quick/worlds.sh) launches both AtlasLab layouts in one isolated user directory. CrossDeck accepts its own save and recording. LongDeck must reject both. The [network stage](../Tests/Regression/full/worlds.sh) launches a listen server and a separate client on loopback and requires the actual RelayDeck package on each peer. Check `full-worlds/host.txt` for both spawns and `full-worlds/client.txt` for the second camera home.

The [terrain stage](../Tests/Regression/quick/terrain.sh) compares Ridge and Pass. Inspect `quick-terrain/Ridge.txt` and `Pass.txt` for first-step positions, initial sight, rejected and valid construction previews, history verification and matching save hashes. The [terrain multiplayer stage](../Tests/Regression/full/terrain.sh) checks that the remote client receives HighRidge and only its own factory. The full suite also [compares tick 3 hashes](../Tests/Regression/full/terrain-render.sh) with rendering on and off in both layouts. It then commits both build requests in a fresh game and checks the completed factory and the Surveyor's 150 cm climb. The packaged game checks also sample HighRidge and the walkable hill.

The [effects stage](../Tests/Regression/quick/effects.sh) checks burst counts, expiry, replay access and matching combat hashes with effects on and off. The [network stage](../Tests/Regression/full/effects.sh) compares the remote client's impacts after both starters take damage on Ridge and Pass. The full suite adds [offscreen captures](../Tests/Regression/full/effects-render.sh) for both demonstration scripts.

The [audio stage](../Tests/Regression/quick/audio.sh) checks saved settings, matching hashes, replay cleanup and [offline stereo output](../Tests/Regression/audio-spatial.sh). The [multiplayer audio stage](../Tests/Regression/full/audio.sh) expects one impact on Ridge and two on Pass for the remote player. See [AudioLab](Audio.md) for manual playback.

The [front-end stage](../Tests/Regression/quick/front-end.sh) checks a practice strategy, an authored map, a campaign, a mission restart and an invalid menu. It drives Slate navigation, cancels the leave prompt, confirms return and checks the selected entry. See [Front End](FrontEnd.md) for the physical controller checklist.

The [HUD stage](../Tests/Regression/full/hud.sh) requires offscreen rendering. It uses simulated clicks through the HUD hit test, verifies three mission victories and checks that the result locks the controls. Compare screenshots from Defense, Industry and Patrol with the [HUD guide](HUD.md). The portable model suite tests stale selections, visibility, ownership, queue changes and layout scaling.

The [tactical map stage](../Tests/Regression/full/tactical-map.sh) checks Patrol at 960×540, 1024×768 and 1920×1080. The [tactical sight stage](../Tests/Regression/full/tactical-sight.sh) pairs a headless host with a rendered remote client on Ridge and Pass. Both stages require offscreen rendering.

The [settings stage](../Tests/Regression/full/settings.sh) shares an isolated configuration across four launches. It checks cancel and save in the rendered panel, verifies the restored HUD with three accepted Patrol orders, then tests console toggles and resets Standard.

The [multiplayer interface stage](../Tests/Regression/full/multiplayer-ui.sh) starts two rendered game libraries. It checks host and join, lobby readiness, headquarters victory, snapshot agreement and a retry into Divide. The client log permits the expected Unreal host disconnect errors only between the first victory and the recovery screen.

### Reference content

`RTS.Foundation.ReferenceContent` checks the two game definitions and their curated menu. The [full-reference-content stage](../Tests/Regression/full/reference-content.sh) launches five isolated processes. Inspect `menu/output.txt` for selection restoration, `<Game>-Ridge/{22,23}.hash` for paired state samples and `<Game>-Patrol/Saved/Screenshots` for the rendered runs. Each tactical map must produce Ridge, Beacon and Extraction in order, three accepted orders and a PassSecured victory. See [reference content](ReferenceContent.md) to reproduce the comparison.

### Authoring coverage

`bash regression.sh presentation` runs `RTS.Foundation.Authoring` and `RTS.Foundation.EditorTools`. Quick automation checks invalid definitions, dirty dependencies, map and command probes, workspace visibility and both saved launches. The [rendered stage](../Tests/Regression/full/authoring.sh) requires ten PNGs in `full-authoring/Saved/Authoring` under the run directory. Compare the images with the [guide](Authoring.md) for visual review. The automated check verifies file presence and nonzero size, without a pixel comparison.

## Production integration

`bash regression.sh production` runs nine stages. It includes a [three-process backup and replay scenario](../Tests/Regression/continuity.sh) and a [final audit](../Tests/Regression/production.py) of the same run's evidence. See [production integration](ProductionIntegration.md) for the stage list, input fingerprint and failure diagnosis. This suite requires an editor build and runs separately from quick, full and package.

## Release engineering

The framework suite includes [release tests](../Tests/Regression/test_release.py) using temporary Git repositories and synthetic packages. It checks tag isolation, repeatability, preservation of previous outputs, malformed inputs and verification before launch. The POSIX test checks executable modes and symbolic links. See [release engineering](ReleaseEngineering.md) for native packaging and testing the extracted bits.

## Game definitions

Quick and full suites include [game-definitions](../Tests/Regression/quick/game-definitions.sh). It runs IronFront and NorthernExpedition, checks the Training mission, starts a listen server and verifies rejection of standalone Duel. It also exercises console travel from the sandbox. The [full multiplayer case](../Tests/Regression/full/game-definitions.sh) checks the Duel faction assignments, snapshot agreement and both perspectives on the hill victory. `RTS.Foundation.GameDefinitions` checks target resolution, defaults, overrides, duplicate IDs, invalid schemas and host policy. Workspace automation checks the campaign and mission links.

Run `bash regression.sh package` to check both default games in a fresh archive. With `RTS_ARCHIVE` set to an existing build and `RTS_CASE_DIR` set to a new log folder, use `python Tests/Regression/packaged.py game-definitions` for the focused check. See [game definitions](GameDefinitions.md).

## Content validation

Quick and full editor automation require `RTS.Foundation.ContentValidation`. It scans live content and checks transient invalid definitions, duplicate IDs and cook paths. Framework tests exercise the packaging wrappers with mock tools, including failed validation and stale log output on Windows.

After `bash validate-content.sh` succeeds on Win64, run `python Tests/Regression/validation_fixture.py` separately with the same UE_ROOT. It copies editor modules, configuration and assets to a temporary directory, excluding Alchemists. It requires a nonzero commandlet result and a BastionWatch error naming the missing faction. The working catalog remains intact. See [content validation](ContentValidation.md).

## Advanced editor tools

The quick and full automation stages require `RTS.Foundation.EditorTools`. It opens [RTS Workspace](Editor.md) in an unattended editor, switches between five asset types, verifies retained panel selections, checks catalog search and references against ConvoyRoad and BastionWatch, and exercises missing, unsaved and ambiguous dependencies with transient fixtures. The separate mission, campaign and strategy authoring tests remain required. Use the [interactive checklist](Testing.md#phase-711-advanced-editor-tools) for saved drafts and game windows.

## Large-scale simulation

The [scale suite](Scale.md) runs portable, framework and scale stages. It compiles [the fixture](../Tests/scale.cpp) with optimization enabled and launches two independent processes. The [validator](../Tests/Regression/scale.py) checks exact event totals, population coverage, checkpoint digests and timing consistency. Allow up to 900 seconds for the scale stage by default. Override with `--timeout scale=1800` on slower hosts. It runs separately from quick and full. Both editor suites include `RTS.Foundation.LargeScale` in automation.

## Performance comparison

The opt-in [performance suite](Performance.md) includes a [movement benchmark](../Tests/movement_profile.cpp) and a rendered host with one remote client. Portable tests compare blocker selection, detours, arrivals and event order against a small encounter using the linear scan. Framework tests reject missing or inconsistent measurements, duplicate input paths and mismatched host metadata. Timing differences are reported for review.

## Dedicated deployment

Run `bash regression.sh selftest` for configuration, bundle integrity, roster, log parsing, startup, watchdog and shutdown tests. On Win64 with UE_ROOT pointing to the source engine, use `bash regression.sh deployment` to build both targets and run [the native deployment scenario](../Tests/Regression/deployment.py). Set RTS_DEDICATED_ARCHIVE to a fresh absolute archive path. Use `--skip-build` to repeat on that same build. Set RTS_TEST_PORT to override UDP 17878.

The scenario copies WindowsServer into the test directory, starts it from outside the bundle, checks readiness and rejects a duplicate supervisor. Two native clients launch a lobby match. A direct engine stop exercises unexpected exit recovery. The replacement must advertise a new empty lobby and stop on request. Inspect deployment.log and the per-attempt logs inside the server copy. [Clean-machine and LAN checks](Testing.md#phase-78-dedicated-server-deployment) are separate.

## Feature coverage

**[Multiplayer lobby](Lobby.md).** Portable tests exercise setup revisions, permissions, reservation order, role changes, leader transfer and failed deployments. `RTS.Foundation.Lobby` checks the launch gate and layout. [Full lobby](../Tests/Regression/full/lobby.sh) connects an observer before the second commander and verifies early launch rejection, forbidden configuration changes, a single deployment and an empty observer intelligence snapshot.

**[Reconnection and late join](Reconnection.md).** Portable tests compare an offline owner’s simulation to uninterrupted play. `RTS.Foundation.Reconnection` checks duplicate admission and stale logout. [Full reconnection](../Tests/Regression/full/reconnection.sh) launches SilentWatch, disconnects West and uses a new client process to check fresh session IDs, unchanged deployment counts, private intelligence, movement and trade numbering. The mission case repeats the disconnect in TwinBases and checks the restored mission view and single deployment. Full intelligence checks the late guest observer’s empty view. Full snapshots verifies pre-existing entities and subsequent changes.

**[Player sessions](PlayerSessions.md).** Portable tests cover invalid rosters, reverse arrival, duplicate admission and stale logout. `RTS.Foundation.PlayerSessions` checks correct and incorrect signatures and replay on a different challenge. [Full sessions](../Tests/Regression/full/sessions.sh) uses disposable keys, a listen host reserved for East, an unsigned guest and an authenticated West client. Run the same script with the argument `TwinBases` in a configured test environment to check mission deployment. The two cases expect eight deployed entities per participant. Quick runtime verifies guest status and protocol 5. Quick history checks the Phase 7.4 sandbox fingerprint after the network version change. Framework tests check profile and reserved launch arguments.

**[Replay viewer](ReplayViewer.md).** Portable tests cover checkpoint seeks, fog changes, invalid recordings and timing. `RTS.Foundation.ReplayViewer` exercises playback and panel hit targets. [Quick replay](../Tests/Regression/quick/replay.sh) checks automatic stopping, read-only controls and stable live hashes. Quick history opens a saved recording in a fresh process and rejects a damaged file. Multiplayer checks listen-host rejection. Packaged runtime seeks a SummitRush recording to tick 61.

**[Command history](CommandHistory.md).** The portable suite covers all queued payloads, mixed trades, rejection, mission outcomes, replay through both AI victories and first divergence at tick 5. `RTS.Foundation.CommandHistory` covers catch-up ticks and truncation. [Quick history](../Tests/Regression/quick/history.sh) verifies a file across processes and checks that the live hash stays unchanged. The state and save-load cases exercise variable edits, timers and restored matches. The multiplayer case checks the listen host. The packaged runtime case replays a tick after a fresh-profile load.

**[Save and load](SaveLoad.md).** Portable tests cover slot grammar, truncation and failed restores. `RTS.Foundation.SaveLoad` verifies overwrite and recovery. [Quick save-load](../Tests/Regression/quick/save-load.sh) restarts SummitRush at tick 250, compares ticks 250 and 251 and verifies the outcome at 341. It also checks autosave rotation and rejects SummitSiege. [Persistence](../Tests/Regression/quick/persistence.sh) exercises both formats in one profile. The multiplayer case checks refusal on a listen server. The packaged runtime case copies a slot to a fresh profile and checks the resumed hash.

**[Simulation serialization](Serialization.md).** Portable fixtures compare resumed battles through victory and verify atomic failure. The automation baseline includes `RTS.Foundation.Serialization`. The quick runtime and packaged runtime cases require `RTSSnapshotCheck` success on a sandbox and SummitRush respectively. The multiplayer case checks that the host can verify a queued move and that the verification message stays off the client.

**[Runtime contracts](Runtime.md).** Portable tests cover admission, phases, seats and digest comparisons. `RTS.Foundation.RuntimeContract` checks Unreal version registration and capture boundaries. [Quick runtime](../Tests/Regression/quick/runtime.sh) compares isolated launches. [Multiplayer](../Tests/multiplayer.sh) checks the replicated GUID and owner keys. The focused Development package mode is `runtime`.

**[Strategy integration](StrategyIntegration.md).** `RTS.Foundation.StrategyIntegration` checks both saved matchups. [Quick](../Tests/Regression/quick/strategy-integration.sh) compares isolated and live results. [Full](../Tests/Regression/full/strategy-integration.sh) hosts SummitSiege and checks observer privacy and snapshot agreement. The focused package mode is `strategy-integration`.

**[Strategy UI](StrategyAuthoring.md).** Portable tests exercise hit boundaries and paging. `RTS.Foundation.StrategyBrowser` checks installed matchups and `RTS.Foundation.StrategyAuthoring` checks the tab and draft validation. [Quick](../Tests/Regression/quick/strategy-ui.sh) injects controller actions through practice launch. [Full](../Tests/Regression/full/strategy-ui.sh) hosts from the browser and verifies a remote hill win. The focused package mode is `strategy-ui`.

**[Game modes](GameModes.md).** Portable tests cover configuration, draws, interruption, recapture and simultaneous objectives. `RTS.Foundation.GameModes` loads all three pairs of assets and checks late and final snapshots. [Quick](../Tests/Regression/quick/game-modes.sh) checks three practice results. [Full](../Tests/Regression/full/game-modes.sh) checks a remote hill win and snapshot agreement. The focused package mode is `game-modes`.

**[Strategic AI](StrategicAI.md).** Portable tests cover prerequisite validation, budgets, attack thresholds and victory. `RTS.Foundation.StrategicAI` plays both saved openings. [Quick](../Tests/Regression/quick/strategic-ai.sh) plays both scripts through victory. [Full](../Tests/Regression/full/strategic-ai.sh) checks TwinSpear with a remote observer. The focused package mode is `strategic-ai`.

**[AI framework](AIFramework.md).** Portable tests check budgets, target selection, sight barriers, memory, diplomacy, path rejection and match end. `RTS.Foundation.AIFramework` loads both profiles and checks queued combat and observer privacy. [Quick](../Tests/Regression/quick/ai-framework.sh) runs both scripts. [Full](../Tests/Regression/full/ai-framework.sh) verifies a remote observer and snapshot agreement. Package checks run both strategies.

**[Formations](Formations.md).** Portable tests check three layouts, narrow passages, queued destinations, invalid orders and member loss. `RTS.Foundation.Formations` checks both assets and late snapshots. [Quick](../Tests/Regression/quick/formations.sh) checks both regrouping scripts. [Full](../Tests/Regression/full/formations.sh) verifies a remote pattern override, final slots and snapshot agreement. Package checks run both examples.

**[Navigation](Navigation.md).** Portable checks cover validation, blocked orders, congestion, queued destinations, head-on conflicts and airborne factory rallies. `RTS.Foundation.Navigation` checks both saved assets and late snapshots. [Quick](../Tests/Regression/quick/navigation.sh) compares ground and flight paths and a traffic detour. [Full](../Tests/Regression/full/navigation.sh) verifies a remote mixed group and snapshot agreement. The packaged check runs both scripts.

**[Territory](Territory.md).** Portable tests cover validation, interrupted claims, alliances, transfer, capped payouts and terminal ticks. `RTS.Foundation.Territory` checks both assets, capture and late observers. [Quick](../Tests/Regression/quick/territory.sh) exercises both scripts. [Full](../Tests/Regression/full/territory.sh) verifies a remote capture, snapshot agreement and private income. The packaged check plays both strategies.

**[Intelligence](Intelligence.md).** Portable tests cover policy and reference redaction. `RTS.Foundation.Intelligence` checks saved strategies, initial membership, hidden damage, late views and alliance withdrawal. [Quick](../Tests/Regression/quick/intelligence.sh) compares both strategies. [Full](../Tests/Regression/full/intelligence.sh) audits received Fast Arrays before rendering and compares the player and late observer against their respective publications. Package checks run SilentWatch.

**[Visibility](Visibility.md).** Portable checks cover 3D range, barriers, target authorization, exploration, contact lifetime and alliances. `RTS.Foundation.Visibility` loads both strategies and checks initial, updated and late views. [Quick](../Tests/Regression/quick/visibility.sh) covers both examples. [Full](../Tests/Regression/full/visibility.sh) checks remote scouting, blind-cast rejection and memory expiry. The packaged check runs ScoutWatch.

**[Diplomacy](Diplomacy.md).** Portable tests exercise rule validation, consent, ownership, cast refunds, pursuit and victory precedence. `RTS.Foundation.Diplomacy` checks both assets and initial, changed and late snapshots. [Quick](../Tests/Regression/quick/diplomacy.sh) runs both strategies. The packaged check runs TreatyTrials. [Full](../Tests/Regression/full/diplomacy.sh) checks rejection of an invalid remote offer and acceptance by the listen host.

**[Status effects](StatusEffects.md).** Portable cases cover validation, stacking, refresh, pause, cleanse, upgraded movement, protection, lethal pulses and cleanup. `RTS.Foundation.StatusEffects` checks saved assets, initial snapshots, digest changes and removal. [Quick](../Tests/Regression/quick/status-effects.sh) executes the example. [Full](../Tests/Regression/full/status-effects.sh) checks the remote client's cast, visible status, health and expiration. Package smoke repeats the script against cooked assets.

**[Abilities](Abilities.md).** Portable tests cover eligibility, resource holds, cancellation, range, simultaneous casts, damage, death, passive activation and cooldown boundaries. `RTS.Foundation.Abilities` loads the examples. [Quick](../Tests/Regression/quick/abilities.sh) runs AbilityTrials. [Full](../Tests/Regression/full/abilities.sh) checks cross-owner rejection, interruption, private feedback and health on a remote client. The package test repeats the practice script with cooked assets.

**[Upgrades](Upgrades.md).** Portable cases check invalid modifiers, reverse research order, cancellation, health limits, combat damage and travel distance. `RTS.Foundation.Upgrades` validates saved examples. [Quick](../Tests/Regression/quick/upgrades.sh) compares existing and trained soldiers. [Full](../Tests/Regression/full/upgrades.sh) checks remote activation, snapshots and isolation. Package smoke runs the FieldTrials script against cooked assets.

**[Research](Research.md).** Portable checks exercise graph errors, resource holds, cancellation, defeat and isolated unlocks. `RTS.Foundation.Research` loads both saved technologies. [Quick](../Tests/Regression/quick/research.sh) checks a complete factory run. [Full](../Tests/Regression/full/research.sh) sends requests from the remote Academy and checks private feedback. Package smoke runs the same practice script against cooked assets.

**[Factions](Factions.md).** Portable tests cover malformed catalogs, independent player permissions and denied orders without charges. `RTS.Foundation.Factions` checks saved definitions and strategy resolution. [Quick](../Tests/Regression/quick/factions.sh) exercises both seat configurations and rejects unknown, conflicting and duplicate selections before deployment. [Full](../Tests/Regression/full/factions.sh) checks a conflicting client preference against server assignment. Package smoke also runs BorderClash.

**[Campaign integration](CampaignIntegration.md).** The quick stage checks a pending choice in a second standalone profile. The full stage and package smoke run SignalChain on loopback with a listen host and remote East. The client waits for each opening before conceding. The checker rejects duplicate decisions, reused tokens, extra travel, missing snapshots and different final results. See the [focused package command](CampaignIntegration.md#regression-coverage).

**[Campaign authoring](CampaignAuthoring.md).** `RTS.Foundation.CampaignAuthoring` opens the tab unattended, validates ConvoyRoad and RiverPatrol, checks preview routes and captions, rejects ID collisions and broken references, and checks both launch modes. The quick automation stage passes `-RTSAuthorLaunchSmoke` to start ConvoyRoad in a child process. Check `Saved/CampaignLaunch/game.log` in the stage directory. [quick-campaign-authoring](../Tests/Regression/quick/campaign-authoring.sh) follows both ConvoyRoad branches through travel. [full-campaign-authoring](../Tests/Regression/full/campaign-authoring.sh) checks the RiverPatrol destination on both peers after East loses its scout.

**[Shared playback](MultiplayerCinematics.md).** Portable tests and `RTS.Foundation.SharedPlayback` check readiness and voting. [Listen](../Tests/Regression/full/shared-playback.sh), [dedicated](../Tests/Regression/full/shared-playback-dedicated.sh), [disconnect](../Tests/Regression/full/shared-playback-disconnect.sh) and [interruption](../Tests/Regression/full/shared-playback-interrupt.sh) tests use port 17879 by default. The first two compare opening tokens, start times and actual cue onset on the same machine, with a 200 ms tolerance. The packaged test exercises a rendered client and one host vote.

**[Campaign decisions](CampaignDecisions.md).** Portable tests cover invalid groups, replay, carryover and duplicate submissions. `RTS.Foundation.Campaign` exercises the alternate route. [quick-decisions](../Tests/Regression/quick/decisions.sh) tests standalone travel, fallback and both checkpoint states. [full-decisions](../Tests/Regression/full/decisions.sh) checks authority and two-player travel on port 17871. [full-decisions-dedicated](../Tests/Regression/full/decisions-dedicated.sh) verifies both peers receive the first authored route from a headless editor server. Package checks exercise the choice panel and confirmed route.

**[Mission reports](Briefings.md).** Portable tests cover text limits and result classification. `RTS.Foundation.Briefing` checks orders and player-specific reports. [quick-briefing](../Tests/Regression/quick/briefing.sh) follows both branches through travel and verifies that retry restores orders and abort releases the initial pause. [full-briefing](../Tests/Regression/full/briefing.sh) checks separate summaries on port 17868. Packaged checks exercise both panels.

**[Dialogue](Dialogue.md).** Portable validation and `RTS.Foundation.Dialogue` cover timing, text and cue boundaries. [quick-dialogue](../Tests/Regression/quick/dialogue.sh) checks toggling, cancellation, replay and travel. [full-dialogue](../Tests/Regression/full/dialogue.sh) checks server and client cleanup on port 17868. Packaged tests capture the Sequencer and tactical openings.

**[Sequencer](Sequencer.md).** [quick-sequencer](../Tests/Regression/quick/sequencer.sh) exercises cancel, missing preview, replay, camera displacement, restoration and fallback. [full-sequencer](../Tests/Regression/full/sequencer.sh) uses loopback port 17868 to verify both players release their cameras on a replicated result. The package suite checks HighApproach and SafeLanding with screenshots and log assertions.

**[Cinematic runtime](CinematicRuntime.md).** [quick-cinematic-runtime](../Tests/Regression/quick/cinematic-runtime.sh) checks busy rejection, cancellation, replay, result interruption, travel and completion. [full-cinematic-runtime](../Tests/Regression/full/cinematic-runtime.sh) checks both peers interrupt once on the same LastScout outcome using loopback port 17868. Portable tests cover exact cut boundaries, long frames, invalid timelines and repeated cleanup.

**[Cinematic cameras](CinematicCameras.md).** [quick-cinematics](../Tests/Regression/quick/cinematics.sh) checks campaign deployment, a rejected nested request, manual return, travel and automatic return. [full-cinematics](../Tests/Regression/full/cinematics.sh) checks a listen server and its client on loopback port 17868. Portable tests cover validation, timing, cursor visibility and exact restoration. Unreal campaign automation loads both examples.

**[Mission transitions](MissionTransitions.md).** [quick-carryover](../Tests/Regression/quick/carryover.sh) checks SupplyConvoy across travel, manual restore and Auto. [full-transitions](../Tests/Regression/full/transitions.sh) uses two processes on loopback port 17871. [full-transitions-dedicated](../Tests/Regression/full/transitions-dedicated.sh) uses a headless editor server and two players. They check seat ownership, one deployment per mission and the second result. Package smoke checks the cooked SupplyConvoy opening and BorderRelay validation.

**[Persistence](CampaignPersistence.md).** [quick-persistence](../Tests/Regression/quick/persistence.sh) shares one isolated profile across process exits. It checks a branching timeout, an active checkpoint, Auto, backup creation and rejected loads. The package suite transfers just one slot into a fresh profile and verifies a linear continuation. The portable suite exercises format and layout rejection. The two-player test rejects remote save and resume attempts.

**[Campaigns](Campaigns.md).** The portable suite covers validation and lifecycle. `RTS.Foundation.Campaign` checks 26 campaign assets including both integration examples. [quick-progression](../Tests/Regression/quick/progression.sh) verifies capture, timeout, retry and duplicate travel requests across real Entry reloads. [quick-campaign](../Tests/Regression/quick/campaign.sh) tests the linear route with scripted orders and controller-driven continuation, capture, timeout, abort, console travel and rejected startup. [full-campaign](../Tests/Regression/full/campaign.sh) reuses the two-player LastScout test on port 17868 for authority and replicated results. Package smoke verifies discovery, validation and a cooked TrainingCampaign win. It also follows ForkedPass to OperationNorthernPass and validates FactoryRelief.

The [harvest scenario](../Tests/Regression/quick/harvest.sh) checks partial extraction, depletion, rejection, balances and the [example](../Scripts/Harvest.rts). The multiplayer scenarios verify remote gathering by ID and by picking the rendered deposit. The Unreal Harvest test seeds a snapshot mid-order and checks the final transfer.

The [delivery scenario](../Tests/Regression/quick/delivery.sh) checks the three Metal credits, a manual Energy transfer and the optional worker and depot starters. The Delivery automation test seeds an in-flight delivery. The two-player tests check the worker owner's balance with funds reserved and compare the final public snapshots.

`RTS.Foundation.MissionAuthoring` checks tab construction in unattended runs, example loading, ID collisions, linked goals and notices, placement and test arguments. The [automation stage](../Tests/Regression/quick/automation.sh) passes `-RTSAuthorLaunchSmoke` to launch a headless child using the editor's launch helper. Check `quick-automation/Saved/AuthorLaunch/game.log` for FoundryLesson validation. [quick-authoring](../Tests/Regression/quick/authoring.sh) verifies the notice, victory and timeout paths. Normal tests do not regenerate mission assets.

`RTS.Foundation.MissionIntegration` loads all [three integrated missions](MissionIntegration.md) and simulates victory, defeat and terminal state. Portable model tests cover attack validation and rollback. [quick-integration](../Tests/Regression/quick/integration.sh) plays all three scenarios and checks ordered checkpoint markers. Package smoke repeats the wins in rendered games. Both dedicated profiles verify a remote Northern Pass route and compare the result and snapshot with the server.

`RTS.Foundation.MissionView` loads both [view assets](MissionView.md). [quick-mission-view](../Tests/Regression/quick/mission-view.sh) checks marker transitions during a production chain. [full-mission-view](../Tests/Regression/full/mission-view.sh) checks filtered host, client and late spectator rows and a single opening grant on port 17869.

`RTS.Foundation.MissionOutcomes` checks both [outcome assets](MissionOutcomes.md). [quick-mission-outcomes](../Tests/Regression/quick/mission-outcomes.sh) checks capture and timeout. [full-mission-outcomes](../Tests/Regression/full/mission-outcomes.sh) checks player results, matching snapshots and order rejection on port 17868.

`RTS.Foundation.MissionActions` loads three assets and rejects overlapping formations. [quick-actions](../Tests/Regression/quick/actions.sh) checks one successful wave and retry after obstruction. [full-actions](../Tests/Regression/full/actions.sh) checks East ownership and recipient-only notices on port 17867.

`RTS.Foundation.MissionTriggers` loads both trigger assets and rejects invalid sources. [quick-triggers](../Tests/Regression/quick/triggers.sh) verifies two entries, one delayed payment and three ordered timer pulses. Portable tests cover overflow rollback, queue saturation, terminal cancellation and objective failure.

`RTS.Foundation.MissionRegions` loads GateRun and HighPass and rejects zero-volume boxes. [quick-regions](../Tests/Regression/quick/regions.sh) checks ten ordered events including a complete traversal within one tick, then compares occupancy across altitude bands.

`RTS.Foundation.MissionObjectives` loads both objective assets, checks deadlines and rejects a cycle. [quick-objectives](../Tests/Regression/quick/objectives.sh) completes the SupplyLine chain with real orders and waits for the RushOrder timeout and downstream failures.

`RTS.Foundation.MissionState` loads WatchPost and SignalRelay. [quick-state](../Tests/Regression/quick/state.sh) checks rejected writes and steps through expiration at tick 4 and repeats at ticks 6 and 8. [full-state](../Tests/Regression/full/state.sh) checks the remote player's actual responses, an attempted write and host expiration logs on loopback port 17866.

The [Frontier test](../Tests/Regression/quick/roster.sh) checks asymmetric balances, a completed factory and camera focus. `RTS.Foundation.MissionRoster` compares the TwinBases snapshot digest to the reference setup. The [rendered roster test](../Tests/Regression/full/roster.sh) runs that asset through the same two-player orders, combat and final comparison as the original fixture.

[Mission checks](../Tests/Regression/quick/mission.sh) launch both schema 1 assets and verify one intentional missing-ID error without a fallback starter. `RTS.Foundation.Mission` loads the saved assets. The [two-process mission test](../Tests/Regression/full/mission.sh) checks independent slots on port 17864. The framework checks that each expected Development script exists and appears in the module staging rules. The [package stage](../Tests/Regression/packaged.py) checks the archived files, cooked discovery and startup for FieldSurvey, Frontier, WatchPost, SupplyLine, GateRun, SignalGate and ReliefColumn.

[Reference match](Reference.md) coverage includes portable layout and gameplay invariants, `RTS.Foundation.Reference` for the opening snapshot, [scripted practice](../Tests/Regression/quick/reference.sh) and [two rendered players](../Tests/Regression/full/reference.sh) on loopback port 17863. The remote commander submits orders and uses the same confirm, production, refund and camera actions as the panel. Both canvases must draw progress and matching final results with separate balances. Physical mouse checks are in [Testing](Testing.md#phase-39-reference-game).

The [outcome examples](../Tests/Regression/quick/outcome.sh) check a victory, a same-tick draw and post-match rejection. `RTS.Foundation.Outcome` verifies local perspectives, digest coverage and a late snapshot. The [two-process outcome test](../Tests/Regression/full/outcome.sh) compares the client result to the host's actual winner and tick and checks the final digest.

The [combat scenario](../Tests/Regression/quick/combat.sh) runs [Combat and CeaseFire](Combat.md). It checks pursuit distance, six shots at 20-tick intervals, friendly-fire rejection and cooldown preservation. `RTS.Foundation.Combat` covers target and firing tick snapshots. Multiplayer tests check remote attack orders through enemy death.

The [health scenario](../Tests/Regression/quick/health.sh) runs [Health and FactoryLoss](Health.md) in separate games. `RTS.Foundation.Health` tests wounded initial state, digest changes, healing and removal. The two-player fixtures check a wounded soldier and selection cleanup on death.

The [production scenario](../Tests/Regression/quick/production.sh) checks [Produce and BlockedExit](Production.md) in separate games. `RTS.Foundation.Production` verifies a mid-order snapshot and deployment delta. Both multiplayer variants require remote queue progress, rally arrival, payment and snapshot agreement.

The [construction scenario](../Tests/Regression/quick/construction.sh) exercises three scripts with separate game processes. It checks a completed outpost, overlap rejection and cancellation, and a factory funded by deliveries. The construction automation case seeds an unfinished site and applies completion. Both multiplayer variants check remote construction and snapshot agreement.

## Run the suite

Use Git Bash or MSYS on Windows or native Bash on macOS and Linux. Start at the repository root. See [desktop setup and verification](CrossPlatform.md). The [Bash entry point](../regression.sh) starts the [Python runner](../Tests/Regression/runner.py). It uses Python 3.9 or later with the standard library only. Set `RTS_PYTHON` to a Python executable to override discovery. Otherwise the launcher tries `py -3`, `python3` and `python`.

```bash
export UE_ROOT="$HOME/Epic Games/UE_5.9"
bash regression.sh full --list
bash regression.sh selftest
bash regression.sh quick
bash regression.sh full --rebuild
```

| Mode | Coverage | Requirements |
| --- | --- | --- |
| `selftest` | Framework validation using temporary projects | Bash, Python and standard shell tools including awk and sleep |
| `scale` | [Large armies and endurance](Scale.md) with deterministic repeat checks | Portable and framework requirements, no editor |
| `portable` | Compile and run the standalone C++ model checks | Bash, Python and a C++17 compiler |
| `quick` (default) | Portable, framework, editor build, Unreal automation, [capability checks](Capabilities.md), [economy checks](Economy.md), [harvesting](Harvesting.md), [delivery](Delivery.md), [construction](Construction.md), [production](Production.md), [health](Health.md), [combat](Combat.md), [match outcomes](Outcome.md), [reference practice](Reference.md), [mission loading](Missions.md), [rosters](MissionRosters.md), [mission state](MissionVariables.md), [objectives](MissionObjectives.md), [regions](MissionRegions.md), [triggers](MissionTriggers.md), [actions](MissionActions.md), [authoring](MissionAuthoring.md), [mission integration](MissionIntegration.md), [gamepad input](Gamepad.md) and PreciseMove | UE 5.9 and the native development toolchain |
| `dedicated-editor` | Framework, editor build, headless authority with two remote players and a separate Northern Pass session | UE 5.9 Editor and loopback port 17861 |
| `deployment` | [Server bundle and recovery](#dedicated-deployment) with two native clients | Win64 native targets or matching archives with `--skip-build`, loopback port 17878 |
| `dedicated` | Framework, [native role archives](Dedicated.md) and sandbox and Northern Pass sessions | Windows Server and Client capable UE 5.9 or existing archives with `--skip-build` |
| `package` | Framework checks, Native Development archive and [packaged-game checks](Packaging.md) | Native UE 5.9 build tools, graphics and loopback port 17860 |
| `lan-host` / `lan-client` | [Paired multiplayer checks](CrossPlatform.md#windowsmac-match) from existing archives | `RTS_HOST_IP`, matching builds and a reachable port |
| `performance` | Portable checks, framework tests, editor build, movement checks and [performance baseline](Performance.md) | Quick prerequisites, graphics and loopback port 17859 |
| `full` | Quick plus movement and selection viewports, headless and rendered multiplayer, late joining and a rendered reference match | Quick prerequisites, graphical desktop and local networking |

For MSVC, start Bash from an x64 Visual Studio developer prompt. Alternatively the portable checks use CXX or c++ on PATH. To run only the C++ checks without Python, use [bash check.sh](../check.sh).

- **Normal build.** Close the editor and running game. Quick, full and performance use Build.bat on Windows and the native Build.sh on Mac and Linux for incremental Development Editor builds.
- **Fresh build.** On Windows add `--rebuild` to use Rebuild.bat, which cleans and rebuilds the project editor target. This does not rebuild the entire engine or package a game.
- **Existing binaries.** Use `--skip-build` only with current editor binaries or, for the package suite, an existing native archive. This omits the build stage entirely. It cannot be combined with `--rebuild`.
- **Preview.** Add `--list` to print the planned labels, time limits and script paths without running checks. Explicit skip-build runs omit the build from the plan.

The full run discovers the quick and full scripts and checks the required stage list. The [display stage](Display.md) starts eight separate rendered processes in sequence. Allow extra time on slower machines with `--timeout full-display=600`. Movement, selection and rendered multiplayer retain their 1600 × 900 reference. Network scenarios run sequentially on loopback ports 17857, 17858, 17861, 17863, 17864, 17865, 17866, 17867, 17868, 17869, 17874, 17875 and 17876 by default. Use `RTS_TEST_PORT` for a different free port. Avoid concurrent runs in the same working tree because builds and ports are shared. See [manual acceptance](Testing.md) for physical input and visual inspection.

## Control timeouts

The editor build gets 1,800 seconds, package-build gets 3,600 seconds and dedicated-build gets 86,400 seconds. Dedicated editor and deployment each get 480 seconds. Native dedicated gets 720 seconds, quick-campaign and quick-persistence each get 600 seconds and package-smoke gets 1,200 seconds. Other stages get 360 seconds. Supply a whole number from 1 to 86,400. A named override takes priority over a global limit, regardless of argument order. Use stage labels from `--list`.

```bash
bash regression.sh portable --timeout 90
bash regression.sh full --timeout 420 --timeout build=2400 --timeout full-snapshots=180
```

The outer limit covers the complete stage, including startup and shutdown. Individual scenarios can still have shorter internal limits. A larger timeout does not extend their fixture windows.

The [process supervisor](../Tests/Regression/processes.py) places each stage in a private Windows Job Object or POSIX process group. A launch gate keeps the stage from starting tests until containment is ready. Cleanup targets that stage's descendants, including background game processes. It does not search for or close other editor windows.

## Read the report

Each run prints a unique directory under `Saved/Regression`. Preserve the entire directory when investigating a failure. The runner does not purge prior runs. These files are ignored by Git.

| File | Contents |
| --- | --- |
| `context.txt` | Suite, build mode, engine path, and Git revision and working tree when Git is available |
| `results.json` | Planned stages, overall status, completed stage records and final failure count |
| `results.tsv` | Spreadsheet summary of status, seconds, stage label and log filename |
| `<stage>.log` | Combined stdout and stderr, including failure notes |
| `<stage>/` | Stage-specific artifacts, including Unreal logs, captured output, host/client traces and screenshots when produced |

JSON is replaced atomically after each completed stage. A stage record includes `stage`, `result`, `seconds`, `timeout_seconds`, `exit_code`, `reason`, `log` and `artifacts`. Paths are relative to the run directory. An absent process exit code is represented by null. Archive the run directory even when a CI step fails. Only an overall PASS is a successful finished run.

| Result | Meaning and response |
| --- | --- |
| PASS | All checks in this stage passed. |
| FAIL | The child returned nonzero. Inspect the log tail and the stage directory. |
| ERROR | A required tool, fixture or file was missing, or the stage could not start. Check the reported dependency and PATH. |
| TIMEOUT | The stage exceeded its limit. Check the last output and artifacts before raising the timeout. |
| SKIP | The editor or package build did not pass. Fix the build before running dependent tests. |

The runner returns 0 on success, 1 for a failed suite, 2 for invalid arguments or a missing Python prerequisite, and 130 for a handled keyboard interrupt. Startup errors can occur before a report directory is created. Independent checks continue after failures. A failed build blocks the remaining editor or packaged game stages so stale binaries cannot produce misleading results.

## Test the framework

Run `bash regression.sh selftest` after changing runner behavior. The [self-tests](../Tests/Regression/test_runner.py) cover discovery, limit precedence, invalid arguments, unique reports, dependency failures, build blocking, retained evidence, continuation, timeout cleanup, Unreal results, display evidence, performance samples, packaged files and screenshot dimensions. They create temporary projects and use controlled failures without launching Unreal.

## Gamepad coverage

[quick-gamepad](../Tests/Regression/quick/gamepad.sh) navigates the controller menu and completes all three integrated missions through Enhanced Input. The [gamepad tests](Gamepad.md#automated-coverage) also exercise the packaged game and dedicated server. Reserve time for three extra game launches. Use `--timeout package-smoke=1200` on slower machines. Keep [physical device acceptance](Testing.md#phase-412-gamepad-support) separate.

## Add coverage

1. **Simulation rules.** Add assertions to [Tests/model.cpp](../Tests/model.cpp), invoke the new test function from main and run `bash regression.sh portable`.
2. **Unreal integration.** Register an automation test in the runtime module under `WITH_DEV_AUTOMATION_TESTS` with a unique name beginning with `RTS.`, for example `RTS.Economy.Reservation`. The runner automatically discovers it. The manual editor equivalent is `Automation RunTests ^RTS.`. The [result checker](../Tests/Regression/automation.awk) requires every discovered test to finish successfully. Add permanent test names to its baseline when you want removal or renaming to break the suite.
3. **Gameplay scenarios.** Save a deterministic fixture under Scripts. Copy [precise-move.sh](../Tests/Regression/quick/precise-move.sh) and change the fixture and expected observations. Its five checks cover movement, queue order, stopping, idle state and script completion. For scenarios with RTSWait, allow time for simulation ticks and omit immediate Quit.
4. **Other integration checks.** Put a new Bash file in `Tests/Regression/quick/` or `Tests/Regression/full/`. No registration or executable bit is required. Each file runs from the project root under Bash with `-euo pipefail`. Use `RTS_CASE_DIR` for stage artifacts. Return a nonzero status if the expected behavior is absent. Confirm discovery with `bash regression.sh full --list`.

### Example extension

Save the following as `Tests/Regression/quick/starter.sh` to check the default map's first committed snapshot. The [editor helper](../Tests/Regression/ue.sh) supplies the project, local user directory and log capture.

```bash
source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=12 \
  "-ExecCmds=RTSPause,RTSStep,RTSNetEntities,Quit"
grep -F 'Snapshot tick=1 entities=1' "$RTS_CASE_DIR/output.txt"
grep -F 'Net #1 owner=' "$RTS_CASE_DIR/output.txt"
```

Use exact log assertions for stable outcomes and avoid depending on player numbers or elapsed wall-clock time. Check a new case once with an intentionally incorrect expected value to verify that it can fail.
