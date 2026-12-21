# Development roadmap

[Project home](../README.md) · [Change history](../CHANGELOG.md) · [Test checklist](Testing.md)

**Current milestone — 2.4.1, command scripts.** Standalone players and listen-server hosts can [issue movement orders](Movement.md). Phase 2.5 will give remote clients a synchronized view.

The numbered milestones below divide the Phase 2 multiplayer prototype into smaller increments. Tags identify releases. An implemented milestone can be tested before it is tagged. The proposed checks for future work describe how to recognize completion.

## Foundation and playable multiplayer

| Phase | Status | Dependency | Deliverable and observable result |
| --- | --- | --- | --- |
| 1.0 Foundation | Implemented | UE C++ project | The server creates a starter, checks ownership and processes removal on a fixed tick. |
| 1.5 Diagnostics | Tagged `v0.1.5` | Lifecycle events | Pause, enqueue a spawn and step once. The HUD reports the new entity and an empty queue. |
| 2.0 Spatial model | Tagged `v0.2.0` | Stable IDs and commands | [3D and horizontal queries](Spatial.md) return different hits for vertically separated entities. |
| 2.1 Camera | Implemented | Spatial bounds | [Pan, zoom and orbit](Camera.md) work while the simulation is paused. |
| 2.2 Presentation | Implemented | Transforms and camera | [Instanced meshes](Entities.md) follow committed transforms and disappear on expiry. |
| 2.3 Selection | Tagged `v0.2.3` | Local view and mesh bounds | [Click, drag and recall groups](Selection.md). Removed IDs disappear from every group. |
| 2.4 Movement and navigation | Implemented, acceptance pending | Owned selection and spatial limits | A right-click order moves eligible entities over time. Test destinations, queue order, blocked routes and denied commands. |
| 2.4.1 Command scripts | Implemented | Fixed clock and host diagnostics | [Run repeatable commands](Scripts.md) with tick waits and bounded loops. |
| 2.5 State synchronization | Next | Authoritative movement and stable IDs | A remote player sees creation, movement and removal. Both players can select from their own views. |
| 2.6 Multiplayer integration | Planned | Movement and synchronized views | Two players independently command their own units on the same map. Verify ownership and state convergence under latency. |

### Decisions before synchronization

- Define snapshots and updates keyed by stable entity ID, including late joins and removals.
- Decide which routes each player can see and how to reconcile selection with updates.
- Define command IDs, ownership checks and rejection feedback for remote orders.

## Longer-term plan

| Phase | Builds on | Intended outcome |
| --- | --- | --- |
| 3 Core RTS gameplay | Multiplayer orders, entity capabilities | A playable loop from resource gathering through construction, production, combat and defeat. |
| 4 Mission framework | Gameplay events and objectives | Designers use variables, regions, triggers and a basic mission editor to create distinct missions without C++ changes. |
| 5 Cinematics and campaigns | Missions, camera ownership and progression | Linked missions support briefings, dialogue, branching, Sequencer and coordinated skipping. |
| 6 Advanced strategy | Gameplay rules and visibility | Different configurations exercise technology, abilities, status effects, diplomacy, fog of war, territory, AI and formations. |
| 7 Production readiness | All prior systems | Validate persistence, replay, dedicated deployment, reconnection, late join, scale, editor tooling and content checks. |

Persistence, replay and performance affect earlier choices. Record decisions about command order, identity and snapshot formats as they arise. See [design decisions](DesignDecisions.md) for the current trade-offs.

When a milestone changes status, update the [README summary](../README.md), this table and the [changelog](../CHANGELOG.md) together. Keep acceptance results separate from planned checks.
