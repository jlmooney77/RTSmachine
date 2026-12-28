# Phase 6.0 — Faction definitions and strategy foundation

[Phase 6](Phase6.md) · [Reference match](Reference.md) · [Acceptance tests](Testing.md#phase-60-factions)

A faction describes which native entities a commander can use and what they start with. A strategy pairs two faction IDs with the West and East headquarters seats. An optional [diplomacy definition](Diplomacy.md#author-a-strategy) names each team, sets the opening relationship and controls eligibility for shared victory. An optional [visibility definition](Visibility.md#author-a-strategy) sets sight ranges, memory, barriers and allied sharing. [Intelligence](Intelligence.md#author-a-strategy) controls which foreign details accompany a visible unit. Optional [territories](Territory.md#author-a-strategy) define capture boxes and income. Optional [navigation rules](Navigation.md#author-a-strategy) assign a flight type, obstacles and traffic spacing. Optional [formations](Formations.md#author-a-strategy) set the default pattern and slot spacing. An [East AI profile](AIFramework.md#author-a-profile) reserves East for a computer commander. [Strategic profiles](StrategicAI.md#author-a-profile) can start with workers and unlock soldiers through research. The host chooses the matchup before play. An observer has no faction or resource account.

A strategy can select a [game mode](GameModes.md#author-a-mode) by ID. Reuse a mode across multiple faction pairings.

Use the [strategy authoring tab](StrategyAuthoring.md#create-or-edit-a-strategy) to duplicate, validate and test a matchup before packaging.

## Start BorderClash

Build with `bash build.sh` and set `UE_ROOT` to the UE 5.9 installation. For a packaged game set `RTS_ARCHIVE` to the archive root containing the platform folder. Use a fresh package after changing assets.

```bash
bash play.sh strategy BorderClash
```

You play West against a passive East. To play with another person, start the following commands in separate terminals, host first.

```bash
bash play.sh host-strategy BorderClash
bash play.sh join 127.0.0.1
```

For a LAN client replace the address with the host's address. The first commander takes West and the second takes East. Look for the faction ID in the top bar and enter `RTSFactionStatus` in the console. The server sends the assigned seat and faction to the owning controller. The local catalog commands read the installed assets, so use matching builds.

| Faction | Metal | Energy | Starting mobile force | Construction |
| --- | ---: | ---: | --- | --- |
| [Reference](../Content/Factions/Reference.uasset) | 500 | 250 | Three workers | Factory, outpost |
| [Fey](../Content/Factions/Fey.uasset) | 650 | 350 | Two workers and a scout | Factory |
| [Infernal](../Content/Factions/Infernal.uasset) | 700 | 250 | Two workers and a soldier | Factory, outpost |
| [Alchemists](../Content/Factions/Alchemists.uasset) | 500 | 250 | Two workers and a soldier | Factory, outpost |
| [Wardens](../Content/Factions/Wardens.uasset) | 500 | 250 | Two workers and a soldier | Factory, outpost |
| [Vanguard](../Content/Factions/Vanguard.uasset) | 1100 | 400 | Two workers and a soldier | Factory, outpost |
| [Academy](../Content/Factions/Academy.uasset) | 1100 | 400 | Three workers | Factory, outpost |

[BorderClash](../Content/Strategies/BorderClash.uasset) uses Fey in the west and Infernal in the east. Both sides retain the headquarters, depot, two Metal nodes and one Energy node from the reference map. Reference, Fey, Infernal, Alchemists, Wardens and Vanguard can train soldiers immediately. Vanguard can [upgrade soldiers](Upgrades.md). [Academy](../Content/Factions/Academy.uasset) requires research. The scout is the existing mobile type 1. The examples use prototype visuals and provisional costs. They do not establish final faction lore or balance.

### See a restriction in action

Open the console in a fresh BorderClash practice game and enter `RTSRun BorderClash`. The [script](../Scripts/BorderClash.rts) selects worker 2, attempts outpost 11 and then builds factory 4 on the same site. Look for `Restricted   #2` and `Started   #17` in LogRTS. The rejected order reserves nothing. Select the completed factory to see the production action. Gather more resources to pay for a soldier.

### Launch options

| Option | Effect |
| --- | --- |
| `-RTSPractice -RTSStrategy=BorderClash` | Play a preset with a passive opponent. |
| `-RTSReference -RTSStrategy=BorderClash` | Use the preset on a listen or dedicated authority. Use the Entry map with `?listen` for a listen host. |
| `-RTSPractice -RTSWestFaction=Infernal -RTSEastFaction=Fey` | Reverse the matchup without editing an asset. |
| `-RTSReference -RTSEastFaction=Fey` | Use Reference in the unspecified West seat. |

Supply either one strategy ID or individual seat IDs. Commands are case-insensitive. Duplicate arguments, malformed IDs, missing definitions and mixed modes fail during server initialization. Without faction options, the original sandbox, reference games, missions and campaigns retain their own catalogs, rosters and balances. Authored missions do not consume these headquarters presets.

## Author a faction

1. Duplicate an example under **Content → Factions**, or create a Data Asset of class **RTS Faction Definition**. Use schema 1. Set a unique Faction Id, nonblank Display Name, description and a readable accent for the HUD. IDs start with an ASCII letter and contain up to 64 letters, digits or underscores.
2. Set the loadout to 0–2,000 Metal and 0–1,000 Energy. List one to three starting mobile units in deployment order, including at least one worker. Repeated starting types are allowed. The arena supplies the fixed infrastructure. Unit count changes subsequent entity IDs, so check `RTSStats` before reusing scripts.
3. Set Units and Buildings to distinct native type keys. Units can include scout 1, worker 3 and soldier 5. Buildings must include depot 8 and headquarters 12. Add factory 4 or outpost 11 if needed. Deposits are map resources.
4. Construction must be a subset of priced buildable buildings. Production must list priced units that an allowed factory can train. Empty permission lists deny the corresponding action. Listing a type in the catalog alone does not grant a build or training order.
5. List [technology IDs](Research.md) including every prerequisite. A gated unit must be a permitted product and cannot start on the map. List [ability IDs](Abilities.md) once each. The corresponding caster types must appear in Units. [Status effects](StatusEffects.md) are granted through the referenced abilities.
6. Duplicate **Content → Strategies → BorderClash**, or create an **RTS Strategy Definition**. Set schema 1, a unique Strategy Id and both faction IDs. Save all assets and launch a new game. Use the asset IDs rather than file paths.

Every opted-in match validates the faction catalog before opening either account. Correct invalid or duplicate assets reported in the log. The editor automation test `RTS.Foundation.Factions` with startup flag `-RTSCreateFactionExamples` restores missing example packages and preserves existing ones.

## Console reference

| Command | Result |
| --- | --- |
| `RTSFactions` | List the available faction IDs in stable order. |
| `RTSFactionStatus` | Show the assigned seat and faction on this controller. |
| `RTSFactionInfo Fey` | Inspect title, opening resources, starter keys and description. |
| `RTSFactionValidate Fey` | Check catalog validity and resolve the requested ID. |
| `RTSFactionUnits Fey` | Show mobile catalog and training permissions. |
| `RTSFactionBuildings Fey` | Show structure catalog and construction permissions. |
