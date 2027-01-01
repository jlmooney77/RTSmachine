# Phase 7.1 — Simulation state serialization

[Runtime](Runtime.md) · [Acceptance checklist](Testing.md#phase-71-simulation-state-serialization) · [Phase 7](Phase7.md)

[Compiled conversions](Extensions.md) add 32 to the schema and store the sorted rates after the base state. Provider revision and values participate in the content check. Pending trades use the same order records as purchases.

A snapshot holds the authority's simulation at a stable boundary between ticks. The host can restore it into a detached state and continue stepping. [Phase 7.2](SaveLoad.md) stores the archive in a match slot and binds restored state to a compatible standalone world. Existing campaign checkpoint slots keep their format.

## Check a running game

Start a standalone Development sandbox. Open the console with **~** and enter one command at a time.

```text
RTSPause
RTSStateHash
RTSSnapshotCheck
RTSStateHash
RTSStep
RTSSnapshotCheck
RTSResume
```

With all systems enabled expect `RTS snapshot verified schema=1 tick=… bytes=…` twice on a map without terrain. A terrain map reports schema 2. The two hashes around the first check agree if no orders arrived. The second check reports the next tick. Byte counts vary with state. On failure the host reports `RTS snapshot failed` and keeps playing. The command runs synchronously, copies the match, compares the restored hash and checks for identical bytes after re-encoding. Use it on demand. No file is written or client state replaced.

## Capture and restore

[SimulationState and SimulationArchive](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSSimulationArchive.h) are portable C++17 types. [The Unreal adapter](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSSimulationArchive.cpp) collects authority data on the game thread. Complete all simulation and mission callbacks for the tick before copying state. Do not mutate the model concurrently. A detached copy may be running, paused, waiting for players or completed. Uninitialized, shutdown and transient Saving states are rejected.

```cpp
// prepared contains matching definitions and seat bindings from trusted setup.
const auto expected = rts::SimulationArchive::content(prepared);
rts::SimulationArchive::Bytes bytes;
rts::SimulationState restored;
if (rts::SimulationArchive::capture(source, bytes) &&
    rts::SimulationArchive::restore(bytes, expected, restored)) {
    // Continue with restored.model and its corresponding mission and campaign.
}
```

The caller supplies the expected content fingerprint independently. It covers world rules, terrain, definitions, economy configuration, faction access and research trees, ability books, AI profile, territory specifications, mission and campaign definitions and related strategy settings. It depends on initialized faction keys. Prepare the corresponding scenario and seat assignments first. It does not hash Unreal asset files.

| Area | Preserved state |
| --- | --- |
| Identity and timing | Match ID, allocated seats, next owner and entity IDs, tick, fractional time debt, pause preference and roster progress |
| Orders and units | Sequence counters, pending command variants, trade queue, transforms, health, construction, production, gathering, combat, active effects and cooldowns |
| Strategy | Wallets, job holds, upgrades, diplomacy, visibility and contacts, territory, scores, AI counters, patrol cursors, routes and congestion |
| Mission and campaign | Named bindings, variables, clocks, objective dependencies, regions, delayed triggers, notices, outcome, campaign history, decisions, carryover and pending travel |
| Shared playback | Token, ordered viewer keys, readiness, votes, deadlines and the sampled world clock |

Navigation graphs are rebuilt from recorded barriers and clearance without replanning saved routes. Historical event IDs, fog contacts and pending targets may refer to removed entities. Active work indexes must refer to live entities. Shared deadlines use the captured world's clock. Match saves exclude shared playback. A future network adapter must account for a new clock origin and rebind viewers.

The archive excludes Unreal objects, connections, replication caches, HUD, local camera, input, audio and Sequencer instances. It contains private intelligence for every seat. Keep it on the authority. Continue using [filtered replication](Snapshots.md) for clients.

[Catalog AI](GeneralizedAI.md) adds 16 to the applicable schema. PlannerKit uses 17 and the portable fixture with catalog rules uses 25. The schema distinguishes planner behavior. The content signature includes the profile and sight settings. The archive preserves the assigned owner, decision counters, pending orders, sight frames and patrol cursor.

## Schemas 1 and 2

With all systems enabled, maps without a terrain profile retain the schema 1 encoding. [Terrain maps](Terrain.md) use schema 2. The archive appends grid dimensions, cell size, walk and build grades, sight range, origin and corner heights after the common state and before the checksum. These values participate in the content fingerprint. The same rule applies to save slots and recordings. Older readers cannot open schema 2.

[Restricted system configurations](Systems.md) use schema 3 without terrain or 4 with terrain. The combat, abilities and AI flags follow the common state, before any terrain data. Restore rejects inconsistent flags, incompatible content signatures and active work belonging to disabled systems.

Campaigns with [additional resources](Economy.md#campaign-resources) add 4 to the base schema (5–8). Definitions include the keyed resource rows and each result includes its extra grants. The normal catalog ledger already serializes arbitrary keys, prices and holds and keeps its base schema.

[Catalog rules](Rules.md) add 8 to the otherwise applicable schema (9–16). Rule definitions, studies and bindings follow the common state before optional system and terrain fields. Restore validates the rule book against the saved types and economy and checks the expected content fingerprint. Without catalog rules, schemas 1–8 are unchanged.

The header contains four ASCII bytes `RTSS`, a 32-bit archive schema, the 32-bit [runtime version](Runtime.md#version-contract) and a 64-bit content fingerprint. The payload follows the explicit field order in the archive. The last eight bytes hold FNV-1a over the header and payload. This detects accidental corruption. Only decode trusted authority data. The checksum provides no authentication.

- Integers are little-endian. IDs and indexes use 64 bits on supported targets. Enums and variant selectors use 32 bits. Booleans use a single zero or one byte. Floating-point values use finite IEEE binary64.
- Strings and variable collections have 32-bit lengths. The limits are 65,535 bytes per string, one million aggregate collection entries and 32 MiB per archive. Ordered keys preserve deterministic iteration, including equal-time trigger ordering.
- Restore checks checksum, schema, runtime tuple, expected content, exact consumption and state invariants. It rebuilds navigation in a temporary candidate before replacing the destination. Capture and restore leave their outputs unchanged on failure.
- Bump the archive schema when field order, enum values, variant order or field semantics change. No older archive migration is provided. The archive compatibility tuple stays at 1/1/1.

## Automated evidence

Run `bash check.sh` for portable checks. The schema 1 fixture locks the 1,351-byte encoding and checksum verified with GCC and MSVC. Review compatibility before updating this expectation. The strategy fixtures restore at tick 250 and compare every subsequent tick through SummitRush at 341 and SummitSiege at 704. Final bytes must match. Additional fixtures cover pending damage and trades, fractional time, partial rosters, shared voting, research and effects, delayed mission outcomes, campaign carryover and failed restores with repaired checksums.

The Unreal test `RTS.Foundation.Serialization` restores a queued spawn and rejects truncation. [Quick runtime](../Tests/Regression/quick/runtime.sh) checks ticks zero and one in two fresh processes. The [packaged runtime check](../Tests/Regression/packaged.py) runs the diagnostic in SummitRush practice. See [regression instructions](Regression.md) for prerequisites.
