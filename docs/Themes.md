# Phase 8.1 — Game themes and asset libraries

[Phase 8](Phase8.md) · [Presentation](Presentation.md) · [RTS Workspace](Editor.md) · [Acceptance](Testing.md#phase-81-game-themes-and-asset-libraries)

A game can select one reusable theme across its entries. The theme defines the colors of the existing prototype renderer and assigns named meshes to entity types. A library holds typed soft asset references. No faction, scenario or simulation changes are needed.

A library Sound slot can name a general sound asset. [Positional cues](Audio.md) use a mono Sound Wave directly on an audio definition. Bind that definition on the game to enable playback.

## Compare the demos

Set `UE_ROOT` to your Unreal Engine 5.9 installation and build with `bash build.sh`. Run one example at a time from the repository root.

```bash
bash play.sh game GlacierDemo
bash play.sh game EmberDemo
bash play.sh game IronFront
```

All three launch BastionWatch with Sentinel. Glacier and Ember share [BasicForms](../Content/AssetLibraries/BasicForms.uasset). IronFront uses the original presentation. Compare the workers, headquarters and team markers. The HUD retains its existing colors.

| Game | Theme | Type 3 worker | Palette |
| --- | --- | --- | --- |
| [GlacierDemo](../Content/Games/GlacierDemo.uasset) | [Glacier](../Content/Themes/Glacier.uasset) | Cylinder at 1.6 scale | Cool blue and cyan |
| [EmberDemo](../Content/Games/EmberDemo.uasset) | [Ember](../Content/Themes/Ember.uasset) | Cube at 1.4 scale | Warm red and gold |

These Win64 editor captures show the same opening at tick 1. Both runs reported eight visible entities, 48 mesh instances and simulation hash `8A653FF01E3A3696`.

| Glacier | Ember |
| --- | --- |
| [![Cyan cylinder workers](images/Glacier.png)](images/Glacier.png) | [![Gold cube workers](images/Ember.png)](images/Ember.png) |

The examples use built-in shapes as engine fixtures. All five saved assets are included. A developer restoring absent examples can run only `RTS.Foundation.Themes` with the editor command-line flag `-RTSCreateThemeExamples`. It skips existing packages. Normal tests never generate these assets.

## Author a theme

1. Duplicate **Content → Themes → Glacier** and change **Theme Id** and **Display Name**. For example, use `SlateDemo` as the ID. Keep schema 1 and **Library Id** set to `BasicForms`.
2. Set **Hull**, **Trim**, **Local Team**, **Other Team** and **Lamp**. Use opaque, finite, nonnegative colors and distinguish the two team colors. These slots represent the local view and other owners, independent of diplomacy.
3. Edit **Models**. Each row maps one positive type key to an existing library mesh ID. To change the worker, set **Type Key** to 3, **Mesh Id** to `Cube` and **Scale** to 1.25. Valid scales range from 0.01 to 100.
4. With **Team Tint** enabled, name one material slot `TeamColor` to tint only that slot. Meshes without this slot receive the unlit team material on every slot. Disable it to retain authored materials in a lit map. **Align To Ground** places the mesh bounding box bottom on the entity origin. Disable it to retain the authored pivot. Both default on for theme models.
5. Duplicate **Content → Games → GlacierDemo**, set a unique **Game Id** such as `SlatePractice`, and set **Theme Id** to `SlateDemo`. Save the assets. In **Window → RTS Workspace** use **Related** to follow game → theme → library. Run **Validate all**.
6. Launch `bash play.sh game SlatePractice`. Use `RTSGames` to review installed game IDs. Restart the session after editing assets. Rebuild the package before testing changed content in an executable.

## Author a library

Create an RTS Asset Library data asset under `/Game/AssetLibraries` or duplicate BasicForms. Choose a unique **Library Id**. Add at least one entry. Each entry has an **Asset Id**, **Kind**, **Asset** and **Required** setting. IDs use 1–64 ASCII letters, digits or underscores and start with a letter. Lookup ignores case. Asset IDs are unique within the library. Themes and libraries have separate global ID spaces.

| Kind | Accepted Unreal class | Current use |
| --- | --- | --- |
| Mesh | UStaticMesh | Entity model substitution |
| Material | UMaterialInterface | Named material lookup, including the MarkerTint example |
| Texture | UTexture | Texture and icon lookup |
| Sound | USoundBase | Sound asset lookup |
| Animation | UAnimSequenceBase | Animation asset lookup. Static meshes use separate [motion profiles](Animation.md). |
| Font | UFont | Font lookup |

Only meshes and palette slots drive the renderer in 8.1. The other categories provide validated references for engine consumers. They do not start playback, animate units or replace the UI.

Leave **Owner Theme Id** empty for a shared library. Use engine content or shared project paths such as `/Game/Shared`. Paths under `/Game/Themes/<ThemeId>/` are private. Set **Owner Theme Id** to that theme before using its assets. Other themes cannot use that library. The validator checks direct library and game mesh references. It does not traverse every internal material dependency.

A required missing reference fails validation. An optional missing reference produces a warning and falls back. Clear an unavailable optional path before cooking to avoid Unreal package warnings. Missing IDs, duplicate IDs, unsupported schema versions, foreign references and wrong asset classes are errors even for optional slots.

## Runtime contract

The existing replicated game ID selects local definitions. Network protocol 5 and save and replay formats are unchanged. Dedicated servers do not apply palettes or request cosmetic payloads. Install matching content on each player machine. A joining client without a resolvable theme falls back to local game overrides and base visuals. An invalid game definition fails the authority launch check.

A direct game mesh replaces the themed mesh and retains its authored materials and pivot. A scale-only game row changes scale while inheriting the theme mesh and its options. Absent or pending meshes use the entity definition or primitive fallback. The scale is absolute. Selection follows the displayed mesh. Simulation locations and navigation do not change.

C++ consumers can call `URTSPresentationSubsystem::RequestAsset(Id, Kind)` on the game thread. It returns a loaded object of the requested kind or null for an unknown, mismatched, unavailable or pending entry. Subscribe to `AssetReady` before requesting, then look up the active entry again on completion. Requests share world-scoped handles with model loading. Changing profiles clears active names and updates existing batch colors. World teardown releases handles.

## Verify

`bash regression.sh presentation` includes the [theme smoke test](../Tests/Regression/quick/themes.sh). It compares tick 1 hashes from the two demos and checks dedicated startup. The Unreal test also exercises profile switching, validation, fallback, material and ground alignment. The [packaged checks](../Tests/Regression/packaged.py) launch both games from a fresh archive. Record native packaging results separately.
