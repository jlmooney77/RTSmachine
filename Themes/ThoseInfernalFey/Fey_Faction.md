# Those Infernal Fey — Fey faction

[Phase 10 roadmap](../../docs/Phase10.md) · [Resource design](resources.md) · [Infernal design](Infernal_Faction.md) · [Historical draft](archive/Fey_Faction_Draft.md)

The Fey use mobility, misdirection and magic to choose where a fight happens. Reavers hold the line while Striders engage at range. Later, a player can combine disruption with protection, commit to a breach or move a force to another front.

## Current roster

Use the occupational title in selection panels, training queues, tooltips, orders and match reports. Keep ancestry, inspiration and construct origin as separate design metadata. Position is for reading order only. Persist stable game identifiers independently of row order and localized names.

The eleven titles and their order follow the revised roster. Wishwright is confirmed at Tier 2. The table sets the working recruitment tiers for development. Production sites in the linked profiles remain candidates until the technology tree is settled.

| # | Occupational title | Size | Fey class or inspiration | Classification | Tier | Primary role |
|---:|---|:---:|---|---|:---:|---|
| 1 | [Trustee](unit_profiles/trustee.md) | S | Duergar | Laborer | 1 | Gem mining and delivery |
| 2 | [Reaver](unit_profiles/reaver.md) | M | Púca | Melee infantry | 1 | Frontline combat |
| 3 | [Strider](unit_profiles/strider.md) | M | Elf | Ranged infantry | 1 | Precision archery and early anti-air |
| 4 | [Harbinger](unit_profiles/harbinger.md) | M | Bean Sí | Offensive spellcaster | 2 | Curses and debilitation |
| 5 | [Custodian](unit_profiles/custodian.md) | M | Glaistig | Defensive spellcaster | 2 | Protection and restoration |
| 6 | [Stormfury](unit_profiles/stormfury.md) | L | Cailleach | Flying combatant | 2 | Aerial interception |
| 7 | [Ravager](unit_profiles/ravager.md) | L | Famhair | Melee siege | 2 | Breaching fortifications |
| 8 | [Dreadrider](unit_profiles/dreadrider.md) | L | Dullahan | Heavy cavalry | 3 | Shock assault and pursuit |
| 9 | [The Collective](unit_profiles/thecollective.md) | L | Sluagh | Flying supernatural collective | 3 | Heavy aerial assault and disruption |
| 10 | [Balorite](unit_profiles/balorite.md) | L | Fey construct in Balor’s likeness | Magical construct | 3 | Ranged siege |
| 11 | [Wishwright](unit_profiles/wishwright.md) | S | Leprechaun | Auxiliary | 2 | Mass transportation and accelerated repair |

**Tier 1** has three units. Trustee is the only rostered laborer. Reaver and Strider provide the opening military options.

**Tier 2** adds five units. Harbinger and Custodian cover disruption and protection. Stormfury intercepts airborne threats. Ravager attacks fortifications in melee. Wishwright is the transport and repair auxiliary. Its list position of 11 has no bearing on its recruitment tier.

**Tier 3** adds three units. Dreadrider provides shock cavalry. The Collective acts as one flying formation. Balorite provides ranged siege. Research variants such as Runic Balorite occupy the same roster slot as their base unit.

## Confirmed decisions

- Brownies have been removed. Retain [the original sketch](art/concept/fey/Brownie.png) as historical artwork. No unit, construction prerequisite or production queue should depend on it.
- [Duergar artwork](art/concept/fey/Duergar.png) informs Trustee. [Leprechaun artwork](art/concept/fey/Leprechaun.png) informs Wishwright. These source filenames preserve the concept history.
- Wishwright's signature abilities are **Rainbow Transmission** and **Charmed Worker**. The latter accelerates structural repair. The proposed Master Cobbler's Craft research is distinct from the ability.
- Balorite is a large, magically animated miniature likeness of Balor with one central eye, two arms and two legs. The earlier Fachan design and boulder attacks are retired. Ravager remains a separate Tier 2 melee unit.

## Opening economy

Trustees mine and deliver Gems, construct buildings including Fairy Rings and perform ordinary repairs. Wishwright adds accelerated repair at Tier 2. The completed Ring starts empty. Buy one to five Pixies to perform the ritual. Every additional Pixie increases efficiency. The purchased count belongs to the Ring. Pixies are visual effects with no independent unit, selection, damage or assignment behavior.

See the [10.0 game design](../../Games/ThoseInfernalFey/Documentation/GameDesign.md) for both factions and the [decision register](../../Games/ThoseInfernalFey/Documentation/DesignDecisions.md) for open costs.

## Decisions before implementation

| Question | Working proposal | Decision needed by |
|---|---|---|
| How much does the ritual cost? | Prototype Gem purchases and measure each output level against the automatic Brazier. | 10.5 |
| How is Wishwright recruited? | Keep Tier 2 fixed. Select a production site, prerequisites, mana budget and transport limits. | 10.8 |
| Which effects apply to constructs? | Evaluate Charmed Worker, Custodian healing and spell targeting separately. Test eligible and rejected targets. | 10.12–10.13 |
| What can Balorite do? | Prototype Baleful Gaze, Ruinous Gaze, Eye of Destruction and Runic Reinforcement. Test counterplay and distinguish ranged siege from melee breaching. | 10.13 |

## Reading the design sources

This roster governs current names, positions and recruitment tiers. Each profile gives the corresponding anatomy, role, research, ability and animation details. **Approved** records a settled decision. **Proposed** identifies a candidate for review. **Experimental** identifies an optional trial. **Unresolved** requires a design decision. Approval of a title alone does not approve its statistics or upgrades.

The [auxiliary introduction](AuxillaryIntroduction.md), [auxiliary evaluation](AuxillaryUnits.md) and [resource notes](resources.md) preserve earlier alternatives. Their older labor assignments and unit labels have been superseded. The source draft includes the previous TSV roster. For current TSV data use section 10 of each linked profile.
