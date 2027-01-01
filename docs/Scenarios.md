# Phase 9.9 — Scenario and world composition

[Phase 9](Phase9.md) · [Game entries](GameDefinitions.md) · [Layouts](Worlds.md) · [Testing](Testing.md#phase-99-scenario-and-world-composition)

A scenario is a Mission entry that selects a catalog, a layout and a start for each mission slot. The same mission can run in different places, and several missions can use the same deck. The engine builds a copy for the match. Editing the game entry leaves the source mission, map and catalog intact.

## Try the examples

Use [ScenarioKit](../Content/Manifests/ScenarioKit.uasset) and [ScenarioLab](../Content/Games/ScenarioLab.uasset). Run one command at a time from the repository root. Exit the game before switching examples.

```bash
bash play.sh manifest ScenarioKit
bash play.sh manifest ScenarioKit ScenarioLab LongSupply
bash play.sh manifest ScenarioKit ScenarioLab CrossRush
bash play.sh manifest ScenarioKit ScenarioLab SplitWatch
```

| Entry | Mission | Catalog | Map and player starts |
| --- | --- | --- | --- |
| CrossSupply (default) | SupplyLine | FieldOrders | CrossDeck, West at (0, −1500, 0) |
| LongSupply | SupplyLine | FieldOrders | LongDeck, West uses South at (−2500, 0, 0) |
| CrossRush | RushOrder | Workshop | CrossDeck, West at (0, −1500, 0), 300 ticks to reach Stockpile |
| SplitWatch | SplitOrders | FieldOrders | LongDeck, West uses South and passive East uses North at (2500, 0, 0) |

Open the console with **~** and use `RTSPause`, `RTSMap`, `RTSMissionRoster`, `RTSPosition 1` and `RTSObjectives`. On either SupplyLine run, `RTSPosition 2` shows the deposit 400 cm east along the X axis from the builder. Both layouts load `/Game/Levels/RelayDeck`. Launching SupplyLine directly still uses its original Entry level and type keys.

## Build a scenario

1. Duplicate ScenarioLab under `/Game/Games`. Give the game a unique ID and set its default entry. You can test with `bash play.sh game MyGame MyEntry` before adding it to a [manifest](GameManifests.md).
2. Choose **Mission** and set **Target Id** to a schema 2 mission authored on `/Engine/Maps/Entry`. Set **Scenario Catalog** and **Map Id** together. The layout supplies the level, bounds, named starts, cameras and optional terrain. The catalog supplies types, economy, tick rate, barriers and rules. Leave catalog **Match Players** and **Objective Key** at zero. Avoid combining a catalog victory rule with mission outcome rules.
3. Add one **Seats** row per mission slot (1–8). Set **Slot Id** and **Start Id** by name. Matching ignores case. Each start can be used once. Mission order determines admission order. A passive seat deploys without a connected player. Keep at least one human and choose **Host** for two or more humans.
4. Set **Type Bindings** from mission integer keys to catalog entity IDs. Omitted keys must already work in the chosen catalog. Each binding must be used. The engine resolves starters, additional placements, construction and production goals, region filters and spawn group members. Delivery goals and opening balances keep their resource keys. Check the original goal text and resource names for the new catalog.
5. Run [content validation](ContentValidation.md). Every entry must resolve. The validator prepares a temporary model and deploys the full roster, catching incompatible balances, positions, footprints and type combinations before admission to a live match.

| Mission key | FieldOrders | Workshop |
| --- | --- | --- |
| 3 | FieldRig (407) | Fabricator (103) |
| 4 | RelayForge (301) | AssemblyBay (101) |
| 5 | FieldRig (407) | Surveyor (102) |
| 6 | AlloyVein (509) | OreSeam (104) |
| 8 | FieldDock (612) | TransferHub (105) |

SupplyLine and RushOrder use all five bindings. SplitOrders uses only 3 and 4. For a two-seat headquarters match, choose the same stationary buildable starter type for both bases or use the native headquarters.

For a two-seat headquarters mission, set [Scenario AI](GeneralizedAI.md) to give the second passive slot to a computer profile. The first slot must be human. Without a profile the passive seat remains idle.

## Placement and compatibility

The slot takes its start position and camera from the layout. Each additional placement keeps its XYZ offset from the original starter. Authored regions, markers and scripted world positions stay fixed. Check their reachability on each layout. A successful deployment does not establish that every objective is achievable.

The authority logs `RTS scenario` with the resolved entry, mission, catalog, map and signature. The manifest registry includes the composed content. Saves use the level and map ID plus simulation content checks. Keep a save with the definitions that created it. Campaign, strategy, native lobby and direct mission launch paths retain their own setup.

The architecture suite runs all four entries in the editor and Development package, checks the first two placements and compares state before and after a save, step and load. See [regression](Regression.md) for the report.
