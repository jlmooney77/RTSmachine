# Phase 2.2 | Visible entities

[Project home](../README.md) · [Camera](Camera.md) · [Console](Diagnostics.md) · [Tests](Testing.md)

For named types with custom attributes, meshes, tint and ground alignment, see [Entity catalogs](EntityCatalogs.md).

## See the original vehicle and beacon

Start a fresh standalone session on the entry map using RTSMatch. Wait for the starter at the origin. Use the in-game console one line at a time.

```text
RTSPause
RTSSpawnAt 1 300 -520 0
RTSSpawnAt 2 420 520 0
RTSStep
RTSRotate 2 0 40 0
RTSStep
RTSVisuals
```

Expect two tracked vehicles and one beacon. The chevron points along each entity's local +X. The host's color is mint and other owners use amber. The second vehicle should point 40° away from the first. The count is three entities. The mesh instance count is higher because each shape has several parts.

Run `RTSTeleport 2 -480 520 100`, then `RTSStep`. The second vehicle keeps its heading and moves up 100 cm. Orbit with Q/E to inspect it. Run `RTSResume`. The beacon disappears when it reaches 40 ticks. Use `RTSRemove 2` to return to one vehicle.

IDs in this example assume a fresh match. Check the labels or LogRTS for actual IDs. Multiple entities at the same XYZ overlap. Use RTSSpawnAt to separate them. Ordinary RTSSpawn uses the type's configured position.

## Presentation controls

| Command | Purpose |
| --- | --- |
| `RTSLabels` | Toggle the on-screen ID, owner and type for the host. |
| `RTSVisuals` | Log the number of presented IDs and mesh instances. |
| `RTSGrid` | Hide the reference grid and camera readout. |
| `RTSHUD` | Hide the diagnostics panel independently. |

The development grid is a screen overlay and draws over geometry. Labels project entity origins and can overlap or show through other geometry. At most 128 on-screen labels are drawn in ID order. This cap does not limit the meshes.

## Configure a type

Game definitions can override mesh and scale by type key. See [presentation profiles](Presentation.md) for precedence and fallback.

Follow the [Data Asset setup](Architecture.md). Each RTSEntityDefinition has two presentation settings.

- **Visual Mesh** accepts an optional static mesh. Use a base-centered pivot with +X forward and +Z up. Its assigned materials are preserved. On the unlit entry map use an emissive material or supply lighting in your own map. The team chevron remains visible.
- **Visual Scale** is uniform, defaults to 1 and accepts 0.01 through 100. It scales the visual and chevron together. It has no effect on simulation coordinates or radius searches.

Restart the session after changing the catalog. With no authored mesh, key 2 uses the beacon and other custom keys use the vehicle. The built-in [worker, factory, soldier, deposits and storage depot](Capabilities.md) have distinct prototype shapes. The defaults use engine primitives and a development tint material. Verify material cooking or provide production assets before packaging.

Entity labels include [current and maximum HP](Health.md) and the [attack target ID](Combat.md) during pursuit and firing. A lethal hit removes the mesh and clears the entity from selection and saved groups.

Unfinished [construction](Construction.md) rises with work progress. World labels show work and a clearance warning when an occupied site cannot close. The factory and outpost use stable mesh instances through completion. During [production](Production.md), the factory label shows the active order ID, work, total queue size and BLOCKED when deployment must wait.

## Scope

The host draws its permitted view. Remote clients draw [interpolated snapshots](Multiplayer.md) using their own ownership colors. Dedicated servers skip the presenter. [Selection](Selection.md) uses visible mesh bounds and the Selectable flag. [Movement](Movement.md) respects configured barriers and completed buildings. Meshes do not participate in collision or automatic avoidance. See [visibility](Visibility.md) and [intelligence](Intelligence.md) for view filtering.
