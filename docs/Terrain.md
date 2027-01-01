# Phase 8.5 — Terrain

[Worlds and maps](Worlds.md) · [Track A](Phase8.md) · [Acceptance checklist](Testing.md#phase-85-terrain)

TerrainLab runs the same catalog, level, camera and starting positions on two different height grids. The amber cells block movement. Teal hills allow movement but reject buildings. Dark cells satisfy both grade limits. Units, clearance, resources and other placement rules can still prevent a build.

## Compare the routes

Build the editor with `bash build.sh`. Run each example separately from the project root.

```bash
bash play.sh game TerrainLab
bash play.sh game TerrainLab Pass
```

Open the console with **~** and enter `RTSRun Terrain` once per fresh standalone game. The [example script](../Scripts/Terrain.rts) adds a training opponent and a Surveyor, reports visibility, orders the Surveyor across the center and resumes play. Zoom out with the mouse wheel to see the far side.

| Layout | Terrain profile | `RTSTerrain 0 0` | Initial sight and route |
| --- | --- | --- | --- |
| [Ridge](../Content/MapDefinitions/Ridge.uasset) | [HighRidge](../Content/Terrains/HighRidge.uasset) | 550 cm, walk 0, build 0 | #2 hidden. #3 turns toward the end of the ridge. |
| [Pass](../Content/MapDefinitions/Pass.uasset) | [OpenPass](../Content/Terrains/OpenPass.uasset) | 0 cm, walk 1, build 1 | #2 visible. #3 moves straight through the gap. |

![A cyan Surveyor rounds the end of HighRidge. The opponent is hidden.](images/HighRidge.png)

![The same Surveyor crosses OpenPass with a visible pink opponent.](images/OpenPass.png)

Both captures use the same camera. For the overhead view, hide the default overlays with `RTSHUD`, `RTSGrid` and `RTSLabels`. Enter `RTSFocus 0 0 0` and `RTSCameraShot 10 44 -48 5100 66`. Press Space to return.

## Inspect an order

`RTSTerrain X Y` samples the local height and the two cell grade limits. At internal grid lines it reports the positive-side cell. The outer edge uses the last cell. This diagnostic ignores occupancy, navigation margins and footprint size. Use `RTSPreview` for the authoritative placement check.

In a fresh standalone Ridge game, enter one command per line.

```text
RTSPause
RTSStep
RTSTerrain 2500 -1000
RTSSpawnAt 103 -800 -1400 0
RTSStep
RTSSelect 2
RTSPreview 101 2500 -1000 0
RTSPreview 101 -1700 -1600 0
RTSResume
```

The hill is 150 cm high. The first Assembly Bay preview is blocked and the second is valid. Select a mobile unit and right-click the teal hill to move onto it. Use `RTSPosition` with the unit ID to inspect its altitude. The cursor ray intersects the nearest ground triangle for movement and construction.

For multiplayer, run `bash play.sh host-game TerrainLab Ridge` and `bash play.sh join` in separate shells with matching content. On the second player, check `RTSTerrain 0 0` and `RTSVisibility 1`. Expect a hidden first factory. Repeat with Pass and expect visible. The authority sends the profile reference and filters entity snapshots per player. Both peers need the same installed assets.

## Author a terrain profile

1. Duplicate HighRidge in `/Game/Terrains` or create an **RTS Terrain Definition** data asset there. Assign a unique **Terrain Id**. Give a duplicate [map definition](Worlds.md#author-a-map) a unique ID and select the new asset in **Terrain**. Reference the map from a catalog entry such as [TerrainLab](../Content/Games/TerrainLab.uasset).
2. Set **Origin** to the world's lower XY corner. Use 1–32 **Columns** and **Rows**, with square **Cell Cm** from 10 to 100,000. Origin plus cell count times width must reach the upper XY corner exactly. Each example uses 20 × 20 cells, 500 cm wide, starting at (−5000, −5000).
3. Supply exactly `(Columns + 1) × (Rows + 1)` integer **Heights Cm** in world Z, within both the world bounds and ±100,000 cm. Write corners along +X first, then +Y. Corner (x, y) has index `y × (Columns + 1) + x`. In the 441-sample example the center is index 220. To open the pass, set indices 219–221 to zero and keep 218 and 222 at 550.
4. Set **Build Grade Percent** and **Walk Grade Percent** with `0 ≤ build ≤ walk ≤ 1000`. Grade is rise per 100 horizontal units. The steeper of a cell's two triangles controls both checks. The examples use 5 and 50. Set **Sight Range Cm** between 1 and 100,000 for mobile units and buildings. Both examples use 4,000.
5. Leave room for the full start footprint and the navigation margin. Check every catalog altitude restriction against the full height range. Keep level geometry below the surface to avoid clipping. Use **Window → RTS Workspace → Validate all**, save and run `bash validate-content.sh`. Follow **Related** from the map to its world and terrain.

## Simulation contract

- The [portable grid](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSTerrain.h) splits each cell from its low XY corner to its high XY corner. Ground units travel at horizontal speed and sample Z at every movement step. The renderer builds a collision-free mesh once from the same triangles. Dedicated servers skip rendering.
- Impassable cells merge into horizontal runs. Identical runs in adjacent rows join into rectangles. They share the 32-barrier navigation budget with catalog obstacles and completed buildings. Reserve capacity for construction. A building must satisfy the grade limit across its entire footprint.
- Sight uses 3D range and a line 100 cm above the ground at both ends. Terrain touching or crossing that line blocks sight. The simulation checks grid and diagonal crossings. Movement and sight can disagree on a low, steep obstacle. The profile uses individual sight with no shared vision or remembered contacts.
- [Schema 2 snapshots](Serialization.md) include the ground data in the content fingerprint. Changing the samples or grade limits invalidates earlier saves and recordings for that map. Maps with **Terrain** unset keep schema 1, free XYZ movement and cursor targeting on the focus plane.
- This milestone covers fixed height grids on catalog maps. Each XY location has one ground height. Overhangs, deformation, airborne lanes and game-specific landscape art are outside this fixture.

`bash regression.sh presentation` runs the portable tests, content checks, Unreal automation, both standalone layouts and a listen-server match. To recreate missing terrain fixtures during development, run the editor automation test `RTS.Foundation.Terrain` with `-RTSCreateTerrainExamples` after installing RelayWorld, RelayDeck and Workshop. Existing assets are preserved.
