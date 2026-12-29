# Phase 2.0 | 3D spatial simulation

[Project home](../README.md) · [Console](Diagnostics.md) · [Regression checklist](Testing.md)

The examples below use free XYZ movement. On [terrain maps](Terrain.md), in-bounds ground orders follow the surface and movement speed is measured horizontally.

## Try a vertical separation test

Start a fresh standalone session with the native RTSMatch rules. Wait for starter #1 at the origin. Open the game console and enter one line at a time. Watch LogRTS in the Output Log. Substitute the actual new ID if the match already contains entities.

```text
RTSPause
RTSSpawnAt 1 3 4 12
RTSStep
RTSPosition 2
RTSNearby 0 0 0 5
RTSNearby2D 0 0 5
```

The new entity is 5 cm away horizontally and 13 cm away in space. The sphere finds only the starter. The XY query finds both entities because the edge counts. To change the transform, continue with these commands.

```text
RTSTeleport 2 1 2 -9
RTSRotate 2 10 90 15
RTSStep
RTSPosition 2
RTSBounds
RTSResume
```

Expect XYZ (1, 2, -9) cm and pitch 10°, yaw 90°, roll 15°. Read absolute transforms in LogRTS. The [world meshes](Entities.md) are much larger than the few centimeters separating these two origins, so they may look like one vehicle. The queries use positions regardless of visual overlap.

To inspect them separately, enter `RTSTeleport 2 500 300 100` after resuming. Wait one tick, then use `RTSFocus 500 300 100` and orbit with Q/E. [Camera focus](Camera.md) changes the view only. The [selection guide](Selection.md) explains how clicks choose among overlapping mesh bounds. Terrain and remote transform replication remain planned.

## Coordinates and orientation

The model uses double-precision centimeters. X points forward, Y right and Z up in Unreal's coordinate convention. Positions are absolute. There is no parent or scale. The simulation stores a normalized quaternion in X, Y, Z, W order with identity (0, 0, 0, 1). The Unreal adapter converts absolute pitch, yaw and roll in degrees using FRotator. Equivalent angles can read back differently, especially at pitch ±90°. A teleport preserves orientation. A rotation preserves position.

## Configure Data Assets

Use the [custom game mode setup](Architecture.md). Existing definitions default to a spawn at the origin, unrestricted within the world. The first type supplies the login starter. Restart the match after editing assets.

| Asset | Field | Meaning |
| --- | --- | --- |
| RTSmachineDefinition | WorldMin, WorldMax | Inclusive box in cm, default -100000 to +100000 per axis. Each minimum must be strictly below its maximum. |
| RTSEntityDefinition | SpawnPosition | Initial XYZ for login and RTSSpawn. RTSSpawnAt supplies an explicit position. |
| RTSEntityDefinition | bStationary | Lock position and orientation after spawn. Removal and lifetime expiry still work. |
| RTSEntityDefinition | bRestrictZ, MinZ, MaxZ | Enable an inclusive altitude band. Equal values define a horizontal plane. |

For a water surface, enable Restrict Z and set both limits and spawn Z to 0. For a submarine, try limits -5000 to -100 and spawn Z -500. For aircraft, try 500 to 3000 and spawn Z 1000. Leave Restrict Z off for free space. A stationary structure can use any valid initial position. These are geometric constraints. [Navigation](Movement.md) respects altitude limits and routes around static exclusion columns. Dynamic terrain, water heights and collisions remain future work.

World and enabled type limits apply together. Every configured spawn must satisfy both at match initialization. Invalid setup fails initialization. Invalid runtime changes leave the previous state intact. No automatic clamping takes place.

## Execution and query contracts

- Host-only development commands obtain the issuer from PlayerState. The [movement RPC](Multiplayer.md) applies server-side ownership and destination checks. The host can inspect every entity. Only owners may change their own entities.
- SpawnAt, Teleport and Rotate use the existing FIFO. Success at submission means queued. Expiration runs first. Commands submitted while paused wait for a step or resume. Reading before a step returns the last committed transform.
- Invalid spawns consume no ID. The model rejects nonfinite positions, near-zero or nonfinite quaternion norms and out-of-bounds positions. Stationary entities reject both transform changes.
- Queries read committed state in ascending ID order, with a linear scan and storage proportional to matches. The center may lie outside the world. Radius must be finite and nonnegative. Zero selects exact matches. XY ignores elevation. The console logs one line per hit, so prefer small radii in large matches.
- Model IDs are 64-bit. Console target arguments currently address positive signed 32-bit IDs. The current prototype allows multiple entities at one location.
