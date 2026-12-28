# Phase 2.3 | Entity selection

[Project home](../README.md) · [Camera](Camera.md) · [Diagnostics](Diagnostics.md) · [Testing](Testing.md)

## Try it in a fresh match

Use standalone play with the default catalog. Wait for the starter to appear. In the game console, enter one line at a time.

```text
RTSPause
RTSSpawnAt 1 420 550 0
RTSSpawnAt 2 -430 580 0
RTSStep
```

Close the console. Click the starter and look for a gold ring. Shift-click the other vehicle and press Ctrl+1. Click the beacon to replace the selection. Press 1 to recall the two vehicles, then F to center the camera between them. Drag a rectangle around all three. Resume with RTSResume. The beacon disappears at age 40 and its ID drops out of the selection and any saved groups.

## Controls

| Input | Effect |
| --- | --- |
| Left-click | Select one eligible entity. Empty space clears the selection. |
| Shift-click | Toggle one entity. An empty click leaves the set intact. |
| Left-drag in any direction | Select eligible entities whose projected origins lie inside the rectangle. |
| Shift-drag | Add the rectangle's hits. |
| Ctrl-click | Select the clicked type across the current viewport. |
| Ctrl+Shift-click | Add that type to the existing selection. |
| Ctrl+0 through Ctrl+9 | Replace the numbered group with the current selection. Save an empty set to clear a group. |
| 0 through 9 | Replace the selection with that group. An empty group clears it. |
| Shift+number | Add a group without duplicates. |
| F | Focus the camera at the mean XYZ of selected entities. Zoom and orbit angles are preserved. |
| C | Clear selection and cancel any pending drag. |

Use the top number row. Keep modifiers held through mouse release. A displacement of five viewport pixels or more counts as a drag. Edge scrolling stops during the drag. If the cursor leaves the viewport, the console opens, focus is lost, or middle drag begins, the current gesture is canceled. Right-click an enemy to [attack](Combat.md) or open ground to [move selected entities](Movement.md), Shift-right-click to queue or press X to stop.

## Rules and limitations

Only owned entities with **Selectable** enabled in their RTSEntityDefinition qualify. Existing definitions default to enabled. Restart the match after editing the asset. The gold rings and count remain visible with RTSHUD, RTSGrid and RTSLabels turned off in development builds. Selection changes immediately while RTSPause is active. Spawn, removal and expiry still require simulation ticks.

A click tests the nearest eligible transformed mesh-part bounding box, including heading markers. Bounding boxes can include empty space around curved or irregular meshes. Ties favor the lower ID. Screen filters use projected origins without terrain or occlusion tests. UI labels and rings are decoration. Select the body or marker.

Selection and groups belong to the local controller for this match. Changing the selection never cancels orders. The server checks each targeted entity independently. Groups store stable IDs, so a replacement entity does not inherit membership. Remote picking follows the [displayed client meshes](Multiplayer.md). This milestone targets one local viewport per process.

## Console checks

Use `RTSAddSelection <id>` to extend the selection for a [formation](Formations.md). Use RTSSelect followed by one owned ID to replace the selection, RTSSelection to log all selected IDs and RTSClearSelection to clear the set. RTSSaveGroup and RTSRecallGroup take one slot from 0 to 9. RTSFocusSelection centers the camera. Rejected ID requests preserve the current set. The console can select an eligible off-screen ID.
