# Phase 4.9 — Mission authoring

Use [RTS Workspace](Editor.md) to open this panel alongside related definitions.

Use **Window → RTS Mission Authoring** in the Unreal level editor to create, edit, validate and test a mission. If the tab is missing after updating the project, close the editor, run `bash build.sh` and reopen `RTSmachine.uproject`. The tab belongs to the editor target. The game reads saved mission assets.

Duplicate an [integrated mission](MissionIntegration.md) to edit a complete scenario. In HoldTheLine, inspect Assault under Triggers. In OperationNorthernPass, compare each region’s marker value to its Enter condition.

## Make a playable mission

1. In the tab's **New mission ID** field enter `MyFoundry` and click **New**. The draft lives in `Content/Missions`. It uses schema 2, the Entry world, one West worker, 800 Metal and 300 Energy.
2. Set **Display Name** and **Description** in the Details form. **Row** counts from 1. The first entry in a Details array may be labeled index 0.
3. Leave Row at 1. Click **+ Factory goal for slot**. Expand **Objectives** and its first entry. The new `Factory1` objective credits West for completing one type 4 factory. Set **Show Marker** and **Marker Position** to (500, 0, 0). Alternatively, [copy a point from the level](#place-from-the-level).
4. Click **+ Notice for goal**. Expand **Triggers**, then `Report1` and its **Actions**. The Completed event references `Factory1` and sends a one-time notice to West. Change the message if desired. Renaming the objective requires updating Source Id too.
5. Click **Validate**. Resolve any reported issue and repeat. Click **Save & Test**. This saves only the mission package and launches a separate window using the project, selected world and mission ID. Save level changes separately before testing.
6. In the game, open the console and enter the following commands individually. The factory should finish, the goal should update and the notice should appear once. The mission continues until you add an outcome.

```text
RTSPause
RTSSelect 1
RTSBuild 4 500 0 0
RTSResume
```

Close the test window to return to editing. A fresh launch reads new edits. For a roster with multiple human slots, the test starts a listen server. Run `bash play.sh join` in another shell for each additional seat.

## Place from the level

Open the same world assigned to **Level** and select exactly one actor in the viewport or World Outliner. A temporary Target Point works well. Set **Row** and use the corresponding button. Only the actor's current world position in centimeters is copied. Moving or deleting the actor afterward does not change the asset. Use **Ctrl+Z** to undo a placement. The buttons leave the actor and level untouched.

| Button | Row selects | Effect |
| --- | --- | --- |
| Starter | Player slot | Move its starting entity |
| Camera home | Player slot | Set the starting focus |
| Goal marker | Objective | Enable the [marker](MissionView.md) and copy its position |
| Region center | Existing region | Move both corners and preserve the dimensions |

Use **Regions → +** to add a box and give it an ID before centering it. Use a project-owned map for persistent level edits. The marker is guidance. Construction credit depends on owner, type and completion. A build elsewhere also counts.

## Make a timed variant

Select [FoundryLesson](../Content/Missions/FoundryLesson.uasset) in the picker. Enter a new ID and click **Duplicate**. This copies the current in-memory definition and resets its ID and display name. The original stays separate. Use the new asset's Details form to reproduce [FoundryRush](../Content/Missions/FoundryRush.uasset).

- Set Factory1's **Time Limit Ticks** to 600. At 20 Hz that gives 30 seconds after activation.
- Add two rows to **Outcomes**. Use ObjectiveCompleted with Source Id `Factory1`, Id `FactoryOnline`, Victory and Winner Slot `West`. Use ObjectiveFailed with the same source, Id `DeadlineMissed`, Defeat and an empty Winner Slot.
- Save and test. Building promptly wins. On a fresh launch, let time elapse to see defeat at tick 601.

For the supplied examples, run `bash play.sh mission FoundryLesson` or `bash play.sh mission FoundryRush`. The same build commands work for both.

## Validation and scope

- **Validate** checks the live draft without saving. **Save** and **Save & Test** run the same checks first. Ordinary Content Browser saves are independent. New and duplicated assets remain unsaved until saved in Unreal.
- IDs must be unique ignoring case across `/Game/Missions`. Use up to 64 ASCII letters, digits or underscores, beginning with a letter. Creation rejects existing package paths. Keep drafts under this directory for discovery and cooking.
- The tab checks that Level is a saved world, then runs the [runtime validator](MissionDefinitions.md) with the built-in catalog or headquarters catalog. Resolve the first reported issue and validate again. Custom rules, world overrides and gameplay feasibility need a playtest. Runtime initialization remains authoritative.
- The shortcuts target schema 2. The Details form also edits existing schema 1 assets. Use the normal array controls for other [objectives](MissionObjectives.md), [conditions and trigger actions](MissionTriggers.md), [regions](MissionRegions.md) and [outcomes](MissionOutcomes.md).
- Rebuild [packaged games](Packaging.md) after saving assets. Include additional maps in the cook. See [acceptance checks](Testing.md#phase-49-mission-authoring).
