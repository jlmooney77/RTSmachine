# Phase 4 — Mission framework

[Development roadmap](Roadmap.md) · [Launch a mission](Missions.md) · [Asset fields](MissionDefinitions.md)

The goal is to let a designer author two distinct playable missions on one map without changing C++. Phase 4.0 supplies the definition, loader and runtime. [Phase 4.1](MissionRosters.md) adds full starting rosters. Phase 4.2 adds mission state. [Phase 4.3](MissionObjectives.md) adds objective chains. [Phase 4.4](MissionRegions.md) adds named regions. [Phase 4.5](MissionTriggers.md) adds event-driven rules. [Phase 4.6](MissionActions.md) adds gameplay actions. [Phase 4.7](MissionOutcomes.md) resolves outcomes. [Phase 4.8](MissionView.md) adds the player view. [Phase 4.9](MissionAuthoring.md) adds editor authoring. [Phase 4.10](MissionIntegration.md) integrates three playable missions. [Phase 4.11](CrossPlatform.md) adds shared desktop tooling and a two-machine test.

| Phase | Capability | Acceptance check |
| --- | --- | --- |
| [4.0 Foundation](MissionDefinitions.md) | Versioned mission assets, validation, authoritative startup, named slots and elapsed ticks | Select either example on Entry. Reject an invalid ID before granting any starter. |
| [4.1 Starting conditions](MissionRosters.md) | Full rosters, player modes, cameras, resource balances, named structures and deposits | Reproduce the [Phase 3.9 match](Reference.md) from an asset and verify an asymmetric variant. |
| [4.2 Variables](MissionVariables.md) and [timers](MissionTimers.md) | Typed values with player visibility and scheduled tick events | Pause a countdown, resume and fire once on its configured tick. |
| [4.3 Objectives](MissionObjectives.md) | State transitions, dependencies, progress, failure and optional objectives | Progress from delivery to construction and production. Reject dependency cycles. |
| [4.4 Regions](MissionRegions.md) | Named 3D regions with occupancy and crossing events | Verify entry, exit, altitude limits, teleport and removal. |
| [4.5 Triggers](MissionTriggers.md) | Ordered event, condition and action evaluation | Reproduce delayed and one-shot behavior with bounded processing and traceable errors. |
| [4.6 Actions](MissionActions.md) | Spawn groups, scripted orders, resource changes and notifications | Dispatch one reinforcement wave on a qualified crossing. Handle blocked spawns. |
| [4.7 Outcomes](MissionOutcomes.md) | Lifecycle, priorities and terminal decisions | Resolve simultaneous conditions into a single frozen result using the existing outcome model. |
| [4.8 UI and networking](MissionView.md) | Objective panel, markers and filtered mission snapshots | Check client-specific visibility and late joins without repeating prior rewards. |
| [4.9 Authoring](MissionAuthoring.md) | Editor-only asset tools, objective and trigger forms, map placement, validation and test launch | Build a scenario entirely through the editor. |
| [4.10 Integration](MissionIntegration.md) | Industrial Expansion, Hold the Line and Operation Northern Pass | Package and play the economic, timed defense and region scenarios. Verify dedicated play and compatibility. |
| [4.11 Cross-platform compatibility](CrossPlatform.md) | Windows and macOS native builds and packaging | Verified regression suites, packaged launches and multiplayer with each platform hosting. |
| [4.11.1 Native Linux verification](Testing.md#phase-4111-native-linux-verification) | Deferred until a suitable Linux machine is available | Build and package on Linux x86-64, verify Vulkan rendering and run the native regression suites. |
| [4.12 Gamepad Support](Gamepad.md) | Analog camera, targeting, selection, contextual orders, radial menus and accessible controller prompts | Launch, complete all three integrated missions and exit with a controller. Verify remote orders and keyboard and mouse compatibility. |

## Design constraints

[Phase 4.12](Gamepad.md) adds local controller input while native platform checks remain open. Keep device handling local and use the existing server checks for gamepad orders.

- Keep definition data independent of mutable match state. Use stable names for author references and numerical entity IDs within the running simulation.
- Process mission logic on the authority. Derive time from committed simulation ticks, including manual steps. Keep presentation local.
- Add portable invariants, Unreal adapter tests and scenario checks as each milestone becomes playable. Keep the existing sandbox and reference games covered.
- Reserve campaign transitions and cinematics for Phase 5. Strategic AI and diplomacy remain Phase 6 topics. Keep versioning and deterministic ordering suitable for future persistence and replay work.
