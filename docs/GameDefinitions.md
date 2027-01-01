# Phase 7.13 — Game definitions

A game asset groups existing scenarios under one title. Each entry points to a strategy, a mission, a campaign or an [entity catalog](EntityCatalogs.md) by authored ID. The authority selects the entry before initializing the simulation. Players joining a host connect to its running scenario. No game-specific C++ class is needed.

Set **Theme Id** to select a [reusable theme](Themes.md) or leave it empty for base visuals. Optional [presentation overrides](Presentation.md) style each type across all entries. Campaign advances and retries retain the selected game and entry. Direct scenario launches use the base visuals.

Use a [game manifest](GameManifests.md) to publish a set of games with shared launch defaults and version requirements.

## Play the examples

Set `UE_ROOT` for a built Development Editor or `RTS_ARCHIVE` for a fresh [desktop package](Packaging.md). Run one command at a time from the repository root.

| Command | Result |
| --- | --- |
| `bash play.sh game TacticalLab Patrol` | Move through checkpoints using [Sector Map](TacticalMap.md). |
| `bash play.sh game SurveyLab Patrol` | Try the rectangular grid with compact controls. |
| `bash play.sh game CommandLab Defense` | Use [Field Orders](HUD.md) to defend a factory. |
| `bash play.sh game CompactLab Industry` | Use the compact HUD to gather, build and train. |
| `bash play.sh menu` | [Browse standalone games](FrontEnd.md) and launch a scenario without console commands. |
| `bash play.sh game IronFront` | Defense starts BastionWatch in practice. Sentinel controls East. |
| `bash play.sh host-game IronFront Duel` | CrownCrossing opens as a listen server. Use `bash play.sh join` from a second shell on the same machine or append the host address. |
| `bash play.sh game AudioLab Pass` | Enter `RTSRun Audio` to hear [positional sound effects](Audio.md). |
| `bash play.sh game EffectsLab` | Inspect [combat, healing and completion effects](Effects.md) with the Workshop catalog. |
| `bash play.sh game TerrainLab` | Ridge blocks movement and sight. Add `Pass` after the game ID for the [open route](Terrain.md). |
| `bash play.sh game AtlasLab` | CrossDeck uses the Workshop catalog on RelayDeck. |
| `bash play.sh host-game AtlasLab LongDeck` | Host the alternate [map layout](Worlds.md) with South and North starts. |
| `bash play.sh game FoundryLab` | Workshop starts with one Assembly Bay. Use `RTSRun Workshop` to inspect all five models. |
| `bash play.sh game NorthernExpedition` | Story starts NorthernFront at IndustrialExpansion with normal campaign progression. |
| `bash play.sh game NorthernExpedition Training` | IndustrialExpansion runs as a single mission outside the campaign. |

Other examples include [IronFront](../Content/Games/IronFront.uasset) and [NorthernExpedition](../Content/Games/NorthernExpedition.uasset). In the Development console, `RTSGames` lists installed games, entries, targets and access policies. From a default standalone sandbox, `RTSPlayGame NorthernExpedition Training` opens the training mission. Use the shell to host.

For a direct executable launch, pass the Unreal map URL as the first game argument. Quote it to preserve the question marks.

```bash
RTSmachine.exe "/Engine/Maps/Entry?RTSGame=IronFront"
RTSmachine.exe "/Engine/Maps/Entry?listen?RTSGame=IronFront?RTSEntry=Duel"
```

The URL applies to the initial world. Normal campaign travel, mission restarts and direct scenario commands retain their existing behavior. Match saves and campaign checkpoints belong to the underlying scenario. Games that point to the same scenario share slot names. Mapped layouts also require the same level package and map ID to restore a save. Use distinct slots for separate playthroughs.

## Author a new game

1. In Unreal Content Browser, duplicate **Content → Games → NorthernExpedition** as **MyExpedition**. Set **Game Id** to `MyExpedition` and change **Display Name**. Renaming the asset alone leaves a duplicate ID.
2. Set **Default Entry** to `Training`. In the Training row, set **Target** to Mission and **Target Id** to `FinalStand`. Leave access at Standalone. Keep Story to offer a second entry.
3. Open **Window → RTS Workspace**, refresh the list and select MyExpedition. **Related** should list NorthernFront and FinalStand. **Validate all** checks every entry, including those outside the default path.
4. Save the copy. Close Unreal Editor before rebuilding. Run `bash validate-content.sh`, then `bash play.sh game MyExpedition`. Confirm FinalStand starts. Use `bash play.sh game MyExpedition Story` to start the campaign instead. Repackage before testing an updated archive.

## Definition rules

- Use schema 1 and a nonblank title. IDs use 1–64 ASCII letters, digits or underscores and start with a letter. Lookup ignores case. Game IDs are unique under `/Game/Games`. Entry IDs are unique within their game.
- Define 1–64 entries. The default must name an entry. Each row has an entry ID, target type, target ID and access policy. Target IDs resolve in the corresponding content folder. A broken alternative prevents launch even when the default is valid.
- For a schema 2 Mission entry, set **Scenario Catalog**, **Map Id**, **Seats** and any **Type Bindings** to [compose a scenario](Scenarios.md). Leaving these fields empty preserves direct mission behavior.

- An optional **Map Id** on a Catalog entry selects a [world and starting layout](Worlds.md). Leave it blank to keep the catalog defaults.
- **Standalone** allows local play. **Host** requires a listen or dedicated server. **Either** permits both. Strategies use practice locally and reference mode on a server. Missions and campaigns with multiple human seats require Host. Direct mission entries use the Entry world.
- Avoid combining game selection with another startup mode, faction override or objective override. Invalid requests stop initialization. A game definition groups launch choices and does not restrict access to separately installed scenarios.

See [content validation](ContentValidation.md) and the [acceptance checklist](Testing.md#phase-713-game-definitions).
