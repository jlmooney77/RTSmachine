# Phase 8.0 — Presentation architecture

[Phase 8](Phase8.md) · [Game definitions](GameDefinitions.md) · [Entity visuals](Entities.md) · [Testing](Testing.md#phase-80-presentation-architecture)

Use the [RTS Workspace preview](Authoring.md) to inspect draft layouts and launch saved configurations from the editor. Preview assets are editor-only.

[Local settings](Settings.md) override the displayed HUD size and contrast for this user. Both painting and pointer hit testing use the chosen size. Game assets, orders and snapshots remain independent of these choices.

The optional [tactical map](TacticalMap.md) pairs with a command HUD. Drawing and pointer input share a projection fitted to camera bounds. Live positions, memory and ground visibility come from the player's existing view.

The optional [command HUD](HUD.md) uses the active game profile, owner-visible state and existing order requests. Games without a binding keep their original interface.

[Front-end definitions](FrontEnd.md) group standalone game choices. A separate local mode hosts the library before the selected game creates a match.

[Spatial audio](Audio.md) consumes visible changes independently of the visual switch. Each player can adjust the mix during live play or replay.

[Visual effects](Effects.md) use the current and previous permitted reports for a subject. Removing an entity clears its effects even while the view is paused. Animation and effects have separate local switches.

[Animation profiles](Animation.md) apply a local offset to the resolved model. The presenter keeps the base pose for selection and facing markers and drops the track when visibility ends.

[Worlds and maps](Worlds.md) let catalog entries select a saved Unreal level. Optional [terrain](Terrain.md) affects simulation and belongs in the content fingerprint. The local mesh and its colors do not. The local game engine resolves the entry before loading the world. Remote clients follow Unreal’s normal connection flow and receive the game presentation and seat camera from the authority.

## Try a scale override

1. Open Unreal Editor and duplicate **Content → Games → IronFront** under **Games**. Set **Game Id** to `PresentationDemo` and change the title. Keep Defense as the default entry.
2. Under **Presentation → Overrides** add one row. Set **Type Key** to `3` (native worker), **Scale** to `1.5` and leave **Mesh** empty. Save and validate the game in RTS Workspace.
3. From the project root with UE_ROOT set, run `bash play.sh game PresentationDemo`. Compare workers against `bash play.sh game IronFront` in a separate run. Use `RTSVisuals` to count entities and mesh parts. The same worker shape should be larger.
4. For a substitution, assign a static mesh to the row and relaunch. Use a base-centered pivot, +X forward, +Z up and a material visible in the level. A replacement has one mesh and two team markers. A mesh with a centered pivot can extend below the ground.
5. Host `bash play.sh host-game PresentationDemo Duel` and join with `bash play.sh join` on a second instance with the same saved content. Check the presentation game ID in both logs. Repackage before testing a changed asset in a packaged game.

Use a disposable content copy for this example. Neither example game needs modification.

## Resolution and fallback

A game can select a [theme and asset library](Themes.md) and have one inline profile shared by its entries. The game ID selects the profile and each positive type key may occur once. Scale must be finite and between 0.01 and 100 inclusive. Validation rejects invalid rows. A row supplies an absolute scale, including while its optional mesh is loading. With no row the existing type scale applies, defaulting to 1.

For each visible entity, use the first available representation in this order.

1. Loaded game override for the type, or a theme mesh when the game supplies no direct mesh.
2. Loaded **Visual Mesh** from an authored entity definition.
3. Existing native parts or the authored type's primitive fallback.

Empty profiles preserve existing games. Missing optional meshes leave the fallback visible. Fix broken references before cooking. Unreal may issue its own asset load errors. Selection and labels follow the displayed geometry. Simulation occupancy, navigation, targeting rules and construction timing remain unchanged.

## Lifetime and data flow

- The authority resolves game launch options and replicates only the selected game ID for presentation. Each peer looks up its own game asset. Network protocol **5** requires matching builds. Save and history headers retain their prior version. Direct sandbox or scenario startup has no game override.
- The [world subsystem](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSPresentationSubsystem.h) requests optional static meshes asynchronously, retains one handle per path and releases handles at world teardown. Engine primitives remain the synchronous fallback. Dedicated servers skip the visual path. Campaign advances and retries retain game and entry selection across world travel.
- [ARTSVisuals](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSVisuals.cpp) receives committed local views, interpolated remote views or replay reports. Each presenter owns its own ID space. Its native Changed delegate reports Added, Updated and Removed on view submissions. Updates may include interpolation and must never drive gameplay. A removal can mean loss of sight.
- A presenter retains a visual pose, shape flags and local animation and effect history per visible ID. Profile changes and load completions rebuild current mesh parts without issuing extra view events. A late completion cannot create a removed entity. Live and replay presenters share the asset cache and maintain separate poses. Destroying a presenter ends its subscription.
- The portable model owns all gameplay. Mesh references, local transforms, stream handles and visual events are absent from its state, orders, saves and hashes. An ID is scoped to its presenter and match. Rebuild from the incoming permitted view after travel or reconnect.

## Verification

Run `bash regression.sh presentation` from the repository root. Use `--skip-build` only with current editor binaries. Inspect `Saved/Regression/<run>/results.json`. The suite runs the portable and framework checks, editor build, content validation, Unreal automation, protocol checks, game launches, campaign retry, an editor server with presentation disabled, replay and a two-process Duel. NullRHI checks validate state and component behavior. Inspect actual rendering and cooked assets separately using the [manual checklist](Testing.md#phase-80-presentation-architecture).
