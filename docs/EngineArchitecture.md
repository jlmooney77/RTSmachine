# Engine architecture baseline

[Phase 9](Phase9.md) · [Subsystem dependencies](SubsystemDependencies.md) · [Generalization audit](GeneralizationAudit.md) · [Simulation details](Architecture.md)

## Ownership and lifecycle

1. **Load.** The RTSmachine game module depends on RTSCoreRuntime, which exposes the header-only RTSCoreSimulation library. Unreal loads RTSCoreEditor only in editor targets. The [plugin descriptor](../Plugins/RTSCore/RTSCore.uplugin) defines both module roles.
2. **Resolve.** [Game definitions](GameDefinitions.md) translate an entry into launch options. The [match authority](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMatch.cpp) resolves rules, configures the model and admits players. A lobby or mission can wait for seats. A client cannot choose another player's authority key.
3. **Advance.** The portable [model](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSModel.h) handles ordered commands, movement and gameplay at fixed ticks. `BeforeHistoryTick` and `FinishSimulationTick` bracket the step. Mission state advances before history records the resulting state. Keep presentation work outside the portable simulation.
4. **Publish.** The server drains events, publishes snapshots and builds permitted owner views. Local presentation resolves assets and renders HUDs from permitted data. Game selection travels via GameState. Cosmetic differences must not alter authority hashes.
5. **Persist and recover.** Capture at a tick boundary. Validate a detached candidate before installing it. Rebuild derived state and publish fresh views. Campaign checkpoints and battle saves use distinct formats. History verification replays commands against the initial state.
6. **Leave.** Distinguish disconnect from match shutdown. Session reservations support reconnect. World-scoped caches and presentation belong to the outgoing world. Do not pass live UObject pointers through travel, save files or replay state. The [module lifecycle checks](Modules.md) exercise repeated start and teardown.

## Contracts frozen for 9.0

| Surface | Current baseline | Verification |
| --- | --- | --- |
| [Runtime](Runtime.md) | Simulation 1, protocol 5, content 1, wire 327937 | Source declaration checks and existing runtime tests |
| [Battle archives](Serialization.md) | Flat schema 1, terrain schema 2, archive framing independent of the active network protocol | Source checks, save recovery and replay verification |
| [Campaign checkpoints](CampaignPersistence.md) | Reader recognizes versions 1, 2 and 3 | Existing campaign fixtures, separate from match save verification |
| [Visibility](Visibility.md) | Server filters client views by recipient | SplitOrders host, remote player and late observer |
| [Ridge](ReferenceContent.md) | Tick 22 `2431A0AFA0405475` and tick 23 `E19DF80A7AAB1FAE` | Compare both games in editor and package with `v0.8.15` |

Changing a declared version requires reviewing the corresponding readers, writers, migration path, peer checks and fixtures. Static checks cannot detect every unversioned layout change. Run behavioral tests as well.

## Mission notices

A trigger can update a marker variable and send a notice in one simulation tick. The old owner view could remain stale for the 250 ms periodic refresh interval. For schema 2, [mission dispatch](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMissionState.cpp) now refreshes filtered views once before delivering a batch with text. A balance-only batch uses the normal schedule. The existing view comparison avoids republishing identical rows.

The local probe observes active markers inside the notice callback. This establishes local ordering. Remote property replication and client RPC delivery are separate mechanisms. The multiplayer check verifies filtering, without asserting atomic remote delivery.
