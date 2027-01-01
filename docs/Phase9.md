# Phase 9 — Engine generalization and extensibility

[Roadmap](Roadmap.md) · [Architecture](EngineArchitecture.md) · [Audit](GeneralizationAudit.md) · [Acceptance](Testing.md#phase-90-architecture-audit-and-generalization-foundation)

Track A starts from `v0.8.15`. The goal is to create and package different games from shared engine capabilities without editing engine code. Use generic fixtures. Production assets, factions, narrative and balancing stay outside this track.

## Sequence

9.0 establishes the baseline and 9.1 extracts the portable simulation. Phase 9.2 adds versioned launch configuration and 9.3 resolves scoped game names and checks peers. Phase 9.4 configures combat, abilities and AI. Phase 9.5 adds catalog pricing and keyed carryover. Phase 9.6 composes entity types from shared capability definitions. Phase 9.7 adds shared order rules and catalog bindings. Phase 9.8 adds shared, bounded conditions. Phase 9.9 binds mission rosters to maps and catalogs. Phase 9.10 adds capability discovery and sight-limited decisions for scenario opponents. Phase 9.11 adds configurable command explanations and resource pages for mouse and controller. Phase 9.12 adds trusted conversion providers. Phase 9.13 cooks scoped Win64 packages with isolated profiles. Phase 9.14 adds three reference games and a fourth package walkthrough. The final milestone is proposed, with the last column describing what would demonstrate completion.

| Milestone | Deliverable | Evidence |
| --- | --- | --- |
| 9.0 Architecture audit and generalization foundation | Dependency checks, compatibility fixtures, timing controls and notice synchronization | Reproduce both Phase 8 games and compare state across targets |
| [9.1 Modular architecture](Modules.md) | Ownership, interfaces and lifecycle | Initialize and stop headless systems without UI dependencies |
| [9.2 Game manifests](GameManifests.md) | Versioned game configuration | Define a game without engine edits and retain legacy launch |
| [9.3 Registries and dependencies](Registries.md) | Scoped IDs and stable resolution | Reorder discovery, detect collisions and reject incompatible peers |
| [9.4 Configurable systems](Systems.md) | Dependency-aware activation | Disable combat and reject combat commands |
| [9.5 Resources and economy](Economy.md#resource-catalogs) | Resource catalogs and transactions | Verify 1, 2, 6 and 15 resources through save and replication |
| [9.6 Entity composition](EntityComposition.md) | Validated capability combinations | Compose new types without native subclasses |
| [9.7 Actions and orders](Orders.md) | Shared command validation | Compare human, AI, scripted and replayed actions |
| [9.8 Rules and conditions](Rules.md) | Typed, bounded predicates | Reuse conditions in production, research and victory checks |
| [9.9 Scenario and world composition](Scenarios.md) | Catalog, world, player and mission bindings | Reuse maps across missions and test alternate maps |
| [9.10 Generalized AI](GeneralizedAI.md) | Capability discovery and legal plans | Use unfamiliar resources and respect fog of war |
| [9.11 Dynamic interfaces](DynamicInterfaces.md) | Definition-driven controls and explanations | Exercise large resource sets and controller navigation |
| [9.12 Extensions](Extensions.md) | Versioned interfaces for trusted plugins | Add and remove an optional converter without engine edits |
| [9.13 Independent packages](IndependentPackages.md) | Dependency-aware cooking and profile isolation | Install two games without unrelated assets or save collisions |
| [9.14 Reference games](ReferenceGames.md) | Minimal, combat and industry examples | Follow the developer guide to create a fourth configuration |
| 9.15 Integration | Compatibility, scale and platform evidence | Test independent builds on each available target |

Retain Polar Field and Cinder Field as presentation controls. They share gameplay and cannot by themselves prove gameplay independence. Introduce the new configurations incrementally as their systems become available. Version intentional contract changes and preserve the old fixtures or document an explicit migration.
