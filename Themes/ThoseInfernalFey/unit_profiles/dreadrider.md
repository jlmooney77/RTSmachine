# DREADRIDER [L]

[Fey roster](../Fey_Faction.md) · Position 8 · Tier 3

The Dreadrider is an elite headless supernatural cavalry warrior inspired by the Irish Dullahan. Mounted upon a monstrous spectral steed, it breaks exposed formations through shock assaults, pursues retreating enemies and spreads supernatural dread.

**Classification:** Elite Heavy Cavalry\
**Production structure:** Otherworld Stables\
**Design identity:** Elite melee combat, shock assault and pursuit\
**Status:** Name approved; existing roster characteristics retained; detailed mechanics and enhancements proposed.

## 1. Physical appearance

- Headless, human-sized humanoid rider with broad shoulders and an upright, commanding posture. No helmet or substitute head above the neck.
- Blackened iron plate over dark leather, weathered silver Celtic spiral ornamentation and a ragged midnight-green cloak.
- A sealed, high armored collar surrounding a faint spectral glow; avoid exposed gore.
- A detached, pallid supernatural head with luminous amber eyes secured at the saddle, leaving both hands available for riding and combat.
- Flexible supernatural spinal whip, formed from articulated ivory-colored vertebra-like segments connected by spectral energy.
- Monstrous quadrupedal steed with elongated skeletal proportions, angular limbs, translucent charcoal flesh, turquoise spectral fissures, a smoke-like mane and spectral flames around its hooves. The silhouette must not resemble an ordinary horse with a simple magical overlay.
- Palette: blackened iron, charcoal, midnight green, weathered silver, bone ivory and restrained spectral turquoise.
- The complete mounted unit is Large [L]; the rider alone is Medium [M].

## 2. Combat mechanics

| Mechanic | Description |
|---|---|
| Spine Lash | Single-target melee basic attack using the supernatural spinal whip. |
| Headless Charge | Enhanced initial strike after a qualifying uninterrupted approach. |
| Dread Presence | Conditional weakening effect on nearby enemy combatants. |
| Death Ride | Temporary movement enhancement and partial resistance to movement impairment. |

The Dreadrider is a ground-based shock cavalry unit, not a ranged whip fighter or flying unit. It should excel at entering combat from open ground, reaching vulnerable ranged units and pursuing retreating enemies. Its sustained melee effectiveness should remain meaningful but less exceptional than its initial impact. The whip's visual reach must match its actual melee attack range.

A charge requires actual movement toward a target, not repeated attack commands or stationary animation resets. No inherent splash, stun, knockback or building damage bonus is proposed. Ordinary terrain, collision and pathfinding rules apply even during Death Ride.

## 3. Progressive enhancements

Because recruitment begins at Tier 3, both forms belong to Tier 3. They are the same recruitable unit, not separate roster entries.

### Tier 3 — Dreadrider

- Baseline form: dark iron armor, ragged cloak, ivory spinal whip and translucent skeletal mount with restrained turquoise fissures.
- Spine Lash and Headless Charge provide the basic cavalry combat identity.
- Dread Presence is proposed as a baseline conditional passive.

### Tier 3 Enhanced — Dread Ascendant

- Refined armor with engraved silver spiral patterns, reinforced saddle fittings and a more elaborate spectral bridle.
- The mount displays more pronounced luminous fissures and a longer smoke-like mane; its anatomy and collision footprint remain unchanged.
- Death Ride becomes available through research. Stronger spectral effects appear during activation rather than permanently obscuring the unit.

Dread Ascendant is a proposed visual enhancement designation, not a replacement unit title.

## 4. Proposed upgrades and enhancements

| Upgrade | Tier | Effect | Visible enhancement |
|---|---|---|---|
| Otherworld Horsemanship | 3 | Unlocks Death Ride. | Engraved bridle and spectral reins. |
| Dreadforged Harness | 3 | Optional improvement to sustained physical protection, if ordinary armor research is insufficient. | Reinforced saddle and refined iron plates. |

Otherworld Horsemanship is the preferred signature research. Dreadforged Harness should be omitted if it duplicates faction-wide armor upgrades. Research costs, prerequisites, locations and numerical values remain TBD. No additional technology tier is required.

## 5. Potential abilities

The three named special abilities below are retained from the existing Fey faction design; their detailed implementations are proposals.

### Spine Lash — Basic Attack (new proposed name)

The rider strikes a single ground target with its supernatural spinal whip. The weapon extends and recoils with a readable animation. Buildings may be targeted subject to global melee rules. Cannot attack flying units. No automatic splash or bleed effect.

### Headless Charge — Passive

After a qualifying uninterrupted approach, the next melee strike against an enemy ground unit deals enhanced damage. The charge is indicated by a lowered rider posture and spectral hoof trails. A successful strike consumes the charge; interruption or loss of qualifying movement cancels it. A rearm condition prevents rapid repeated charges against adjacent targets. No guaranteed stun or forced displacement. Charge distance, damage and rearm conditions remain TBD.

### Dread Presence — Conditional Passive

Proposed implementation: following a successful Headless Charge, nearby enemy combatants briefly suffer reduced attack damage. This expresses supernatural terror without removing player control. Identical effects refresh rather than stack; no permanent fear aura, forced retreat or attack prohibition. Target eligibility, dispellability and duration remain TBD.

### Death Ride — Active, researched

Temporarily increases movement speed and reduces the effectiveness of movement-slowing effects. The steed becomes more luminous and leaves a brief spectral trail. Does not grant invulnerability, unrestricted movement through units, immunity to roots or stuns, or flight. The ability should support pursuit or disengagement but not guarantee either. Resource cost and cooldown remain TBD.

### Ability data (TSV)

```tsv
#	Name	Type	Associated Unit	Effect	Cost	Cooldown	Duration	Brief Description
1	Spine Lash	Basic Attack	Dreadrider	Single-target melee attack against eligible ground targets	TBD	TBD	TBD	Strikes with a supernatural spinal whip.
2	Headless Charge	Passive	Dreadrider	Enhances initial melee strike after qualifying movement	TBD	TBD	TBD	Delivers a powerful shock assault.
3	Dread Presence	Passive	Dreadrider	Temporarily weakens nearby enemy combatants after a successful charge	TBD	TBD	TBD	Spreads supernatural dread without forced movement.
4	Death Ride	Active	Dreadrider	Temporarily increases movement speed and reduces slow effectiveness	TBD	TBD	TBD	Channels the mount's otherworldly mobility.
```

Ability numbering is local to this profile, not faction-wide.

## 6. Battlefield strengths and weaknesses

| Strengths | Weaknesses |
|---|---|
| Powerful initial engagement from open ground. | Large collision footprint and vulnerability in narrow passages. |
| Pursuit of exposed ranged units and spellcasters. | Vulnerable to concentrated anti-cavalry attacks, roots and surrounding infantry. |
| Conditional enemy weakening supports allied melee troops. | Reduced charge effectiveness when already engaged or immobilized. |
| Strong synergy with Harbinger curses and Custodian protection. | Intended expensive elite recruitment; no anti-air attack or dedicated siege role. |

Use Dreadriders to flank and exploit gaps rather than send them directly into prepared defensive lines. Opponents should be able to screen vulnerable units, deny approach lanes and focus fire after a charge. Test repeated charge cycling, massed Dread Presence, combined Harbinger debuffs and Custodian protection. Avoid unavoidable pursuit or permanent enemy weakening. Balance remains untested.

## 7. Comparison with related units

| Attribute | Dreadrider | Reaver | Stormfury |
|---|---|---|---|
| Tier | 3 | 1 | 2 |
| Size | L | M | L |
| Domain | Ground | Ground | Air |
| Identity | Headless spectral cavalry | Shapeshifting infantry | Elemental giantess |
| Primary role | Shock assault and pursuit | Sustained frontline melee | Aerial interception |
| Combat expression | Whip and mounted momentum | Organic natural weapons | Lightning and wind |

The Dreadrider should complement rather than replace affordable frontline infantry. Reavers hold the engagement while Dreadriders exploit openings; Stormfuries contest airspace. The Harbinger weakens enemies through spellcasting, whereas Dread Presence is tied to successful melee engagement. The Custodian supplies protection and recovery; the Dreadrider has no innate healing.

## 8. Concept art descriptions

### Tier 3 — Dreadrider

Full-body stylized dark fantasy RTS character concept of an Irish Dullahan-inspired elite headless cavalry warrior mounted on a monstrous spectral quadruped. Human-sized rider with broad shoulders, completely headless silhouette, high blackened iron collar emitting faint turquoise light, dark leather underarmor, engraved silver Celtic spiral clasps and ragged midnight-green cloak. A detached pallid supernatural head with glowing amber eyes is secured to the saddle, without gore. The rider carries an articulated ivory spinal whip connected by spectral energy and holds spectral reins. The large mount has elongated skeletal equine-inspired anatomy, angular powerful limbs, translucent charcoal flesh, turquoise cracks, smoke-like mane and spectral flames around the hooves. It must look like an otherworldly monster, not a normal horse. Restrained magical effects, readable silhouette, exaggerated RTS proportions, weathered materials, neutral studio background, full mount and rider visible, three-quarter view, no text or scenery.

### Tier 3 Enhanced — Dread Ascendant

Full-body stylized dark fantasy RTS character concept of the same Irish Dullahan-inspired headless elite cavalry warrior and monstrous spectral mount, preserving identical proportions and anatomy. Completely headless rider wearing refined blackened iron armor with engraved silver Celtic spirals, reinforced saddle fittings, ragged midnight-green cloak and high spectral collar. Detached pallid head with amber eyes secured at saddle; articulated ivory spinal whip in hand, enchanted bridle and spectral reins. Large skeletal quadrupedal mount with elongated angular limbs, translucent charcoal flesh, more pronounced turquoise fissures, extended smoke-like mane and luminous hooves. Refined craftsmanship rather than bulky new armor; magical effects remain compact and readable. Neutral studio background, full body and mount visible, three-quarter view, consistent stylized RTS scale, no text, no scenery, no gore.

### Ability visual effects

- Headless Charge: lowered rider posture, compact spectral hoof trails and a brief whip impact flash.
- Dread Presence: restrained dark turquoise ripple from the impact, with a readable temporary debuff marker on affected units.
- Death Ride: luminous spectral reins, intensified hoof flames and a short trailing mist that fades quickly.

### Negative prompt and turnaround requirements

No ordinary horse, conventional living rider head, helmet replacing the missing head, wings, firearms, modern tack, oversized sword, excessive gore, opaque permanent smoke cloud, photorealistic scenery or unrelated heraldry. Generate consistent front, side, rear and three-quarter views with the whip and detached head shown clearly. Use neutral lighting and consistent proportions across both stages.

## 9. 3D modeling and animation considerations

- Separate rider and mount meshes with coordinated skeletons and a stable saddle attachment. Use one gameplay entity, selection footprint and health pool.
- Preserve the missing-head silhouette; omit the rider head mesh while retaining neck and shoulder deformation controls. Saddle head is a separate accessory mesh.
- Use a segmented whip rig or spline-driven chain with authored attack poses. Avoid relying on unconstrained physics for hit timing.
- Share skeletons and animations between enhancement forms; use interchangeable armor, bridle and saddle meshes plus material masks for spectral fissures.
- Use localized translucent materials and compact particles rather than making the entire mount transparent. Provide readable low-detail silhouettes and team-color accents on cloak or harness.
- Required animations: idle, walk, gallop, turn, charge windup, charge impact, basic lash, Death Ride activation and locomotion, hit reaction and death/dissipation. Coordinate rider movement with mount gait.
- Test whip clipping, saddle attachment, hoof contact, turning radius, formation spacing, visual effect readability and performance with multiple units on screen. Attack events must synchronize with gameplay hit timing.
- No dismount mechanic is proposed. Model dimensions, polygon budgets, texture sizes and engine-specific rig constraints remain unresolved.

## 10. Roster entry

```tsv
#	Title	Size	Classification	Role	Tier	Production Structure	Brief Description
8	Dreadrider	L	Heavy cavalry	Shock assault and pursuit	3	Otherworld Stables	A terrifying headless supernatural rider specializing in shock assaults, pursuit and psychological warfare, mounted upon a monstrous spectral steed.
```

The approved name supersedes Dullahan in the proposed roster entry. Costs, population, production time, health, mana, armor, attack values, movement speed and other numerical statistics remain TBD.

## 11. Mythological integrity

The Dullahan is an Irish folkloric headless supernatural rider associated with death omens and nocturnal journeys. The carried head, dark mount and spinal whip draw on familiar folkloric motifs, whose details vary across retellings. The Dreadrider title, spectral anatomy of the mount, armor design, repeatable elite recruitment, combat abilities and technological enhancements are creative game adaptations, not claims of traditional folklore.

The design preserves the headless rider as its defining feature and avoids an ordinary animal mount in accordance with the faction's visual direction. It does not imply that the Dullahan is traditionally a military order or that every folkloric version has identical equipment. No new external folklore research was conducted for this profile.

**Approval boundary:** Dreadrider is approved as the unit title. The existing roster role, tier, size, production structure and three proposed signature ability names are retained from the faction design. New attack naming, detailed ability behavior, visual enhancement designation, research and modeling decisions remain proposals awaiting approval. No numerical balancing or playtesting has been performed.
