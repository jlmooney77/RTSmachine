# Phase 7.11 — RTS Workspace

Build with `bash build.sh`, open RTSmachine in Unreal Editor and choose **Window → RTS Workspace**. The workspace is editor-only. The original authoring tabs remain available.

Use **Validate all** to check the whole project. See [content validation](ContentValidation.md) for errors, warnings and the saved-content command.

[Multiplayer presets](MultiplayerUI.md) appear under **Multiplayer**. Open **Arena** or **Crossing** to edit lobby defaults.

[Settings presets](Settings.md) appear under **Settings**. Search for **Comfort** or **Standard** to open the example assets.

[Authoring](Authoring.md) adds **Preview** and **Hide preview** above the supporting asset details. Use **Test saved** on a Game or Preview to start an isolated local session.

Search for RelayForge to follow its [capability and product references](EntityComposition.md).

## Find and follow an asset

Search by type, authored ID or Unreal object path. For example, enter `ConvoyRoad` or `/Game/Strategies/`. Hover over a result to see its path. An asterisk means the package has unsaved changes.

Choose a result and click **Related**. **Uses** lists direct references and **Used by** lists assets that reference this selection. Click a link to follow it in either direction. Missing or ambiguous targets appear as text. IDs are matched without regard to case within each asset type. Editing an ID does not rewrite references.

Click **Related** again after editing references, changing a picker or creating a draft. **Refresh list** rescans the folders and restores the search filter. Typing searches the last scan. Scans load matching data assets into the editor, so opening or refreshing a large catalog can take time.

| Selected asset | Links followed |
| --- | --- |
| [Preview](Authoring.md) | Game and settings preset for a local test |
| [Front end](FrontEnd.md) | Games discovered for standalone play or selected by an ordered list of IDs |
| [Game](GameDefinitions.md) | Optional theme, [command HUD](HUD.md), [tactical map](TacticalMap.md), [audio](Audio.md), [visual effects](Effects.md), map layouts and every mission, campaign, strategy and catalog entry |
| [Map](Worlds.md) | World definition and optional [terrain](Terrain.md) |
| World | Inspect the saved Unreal level in the Level picker. |
| [Catalog](EntityCatalogs.md) | Ordered list of entity definitions |
| Entity | Optional animation profile. Inspect the static mesh in the Data Asset editor. |
| [Animation](Animation.md) | Inspect state clips in the Data Asset editor. |
| [Theme](Themes.md) | Typed asset library |
| [Library](Themes.md#author-a-library) | Asset slots inspected in the Data Asset editor |
| Campaign | Starting mission and mission roster |
| Strategy | West and East factions, game mode and East AI profile |
| AI profile | Research order technologies |
| Faction | Technologies and abilities |
| Technology | Prerequisites and upgrades |
| Ability | Status effect |

The browser covers 29 definition types including [game manifests](GameManifests.md). Level actors, sequences and references inside individual mission rules are outside its scope.

## Create a linked campaign

1. Find **FinalStand**. In the [mission panel](MissionAuthoring.md), enter a unique ID such as `MyFinalStand` and click **Duplicate**. Validate and save the copy.
2. Switch to **Campaign**, enter `MyFirstCampaign` and click **New**. Set **Starting Mission** and the first **Missions** element to `MyFinalStand`. Keep the same spelling in both fields.
3. Choose **Validate & Preview**. Check the entry mission and player count. Click **Related**, open the mission and follow **Used by** back to the campaign.
4. Click **Save & Test**. The [campaign](CampaignAuthoring.md) starts in a separate game process with normal campaign saves. Close the game before rebuilding.

**Mission**, **Campaign** and **Strategy** each retain one selection. Switching panels does not save edits. Opening another asset of the same type changes that panel's selection.

## Inspect a strategy

Open **BastionWatch** and click **Related**. Follow **Alchemists** to inspect its technology and ability lists. Supporting assets use the Unreal Details form. **Save supporting asset** writes only that package, without running strategy validation. Changes to a shared definition affect all of its consumers. Use **Used by** to check them before editing.

Return to [Strategy](StrategyAuthoring.md), run **Validate & Preview**, then use **Save & Test** for practice or **Save & Host** for a listen server. Campaign and strategy launch actions in both the workspace and original panels check linked definitions recursively. Save any reported dirty package and retry. Resolve missing or ambiguous IDs before launching. The check does not save dependencies automatically. Save changed worlds and sequences separately.

See the [acceptance checklist](Testing.md#phase-711-advanced-editor-tools).
