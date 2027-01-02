# Development status

[Project home](../README.md) · [Roadmap](Roadmap.md) · [Release history](../CHANGELOG.md)

**[Phase 10.2 — Those Infernal Fey](../Games/ThoseInfernalFey/Documentation/Project.md) (v0.10.2).** After building the editor, run `bash play.sh ThoseInfernalFey` and enter `RTSRun TIFPatrol` to move the [animated Trustee](../Games/ThoseInfernalFey/Documentation/Art.md). Run `bash regression.sh fey` for integration checks or `bash regression.sh fey-design` for the [design](../Games/ThoseInfernalFey/Documentation/GameDesign.md) alone.

Win64 UE 5.9 passed all 10 stages in `Saved/Regression/20270102-133649-8tnnsk35/results.json` for 10.2. All 96 Unreal tests passed. The 233 definitions produced three existing optional cinematic warnings and zero errors. The editor and packaged renders passed the Trustee silhouette, player-color and movement checks. The patrol retained hash `0D0F13AE8CDD953D` and both games rejected foreign saves and histories. Mac and Linux were not exercised for 10.2.

The earlier 10.1 build passed all 10 Win64 stages in `Saved/Regression/20270102-001322-7wovg9wv/results.json`. All 95 Unreal tests passed. Validation covered 232 definitions with three existing optional sequence warnings. The editor and independent package both reached `0D0F13AE8CDD953D` at tick 23 for the Trustee patrol. Courier retained its Phase 9 Windows hash. Both packages rejected foreign saves and histories without changing state. These headless checks cover movement and isolation. Visual acceptance and other operating systems remain unverified for this milestone.

**[Phase 9.15 — Integration](Phase9Integration.md) (v0.9.15).** Run `bash regression.sh phase9` to check compatibility with earlier games, replay and save isolation on Win64, and deterministic movement at scale. Each host produces its own evidence report.

**[Phase 9.14 — Reference Games](ReferenceGames.md) (v0.9.14).** Courier, Intercept and Rolling Mill demonstrate movement, combat and production. Permit demonstrates a fourth package using existing rules. Phase 9.15 covers integration.

UE 5.9 Win64 passed 16 of 17 architecture stages in `Saved/Regression/20270101-095409-hagukrbc/results.json`. The package verifier assumed all games started at tick zero. Intercept starts at tick one. After correcting that check, all three focused stages passed in `Saved/Regression/20270101-104354-qsm_hdik/results.json`, including the previously failing reference games stage. Each game matched its editor hash. Coverage included 66 portable groups, 85 passing framework tests with one POSIX skip, 94 Unreal tests and 228 definitions with three existing optional sequence warnings.

**[Phase 9.13 — Independent Packages](IndependentPackages.md) (v0.9.13).** Build Desk and Field separately from shared native code with isolated player profiles. Phase 9.14 covers reference games.

The UE 5.9 Win64 architecture run passed all 16 stages in `Saved/Regression/20270101-081242-n6chgqi3/results.json`. It covered 66 portable groups, 81 passing framework tests with one POSIX skip, 93 Unreal tests and 218 definitions with three existing optional sequence warnings. Desk cooked 10 project assets and Field cooked 15. Both restored the same slot name with distinct state and audio preferences. Separate top-level launcher checks verified Desk conversion and the FieldOrders script.

**[Phase 9.12 — Extensions](Extensions.md) (v0.9.12).** ExchangeDesk uses a versioned plugin to convert resources. Phase 9.13 covers independent packages.

Win64 UE 5.9 passed all 15 architecture stages including the editor and Development builds. See `Saved/Regression/20261231-235623-57eib15q/results.json`. The suite passed 66 portable groups, 78 framework tests and 92 Unreal tests. One POSIX permissions test was skipped. Validation covered 218 definitions with three existing optional sequence warnings. Both targets reproduced `ABE69A9E89E12C96` after exchange and reload. Disabling RTSExchange in the editor preserved starting balances and schema 1.

**[Phase 9.11 — Dynamic Interfaces](DynamicInterfaces.md) (v0.9.11).** Ledger adapts to catalog orders, production requirements and resource prices. Phase 9.12 covers extensions.

Win64 UE 5.9 editor and Development package builds passed all 13 architecture stages in `Saved/Regression/20261231-221801-d4nc3kcn/results.json`. The run covered 65 portable groups, 77 passing framework tests with one skip, 91 Unreal tests and 215 definitions with zero errors and three existing optional sequence warnings. Exchange and Research passed rendered checks on both targets. Controller tests used the menu handler. Physical controller testing remains separate.

**[Phase 9.10 — Generalized AI](GeneralizedAI.md) (v0.9.10).** PlannerKit demonstrates a strategic opening and a patrol with catalog-defined units and resources. Phase 9.11 covers dynamic interfaces.

Win64 UE 5.9 editor and Development package builds passed all 13 architecture stages in `Saved/Regression/20261231-205313-2b3u3a37/results.json`. The run covered 64 portable groups, 76 passing framework tests with one skip, 90 Unreal tests and 212 definitions with zero errors and three existing optional sequence warnings. Both targets matched before and after restore at tick 161 for Harvest (`5298FD181EE48C14`) and Patrol (`955B722541A95AF4`).

**[Phase 9.9 — Scenario and World Composition](Scenarios.md) (v0.9.9).** ScenarioKit combines three missions, two layouts and two catalogs in four entries. Phase 9.10 covers generalized AI.

Win64 UE 5.9 editor and Development package builds passed all 13 architecture stages in `Saved/Regression/20261231-191232-6430ntja/results.json`. The suite covered 63 portable groups, 75 passing framework tests with one skip, 89 Unreal tests and 205 definitions with zero errors and three existing optional sequence warnings. All four scenarios restored matching state across both targets.

**[Phase 9.8 — Rules and Conditions](Rules.md) (v0.9.8).** RuleKit uses tick, available resource, owned entity and completed research checks to control production, study access and victory. Phase 9.9 covers scenario and world composition.

Win64 UE 5.9 editor and Development package builds passed. All 13 architecture stages passed in `Saved/Regression/20261231-150333-runhmaxi/results.json`. The run covered 62 portable groups, 74 passing framework tests with one platform skip, 88 Unreal tests and 203 definitions with zero errors and three existing optional sequence warnings. Both targets finished RuleTrial at tick 15 with 425 Metal and hash `8E1F0C83813DD731`. A separate packaged save restored Permit at 1/3 progress and completed it at tick 7.

**[Phase 9.7 — Actions and Orders](Orders.md) (v0.9.7).** OrderKit exposes 12 named orders on the composed fleet. Players and scripts submit the same typed requests. The AI and replay use the same simulation rules. Phase 9.8 covers rules and conditions.

Win64 UE 5.9 editor and Development package builds passed. All 13 architecture stages passed in `Saved/Regression/20261231-141220-wi46u66b/results.json`. The suite covered 61 portable groups and 200 saved definitions with zero errors and three optional sequence warnings. After aligning Win64 floating-point settings, the Unreal rerun passed all 87 tests and the updated framework passed 74 tests with one platform skip (`20261231-142535-l71plhbc`). Native and scripted orders and their replays matched in both builds at tick 13 with hash `1B83E78FEF4EE94E`.

**[Phase 9.6 — Entity Composition](EntityComposition.md) (v0.9.6).** AssemblyKit combines eight shared capability assets into four types. A factory references its mobile product directly. Phase 9.7 covers actions and orders.

Win64 UE 5.9 editor and Development package builds passed all 13 post-build stages in `Saved/Regression/20261231-133303-bbxwczve/results.json`. The run covered 60 portable groups, 73 passing framework tests with one platform skip, 86 Unreal tests and 197 definitions with zero errors and three optional sequence warnings. AssemblyKit produced FieldRig for 50 Metal. Both targets preserved tick 11 and state hash `ACE4B2E2FEA5B928` across restore.

**[Phase 9.5 — Resources and Economy](Economy.md#resource-catalogs) (v0.9.5).** Four markets reuse one set of entity types with different resource catalogs and prices. ReserveRoute carries a third resource across missions. Phase 9.6 covers entity composition.

Win64 UE 5.9 editor and Development package builds passed. All thirteen post-build architecture stages passed in `Saved/Regression/20261231-093824-3mnc06rg/results.json`. The run covered 59 portable groups, 73 passing framework tests with one POSIX skip, 85 Unreal tests and 182 definitions with zero errors and three existing optional sequence warnings. Standalone save and live owner-only trade tests passed with 1, 2, 6 and 15 resources. ReserveRoute reached 100 Parts after travel and resume. The packaged game restored and refunded the 15-resource reservation. Native macOS and Linux builds were outside this run.

**[Phase 9.4 — Configurable Systems](Systems.md) (v0.9.4).** A launch manifest selects a fixed combat, ability and AI policy. Three examples cover a peaceful workshop, passive opposition and AI with abilities disabled. Phase 9.5 covers resources and economy.

Win64 UE 5.9 editor and Development package builds passed. All eleven post-build architecture stages passed in `Saved/Regression/20261231-082250-oit_p3vd/results.json` with 58 portable groups, 73 passing framework tests and one POSIX skip, 84 Unreal tests and 175 validated definitions. Three existing optional sequence warnings remain. Both QuietWorkshop runs rejected attacks after loading. ManualDefense deployed without AI and BasicBattle assigned Sentinel. All twelve original reference launches passed. Native macOS and Linux builds were outside this run.

**[Phase 9.3 — Registries and Dependencies](Registries.md) (v0.9.3).** Scoped game names and deterministic registry fingerprints support versioned imports and pre-login compatibility checks. Phase 9.4 covers configurable systems.

Win64 UE 5.9 editor and Development package builds passed. All ten post-build architecture stages passed in `Saved/Regression/20261231-075704-2fhy9_vd/results.json` with 57 portable groups, 73 passing framework tests and one POSIX skip, 83 Unreal tests and 172 validated definitions. Three existing optional sequence warnings remain. The host rejected a child-only offer before admitting a matching client. Twelve reference launches preserved the Ridge state hashes. Native macOS and Linux builds were outside this run.

**[Phase 9.2 — Game Manifests and Configuration](GameManifests.md) (v0.9.2).** Three examples demonstrate inherited defaults, entry overrides, versioned imports and host access. Existing game URLs remain supported. Phase 9.3 covers scoped registries and dependencies.

Win64 UE 5.9 editor and Development packaging passed. All nine architecture stages passed in `Saved/Regression/20261231-012443-a3dea4y2/results.json`. This includes 57 portable groups, 73 passing framework tests with one POSIX skip, 82 Unreal tests and 12 reference launches. Validation found zero errors across 169 definitions and three existing optional sequence warnings. The separate game definition checks verified campaign retry and host restrictions. Native macOS and Linux builds were outside this run.

**[Phase 9.1 — Modular Engine Architecture](Modules.md) (v0.9.1).** RTSCoreSimulation provides the portable authority code. RTSCoreRuntime owns Unreal world integration and RTSCoreEditor owns authoring.

Win64 UE 5.9 editor and fresh Development package builds succeeded. All nine post-build architecture stages passed in `Saved/Regression/20261230-212216-l1tnc8w6/results.json`. The run covered 57 portable test groups, 73 passing framework tests with one POSIX skip, 81 Unreal tests, 166 definitions with zero errors and three existing optional sequence warnings, and 12 reference launches with unchanged Ridge hashes.

The [module checks](Modules.md) found no dependency violations across 39 simulation headers and eight portable view headers. Scale and dedicated-editor multiplayer suites also passed. This verifies headless editor behavior and independent C++ compilation. Native dedicated binaries, macOS and Linux were outside this run.

**[Phase 9.0 — Architecture Audit and Generalization Foundation](Phase9.md) (v0.9.0).** Track A establishes [dependency checks](SubsystemDependencies.md), a compatibility baseline and a list of [game-specific assumptions](GeneralizationAudit.md) for later milestones.

Win64 editor and Development packaging succeeded. All eight post-build stages passed in `Saved/Regression/20261230-203553-qecvwjol/results.json`. The audit scanned 130 runtime files including 46 portable headers. The run passed 56 portable groups, 68 framework tests (one additional POSIX skip), 81 Unreal tests, save and replay continuity and multiplayer view filtering. Validation covered 166 definitions with zero errors and three existing optional sequence warnings.

The [12-launch baseline](GeneralizationAudit.md#win64-baseline) records the local notice fix, unchanged Ridge hashes and capture-related timing spikes. Native macOS and Linux comparisons remain pending. Phase 9.1 covers modular architecture.

**[Phase 8.15 — Integration](PresentationIntegration.md) (v0.8.15).** The Track A integration suite compares editor and packaged gameplay, HUD captures and timing for both reference games.

Win64 UE 5.9 editor and Development packaging succeeded. All five post-build stages passed in `Saved/Regression/20261230-194424-2twi4svt/results.json`. The run covered 56 portable groups, 61 passing framework tests with one POSIX skip, 81 Unreal tests and 166 definitions with three existing optional sequence warnings and zero validation errors.

All eight launches passed. See the [timing table and capture observations](PresentationIntegration.md#win64-development-baseline) for the editor frame spikes and the Ridge objective transition. Native macOS and Linux comparisons, manual audio and packaged menu acceptance remain pending.

**[Phase 8.14 — Reference Content and Validation](ReferenceContent.md) (v0.8.14).** ReferenceField pairs two standalone game definitions for repeatable comparisons of presentation and simulation.

Win64 UE 5.9 passed all 28 presentation stages in `Saved/Regression/20261230-163638-4aoflepi/results.json`. All 56 portable groups and 81 Unreal tests passed. The framework passed 56 tests and skipped one POSIX permissions test. Validation covered 166 definitions with zero errors and three existing optional sequence warnings.

Both Patrol runs reached PassSecured with three accepted orders. Both Ridge runs produced `2431A0AFA0405475` at tick 22 and `E19DF80A7AAB1FAE` at tick 23. Live listening, fresh packaged acceptance and native macOS and Linux verification remain pending for these examples.

**[Phase 8.13 — Authoring](Authoring.md) (v0.8.13).** RTS Workspace previews draft presentation assets and launches saved games with a chosen entry, viewport and settings preset.

Win64 UE 5.9 passed all 27 presentation stages in `Saved/Regression/20261230-152401-2fxtpf4l/results.json`, including 56 portable test groups, 57 framework tests and 80 Unreal tests. Validation covered 163 definitions with zero errors and three existing optional sequence warnings. Both saved previews launched with the expected game and settings. The rendered stage captured ten workspace previews.

Manual pointer checks, a fresh cook to verify preview exclusion and native macOS and Linux runs remain pending for this milestone.

**[Phase 8.12 — Multiplayer Interface](MultiplayerUI.md) (v0.8.12).** Network play links the library to two-player lobbies, observation, match results and connection recovery.

Win64 UE 5.9 passed all 26 presentation stages in `Saved/Regression/20261230-143355-xzm8dy3t/results.json`, including 56 portable test groups, 57 framework tests and 79 Unreal tests. Validation covered 161 definitions with zero errors and three existing optional sequence warnings. Two rendered loopback processes agreed on player 2 winning at tick 810. After host exit the client retried into a new Divide lobby. Separate tests covered an unreachable host and three-process lobby authority and observer privacy.

Separate LAN machines, physical controller acceptance, fresh packaged verification and native macOS and Linux runs remain pending for this milestone.

**[Phase 8.11 — Settings and Accessibility](Settings.md) (v0.8.11).** F7 opens local camera, HUD and subtitle preferences. Standard and Comfort demonstrate two presets.

Win64 UE 5.9 passed all 25 presentation stages in `Saved/Regression/20261230-134033-t6cnfrcq/results.json`, including 55 portable test groups, 57 framework tests and 78 Unreal tests. Validation covered 159 definitions with zero errors and three existing optional sequence warnings. Four launches verified discard, save, restoration, Patrol victory and reset. A separate simulated gamepad run verified remapping and won all three missions.

Physical device acceptance, fresh packaged verification and native macOS and Linux runs remain pending for this milestone.

**[Phase 8.10 — Tactical Map](TacticalMap.md) (v0.8.10).** Tactical Lab and Survey Lab share a pointer-operated map for camera focus, movement and rally orders. Each player sees their filtered contacts and mission markers.

Win64 UE 5.9 passed all 24 presentation stages in `Saved/Regression/20261229-221945-luv2z88w/results.json`, including 54 portable test groups, 57 framework tests and 77 Unreal tests. Validation covered 157 definitions with zero errors and three existing optional sequence warnings. Three accepted moves secured Patrol at each of 960×540, 1024×768 and 1920×1080. The remote client drew one live unit on Ridge and two on Pass.

Physical pointer acceptance, fresh packaged verification and native macOS and Linux runs remain pending for this milestone.

**[Phase 8.9 — HUD](HUD.md) (v0.8.9).** Command Lab and Compact Lab demonstrate contextual orders, objectives, visible targets and results in three playable missions.

Win64 UE 5.9 passed all 22 presentation stages in `Saved/Regression/20261229-214151-cft9st6_/results.json`. The run included 53 portable test groups and 76 Unreal tests. Validation covered 153 definitions with zero errors and three existing optional sequence warnings. Automated HUD clicks earned LineHeld at 1280×720, IndustryOnline at 1024×768 and PassSecured at 1600×900. Each outcome locked the command bar.

The [screenshots and walkthroughs](HUD.md) use standalone editor games. Physical input acceptance, packaged HUD verification and native macOS and Linux runs remain pending.

**[Phase 8.8 — Front End](FrontEnd.md) (v0.8.8).** Library discovers standalone games. Showcase demonstrates a curated menu. Players can select a scenario, launch, resume after a leave prompt and return to their selection.

Win64 UE 5.9 passed all 21 presentation stages in `Saved/Regression/20261229-210344-_uo94gun/results.json`, including 75 Unreal automation tests. Validation covered 149 definitions with zero errors and three existing optional sequence warnings. The front-end stage checked the strategy, mapped catalog, campaign and training mission paths, including restart and selection restoration. All three standalone gamepad mission tests also reached victory with simulated input.

Reviewed [Library at 1280×720](images/Library.png) and [Showcase at 1024×768](images/Showcase.png). Physical input acceptance, packaged front-end testing and native macOS and Linux runs remain unverified.

**[Phase 8.7 — Audio](Audio.md) (v0.8.7).** AudioLab demonstrates positional combat, recovery and construction sounds with persistent local mix controls.

Win64 UE 5.9 passed all 20 presentation stages, including 74 Unreal tests. Validation covered 147 definitions with zero errors and three existing warnings. The offline mixer isolated left and right impacts and measured silence when muted. The remote client started one impact on Ridge and two on Pass. In a separate dedicated editor server run on Pass both clients started two impacts and the server created no presenter.

Local report `Saved/Regression/20261229-201709-ffu5yc5w/results.json`. Physical listening, packaged audio and native macOS and Linux playback remain unverified.

**[Phase 8.6 — Effects](Effects.md) (v0.8.6).** EffectsLab demonstrates four reusable local effects from visible reports.

Win64 UE 5.9 editor run `20261229-194909-iqp7xq4o` passed all 18 presentation stages. The 52 portable groups passed. The framework passed 55 tests and skipped the POSIX bundle permission check. Content validation checked 142 definitions with zero errors and three existing optional sequence warnings. All 73 Unreal tests passed again after rebuilding the replay controls and multiplayer test fixture.

The effects switch preserved hashes at ticks 3 and 17. The listen-server client saw one impact on Ridge and two on Pass. Both offscreen clients connected to a separate editor dedicated server saw two impacts on Pass. The separate `full-effects-render` stage captured the combat and construction scripts. Packaged executables and other platforms remain unverified for Phase 8.6.

**[Phase 8.5 — Terrain](Terrain.md) (v0.8.5).** TerrainLab compares a solid ridge and a pass using the same catalog and level. Height grids govern routes, construction, sight and cursor orders.

Win64 UE 5.9 editor run `20261229-165159-kpp282ae` passed all 16 presentation stages, including 72 Unreal tests. Validation found 137 definitions, zero errors and three existing optional sequence warnings. The final portable and framework reruns passed 52 portable groups and 55 framework tests with one skip. Ridge exposed only the remote player's factory on a listen server. An editor dedicated server hosted Pass for two loopback clients, each with both factories in sight.

The separate `full-terrain-render` check matched tick 3 hashes across headless and rendered runs for Ridge (`BBEB5ADBD07B5576`) and Pass (`A523150756D90A3D`). It verified a rejected hill site, a completed flat-ground factory and a Surveyor climbing to 150 cm. Both example script runs were captured in the [terrain guide](Terrain.md). Packaged builds and non-Windows platforms remain unverified for this milestone.

**[Phase 8.4 — Worlds and maps](Worlds.md) (v0.8.4).** AtlasLab loads RelayDeck with two layouts, independent starts and camera positions. The host selects the layout.

Win64 UE 5.9 editor run `20261229-161828-udjdzeu1` passed all 14 presentation stages, including 51 portable groups, 55 framework tests (one skip) and 71 Unreal tests. Validation checked 132 definitions with zero errors and three existing optional sequence warnings. CrossDeck passed standalone persistence, boundary checks and a two-process listen-server match. A separate editor dedicated server hosted LongDeck for two clients on loopback. Both clients loaded RelayDeck and received their own camera homes. The rendered deck, example script and standalone console travel were checked separately. Packaged builds and non-Windows platforms remain unverified for this milestone.

**[Phase 8.3 — Animation](Animation.md) (v0.8.3).** ScoutMotion and FactoryMotion demonstrate local model movement, work cycles, recoil and hit reactions.

Win64 UE 5.9 run `20261229-154645-pddr8fc_` passed all 12 presentation stages, including 51 portable groups, 55 framework tests (one skip) and 70 Unreal tests. Validation found 128 definitions, zero errors and three existing optional sequence warnings. After updating replay controls, the final editor rebuild passed all 70 Unreal tests and the catalog, animation and replay stages again. Separate checks covered rendered poses and headless FoundryLab startup. Packaged executables, peer-specific motion controls and other platforms remain unverified for this milestone.

**[Phase 8.2 — Entity definitions and visual models](EntityCatalogs.md) (v0.8.2).** FoundryLab selects the Workshop catalog. Five generic types demonstrate production, combat attributes, harvesting and storage using static meshes.

Win64 UE 5.9 editor run `20261229-152919-2_x9cry0` passed all eleven presentation stages. It passed 51 portable groups, 55 framework tests (one skip) and 69 Unreal tests. Validation reported 126 definitions, zero errors and three existing warnings. The catalog test verified production, replay, save restoration and rejection of incompatible saves. Separate local checks confirmed two player starters on a listen server, the Workshop script and a rendered view of all five types. Packaged and non-Windows checks remain pending for this milestone.

**[Phase 8.1 — Game themes and asset libraries](Themes.md) (v0.8.1).** GlacierDemo and EmberDemo style the same scenario with different palettes and models from a shared library. The engine remains on protocol 5.

Win64 UE 5.9 editor run `20261229-132558-dcgw6_67` passed all ten presentation stages. It passed 51 portable groups, 55 framework tests (one POSIX skip) and 68 Unreal tests. Validation reported 119 definitions, zero errors and three existing warnings. Both demos produced the same tick 1 hash. [Rendered captures](Themes.md#compare-the-demos) show distinct worker shapes and colors. Editor dedicated startup and replay passed. IronFront Duel peers agreed on P2 winning at tick 395. Fresh packaged and other native platform runs remain unverified for 8.1.

**[Phase 8.0 — Presentation architecture](Presentation.md) (v0.8.0).** Track A adds optional game profiles, world-local mesh loading and presentation events. Update multiplayer peers together to protocol 5.

Win64 UE 5.9 editor run `20261229-095252-mpv4e1e1` passed all nine stages of `bash regression.sh presentation`. It passed 51 portable groups, 55 framework checks (one POSIX-only skip) and 67 Unreal tests. Validation found 114 definitions, zero errors and three existing sequence warnings. Both Duel peers resolved IronFront and agreed on P2 winning at tick 466. The separate fog-of-war reconnect check restored the reserved seat and matched the snapshot. Rendered inspection, cooked overrides and native dedicated binaries remain separate checks.

**[Phase 7.15 — Production integration](ProductionIntegration.md) (v0.7.15).** Verify recovery, replay, multiplayer, authoring and endurance together. This is the final planned Phase 7 milestone. Track native platform, gamepad and clean-host acceptance separately.

Win64 editor run `20261229-083232-tpa5zls3` passed all nine stages of `bash regression.sh production`. It validated 114 definitions with three expected sequence warnings and passed 66 Unreal tests. Backup recovery restored tick 1 and replay reproduced the tick 21 state. Both IronFront Duel peers agreed on player 2 winning at tick 464. Two independent endurance runs matched across 72,000 ticks with 1,024 moving units. The final audit recorded the results in `Saved/Regression/20261229-083232-tpa5zls3/audit/production.json`.

**[Phase 7.14 — Release engineering](ReleaseEngineering.md) (v0.7.14).** Build from an annotated tag, reproduce and verify the archive, then smoke-test an extracted desktop copy.

The Win64 Development build from tag `v0.7.13` (commit `41699cb`) validated 114 definitions with three expected sequence warnings. Two archives from the same 100 staged files matched byte for byte. Independent SHA-256 verification and both extracted game launches passed. Framework run `20261229-001023-tzjjjloj` passed 51 checks with one POSIX-only skip. See the [verification record](ReleaseEngineering.md#win64-verification). Native Mac, Linux and dedicated release archives and clean-machine acceptance remain unverified for this workflow.

**[Phase 7.13 — Game definitions](GameDefinitions.md) (v0.7.13).** Select a game and named entry to run an existing strategy, mission or campaign.

Win64 Development Editor passed all 66 Unreal tests and framework run `20261228-235928-3zefxs9b` passed 43 tests. Validation accepted 114 definitions with the three expected fallback warnings. Focused game launches covered both defaults, Training, console travel and host-only Duel rejection. Two local processes agreed on East winning Duel at tick 475 with matching snapshots. Phase 7.14 subsequently verified both packaged defaults on Win64. Native macOS and Linux testing remain outstanding.

**[Phase 7.12 — Content validation](ContentValidation.md) (v0.7.12).** Check definitions in RTS Workspace and reject invalid saved dependencies before packaging.

Win64 Development Editor passed 65 Unreal automation tests. Framework run `20261228-233710-4t5us91x` passed 43 tests. The commandlet accepted 112 definitions with three expected MissingApproach warnings and rejected BastionWatch in an isolated copy without Alchemists. Packaging control flow used mock tools. Native macOS and Linux runs, fresh archives and interactive checks remain unverified for this change.

**[Phase 7.11 — Advanced editor tools](Editor.md) (v0.7.11).** Create missions, campaigns and strategies in one workspace, follow references and check saved dependencies before testing.

The Win64 Development Editor build passed all 64 Unreal automation tests, including workspace navigation, retained selections and dependency checks. Framework run `20261228-230406-psrf13x9` passed 42 tests. The [interactive draft and playtest checklist](Testing.md#phase-711-advanced-editor-tools) remains open.

**[Phase 7.10 — Large-scale simulation](Scale.md) (v0.7.10).** Test movement, congestion and sustained orders at 20 Hz.

The Win64 Development Editor passed 63 Unreal tests. Scale run `20261228-225442-36au5zpf` passed 51 portable groups, 42 framework tests and two independent passes through nine scenarios. All 4,096 workers completed the largest march. One simulated hour of 1,024 workers finished with matching checkpoints. [Measurements](Scale.md#local-measurements) cover simulation capacity. The separate rendered multiplayer check reached 256 stationary vehicles. Packaged, cross-platform and networked 4,096-unit capacity remain unverified.

**[Phase 7.9 — Profiling and optimization](Performance.md) (v0.7.9).** Compare repeated runs and narrow traffic checks for large movement orders.

Win64 Development Editor passed 62 Unreal automation tests. Run `20261228-223249-40c5vxse` passed 50 portable groups, 40 framework tests and the performance stage. [Three runs per version](Performance.md#phase-79-measurements) showed 88.3% less median step time for 256 moving workers with traffic enabled. The separate stationary host recorded 14.2% higher tick cost at 256 vehicles. Cross-platform, packaged and congested movement profiles remain open.

**[Phase 7.8 — Dedicated server deployment](../Deployment/Deployment.md) (unreleased).** Operate a Win64 server with a verified payload, local health checks and bounded restart.

Windows UE 5.9.0 built and packaged the Development Server and Client. All 38 framework tests and the native deployment stage passed in local run `20261228-220915-cn1xvxdx`. Two native clients started a match on UDP 17878. A duplicate supervisor was blocked. After the clients exited, a direct engine stop triggered a new empty lobby with a different match ID on the same port. Operator shutdown then exited without restarting. The payload still matched the manifest. A separate reserved sandbox booted and stopped on UDP 17879. The Epic Launcher editor modules were rebuilt after native packaging and all 62 Unreal automation tests passed.

This test used a copied server directory on the development PC. Clean Windows host acceptance, separate LAN clients, reserved client authentication on the managed server and physical network interruptions remain pending. Recovery starts a fresh world.

**[Phase 7.7 — Multiplayer lobby and match configuration](Lobby.md) (v0.7.7).** Configure a two-player skirmish and validate both commanders’ approval before launching.

Windows UE 5.9 passed 49 portable groups, 31 framework tests and 62 Unreal automation tests. A three-process guest lobby rejected an early launch and a nonleader map change. It launched Divide once with neutral teams and fog. The observer received an empty private view that matched the authority. An authenticated two-player run kept the reserved sides fixed and launched Open field without fog. Protocol 4 and guest runtime checks passed. These tests used local editor game processes. Packaged builds, dedicated servers, physical controllers, macOS and Linux remain unverified for this milestone.

**[Phase 7.6 — Reconnection and late join](Reconnection.md) (v0.7.6).** Reauthenticate a disconnected profile and restore its existing owner, request numbers and permitted view.

Windows UE 5.9 passed 48 portable groups, 31 framework tests and 61 Unreal automation tests. A fresh SilentWatch client recovered West’s position, private view and account, then received acceptance for order 2 and a refund for trade 2. A late guest observer received no entity or sight rows. TwinBases restored the same owner and live mission view after deployment. Runtime compatibility, late snapshot and command history checks passed. This run used local editor game processes. Packaged, dedicated, macOS, Linux and physical network outage tests remain open for this milestone.

**[Phase 7.5 — Player identity and sessions](PlayerSessions.md) (v0.7.5).** Reserve human seats using enrolled public keys and verify a new challenge for each connection. Guest matches remain available.

Windows UE 5.9 passed 47 portable groups, 31 framework tests and 60 Unreal automation cases. A listen host reserved for East rejected an unsigned guest, admitted the West player against a conflicting URL and retained the reservation after disconnect. Both reference play and TwinBases deployed eight entities per player. Guest runtime and multiplayer checks passed. Fresh processes verified and displayed the Phase 7.4 recording at tick 3 (4C3A9F8C45A7EAD8) and restored the packaged SummitRush save at tick 1 (495D5013C6B40117). Both hashes matched the original build. This run used editor game processes on Windows. Packaged builds, dedicated servers, native macOS and Linux remain unverified for this milestone.

**[Phase 7.4 — Replay viewer](ReplayViewer.md) (v0.7.4).** Watch a verified recording from the local seat, seek in either direction and return to the live game.

Windows UE 5.9 passed 46 portable groups, 31 framework tests and 59 Unreal automation tests. The standalone replay test blocked spawn and step commands and preserved the live state hash. A fresh process opened a saved recording and rejected a damaged one. The listen host rejected viewer entry and completed multiplayer checks. The packaged Windows Development build restored SummitRush in a fresh profile and displayed the West replay at tick 61 of 122. Physical controller acceptance and native macOS and Linux testing remain open for this viewer.

**[Phase 7.3 — Command history and determinism](CommandHistory.md) (v0.7.3).** Record authority commands and verify them against per-tick fingerprints in an independent simulation.

Windows UE 5.9 verification passed 45 portable groups, 31 framework tests and 58 Unreal automation tests. A new process verified a saved recording without advancing its live match. WatchPost replayed ten accepted mission edits. The portable suite located an injected mismatch at tick 5, reproduced both strategy endings and produced identical history bytes for grouped and individual ticks. Save/load, listen-server multiplayer and packaged Development runtime and restore cases passed. Native macOS, Linux and dedicated server verification were outside this run.

**[Phase 7.2 — Save and load](SaveLoad.md) (v0.7.2).** Resume a standalone match in a fresh process using a named slot, quicksave or autosave.

Windows UE 5.9 verification passed 44 portable groups, 31 framework tests and 57 Unreal automation tests. A new process restored SummitRush at tick 250, reproduced tick 251 and reached the original ending at 341. Quicksave, autosave recovery, mismatched content, campaign persistence and multiplayer restrictions passed. The packaged Windows Development game restored a slot in a fresh profile with an identical state hash. Native macOS and Linux runs remain unverified for this revision.

**[Phase 7.1 — Simulation state serialization](Serialization.md) (v0.7.1).** Restore authority state into a detached simulation and verify continued play.

Windows UE 5.9 verification passed 43 portable groups, 30 regression framework tests and 56 Unreal automation tests. Restored battles matched every tick through both victories. GCC and MSVC exchanged identical schema 1 fixture bytes. Two fresh sandbox runs, the multiplayer case with simulated lag and packet loss, and the Windows Development package in SummitRush practice passed. Native macOS, Linux and dedicated server runs were outside this verification.

**[Phase 7.0 — Runtime architecture hardening](Runtime.md) (v0.7.0).** Match-scoped identity, compatibility, lifecycle, command ordering and diagnostics.

Windows UE 5.9 verification passed 42 portable groups, 30 framework tests and 55 Unreal automation tests. Two independent games produced distinct GUIDs and identical hashes at ticks zero and one. Roster deployment, multiplayer ownership under lag and loss, SummitSiege observer privacy and BorderRelay campaign travel passed. The Windows Development archive passed its runtime check and joined a matching listen host. The Phase 6.15 client received OutdatedClient before seat allocation. Cross-platform and native dedicated checks remain open for this revision.

**[Phase 6.15 — Strategy integration and balancing](StrategyIntegration.md) (v0.6.15).** Compare Marshal's opening in SummitRush and SummitSiege with RTSBalance and measure simulation cost at three populations.

Windows UE 5.9 verification passed 41 portable groups, 30 framework tests and 54 Unreal automation tests. Practice and rendered Development package runs matched the isolated East wins at tick 341 for SummitRush and 704 for SummitSiege. A loopback SummitSiege observer received a matching snapshot without private intelligence. Legacy victory, draw, reference gameplay, three mission scenarios and PassageOfDawn save and resume checks passed. The [scale measurements](StrategyIntegration.md#measure-simulation-cost) cover up to 260 live entities. Human competitive balance remains unverified.

**[Phase 6.14 — Strategy UI and authoring](StrategyAuthoring.md) (v0.6.14).** Browse, validate, edit and launch matchups.

Windows UE 5.9 verification passed 40 portable test groups, regression framework self-tests and all 53 Unreal automation tests. The browser validated 26 installed strategies. Simulated controller input launched BastionWatch in practice and in the rendered Windows Development package. A loopback CrownCrossing match hosted through the browser confirmed East victory, West defeat and matching snapshots. All three earlier game modes, a direct multiplayer hill match and three existing controller mission scenarios passed. Manual checks remain for mouse input, physical controllers and the editor save and launch buttons.

**[Phase 6.13 — Game modes](GameModes.md) (v0.6.13).** Play three victory conditions on Entry.

Windows UE 5.9 verification passed 39 portable test groups, regression framework self-tests and all 51 Unreal automation tests. FortressDuel, LastForce and RidgeCrown passed in practice and in the rendered Windows Development package. A loopback RidgeCrown match verified East victory, West defeat, 100/100 hold progress and matching snapshots. Existing victory, draw and territory practice checks and the multiplayer territory check passed.

**[Phase 6.12 — Strategic AI](StrategicAI.md) (v0.6.12).** Play against Raider or Marshal from the opening economy through headquarters victory.

Windows UE 5.9 verification passed 38 portable test groups, regression framework self-tests and all 50 Unreal automation tests. Against idle West, FirstStrike won at tick 964 and TwinSpear at tick 724 in both practice and the rendered Development package. A loopback TwinSpear match confirmed East victory, observer privacy and snapshot agreement. GuardPost and RiverPatrol passed their practice checks and GuardPost passed its multiplayer check.

**[Phase 6.11 — AI framework](AIFramework.md) (v0.6.11).** Play against an East guard or patrol using seat visibility and ordinary validated orders.

Windows UE 5.9 verification passed 37 portable test groups, regression framework self-tests and all 49 Unreal automation tests. GuardPost and RiverPatrol passed in practice and in the rendered Windows Development package. A loopback listen-server match verified East AI assignment, observer privacy and snapshot agreement. Targeted compatibility checks passed for intelligence in practice and multiplayer and for both formation examples.

**[Phase 6.10 — Formations](Formations.md) (v0.6.10).** Assign line, wedge or column slots and regroup beyond a narrow pass.

Windows UE 5.9 verification passed 36 portable test groups, regression framework self-tests and all 48 Unreal automation tests. LinePass and WedgePass passed in practice and in the rendered Windows Development package. A two-process loopback match verified a remote wedge override, final slots and snapshot agreement. Targeted compatibility checks passed for layered navigation in practice and multiplayer, PreciseMove and rendered selection.

**[Phase 6.9 — Navigation](Navigation.md) (v0.6.9).** Route ground and air groups around separate obstacles and recover from friendly traffic.

Windows UE 5.9 verification passed 35 portable test groups, the regression framework self-tests and all 47 Unreal automation tests. SkyPass and StormFront passed in practice and the rendered Windows Development package. A two-process loopback match verified a remote mixed group and matching snapshots. Targeted compatibility checks passed for PreciseMove, the rendered movement viewport and both territory strategies.

**[Phase 6.8 — Territory control](Territory.md) (v0.6.8).** Capture the ridge for Metal, contest Spring for Energy and follow ownership under fog.

Windows UE 5.9 verification passed 34 portable test groups, the regression framework self-tests and all 46 Unreal automation tests. Both strategies passed practice and rendered Windows Development package checks. A loopback listen-server game verified remote capture, private income and snapshot agreement. The intelligence practice and multiplayer checks also passed. Transfer between owners was tested in the simulation. The manual two-player transfer checklist remains available in [Testing](Testing.md#phase-68-territory-control).

**[Phase 6.7 — Intelligence and networking](Intelligence.md) (v0.6.7).** Filter fog-enabled snapshots per commander before replication. Compare foreign unit detail in SilentWatch and FieldReports. Observers receive public match facts only.

Windows UE 5.9 verification passed 33 portable test groups, the regression framework self-tests and all 45 Unreal automation tests. SilentWatch and FieldReports passed in practice. The loopback listen-server test checked received rows before presentation and matched both the remote commander and a late observer to their server views. The Windows Development package passed SilentWatch. Targeted compatibility checks passed for visibility, diplomacy and shared sandbox snapshots.

**[Phase 6.6 — Visibility and fog of war](Visibility.md) (v0.6.6).** Scout unseen units, remember last contacts and share allied sight in ScoutWatch. Use HighPass for height-dependent occlusion.

Windows UE 5.9 verification passed 32 portable test groups, the regression framework self-tests and all 44 Unreal automation tests. ScoutWatch passed in practice, a two-process listen match and the Windows Development package. HighPass passed the height check in practice. Both earlier diplomacy scenarios passed. The packaged 1600 × 900 capture showed the sight map, remembered contacts and concealed enemy HQ health. Verification covered targeted regression stages on Windows.

**[Phase 6.5 — Diplomacy and teams](Diplomacy.md) (v0.6.5).** Negotiate a truce or alliance, support allies and agree on a shared victory in TreatyTrials. Try BorderTruce for a neutral opening with elimination victory.

Windows UE 5.9 verification passed 31 portable test groups, the regression framework self-tests and all 43 Unreal automation tests. Both strategies passed in editor practice. TreatyTrials passed in a two-process listen match and a Windows Development package. The earlier StatusTrials practice scenario also passed. These were targeted regression stages on Windows.

**[Phase 6.4 — Status effects](StatusEffects.md) (v0.6.4).** Play StatusTrials to stack poison, slow a soldier, mitigate damage and regenerate health. Use Purify to remove harmful effects.

Windows UE 5.9 verification passed 30 portable test groups, regression framework self-tests and 42 Unreal automation tests. StatusTrials passed in editor practice, a two-process listen match and the Windows Development package. The earlier AbilityTrials practice scenario also passed. Verification covered targeted regression stages on Windows.

**[Phase 6.3 — Active and passive abilities](Abilities.md) (v0.6.3).** Play AbilityTrials to cast ArcShot and Mend, trigger SecondWind and inspect interruptions, costs and cooldowns.

Windows UE 5.9 verification passed 29 portable test groups, the regression framework self-tests and 41 Unreal automation tests. AbilityTrials passed in editor practice, a two-process listen match and the Windows Development package. The previous FieldTrials practice scenario also passed. Verification covered targeted regression stages on Windows.

**[Phase 6.2 — Attributes, modifiers and upgrades](Upgrades.md) (v0.6.2).** Research two soldier upgrades in FieldTrials. Compare existing and future units and remove one source without changing the other.

Windows UE 5.9 verification passed 28 portable test groups, regression framework self-tests and 40 Unreal automation tests. FieldTrials passed in editor practice, a two-process listen match and the Windows Development package. The earlier ArmsRace scenario also passed. Verification was limited to targeted regression stages on Windows.

**[Phase 6.1 — Technology trees and research](Research.md) (v0.6.1).** Try ArmsRace, pay for two technologies and unlock soldier production independently for each player.

Windows UE 5.9 verification passed 27 portable test groups, framework self-tests and 39 Unreal automation tests. ArmsRace passed in editor practice, a two-process listen game and the Windows Development package. The practice and packaged runs produced one soldier with 50 Metal and 25 Energy remaining. BorderClash retained its original permissions. This checkpoint covers targeted scenarios. Full regression and native Mac and Linux testing remain outstanding.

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

**Phase 5.3 — Mission transitions and state carryover (v0.5.3).** [Standalone and multiplayer examples](MissionTransitions.md) demonstrate resource limits, reserved seats, retry and checkpoint behavior.

**Phase 5.2 — Campaign persistence (v0.5.2).** [Save and resume standalone campaigns](CampaignPersistence.md) with the console or controller.

**Phase 5.1 — Campaign progression and branching (v0.5.1).** [ForkedPass and FactoryRelief](Campaigns.md#play-a-branch) add outcome-based routes. Standalone progression retains results in memory. Network sessions replicate the route. See Phase 5.2 for persistence.

**Phase 5.0 — Campaign definitions and runtime foundation (v0.5.0).** The [three campaigns](Campaigns.md) support first-mission play and shared status. Later phases add [progression and saving](Phase5.md).

**v0.2.6 — Playable multiplayer prototype.** Building on the movement and command scripts in `v0.2.4` (`1976523`), this version adds authoritative snapshots, interpolated client visuals, local selection and server-validated multiplayer orders. It also includes the [regression runner](Regression.md) and [Windows packaging helper](Packaging.md).

**Phase 3.0 — Capabilities and attributes (unreleased).** The [type catalog](Capabilities.md) defines workers, factories and soldiers.

**Phase 3.1 — Resources and economy (unreleased).** The [economy](Economy.md) supports per-player balances, multi-resource costs, reservations and refunds.

**Phase 3.2 — Resource harvesting (unreleased).** [Workers](Harvesting.md) gather Metal and Energy from shared deposits.

**[Phase 4.12 — Gamepad Support](Gamepad.md) (unreleased).** Launch a standalone Development game without arguments and press Menu / Options for missions and controller settings. Physical device checks remain open.

**[Phase 4.11 — Cross-platform Compatibility](CrossPlatform.md) (v0.4.11).** Verified on Windows x64 and macOS (Apple silicon). Native builds, packaging, regression suites and Windows–Mac multiplayer passed with each platform hosting.

**[Phase 4.11.1 — Native Linux verification](Testing.md#phase-4111-native-linux-verification) (deferred).** Linux build scripts and portable CI checks remain available. Native Unreal testing will resume when a suitable Linux machine is available.

**Phase 4.10 — Mission integration (v0.4.10).** [Play three missions](MissionIntegration.md) covering economic expansion, timed defense and ordered checkpoints. Try `bash play.sh mission HoldTheLine` and enter `RTSRun HoldTheLine` promptly.

**Phase 4.9 — Mission authoring (v0.4.9).** Open **Window → RTS Mission Authoring** to [create and test a mission](MissionAuthoring.md). Try `bash play.sh mission FoundryLesson` for the saved example.

**Phase 4.8 — UI and networking (v0.4.8).** Launch `bash play.sh mission Waypoints` and run `RTSRun SupplyLine` to follow [objective markers and progress](MissionView.md). Press **O** to cycle the panel.

**Phase 4.7 — Mission outcomes (v0.4.7).** Launch `bash play.sh mission FinalStand` and enter `RTSRun FinalStand` to [capture the checkpoint](MissionOutcomes.md). Inspect the result with `RTSOutcome`.

**Phase 4.6 — Actions (v0.4.6).** Launch `bash play.sh mission ReliefColumn` and enter `RTSRun ReliefColumn` to [dispatch an escort](MissionActions.md).

**Phase 4.5 — Triggers (v0.4.5).** Run `bash play.sh mission SignalGate` and enter `RTSRun SignalGate` followed by `RTSTriggers` to [inspect a delayed bonus](MissionTriggers.md).

**Phase 4.4 — Regions (v0.4.4).** Run `bash play.sh mission GateRun` and enter `RTSRun GateRun` followed by `RTSRegions` to [inspect 3D crossings](MissionRegions.md).

**Phase 4.3 — Mission objectives (v0.4.3).** Run `bash play.sh mission SupplyLine` to [complete a production chain](MissionObjectives.md) or let RushOrder expire to inspect failed prerequisites.

**Phase 4.2 — Mission variables and timers (v0.4.2).** Try `bash play.sh mission WatchPost` to inspect [typed values](MissionVariables.md) and [step a countdown](MissionTimers.md). Use SignalRelay to test two-player visibility.

**Phase 4.1 — Mission initialization and player configuration (v0.4.1).** [Roster assets](MissionRosters.md) supply complete starting positions, balances and player modes.

**Phase 4.0 — Mission definitions and runtime foundation (v0.4.0).** [Two mission assets](Missions.md) configure named starters on Entry. See the [Phase 4 plan](Phase4.md).

**Phase 3.9 — Integration and UI (v0.3.9).** [Practice and two-player games](Reference.md) use the command panel and mirrored headquarters.

**Phase 3.8 — Defeat and match outcome (unreleased).** [Match rules](Outcome.md) support elimination, designated objectives, draws and a frozen final state.

**Phase 3.7 — Basic combat (unreleased).** [Attack orders](Combat.md) drive pursuit, firing and disengagement on the server.

**Phase 3.6 — Health and damage (unreleased).** [Health changes](Health.md) replicate to clients and lethal hits remove entities and release outstanding work.

**Phase 3.5 — Unit production (unreleased).** [Factories](Production.md) train soldiers, hold orders at blocked exits and send deployed units to rally points.

**Phase 3.4 — Construction (unreleased).** [Builders](Construction.md) place outposts and factories.

**Phase 3.3 — Storage and delivery (unreleased).** [Owned depots](Delivery.md) accept cargo into player accounts. Automatic return trips support repeated loads.

**v0.2.11 — Dedicated server and client.** The [dedicated workflow](Dedicated.md) separates editor-process tests from native archive verification.

**v0.2.10 — Standalone packaging (Phase 2.8).** Run `bash regression.sh package` to build and verify the [Windows game](Packaging.md).

**v0.2.9 — Performance baseline (Phase 2.7.3).** The [benchmark](Performance.md) measures a rendered listen server with one loopback client.

**v0.2.8 — Display validation (Phase 2.7.2).** The [display stage](Display.md) exercises eight viewport sizes. Grid and network diagnostics now use separate rows.

**v0.2.7 — Regression framework hardening (Phase 2.7.1).** The [regression suite](Regression.md) now checks dependencies, enforces time limits, retains stage artifacts and writes JSON alongside TSV. The runner requires Python 3.9 or later.

## Implementation and evidence

| Area | Implementation | Evidence |
| --- | --- | --- |
| Simulation | Fixed ticks, stable IDs, 3D transforms, ownership checks and lifecycle events | [Portable tests](../Tests/model.cpp) and Unreal automation |
| Mission integration | [Three scenarios](MissionIntegration.md) | [Gameplay scripts](../Tests/Regression/quick/integration.sh), [packaging](Packaging.md) and [dedicated play](Dedicated.md) |
| Mission authoring | [Editor workflow](MissionAuthoring.md) | [Editor tests](../Plugins/RTSCore/Source/RTSCoreEditor/Private/RTSCoreEditor.cpp) and [game scenarios](../Tests/Regression/quick/authoring.sh) |
| Mission UI | [Filtered views](MissionView.md) | [Marker transitions](../Tests/Regression/quick/mission-view.sh) and [late spectator](../Tests/Regression/full/mission-view.sh) |
| Mission outcomes | [Rules and results](MissionOutcomes.md) | [Deadline race](../Tests/Regression/quick/mission-outcomes.sh) and [two-player agreement](../Tests/Regression/full/mission-outcomes.sh) |
| Mission actions | [Groups and orders](MissionActions.md) | [Dispatch and retry](../Tests/Regression/quick/actions.sh) and [allied reinforcements](../Tests/Regression/full/actions.sh) |
| Mission triggers | [Conditions, actions and delays](MissionTriggers.md) | [SignalGate and PulseChain](../Tests/Regression/quick/triggers.sh) |
| Mission regions | [Occupancy and crossing rules](MissionRegions.md) | [GateRun and HighPass](../Tests/Regression/quick/regions.sh) |
| Mission objectives | [Goal chains and deadlines](MissionObjectives.md) | [SupplyLine and RushOrder](../Tests/Regression/quick/objectives.sh) |
| Mission state | [Variables](MissionVariables.md) and [timers](MissionTimers.md) | [WatchPost](../Tests/Regression/quick/state.sh) and [SignalRelay](../Tests/Regression/full/state.sh) |
| Mission rosters | Transactional deployment and named entities | [Frontier](../Tests/Regression/quick/roster.sh) and [TwinBases](../Tests/Regression/full/roster.sh) |
| Mission foundation | [Schema and runtime](MissionDefinitions.md) | [Launch and reject](../Tests/Regression/quick/mission.sh) and [remote slot assignment](../Tests/Regression/full/mission.sh) |
| Reference match | Mirrored starts, player HUD and contextual orders | [Practice](../Tests/Regression/quick/reference.sh) and [two rendered players](../Tests/Regression/full/reference.sh) |
| Match outcome | Roster, defeat, winner and final tick | [Examples](../Tests/Regression/quick/outcome.sh) and [two-process checks](../Tests/Regression/full/outcome.sh) |
| Combat | 3D pursuit, weapon cooldown and target cleanup | [Combat scenario](../Tests/Regression/quick/combat.sh) and [multiplayer tests](Multiplayer.md#basic-combat) |
| Health | Tick-based damage, healing and removal | [Health scenario](../Tests/Regression/quick/health.sh) and [portable tests](../Tests/model.cpp) |
| Unit production | Per-order holds, cancellation, blocked exits and rally routes | [Production checks](../Tests/Regression/quick/production.sh) and [multiplayer tests](Multiplayer.md#unit-production) |
| Construction | Validated sites, per-site funding, progress, cancellation and replanning | [Scenario](../Tests/Regression/quick/construction.sh) and [portable tests](../Tests/model.cpp) |
| Storage | Owned depots, automatic trips, manual unloading and capacity checks | [Delivery tests](../Tests/Regression/quick/delivery.sh) and [portable model](../Tests/model.cpp) |
| Harvesting | Shared deposits, tick-based extraction and replicated cargo | [Harvest script](../Scripts/Harvest.rts), [scenario](../Tests/Regression/quick/harvest.sh) and multiplayer checks |
| Interaction | Camera, mesh picking, groups, movement, static barriers and queued orders | [Viewport tests](Testing.md) with synthetic input |
| Multiplayer | Listen server, late snapshots, interpolated client meshes and independent orders | [Two-process tests](Testing.md#multiplayer-integration) with headless and rendered clients |
| Regression | Portable, quick and full suites with per-stage logs | [Runner](Regression.md) and local results below |
| Packaging | [Win64 Development helper](Packaging.md) | Cooked game launched, loaded meshes and tint, executed a staged script and completed a two-process listen-server scenario. |

## Verification record

Phase 4.12 on Windows x64 with UE 5.9 (2026-12-25–26) passed all 41 full stages, including 32 Unreal cases and 28 framework tests. Both dedicated editor stages and all three stages in each Windows Development package and native dedicated run passed. [Controller tests](Gamepad.md#automated-coverage) launched all three missions through the menu, verified remapping and reached all three victory rules. Rendered captures showed the button assignments, reticle, contextual order and controller mission prompt.

In the native two-client session the server rejected the first client's unauthorized request and accepted movement through the gamepad path. In a separate session the remote scout completed Northern Pass with a matching snapshot. These tests used simulated input and loopback connections. [Hardware acceptance](Testing.md#phase-412-gamepad-support), including physical disconnects, USB and Bluetooth, settings across launches and controller-only startup, restart and exit, remains open.

Phase 4.11 on Apple silicon (2026-12-26) used Mac14,12 (M2 Pro), macOS 27.2, Xcode 27.3 and UE 5.9 CL 61469031. The checkout was based on 0b594f1 with local packaging and test changes. All 41 full stages passed, including 32 Unreal cases, 28 framework tests and eight display modes. The dedicated-editor suite and ARM64 Development package passed. The app at `.out/Mac411Verified/Mac/RTSmachine.app` ran Waypoints with SupplyLine, switched the marker from Stockpile to Workshop and completed Recruit at tick 381. Both host and client reports passed for each Windows–Mac pairing over LAN. See [desktop verification](CrossPlatform.md) for the procedure.

Phase 4.11 on Windows x64 (2026-12-25) passed 40 full stages, including 31 Unreal cases and 28 framework tests. The Development package passed all three stages in a fresh archive. Dedicated editor (two stages) and performance (three stages) passed using the same editor build. The separate lan-host and lan-client processes passed over Windows loopback on port 17872, including remote combat and snapshot agreement.

The test checkout was based on 65a155f with the Phase 4.11 changes. UE 5.9 CL 61469031 used MSVC 14.44.35223, SDK 10.0.26100.0 and AMD Radeon 890M graphics. The hosted portable workflow was not run for that checkout.

Phase 4.10 on Windows UE 5.9 (2026-12-25) passed all 40 full regression stages, including 31 Unreal tests and 24 framework tests. Both dedicated editor stages, all three Windows Development package stages and all three native dedicated stages passed. All three integrated missions ran to victory in the packaged game. The source-built server and client verified sandbox ownership and matching Northern Pass results and snapshots over loopback. The remote scout won at tick 103 in this run. Start time depends on connection timing.

The 1600 × 900 captures show the active checkpoint, the economy objectives and the defense battle. In Hold the Line nearby labels overlap and the diagnostics panel can cover the start of the opening notice. See the [display tips](MissionIntegration.md#hold-the-line). Physical input, separate computers, macOS and Linux remain unverified for this milestone.

Phase 4.9 on Windows UE 5.9 (2026-12-25) passed all 39 full stages, including 30 Unreal cases and 23 framework tests, plus all three Windows Development package stages. Unattended automation opened the authoring tab, checked editing helpers and launched FoundryLesson in a separate game. The runtime scenarios verified a single completion notice, a factory victory and timeout defeat at tick 601. The packaged FoundryRush game reported FactoryOnline at tick 61. Manual actor selection, undo and redo, custom maps and native server and client builds remain unchecked for this increment.

Phase 4.8 on Windows UE 5.9 (2026-12-25) passed all 38 full stages, including 29 Unreal cases and 23 framework tests, plus all three Windows Development package stages. The 1600 × 900 standalone screenshot showed Waypoints paused with four rows and a Stockpile marker over the ore. Both editor and packaged loopback checks verified public and private SplitOrders rows, an explicit late spectator and a single OpeningGrant. Physical keyboard paging, manual asset editing, separate PCs and native dedicated binaries remain unchecked.

Phase 4.7 on Windows UE 5.9 (2026-12-25) passed all 36 full stages, including 28 Unreal cases and 23 framework tests, after correcting the native simultaneous-elimination draw banner. All three Development package stages passed. The standalone FinalStand screenshot showed Captured victory at tick 2 with the scout still visible. In a separate packaged LastScout loopback run, both players agreed on EastLost and the snapshot, and the server rejected a subsequent order. A 100-second host lifetime allowed the client to exit cleanly after a 48-second host run disconnected it during shutdown. Manual asset editing, separate PCs and native dedicated binaries remain unchecked for this increment.

Phase 4.6 on Windows UE 5.9 (2026-12-25) passed all 34 full stages, including 27 Unreal cases and 23 framework tests. After increasing example escort spacing to 600 cm for label readability, the editor build, mission action automation, solo and two-player action checks and all three Windows Development package stages passed again. The packaged ReliefColumn screenshot showed the notice, 600 Metal and separate unit labels at 1600 × 900. Separate packaged checks verified BlockedPass rollback and retry, then AlliedRelief ownership and recipient-only delivery over loopback. Manual asset authoring, separate PCs and native dedicated binaries remain unchecked for this increment.

Local reports are `Saved/Regression/20261225-135340-1i6f924t/results.json` and `Saved/Regression/20261225-143514-r6dtauny/results.json`. Additional packaged logs are under `Saved/Regression/Mission-check-22962/`.

Phase 4.5 on Windows UE 5.9 (2026-12-25) passed all 32 full stages, including 26 Unreal cases and 23 framework tests. SignalGate credited two entries and scheduled one bonus at tick 2. Both the editor game and packaged game paid it at tick 5 for Score 12. All three Windows Development package stages passed. A separate packaged PulseChain check confirmed three expirations, two skipped conditions, one Finish action list and a stopped timer with Armed false. Manual editor authoring and native dedicated binaries remain unverified for this increment.

Local reports are `Saved/Regression/20261225-130148-c8a_8p64/results.json` and `Saved/Regression/20261225-132833-mvvqmoxi/results.json`. The packaged PulseChain log is `Saved/Regression/Mission-check-21395/pulse.txt`.

Phase 4.4 on Windows UE 5.9 (2026-12-25) passed all 31 full stages, including 25 Unreal cases and 23 framework tests. GateRun recorded ten ordered events from deployment through removal. Beam entry and exit occurred on tick 2. All three Development package stages passed, including the staged GateRun script. A separate packaged HighPass check counted the vehicle and worker in Ridge and only the vehicle in WestAir. Manual editor authoring and native dedicated binaries remain unverified for this increment.

Local reports are `Saved/Regression/20261225-072655-c8y0p13t/results.json` and `Saved/Regression/20261225-075559-za9qckz8/results.json`. The packaged HighPass log is `Saved/Regression/Mission-check-20170/high.txt`.

Phase 4.3 on Windows UE 5.9 (2026-12-25) passed all 30 full stages, including 24 Unreal cases. SupplyLine reached Stockpile, Surplus, Workshop and Recruit at ticks 83, 123, 285 and 381 in both the editor game and packaged game. The first package check caught a missing script. After adding SupplyLine to Development staging and adding a dependency test, all 23 framework cases and all three package stages passed. A separate packaged RushOrder run confirmed the optional deadline at tick 241 and chain failure at tick 301. Manual asset editing and native dedicated binaries remain unverified for this increment.

Local reports are `Saved/Regression/20261225-063912-0rygl2g3/results.json` and `Saved/Regression/20261225-071223-3j8ydc3e/results.json`. The packaged timeout log is `Saved/Regression/Mission-check-18941/timed.txt`.

Phase 4.2 on Windows UE 5.9 (2026-12-25) passed all 29 full stages, including 23 Unreal cases and 22 framework tests. WatchPost expired once at tick 4 and repeated Pulse at ticks 6 and 8 under manual stepping. SignalRelay returned East's fields, withheld West and server fields and kept Supplies at 10 after a remote write attempt. All three Win64 Development package stages passed, including a cooked WatchPost countdown at tick 2. A separate packaged SignalRelay host and client repeated the visibility checks on loopback. Manual asset editing, separate machines and native dedicated binaries remain unchecked for this increment.

Local reports are `Saved/Regression/20261224-235454-fftl68n7/results.json` and `Saved/Regression/20261225-002203-cbxcwpzk/results.json`. Packaged SignalRelay logs are under `Saved/Regression/Mission-check-17564/`.

Phase 4.1 on Windows UE 5.9 (2026-12-24) passed all 27 full stages, including 22 Unreal cases and 22 framework tests. TwinBases matched the original opening snapshot and both rendered players agreed on the result at tick 816. All three Win64 Development packaging stages passed. Separate packaged loopback checks admitted a third TwinBases observer with 16 entities unchanged and rejected an extra Frontier connection with 19 entities unchanged. Manual editor authoring, separate machines and dedicated binaries remain unchecked for this increment.

Phase 4.0 on Windows UE 5.9 (2026-12-24) passed 25 full stages, including 21 Unreal cases and 22 framework tests. The server assigned distinct West and East starters on two connections. A missing ID blocked gameplay without opening an account or spawning a vehicle. All three Win64 Development package stages passed. The packaged game discovered both cooked assets and started FieldSurvey with one worker at tick 1. Manual editor authoring, a third observer and native dedicated binaries were not exercised in this increment.

Phase 3.9 on Windows UE 5.9 (2026-12-24) passed all 23 full stages, including 20 Unreal cases and 22 framework tests. Two rendered processes drew construction and training progress, showed opposite outcomes at tick 1078 and matched final snapshots. The tick varies with login timing. All three Win64 Development package stages passed. Both staged examples ran separately. Reference won at tick 1142 with 400 Metal and 150 Energy available after one refund. Physical pointer input, separate PCs and native dedicated targets remain unverified for this increment.

Phase 3.8 on Windows UE 5.9 (2026-12-24) passed 21 full stages, including 19 Unreal cases and 22 framework tests. The two-process test confirmed Victory and Defeat with the same winner, final tick and snapshot digest. After a final empty-board HUD wording change, the editor rebuild, both outcome scenarios and Win64 Development package suite passed. Packaged Victory ended at tick 124 and Draw at tick 4. A separate client joining the finished draw received the empty board at tick 4. Physical input and native dedicated executables were outside this run.

Local reports are `Saved/Regression/20261224-183043-1_iy9j6k` (full), `Saved/Regression/Outcome-check-12736` (HUD update) and `Saved/Regression/20261224-185257-zg1dmhuo` (package, examples and late join).

Phase 3.7 on Windows UE 5.9 (2026-12-24) passed all 19 full regression stages, including 18 Unreal cases and 22 framework tests. An initial portable assertion expected route cleanup during movement. The corrected test checks range on arrival and route cleanup on the following combat tick. Both headless and rendered multiplayer checks verified replicated targeting, enemy death and snapshot agreement. The Win64 Development package passed standalone and listen-server checks. Combat and CeaseFire passed in separate packaged runs. Physical input and native dedicated executables were outside this run.

Local reports are `Saved/Regression/20261224-170329-0ayqgzlz` (full rerun) and `Saved/Regression/20261224-171654-ngtlqclr` (package and example logs).

Phase 3.6 on Windows UE 5.9 (2026-12-24) passed all 18 full regression stages, including 17 Unreal cases and 22 framework tests. Headless and rendered remote clients saw the wounded soldier at 105/150 HP, matched the host snapshot and cleared selection and group membership after lethal damage. The Win64 Development package passed standalone and listen-server tests. Health and FactoryLoss passed in separate packaged runs. Physical input and native dedicated executables were outside this run.

Local reports are `Saved/Regression/20261224-152646-vgrbhpb3` (full) and `Saved/Regression/20261224-154430-f8ras1h4` (package and example logs).

Phase 3.5 on Windows UE 5.9 (2026-12-24) passed 17 full regression stages, including 16 Unreal cases and 22 framework tests. Both remote clients observed queue progress, rally arrival, payment and snapshot agreement. A further portable run covered expiry and independent holds with equal IDs. The Win64 Development package passed standalone and listen-server checks. Produce and BlockedExit each deployed exactly one soldier in the packaged game. Physical key and mouse input and dedicated native executables were outside this run.

Local reports are `Saved/Regression/20261224-150212-8u2agsva` (full), `Saved/Regression/20261224-150443-1c_4fxj3` (expanded portable tests) and `Saved/Regression/20261224-151555-wrkgnjo7` (package and example logs).

Phase 3.4 on Windows UE 5.9 (2026-12-24) passed all 16 full regression stages with 15 Unreal cases and 22 framework tests. Headless and rendered clients previewed and completed an outpost and matched the server snapshot. Construct, CancelBuild and Factory also ran in the packaged game. After moving labels above buildings, the rebuilt Development package passed standalone and listen-server checks and a captured outpost preview. Local reports are `Saved/Regression/20261224-142802-e_m_zr3i/results.json` and `Saved/Regression/20261224-144650-fe5c0m0f/results.json`. Example logs are under `Saved/Regression/20261224-144022-huc9az3y/examples`. Dedicated editor and separate native Server and Client tests were not repeated for this increment.

Phase 3.3 on Windows UE 5.9 (2026-12-24) passed all 15 full regression stages, including 14 Unreal cases and 22 framework tests. Headless and rendered clients delivered 32 Energy with 100 held and matched the server snapshot. The Development game package passed standalone and listen-server checks. Both staged scripts ran in separate packaged sessions, finishing at 625 Metal for Delivery and 282 Energy for Unload. Local reports are `Saved/Regression/20261224-134850-zkxiibj2/results.json` and `Saved/Regression/20261224-135749-6uo7gt3_/results.json`. Example logs and captures are in the package report's examples folder. Dedicated editor and separate native Server and Client verification were not repeated for this increment.

Phase 3.2 on Windows UE 5.9 (2026-12-24) passed all 14 full regression stages, including 13 Unreal cases and 22 framework tests. The portable tests also passed after adding barrier, expiry, altitude and teleport cases. The editor and packaged clients both harvested the final 32 Energy and matched the authoritative snapshot. The Development game archive passed standalone and listen-server checks with six staged scripts. Local reports are `Saved/Regression/20261224-131645-b2kpr6yu/results.json`, `Saved/Regression/20261224-131956-sq1hsjzp/results.json` and `Saved/Regression/20261224-132059-td9lorz7/results.json`. The dedicated editor test passed with two remote players (`Saved/Regression/20261224-133212-8nfhm3xf/results.json`). Separate native Server and Client archives were not rebuilt for Phase 3.2.

On 2026-12-24, the Windows UE 5.9 full editor suite passed all 13 stages, including 12 Unreal tests and 22 framework tests. The [economy scenario](../Tests/Regression/quick/economy.sh) verified one reservation for two competing orders, a single refund and unchanged balances after rejection. Both listen-server configurations passed the client trade checks. The separate dedicated-editor run confirmed two remote player accounts and matching snapshots. Local reports are `Saved/Regression/20261224-124659-ha1xrh0z/results.json` and `Saved/Regression/20261224-125541-cy54h13s/results.json`. Native archives were not rebuilt for this increment.

On 2026-12-24, the Phase 3.0 Windows UE 5.9 full editor suite passed all twelve stages, including 22 framework tests, 11 Unreal automation tests, the [capabilities scenario](../Tests/Regression/quick/capabilities.sh), viewport checks and multiplayer. The local report is `Saved/Regression/20261224-121845-t5h5m699/results.json`. A separate 1600 × 900 capture showed the three new roles and the starter with the factory selected. Native archives were not rebuilt for this increment.

On 2026-12-24 the UE 5.9.0 source release (commit `3eff67728f3af055923319b71972e86b39cc77bd`) built UnrealEditor, ShaderCompileWorker and separate Win64 Development Server and Client archives. The native build stage passed in run `20261224-033816-2x7svlh1`. Its first test failed when the server timer expired before the clients exited. After extending the native server lifetime to 150 seconds, run `20261224-081023-tv6zw1rc` passed all 22 framework tests and verified the same archived binaries without rebuilding. Two headless clients on loopback owned separate vehicles, had unauthorized orders rejected, moved independently and matched the authoritative snapshot. See dedicated/verified-binaries.json in the successful run for the inner executable hashes.

On 2026-12-23 the Phase 2.9 changes based on v0.2.10 passed the quick suite and 19 framework tests. A UE 5.9 editor server admitted two remote clients with distinct owners and no local player. Both clients saw unauthorized moves rejected, completed their own moves and matched the authoritative snapshot. UnrealBuildTool independently rejected both native target types as unsupported by the installed distribution. Neither native archive was produced.

On 2026-12-23 the UE 5.9 Win64 Development package passed standalone and two-process tests on the build machine. The rendered game loaded the Cube, Cylinder and tint material, ran PreciseMove and produced a 1600 × 900 capture. The remote player selected its vehicle, moved independently, matched the host snapshot and cleared the removed vehicle from its group. The suite used a headless listen host and rendered DX11 client on loopback. Shipping builds and dedicated servers remain untested.

On 2026-12-23 the quick suite passed all five stages including the Development Editor build and ten Unreal tests. The expanded framework suite passed eleven tests. Three performance runs confirmed client populations of 2, 64 and 256 stationary vehicles. See [measurements and limitations](Performance.md#reference-measurements).

On 2026-12-23, the Windows UE 5.9 DX11 run of `bash regression.sh full --timeout full-display=600` passed all eight [display cases](Display.md). The saved PNG dimensions matched each requested size. At 1280 × 720, visual inspection confirmed separate network and camera rows. The expanded `selftest` suite passed all nine tests separately, including rejection of missing HUD evidence and an incorrect viewport size. See `Saved/Regression/20261223-115914-qqdvkbbi/results.json` for the local stage results.

On 2026-12-22, `bash regression.sh full --rebuild` passed all ten stages on Windows with UE 5.9. This included a clean Development Editor rebuild, portable checks, six framework tests, ten Unreal automation tests, PreciseMove, movement and selection viewports, headless and rendered multiplayer, and late joining. The expanded framework suite passed all eight tests in a separate `bash regression.sh selftest` run.

Local reports are in `Saved/Regression/20261222-193812-y9t_2bhm/results.json` and `Saved/Regression/20261222-193922-j05lwbpb/results.json`. Git ignores these reports. To repeat the fresh run, close Unreal Editor and follow the [release process](ReleaseProcess.md).

## Outstanding verification

- Complete [manual acceptance](Testing.md) for physical input and independent controls in two game windows.
- Review [display behavior](Display.md) with physical monitors, interactive resizing, DPI scaling and mouse focus.
- Verify prerequisites and physical controls on a clean Windows PC using the entire [packaged folder](Packaging.md).
- Test rendered clients on separate clean machines. Broader deployment, visibility filtering, reconnect identity and larger moving populations remain open.

See [proposed engineering work](Roadmap.md#proposed-engineering-work) and the [Phase 3 gameplay guide](Phase3.md). Update this record with the tested revision, configuration and outstanding checks when release status changes.
