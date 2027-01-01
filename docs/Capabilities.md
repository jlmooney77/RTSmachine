# Entity capabilities and attributes

[Phase 3](Phase3.md) · [Type assets](Entities.md) · [Console](Diagnostics.md)

Phase 3.0 defines which activities an entity type supports. Movement, [harvesting](Harvesting.md), [construction](Construction.md) and [production](Production.md) are enforced now. [Health](Health.md) starts at the configured maximum. [Attacks](Combat.md) use damage, range and cooldown from the validated type. The examples are provisional tuning values.

## Try the native catalog

Start a fresh standalone session on Entry. Wait for the starter at the origin and run these console commands in order.

```text
RTSPause
RTSType 3
RTSType 4
RTSType 5
RTSSpawnAt 3 -500 -450 0
RTSSpawnAt 4 500 420 0
RTSSpawnAt 5 -500 620 0
RTSStep
RTSSelect 3
RTSMove 800 420 0
RTSStep
RTSPosition 3
RTSResume
```

Type keys configure spawns. Entity IDs identify the resulting objects. In this fresh example the factory is type 4 and ID 3. Its move returns Restricted and its position remains (500, 420, 0). Select the worker and right-click to move it after resuming. The factory is stationary and has no heading chevron. This diagnostic spawn leaves navigation unchanged. Completed construction adds a blocking footprint.

| Key | Native role | Capabilities | Max HP | Configuration |
| --- | --- | --- | ---: | --- |
| 1 | Starter vehicle | Move | 100 | 500 cm/s |
| 2 | Temporary beacon | Move | 100 | Original 40-tick lifetime |
| 3 | Worker with forks | Move, Gather, Build | 80 | 350 cm/s, capacity 50, gather 5 and build 2 per tick |
| 4 | Factory with twin stacks | Produce | 600 | Product key 5, 40 ticks per soldier, 100 work, 180 cm half width |
| 5 | Soldier with turret | Move, Attack | 150 | 500 cm/s, 15 damage, 800 cm range, 20 ticks between attacks |
| 6 | Metal deposit | Stationary | 100 | Resource 1, stock 125 |
| 7 | Energy deposit | Stationary | 100 | Resource 2, stock 32 |
| 8 | Storage depot | Stationary, Storage | 100 | [Accept owner deliveries](Delivery.md) |
| 11 | Outpost | Stationary, Buildable | 100 | 60 work, 130 cm half width |

## Configure an entity asset

Use a [URTSEntityDefinition](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSMatch.h) in the match's Types list. The first type supplies the starter. Set Lifetime Ticks to zero for persistent units. The Gameplay fields determine capabilities, so any key can represent a worker or soldier. A mobile type can combine both. The native examples are used only when no rules asset is supplied.

- Max Health must be positive. Speed remains positive even for stationary assets, which report zero effective movement speed.
- Set Cargo Capacity and Gather Rate together. Use positive integers for both to enable gathering, or zero for both to disable it.
- Storage requires a stationary type with no deposit fields.
- A positive Build Rate enables building. Gathering and building require mobility.
- A nonzero Product Key requires a stationary producer. The referenced type must exist, be mobile and have a price. Production Ticks must be positive. Declaration order is irrelevant.
- Damage, Range Cm and Cooldown Ticks must all be positive or all zero. Range must be finite. Negative values are rejected.

At initialization the [model](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSModel.h) validates the complete catalog before publishing it. Invalid definitions fail initialization. Change the asset and restart the match. RTSType reads static data on either player. Authority uses its validated catalog and clients resolve type keys from the shared rules. Max HP and cargo capacity describe limits only. Cargo and stock are replicated. Queue progress and rally points also replicate. Snapshots include current and maximum HP. They also carry the current target ID and the earliest next firing tick.
