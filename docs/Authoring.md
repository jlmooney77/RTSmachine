# Phase 8.13 — Authoring

[Phase 8](Phase8.md) · [RTS Workspace](Editor.md) · [Validation](ContentValidation.md) · [Acceptance checks](Testing.md#phase-813-authoring)

Use **Preview** to inspect a draft in Unreal Editor. Use **Test saved** to launch a playable copy from disk. Both actions check the selected definition and the links the workspace can follow. Neither action saves your changes.

## Try the two examples

Build with `bash build.sh`, open the project and choose **Window → RTS Workspace**. Search for the preview ID and select the **Preview** result.

| Preview | Game and entry | Settings | Window | What to check |
| --- | --- | --- | --- | --- |
| [PatrolWide](../Content/Editor/Previews/PatrolWide.uasset) | TacticalLab / Patrol | Standard | 1600 × 900 | Check the order strip and map on a widescreen display. |
| [RidgeContrast](../Content/Editor/Previews/RidgeContrast.uasset) | SurveyLab / Ridge | Comfort | 1024 × 768 | The preset overrides CompactOrders with a full, high-contrast HUD, hides the grid and enlarges captions. |

1. Choose **Preview**. The canvas fits the available panel. Its measurements refer to the specified viewport.
2. Click a command button to read its slot. Click the tactical map to read world X and Y in centimetres, with positive Y up. Other points report viewport pixels. These probes use the runtime layout and map transforms and issue no orders.
3. Change the width in Details. The snapshot stays frozen until you press **Preview** again. Undo the edit. **Hide preview** returns the space to Details. Selecting another asset clears the snapshot.
4. Follow **Related** to inspect the game and settings. Save any intended edits in their own assets before testing.

![RidgeContrast with cyan accents and a sample command strip](images/PreviewRidgeContrast.png)

For a comparison across two games, select **PolarField** and **CinderField** in turn and preview each default layout. **Test saved** opens Patrol. The [reference guide](ReferenceContent.md) also covers the Ridge terrain scenario.

## Create a repeatable test

Duplicate an example in the Content Browser under `/Game/Editor/Previews`. Give it a unique Preview ID using the mission ID rules. Select a game from `/Game/Games` and use an entry ID from that game that allows standalone play. Choose a settings asset stored at `/Game/Settings/<SettingsId>`. Width accepts 640–3840 pixels and height accepts 480–2160. The default is 1280 × 720.

Save the new asset and refresh the workspace. **Validate all** checks the catalog, including duplicate IDs and unresolved links. Run `bash validate-content.sh` to check the saved project. Keep previews in their editor-only folder, which is excluded from cooking.

## Launch a saved game

**Test saved** works on a Preview or Game. A Game alone uses its default entry at 1280 × 720 without applying a preset. For a Preview the editor passes the selected entry and dimensions to a separate windowed Unreal game process and applies `RTSSettingsPreset` on startup. Each launch uses its own `Saved/PreviewRuns/<GUID>` user directory. Close the game window when finished.

If the editor reports **Save before testing**, open the named dependency and save or revert the edit. **Save supporting asset** saves only the selected asset. For an unresolved or ambiguous link, check the ID and folder, refresh the index and try again. Host-only entries require [network play](MultiplayerUI.md).

## Inspect individual definitions

The canvas shows schematic data. For live motion, audio, gameplay and actual visibility, launch the game.

- **HUD, tactical map and settings** use sample context when inspected alone. Select a Preview to combine them with a particular game and map.
- **Map and terrain** show the height grid split into runtime triangles. Teal permits building, amber permits walking only and red is blocked. Map starts appear as gold crosses when available.
- **Animation and entities with motion profiles** show samples across each clip. The traces summarize translation and rotation magnitudes. Compare timing and peaks here, then verify direction in game.
- **Theme, effects and audio** show palette swatches, burst patterns and relative sound ranges. The audio diagram is silent.
- **Front end, multiplayer, world, library and catalog** summarize selections, rules, bounds or references. Lists show up to eight items. Use Details for the complete values.

![HighRidge triangle classifications](images/PreviewHighRidge.png)

![ScoutMotion clip samples](images/PreviewScoutMotion.png)
