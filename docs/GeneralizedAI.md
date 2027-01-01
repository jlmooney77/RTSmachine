# Phase 9.10 — Generalized AI

[Phase 9](Phase9.md) · [Scenarios](Scenarios.md) · [Catalogs](EntityCatalogs.md) · [Acceptance](Testing.md#phase-910-generalized-ai)

## Play against a catalog opponent

Launch a fresh match from the project root. Both examples use [PlannerKit](../Content/Manifests/PlannerKit.uasset), [PlannerLab](../Content/Games/PlannerLab.uasset), TwinBases on LongDeck and the [CrystalFleet catalog](../Content/EntityCatalogs/CrystalFleet.uasset). You control the South start. The computer controls North.

```bash
bash play.sh manifest PlannerKit
bash play.sh manifest PlannerKit PlannerLab Patrol
```

| Entry | Profile | What to watch |
| --- | --- | --- |
| Harvest (default) | [Prospector](../Content/AI/Prospector.uasset) | Collects Crystal, pays for new FieldRigs and assembles four available fighters before advancing. |
| Patrol | [DeckPatrol](../Content/AI/DeckPatrol.uasset) | Moves existing FieldRigs between two posts and engages visible enemies without managing the economy. |

Open the development console with **~**. Enter `RTSAIStatus` to see the decision count and accepted and rejected orders. For a repeatable demonstration, enter `RTSRun PlannerTrial` in a fresh match. The [script](../Scripts/PlannerTrial.rts) pauses play and advances 160 ticks, logging the opening and final counters. Enter `RTSResume` to continue.

A RelayForge (301) trains a FieldRig (407) for 30 Crystal. Each account starts with zero Crystal. The rig can harvest from a [CrystalSeam](../Content/Entities/CrystalSeam.uasset) (713), deliver to FieldDock (612), build and fight. The [CrystalPocket](../Content/Capabilities/CrystalPocket.uasset) capability supplies resource 37. The planner reads the price and deposit key from the catalog. Changing the resource label has no effect on the decision.

## Author a matchup

1. Create a [scenario entry](Scenarios.md) with a schema 2 headquarters mission. Use exactly two slots in mission order, a human first and a passive second. **Scenario AI** gives the second slot to the computer. Leave it empty for ordinary passive behavior. This option controls one opponent. Other mission types and multiple bots are outside this milestone.
2. Set **Scenario AI** to a unique profile ID under `/Game/AI`. Enable AI and combat in the manifest. Set **Vision Cm** for both sides. A terrain profile supplies its own sight radius. Use a compatible mobile attacker and check the starting roster. A strategic profile can also start with a producer of mobile attackers.
3. Choose **Decision Ticks** (1–1200), **Orders Per Decision** (1–16) and **Engagement Cm**. Set **Attack Wave Size** to zero for patrol with 1–16 posts, or 1–16 for strategic play with one attack post, an assembly point and at least two orders per decision. Choose walkable points clear of starting buildings.
4. For strategic play, set **Factory Site** for construction when a producer is absent. The shared profile schema requires a distinct **Outpost Site**, which only the reference planner uses. **Research Order** names optional catalog studies. Use study IDs available in the selected catalog and order prerequisites first.
5. Run [content validation](ContentValidation.md), then test the opening and at least one save and restore. Check for reachable deposits, a depot, enough funds or gathering capacity, and a product that can fight. Validation checks the initial combination. It cannot guarantee a winnable economy.

## How decisions work

The authority waits for a completed sight frame. Only live hostile contacts qualify as attack targets. Remembered positions and foreign balances do not supply targets or spending decisions. Patrol posts and building sites are authored map positions. Visibility is separate from engagement range.

The strategic planner checks research, production and building in that order. It attempts at most one purchase per decision and reserves one order for combat or movement. It checks the account, study requirements, product rules, placement and available capabilities. Idle harvesters prefer missing inputs, then nearby uncovered resources. Each resource key gets at most one newly assigned miner per decision. A worker assigned an economic order is excluded from tactical orders that same decision. Orders enter the normal queue and undergo authority checks on the next tick. Changes between decision and execution can still cause rejection.

The existing [strategy AI](StrategicAI.md) retains its reference loadout and opening. Catalog AI is opt-in through scenario entries. No new faction, campaign or theme content is required.

## Automated evidence

`bash check.sh` exercises remapped types, resource shortages, research and production gates, disabled AI, fog and 160 ticks of deterministic continuation. `RTS.Foundation.CatalogAI` checks example assets, invalid profile and seat bindings, vision and distinct registry input. The [architecture suite](Regression.md#architecture) launches both entries on the editor and Development package, checks the script counters and compares saved and restored state in `planner_hashes`.
