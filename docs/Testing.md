# Regression and acceptance checklist

## Editor binary compatibility

Run `bash regression.sh selftest`. Temporary fixtures cover first builds, incompatible plugin IDs, invalid manifests, missing files, compiler exit codes, post-build verification, recovery and packaged launch bypass.

- [ ] With `RTS_ARCHIVE` unset, build with one engine and confirm the final verification prints its build ID.
- [ ] Point `UE_ROOT` at a second installation with a different build ID. Run `bash play.sh ThoseInfernalFey`. Expect both IDs and a nonzero exit before any editor dialog.
- [ ] Restore the original root and launch again. See [Switching Unreal installations](CrossPlatform.md#switching-unreal-installations) to rebuild with another installation intentionally.

## Phase 10.2 — Trustee art

- [ ] Use the [camera and movement checks](../Games/ThoseInfernalFey/Documentation/Art.md#inspect-in-game) in the editor and packaged game. Inspect the pick, lantern, pack, cap, grounded boots and selection ring.
- [ ] Compare the two-player-color captures in `fey-editor` and `fey-packages`. Confirm both retain the painted body. The scripted opponent is only present in this test.
- [ ] Inspect `Windows/Package.json` for the seven expected assets. Check that no concept image or retired unit is present.

## Phase 10.1 — game project

- [ ] Follow the [project guide](../Games/ThoseInfernalFey/Documentation/Project.md) to launch the Proving Ground. Check one selectable Trustee and no opponent.
- [ ] Run `RTSRun TIFPatrol` on a fresh start. Confirm #1 reaches (520, 0, 0) at tick 23. Save with `RTSSave Trial` and quit.
- [ ] Launch `bash play.sh manifest CourierKit`, run `RTSRun CartRoute` and save to the same slot. Use a disposable slot if Trial already exists.
- [ ] Quit, run `bash play.sh load Trial ThoseInfernalFey` and confirm `RTSPosition 1` shows the Trustee at the patrol destination.
- [ ] On Windows, start the independent executable without arguments. Check that the patrol works and `RTSRun CartRoute` is unavailable.

## Phase 10.0 — design foundation

Run `bash regression.sh fey-design` from the repository root. Expect three passing stages. Check `design/openings.json` for a Tier 1 path to `dust` through `ring` and `ritual` and to `flame` through `brazier`. Neither opening may need a Tier 2 unit. Verify `wishwright` appears in Tier 2 and `balorite` in Tier 3.

The [design cases](../Games/ThoseInfernalFey/Documentation/GameDesign.md) cover the purchase cap and roster. During 10.5, test two concurrent purchases for the final slot, insufficient funds, disable effects and compare production, and save and restore a suppressed Ring. These runtime checks are pending.

## Phase 9.15 Integration

1. From a native desktop session, set `UE_ROOT` to the writable UE 5.9 installation. Use a Python environment with Pillow. Follow the [integration guide](Phase9Integration.md) to run `bash regression.sh phase9`.
2. Check `results.json` for a passing suite with every stage present. Inspect `phase9-evidence/integration.json` and compare its contracts, reference hashes and movement checkpoints across hosts.
3. On Windows check all four `rejected` entries. Inspect the corresponding `foreign-*.log` files for both rejections and identical state before, between and after the attempts. The original slots should still be in the archive's shared profile directory.
4. Run `bash regression.sh selftest` after changes to the gate. The negative tests reject skipped stages, changed game or movement results, registry drift, missing rejection messages and state changes.

## Phase 9.14 Reference games

- [ ] Follow the [reference games guide](ReferenceGames.md) and start each demonstration in a fresh game.
- [ ] Courier visits (260, 0) before (260, 260). Intercept records both moves and attacks with zero rejected AI orders.
- [ ] Rolling Mill rejects the opening order. Two conversions fund one cart and leave 50 Scrap and zero Plate.
- [ ] Create a fourth package with a fresh profile from RuleKit. Confirm victory by `firstrig` with 425 Metal.
- [ ] Run `bash regression.sh architecture` on Windows. Check `RTS.Foundation.ReferenceGames` and the four matching editor and package results in `reference-games/games.json`.

## Phase 9.13 Independent packages

- [ ] Run `bash package-game.sh Desk Field` and wait for verification. Compare each `Windows/Package.json` with the [package guide](IndependentPackages.md).
- [ ] Copy each Windows folder to a different location. Start each root executable with no options. Check the default game and run the example commands.
- [ ] Save `RTSSave Shared` in each game and choose different master volumes. Restart, run `RTSLoad Shared` and `RTSAudio` in each and verify the expected game state and volume.
- [ ] Run the full Windows architecture suite and check `RTS.Foundation.IndependentPackages` and `independent-packages`.

## Phase 9.12 Extensions

- [ ] Start `bash play.sh manifest ExtensionKit` and follow the [conversion walkthrough](Extensions.md). Verify 460 Ore and 514 Water.
- [ ] Repeat in a fresh editor process with `-DisablePlugins=RTSExchange`. Verify rejection, 500 of each resource and a working base game.
- [ ] Run `bash regression.sh architecture` with a fresh Development package. Check `RTS.Foundation.Extensions` and the editor and package ExtensionLab logs for history verification and matching save and reload hashes.

## Phase 9.11 Dynamic interfaces

- [ ] Launch `bash play.sh manifest InterfaceKit` and select the Assembly Bay. Use the arrow buttons or square brackets to cycle through five pages and wrap back to the first. Check held balances and prices.
- [ ] Hover over Recruit Surveyor. Check the explanation and confirm that recruiting spends 1 Ore and 15 Ink. Repeat with compact mode and high contrast enabled.
- [ ] With an Xbox controller, open Orders with D-pad Up, page with LB / RB and highlight Recruit with the D-pad. Confirm with A. Reopen and back out with B. Verify that no extra unit is queued.
- [ ] Try [Field and Research](DynamicInterfaces.md#compare-the-other-catalogs). Preview a Relay Forge site, cancel it, then confirm a valid site. In Research verify that the disabled Recruit action explains the rule and cannot reserve funds through mouse or gamepad input.
- [ ] Run `bash check.sh` and the [architecture suite](Regression.md#architecture). Require `RTS.Foundation.DynamicInterfaces` and the editor and package InterfaceLab logs.

## Phase 9.10 Generalized AI

- [ ] Launch `bash play.sh manifest PlannerKit` and enter `RTSRun PlannerTrial`. Check that Prospector gathers before training. The script leaves the simulation paused.
- [ ] Run `RTSAIStatus` and `RTSSnapshotCheck`. Expect a strategic report and schema 17. Save with `RTSSave Planner`, advance with `RTSStep` and restore with `RTSLoad Planner`. Compare `RTSStateHash` before saving and after loading.
- [ ] Exit and launch `bash play.sh manifest PlannerKit PlannerLab Patrol`. Repeat the script and verify DeckPatrol moves before engaging. Check that it has no strategic report.
- [ ] Run `bash check.sh` and the [architecture suite](Regression.md#architecture). Require `RTS.Foundation.CatalogAI` and matching `planner_hashes` on both targets. See the [authoring guide](GeneralizedAI.md) for profile limits.

## Phase 9.9 Scenario and world composition

- [ ] Run `bash play.sh manifest ScenarioKit`. Pause with `RTSPause`. Use `RTSMissionValidate`, `RTSMap` and `RTSPosition 1`. Expect SupplyLine on CrossDeck with type 407 at (0, −1500, 0).
- [ ] Run `RTSSave Route`, `RTSStep` and `RTSLoad Route`. Compare `RTSStateHash` before saving and after loading.
- [ ] Exit and repeat with `bash play.sh manifest ScenarioKit ScenarioLab LongSupply`. Check the same mission on LongDeck with the starter at (−2500, 0, 0) and `RTSPosition 2` at (−2100, 0, 0).
- [ ] Try [CrossRush and SplitWatch](Scenarios.md#try-the-examples). Check the timed Stockpile goal with `RTSObjectives` and the passive East seat with `RTSMissionRoster` respectively.
- [ ] Run `bash check.sh` and the [architecture suite](Regression.md#architecture). Require `RTS.Foundation.Scenarios` and four matching editor/package results in `scenario_hashes`.

## Phase 9.8 Rules and conditions

- [ ] Run `bash check.sh`. Check rejection without spending, cancellation after the rule changes, restoration, replay, simultaneous qualification and elimination priority.
- [ ] Run `bash regression.sh architecture` with a fresh Development archive. Check `RTS.Foundation.Conditions` and the editor and packaged RuleLab logs under `presentation-compare`.
- [ ] Follow the [RuleKit walkthrough](Rules.md) from tick zero. Expect two early rejections, no hold, Permit at tick 7, FirstRig at tick 15, 425 Metal and a schema 9 snapshot. Check `rule_hash` in `comparison.json`.
- [ ] In a temporary catalog draft, assign an unknown study ID or 17 tests to one rule. Validation must fail.

## Phase 9.7 Actions and orders

- [ ] Run `bash check.sh`. Check the shared order group for matching planner and player outcomes, including a restricted factory move, foreign ownership and replay.
- [ ] Run `bash regression.sh architecture` with a fresh package. Check `RTS.Foundation.Orders` and both OrderLab runs per target in `presentation-compare`.
- [ ] Follow the [OrderKit walkthrough](Orders.md). Verify three inputs through tick 13 and compare the native and scripted state hashes.
- [ ] Try `RTSOrderOn Deploy 1` and `RTSOrder Advance`. Both should reject the target form without queuing an order.

## Phase 9.6 Entity composition

- [ ] Run `bash check.sh` and `bash regression.sh architecture` with a current Development archive. Check `RTS.Foundation.Composition` for the key remap and rejection of conflicting or incomplete parts.
- [ ] Follow the [AssemblyKit walkthrough](EntityComposition.md). Verify the shared damage value of 9, production duration of 8 and restored hash in both AssemblyLab logs under `presentation-compare`.
- [ ] In a temporary copy of FieldRig, remove Treads. Validate that a stationary worker fails and that restoring Treads clears the error. Check that Workshop still runs using its flat definitions.

## Phase 9.5 Resources and economy

- [ ] Run `bash check.sh` and the [architecture suite](Regression.md#architecture). Check `RTS.Foundation.ResourceCatalogs` for catalog validation and assets.
- [ ] Follow the [market instructions](Economy.md#resource-catalogs) at sizes 1, 2, 6 and 15. Confirm that quotes, held amounts and refunds match across a standalone save and restore.
- [ ] Under `full-markets` compare each host and client log. The client reserves and refunds every price component. The host must receive no client receipt.
- [ ] Check ReserveRoute travel and resume for 100/100 Parts. Inspect the packaged Market15 log for the last resource after restoring and refunding.

## Phase 9.4 Configurable systems

- [ ] Run `bash check.sh` and `bash regression.sh architecture` against a fresh package. Check `RTS.Foundation.Systems` and `quick-systems` for the [three profiles](Systems.md).
- [ ] In the editor and package QuietWorkshop logs, check that entity 3 stays at 90/90 health, entity 2 has no attack target or cooldown, and the attack is rejected again after loading the saved match.
- [ ] Verify ManualDefense and BasicBattle both start BastionWatch. Only BasicBattle assigns Sentinel. Both snapshots use schema 3. QuietWorkshop on Ridge uses schema 4.
- [ ] In a temporary manifest leave AI on with combat off. Confirm validation fails. Restore a valid configuration before cooking.

## Phase 9.3 Registries and dependencies

- [ ] Run `bash regression.sh architecture` with a fresh archive. Check `RTS.Foundation.Registries` and content validation for all six manifest examples.
- [ ] Launch [both Arena bindings](Registries.md#try-the-examples). Confirm the NorthPack and SouthPack choices resolve to PolarField and CinderField respectively. Compare the four Ridge hashes at ticks 22 and 23.
- [ ] Inspect `full-registries/host/output.txt` for rejection followed by admission. Check `child/output.txt` for the incompatibility message and `client/output.txt` for East and a matching snapshot.
- [ ] Verify direct game launches still work without a manifest. Review the [versioning rules](Registries.md#multiplayer-compatibility) before publishing changed assets.

## Phase 9.2 Game manifests and configuration

- [ ] Run `bash regression.sh architecture` with a fresh archive. Check `RTS.Foundation.GameManifests` for version, dependency, access and launch cases and `EditorTools` for links.
- [ ] Confirm the [three manifests](GameManifests.md) pass content validation. Select ReferencePair in the editor workspace and launch its saved default. Check CinderField on Ridge.
- [ ] Check editor and package logs for both Patrol and Ridge selections. Verify that the direct game controls win Patrol and that Ridge hashes match the baseline.
- [ ] Host `bash play.sh host-manifest StrategyKit IronFront Duel` and join from another instance. Check that a standalone Duel launch fails.

## Phase 9.1 Modular engine architecture

- [ ] Run `bash check.sh`. Confirm that the independent authority executable succeeds before the model tests. Run `bash regression.sh scale` for the two deterministic scale passes.
- [ ] Run the [architecture suite](Regression.md#architecture). Verify the module dependency report and inspect `modules/server/engine.log` for a ready dedicated authority without local presentation.
- [ ] In `modules/travel/engine.log` check local presentation startup and shutdown, one authority match and return to the reference menu.
- [ ] Confirm save recovery, replay, multiplayer filtering, the four capture controls and both Phase 8 reference hashes remain valid.

## Phase 9.0 Architecture audit and generalization foundation

- [ ] Run the [architecture suite](Regression.md#architecture). Inspect `results.json` for failures and skipped stages. Confirm the dependency report lists both modules and no errors.
- [ ] Review `review_sites` with the [audit](GeneralizationAudit.md) before introducing new defaults. Test changes to portable boundaries with deliberately invalid includes.
- [ ] Verify the SplitOrders host, remote player and observer see only permitted rows. Confirm saved state and replay continuity.
- [ ] Check all four Patrol pairs. Expected active markers at notice delivery are Ridge, Beacon, Extraction and then none. Inspect the transition screenshot and compare the captured and control intervals.
- [ ] Confirm both Ridge hashes match the [Phase 8 baseline](EngineArchitecture.md#contracts-frozen-for-90) in both games and both targets. Repeat natively on each available platform.

## Phase 8.15 Integration

- [ ] Run the [integration suite](PresentationIntegration.md) on the target host. Record the platform, build revision, graphics API and archive path with the report.
- [ ] Inspect all four Patrol captures. Compare the header, health and selection, map markers and command labels within each game. Check text clipping, missing meshes and incorrect colors. Captures can show different moments of travel.
- [ ] Check both Ridge samples across all four runs. Investigate configuration differences before accepting any hash mismatch.
- [ ] Repeat an unusual frame timing result with other workloads stopped. Keep all reports and compare like hardware and graphics settings.
- [ ] Open the packaged ReferenceField menu, test selection and return, then listen to Ridge effects on the target device. Automated comparison disables audio.

## Phase 8.14 Reference content and validation

- [ ] Run `bash play.sh menu ReferenceField`. Verify exactly two games, with Polar Field and Patrol selected. Launch Ridge and return to the menu. Confirm Ridge stays selected.
- [ ] Use Standard settings and complete Patrol in each game via the [tactical map](TacticalMap.md). Check the vehicle appearance, HUD scale and map extents against the [captures](ReferenceContent.md). Expect victory at Extraction in both.
- [ ] In a fresh Ridge session for each game, run `RTSRun Effects`. Check the shot, impact and healing cues and listen with audio enabled. Compare the state hashes at ticks 22 and 23 using the guide.
- [ ] Repeat from a fresh Development package and verify menu return and both scenarios without the editor.

## Phase 8.13 Authoring

Use the [authoring guide](Authoring.md) in a built Unreal Editor.

- [ ] Open **Window → RTS Workspace** and preview **PatrolWide**. Click slot 3 and confirm its number. Probe the map from bottom to top and check that Y increases.
- [ ] Select **RidgeContrast**. The previous preview clears. Preview the 1024 × 768 layout and compare contrast, grid and caption size with the guide.
- [ ] On a duplicate, change the width. Confirm the view changes only after another **Preview**. Enter a missing entry ID and check that the error clears the canvas. Restore the ID and save the duplicate.
- [ ] Edit a linked preset without saving. Check that **Preview** accepts a valid draft and **Test saved** identifies the unsaved dependency. Restore and save the preset.
- [ ] Test each saved example, close each game and verify separate user directories under `Saved/PreviewRuns`. Verify that your usual settings still apply on a normal launch.
- [ ] Preview HighRidge and ScoutMotion, then **Hide preview**. Check that inspecting assets leaves their packages clean.
- [ ] In a fresh cook, verify that neither preview asset ships and the games and settings remain available.

## Phase 8.12 Multiplayer Interface

- [ ] Run `bash regression.sh presentation`. Check `RTS.Foundation.MultiplayerUI` and `full-multiplayer-ui`. Compare the tick, winner and objective on both HUDs in the stage logs.
- [ ] Follow [Start a two-player match](MultiplayerUI.md#start-a-two-player-match). Test both loopback and a separate LAN computer. Record platform, build, port and input device. Confirm Arena opens with fog off and observation enabled.
- [ ] Try an empty address, `192.168.1.999`, `127.0.0.1?listen` and port `65536`. Check that the menu stays open and the player can correct the entry.
- [ ] Join as an observer from a third window. Verify that observing takes no player seat and grants no unit control. Start a new Hidden crossing lobby and confirm that it initially denies observers.
- [ ] Confirm that changing a lobby rule clears readiness. Ready both players, start, gather, build, train and destroy the opposing headquarters. Check the outcome on both machines.
- [ ] Press F10 during play and resume. Verify that the clock continues while the prompt is open. Have the host leave, reopen a lobby and use **Retry** on the disconnected client. Verify a new lobby and fresh match identity.
- [ ] Repeat with a fresh Development package, physical mouse, keyboard and controller. Use a keyboard for entering the LAN address. Check focus, clipping and recovery after a mistyped address.

## Phase 8.11 Settings and Accessibility

- [ ] Run `bash regression.sh presentation`. Check `RTS.Foundation.Settings` and `full-settings`. Inspect the two screenshots under `full-settings/Saved/Screenshots` in the report directory.
- [ ] Follow [Try Comfort](Settings.md#try-comfort). Change a value, cancel, then reopen with F7. Confirm the previous value remains. Repeat with Apply & save and restart the game.
- [ ] Switch between compact and full HUD sizes in Survey Lab. Rotate the camera and test both wheel directions. Resize the window and finish Patrol using map orders. Confirm settings clicks do not issue gameplay commands.
- [ ] In a dialogue mission, compare all three subtitle sizes. Check line wrapping at 1024×768 and 1920×1080. Toggle captions and verify the dialogue clock continues.
- [ ] With a physical controller choose **Menu → Controller settings → Settings & accessibility**. Verify D-pad navigation, confirm and back, including after a button swap. Confirm applying Standard preserves controller bindings and audio volume.
- [ ] In multiplayer, change one player's settings. Verify the other display stays unchanged, the clock advances, and high contrast uses crosses only for visible other-player contacts.
- [ ] Repeat in a fresh Development package. Restore Standard when finished. Record platform, resolution, input device and any clipping or unintended orders.

## Phase 8.10 Tactical Map

- [ ] Run `bash regression.sh presentation`. Check `RTS.Foundation.TacticalMap`, `full-tactical-map` and `full-tactical-sight`. Inspect `full-tactical-map/<width>/Saved/Screenshots` in the report directory.
- [ ] Follow the [Patrol walkthrough](TacticalMap.md#finish-patrol-from-the-map) with the mouse. Win in Tactical Lab and Survey Lab. Resize between orders. Confirm the camera centers without moving the unit and right-click issues one move.
- [ ] Rotate the camera, queue a second destination with Shift and check that map orientation stays fixed. Click the blank area above the Survey grid. Verify no order, camera jump or selection change.
- [ ] In Industry, select the completed factory. Set a rally point on the grid and train a unit. Confirm the unit leaves for that point. Arm a command and right-click to cancel it.
- [ ] Host Survey Lab on Ridge, join locally, then compare Pass using the [two-terminal steps](TacticalMap.md#configure-a-game). On Ridge verify that the host position stays hidden. Compare memory enabled and disabled after losing sight of a known contact in a scenario with intelligence retention.
- [ ] Check **Game / TacticalLab → Related → TacticalMap / SectorMap** in RTS Workspace. On disposable copies try an invalid extent and a missing HUD. Check that Command Lab retains its previous layout.
- [ ] Repeat on a fresh Development package. Record OS, viewport, input device, game, entry, orders, outcome and discrepancies.

## Phase 8.9 HUD

- [ ] Run `bash regression.sh presentation`. Confirm `RTS.Foundation.CommandHUD` and `full-hud` pass. Check the screenshots under `full-hud/<entry>/Saved/Screenshots` in the report directory.
- [ ] Launch `bash play.sh menu`. Choose **Command Lab** and follow [Defense](HUD.md#win-defense) with the mouse. Check the selected soldier, target ID, health bars and victory banner. Confirm the command buttons disappear at the result. Return to the library with F10.
- [ ] In **Compact Lab** play [Industry](HUD.md#win-industry). Try building on an occupied site. Confirm a failed preview cannot be committed. Right-click to cancel. Gather, preview an open site, confirm and train. Verify the delivery counter, costs, queue and victory.
- [ ] In [Patrol](HUD.md#win-patrol) move to all three markers in order. Use O to cycle the objectives panel. Click empty space on the command bar and verify that selection does not change.
- [ ] Compare 1280×720, 1024×768 and a widescreen window. Check button hit areas after resizing. Switch between pointer and controller. Confirm the controller overlay and pointer controls do not overlap.
- [ ] In RTS Workspace inspect **Game / CommandLab → Related → HUD / FieldOrders**. Validate an invalid ID, dark accent and zero construction key on a disposable copy. Confirm a game without a HUD profile retains its previous controls.
- [ ] Repeat with a fresh packaged Development game. Record platform, display size, input device, mission result and any missed or duplicated orders.

## Phase 8.8 Front End

- [ ] Run `bash regression.sh presentation`. Check `RTS.Foundation.FrontEnd` and `quick-front-end`. Review the [front-end guide](FrontEnd.md) for expected screenshots.
- [ ] Start `bash play.sh menu`. Use the mouse to reach both ends of the list. Confirm **Iron Front** offers only **Defense**. Select **Play scenario**, click **Library**, choose **Resume** and check that gameplay continues. Repeat and choose **Leave**.
- [ ] Start `bash play.sh menu Showcase`. Use Left and Right to choose **Pass** in Audio Lab. Press Enter, then F10 and Esc. Reopen with F10 and press Enter. Confirm **Pass** remains selected.
- [ ] Choose **Northern Expedition**. Check **Story** starts the campaign and **Training** runs the mission independently. Restart Training in Mission Control and return to the same selection.
- [ ] With the Xbox Series S controller, navigate using the D-pad. Press A to play. Select **Game library** in Mission Control, cancel with B and repeat with A to leave. Try the View + Menu shortcut. Record the controller, connection, platform and any double inputs or lost focus.
- [ ] Check both 1280×720 and 1024×768. Confirm readable selections, button hit areas and focus after clicking empty space. Cancel **Quit** once, then confirm it closes the application.
- [ ] Validate a disposable menu with a repeated game ID or unavailable default. Confirm an unknown menu shows a diagnostic without starting a match.
- [ ] Repeat using a fresh Development archive. Launch the normal sandbox and confirm **Strategies** remains available. Check host and join launches skip the standalone library.

## Phase 8.7 Audio

- [ ] Run `bash regression.sh presentation`. Check `quick-audio` for the offline stereo measurements and `full-audio` for client visibility on both layouts.
- [ ] Use stereo headphones or speakers at a comfortable level. Launch `bash play.sh game AudioLab Pass`. Note the original `RTSAudio` levels and mute flags. Use low, nonzero unmuted levels for the [listening demo](Audio.md#listen-to-the-demonstration).
- [ ] Enter `RTSRun Audio` once and close the console. With the initial camera, confirm the left then right impacts, recovery, discharge and final latch. After eight seconds expect `fire=1 impact=3 heal=1 complete=1`. Wait for `active=0`.
- [ ] Enter `RTSMute Combat 1` and relaunch. Confirm the setting persists. Repeat the script and listen for only recovery and completion. Check that visual effects still appear.
- [ ] Unmute Combat and relaunch. Try `RTSEffects 0` before the script. Confirm audio still plays. Repeat in a fresh session with the camera farther away and listen for attenuation.
- [ ] Restore the original mix, visual settings and any device levels you adjusted. Record platform, output device and any missing or reversed cues.
- [ ] On a disposable copy of AudioLab, bind the same cue twice. Confirm validation fails. Also try a missing clip and an outer radius equal to the inner radius.

## Phase 8.6 Effects

- [ ] Run `bash regression.sh presentation`. Check `RTS.Foundation.Effects`, `quick-effects` and `full-effects`. Inspect the Ridge and Pass client logs for one and two impacts respectively.
- [ ] Follow the [EffectsLab guide](Effects.md#try-the-examples). Compare both scripts in fresh games with the captures. Step until each burst expires and resume play.
- [ ] With the combat example paused, enter `RTSEffectStats`, `RTSEffects 0` and `RTSEffects 1`. Confirm that active bursts clear immediately and reappear only on new changes. Verify that units remain selectable.
- [ ] Inspect the four assets through **Related** from EffectsLab. On a disposable copy, bind two Fire definitions or clear an array entry. Expect validation errors. Recheck an existing game with an empty effects list.
- [ ] In a fresh Development package, repeat the examples and verify active counts. Record the platform and build.

## Phase 8.5 Terrain

- [ ] Run `bash regression.sh presentation`. Confirm `RTS.Foundation.Terrain`, `quick-terrain` and `full-terrain` pass.
- [ ] [Compare Ridge and Pass](Terrain.md#compare-the-routes) in fresh standalone games. Check the initial visibility report and the Surveyor route against the captures.
- [ ] [Inspect the two placement previews](Terrain.md#inspect-an-order). Right-click the teal hill with a Surveyor selected and check its Z. A click on the amber ridge must leave it outside the cliff.
- [ ] Join a host on each layout. Compare `RTSTerrain 0 0` and `RTSVisibility 1` on player two. Verify that the ridge hides the host and the opening reveals it.
- [ ] Duplicate a terrain and map, remove a corner, offset the grid or move a start onto a cliff. Validate after each edit. Leave Terrain empty on the original AtlasLab maps and check that free movement still works.

## Phase 8.4 Worlds and maps

- [ ] Run `bash regression.sh presentation`. Check `RTS.Foundation.Worlds`, `quick-worlds` and `full-worlds`.
- [ ] [Launch AtlasLab](Worlds.md#play-atlaslab) and inspect `RTSMap` and `RTSPosition 1` in both layouts. Run `RTSRun Deck` on CrossDeck. Compare the tiled floor and three models with the capture.
- [ ] Follow [Host and join](Worlds.md#host-and-join). Verify the two camera homes, owners and ability to produce a unit on each peer.
- [ ] Follow **Related** from AtlasLab to CrossDeck and RelayWorld. On disposable copies, clear the level, invert a bound, repeat a start name, overlap starter footprints and move the camera outside the world. Check each error separately.
- [ ] Launch FoundryLab without a map and confirm the original Entry starter is still at the origin. Check the AtlasLab launch again in a fresh package when available.

## Phase 8.3 Animation

- [ ] Run `bash regression.sh presentation`. Check `RTS.Foundation.Animation`, `quick-entity-catalog`, `quick-animation` and `quick-replay`.
- [ ] Follow [Inspect recoil](Animation.md#inspect-recoil). Compare the paused shooter, target, selection ring and hash before and after disabling motion. Resume and confirm further hits.
- [ ] In a fresh FoundryLab match select the Assembly Bay and train a Surveyor. Inspect `RTSAnimation 1` during production. Move the new unit and confirm the idle loop resumes after arrival.
- [ ] Follow **Related** from Surveyor to ScoutMotion. On a disposable copy try duplicate state rows, zero duration and excessive travel. Each should fail validation.
- [ ] On a listen server and client with matching content, train units and inspect the local motion controls independently. Confirm disabling motion on one peer leaves the other peer’s view unchanged.

## Phase 8.2 Entity definitions and visual models

- [ ] Run `bash regression.sh presentation`. Check `RTS.Foundation.EntityCatalog` and `quick-entity-catalog` in the results.
- [ ] Follow [Try FoundryLab](EntityCatalogs.md#try-foundrylab). Compare the five shapes and labels with the capture. Select the Surveyor, resume and move it. Confirm the Assembly Bay stays fixed.
- [ ] In a duplicate catalog test a repeated key, an absent product, a missing price and two identical starts. Validate each error separately. Restore valid values and verify that **Related** resolves both directions.
- [ ] Launch a host and client with the same assets. Check that each sees two factories, owns one and can train a Surveyor. Start a fresh native sandbox and confirm its original starter returns.

## Phase 8.1 Game themes and asset libraries

- [ ] Run `bash regression.sh presentation`. Check the themes test, identical demo hashes and dedicated startup with no renderer.
- [ ] [Launch both demos](Themes.md#compare-the-demos). Compare the worker shape, team markers and building colors. Confirm the workers remain selectable and move normally. Start IronFront and confirm the original colors return.
- [ ] Follow **Related** from EmberDemo to Ember to BasicForms. In disposable copies, test a duplicate asset ID, wrong class, private library owner mismatch and missing required slot. Each should fail validation. Clear an optional asset and check the warning and fallback.
- [ ] Check a scale-only override and a direct mesh replacement. Verify the latter retains authored materials and pivot.
- [ ] Rebuild a fresh desktop archive and run the package suite. Inspect both demo captures. Record platform, archive path and any missing assets separately.

## Phase 8.0 Presentation architecture

- [ ] Run `bash regression.sh presentation` with UE_ROOT configured. Confirm all stages pass, including `RTS.Foundation.Presentation` and `RTS.Foundation.Visuals`.
- [ ] Follow the [profile example](Presentation.md#try-a-scale-override). Verify native fallback, a scale-only change, custom mesh, team markers, selection and label clearance. Duplicate a key and confirm validation reports the error.
- [ ] Remove a visible entity while an asset loads and check it stays absent. Seek a replay, close it and check the live view returns. Repeat after loading a save.
- [ ] Host and join Duel with matching builds. Check both peers resolve the game. Disconnect and rejoin a reserved seat. Confirm hidden entities remain absent and the seat sees its permitted units.
- [ ] Advance and retry a campaign launched from a game definition. Verify the same profile resolves after travel. Launch a direct scenario and verify the prior game style is gone.
- [ ] Repeat the override check from a freshly cooked desktop package. On a dedicated server verify that no presentation mesh loads originate from the game profile. Record platform and build separately.

## Phase 7.15 Production integration

- [ ] Run `bash regression.sh production` with UE_ROOT set. Confirm nine stages passed and inspect [the integration report](ProductionIntegration.md#reading-a-result).
- [ ] Check the tick-1 backup and tick-21 final hashes against the uninterrupted run. Confirm the corrupt primary was rejected, one input was recorded and the playback session could not advance the live match.
- [ ] Compare host and client logs for matching winner, final tick, hill control and snapshot. Check the two endurance passes have identical checkpoint digests.
- [ ] Attach the regression directory and separate platform, release archive and clean-machine results to the candidate review.

## Phase 7.14 Release engineering

- [ ] Run `bash regression.sh selftest` and review the release tests. POSIX link and mode checks run on a POSIX host.
- [ ] Follow [the release guide](ReleaseEngineering.md) for a trusted annotated tag. Confirm that manifest commit and tag object match `git rev-parse "$VERSION^{commit}" "$VERSION"` with VERSION set to the chosen tag.
- [ ] Repeat the bundle step using the original job. Confirm identical ZIP checksums and verify that an altered copy fails verification.
- [ ] Smoke-test the extracted desktop ZIP. Check both games' logs and captures in Saved/ReleaseTests. Repeat on each native target before publishing it.
- [ ] Verify separate Win64 client and server archives with the source engine. Record multiplayer and clean-machine acceptance separately.

## Phase 7.13 Game definitions

- [ ] Run `bash validate-content.sh`. Check both game assets are included and there are no errors. Run `Automation RunTests RTS.Foundation.GameDefinitions` in the editor.
- [ ] In **RTS Workspace**, select NorthernExpedition and use **Related** to visit NorthernFront and IndustrialExpansion. Check the reverse links and run **Validate all**.
- [ ] Try the [example commands](GameDefinitions.md#play-the-examples). Check Defense assigns Sentinel, Story activates NorthernFront and Training starts just the mission. Confirm standalone Duel is rejected.
- [ ] Host Duel and connect a second player with `bash play.sh join`. Verify both players reach CrownCrossing. Check `RTSGames` and use `RTSPlayGame NorthernExpedition Training` from a standalone sandbox.
- [ ] Duplicate a game in a disposable project. Break an alternate target, confirm validation fails, restore the ID and confirm it passes. Run the packaged checks on a fresh archive.

## Phase 7.12 Content validation

- [ ] Run `bash regression.sh selftest` and confirm the packaging checks pass. Run `bash validate-content.sh` and review [the report](ContentValidation.md). The baseline with both example games contains 114 definitions and three optional sequence warnings.
- [ ] On Win64 run `python Tests/Regression/validation_fixture.py`. Confirm BastionWatch fails in isolation and the working copy still passes.
- [ ] In Unreal run `Automation RunTests RTS.Foundation.ContentValidation`. Open **Window → RTS Workspace → Validate all** and compare the saved baseline.
- [ ] In a disposable strategy copy, set West Faction to an unknown ID. Check that **Validate all** identifies the strategy and missing faction. Restore the reference, validate again and discard the copy.
- [ ] When building release archives, verify validation precedes BuildCookRun and run the packaged runtime smoke checks for each target.

## Phase 7.11 Advanced editor tools

- [ ] Run `bash regression.sh selftest` and `bash regression.sh quick`. Confirm `RTS.Foundation.EditorTools` succeeds. For a focused editor run use `Automation RunTests RTS.Foundation.EditorTools` with saved sample assets.
- [ ] Follow the [workspace tutorial](Editor.md#create-a-linked-campaign) using fresh IDs. Verify the new mission links back to its campaign and switching panels retains the drafts.
- [ ] Edit the copied mission description without saving. Return to the campaign and choose **Save & Test**. Expect the mission ID in the warning and no game window. Save the mission and retry. Confirm the copied mission starts.
- [ ] Open BastionWatch, inspect Alchemists, Stronghold and Sentinel, then follow a reverse link. Run **Validate & Preview** and check the practice launch. Leave the supplied examples unchanged.
- [ ] Close and reopen the workspace. Confirm saved copies are searchable and the original three Window menu entries still work.

## Phase 7.10 Large-scale simulation

- [ ] Run `bash regression.sh scale` and inspect both passes in [capacity.json](Scale.md#interpreting-capacity). Verify that every march finishes and both passes agree on all checkpoint digests.
- [ ] Check the contested destinations case for 512 arrivals and 512 blocked routes. Confirm the one-hour scenario processed 307,200 arrivals and 73,728,000 movements.
- [ ] Confirm the portable archive test resumes 1,024 movers. In Unreal run `Automation RunTests RTS.Foundation.LargeScale` and verify both opposing armies arrive.
- [ ] Run `bash regression.sh performance` separately for the rendered stationary host, client population checks and the smaller movement samples. Record hardware and background workloads.

## Phase 7.9 Profiling and optimization

- [ ] Run `bash regression.sh performance` and check the portable indexed traffic test, framework checks and all three client population counts.
- [ ] Repeat on the same build twice with `--skip-build`. Follow [Compare repeated runs](Performance.md#compare-repeated-runs) to compare with three independent reference runs. Check traffic-on and traffic-off results separately.
- [ ] Inspect an Unreal Insights CPU trace for the authority frame, simulation and publication scopes. Capture traces separately from baseline measurements.
- [ ] Record host and build details. Include increases in tick cost, frame time, memory or network traffic alongside improvements. Recheck dense traffic and large armies in Phase 7.10.

## Phase 7.8 Dedicated server deployment

- [ ] Run the [deployment suite](Regression.md#dedicated-deployment). Record the Git revision, engine version, report path and trusted bundle manifest.
- [ ] Follow the [operator guide](../Deployment/Deployment.md) on a clean Windows x64 machine with Python and UE runtime prerequisites only. Record the OS build and installed prerequisites. Verify the bundle and start from a directory with spaces.
- [ ] Confirm a second supervisor is rejected. From two separate client machines join the selected LAN address, approve a match, move units and compare the reported player count and match ID before and after launch.
- [ ] Stop only the test game process by creating an empty stop.request next to its active server.log. Confirm the supervisor starts a fresh lobby on the same port with a new ID. Rejoin both clients. Repeat through the retry limit and confirm failed status.
- [ ] Start again. Use server.py stop and check the port is released with no automatic restart. Flip one byte in a disposable payload copy and confirm verification blocks launch. Test rollback with the intact previous bundle.
- [ ] Repeat with two enrolled public keys. Confirm a guest cannot claim a seat and that a returning commander can reconnect while the server stays running. Record evidence without collecting private keys.

## Phase 7.7 Multiplayer lobby and match configuration

- [ ] Follow [Host a match](Lobby.md#host-a-match). Confirm the host starts in West and the lobby shows an open East seat. No entities or resources should appear during setup.
- [ ] Join as an observer first, then as a second commander. Check the observer count, leader label and local control permissions. Try mouse, keyboard and controller navigation.
- [ ] Have both players ready up. Change the map, faction or starting relationship. Both approvals should clear. Try starting before the other player is ready and changing the map from the nonleader.
- [ ] Swap the guest teams, disconnect the nonleader and take the vacant seat from the observer window. Confirm the updated sides and approvals.
- [ ] Start with Divide, neutral teams and fog. Verify the starting wallets, movement around the central barrier, team relationship and private view. Confirm a single deployment.
- [ ] Repeat in a reserved lobby. Check that observing and swapping are disabled, each profile keeps its side and reconnecting before launch requires a fresh approval.

## Phase 7.6 Reconnection and late join

- [ ] Follow [Return to a running match](Reconnection.md#return-to-a-running-match). Record the initial match, owner, seat and session IDs. Start a long move and queue production. Disconnect the client while the host stays running.
- [ ] Rejoin with the enrolled profile. Expect the same match, owner and seat, a different session ID and `rejoined=1`. Verify the original entities and production progress. Check the balance and submit a new order and a trade.
- [ ] Repeat with the host paused. Verify the view appears without a tick. Check `RTSIntelligence` and `RTSNetCompare` in SilentWatch. A late guest observer in a separate, unreserved fog game must receive no private rows.
- [ ] Rejoin TwinBases after deployment. Check mission objectives, camera and account. Verify that the host logs deployment only once.
- [ ] Try a different key and a still-connected profile. Both must be denied. Repeat with the correct key after logout and check that a second reconnect succeeds.

## Phase 7.5 Player identity and sessions

- [ ] Follow the [reserved reference match](PlayerSessions.md#host-a-two-player-reference-match) instructions. Generate each profile twice and verify that its public key is stable.
- [ ] Reserve East for the host and West for the client. Confirm the two `RTSSessionInfo` outputs have different session IDs, correct owners and the same `RTSMatchInfo` match GUID. Verify each can command only its own units.
- [ ] Attempt an unsigned join and then a valid join. Confirm no extra base or account. Try a second connection using the same enrolled profile and confirm rejection while the original remains active.
- [ ] Disconnect and retry after the host records logout. Expect the same owner with a fresh binding. Restart the match and confirm fresh session IDs and the same seat assignments.
- [ ] Try a duplicate roster key and a missing roster. Both must fail closed. Run a guest game without flags and confirm normal admission. Check a schema 2 mission in reverse human slot order.
- [ ] Run [automated session coverage](Regression.md). Keep all private key files out of shared test artifacts.

## Phase 7.4 Replay viewer

- [ ] Follow [Watch a battle](ReplayViewer.md#watch-a-battle). Check the starting seat and tick, moving units and both ends of the scrub bar. Confirm playback stops at the last tick and Play starts over.
- [ ] Try each speed and step both ways with the mouse, keyboard and Xbox controller. Pan, rotate and zoom. Confirm clicks and orders cannot change the match.
- [ ] Close the viewer and compare the paused state hash and camera with the original. Repeat from a running game and check that the live clock resumes on close.
- [ ] Reopen Trial after restarting. Try a missing slot and a different map. In a fog scenario seek across first contact in both directions and check that unseen opponents disappear on rewind.
- [ ] Run the [regression cases](Regression.md). Check the packaged restore capture for readable labels and a timeline near halfway.

## Phase 7.3 Command history and determinism

- [ ] Follow the [sandbox walkthrough](CommandHistory.md#try-a-recording). Check the recorded sequence order, start and end ticks and three external inputs. Verify twice while paused and compare live hashes.
- [ ] Verify the saved file from a new game with the same setup. Check that the original terminal hash is reproduced while the new match stays at its own tick.
- [ ] Try a missing file, a damaged copy in an isolated profile and a different scenario. Check that the live game remains unchanged.
- [ ] Record a strategy game through an AI decision and a mission through a timer expiry. Verify the completed histories. Load a match and confirm that `RTSHistory` reports an empty recording.
- [ ] Run the [automated cases](Regression.md), including the portable first-divergence fixture. Expect the first mismatch at tick 5 even though tick 6 was recorded.

## Phase 7.2 Save and load

- [ ] Follow the [two-launch example](SaveLoad.md#try-it-across-two-launches). Match the saved and subsequent hash, visible units, fog, resource balances and pause state.
- [ ] Select a unit, save with a move pending, step and reload. Check that the old selection clears and the pending order executes once. Issue a new order after loading.
- [ ] Save twice under the same name at different ticks. Use `RTSSaves` and `RTSLoadBackup` to recover the earlier tick. Check that a different strategy refuses the save without changing the paused hash.
- [ ] In a standalone campaign, save a checkpoint and a match under the same name. Verify the checkpoint restarts the mission and the match restores the saved tick.
- [ ] Run the [automated save regressions](Regression.md) and confirm a network host cannot replace a live session.

## Phase 7.1 Simulation state serialization

- [ ] Run the [sandbox walkthrough](Serialization.md#check-a-running-game). Confirm both verified messages, unchanged paused hashes and exactly one tick of progress.
- [ ] In SummitRush practice, pause while units are moving. Check a snapshot and resume. Verify movement continues and the AI responds.
- [ ] On a listen server run `RTSSnapshotCheck` as host and as remote player. Only the host should receive the verification message. Verify both players retain their seats.
- [ ] Run `bash check.sh` and the [runtime regression cases](Regression.md). Check both strategy continuations, the serialization automation result and the packaged host message.

## Phase 7.0 Runtime architecture hardening

- [ ] Follow the [runtime walkthrough](Runtime.md#inspect-a-match). Confirm the compatible tuple and all three mismatch categories using 2 1 1, 1 2 1 and 1 1 2.
- [ ] In a paused sandbox compare hashes before and after submitting a spawn, then step and check the admission and processing counters.
- [ ] Connect two players. Verify a common match GUID, different owners and host-only access to simulation hashes. Start a new match and check that the GUID changes.
- [ ] With a Phase 7.0 listen server running, connect a Phase 6.15 client from a separate archive. Expect OutdatedClient and no new owner key on the server. Repeat with the matching Phase 7.0 build and verify successful admission.
- [ ] Run `bash regression.sh quick`, `bash regression.sh full` and `bash regression.sh package` for the complete editor, network and archive coverage. Keep separate evidence for cross-platform connections.

## Phase 6.15 Strategy integration and balancing

- [ ] Run `bash check.sh` and compare the six balance rows with the [scale fixture](StrategyIntegration.md#measure-simulation-cost). Record timing separately from pass or fail.
- [ ] In a paused standalone sandbox run `RTSBalance SummitRush` and `RTSBalance SummitSiege`. Verify the sandbox tick and roster stay unchanged. Expect East wins at 341 and 704. Try ArmsRace and expect a strategic AI requirement.
- [ ] Replay SummitRush with West active. Move into Ridge to interrupt the countdown. In SummitSiege verify that uninterrupted ownership alone cannot win.
- [ ] Run `bash regression.sh full` for automated practice, observer, mission, campaign and legacy coverage. Run `bash regression.sh package` to rebuild and test the Development archive.

## Phase 6.14 Strategy UI and authoring

- [ ] Open [RTS Strategy Authoring](StrategyAuthoring.md#create-or-edit-a-strategy) from Window. Duplicate CrownCrossing with a fresh ID. Check that deleting Ridge blocks validation. Restore the territory, preview, save and launch the duplicate in practice.
- [ ] From a standalone sandbox click Strategies. Scroll the list, change pages, select BastionWatch and verify the East AI and mode. Right-click to close. Check that no orders were issued by clicking menu controls.
- [ ] On a physical Xbox Series S controller use View, D-pad and B to browse and close. Reopen and launch BastionWatch with A. Verify Sentinel and Stronghold. Repeat with keyboard and mouse.
- [ ] From a fresh sandbox select CrownCrossing and press X to host. Connect a second player and confirm East receives Infernal. Capture Ridge on East. Verify both players agree on the winner and final tick.
- [ ] Confirm direct strategy arguments, the existing controller menu and mission launches still work. Repeat browsing in the packaged game.

## Phase 6.13 Game modes

- [ ] Launch [FortressDuel, LastForce and RidgeCrown](GameModes.md#play-on-entry) in separate fresh games. Check that each opens on Entry with identical starting forces and the expected mode name and objective.
- [ ] Run `RTSRun FortressDuel`. Verify headquarters loss ends the game. Run `RTSRun LastForce` in its own game. Check the log for Playing after headquarters loss and again with just the depot left, then Victory.
- [ ] In RidgeCrown, run `RTSRun RidgeCrown`. Verify `hold=1/100` after capture and `hold=100/100` at victory with both headquarters intact.
- [ ] In a fresh [two-player RidgeCrown match](GameModes.md#demonstrations-and-multiplayer), move a unit to the center. Vacate it, then return. Check that hold progress resets and restarts. Contest with the opposing soldier and check another reset.
- [ ] Let East hold alone through victory. Compare `RTSOutcome` on both machines. Expect Victory on East, Defeat on West, identical winner and tick, and a stable final `RTSNetCompare`.

## Phase 6.12 Strategic AI

- [ ] Launch [FirstStrike and TwinSpear](StrategicAI.md) separately. Check the HUD for Raider and Marshal. Leave West idle and run the matching script immediately after deployment.
- [ ] At the second sample check two research starts, two builds, one or two training orders respectively, positive gather orders, `assault=1` and zero rejections. Allow the match to finish. Check `RTSOutcome` for defeat and confirm `RTSAIStatus` stops advancing.
- [ ] In a fresh game defend the West headquarters. Verify East soldiers disappear outside sight and cannot attack hidden targets.
- [ ] Host TwinSpear with `bash play.sh host-strategy TwinSpear` and connect with `bash play.sh join`. Verify the observer cannot control East or see its economy. Compare snapshots with `RTSNetCompare`.
- [ ] Recheck GuardPost and RiverPatrol. Neither should start research or construction.

## Phase 6.11 AI framework

- [ ] [Try GuardPost and RiverPatrol](AIFramework.md#play-against-east) in separate fresh games. Verify the HUD names Sentinel and Outrider respectively.
- [ ] Run `RTSRun GuardPost` in GuardPost. Confirm one attack order and 135/150 HP both before and after withdrawal.
- [ ] Run `RTSRun RiverPatrol` in RiverPatrol. With no nearby enemies the move count increases while attacks remain at zero. Pause and verify `RTSAIStatus` counters stop.
- [ ] Host `bash play.sh host-strategy GuardPost` and join locally with `bash play.sh join`. Verify the newcomer observes and sees the profile name. `RTSIntelligence` should report zero live rows, maps and remembered contacts. Run `RTSNetCompare` and check for a match.
- [ ] Launch SilentWatch without a profile. Check that the second human can still join East and that the host reports `AI inactive`.

## Phase 6.10 formations

- [ ] [Run both examples](Formations.md#watch-a-group-cross-the-pass) in fresh games. Verify the displayed mode, 300 cm spacing, passage between the walls and three idle workers at the documented positions.
- [ ] Try the [manual column and queued wedge](Formations.md#command-a-formation). Confirm the original leg remains a column and the queued leg ends in a wedge.
- [ ] While moving, select Line and order `RTSMove 800 0 0` into the wall. Confirm rejection preserves all existing routes.
- [ ] Host `bash play.sh host-strategy LinePass` and connect with `bash play.sh join`. On East select 10, 11 and 12, enter `RTSFormation Wedge`, then `RTSMove 0 -900 0`. Verify the tip at Y −1100 and wings at Y −800. Check `RTSNetCompare` after arrival. West should still show Line.
- [ ] Try SkyPass with its original script and verify that ground and air units retain their assigned heights.

## Phase 6.9 navigation

- [ ] [Run SkyPass and StormFront](Navigation.md#compare-two-routes) separately. Check the amber ground and blue air obstacles. Verify only the unit on the obstructed plane has initial waypoints.
- [ ] Confirm StormFront reports `Traffic detour #3`. Both units should finish at X 0, Y 700 with heights 0 and 600 cm.
- [ ] Launch `bash play.sh host-strategy SkyPass` and connect locally with `bash play.sh join`. On East select workers and a soldier together. Order a crossing toward West and check that the group separates around the obstacle and retains its destination offsets. Once idle, run `RTSNetCompare` on East.
- [ ] In a new SkyPass practice session, try sending worker 2 to (0, 0, 0). Confirm the blocked goal leaves the worker outside. Soldier 4 can reach the same XY point at flight height.
- [ ] Replay [PreciseMove](Movement.md#reproduce-a-precise-move) in the standard sandbox and verify unrestricted altitude changes.

## Phase 6.8 territory control

- [ ] [Run both examples](Territory.md#try-a-capture). Check the outline and status bar, the first 25 Metal payment and Spring changing from held to contested and back.
- [ ] Host `bash play.sh host-strategy RidgeControl` and join locally with `bash play.sh join`. West selects soldier 4 and orders `RTSMove 0 -100 0`. Wait for ownership and a payment.
- [ ] East selects soldier 12 and orders `RTSMove 0 100 0`. Check `RTSTerritory` on both peers. West retains the ridge while contested. Confirm no payments for at least three simulation seconds.
- [ ] West orders `RTSMove 0 -2050 0`. Verify East captures after 40 exclusive ticks, then earns 25 Metal after another 40. Check that West receives no East payment notices.
- [ ] Join a third observer. Check that `RTSTerritory` agrees with East and `RTSIntelligence` shows zero live rows and maps. Try a normal practice launch and verify that no territory strip appears.

## Phase 6.7 intelligence and networking

- [ ] [Run the example](Intelligence.md#try-the-examples) in both strategies. Check 8 → 14 → 8 → 8 → 16 → 8 live rows and a single private map. Verify Venom is reported only in FieldReports.
- [ ] Host `bash play.sh host-strategy SilentWatch` and connect with `bash play.sh join`. On East, enter `RTSIntelligence` and `RTSNetEntities`. Confirm 8 rows, one map and no West soldier 4.
- [ ] On East enter `RTSSelect 12` and `RTSMove 0 -900 0`. Verify 4 enters the network listing. Return with `RTSMove 0 2050 0`. Check that 4 disappears from live rows while `RTSVisibility 4` temporarily reports its last location.
- [ ] After motion and memory expiry, run `RTSNetReset` and `RTSNetCompare` on East. Expect a match. Both players offer `RTSTreaty 2`. Confirm 16 rows but only one map per connection. Break the alliance and check the live rows drop back to 8.
- [ ] Join another client after deployment. Verify `RTSIntelligence` reports zero rows, maps and remembered contacts. Check that `RTSOutcome` still shows public match state and `RTSNetCompare` matches the observer publication.

## Phase 6.6 visibility and fog of war

- [ ] Run `bash play.sh strategy ScoutWatch` and enter `RTSRun ScoutWatch`. Check the [expected sequence](Visibility.md#scout-a-base), rejected blind VenomDart and the missing health result after withdrawal.
- [ ] On a fresh launch use `RTSTeleport 4 0 850 0`. Confirm East soldier 12 appears, then return with `RTSTeleport 4 0 -2050 0`. Verify its mesh and label disappear and a hollow contact replaces its map dot. Verify explored ground remains after the marker expires.
- [ ] Repeat withdrawal while paused. Step once and inspect `RTSVisibility 12`. Confirm the tick stays fixed until more steps or resume.
- [ ] In HighPass raise and lower worker 2 using the [height test](Visibility.md#example-definitions). Expect hidden, visible and hidden for worker 10.
- [ ] Host `bash play.sh host-strategy ScoutWatch` and join using `bash play.sh join`. Have East select 12 and move to (0, −900, 0). Check `RTSVisibility 4` on East, then return to (0, 2050, 0). Confirm memory expires after two seconds. Both offer `RTSTreaty 2` and verify shared vision. Break the alliance with offer 0 and check that sight separates.

## Phase 6.5 diplomacy and teams

- [ ] In a fresh `bash play.sh strategy TreatyTrials` session run `RTSRun TreatyTrials`. Check neutral rejection of VenomDart, allied Sanctuary on 12 and two winners.
- [ ] [Start two players](Diplomacy.md#try-a-treaty). West offers `RTSTreaty 2`. Both inspect `RTSDiplomacy`. Confirm Hostile until East offers `RTSTreaty 1`. Verify Neutral, then Allied after East offers 2.
- [ ] Confirm West cannot select East soldier 12 or attack it with soldier 4. Move worker 2 within 1,200 cm of 12 and cast `RTSCast Safeguard 12`. Both clients should see Sanctuary via `RTSStatus 12`.
- [ ] Have East enter `RTSTreaty 0`. Both offers reset to zero. Have West offer 3, verify play continues, then East offer 3. Both should see Victory and the same two IDs in `RTSOutcome`.
- [ ] Start `bash play.sh strategy BorderTruce`. Verify neutral teams River and Hill, rejection of offer 3 and successful withdrawal with offer 0.

## Phase 6.4 status effects

- [ ] Launch `bash play.sh strategy StatusTrials` and run `RTSRun StatusTrials` after deployment. Verify Venom reaches two stacks and the third cast extends its expiration. Check that Chill disappears first.
- [ ] Check the West soldier at 120/150 after the protected hit and 140/150 after regeneration. East should finish at 110/150. Verify both lists clear and West has 200 Energy available.
- [ ] On a fresh map cast FrostBolt at 12, then pause. Verify `RTSStatus 12` reports the same expiry while paused. Advance 40 ticks and check that the effect clears.
- [ ] Host `bash play.sh host-strategy StatusTrials` and join with `bash play.sh join`. East casts VenomDart at West soldier 4. Check the selected-unit title and `RTSStatus 4` on West. With no intervention the effect expires after three hits at 135/150 HP.
- [ ] Repeat the attack. West selects worker 2 and casts Safeguard then Purify at 4. Confirm both peers retain Sanctuary and lose Venom.

## Phase 6.3 abilities

- [ ] Launch `bash play.sh strategy AbilityTrials`. Select West soldier 4. Check `RTSAbilities` for ArcShot and SecondWind. Try `RTSCast ArcShot 2` and verify friendly-target rejection without a charge.
- [ ] Pause, cast ArcShot at 12 and step once. Expect 40 Energy held and 19 cast ticks remaining. Use `RTSCancelCast`, step again and confirm 250 Energy available and zero held.
- [ ] Resume. Fire at 12 and observe 75/150 HP after the hit and passive heal. Immediately retry and verify cooldown rejection. The remaining balance should be 210 Energy.
- [ ] On a fresh practice map run `RTSRun AbilityTrials`. Expect soldier 4 at 105/150 HP after Mend, soldier 12 at 75/150 and 190 Energy available.
- [ ] Host `bash play.sh host-strategy AbilityTrials` and join with `bash play.sh join`. On East select 12 and cast ArcShot at 4. Both peers should see 75/150 on soldier 4. Only East pays 40 Energy. Only West receives the SecondWind notice.

## Phase 6.2 upgrades

- [ ] Start `bash play.sh strategy FieldTrials`. Confirm Vanguard. Enter `RTSAttributes 5` for 150 maximum HP, 15 damage and 500 cm/s. Attempt `RTSEnableUpgrade SteelKit` before research and verify rejection.
- [ ] Run `RTSResearch Tempering`. After completion check `RTSHealth 4` for 150/180 and `RTSHealth 12` for 150/150.
- [ ] Run `RTSResearch Drill`. After completion verify both upgrades active in `RTSTechTree` and 216 maximum HP, 25 damage and 550 cm/s in `RTSAttributes 5`.
- [ ] On a fresh map run `RTSRun FieldTrials`. Check the log for soldier 18 at 216/216, then 180/180 and finally 180/216. Check that toggles leave 50 Metal and 25 Energy.
- [ ] Host `bash play.sh host-strategy FieldTrials` and join with `bash play.sh join`. Research Tempering only on East. Verify both players see the East soldier at 150/180 and West at 150/150. Only East should receive the upgrade receipt.

## Phase 6.1 research

- [ ] Launch `bash play.sh strategy ArmsRace`. Confirm Academy, three workers, 1100 Metal and 400 Energy. Run `RTSTechTree`. Expect Metallurgy available and Armaments locked.
- [ ] Try `RTSResearch Armaments` first. Check the prerequisite denial and unchanged funds.
- [ ] Enter `RTSPause`, `RTSResearch Metallurgy`, `RTSStep`, then `RTSTechTree`. Expect progress 1/40 and 50 Metal plus 25 Energy held. Wait without stepping and verify progress stays fixed.
- [ ] Enter `RTSCancelResearch`, then `RTSStep`. Verify a full refund. Use `RTSResume` to continue.
- [ ] In a fresh practice game run `RTSRun ArmsRace`. Confirm denied training at factory 17, both completions, one soldier (18) and final balances of 50 Metal and 25 Energy with no holds.
- [ ] Host `bash play.sh host-strategy ArmsRace` and join from a second process with `bash play.sh join`. Research only on East. Check both trees and balances. West must still require both technologies and retain its opening funds.
- [ ] Launch BorderClash separately. Check that `RTSTechTree` reports no tree and training needs no research.

## Phase 6.0 factions

- [ ] Launch [BorderClash](Factions.md) in practice. Check the Fey label, 650 Metal and 350 Energy. Inspect units 4 and 12 for scout and soldier respectively.
- [ ] Run `RTSRun BorderClash`. Check the denied outpost, accepted factory and single 600 Metal / 200 Energy reservation.
- [ ] Launch with `-RTSPractice -RTSWestFaction=Infernal`. Select worker 2 and run `RTSBuild 11 -600 -1150 0`. Confirm construction starts and the unspecified opponent uses Reference.
- [ ] Host BorderClash and connect a client. Confirm East receives Infernal and 700 Metal / 250 Energy even if its local command line requests Fey.
- [ ] Verify original practice and a campaign without faction arguments. Rebuild the archive and repeat the faction script in a packaged Development game.

## Phase 5.12 campaign integration

- [ ] Use [SignalChain](CampaignIntegration.md) in separate editor processes. Confirm three openings, one host choice, two travels and three results. Check that East cannot choose the route.
- [ ] Check the personal reports and grant balances at CrossingGuard. Confirm both players retain their seats and the Keeper speaks on RidgeGuard. Compare the final rule, winner and tick on both peers.
- [ ] Repeat with matching packaged Development builds. Try the Ridge shortcut and verify the history skips CrossingGuard. Repeat with West losing the first scout and confirm Failed without travel.
- [ ] Save a pending PassageOfDawn decision, take Defend, then resume and take Supply. Check resources, orders and final history using the [solo walkthrough](CampaignIntegration.md#passageofdawn--standalone).

## Phase 5.11 campaign authoring

- [ ] Open [Campaign Authoring](CampaignAuthoring.md) and preview NorthernFront, Crossroads and RiverPatrol. Check linear victory, selectable choices, briefing text and the shared opening.
- [ ] Reject a duplicate ID in different case and an ID containing a slash. Create a new campaign with a unique ID and verify FinalStand is the entry.
- [ ] Duplicate ConvoyRoad. Break Captured and check that Save & Test reports the missing rule without starting a game. Restore it and confirm the original asset is unchanged.
- [ ] Save, reopen and test the copy. Check the caption and both routes in separate runs. Compare the destination in `RTSCampaignStatus` with the preview.
- [ ] Launch RiverPatrol from the tab, join with a second client and verify both players see the opening. Concede as East and advance to CrossingGuard.

## Phase 5.10 multiplayer cinematic playback

- [ ] Start [SharedApproach](MultiplayerCinematics.md) on two processes. Confirm both cameras wait for deployment, move together and display West followed by East.
- [ ] Press Space twice on one peer. Check both counters remain at 1/2. Vote on the other peer with A / Cross. Verify both cameras and cursors return to command and captions disappear.
- [ ] Start JointWatch. Vote on only one peer. Check both patrol captions and both shots play through completion. Repeat with subtitles disabled on one client.
- [ ] End LastScout during playback or disconnect one player. Confirm the remaining player regains tactical control. Advance a completed SharedApproach victory and check CrossingGuard starts a new opening with zero votes.
- [ ] Repeat with a dedicated server and two clients. Verify the server has no vote. Check independent skipping still works in TwinVigil.

## Phase 5.9 campaign decisions

- [ ] Capture FinalStand in [Crossroads](CampaignDecisions.md). Verify both options, no destination and a blocked `RTSCampaignNext`. Save to Pending.
- [ ] Confirm Supply. Try Defend again. Expect one result with choice Supply. Save to Chosen and continue to IndustrialExpansion.
- [ ] Restart using `bash play.sh resume Pending`. Choose Defend and check HoldTheLine. Resume Chosen separately and confirm IndustrialExpansion opens without another prompt.
- [ ] Retry FinalStand before travel. Let the deadline expire and check that HoldTheLine is the only route.
- [ ] Host ScoutCouncil, join as East and concede East’s scout. Compare options. Verify East cannot choose Ridge. Have the host choose Ridge and confirm both players travel to RidgeGuard.
- [ ] Test D-pad navigation and A / Cross confirmation on a physical controller. Check that the first press only confirms a live decision. Repeat in a Development package.

## Phase 5.8 mission briefings and debriefings

- [ ] Launch [FrontierOrders](Briefings.md). Wait over 30 seconds before starting. Check that `RTSStats` stays paused, then begin with Enter and confirm the deadline starts counting down.
- [ ] Toggle orders with I while playing. Confirm the timer continues. Capture the checkpoint and check Victory, Captured and IndustrialExpansion.
- [ ] Retry before continuing. Let time expire. Check Defeat, Timeout and HoldTheLine. Continue and confirm fresh orders replace the debrief.
- [ ] Host ScoutOrders and join as East. On the client, remove your own scout with `RTSRemove` and its ID. Compare the two summaries, rule and tick. Check that East cannot advance the campaign.
- [ ] Repeat on a packaged build. Verify readability at 1280×720 and 1920×1080. Test Xbox A to begin and continue, View to reopen and B to dismiss.

## Phase 5.7 dialogue and subtitles

- [ ] Start [CheckpointRadio](Dialogue.md). Check the Scout line, a short blank interval and the Command line. Verify text clears before tactical control resumes.
- [ ] Replay with `RTSCinematicPlay`. Toggle `RTSSubtitles` twice. Confirm the active line returns without restarting playback. Use `RTSDialogueStatus` during a line and after cancellation.
- [ ] Skip with Space, Xbox A or PlayStation Cross. Check for stale text after a direct `RTSSequencePreview Approach`.
- [ ] Replay, immediately run `RTSRun FinalStand` and use `RTSCampaignNext`. Verify Engineer and Command appear at the factory without the Scout caption.
- [ ] Host SilentRelay. Turn off subtitles on one peer only. Verify the other still sees both speakers. End the match during replay and confirm the subtitle panel disappears on both peers.
- [ ] Repeat in a Development archive. Check wrapping and contrast at 1280×720 and 1920×1080 and confirm the return prompt stays visible.

## Phase 5.6 Sequencer integration

- [ ] Start [HighApproach](Sequencer.md). Observe continuous movement toward the checkpoint for six seconds. Check that tactical input and the HUD return once.
- [ ] Change focus, note `RTSCamera`, replay with `RTSCinematicPlay` and press Space. Repeat with Xbox A or PlayStation Cross. Compare focus, distance, field of view, cursor and selection.
- [ ] Preview `RTSSequencePreview MissingApproach` while idle. Verify the camera stays usable. Start SafeLanding and check both fallback views play before tactical control returns.
- [ ] In RelayApproach, connect both seats. Skip on just one player. Replay on both, finish LastScout during playback and check that the result ends both sequences. Advance and check the new mission has no stale camera.
- [ ] Repeat HighApproach and SafeLanding from a fresh Development archive with the editor closed. Review the screenshots and logs from the packaged checks.

## Phase 5.5 cinematic runtime

- [ ] Launch [SignalHeights](CinematicRuntime.md). Watch three shots for seven seconds. Check the HUD stays hidden between cuts and returns once.
- [ ] Select a unit, move the camera and record `RTSCamera`. Replay with `RTSCinematicPlay`, cancel during the second shot and compare view, cursor and selection. Verify orders work again.
- [ ] Replay and skip with Space, then repeat with Xbox A or PlayStation Cross. Check `RTSCinematicStatus` reports Skipped and no held button issues an order.
- [ ] Run `RTSCinematicPlay` followed by `RTSRun FinalStand`. Expect Interrupted and one result. Advance and verify the two-shot factory opening completes. In a fresh run try `RTSCampaignAbort` during playback.
- [ ] Host TwinVigil with two players. Skip locally and verify the other player continues. Replay on both peers, remove East's last unit and verify both views return with matching victory and defeat reports.

## Phase 5.4 cinematic cameras

- [ ] Launch [Ridgeline](CinematicCameras.md). Check that the cursor and tactical HUD disappear for four seconds. Try WASD, wheel, mouse orders, Home and both sticks. Confirm no camera movement or order leaks through.
- [ ] Move and rotate the tactical camera, select a unit and record `RTSCamera`. Run `RTSCameraShot 10 45 -35 3200 55`. Close the console and press Space. Compare `RTSCamera`, selection, cursor and HUD. Issue a move order.
- [ ] Repeat with Xbox Series S A or PlayStation Cross. Hold through the return and verify no extra selection. Release and verify the next press works.
- [ ] Run `RTSRun FinalStand` then `RTSCampaignNext`. Verify the second angle times out into the factory mission's own tactical view.
- [ ] Host CrossingWatch and join a second player. Check that both shots begin after deployment. Skip on one machine and let the other finish independently. Confirm both can resume commanding.
- [ ] Launch NorthernFront and confirm it opens directly in tactical view.

## Phase 5.3 mission transitions

Use the [transition walkthroughs](MissionTransitions.md) and an isolated profile for checkpoint tests.

- [ ] Advance SupplyConvoy and check 950 Metal and 360 Energy. Retry and resume from Convoy. Both must reproduce the same opening balance.
- [ ] Compare CheckpointTrail with its unchanged 800 Metal and 300 Energy opening.
- [ ] In BorderRelay, try Next and Retry from East. Confirm no travel until West advances. Verify one West and one East seat, two scouts and separate wallet amounts after travel.
- [ ] Repeat with a dedicated server. Wait for automatic travel. Confirm East can still command its own unit and both peers report the same second result.
- [ ] On Xbox use Menu, D-pad and A to continue SupplyConvoy, then retry. Check the previous selection and orders have cleared.

## Phase 5.2 campaign persistence

Use a separate test profile or preserve your Quick and Auto slots before [testing checkpoints](CampaignPersistence.md).

- [ ] Save Trail after winning FinalStand in CheckpointTrail. Quit, run `bash play.sh resume Trail` and confirm IndustrialExpansion with one earlier result.
- [ ] In ReliefWatch, compare the destination after a capture with the destination after a timeout. Confirm the saved route survives a game restart.
- [ ] On Xbox, select Menu → Campaign saves → Save to Quick. Quit and resume Quick from a default standalone game. Verify a fresh mission clock and the earlier history.
- [ ] Try a missing slot and a damaged copy. Verify no new mission starts. Restore the backup to a separate name and try again.
- [ ] Verify a completed slot reports completion and a failed slot retries the last mission. Verify network players cannot save or resume.

## Phase 5.1 campaign progression

Follow the [branch walkthrough](Campaigns.md#play-a-branch) in fresh standalone games.

- [ ] Try `RTSCampaignNext` before a result. Confirm no travel. Capture FinalStand in ForkedPass and continue directly to OperationNorthernPass. Verify `current=OperationNorthernPass results=1` and one Captured record in `RTSCampaignHistory`.
- [ ] Let FinalStand expire. Verify Timeout offers HoldTheLine. Retry before continuing, win FinalStand and check that the previous Timeout is absent. Repeat the timeout and continue this time. Win HoldTheLine and verify that both paths converge.
- [ ] Finish NorthernFront in order. Confirm three records, Completed, and no further advance. Retry OperationNorthernPass and confirm two earlier results remain.
- [ ] On the Xbox Series S controller, use Menu, D-pad and A to select ForkedPass. Choose Retry mission, then Continue after a result. Verify the mission name and fresh timer. Check that independent missions retain Restart mission.
- [ ] In a copy with a unique campaign ID, change an outcome to a nonexistent name or point a link backward. Validate the copy and confirm rejection. Verify the original still starts.
- [ ] Join BorderCommand as East. Try Next and Retry from the client and confirm the server stays in LastScout.

## Phase 5.0 campaigns

Use fresh [campaign launches](Campaigns.md) for independent runs.

- [ ] In standalone without startup options, load NorthernFront with `RTSCampaignLoad NorthernFront`. Check Loaded and three ordered rows with `RTSCampaignStatus` and `RTSCampaignMissions`. Try loading MissingCampaign and confirm the original list remains.
- [ ] Enter `RTSCampaignStart NorthernFront`. Run `RTSRun IndustrialExpansion` and wait for victory. Verify BetweenMissions, IndustryOnline and next=HoldTheLine. No new world opens.
- [ ] In TrainingCampaign check capture, timeout and abort on separate launches. After `RTSCampaignAbort`, complete FinalStand and verify the campaign stays Aborted.
- [ ] Host BorderCommand and join from a second game. Try `RTSCampaignAbort` on the client and verify Active on both. Remove East's scout from the client with `RTSRemove 2`. Compare Completed, EastLost, tick and winner on both peers. Check that East sees defeat.
- [ ] From the ordinary standalone controller menu launch TrainingCampaign and choose Retry mission. Confirm a new timer and active campaign. Start FinalStand separately without a campaign and verify `No campaign`.
- [ ] Repeat discovery and TrainingCampaign capture in a newly packaged Development build.

## macOS build and launch

- [x] Follow the [Mac setup guide](macOS.md). Record the commit, Mac model, macOS, Xcode and UE versions.
- [x] Build RTSmachineEditor for Mac and open the project without module errors.
- [x] Package a Development game and record the output path and packaging result.
- [x] Close the editor and launch the packaged Waypoints mission. Verify the panel, marker changes and completion of Recruit using RTSRun SupplyLine. Record the result and any errors.

## Phase 4.11 desktop compatibility

Use the [desktop guide](CrossPlatform.md) and record the project commit, dirty files, OS, architecture, UE build, SDK, GPU and report paths for each run. Check each box only after testing the named hardware.

- [x] Windows — full, dedicated-editor and package passed, including a standalone launch from a fresh archive. See the [verification record](DevelopmentStatus.md#verification-record).
- [x] macOS (Apple silicon) — full, dedicated-editor and package passed. The app loaded staged scripts and rendered at the requested size.
- [x] Run [Windows host and Mac client](CrossPlatform.md#windowsmac-match) and save both passing reports with the matching revision.
- [x] Repeat with the Mac hosting. Confirm independent movement, remote combat and snapshot agreement. Loopback results alone do not complete these checks.

## Phase 4.11.1 native Linux verification

**Deferred until a Linux development machine is available.** Follow the [desktop guide](CrossPlatform.md) on a native x86-64 host. Keep these checks open until the corresponding native runs pass.

- [ ] Record the revision, local changes, distribution, UE 5.9 build, toolchain, GPU and Vulkan driver. Confirm the editor launches in the desktop session.
- [ ] Run the full regression suite and verify native Vulkan rendering, display sizes and multiplayer.
- [ ] Run the dedicated-editor suite and verify both clients converge on the server state.
- [ ] Build a fresh Development archive and run the package smoke suite. Verify executable permissions, case-sensitive script paths, cooked content, the 1600 × 900 capture and loopback multiplayer.
- [ ] Save the reports and update the [verification record](DevelopmentStatus.md#verification-record) with results and remaining limitations.

## Phase 4.12 gamepad support

Use a physical controller and a packaged Development build containing Phase 4.12. Automated input tests skip saving settings and cannot verify the device, launcher or reconnection behavior. Keep these boxes open until you observe the expected behavior. Copy the [results template](#physical-gamepad-results-template) for each configuration.

### Prepare the device and game

Start with a wired Xbox controller on Windows if available. Repeat with Bluetooth and PlayStation hardware where available. Record the exact model, including Xbox One, Xbox Series, DualShock 4, DualSense or a third-party pad. Track Windows and macOS separately. Mark unavailable combinations **Not tested**.

1. Connect the controller before launching. Use a driver or input layer that exposes standard Unreal gamepad inputs. Avoid simultaneous native and translated inputs from the same device.
2. Launch the [packaged game](Packaging.md) without arguments. Omit `-RTSMission=` so the mission picker is available. For preliminary checks, set `RTS_ARCHIVE` to the archive root and run the appropriate command in Bash.

   ```bash
   # Windows (Git Bash or MSYS)
   "$RTS_ARCHIVE/Windows/RTSmachine.exe"

   # macOS
   open "$RTS_ARCHIVE/Mac/RTSmachine.app"
   ```

3. Give the game focus and press **Menu / Options** for Mission Control. Under **Controller settings → Labels**, select the appropriate prompts. PlayStation labels change the names shown on screen. Verify that the physical buttons work, especially Touchpad click.
4. Configure the controller before starting a timed mission. **Mission Control leaves the simulation running.** Use a fresh mission for each attempt. Keep the keyboard, mouse, console and scripted orders out of the mission playthroughs and the controller-only test.

### Default controller reference

Move the battlefield under the center reticle. A gold ring highlights the assisted target. Check the target ID and contextual order before pressing Order. See the [binding guide](Gamepad.md#default-bindings) for details.

| Action | Xbox | PlayStation |
| --- | --- | --- |
| Pan or navigate menus | Left stick | Left stick |
| Rotate horizontally, zoom vertically | Right stick | Right stick |
| Select on release, hold to group, confirm | A | Cross |
| Back, cancel placement or clear selection | B | Circle |
| Contextual order | X | Square |
| Stop | Y | Triangle |
| Select all eligible owned entities / those in view | LB / RB | L1 / R1 |
| Accelerate panning / cycle selected types | LT / RT | L2 / R2 |
| Reset camera / focus selection | Left / right stick click | L3 / R3 |
| Mission Control / cycle mission panel | Menu / View | Options / Touchpad click |
| Open radial menu / cycle workers | D-pad up / down | D-pad up / down |
| Cycle factories and headquarters / recall notice | D-pad left / right | D-pad left / right |

### A — Basic operation (5–10 minutes)

- [ ] Open and close Mission Control. Navigate with both the left stick and D-pad. Confirm, back out and verify the active button labels.
- [ ] Pan in every direction, accelerate, rotate, zoom and reset the camera. Release both sticks and check for drift.
- [ ] Tap Select on an owned unit. Hold Select until the teal circle expands, then release over a group. Focus the selection and verify the camera centers on it.
- [ ] Compare Select All with Select Visible while some units are off screen. Cycle types in a mixed group, then clear the selection.
- [ ] Order a move to clear ground and stop the unit before arrival. Check that each press produces one intended action.
- [ ] Open the radial menu, highlight entries with the stick and D-pad, confirm an action and test cancellation. Check worker and building cycling, mission panel toggling and notice recall when available.

### B — Three controller-only victories (10–20 minutes)

Use Mission Control to select each mission. Follow the [mission walkthroughs](MissionIntegration.md) for the objectives. Wait for the outcome banner and record each result separately.

#### Industrial Expansion — 90 seconds

1. Select worker **#1**, target Metal deposit **#2** and issue **Gather**. Wait for two deliveries to unlock Workshop. The 125 Metal objective is optional.
2. With the worker selected, press D-pad up and choose **Factory**. Move to open ground and press Select to request a placement preview. Retry a red site and confirm a green site.
3. Wait for construction to finish. Select the completed factory, open the radial menu and choose **Train**. Keep the worker alive until the soldier finishes training.

- [ ] Verify victory with `IndustryOnline`. A queued soldier alone does not complete the objective.

#### Hold the Line — 30 seconds

1. Select guard **#1**, target raider **#4** and issue **Attack**. Zoom in if the labels overlap.
2. Select guard **#2** separately and attack raider **#5**. Check both targets.
3. Protect factory **#3** for the entire countdown, even if the raiders die early.

- [ ] Verify victory with `LineHeld`.

#### Operation Northern Pass — 60 seconds

1. Select scout **#1**. Move to Extraction early at **(600, −400)** and verify the active objective remains Ridge.
2. Leave Extraction. Move to Ridge **(−250, 400)**, then Beacon **(600, 400)**. Wait for the marker to advance after each crossing.
3. Re-enter Extraction **(600, −400)** before the deadline.

- [ ] Verify the early visit gave no credit and the ordered route ends in `PassSecured`.

### C — Settings and persistence (5–10 minutes)

Open **Mission Control → Controller settings**. Use Up / Down to select a row and Left / Right to adjust it. Record existing custom settings before changing them. Use a test profile if the current layout must be preserved.

| Setting | Default | What to check |
| --- | --- | --- |
| Per-axis dead zone | 18% | Small deflections and idle drift |
| Camera sensitivity | 100% | Pan speed at the same stick deflection |
| Target assistance | 48 pixels at 900p | Target acquisition near the reticle |
| Group hold | 350 ms | Time before the selection circle grows |
| Zoom | Normal | Inverted direction |
| Labels | Xbox | Xbox and PlayStation prompts |

- [ ] Change each setting and verify its effect in play.
- [ ] Under **Remap buttons**, swap Select and Order. Follow the updated prompts and verify both actions, including menu confirmation.
- [ ] Exit normally, relaunch the same game under the same OS account and verify the layout and tuning persisted. Settings are stored in `GameUserSettings.ini` under `RTSmachine.Gamepad`.
- [ ] Choose **Restore defaults** and confirm original behavior. Reapply any personal settings you recorded.

### D — Disconnect, reconnect and switch inputs (5–10 minutes)

Repeat for each available connection type. Unplug USB or disconnect the wireless controller during each action. Release held buttons before reconnecting or restoring focus.

- [ ] Disconnect while panning. Camera movement stops.
- [ ] Disconnect while holding Select. The pending group selection clears.
- [ ] Disconnect while holding Order. No duplicate or unintended orders occur.
- [ ] Disconnect during placement. No building is confirmed unintentionally.
- [ ] Reconnect without restarting. Verify navigation, selection and a new order work once per press.
- [ ] Click or scroll with the mouse, then press a controller button or move a stick beyond the dead zone. Verify the active prompts and controls follow each switch.
- [ ] Move focus away and back. Leave both sticks centered and check for drift, stuck buttons or lost focus.

### E — Controller-only session (5 minutes)

- [ ] Starting from a controller-accessible launcher, launch the packaged game with no arguments. A shell launch alone does not cover this step.
- [ ] Navigate settings, select and complete a mission, restart it, choose another mission and exit normally. This can include a playthrough from B.
- [ ] Confirm the entire sequence worked without keyboard, mouse, console or scripts. Record any step that needed another input device. If no suitable launcher is available, leave startup untested.

### F — Mixed-input dedicated multiplayer (10–15 minutes)

Use the [manual dedicated setup](Dedicated.md#manual-local-test) with a Phase 4.12-capable server and two compatible clients. For a local run, start the server and each client in separate terminals. Give each client focus when testing it. Use a gamepad for player 1 and mouse/keyboard for player 2. Record which player owns each starter.

For a [two-player outcome](Outcome.md#start-a-match), append `-RTSMatchPlayers=2 -RTSObjective=0` to the server command before either player joins. This starts the match when both starters exist. The default sandbox can continue indefinitely.

- [ ] Connect both players. Select and move each player's own unit independently. Both clients should see both movements.
- [ ] Try selecting the other player's unit and issuing a move. Confirm neither player can take control of the other's unit.
- [ ] Open Mission Control on the gamepad client. Have the mouse player move a unit and confirm the server clock and movement continue.
- [ ] Disconnect and reconnect the pad. Verify the other player remains connected and can issue orders. Confirm the gamepad player regains control.
- [ ] Finish the match. For a repeatable finish with only the two starters, have the mouse player enter `RTSRemove <id>` for their own starter in the Development console. Use the entity number after `#`, not the player number after `P`. Compare the winner and final tick on both clients. Expect complementary victory and defeat banners.
- [ ] Save the server and both client logs with the results. Record any ownership violation, divergent outcome or interruption.

### Physical gamepad results template

Copy this block for each OS, controller and connection combination. Use **Pass**, **Fail**, **Blocked** or **Not tested**. Record functional failures separately from usability feedback. Leave untested hardware open.

```text
Phase 4.12 physical gamepad acceptance
Date / tester:
Build / commit / archive:
Platform / OS version:
Controller model / firmware:
Connection (USB, Bluetooth or other):
Driver / translation layer:
Launcher / prompt layout:

A. Basic operation:
B1. Industrial Expansion / IndustryOnline:
B2. Hold the Line / LineHeld:
B3. Operation Northern Pass / PassSecured:
C. Settings and persistence:
D. Disconnect, reconnect and input switching:
E. Controller-only launch through exit:
F. Mixed-input dedicated multiplayer:
   Server and client builds / player assignments:
   Winner and final tick on each client:

Functional issues (steps, expected, actual, frequency):
Usability observations:
Blocked or untested checks and reasons:
Evidence (logs, screenshots or video paths):
Retest build and result:
```

## Phase 4.10 mission integration

Use a fresh launch for each attempt in the [mission walkthrough](MissionIntegration.md). Run each matching `RTSRun` script once, then repeat with manual orders.

- [ ] In Industrial Expansion check that starting funds give no delivery credit. Verify one bonus on the second load, construction before production and IndustryOnline only when a soldier appears. Let the deadline pass on a fresh idle run for ContractExpired.
- [ ] In Hold the Line leave both guards idle for PostLost. Restart and assign one guard per attacker. Verify the factory survives, the countdown continues after combat and LineHeld appears at tick 601.
- [ ] In Operation Northern Pass visit Extraction first. Confirm the Ridge marker stays visible and progress stays at zero. Right-click through Ridge, Beacon and Extraction in order with the scout selected. Check the marker moves after each entry and disappears at PassSecured. Wait out a fresh attempt for PassClosed.
- [ ] Check `RTSOutcome` twice several seconds apart after a result. Verify the tick and rule are stable. Repeat Northern Pass on a [dedicated server](Dedicated.md) using a remote client's orders. Compare the result on both ends.

## Phase 4.9 mission authoring

- [ ] Follow the [editor walkthrough](MissionAuthoring.md) with a fresh ID. Check creation, the two shortcut forms and a saved test launch.
- [ ] Try a duplicate ID and a missing trigger source. Confirm the tab explains the problem and blocks the invalid operation.
- [ ] Select a Target Point and copy its position to a marker. Undo and redo. Reopen the saved mission and check the coordinates.
- [ ] Duplicate the lesson, edit the time limit, and confirm the original remains unchanged. Verify [both outcomes](MissionAuthoring.md#make-a-timed-variant).

## Phase 4.8 mission UI

- [ ] Run [Waypoints](MissionView.md#follow-a-marker). Check progress, marker placement, active and locked rows, pause and optional countdown.
- [ ] Press O twice on a single page. Verify markers hide with the panel and return on reopening. Pan and zoom to check the chevron follows the world point.
- [ ] [Compare three views](MissionView.md#compare-three-views). Confirm each private row is absent from other screens, all players see Supplies=15, and the observer sees current public timers.

## Phase 4.7 mission outcomes

- [ ] Run the [deadline race](MissionOutcomes.md#reach-the-checkpoint) with and without the teleport. Verify Captured victory and Timeout defeat respectively.
- [ ] Try `RTSStep`, `RTSRemove 1` and `RTSOutcome` after capture. The scout remains and the end tick stays fixed.
- [ ] Run [LastScout](MissionOutcomes.md#check-both-players). Compare winner, tick and rule across both windows. Check the different player banners.

## Phase 4.6 actions

- [ ] Run [ReliefColumn](MissionActions.md). Verify the banner, one delivery of 100 Metal and two soldiers in formation after two crossings.
- [ ] Follow [BlockedPass](MissionActions.md#recover-from-a-blocked-spawn). Check zero partial spawns, unchanged balance and no message before clearing the blocker. Retry and verify IDs 3 and 4.
- [ ] Start [AlliedRelief](MissionActions.md#call-for-help-across-two-players). Verify only East sees the notice and can command the escort. Confirm West still has 500 Metal.

## Phase 4.5 triggers

- [ ] Run [SignalGate](MissionTriggers.md) and enter `RTSRun SignalGate`. Confirm Score 12 and Bonus fired once with no pending work.
- [ ] Relaunch and follow the manual delay exercise. Check that a pause leaves the bonus pending and exactly three steps pay it.
- [ ] Launch PulseChain. Confirm Score 3, Armed false and Pulse stopped after three expirations. Finish should report two skipped conditions and one fire.
- [ ] Duplicate SignalGate with a unique ID and give Bonus an unknown region. Confirm startup rejects the rule by name.

## Phase 4.4 regions

- [ ] Start [GateRun](MissionRegions.md) and enter `RTSRun GateRun`. Check Beam has one entry and one exit. Overlook should contain #1 after two entries and one exit.
- [ ] Run `RTSRemove 1`, `RTSStep` and `RTSRegion Overlook`. Check two exits and no occupants.
- [ ] Follow the [HighPass exercise](MissionRegions.md#compare-altitudes-in-highpass). Compare Ridge and WestAir after adding a worker.
- [ ] Duplicate GateRun under a unique ID and verify that an invalid height prevents deployment.

## Phase 4.3 mission objectives

- [ ] Launch [SupplyLine](MissionObjectives.md). Check Stockpile starts at 0/100 despite the 800 starting Metal. Run `RTSRun SupplyLine`. Verify all three required goals complete with `RTSObjectives`.
- [ ] In RushOrder leave the worker idle. Check Surplus fails at tick 241 and Stockpile at 301. Verify Workshop and Recruit report prerequisite failures.
- [ ] Duplicate SupplyLine with a unique ID. Make Stockpile depend on Recruit and verify startup rejects the cycle before spawning the worker.

## Phase 4.2 variables and timers

- [ ] Run the [WatchPost variable exercise](MissionVariables.md). Check 7 Supplies and 1.375 Multiplier. Reject a fourth decimal place. Relaunch and check 10 and 1.250.
- [ ] Follow the [paused countdown](MissionTimers.md). Check one remaining tick across a paused step, one expiration on resuming and zero fires after reset.
- [ ] Join [SignalRelay](MissionVariables.md#test-visibility-with-signalrelay) as East. Confirm EastScore and EastClock are visible. Try `RTSSetVariable Supplies 999` on East and verify the host still reads 10.
- [ ] Duplicate WatchPost with a unique mission ID. Give a timer the same ID as a variable with different capitalization. Verify startup rejection. Restore unique IDs, set a custom duration and check the first expiration tick.

## Phase 4.1 mission rosters

- [ ] Start [Frontier](MissionRosters.md). Check West at 500 Metal and 250 Energy. Use `RTSMissionRoster` to check East at 800 and 400. Inspect `RTSPosition 17` for the factory.
- [ ] Pan and press Home in each TwinBases window. Verify West and East focus on their own bases. Before the second human joins, verify tick zero and no spawned units.
- [ ] Check that additional TwinBases connections observe without accounts and that Frontier refuses an extra connection. End the match and compare results.
- [ ] Duplicate the asset with a distinct ID. Try an overlapping factory, unknown resource and out-of-bounds camera one at a time. Check rejection before deployment.
- [ ] Run the [schema 1 checks](#phase-40-mission-foundation) and ordinary reference match.

## Phase 4.0 mission foundation

- [ ] Launch [FieldSurvey](Missions.md) and check for one worker. Inspect `RTSMissions` and `RTSMissionInfo`. Pause and step once. Verify exactly one mission tick elapsed.
- [ ] Host BorderPatrol and join a second window. Confirm two independently selectable vehicles. A third connection should receive no starter.
- [ ] Follow the [authoring steps](MissionDefinitions.md) to create a uniquely named variant. Verify its type and coordinates after relaunch.
- [ ] Test a missing ID. Check for a rejection in the server log and no starter. Relaunch without mission flags and verify the normal sandbox.
- [ ] Recheck practice and two-player [reference play](Reference.md) after changes to login or initialization.

## Phase 3.9 reference game

- [ ] Launch [host and join](Reference.md) in separate windows. Check the waiting message before joining and the two starting accounts after joining.
- [ ] Click **Worker** three times and confirm each worker is selected once. Right-click a different deposit for each. Check cargo, returns and the [balance table](Reference.md#reproduce-the-opening).
- [ ] Select **Factory** and click on the headquarters. Check the red preview and unchanged funds. Preview open ground and confirm. Pan the second camera to the site. Compare progress on both screens.
- [ ] Move the worker across the completed building and check its detour. Rally the factory, train twice, refund once and confirm one soldier emerges. Check that panel clicks leave the world selection intact.
- [ ] Select the soldier and use **View enemy**. Right-click the enemy HQ mesh. Compare damage, opposing results and final tick. Run `RTSNetCompare` on the joiner.
- [ ] Repeat the panel checks at 1280 × 720 and an ultrawide size. Verify clicks in the spaces between buttons issue no world orders. Check each window after changing focus.

[Project home](../README.md) · [Diagnostics](Diagnostics.md)

Record the commit, engine version, platform and results when using this checklist for a release. The manual checks below describe expected behavior.

## Regression framework checks

- [ ] Run `bash regression.sh selftest`. Check framework.log for 22 passing tests. The suite deliberately exercises failure and timeout paths in temporary directories.
- [ ] Run `bash regression.sh full --list --timeout full-multiplayer=240`. Verify only the headless multiplayer limit changes.
- [ ] Close the editor and run `bash regression.sh full --rebuild`. Confirm the build log shows the rebuild and results.json lists all planned stages as PASS. Preserve the complete report directory.

## Performance baseline

- [ ] Close the editor and run `bash regression.sh performance` on an otherwise idle machine.
- [ ] Verify all three samples in `performance/baseline.json` and the corresponding client snapshot counts.
- [ ] Record the revision, hardware and build mode using the [comparison procedure](Performance.md).

## Dedicated authority

- [ ] Follow the [source workflow](Dedicated.md#phase-291-source-workflow). Confirm both role archives are fresh and preserve their verified-binaries.json alongside the regression report.

- [ ] Run `bash regression.sh dedicated-editor` and inspect the three [process logs](Dedicated.md). Expect two remote players, distinct starters, rejected cross-player moves and two snapshot matches.
- [ ] On an engine with Server and Client support run `bash regression.sh dedicated`. Verify both archives and complete the [manual local test](Dedicated.md#manual-local-test).

## Display validation

- [ ] Run `bash regression.sh full --timeout full-display=600`. Verify all eight sizes in `full-display.log`.
- [ ] Inspect the captures using the [display checklist](Display.md). Repeat the physical input checks in a focused game window.

## Phase 3.8 match outcome acceptance

- [ ] Run [Victory](Outcome.md) on a fresh map. Expect three surviving entities, a Victory banner and a rejected movement order.
- [ ] Run Draw on another fresh map. Expect an empty board and a draw. Verify `RTSResume` does not advance the final tick.
- [ ] Try `RTSStartMatch 0` with one owner. Confirm MatchNotReady and continued sandbox play.
- [ ] Verify [two-player results](Multiplayer.md#match-outcome) in both windows. Confirm that an observer joining after the finish sees the same result.

## Phase 3.7 combat acceptance

- [ ] Run [Combat](Combat.md) in a fresh game. Check soldier #2 closes to 800 cm, fires six times and clears target #3. Expect `RTSCombat` to report target 0.
- [ ] Run CeaseFire in another fresh game. Check for InvalidTarget against the friendly starter, one enemy hit and 65/80 HP after stopping.
- [ ] Select a soldier and right-click an enemy. Press X to stop, attack again and verify that a ground move cancels pursuit.
- [ ] Verify [two-player targeting and removal](Multiplayer.md#basic-combat) in both windows.

## Phase 3.6 health acceptance

- [ ] Run [Health](Health.md) in a fresh game. Verify 100 → 65 → 75 → 100 HP, FullHealth, rejection of zero damage and no resurrection.
- [ ] Run FactoryLoss in a new game. Check one refund, no soldier after 45 ticks and one remaining entity.
- [ ] Destroy a finished outpost with `RTSDamage 3 100` after Construct. Confirm that movement through its former footprint is possible.
- [ ] Run the [two-player check](Multiplayer.md#health-and-damage) for authority, matching HP and group cleanup.

## Phase 3.5 production acceptance

- [ ] Run [Produce](Production.md) on a fresh map. Verify two orders, a refund for order 2, only soldier #6 at the rally and 325 Metal / 150 Energy with zero held.
- [ ] Run BlockedExit on another fresh map. Check for one ExitBlocked event, one deployment after removal and 200 Metal / 150 Energy remaining.
- [ ] On a fresh map use `RTSSpawnAt 4 -700 -600 0`, select the factory, right-click open ground and press P. Watch the soldier move there. Use `RTSProduction` to inspect the queue.
- [ ] In another fresh match, spawn and select the same factory. Pause, set and clear the rally, press P and step once. Read the order ID with `RTSProduction` and cancel it. Step after each command to see the result. Confirm a full refund and UnknownOrder on retry.
- [ ] Verify [two-player ownership and deployment](Multiplayer.md#unit-production).

## Phase 3.4 construction acceptance

- [ ] Start [Construct](Construction.md) on a fresh map. Verify the preview, progress, completed outpost and 400 Metal / 200 Energy remaining. Check that the site ID stays the same.
- [ ] Run CancelBuild on a new map. Expect Occupied, a single refund to 500 Metal / 250 Energy and NoSite on retry.
- [ ] Run Factory on a new map. Check the initial red preview, three Metal deliveries and completed factory #5. Expect 25 Metal and 50 Energy.
- [ ] Try V, Shift+V, B, X and C with one worker selected. Confirm a preview leaves funds available and X refunds unfinished work.
- [ ] After Construct finishes, select starter #1. Issue `RTSMove 900 1000 0` and inspect the detour. Remove #3 and confirm the same path is open.
- [ ] Run the [remote construction check](Multiplayer.md#construction). Compare `RTSSites` and ownership of the debit.

## Phase 3.3 delivery acceptance

- [ ] Run [Delivery](Delivery.md) in a fresh native match. Expect three Metal balances of 550, 600 and 625. Verify the empty deposit, empty worker and unchanged Energy. Reserve a factory with `RTSBuy 4` and refund it.
- [ ] Run [Unload](../Scripts/Unload.rts) in a separate fresh match. Check that 32 Energy stays on the worker until delivery. Retry `RTSDeliver 4` and expect EmptyCargo with no second credit.
- [ ] In a fresh match run `RTSRun Harvest`. Once loaded, spawn a distant depot with `RTSSpawnAt 8 -2500 450 0`. Issue `RTSDeliver 4`, then `RTSRemove 4` before arrival. Check `RTSHarvest` for 50 retained Metal. Spawn a replacement and use `RTSDeliver 5` to reach 550 Metal.
- [ ] Follow the [two-player test](Multiplayer.md#shared-deposits) with starter depots and verify only the worker owner's balance rises.

## Phase 3.2 harvesting acceptance

- [ ] In a fresh default match run [RTSRun Harvest](Harvesting.md). Verify 50 Metal carried, 75 left and no balance change.
- [ ] Repeat with a second worker. Press X during travel. Confirm the worker stops without taking stock. Right-click the deposit to restart.
- [ ] In a new match gather from type 7. Verify a final partial transfer leaves 32 Energy carried. Target type 6 with that worker and expect WrongResource.
- [ ] Run the [two-player harvesting check](Multiplayer.md#shared-deposits). Verify both players see matching stock and cargo after movement settles.

## Phase 3.1 economy acceptance

- [ ] Repeat the [double purchase](Economy.md#try-a-double-purchase) and refund while paused. Verify balances only change on a step.
- [ ] In two-player PIE reserve a soldier on the client. The host should retain 500 Metal and 250 Energy. A host refund of the client reservation must fail.
- [ ] Check the HUD and `RTSCost 5` after a refund. Confirm the reserved count returns to zero.

## Phase 3.0 capability acceptance

- [ ] Follow the [native example](Capabilities.md#try-the-native-catalog). Check the three role silhouettes, capability output and rejected factory movement.
- [ ] On a remote client run `RTSType 3` and compare its static attributes with the host.
- [ ] In a test rules asset give a stationary producer a missing product key. Confirm initialization fails. Add a mobile type with the referenced key and restart.

## Automated checks

Run the [automated regression suite](Regression.md) with `bash regression.sh quick` or `bash regression.sh full`. Use `--list` to preview the stages and their timeouts. Add `--rebuild` to quick or full to clean and rebuild the editor target. The following commands let you isolate individual failures. The manual checks still cover physical input and visual inspection.

- [ ] Run `bash check.sh` from the repository root. Expect `RTS multiplayer tests passed`, `RTS snapshot tests passed`, `RTS script tests passed`, `RTS movement tests passed`, `RTS selection tests passed`, `RTS presentation tests passed`, `RTS camera tests passed`, `RTS spatial tests passed`, `RTS diagnostics tests passed` and `RTS lifecycle tests passed`. These tests exercise the model without starting Unreal.
- [ ] Close the editor, set UE_ROOT and run `bash build.sh`. Verify the Development editor build succeeds.
- [ ] Open the editor. In the Output Log command field run `Automation RunTests ^RTS.`. Look for **Success** on `RTS.Foundation.Gamepad`, `RTS.Foundation.MissionIntegration`, `RTS.Foundation.MissionAuthoring`, `RTS.Foundation.MissionView`, `RTS.Foundation.MissionOutcomes`, `RTS.Foundation.MissionActions`, `RTS.Foundation.MissionTriggers`, `RTS.Foundation.MissionRegions`, `RTS.Foundation.MissionObjectives`, `RTS.Foundation.MissionState`, `RTS.Foundation.MissionRoster`, `RTS.Foundation.Mission`, `RTS.Foundation.Reference`, `RTS.Foundation.Outcome`, `RTS.Foundation.Combat`, `RTS.Foundation.Health`, `RTS.Foundation.Production`, `RTS.Foundation.Construction`, `RTS.Foundation.Delivery`, `RTS.Foundation.Harvest`, `RTS.Foundation.Economy`, `RTS.Foundation.Capabilities`, `RTS.Foundation.ClientView`, `RTS.Foundation.Snapshots`, `RTS.Foundation.Scripts`, `RTS.Foundation.Movement`, `RTS.Foundation.Selection`, `RTS.Foundation.Visuals`, `RTS.Foundation.Camera`, `RTS.Foundation.Spatial`, `RTS.Foundation.Diagnostics` and `RTS.Foundation.Lifecycle`. Confirm all thirty-two baseline cases and every additional project test completed successfully. The leading caret restricts discovery to names starting with `RTS.`. The visual test creates an isolated world, removes a shared instance, then checks transform updates on the surviving entity and verifies cleanup. They do not verify the rendered HUD or network ownership.

## Display and distribution checks

- [ ] Exercise the [viewport matrix](Display.md) and record the actual window size and scaling.
- [ ] Run `bash regression.sh package` and check the [packaged game](Packaging.md) logs and captures.
- [ ] Copy the whole Windows directory to a clean PC. Launch the game, select the starter and issue a move order. Check independent controls with two visible windows.
- [ ] Record candidate results using the [release process](ReleaseProcess.md).

## Standalone smoke test

Start a fresh single-player session with the native game mode. Use the in-game console one line at a time.

| Check | Action | Expected observation |
| --- | --- | --- |
| [ ] | Press Play | One persistent starter. Record its ID. |
| [ ] | RTSPause | Record tick T. It stays fixed. |
| [ ] | RTSSpawn 2 | Active 1, Queued 1. |
| [ ] | RTSStep | Tick T+1, Active 2, Queued 0. New entity age 0. |
| [ ] | RTSStep | Tick T+2. Temporary entity age 1. |
| [ ] | RTSStats | LogRTS lists both owners and keys. |
| [ ] | RTSResume | Temporary entity expires at T+41. Active returns to 1. |
| [ ] | RTSRemove followed by the starter ID, twice on separate lines | Removed followed by Missing. Active 0. |
| [ ] | RTSHUD twice | Panel hides and returns. |

## Command script acceptance

- [ ] Start fresh for each [example](Scripts.md). Check the three example names with `RTSScripts` and compare LogRTS output to the example table.
- [ ] Run `RTSRun Square | RTSPause`. Try a second script and confirm it is refused. Step once and cancel with `RTSCancelScript`. Confirm the selected route remains.
- [ ] Verify `RTSRun ../Missing` is rejected. Syntax tests also cover invalid numeric arguments, console chaining, nested repeats and expansion limits.

## Movement acceptance

- [ ] Run the [25 cm step exercise](Movement.md). Confirm replace, append, stop and explicit vertical travel.
- [ ] Right-click with the console closed. Shift-right-click twice. Check cyan paths, gold destinations and X to stop. Deselecting must leave movement active.
- [ ] Select several entities. Confirm XY offsets are preserved at the destination. Check a stationary member rejects movement without preventing other units from proceeding.
- [ ] Try a blocked replacement and verify the old route continues. Confirm an expiring beacon leaves no route. Check the route overlay independently of RTSGrid.
- [ ] Verify foreign orders are rejected and a removed ID cannot resume a route.

To test viewport projection on the native entry map, launch the editor game at 1600 × 900 with these development arguments.

    -game -RTSNavigationDemo -RTSMovementSmoke -RTSVisualSmoke -ExecCmds="RTSPause,RTSStep,RTSSelect 1"

Look for "RTS movement viewport checks passed" in the log. This exercises the cursor order handler with synthetic coordinates, verifies both destinations within one screen pixel and checks clearance. The screenshot should show a route around a red rectangle. Physical input still needs a hands-on check.

## Selection acceptance

- [ ] Follow the [selection walkthrough](Selection.md). Verify click, empty-space clear, Shift toggle, reverse drag, additive drag and Ctrl-click type filtering.
- [ ] Save a group containing a vehicle and a beacon. Resume, wait for expiry and recall. Verify only the vehicle returns. Remove it and check the recalled set is empty.
- [ ] Turn off Selectable on one type and restart. Check that clicking, dragging and RTSSelect skip it. Verify a listen-server host cannot select a remote owner's entity.
- [ ] Check Home, F, C and group keys while paused. Verify opening the console mid-drag cancels the gesture. Check camera movement and zoom after release.

For the optional rendered smoke check, launch the default editor game with a rendering device, a 1600 by 900 viewport and the arguments below. The test invokes the viewport picking path with synthetic screen coordinates. It does not exercise hardware input.

    -game -RTSSelectionSmoke -RTSVisualSmoke -ExecCmds="RTSPause,RTSStep,RTSSpawnAt 1 420 550 0,RTSSpawnAt 2 -430 580 0,RTSStep,RTSRotate 2 0 40 0,RTSStep"

Check for "RTS selection viewport checks passed" in the log and two selected vehicles in the screenshot.

## Presentation acceptance

- [ ] Run the [two-type demo](Entities.md). Check team colors, headings and IDs. Check the vehicle moves and keeps its rotation after teleporting.
- [ ] Toggle RTSLabels, RTSHUD and RTSGrid separately. Meshes should remain visible.
- [ ] Verify a denied command leaves the visual unchanged. Check the beacon disappears on expiry. Remove all remaining entities and verify RTSVisuals reports zero entities and zero instances.
- [ ] Assign a custom mesh and scale to a Data Asset. Start a new session, inspect its orientation, and verify the simulation position is unchanged. Restart PIE to check for stale instances.
- [ ] In a listen-server session inspect both owners from the host. Move the host's starter aside if both players started at the same point. Verify the client sees both entities with the local ownership colors reversed.

For a repeatable screenshot, launch a development editor game with `-game -RTSVisualSmoke` and a rendering device. The presenter requests a screenshot with UI two seconds after first use. Check Saved/Screenshots for the result. The timer is a capture aid. Inspect the image for actual geometry after shader compilation.

## Camera acceptance

- [ ] Click inside the viewport. Verify the perspective grid, central cross and bottom readout. Toggle RTSGrid and RTSHUD independently.
- [ ] Hold W, then D. Check pan follows the current heading after E rotates the view. Try the arrows and Shift. Press Home.
- [ ] Check middle-button dragging, wheel zoom and Page Up/Down tilt. Verify the distance stops at 300 and 12000 and the pitch stops at −85° and −25°.
- [ ] Enable RTSEdgeScroll, move to each edge and verify the direction. Move the pointer outside the viewport, open the console or switch windows. Verify input stops. Disable edge scrolling afterward.
- [ ] Use RTSPause, then RTSFocus 123 -456 789. Check RTSCamera. With default limits, RTSFocus 0 0 100001 should fail without changing the view. Reset the camera and check that entity #1 and the simulation tick have not changed. Resume.
- [ ] In separate listen-server and client windows move the client's camera. Verify the host view and entity positions stay unchanged. Test a custom world with a nonzero starter and check Home on both players.

The portable tests cover diagonal speed, timestep behavior, orientation, drag, zoom, bounds and edge thresholds. RTS.Foundation.Camera verifies that Unreal's view direction points at the expected focus. Physical input, viewport focus and multiplayer behavior require the checks above.

## Spatial regression

- [ ] Follow the [3D exercise](Spatial.md). Verify one sphere hit and two horizontal hits. Check negative Z and all three angles after the second step.
- [ ] With default rules and a live starter, enter `RTSPause`, `RTSTeleport 1 0 0 100001` and `RTSStep`. Expect OutsideBounds. Confirm the position is unchanged with `RTSPosition 1`. Resume.
- [ ] Configure a stationary type. Confirm rotation and teleport produce Restricted while owner removal still succeeds.
- [ ] From a remote client try RTSSpawnAt and verify no new entity appears. From the host try teleporting the client's entity and verify Forbidden.

## Multiplayer integration

- [ ] Run `bash Tests/multiplayer.sh` with UE_ROOT set in Git Bash or MSYS. Expect `RTS multiplayer checks passed`. Set `RTS_RENDER=1` for an offscreen DX11 client. The default uses NullRHI.
- [ ] Check the printed folder under Saved/MultiplayerTests for direct runs or the corresponding full-multiplayer or full-rendered-client directory in the regression report. The [test](../Tests/multiplayer.sh) starts a localhost listen server and a separate client with 80 ms packet lag and 5 percent packet loss configured. Change UDP port 17858 with RTS_TEST_PORT. The host fixture uses worker starters and creates an Energy deposit and a client-owned depot after the remote player joins.
- [ ] Confirm the logs show rejection of a foreign target, a duplicate request and an out-of-bounds move, followed by accepted movement, stop, queue, convergence, `Remote harvest converged`, `Remote delivery converged`, `Remote construction converged` and group cleanup.
- [ ] Follow [Play a two-player match](Multiplayer.md#play-a-two-player-match). Test physical clicks, Shift-right-click, X, drag selection, groups and independent camera movement. Verify both vehicles remain visible, with owner colors reversed.
- [ ] Toggle RTSNetOverlay on the client. Move and then teleport the host vehicle. Verify smooth travel, an immediate jump on receipt and no overshoot. Run RTSNetCompare when idle. Expect Snapshot match.
- [ ] Run RTSNetReset on the client. Confirm selections and groups clear and the correct vehicle count returns without changing server orders.

## Network snapshot test

- [ ] Build the Development Editor target. From Git Bash or MSYS on Windows, set `UE_ROOT` to the engine installation and run `bash Tests/snapshots.sh`. Expect `RTS network snapshot checks passed`.
- [ ] For a manual check, follow [Compare two windows](Snapshots.md#compare-two-windows). Confirm that the host and remote player can inspect matching transforms after a paused step.

The [loopback test](../Tests/snapshots.sh) runs two headless editor game processes on 127.0.0.1. Set `RTS_TEST_PORT` to change the default UDP port 17857. The [host fixture](../Scripts/SnapshotTest.rts) sets an initial transform before the client connects. The client logs received arrays with `-RTSSnapshotSmoke`. Find host.txt and client.txt under Saved/SnapshotTests for direct runs or in the full-snapshots directory of a regression report. Use the default rules and a warm editor build. The test caps the headless host at 60 FPS so the 500-tick join window lasts about 25 seconds at the default simulation rate. The client must connect before the scripted movement begins.

## Two-player authority test

Verify that the server controls the simulation and checks ownership on removal requests. Use a fresh Development session on one computer. Run commands manually in the indicated game window. Only the host can run scripts, so `RTSRun` cannot exercise the remote client's permissions.

### Set up Play In Editor (PIE)

1. Open `RTSmachine.uproject`. Note your current Play settings so you can restore them afterward.
2. Open the **⋮** menu beside **Play**. Select **New Editor Window (PIE)**, set **Number of Players** to **2** and choose **Net Mode → Play As Listen Server**. Enable **Run Under One Process** under Advanced Settings if available. See [Epic's multiplayer testing guide](https://dev.epicgames.com/documentation/unreal-engine/testing-multiplayer-in-unreal-engine?lang=en-US).
3. Open **Window → Output Log** and filter for `LogRTS`. Keep the log visible to check the server's responses.
4. Press **Play**. Arrange the **Server** (host) and **Client 1** (remote player) windows side by side. Click inside the intended game window and press **~** to open its console. Enter one command at a time.
5. Wait for both players to join. Both windows should show vehicles. The full match panel is host-only. Use `RTSNetEntities` to inspect its records. Use the server's log and HUD to judge the test.

### Identify the two starters

On the **server**, enter `RTSStats`. Confirm the summary says `Running` and `Active 2`. If the simulation is paused, enter `RTSResume` on the server. Look for two ownership rows in the Output Log, like these.

```text
#1 owner=P256 key=1 age=119
#2 owner=P257 key=1 age=118
```

Match the entity rows to the host HUD. A mint green marker identifies the host's entity and a gold marker identifies the client's. Use `RTSHUD` on the server if the panel is hidden.

- [ ] Record the host and client entity IDs. Use the number after `#` for `RTSRemove`. The number after `P` identifies the player.
- [ ] Confirm the starters have different owners. The steps below assume host entity **1** and client entity **2**. Substitute your actual IDs throughout.

### Check client permissions

1. On the **client**, enter `RTSPause`, then `RTSSpawn 1`. Each should display `Diagnostics require a local development host.`
2. On the **server**, run `RTSStats` twice a few seconds apart.
3. Check both summaries and the entity rows.

- [ ] The simulation stays `Running`, the tick increases and both original entities remain. The active count stays at 2.

### Check removal requests

Perform the rows in order. After each request, wait for the server's next simulation tick and check the event in `LogRTS`. Run `RTSStats` on the **server** before proceeding. The player in a removal event is the requester, even when the server denies the request.

| Done | Game window | Command | Expected server event | Remaining entities |
| --- | --- | --- | --- | --- |
| ☐ | Client | `RTSRemove 1` | `Forbidden` (result 5) for the host's ID | Both, active 2 |
| ☐ | Client | `RTSRemove 2` | `Removed` (result 1) for the client's ID | Host only, active 1 |
| ☐ | Client | `RTSRemove 2` again | `Missing` (result 4) for the same ID | Host only, active 1 |
| ☐ | Server | `RTSRemove 1` | `Removed` (result 1) for the host's ID | None, active 0 |

For example, if player P257 tries to remove the host's entity 1, the server should log a pair of lines like these. The tick will vary.

```text
T250   Forbidden   #1   P257
tick=250 player=257 entity=1 result=5
```

- [ ] Confirm the final server summary shows `Active 0` and `Queued 0`.
- [ ] Stop PIE and restore the original Play settings. For single-player development, use **Number of Players → 1** and **Net Mode → Play Offline**.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| External build reports Live Coding active | Save work and close the editor and game before rebuilding. |
| No panel | Use standalone or the listen-server host, confirm RTSMatch is active, then toggle RTSHUD. Check LogRTS for a starter event. |
| Queued commands stay pending | Use RTSStep while paused or RTSResume. |
| Unknown key | Inspect RTSStats and the assigned Rules catalog. |
| Fewer than thirty-two tests appear | Rebuild the editor target, reopen the project and compare the results with the [required cases](../Tests/Regression/automation.awk). |
| Headless startup fails before tests | Run the editor checks above. The successful UE 5.9 headless retry used a memory cache and omitted the earlier NoSound and NoShaderCompile flags. The exact cause remains undetermined. |
