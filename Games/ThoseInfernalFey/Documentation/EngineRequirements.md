# Engine capability audit

[Game design](GameDesign.md) · [Phase 10 roadmap](../../../docs/Phase10.md)

Track A provides shared systems. Track B selects rules and authors the faction content. This is a documentation and design audit against the [Phase 9 baseline](../../../docs/Phase9Integration.md). A reference example demonstrates a starting point. Every new combination still needs a runtime test.

| Existing engine evidence | Gap or integration task | First verification |
|---|---|---|
| [Manifests](../../../docs/GameManifests.md), [registries](../../../docs/Registries.md) and [independent packages](../../../docs/IndependentPackages.md) | Map design IDs to native assets and numeric catalog keys. Keep the design JSON outside the runtime loader. | [10.1 project](Project.md) maps Trustee to key 1001 and checks profile isolation with Courier. |
| [Faction seats](../../../docs/Factions.md) and [entity composition](../../../docs/EntityComposition.md) | Verify one worker combines harvesting, construction and repair. Check multi-product sites against the documented single Product reference. | 10.3 reject foreign catalogs. At 10.8 train both opening combat types from a shared site. |
| [Harvesting](../../../docs/Harvesting.md), [delivery](../../../docs/Delivery.md) and [economy](../../../docs/Economy.md) | Configure finite Gems, delivery and ledger limits. Verify construction and trade reservations cannot spend the same balance. | 10.4 interrupt hauling and cancel an order. |
| [Territory](../../../docs/Territory.md), [construction](../../../docs/Construction.md) and [conversion](../../../docs/Extensions.md) | A territory claim or manual conversion alone cannot demonstrate renewable at-source refinement. Add or verify one neutral socket, exclusive installation rights, per-site investment, automatic ticks and suppression. | 10.5 race two builders, buy at the cap, suppress, recover and transfer an Oak. |
| [Research](../../../docs/Research.md), [rules](../../../docs/Rules.md) and [orders](../../../docs/Orders.md) | Resolve build menus, costs, technology predicates and AI-visible requirements. | 10.8 reject premature recruitment on the authority and in the UI. |
| [Abilities](../../../docs/Abilities.md) and [status effects](../../../docs/StatusEffects.md) | Distinguish repair from healing. Verify hostile suppression, passenger capacity and interruption handling. | 10.12 cancel a cast and verify no duplicate or lost units. |
| [Generalized AI](../../../docs/GeneralizedAI.md) | Expose valid investment actions and output levels without targeting visual effects. | 10.10 play both basic openings. At 10.19 test recovery after losing an Oak. |
| [Serialization](../../../docs/Serialization.md) and [history](../../../docs/CommandHistory.md) | Persist Oak rights, investment count and production progress. Replicate authoritative state and reconstruct effects locally. Review versioning before changing archives. | 10.5 compare uninterrupted output with a reload. At 10.20 reconnect under suppression. |

## Authority boundary

For a future purchase, validate owner, site type, completion, requested positive integer, remaining capacity and available funds together on the server. Debit once and publish the resulting count. Two requests for the last slot must produce one charge. Reject duplicates, stale references and invalid destinations. A visual effect must never schedule production or spend currency.

Keep proper names and faction-specific policies in game data. A reusable installation capability may expose an integer investment level, an output curve and an operational state. It must also support automatic production without investment. Verify with a neutral example before adding game assets.

## Evidence limits

The 10.0 suite tests design dependencies and existing architecture boundaries. The Phase 9 baseline records host-specific Courier and Harvest hashes and Win64-only scoped cooking. Do not infer Mac scoped packages, cross-platform replay portability, Linux support, physical controller acceptance or clean-machine deployment from these checks.
