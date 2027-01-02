# THE COLLECTIVE [L]

[Fey roster](../Fey_Faction.md) · Position 9 · Tier 3

An airborne congregation of restless spirits inspired by the Gaelic Sluagh. Numerous spectral humanoids move and attack as a single supernatural formation, overwhelming concentrated enemies and disrupting vulnerable support units.

**Classification:** Flying Supernatural Collective\
**Production structure:** Host Cairn (provisional)\
**Design identity:** Heavy aerial assault and area disruption\
**Status:** Unit title approved; detailed implementation and enhancements proposed.

## 1. Physical appearance

- Numerous intertwined translucent humanoid spirits, each with an elongated torso, gaunt face, grasping hands and tattered garments dissolving into mist.
- No permanent central body, leader, wings, avian anatomy or animal mount. Individual spirits emerge and recede continuously within a cohesive, roughly oval formation.
- Faces express restless anguish or malice; pale eyes and distinct upper-body silhouettes remain readable from an elevated RTS camera.
- Lower bodies taper into intertwined spectral trails. Torn charcoal and midnight-violet garments carry restrained Celtic-inspired woven borders and occasional tarnished silver clasps.
- Palette: charcoal, ash silver, midnight violet and spectral turquoise. Use luminous accents sparingly so individual faces remain distinguishable.
- Overall footprint is Large [L]; individual humanoid manifestations are approximately Medium [M]. The formation is one selectable unit, not a collection of independent troops.

## 2. Combat mechanics

| Mechanic | Description |
|---|---|
| Spectral Assault | Ranged supernatural attack against ground and flying targets. |
| Encircling Host | Temporary area of supernatural interference that impairs enemy movement. |
| Abduction | Channeled temporary seizure of an eligible enemy ground unit. |

The Collective is a heavy aerial pressure unit, not a fast interceptor or an independent summoning platform. Spirits briefly separate to deliver attacks and then reintegrate; these manifestations are visual effects, not independently targetable or controllable units. Basic attacks are single-target by default; area damage is not assumed. Encircling Host provides area control rather than additional automatic damage.

Use one shared health pool, selection circle, command queue and collision footprint. A reduction in visible spirit density may communicate injury, but must not change damage output or collision unless a separate mechanic is approved. A unified consciousness is an optional narrative interpretation, not an established folkloric claim.

## 3. Progressive enhancements

Both forms are Tier 3 and remain Large [L]. They are visual and researched enhancements of one unit, not separate recruits.

### Tier 3 — The Collective

- Baseline host of translucent humanoid spirits, ragged garments and smoky lower bodies.
- Spectral Assault provides sustained ranged pressure; Encircling Host provides movement disruption.
- Abduction is proposed as a researched signature ability rather than an additional baseline disable.

### Tier 3 Enhanced — The Ascendant Host

- Same footprint and underlying formation, with more coherent spectral trails, sharper faces, silver garment accents and brighter turquoise highlights.
- Abduction becomes available after its proposed research. Distinct converging spirit trails communicate the channel.
- No automatic increase in spirit count, health, attack damage or movement speed is implied by the visual enhancement.

## 4. Proposed upgrades and enhancements

| Upgrade | Tier | Effect | Visible enhancement |
|---|---|---|---|
| Abduction | 3 | Unlocks the channeled seizure ability. | More coherent spectral tendrils and a distinctive capture effect. |
| Host Cohesion | 3 | Optional general attack or durability research integration, only if consistent with the faction-wide upgrade system. | Sharper spectral silhouettes and restrained silver accents. |

Abduction is the preferred signature research. Host Cohesion is experimental and should be omitted if redundant. Research location, prerequisites, costs and the relationship to general Fey upgrades remain unresolved.

## 5. Potential abilities

### Spectral Assault — Basic Attack

A spirit briefly emerges from the host and launches a spectral projectile at a ground or flying target, then returns. The projectile resolves through the normal combat system. Structure targeting remains TBD; the unit should not displace dedicated siege units. No independent summon, life drain or splash damage is assumed.

### Encircling Host — Active

Creates a clearly telegraphed temporary area of spectral interference that slows eligible enemy movement. Proposed implementation: a stationary ground-targeted zone affecting enemy ground units; aerial eligibility remains TBD. No stun, silence or damage is added by default. Overlapping zones should not stack their slows. Enemies can leave the area, and the effect expires normally.

### Abduction — Active, researched, channeled

Temporarily seizes an eligible enemy ground unit, preventing it from acting while the Collective maintains the channel. Preserve the original design restrictions: no heroes, large or massive units, buildings, permanent removal or inaccessible release locations. The effect ends if the Collective is disabled or destroyed.

Recommended implementation: hold the captive at its original legal ground position rather than physically transport it; spectral tendrils visually bind it. The caster cannot move, attack or cast other abilities during the channel. The captive remains visible and targetable under ordinary combat rules; no invulnerability or ownership transfer. Release immediately on interruption, cancellation or invalid target. Prevent simultaneous or immediately chained captures of the same target through a shared control rule if playtesting requires it. Range, duration, costs, cooldown and immunity rules remain TBD.

### Ability data (TSV)

```tsv
#	Name	Type	Associated Unit	Effect	Cost	Cooldown	Duration	Brief Description
1	Spectral Assault	Basic Attack	The Collective	Ranged attack against ground and flying targets	TBD	TBD	TBD	The host projects spectral energy at a target.
2	Encircling Host	Active	The Collective	Temporary area movement impairment	TBD	TBD	TBD	Spirits interfere with enemy movement within a marked area.
3	Abduction	Active	The Collective	Channeled temporary seizure of eligible enemy ground unit	TBD	TBD	TBD	The host binds a vulnerable enemy until the channel ends.
```

## 6. Battlefield strengths and weaknesses

| Strengths | Weaknesses |
|---|---|
| Heavy late-game aerial pressure | Expected high recruitment opportunity cost |
| Attacks ground and flying enemies | Vulnerable to specialized anti-air attacks |
| Disrupts concentrated formations | Less maneuverable than Stormfury |
| Can temporarily neutralize vulnerable support units | Abduction exposes the caster to interruption |
| Traverses terrain unavailable to ground troops | Vulnerable to appropriate anti-magic effects |

Use Stormfury for interception, Striders for supporting ranged fire and the Collective for pressure against concentrated armies. Custodian support depends on global targeting rules. Opponents should be able to spread formations, focus anti-air fire, interrupt channels and withdraw from interference zones. Test massed Collectives for repeated abductions, overlapping slows and interactions with Harbinger and Dreadrider control effects. Do not assume balance before playtesting.

## 7. Comparison with related units

| Attribute | Stormfury | The Collective | Harbinger |
|---|---|---|---|
| Tier | 2 | 3 | 2 |
| Size | L | L | M |
| Identity | Elemental giantess | Congregation of spirits | Death messenger |
| Movement | Flying | Flying | Ground |
| Role | Aerial interception | Heavy aerial assault | Offensive spellcasting |
| Control identity | Wind and winter slows | Area interference and channeled seizure | Curses and lamentations |

The Collective should not replace Stormfury as the mobile interceptor or Harbinger as the dedicated offensive spellcaster. Its advantage is sustained aerial presence combined with committed, interruptible control.

## 8. Concept art descriptions

### Tier 3 — The Collective

**Standalone prompt:** Full-formation stylized dark-fantasy RTS creature concept inspired by the Scottish and Irish Gaelic Sluagh, a large airborne congregation of intertwined translucent humanoid spirits, no dominant central body, numerous gaunt pale faces and luminous eyes emerging from a cohesive oval mass, elongated arms and grasping hands, ragged charcoal and midnight-violet woven garments with subtle Celtic-inspired borders, lower bodies dissolving into intertwined silver-gray and spectral turquoise mist trails, ominous restless expressions, clear readable outer silhouette, restrained glow, elevated three-quarter view, neutral background, entire formation visible, no text, no wings, no birds, no animal anatomy, no weapons, no opaque fog obscuring the faces.

### Tier 3 Enhanced — The Ascendant Host

**Standalone prompt:** Full-formation stylized dark-fantasy RTS concept of an enhanced Gaelic Sluagh-inspired airborne spectral collective, same large cohesive oval silhouette and intertwined humanoid spirits, no dominant central body, gaunt expressive faces and elongated grasping hands, sharply defined translucent upper bodies, tattered midnight-violet and charcoal garments with refined tarnished silver Celtic-inspired clasps and woven borders, coherent silver-gray spectral trails interlaced with restrained luminous turquoise filaments, stronger but controlled supernatural radiance, readable individual faces, elevated three-quarter view, neutral background, entire formation visible, no text, no wings, no avian or animal anatomy, no conventional weapons, no oversized particle effects.

### Ability visual effects

- Spectral Assault: one spirit leans outward, releases a compact projectile and rejoins the host; the core silhouette remains intact.
- Encircling Host: a low ring of spectral silhouettes and mist defines the affected area, with clear boundaries and minimal screen obstruction.
- Abduction: converging spectral arms and a visible tether connect the stationary host to the captive; interruption breaks the tether and releases the target immediately.
- Death: individual manifestations disperse into fading trails, without leaving independently active spirits.

Generate front, side, rear and elevated views of the whole formation with effects reduced. Produce separate neutral-pose front, side and rear references for individual humanoid spirit meshes. Do not use the composite cloud as the sole mesh-generation reference.

## 9. 3D modeling and animation considerations

- Build reusable humanoid upper-body meshes with shared skeletal rig and modular faces, garments and hands. Lower bodies can taper into stylized mesh trails.
- Assemble a single gameplay root with several animated visual instances; use phase offsets and bounded orbital paths for internal motion. Avoid individual navigation agents or physics bodies.
- Keep one selection indicator, health bar, collision volume and targeting anchor. Animation offsets must not alter gameplay reach.
- Use texture masks for translucency, emissive accents and garment detail; separate mist and tether effects from character textures. Test transparency sorting, overdraw and readability with multiple units on screen.
- Suggested animations: hover idle, forward flight, turn, attack, cast area interference, channel start, channel loop, channel interruption, hit reaction and dispersal death.
- Use a stable core silhouette and directional motion cues. Limit particles and simplify distant meshes through level-of-detail variants; preserve team-color accents on visible garments or spectral borders.
- Synchronize projectile and channel events with gameplay logic. Detached visual spirits must return or disappear cleanly on cancellation or death.
- Engine-specific polygon budgets, texture resolutions, material conventions and animation timings remain TBD.

## 10. Roster entry

```tsv
#	Title	Size	Classification	Role	Tier	Production Structure	Brief Description
9	The Collective	L	Flying supernatural collective	Heavy aerial assault and disruption	3	Host Cairn	An airborne congregation of restless spirits capable of spectral attacks, area interference and temporary abduction.
```

## 11. Mythological integrity

The Sluagh are associated with Scottish and Irish Gaelic traditions concerning supernatural hosts and, in some accounts, restless spirits or the dead. Their airborne collective manifestation and association with abduction inform this design. Regional accounts vary; no single uniform appearance or consciousness is assumed.

The Collective is an approved game title, not a traditional folkloric designation. Shared health, coordinated projectiles, humanoid spectral trails, movement-control zones, researched abilities and temporary combat abduction are creative adaptations. The absence of bird forms is a project art direction choice, not a claim about every folkloric account.

### Design status and unresolved decisions

- Approved: The Collective unit title.
- Carried forward: Sluagh inspiration, roster slot #9, Large size, Tier 3, heavy aerial assault, area disruption, Host Cairn candidate and the three existing proposed abilities with original abduction restrictions.
- Proposed: Ascendant Host enhancement, researched Abduction, stationary capture implementation, ground-only Encircling Host and shared-health visual architecture.
- Experimental: Host Cohesion and any unified-consciousness lore.
- Unresolved: resource and population costs, production time, health, mana, armor, attack statistics, structure targeting, movement speed, spell eligibility, research prerequisites and numerical balance.
- Source basis: [Earlier faction design](../archive/Fey_Faction_Draft.md) and [design guidelines](../RTS_AGENT.md).
