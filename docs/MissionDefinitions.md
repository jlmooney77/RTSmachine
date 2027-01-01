# Mission definitions · Schemas 1 and 2

[Run the examples](Missions.md) · [Architecture](Architecture.md) · [Phase 4](Phase4.md)

For multiple units, cameras, resource overrides and passive opponents use the [schema 2 authoring guide](MissionRosters.md). Schema 2 also accepts optional [Variables](MissionVariables.md) and [Timers](MissionTimers.md). Duplicate WatchPost for an editable example with both arrays. Duplicate SupplyLine to edit [Objectives](MissionObjectives.md), prerequisites and deadlines. Duplicate GateRun to edit [Regions](MissionRegions.md), altitude bounds and filters. Duplicate SignalGate or PulseChain to edit [Triggers](MissionTriggers.md). Use ReliefColumn for [Groups and gameplay actions](MissionActions.md). Duplicate FinalStand or LastScout to edit [Outcomes](MissionOutcomes.md). Use Waypoints and SplitOrders to edit [visibility and markers](MissionView.md). The following single-starter example uses schema 1.

## Create a mission without rebuilding C++

Use the [Mission Authoring tab](MissionAuthoring.md) for a new schema 2 mission or follow the schema 1 Content Browser workflow below.

1. Build the editor target. Open the Content Browser and navigate to **Content → Missions**.
2. Duplicate **FieldSurvey** as **ValleySurvey**, or create a Data Asset of class `RTSMissionDefinition`. Save the asset in this folder or a subfolder.
3. Set **Mission Id** to `ValleySurvey`. Duplicating an asset also copies its ID. Change the ID before saving so the original remains selectable.
4. Set **Display Name** to Valley Survey and add a description. Keep **Schema Version** at 1. Choose the Entry world in Engine Content for **Level**. Enable Show Engine Content if needed.
5. Set the first player slot to `South`, its starter ID to `SouthWorker`, type key to 3 and position to (400, 200, 0). Save the asset.
6. Run `bash play.sh mission ValleySurvey` and inspect `RTSMissionInfo` and `RTSPosition 1`. Repackage for standalone use.

## Validation rules

| Field | Requirement |
| --- | --- |
| Mission ID | Unique across the mission directory, case insensitive. Begin with an ASCII letter. Use up to 64 letters, numbers or underscores. |
| Schema Version | Use 1 for single starters or 2 for configurable rosters. Unsupported versions fail before assignment. |
| Display Name | Required, with nonblank text. |
| Description | Optional text. |
| Level | Soft world reference. Its package path must match the current world, accounting for the PIE prefix. |
| Player Slots | One to eight ordered entries. One persistent starter per slot, with optional additional placements in schema 2. |
| Slot ID and Starter ID | Same syntax as the mission ID. Both share a case-insensitive namespace within the mission. |
| Type Key | Must resolve to a persistent, non-deposit type in the active catalog. |
| Position | Finite X, Y and Z in centimeters, within world bounds and type restrictions. |

The asset contains initial data. The server copies it at startup. Schema 1 grants one starter on login with the default balance. Leave roster fields at their defaults. Schema 2 validates the entire layout and grants every side its assets in one deployment.

For complete examples combining several arrays, see [Mission integration](MissionIntegration.md).

## Implementation

- [Unreal fields](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSMissionDefinition.h) use `UPrimaryDataAsset`, text fields, a soft world reference and an ordered slot array.
- [Portable runtime](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSMission.h) validates before storing the definition. Each runtime accepts one successful initialization.
- [Unreal adapter](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMission.cpp) discovers saved assets under `/Game/Missions`, resolves the requested ID, rejects ambiguous matches and exposes diagnostics.
- [Game mode](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMatch.cpp) initializes the runtime after the catalog and economy are configured. A failed initialization blocks starter creation and simulation updates.

Twenty-four example assets accompany the project. The editor automation case supports `-RTSCreateMissionExamples` for explicitly regenerating missing examples. Normal automation does not write assets. Keep designer-created missions under distinct IDs.
