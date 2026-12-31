# Phase 7.0 — Runtime architecture hardening

[Architecture](Architecture.md) · [Console](Diagnostics.md) · [Testing](Testing.md#phase-70-runtime-architecture-hardening) · [Phase 7](Phase7.md)

## Inspect a match

Start a fresh standalone Development sandbox. Open the console with **~**. Run one command per line.

```text
RTSVersion
RTSCompatibility 1 5 1
RTSCompatibility 1 1 1
RTSMatchInfo
RTSPause
RTSSimulationInfo
RTSStateHash
RTSStateHash
RTSStep
RTSSimulationInfo
RTSStateHash
RTSResume
```

The first compatibility check succeeds. The second reports a protocol mismatch without modifying the game. The two paused hashes agree while no orders arrive. One step advances the tick even when all units are idle. The hash changes because it includes the tick. Run `RTSStats` to inspect owners and entity IDs.

## Identity and lifetime

| Identity | Allocation | Scope |
| --- | --- | --- |
| Match | Authority creates a fresh GUID in InitGame and replicates it on GameState. | One world, including late arrivals. A new campaign mission creates a new match. |
| Player | The server allocates increasing positive keys from 1 and publishes them through PlayerState. | One match. Observers receive an identity without a seat. Upper values are reserved for passive and AI seats. |
| Seat | West or East in reference play, authored slot ID in missions, Sandbox followed by owner number in the sandbox. | The seat stays assigned through elimination. Campaign travel uses the existing seat reservation. |
| Entity | The portable model allocates increasing unsigned 64-bit IDs from 1. | Combine with the match GUID for external references. Removing a unit never releases its ID. Zero is reserved. |
| Command | Server admission assigns a 64-bit sequence beginning at 1. | Local to one model. Client request numbers remain separate. |

The connection supplies no owner key. The match allocates it and uses PlayerState as transport for existing gameplay checks. The local authority can see its seat with RTSMatchInfo. Remote callers receive their own owner key and the public GUID. A key is neither an account nor proof of identity. In [reserved sessions](PlayerSessions.md) roster position determines the key. The server retains disconnected bindings. On [reconnection](Reconnection.md) a fresh session resumes the owner’s previous request numbers. Some command adapters still restrict input IDs to the positive signed 32-bit range.

## Version contract

[RTSRuntime.h](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSRuntime.h) defines the simulation schema, network protocol and content contract. Simulation 1, protocol 5 and content 1 produce 0x050101 (327937). The console takes simulation, protocol, content in that order. Each must match. The packed Unreal custom network version uses protocol in the high byte, simulation in the middle and content in the low byte. Startup registers the same current and compatible version alongside Unreal's own versions. Use matching server and client builds. Protocols 1 through 4 cannot join protocol 5 hosts. Protocol 5 adds a game ID to the replicated match state for local presentation. Archive and history headers retain 0x010101 because cosmetic settings do not change serialized simulation data. Upgrade both sides together.

Increment simulation for incompatible state schema changes, protocol for incompatible wire changes and content for incompatible catalog interpretation. Content version describes the shared contract. Individual assets retain their schema validators. A matching version alone cannot verify identical asset files. Save migration and content manifests are future work.

## Lifecycle and order

Unreal logs Initializing before loading the match. Gameplay stays blocked when setup fails. A portable model begins Uninitialized. Successful configuration permits Running or Paused. A mission waiting for its human roster reports WaitingForPlayers and cannot advance. The pause preference survives deployment. The model reports Completed on a terminal outcome. EndPlay shuts down its simulation.

From Running or Paused, `beginCapture()` enters Saving. Time, step and command admission are blocked until `endCapture()` restores the previous mode. Callers must use the model on its owning thread and avoid direct setup or ledger mutations during capture. For [Phase 7.1](Serialization.md), copy stable state synchronously on the owning thread. The archive rejects a transient Saving phase. No save file is written here. Shutdown is terminal. Invalid requests return false.

Every admitted model order has a sequence, admission tick and next execution tick. A formation consumes capacity per member with a single stamp. AI orders admitted after a tick execute on the next one. Rejected admissions consume no sequence. An admitted command can still fail at execution after a target disappears. Economy trades submitted through the model use the same sequence counter and their existing separate queue. Trades settle first, followed by expiry, queued orders in admission order and simulation systems. The processed counter includes failed executions. The queued count covers gameplay slots and excludes the independent trade queue. Setup, immediate mission effects and pause controls are outside this queue.

## History boundaries

The [command history verifier](CommandHistory.md) compares the model before simulation and after mission updates, then checks the mission and AI planner independently. It tracks the sequence after each completed tick to distinguish newly admitted external orders from regenerated AI decisions. A verification leaves the live match untouched.

## Interpreting a state hash

The host computes a 64-bit diagnostic fingerprint on demand. [RTSModelDigest.inl](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSModelDigest.inl) visits ordered keys and logical values, encodes numbers in little-endian order and normalizes signed zero. It covers the tick, phase, ID counters, queued payloads, entities, routes, balances, research, effects, territory, visibility, AI counters and outcome. Compare the same build, content, input sequence, tick and pause state. A mismatch is a reason to investigate.

The hash uses the archive version so that a change to the network protocol alone preserves recorded tick fingerprints. Profile keys, challenges, session IDs, match GUIDs, frame-time debt, emitted notices, presentation, external mission and campaign runtimes, some static configuration and internal planner caches are outside this diagnostic. Equal hashes do not prove replay determinism or complete serialized equality. No full model hash is sent to remote clients. Use [RTSNetCompare](Snapshots.md) for a client's permitted snapshot.
