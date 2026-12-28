# Phase 6.3 — Active and passive abilities

[Phase 6](Phase6.md) · [Factions](Factions.md) · [Testing](Testing.md#phase-63-abilities)

## Play AbilityTrials

Set `UE_ROOT`, build with `bash build.sh` and launch `bash play.sh strategy AbilityTrials`. Alternatively set `RTS_ARCHIVE` to the root of the new Development package. Both sides use [Wardens](../Content/Factions/Wardens.uasset), each with two workers, one soldier, 500 Metal and 250 Energy. In practice, East issues no orders but its passive still works.

On a fresh practice map after the bases deploy, enter **`RTSRun AbilityTrials`**. The [script](../Scripts/AbilityTrials.rts) exercises invalid targets, manual cancellation, cooldowns and both forms of healing. Look in the console log for East soldier 12 at 75/150 HP, West soldier 4 at 105/150 HP and West with 500 Metal and 190 Energy available. The script deliberately damages soldier 4 to demonstrate recovery.

| Ability | Caster and target | Effect | Energy | Range | Cast | Cooldown |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| [ArcShot](../Content/Abilities/ArcShot.uasset) | Soldier → enemy | 90 damage | 40 | 4200 cm | 20 ticks | 60 ticks |
| [Mend](../Content/Abilities/Mend.uasset) | Worker → wounded friendly | Restore up to 30 HP | 20 | 1200 cm | 10 ticks | 40 ticks |
| [SecondWind](../Content/Abilities/SecondWind.uasset) | Soldier → self, automatic | Restore up to 15 HP after surviving damage at or below 50% HP | 0 | Self | Immediate | 100 ticks |

## Use abilities manually

1. Start a fresh practice game and enter `RTSSelect 4`, then `RTSAbilities`. Each row reports the selected unit's effect, amount, range, prices, remaining/total cast ticks, remaining/total cooldown and passive threshold.
2. Enter `RTSCast ArcShot 12`. The number is the target entity ID. After one second at 20 Hz, inspect `RTSHealth 12`. The soldier takes 90 damage and immediately restores 15, leaving 75 HP. Another shot during cooldown costs nothing.
3. To test interruption, wait for cooldown, enter `RTSPause`, `RTSCast ArcShot 12`, `RTSStep` and `RTSAbilities`. Expect 19/20 ticks remaining. Enter `RTSCancelCast`, then `RTSStep` and `RTSResources`. The 40 Energy returns. Use `RTSResume` to continue.
4. To try Mend without waiting for an opponent, use the practice diagnostic `RTSDamage 4 90`. Select worker 2 with `RTSSelect 2`, enter `RTSCast Mend 4`, then check `RTSHealth 4` after half a second.

For multiplayer run `bash play.sh host-strategy AbilityTrials` and `bash play.sh join` in separate processes. West owns soldier 4, East owns soldier 12. Each player can inspect and cast only with owned units. Health changes appear on both peers. Receipts and balances are sent to the owner.

## Rules and timing

- Active casts require one idle mobile caster. Stop movement, attacks, gathering or construction first. One cast can be in progress per caster. Other units may cast independently.
- Targets must be live entities. Resource nodes and unfinished structures are excluded. Enemy damage requires a hostile target. Healing requires a wounded unit belonging to the caster or an [allied team](Diplomacy.md). With [fog of war](Visibility.md), targets must remain visible throughout casting. Range uses the 3D distance between entity centers. There is no automatic approach or line-of-sight check.
- Orders enter the simulation queue. The first accepted tick reserves the full cost and counts toward cast time. Pausing freezes the clock. Completion spends the hold and starts the cooldown for that unit and ability. Readiness returns on the completion tick plus the cooldown duration.
- Cancellation, damage to the caster, replacing the order with movement or work, losing the caster, a target failing validation or ending the match interrupts pending work. The hold is refunded without starting a cooldown. A rejected order leaves the existing cast intact.
- After ordinary combat and movement, casts resolve in ascending caster ID. A hit from an earlier caster can interrupt a later one. Passives check remaining health immediately after each nonlethal hit. Multiple eligible passives are considered in case-insensitive ID order. A passive cannot revive a destroyed unit.
- These effects use fixed amounts. Soldier weapon damage modifiers do not change ArcShot. For timed modifiers, periodic health changes and cleansing see [Status effects](StatusEffects.md).

## Author an ability

1. Duplicate an example in **Content → Abilities** or create an **RTS Ability Definition** Data Asset there. Set schema 1, a unique [identifier](Factions.md#author-a-faction), a permanent mobile unit key, positive cooldown ticks and a positive amount for damage or healing. For ApplyStatus and Cleanse set Amount to zero and follow the [status authoring guide](StatusEffects.md#author-a-status).
2. Choose EnemyDamage or FriendlyHeal for an active. Set positive Range Cm and Cast Ticks, nonnegative Metal and Energy within their storage limits, and zero Threshold Percent. Both prices may be zero.
3. For PassiveHeal set Threshold Percent from 1 through 100 and set range, cast ticks and prices to zero.
4. Add the ID once to the faction's Abilities list. Its caster key must appear in Units. Save and check the catalog with `RTSFactionValidate Wardens` or your faction ID. Missing IDs, duplicate references and invalid assets reject opted-in launches before deployment.
5. Assign the faction to a strategy such as [AbilityTrials](../Content/Strategies/AbilityTrials.uasset) and start a new match. Newly trained units of the matching type also receive the abilities. An empty list preserves the original gameplay.

The editor test `RTS.Foundation.Abilities` with `-RTSCreateAbilityExamples` restores missing examples without replacing existing assets.
