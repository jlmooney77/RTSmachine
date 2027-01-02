# Phase 8.2 — Entity definitions and visual models

[Track A](Phase8.md) · [Games](GameDefinitions.md) · [Themes](Themes.md) · [Testing](Testing.md)

A catalog gives a game entry its own entity types, economy and starting positions. It uses the existing simulation capabilities. Adding another scout with different attributes and a different static mesh requires only data assets. A new behavior still needs engine support.

Use [rules and conditions](Rules.md) to define studies, production requirements and a victory condition.

Use [catalog orders](Orders.md) to name gameplay actions and associate a building with a construction order.

For reusable behavior, follow [entity composition](EntityComposition.md). The instructions below describe the original flat fields.

See [resource catalogs](Economy.md#resource-catalogs) to override prices without duplicating entity assets.

## Try FoundryLab

Run `bash play.sh game FoundryLab` from the project root after building the editor. One Assembly Bay appears at the origin. In the Development console, enter `RTSType 102` for the Surveyor's name, description and attributes. Then enter `RTSRun Workshop` to place the other four examples and pause. The [script](../Scripts/Workshop.rts) toggles the diagnostic panel. Use `RTSHUD` to toggle it back and `RTSResume` to continue.

![Workshop with the Surveyor and Ore Seam above the Assembly Bay and the Transfer Hub and Fabricator below](images/FoundryLab.png)

| Key | Example asset | Model | Capability |
| --- | --- | --- | --- |
| 101 | [AssemblyBay](../Content/Entities/AssemblyBay.uasset) | Cube | Starter factory with 700 HP. Trains type 102 in 12 ticks. Construction costs 150 Metal. |
| 102 | [Surveyor](../Content/Entities/Surveyor.uasset) | Cone | Mobile scout with 90 HP, 640 cm/s speed and 12 damage at up to 650 cm. Costs 75 Metal. |
| 103 | [Fabricator](../Content/Entities/Fabricator.uasset) | Sphere | Builder and harvester with 40 cargo capacity. |
| 104 | [OreSeam](../Content/Entities/OreSeam.uasset) | Cylinder | Deposit with 250 Metal. |
| 105 | [TransferHub](../Content/Entities/TransferHub.uasset) | Cube | Storage for deliveries. |

To test production independently, start a fresh game and enter `RTSSelect 1`, then `RTSProduce`. After completion, `RTSResources` should show 425 Metal and zero held. The script uses diagnostic spawns, which bypass production costs.

For a listen server run `bash play.sh host-game FoundryLab Workshop` and use `bash play.sh join` from a second local shell. Use matching builds and assets. The host selects Workshop. The second starter is at (0, 1600, 0) cm.

## Reuse a catalog on a different map

[AtlasLab](Worlds.md) uses Workshop without modifying its assets. A mapped game uses the world’s bounds, the map’s ordered starts and camera homes, and the catalog’s starter type, economy and navigation settings. [TerrainLab](Terrain.md) uses the same catalog and adds ground height, slope limits and sight through its map profiles.

## Author another type

1. In the Content Browser duplicate Surveyor under `/Game/Entities`. Use the **RTS Catalog Entity** data asset class for a new asset. Assign a unique **Entity Id**, a **Display Name** and a positive numeric **Key**, for example 106. IDs identify authored assets. Keys identify simulation types. An individual spawned entity gets its own instance ID.
2. Set movement, health and capabilities. Use positive speed even for stationary entities and set **Stationary** to prevent movement. A lifetime of zero persists until removal. Use a valid mobile **Product Key** for factories. Give products and buildable structures a price with one positive amount per resource.
3. Set **Visual Mesh** to a shared static mesh, **Visual Scale** between 0.01 and 100, **Team Tint** for team coloring and **Align To Ground** to lift the mesh by its lower bound. A `TeamColor` material slot confines tint to that slot. Without one the whole mesh is tinted. Disable both options to preserve authored materials and pivot. Leave the mesh empty for the engine fallback. Keep theme-specific meshes in a [theme library](Themes.md). A game mesh override takes precedence over the theme, which takes precedence over the entity. Visual size does not change the construction footprint or weapon range.
4. Duplicate [Workshop](../Content/EntityCatalogs/Workshop.uasset) in `/Game/EntityCatalogs`. Set schema 1 and a new **Catalog Id**. Append the new asset to **Types**. The first item supplies the starter and its spawn position. Keep keys unique within the catalog. Check world bounds, blocked areas, resources and additional player starts. For a fixed multiplayer match provide enough starts and select **Host** access on the game entry.
5. Duplicate [FoundryLab](../Content/Games/FoundryLab.uasset) under `/Game/Games`. Change **Game Id** to `MyLab`. Set the entry's **Target** to **Catalog** and **Target Id** to the new catalog ID. Save all three assets. Use **Window → RTS Workspace → Related** to follow the links and **Validate all** to check them.
6. Run `bash validate-content.sh` on saved content. Launch `bash play.sh game MyLab`, inspect `RTSType 106` and try `RTSSpawnAt 106 700 0 0` in a running game with space at that position.

A [scenario](Scenarios.md) can use this catalog for a mission. Bind source type keys to entity IDs and check opening resources and delivery goals against the catalog economy.

Catalog entries are independent of existing mission, campaign and strategy entries. They do not replace the native roster globally. Keep keys and gameplay definitions stable for saves and recordings. The gameplay state records simulation data while clients resolve visual assets locally. Protocol 5 is unchanged. Use the optional [animation profile](Animation.md) to animate a static model.
