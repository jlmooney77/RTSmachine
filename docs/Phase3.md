# Phase 3 — Core RTS gameplay

[Roadmap](Roadmap.md) · [Architecture](Architecture.md) · [Regression guide](Regression.md)

**Goal:** Two players can play a match from gathering the first resources to a server-declared outcome. [Phase 3.0](Capabilities.md) implements the capability catalog. [Phase 3.1](Economy.md) adds resource balances and reservations. [Phase 3.2](Harvesting.md) adds finite deposits and worker cargo. [Phase 3.3](Delivery.md) adds owned depots and return trips. [Phase 3.4](Construction.md) adds construction and route replanning. [Phase 3.5](Production.md) adds unit training and deployment. [Phase 3.6](Health.md) adds health, healing and lethal damage. [Phase 3.7](Combat.md) adds pursuit and weapon fire. [Phase 3.8](Outcome.md) adds defeat rules and final results. [Phase 3.9](Reference.md) connects the systems in a playable practice or two-player match.

## Implementation sequence

| Increment | Depends on | First playable result and test |
| --- | --- | --- |
| [3.0 Capabilities and attributes](Capabilities.md) | Phase 2 entities and definitions | Configure worker, factory and soldier roles from shared capabilities. Reject incompatible definitions at match initialization. |
| [3.1 Resources and economy](Economy.md) | Stable player identity and definitions | Define resources, starting balances, costs and limits. Two concurrent purchases cannot spend the same funds. |
| [3.2 Resource harvesting](Harvesting.md) | Movement and resource definitions | Issue a gather order. A worker travels, extracts up to its carry limit and stops when a deposit is empty. |
| [3.3 Storage and delivery](Delivery.md) | Gathering and inventories | Deliver cargo and repeat. A full or destroyed destination cannot duplicate or silently discard cargo. |
| [3.4 Construction](Construction.md) | Validated orders, balances and navigation | Preview placement, reserve cost and build. Reject overlaps, test cancellation refunds and replan routes affected by completed buildings. |
| [3.5 Production](Production.md) | Facilities, transactions and spawn validation | Queue units, cancel an order and handle a blocked exit without charging twice. Send completed units to a rally point. |
| [3.6 Health and damage](Health.md) | Attributes and lifecycle cleanup | Apply bounded damage and healing. Destruction clears orders, selection and occupied space exactly once. |
| [3.7 Basic combat](Combat.md) | Movement, targeting and health | Approach an eligible enemy and attack on a tick-based cooldown. Reject invalid targets and end the order when the target dies. |
| [3.8 Defeat and match outcome](Outcome.md) | Ownership and destruction events | Evaluate a configurable defeat rule. Resolve simultaneous eliminations consistently and reject new gameplay orders after the match ends. |
| [3.9 Integration and UI](Reference.md) | All preceding increments | Complete the reference match with two players and the player-facing interface. Verify resources, progress bars and final results on both clients. |

## Implementation boundaries

- **Definitions.** Use Unreal Data Assets for resource types, capability sets, costs and rates. Validate keys and references before starting. Keep current balances, cargo, cooldowns and health in match state.
- **Simulation.** Extend the portable fixed-tick model. Derive the issuer on the server, check ownership and capability, then validate targets and costs. Give reservations a single completion or cancellation path. Reconcile resources after expiry, destruction or interrupted orders.
- **Networking.** Extend [snapshots](Snapshots.md) for public state and explicitly decide who may receive inventories, queues and targets. A late joiner should receive current progress without replaying historical spending or attacks.
- **Presentation.** Keep placement previews and selection local. Show server-confirmed costs, queue progress, health and rejection feedback. Use the [viewport matrix](Display.md) to test the interface.
- **Tests.** Add portable cases for invariants, Unreal tests for adapters and repeatable multiplayer scenarios for authority and convergence. Include a rejection case in each increment.

## Reference match

Follow the [playable walkthrough](Reference.md) or use the [two-player regression](../Tests/Regression/full/reference.sh).

Start each player with a headquarters, three workers, 500 metal and 250 energy. Place resource deposits within reach of both bases. Use one production facility and one combat vehicle type. For this fixture, destruction of the opposing headquarters wins.

1. Gather and deliver enough resources for a factory. Compare balances before and after delivery.
2. Reject an overlapping site, construct at a valid location and route a worker around the completed footprint.
3. Queue two vehicles and cancel one. Verify the full refund and exactly one completed unit.
4. Reject a command issued for the other player's unit. Issue a valid attack and confirm range, cooldown, damage and cleanup.
5. Destroy the headquarters. Both players must see the same winner, final state and simulation tick for the outcome.

## Decisions for later increments

The [simultaneous-defeat policy](DesignDecisions.md) awards a draw when no owner survives the tick. Missions, campaigns, advanced AI, diplomacy and fog of war remain later roadmap topics.
