# Mission regions

Use [Region center](MissionAuthoring.md#place-from-the-level) in the editor to copy an actor position while preserving the box dimensions.

[Run missions](Missions.md) · [Mission definitions](MissionDefinitions.md) · [Testing](Testing.md)

A region is a named 3D box. The server records which entity centers are inside it and reports crossings on simulation ticks. Regions can overlap. They do not obstruct movement or change the terrain.

## Guide a player through a route

Set Marker Variable to an existing integer variable and Marker Value to the step at which to show the box center. Leaving the variable blank disables the marker. The marker inherits the variable's visibility. Slot and type filters govern entry, independently of marker visibility. [Operation Northern Pass](MissionIntegration.md#operation-northern-pass) advances RouteStage on qualifying entries and hides the final marker on completion.

## Try GateRun

After [building the editor](Missions.md), run `bash play.sh mission GateRun`. Open the host Development console with the tilde key. There is one vehicle, ID 1. Regions are invisible in this phase. Use the console and Output Log to observe them.

1. Enter `RTSRegions`. StartPad contains #1. The other regions are empty.
2. Enter `RTSRun GateRun` once. The [example script](../Scripts/GateRun.rts) pauses the simulation, moves the vehicle 50 cm in two steps and teleports it to Z = 100, 201 and 200 on successive steps. It leaves the simulation paused.
3. Enter `RTSRegions` again. Compare your totals with the table below. Use `RTSRegion Overlook` to see its bounds and filters.
4. Enter `RTSRemove 1`, then `RTSStep`, then `RTSRegion Overlook`. The region should now have zero occupants, two entries and two exits. An extra step leaves these totals unchanged.

| Region | Occupants after script | Entries | Exits | What happened |
| --- | --- | ---: | ---: | --- |
| StartPad | None | 1 | 1 | Deployment counted as entry. Movement left the pad. |
| Beam | None | 1 | 1 | The vehicle crossed X = 12 to 18 in a single 25 cm step. |
| Gate | None | 1 | 1 | X = 25 landed on the closed face. Teleporting upward left the gate. |
| Overlook | #1 | 2 | 1 | Both Z = 100 and 200 are inside. Z = 201 is outside. |

Search the server log for `Mission crossing`. Events include region, direction, entity, tick, cause, owner and type. The script uses relative steps. Absolute ticks depend on how long the game ran before you paused it. Relaunch for fresh counters.

## Compare altitudes in HighPass

Start `bash play.sh mission HighPass`. Enter each command on a separate line.

```
RTSPause
RTSRegions
RTSTeleport 1 0 0 0
RTSStep
RTSRegions
```

At Z = 150 the starting vehicle is in Ridge and WestAir. At Z = 0 it is in Valley only. Teleport back with `RTSTeleport 1 0 0 150` and step again. Spawn a worker with `RTSSpawnAt 3 100 0 150` and step. Ridge should now contain two entities. WestAir counts only West's type 1 vehicle. Resume with `RTSResume`.

## Author a region

Duplicate GateRun in **Content → Missions**, give the asset a unique Mission Id and keep Schema Version at 2. Edit **Regions**, save and relaunch by ID. The array may be empty or contain up to 64 entries.

| Field | Rule |
| --- | --- |
| Id | Unique among regions ignoring case. Start with an ASCII letter. Use up to 64 letters, digits and underscores. |
| Lower and Upper | Opposite corners in world centimeters. Each lower coordinate must be strictly smaller than its upper coordinate. Both corners must be finite and inside the map. |
| Slot Id | Blank accepts all owners. A named filter must match a roster slot. |
| Type Key | Zero accepts all types. Otherwise choose a catalog type. An entity must pass both filters. |

A malformed definition prevents startup. To test this, set Upper Z equal to Lower Z and launch your copy. Expect `Invalid region bounds` before deployment. Restore the height and relaunch.

## Crossing rules

- All faces are inclusive. A center on a face counts even if the entity mesh extends outside the box. A single tangent point between outside endpoints produces no events.
- Each actual movement segment is checked, including turns within one tick. Crossings follow the route in travel order. Ties use the authored region order.
- A teleport compares the previous membership with the destination. Jumping over a region produces no crossing there. Several accepted teleports in one tick are processed in command order.
- Spawns inside count as entries. Removal, expiration, destruction and canceled construction clear membership. A denied command, stationary tick or repeat query creates no new event.
- Counts are cumulative for the launch. Member IDs appear in ascending order. Large lists end with an ellipsis while totals remain exact. Queries are host diagnostics. Use [Enter and Exit triggers](MissionTriggers.md) to react to crossings. Player-facing UI remains on the [roadmap](Phase4.md).
