# Phase 6.4 — Status effects

[Abilities](Abilities.md) · [Upgrades](Upgrades.md) · [Acceptance checklist](Testing.md#phase-64-status-effects)

## Play StatusTrials

With `UE_ROOT` configured, build with `bash build.sh` and run `bash play.sh strategy StatusTrials`. To use a Development package, set `RTS_ARCHIVE` to its archive root. Both seats in [StatusTrials](../Content/Strategies/StatusTrials.uasset) use [Alchemists](../Content/Factions/Alchemists.uasset), each with two workers, one soldier, 500 Metal and 250 Energy. In practice East is passive.

After deployment, enter **`RTSRun StatusTrials`** on a fresh map. The [script](../Scripts/StatusTrials.rts) applies Venom three times, slows the target, protects the West soldier and tests incoming damage. It deliberately uses a host diagnostic to deal 60 damage. Inspect the console log for West soldier 4 at **140/150**, East soldier 12 at **110/150**, no active statuses and 200 Energy remaining.

| Spell | Caster and target | Result | Duration at 20 Hz |
| --- | --- | --- | --- |
| [VenomDart](../Content/Abilities/VenomDart.uasset) | Soldier → enemy mobile unit | [Venom](../Content/StatusEffects/Venom.uasset) deals 5 damage per stack every 20 ticks. Maximum two stacks. | 80 ticks (4 s) |
| [FrostBolt](../Content/Abilities/FrostBolt.uasset) | Soldier → enemy mobile unit | [Chill](../Content/StatusEffects/Chill.uasset) halves movement speed. | 40 ticks (2 s) |
| [Safeguard](../Content/Abilities/Safeguard.uasset) | Worker → friendly mobile unit | [Sanctuary](../Content/StatusEffects/Sanctuary.uasset) prevents 50% of incoming damage and heals 10 HP every 20 ticks. | 60 ticks (3 s) |
| [Purify](../Content/Abilities/Purify.uasset) | Worker → friendly mobile unit | Removes all harmful statuses. Fails without charge if there are none. | Immediate on cast completion |

All four examples take one tick to cast, cost 10 Energy and have a five-tick cooldown. Soldiers have a range of 4,200 cm and workers 1,200 cm. Existing ownership, range, interruption and refund rules apply. Use one idle caster.

## Manual controls

- Enter `RTSSelect 4`, `RTSAbilities`, then `RTSCast VenomDart 12`. Use `RTSStatus 12` for each effect's ID, stacks, absolute expiration tick, speed percentage and protection contribution. Use `RTSHealth 12` for current HP. The selected-unit panel shows the first effect with its stack count and the number of additional effects.
- Recast after five ticks. A second dose adds a stack. A third refreshes the duration at the cap. Enter `RTSCast FrostBolt 12` to apply a separate slow.
- For a controlled timing check, pause with `RTSPause`, cast, then enter `RTSStep`. Inspect the result and resume with `RTSResume`. Pausing freezes pulses, cooldowns and expiry.
- For a live cleanse test, run `bash play.sh host-strategy StatusTrials` and join from another process with `bash play.sh join`. East selects 12 and casts VenomDart at 4. West selects worker 2 and casts Safeguard followed by Purify at 4 before Venom expires. Both players should see Sanctuary remain and Venom disappear.

## Timing and stacking

The server keeps one record per target and case-insensitive effect ID. Reapplications from any caster share the stack count and expiration. An effect with a cap of one refreshes without multiplying its strength. Refreshing never delays the next pulse. Different IDs coexist, up to 16 per unit. A target keeps its effects if the original caster dies.

At the beginning of each simulation tick, expired effects leave first. Remaining pulses resolve in entity ID order, then effect ID order. The first pulse occurs one interval after application. There is no pulse on the expiration tick. A single Venom dose hits at offsets 20, 40 and 60. In the script the second and third doses land at offsets 5 and 10. Two stacks then hit at 20, 40, 60 and 80, dealing 40 total damage before expiration at 90.

Speed percentages add across stacks and apply to the current researched speed. Modified speeds round down with a minimum of 1 cm/s. `RTSAttributes 5` reports player-wide type values. Temporary effects belong to individual units. Protection percentages add up to 100%. The prevented amount rounds down. Fully prevented hits do not interrupt casting. Other damage uses the normal hit and passive ability rules. Healing cannot exceed maximum HP. Death, removal and match end clear affected records. Newly trained units start without temporary effects.

## Author a status

1. Create an **RTS Status Effect Definition** Data Asset under **Content → StatusEffects**. Use schema 1, a unique [identifier](Factions.md#author-a-faction), positive Duration Ticks and 1–32 Max Stacks.
2. For harmful effects, enable Harmful, use nonpositive Health Per Pulse and Speed Percent, and leave Protection Percent at zero. For beneficial effects use nonnegative values. Set at least one nonzero effect. Speed Percent ranges from −100 to 1,000 and Protection Percent from 0 to 100.
3. For periodic effects use a nonzero signed Health Per Pulse between −1,000,000 and 1,000,000 and a positive Pulse Interval shorter than the duration. For continuous modifiers alone set both pulse fields to zero.
4. Create an [ability](Abilities.md#author-an-ability) with effect ApplyStatus, Amount 0 and the matching Status Id. Harmful effects target enemies and beneficial effects target friendly units. For Cleanse use Amount 0 and an empty Status Id. Keep Status Id empty for other effect types.
5. Set the caster, price, range, cast and cooldown ticks. Reference the ability in the faction's Abilities array. Save, run `RTSFactionValidate Alchemists` or substitute your faction ID, and launch a new game.

Editor automation `RTS.Foundation.StatusEffects` with `-RTSCreateStatusExamples` creates missing examples and preserves existing packages.
