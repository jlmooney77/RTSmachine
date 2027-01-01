# Game manifests and configuration

A manifest can also serve as the root of an [independent Windows package](IndependentPackages.md). All entries and imported games contribute to its cook plan.

A manifest is a versioned launch configuration for a set of [games](GameDefinitions.md). It selects a default game and optionally an entry. Each game still owns its scenarios, access policy, maps and presentation. Selecting a manifest is optional. Direct game launches and the existing menus continue to work.

## Run the examples

Use a built editor with `UE_ROOT` or a fresh [Development archive](Packaging.md) with `RTS_ARCHIVE`. Run one command at a time.

| Command | Expected launch |
| --- | --- |
| `bash play.sh manifest ReferenceCore` | PolarField inherits Patrol and starts OperationNorthernPass. |
| `bash play.sh manifest ReferencePair` | CinderField opens the Workshop catalog on Ridge instead of its usual Patrol mission. |
| `bash play.sh manifest ReferencePair CinderField Patrol` | The explicit entry takes precedence. |
| `bash play.sh manifest ReferencePair PolarField` | The imported game inherits its own Patrol default. |
| `bash play.sh manifest StrategyKit` | IronFront starts Defense in practice. |
| `bash play.sh host-manifest StrategyKit IronFront Duel` | Host CrownCrossing. Other players use `bash play.sh join`. |
| `bash play.sh manifest StrategyKit NorthernExpedition Story` | Start the campaign with the selected game configuration. |

The equivalent URL for the second row is `/Engine/Maps/Entry?RTSManifest=ReferencePair`. Append `?RTSGame=PolarField?RTSEntry=Ridge` to specify both IDs. A URL can specify just `?RTSEntry=Patrol` after the manifest to override the default game's entry. Include `?listen` to host. The server enforces the entry's access policy. Avoid combining a manifest with a menu, room or direct scenario selector.

## Author a manifest

1. Save the [game definitions](GameDefinitions.md) under `/Game/Games`. In the Unreal Content Browser duplicate a sample in `/Game/Manifests` or create a Data Asset of class `RTSGameManifest` there.
2. Set **Manifest Id** and **Title**. Use a unique ID starting with an ASCII letter followed by letters, digits or underscores, up to 64 characters. Lookups ignore case. Use authored IDs throughout, independent of asset filenames.
3. Keep **Schema Version** at 1. Match the runtime versions exactly (simulation 1, protocol 5, content 1). Give the manifest a positive **Revision** and increase it when publishing changes that dependents need to distinguish.
4. List locally owned **Game Ids** and choose one as **Default Game**. Leave **Default Entry** empty to inherit the game's default. An override applies only to this game.
5. Optionally add **Dependencies** by manifest ID with a positive minimum revision. ReferencePair imports ReferenceCore revision 2. Imports include transitive games. A shared dependency is visited once, and every edge must meet its revision requirement.
6. Save all assets. Inspect the manifest's game and dependency links in the [workspace](Editor.md), validate and use the saved preview for a standalone default. Repackage after asset changes.

Each launch validates all reachable games, including unselected entries. Broken references, cycles, repeated imports, multiple owners of a game within the same launch and incompatible versions fail validation. A launch supports up to 64 distinct manifests and 64 distinct games. Check the authority log for `RTS manifest id=ReferencePair game=CinderField entry=Ridge`.

See [registries and dependencies](Registries.md) for local bindings, qualified game names and multiplayer admission. All examples cook together. The root sets [system activation](Systems.md). Independent packaging remains a later [Track A milestone](Phase9.md).

## Verify changes

Run `bash regression.sh architecture` against a current archive. [Acceptance checks](Testing.md#phase-92-game-manifests-and-configuration) cover default selection, dependency errors and editor versus packaged behavior. The three original example assets are tracked. The editor automation flag `-RTSCreateManifests` with `RTS.Foundation.GameManifests` creates missing examples only.
