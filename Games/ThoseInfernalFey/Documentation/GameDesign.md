# Those Infernal Fey — game design foundation

[Design data](../Design.json) · [Decisions and open questions](DesignDecisions.md) · [Engine audit](EngineRequirements.md) · [Phase 10](../../../docs/Phase10.md)

This is the v0.10.0 design for the first two-player skirmish. The project ID is `ThoseInfernalFey`. The engine remains RTSmachine. The design file describes dependencies for testing. The [10.1 Proving Ground](Project.md) uses a separate native manifest and one [animated Trustee](Art.md). The skirmish below is a design target.

## What a player does

Each player starts at Tier 1 with a headquarters and a worker. The first map should provide a reachable Gem deposit and Elder Oak on each side and another Oak worth contesting. The proposed first victory condition is destruction of the opposing headquarters. Confirm starting quantities, simultaneous destruction and defeat rules before 10.10.

1. **Build an income.** Mine finite Gems and deliver them to headquarters. Spend Gems to expand. Construction and ordinary repairs must be possible before any advanced unit appears.
2. **Choose where to invest.** A player can recruit opening troops to contest an Oak or invest in refinement. A single worker must switch tasks rather than mining and building simultaneously.
3. **Establish an installation.** A Trustee builds a Fairy Ring or a Shade builds a Stygian Brazier around an available Oak. The Oak remains neutral. The installation grants one player exclusive harvesting rights.
4. **Advance.** The proposed first upgrade requires the opening military site, Gems and the faction’s refined resource. Neither side needs a Tier 2 worker or auxiliary to advance. The second upgrade requires Tier 2, Gems and refined resources. Numerical costs and research times are open.
5. **Defend or dislodge.** Suppression stops output while preserving the claim. Destroying the installation releases the site. The renewable Oak survives. Test both transfer directions and recovery from losing the first installation.

## Two ways to refine Resin

| Property | Fey | Infernal |
|---|---|---|
| Worker | Trustee | Shade |
| Confirmed worker duties | Mine and deliver Gems, build including Fairy Rings, ordinary repairs | Mine and deliver Gems, build including Braziers, ordinary repairs |
| Installation | Fairy Ring | Stygian Brazier |
| After completion | Await the first Pixie purchase | Refine automatically, freeing the Shade |
| Input | Resin from the Oak | Resin from the Oak |
| Output | Pixie Dust | Heatless Flame |
| Player decision | Invest further in one Ring or expand to another Oak | Secure and defend another automated installation |

Resin stays at the Oak in this design. The player sees Gems and the faction's refined balance. A competing installation cannot claim a suppressed site. Reserve resources once when an order is accepted and release the reservation on cancellation. A rejected order leaves the ledger unchanged.

### Fairy Ring ritual

A completed Ring begins at **0/5**. Select the Ring to purchase Pixies. The first purchase starts the ritual. A Ring can have **one to five** participating Pixies. Each additional Pixie increases efficiency under otherwise identical conditions. Five is the per-Ring cap. Each Ring has its own count.

| Example | Expected result |
|---|---|
| Purchase while assembling | Reject without charge |
| Complete construction | Show 0/5 and no output |
| Purchase one | Show 1/5, start the ritual and render one Pixie |
| Increase from one through five | Each step improves harvesting. Render the purchased count |
| Attempt a sixth or a purchase exceeding remaining capacity | Reject the entire order. Preserve balance and count |
| Suppress a staffed Ring and restore it | Pause output, preserve the count and resume at that level |
| Save, reconnect or replay | Restore the Ring count and rebuild the visual effect without replaying a purchase |

**Pixies are a visual effect.** The authority owns the purchased count on the installation. Clients render the orbiting figures from that count. There are no Pixie entity IDs, hit points, orders, population costs, passenger slots, independent targets, reassignment or individual losses. Turning effects off must leave output intact. Display the count and rate in the panel even when particles are hidden. Attacks affect the installation.

The dependency model uses Gems as a proposed purchase currency so the first Pixie never requires its own output. The validator compares efficiency ranks only. It imposes no linear yield curve. Price, batch controls, output rates, storage overflow and destruction refunds need balance decisions.

## Factions and technology

The [Fey roster](../../../Themes/ThoseInfernalFey/Fey_Faction.md) and its eleven profiles govern occupational titles, appearance and roles. Race and mythological origin stay separate from the name in the HUD. The [Infernal draft](../../../Themes/ThoseInfernalFey/Infernal_Faction.md) is source material for provisional opponents. Final Infernal titles are pending. Use the IDs in Design.json to cross-reference concepts regardless of display name.

| Tier | Fey recruitment | Provisional Infernal recruitment |
|---|---|---|
| 1 | Hollow Hill trains Trustee. Court of Thorns trains Reaver and Strider. | Palace of Hades trains Shade. Hall of Strife trains Hysmine and Asphodel Archer. |
| 2 | Enchanted Cairn trains Harbinger and Custodian. Storm Cairn trains Stormfury. Giant's Cairn trains Ravager. Wishwright's site is open. | Temple of Vengeance trains Alastor and Lampad. Ebon Aerie trains Ker. Tartarean Forge produces Tartarean Ram. Stygian Ferry's site is open. |
| 3 | Otherworld Stables trains Dreadrider. Host Cairn trains The Collective. Giant's Cairn produces Balorite. | Kennels of Echidna trains Orthran Hound. Ebon Aerie trains Oneiros. Tartarean Prison trains Hundred-Handed Giant. |

Production sites are proposals. An unnamed auxiliary site represents a dependency to resolve at 10.8. It does not commit either faction to an additional building. The earlier Lemur option is excluded under the general-purpose Shade model.

- **Fey** use precision, mobility and disruption. Wishwright is a Tier 2 auxiliary. Rainbow Transmission relocates eligible forces. Charmed Worker accelerates repair. Ordinary repairs remain available to Trustees. Test interruptions and destination restrictions before tuning mana.
- **Infernal** apply sustained pressure. Evaluate Passage of Souls and Chains of Tartarus on the proposed Stygian Ferry. A suppressed structure should retain its claim and reject repairs for the duration of the effect.
- **Siege** distinguishes the Tier 2 melee Ravager from the Tier 3 Balorite, a large construct in Balor's likeness. Test the proposed gaze attacks and Runic Reinforcement separately. Decide construct eligibility for Charmed Worker and Custodian healing independently. Research variants never add roster slots.

## Reading the dependency check

Run `bash regression.sh fey-design`. Each faction starts with the listed base and worker, access to Resin in the environment and Tier 1. Every other site requires construction, its tier and Gem income. Every recruit requires its site, tier and Gem income. Additional `requirements` lists use AND semantics. Only after the current tier's opening requirements and recruits are reachable may the next tier become available.

The report groups new capabilities by dependency depth. Within a group, actions are alternatives available at that depth. The sequence proves structural access with resources available. It cannot prove affordability, worker scheduling, travel time, AI decisions, combat balance or a playable build. A one-worker opening still needs a timed simulation test.
