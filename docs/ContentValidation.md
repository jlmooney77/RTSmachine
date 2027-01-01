# Phase 7.12 — Content validation

Use **Window → RTS Workspace → Validate all** to check loaded definitions, including unsaved edits. The results appear in the left pane. Use **Refresh list** to return to the catalog, search for the reported ID and follow **Related** to inspect its dependencies. Save the corrected assets and rerun the check.

For [composed missions](Scenarios.md), game validation checks every alternative, resolves starts and entity IDs and admits the roster into a temporary model. Check reported slot, placement and binding errors on the game entry as well as the referenced assets.

## Check what will ship

Set `UE_ROOT` to the Unreal Engine 5.9 installation. Close the editor before rebuilding. From the project root run

```bash
bash validate-content.sh
```

On Windows you can also run `validate-content.cmd` from Command Prompt. The wrapper builds the Development Editor, then runs the `RTSValidateContent` commandlet against saved assets with rendering disabled. It does not start a match, save assets or cook a build.

- **Success** requires a zero process exit and a new `RTS validation passed` line in the current log.
- **Failure** stops the wrapper before cooking. Read `Saved/ContentValidation.log` for commandlet startup and engine errors. A completed scan writes sorted diagnostics and a count to `Saved/ContentValidation.txt`. If startup failed, that text file may still describe an earlier run.
- **Warnings** identify unsaved packages in the editor or absent optional library assets and camera sequences. The sample campaigns JointWatch, SafeLanding and SilentRelay deliberately reference `MissingApproach` to exercise [fallback playback](Sequencer.md).

The [desktop](Packaging.md) and [dedicated](Dedicated.md) packaging scripts run this check automatically before BuildCookRun. A combined server and client invocation checks once. The wrappers leave previous archives in place after failure. Direct UAT calls, the Unreal Editor Package menu and regression runs that reuse an existing archive bypass the wrappers.

## What the scan checks

| Area | Checks |
| --- | --- |
| Discovery | Empty catalog, unregistered asset files in the 29 definition folders, unreadable definitions, misplaced definition classes, runtime cooking coverage and the editor-only preview exclusion |
| [Rules](Rules.md) | Validate IDs, thresholds, resource and entity keys, mandatory research dependencies, production and victory bindings and condition limits. |
| [Orders](Orders.md) | Require unique IDs, known gameplay verbs, a capable entity and a local buildable type only for Build. |
| [Composition](EntityComposition.md) | Check capability IDs, active values, unique kinds, mobility constraints, product membership and prices. |
| [Preview](Authoring.md) | Check preview ID, game, local entry, settings path and viewport dimensions. Keep `/Game/Editor/Previews` excluded from cooking. |
| [Multiplayer](MultiplayerUI.md) | Check the room identifier and a nonblank title up to 36 characters. Host setup also requires the Reference faction. |
| [Settings](Settings.md) | Match the identifier to the asset name. Validate camera and subtitle increments and the HUD size. |
| [Tactical map](TacticalMap.md) | Check ID, size and finite ordered custom bounds. Require a command HUD on games using the map. |
| [HUD](HUD.md) | Validate the ID, opaque light accent and positive construction key. Verify the selected catalog supports that building in play. |
| [Front end](FrontEnd.md) | Check menu ID, title, accent, default game, local entries and game references. Reject duplicate IDs and empty results. |
| [Audio](Audio.md) | Check the ID, cue, channel, mono non-looping clip, duration, gain and distance range. Reject empty references and duplicate cues in a game. |
| [Visual effects](Effects.md) | Effect ID, trigger, lifetime, ray count, radius, rise and visible color. Games reject missing bindings and duplicate triggers or IDs. |
| [Animation profiles](Animation.md) | Profile ID, nonempty clips, unique states, duration, travel and angular limits |
| [Entities and catalogs](EntityCatalogs.md) | Identity, keys, capabilities, static mesh class, scale, products, [resource labels and catalog price overrides](Economy.md#resource-catalogs), bounds and player starts |
| [Terrain](Terrain.md) | Grid size and sample count, grade limits, range and barrier budget. Check world coverage, heights, starts and catalog restrictions on linked maps. |
| [Worlds and maps](Worlds.md) | Saved level under /Game/Levels, XYZ bounds, unique starts and camera limits. Catalog entries also check type spawns, starter altitude, footprints, blocked areas and player count. |
| [Manifests](GameManifests.md) | Schema, runtime versions, revisions, dependency cycles, game ownership, [system dependencies](Systems.md), [scoped bindings](Registries.md) and launch defaults |
| [Games](GameDefinitions.md) | Schema, title, entry IDs, default entry, target references and host requirements |
| [Themes and libraries](Themes.md) | Game theme, library owner, private paths, type keys, palette, scales, slot IDs, required assets and Unreal classes. Missing optional assets produce warnings. |
| References | Case-insensitive IDs within each type, missing or ambiguous targets, campaign missions, strategy factions, game modes, AI profiles, research orders, technology prerequisites, upgrades, abilities and status effects |
| Missions and campaigns | Saved world, mission rules and catalog, campaign routes, entry mission, outcomes and compatible seats via the authoring validators |
| Strategy | Native faction library, technology graph, loadouts, game mode rules, AI settings and the strategy starting simulation |

For example, `/Game/Strategies/BastionWatch [Strategy / BastionWatch] Missing Faction / Alchemists` means the strategy uses an ID absent from the faction catalog. Restore the intended definition or change the reference. Renaming a file alone does not change its authored ID.

The scan checks the project's RTS definitions. It cannot establish that every possible game state is reachable, that every cinematic plays correctly or that an archive runs on another platform. Keep the [packaged runtime tests](Regression.md) and [manual checklist](Testing.md#phase-712-content-validation) in the release process.
