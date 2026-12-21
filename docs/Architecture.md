# Simulation architecture

[Project home](../README.md) · [Console reference](Diagnostics.md)

## Ownership and control flow

The RTSmachine game module loads the RTSCore plugin. Its RTSCoreRuntime module contains a portable C++ model and Unreal adapters. One model belongs to each authoritative match on the game thread.

```text
Login / host spatial commands / player removal RPC
                |
                v
    ARTSMatch resolves PlayerState
                |
                v
    rts::Model queues commands
                |
        fixed tick or step
                |
                v
    state + events -> ARTSMatch -> LogRTS and host HUD
```

| Source | Responsibility |
| --- | --- |
| [RTSPresentation.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSPresentation.h) | Event filtering and final-state lookup |
| [RTSVisuals.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSVisuals.cpp) | Mesh batches, transforms and visual automation test |
| [RTSCameraRig.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSCameraRig.h) | Portable camera math and input integration |
| [RTSCamera.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSCamera.cpp) | Local input, view manager, development grid and camera tests |
| [RTSSpatial.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSSpatial.h) | Portable vectors, quaternions, transforms, bounds and type constraints |
| [RTSModel.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSModel.h) | Pure C++ catalog, IDs, clock, state, command validation and events |
| [RTSMatch.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSMatch.h) | Data Assets, controller commands, HUD and game mode declarations |
| [RTSMatch.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSMatch.cpp) | Match startup, RPC handling, event publication, HUD drawing and Unreal tests |
| [model.cpp](../Tests/model.cpp) | Standalone model regression tests |

## Tick contract

1. Accumulate frame time in tick units. Process at most eight due ticks per frame and carry the remainder forward. A pause preserves the existing fraction and ignores new elapsed time. A manual step runs one tick independently of that fraction.
2. Increment the tick number. Age existing entities in ID order. Expire those reaching a positive lifetime.
3. Apply pending commands in arrival order. New entities start at age zero. A full queue rejects further submissions at 1,024 pending commands.
4. After a frame or manual step, the match drains events. Add future listeners at publication time because draining consumes the batch.

IDs are unsigned 64-bit values starting at 1 per match and never reused within it. The removal console and RPC accept positive signed 32-bit IDs. Player IDs come from server-side PlayerState. Only removal uses a client-to-server RPC. The server checks ownership at execution. The host's diagnostics expose the full match locally.

## Configure a match

Without a Rules asset, the native game mode uses 20 Hz and keys 1 and 2. To test a custom catalog on a project-owned level, use the following steps.

1. Create a Data Asset of class `RTSEntityDefinition`. Set Key to 7 and LifetimeTicks to 40.
2. Create an `RTSmachineDefinition` Data Asset. Set Hertz to 20 and add the entity asset first in Types. The first entry determines the login starter.
3. Create a Blueprint subclass of `RTSMatch`. Assign the game definition to Rules in Class Defaults. Set the level's GameMode Override to that Blueprint.
4. Restart PIE. Check for Created at tick T and Expired at T+40. Restore the native mode for default-rule tests.

The model takes a snapshot at initialization. Hertz must be 1–120. Types must be nonempty, contain no nulls and use unique positive keys. Lifetimes must be nonnegative. Zero means persistent.

## Spatial state

Each entity owns a transform. The model validates default spawns when loading the catalog, then checks ownership and constraints on queued changes. The controller converts Unreal vectors and degree angles at the adapter boundary. Queries read committed transforms without consuming events. See the [3D guide](Spatial.md) for the full execution contract.

## Entity presentation

ARTSMatch drains events once. The presenter receives each affected ID once per batch and looks up its final committed entity. A missing record removes its instances. A denied operation produces no visual change. A spawn and expiry within one catch-up frame cannot leave a phantom entity.

One transient, non-ticking actor per authoritative game world owns instanced static mesh components grouped by mesh and palette. Each entity holds stable instance handles and local part transforms in the presentation layer. Transform updates compose those parts with the entity quaternion, position and visual scale. Collision, overlap, shadows and navigation are disabled. The portable model has no rendering dependency.

Dedicated servers skip rendering. Host visibility currently includes the whole authoritative state. The eventual remote renderer will need filtered snapshots. See [visible entities](Entities.md).

## Local camera

PostLogin sends the world box and starter spawn point to the owning controller through ClientCameraSetup. This one-time reliable client RPC carries configuration only. ARTSCommander polls keys in PostProcessInput, separate from the fixed-step simulation. ARTSCameraManager builds the perspective view from the local rig without a replicated camera pawn. ARTSDebugHUD projects world-aligned grid lines onto the screen at the current focus elevation.

RTSPause leaves local camera input active. Dedicated servers require no viewport. The local view can inspect the map independently of ownership. Future entity rendering must enforce visibility separately. See [camera controls](Camera.md) for limits and conventions.

## Decisions to revisit

Keep a single runtime module until editor tooling or reusable services require separate dependencies. Before choosing Mass, compare identical traces at 1k, 10k and 50k entities. Record hardware, p95 tick duration, memory and backlog. At 20 Hz each tick has a 50 ms interval. These are proposed benchmarks.

Before public multiplayer, define throttling, command acknowledgements, reconnect identity, disconnect cleanup and visibility-filtered snapshots. Ordered iteration alone gives no replay guarantee.
