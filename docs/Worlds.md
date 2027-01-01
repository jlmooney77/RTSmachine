# Phase 8.4 — Worlds and maps

[Track A](Phase8.md) · [Game definitions](GameDefinitions.md) · [Entity catalogs](EntityCatalogs.md) · [Acceptance checks](Testing.md#phase-84-worlds-and-maps)

A **world** names a saved Unreal level and the playable XYZ bounds. A **map** places players and their cameras inside that world. A game entry pairs the map with an entity catalog. Several layouts can reuse the same level, meshes and gameplay rules.

## Play AtlasLab

After building the Development Editor, run one command from the repository root.

```bash
bash play.sh game AtlasLab
```

CrossDeck starts with one Assembly Bay. Open the console with **~**. Use `RTSMap` to inspect the loaded package, camera home and bounds. Use `RTSPosition 1` to locate the starter. Enter `RTSRun Deck` to add a Surveyor and Fabricator, hide the debug overlays and pause for inspection.

![CrossDeck with an Assembly Bay, Surveyor and Fabricator on the tiled RelayDeck level](images/RelayDeck.png)

The [Deck script](../Scripts/Deck.rts) assumes a fresh CrossDeck session with default overlays. Use `RTSHUD`, `RTSGrid` and `RTSLabels` to bring them back, then `RTSResume`. The floor seams and perimeter are visual landmarks. Movement uses the simulation bounds and catalog navigation rules. Terrain sampling is planned for Phase 8.5.

To compare the alternate layout, exit and run `bash play.sh game AtlasLab LongDeck`. From a fresh standalone sandbox, `RTSPlayGame AtlasLab LongDeck` also opens it. `RTSGames` lists entry IDs and associated map IDs.

| Layout | Seat | Starter XYZ (cm) | Camera focus XYZ (cm) |
| --- | --- | --- | --- |
| [CrossDeck](../Content/MapDefinitions/CrossDeck.uasset) | West | (0, −1500, 0) | (0, −1350, 0) |
| CrossDeck | East | (0, 1500, 0) | (0, 1350, 0) |
| [LongDeck](../Content/MapDefinitions/LongDeck.uasset) | South | (−2500, 0, 0) | (−2250, 0, 0) |
| LongDeck | North | (2500, 0, 0) | (2250, 0, 0) |

Both layouts use [RelayWorld](../Content/Worlds/RelayWorld.uasset), [RelayDeck](../Content/Levels/RelayDeck.umap) and the [Workshop catalog](../Content/EntityCatalogs/Workshop.uasset). The deck covers 100 × 100 metres. Its simulation limits in centimetres are (−5000, −5000, −500) through (5000, 5000, 2000).

## Host and join

1. Launch `bash play.sh host-game AtlasLab CrossDeck` in one shell.
2. Wait for the host's Assembly Bay. In another shell run `bash play.sh join` on the same computer, or `bash play.sh join HOST_ADDRESS` from another machine with matching content.
3. Enter `RTSMap` on both peers. Expect `/Game/Levels/RelayDeck` on both. Check the focus coordinates against the table. The host log should assign West to player 1 and East to player 2.
4. Confirm each player can select their own factory and train a Surveyor. An extra guest beyond the available starts receives no starter.

Unreal handles the network connection and level transfer request. Install matching content on both peers before connecting. Clients join by address. The server selects the layout and sends each player's camera configuration. The map start names describe locations. Existing sandbox seat IDs remain in use for sessions.

## Author a map

For ground-following units, assign a [terrain profile](Terrain.md#author-a-terrain-profile) to the map. The world supplies the level and limits. The optional profile supplies heights, grade limits and sight range. AtlasLab leaves this field empty.

1. Save a level under `/Game/Levels`. Leave the game mode override unset to inherit RTSMatch. Keep the playable surface aligned with your authored coordinates. For a first experiment use RelayDeck.
2. Duplicate RelayWorld under `/Game/Worlds` or create an **RTS World Definition** data asset. Give it a unique **World Id**, a **Level** reference and finite **Lower** and **Upper** corners. Each upper coordinate must exceed its lower counterpart.
3. Duplicate CrossDeck under `/Game/MapDefinitions` or create an **RTS Map Definition**. Set **Map Id**, select the world in **Environment**, and add 1–64 **Starts**. Each row has a unique **Start Id**, a starter position and an independent camera focus. The first row is used in standalone play. Guests use admission order and reserved players use their assigned player index.
4. Duplicate [AtlasLab](../Content/Games/AtlasLab.uasset) under `/Game/Games`. Set **Game Id** to `MyAtlas`. Give the default entry a **Catalog** target, **Target Id** of `Workshop` and your new **Map Id**. Choose **Either** for a sandbox supporting local and hosted play. Fixed multiplayer catalogs require **Host**.
5. Save all assets. Follow **Window → RTS Workspace → Related** from the game to the map and then the world. Inspect the actual level through the world's Level picker. Run **Validate all** and `bash validate-content.sh` before trying `bash play.sh game MyAtlas`.

Use 1–64 ASCII letters, digits or underscores for IDs, starting with a letter. IDs are case-insensitive within their type. Keep the catalog valid in its own right. Its first type supplies the starter. The map replaces the catalog's starting positions and the world replaces its bounds for this launch. Every type's default spawn must fit the new world. Starts must respect the starter's altitude restrictions, footprint, blocked areas and navigation clearance. Fixed matches need enough starts for every player. Shared catalog assets stay unchanged.

## Launch, persistence and packaging

- A blank **Map Id** keeps existing catalog behavior. A schema 2 Mission entry can bind to a layout through [scenario composition](Scenarios.md). Direct missions, campaigns and strategies keep their own level and spawn systems.
- `URTSGameEngine` resolves a local Entry URL before loading the level. The match verifies the actual package before admitting players. Use `/Engine/Maps/Entry?RTSGame=AtlasLab?RTSEntry=LongDeck` as a single quoted Development executable argument. Use the game entry to select a layout. Opening the level alone does not select Workshop.
- The level package and map ID identify mapped saves, command histories and replays. CrossDeck and LongDeck cannot load each other's files. Keep IDs stable and use separate slot names. To reload a CrossDeck slot named Deck use `bash play.sh load Deck game AtlasLab CrossDeck`.
- The project cooks the Levels, Worlds and MapDefinitions directories. Rebuild the package after editing content. The [packaged game checks](../Tests/Regression/packaged.py) verify the actual level, camera focus and first spawn. Native packaging is a separate check from the editor suite.

Run `bash regression.sh presentation` to exercise [definition validation](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSWorldTests.cpp), [layout and save compatibility](../Tests/Regression/quick/worlds.sh) and a [two-process match](../Tests/Regression/full/worlds.sh).
