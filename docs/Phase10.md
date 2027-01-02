# Phase 10 — Those Infernal Fey

[Roadmap](Roadmap.md) · [Fey roster and decisions](../Themes/ThoseInfernalFey/Fey_Faction.md) · [Infernal proposals](../Themes/ThoseInfernalFey/Infernal_Faction.md) · [Engine baseline](Phase9Integration.md)

**10.2 complete · v0.10.2.** [Trustee art](../Games/ThoseInfernalFey/Documentation/Art.md) · [Launch guide](../Games/ThoseInfernalFey/Documentation/Project.md) · [Game design](../Games/ThoseInfernalFey/Documentation/GameDesign.md) · [Decisions and assets](../Games/ThoseInfernalFey/Documentation/DesignDecisions.md) · [Capability audit](../Games/ThoseInfernalFey/Documentation/EngineRequirements.md)

The Proving Ground exercises standalone launch and movement. The first playable target is a two-faction skirmish at 10.10. The alpha target at 10.24 adds all three tiers, original presentation, multiplayer and verified packages.

Track B owns the game identifier `ThoseInfernalFey`, occupational titles, faction rules, assets, balance and scenarios. Track A owns reusable engine capabilities. For example, implement transport eligibility in a shared rule and configure Rainbow Transmission in game data. Keep the existing reference games playable.

## Roster commitments

| Recruitment tier | Occupational titles | Design test |
|---|---|---|
| 1 | Trustee, Reaver, Strider | Starting resources lead to a working economy and both opening military options. |
| 2 | Harbinger, Custodian, Stormfury, Ravager, Wishwright | All five unlock through their prerequisites. Tier 1 cannot recruit Wishwright. |
| 3 | Dreadrider, The Collective, Balorite | Cavalry, aerial pressure and ranged siege fill distinct roles. |

The 11 profiles are the starting point for game definitions. Race and mythological inspiration remain separate from the player-facing title. Use stable identifiers for orders, saves and networking. Enhancements and visual variants keep the same unit identity.

**Confirmed opening.** Trustees and Shades mine Gems, construct buildings and perform ordinary repairs. A Trustee assembles the Fairy Ring. The player purchases one to five Pixies at the completed Ring. Each increases ritual efficiency. Pixies appear only as an effect. The Shade can leave the completed Stygian Brazier to refine automatically. Neither faction needs its auxiliary to reach Tier 2.

## Foundation and first match

| Phase | Deliverable | Acceptance check |
|---|---|---|
| 10.0 | Game design and capability audit, complete | `bash regression.sh fey-design` verifies both opening dependency paths, roster consistency and the purchase rules. Costs and ability tuning remain open. |
| 10.1 | Game project and content architecture, complete | `bash regression.sh fey` checks the TIFCore profile, Trustee patrol, asset dependencies and save isolation alongside Courier on Win64. |
| 10.2 | Art direction and import pipeline, complete | Import the faceted Trustee and verify selection, scale, motion, team colors and silhouette in the editor and Win64 package. Exclude retired artwork. |
| 10.3 | Factions and unit catalogs | Resolve 11 unique Fey titles and the approved Infernal roster. Reject cross-faction recruitment. Test title changes without breaking saved identity. |
| 10.4 | Economy | Mine finite Gems and refine renewable Resin into Pixie Dust or Heatless Flame. Test spending, storage, interruption and refunds. |
| 10.5 | Elder Oak installations | Test mutually exclusive claims, a zero-count Ring, five increasing output levels, invalid purchases, automatic Brazier output, suppression and transfer. |
| 10.6 | Labor and ordinary repair | Exercise mining, delivery, construction, repairs and worker loss for both factions. Check that changing Pixie effects leaves simulation and targeting unchanged. |
| 10.7 | Base construction | Test placement, valid footprints, progress, cancellation and restoration of unfinished buildings. |
| 10.8 | Production and research | Validate all three tiers for cycles and unreachable prerequisites. Select Wishwright's production site. Test Tier 2 recruitment and queue refunds. |
| 10.9 | Opening combat | Fight Reaver and Strider against the approved Infernal melee and ranged units. Check targeting, range and losses. |
| 10.10 | First playable skirmish | Choose either faction, build an economy, contest an Oak and finish a match on a two-player map against a basic opponent. Temporary art is acceptable. |

## Faction depth and presentation

| Phase | Deliverable | Acceptance check |
|---|---|---|
| 10.11 | Tier 2 combat and spellcasting | Exercise Harbinger disruption, Custodian support, Stormfury interception and Ravager melee siege. Verify resistance, interruption and counterplay. |
| 10.12 | Tier 2 auxiliaries | Test Wishwright's Rainbow Transmission and Charmed Worker alongside the proposed Stygian Ferry. Cover invalid destinations, capacity, repairs and interrupted channels. |
| 10.13 | Tier 3 warfare | Test Dreadrider charges, The Collective as one selectable host and Balorite as a large magical construct. Evaluate ocular siege, healing and repair eligibility separately. |
| 10.14 | Models and animation | Check research-linked appearances, Reaver transformations, mounted movement, levitation and multi-body presentation. Keep one simulation identity per unit. |
| 10.15 | Buildings and environment | Show construction, damage and restoration on both factions' structures. Show Oak deterioration independently of harvesting rights. |
| 10.16 | Battlefield design | Check resource access, expansion routes, terrain, choke points, transport destinations and spawn fairness on 1v1 and team layouts. |
| 10.17 | Effects and audio | Distinguish transport, interrupted casting, repairs and siege telegraphs in crowded battles. Measure effect and sound limits. |
| 10.18 | Menus, HUD and accessibility | Complete a match with mouse and keyboard and repeat with a physical Xbox Series S controller. Verify labels, locked actions and focus recovery. |

## Alpha verification

| Phase | Deliverable | Acceptance check |
|---|---|---|
| 10.19 | Faction AI | Recover from lost workers and installations, advance tiers and counter enemy strategies under normal visibility rules. |
| 10.20 | Multiplayer | Test Windows and macOS in both hosting directions, dedicated clients and rejoining during transport or construction. Evaluate replay portability separately. |
| 10.21 | Balance | Compare mirrored starts and AI matches with human playtests. Record income, Oak control, tech timings, unit losses and wins by map. |
| 10.22 | Performance and compatibility | Measure rendered armies, effects, pathfinding and network cost independently of the 4,096-unit movement benchmark. Record native fingerprint differences. |
| 10.23 | Packaging | Build Windows and macOS games, verify isolated content and test Windows deployment on a clean machine when available. Record unverified targets. |
| 10.24 | Alpha acceptance | Complete skirmishes and multiplayer matches, verify saves and supported replays, repeat engine regressions and publish an evidence and limitations report. |

## Review at each milestone

- Pair game definitions with playable scenarios and automated acceptance checks. Test rejected orders as well as successful ones.
- When the roster changes, compare every linked profile's position, title, size, role and tier against the faction table and this roadmap.
- Run `bash regression.sh phase9` at integration checkpoints. Preserve the known native Courier and Harvest differences until a compatibility change is independently verified.
- Record results and outstanding hardware or artwork dependencies before marking a milestone complete. The design suite is available now. Timed gameplay, AI and package acceptance remain future work.
