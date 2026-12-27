# Phase 6.2 — Attributes, modifiers and upgrades

[Phase 6](Phase6.md) · [Research](Research.md) · [Factions](Factions.md) · [Acceptance checklist](Testing.md#phase-62-upgrades)

## Play FieldTrials

Set `UE_ROOT`, build with `bash build.sh` and launch `bash play.sh strategy FieldTrials`. With a Development archive, set `RTS_ARCHIVE` to its root instead. Both sides use [Vanguard](../Content/Factions/Vanguard.uasset) with two workers, one soldier, 1100 Metal and 400 Energy. East stays passive in practice.

On a fresh practice map enter **`RTSRun FieldTrials`** in the console. The [script](../Scripts/FieldTrials.rts) demonstrates a denied early activation, researches two upgrades, builds a factory, trains a soldier and removes and restores one upgrade. It assumes the original entity IDs and no intervening orders.

| Active soldier upgrades | Maximum HP | Damage per hit | Speed (cm/s) |
| --- | ---: | ---: | ---: |
| None | 150 | 15 | 500 |
| SteelKit | 180 | 20 | 500 |
| SteelKit and FieldTraining | 216 | 25 | 550 |
| FieldTraining alone | 180 | 18 | 550 |

## Try the commands manually

1. Start a fresh FieldTrials match. Enter `RTSTechTree` to see technology and upgrade IDs. Use `RTSAttributes 5` for your soldier **type** and `RTSHealth 4` for West's starting soldier **entity**.
2. Enter `RTSResearch Tempering`. After 40 simulation ticks, [Tempering](../Content/Technologies/Tempering.uasset) spends 50 Metal and 25 Energy and activates [SteelKit](../Content/Upgrades/SteelKit.uasset). It adds 30 maximum HP and 5 damage.
3. Enter `RTSResearch Drill`. After another 40 ticks, [Drill](../Content/Technologies/Drill.uasset) spends 100 Metal and 50 Energy and activates [FieldTraining](../Content/Upgrades/FieldTraining.uasset). It adds 20% maximum HP, 25% damage and 10% speed.
4. Enter `RTSDisableUpgrade SteelKit`, wait one simulation tick and inspect `RTSAttributes 5`. Only FieldTraining remains active. Use `RTSEnableUpgrade SteelKit` to restore the original stack. Removing an effect keeps the research completed. Neither command changes your balance or training permissions.

The server uses your controller's player ID. Each player owns a separate set of upgrades, even when both use the same faction. A locked or unknown upgrade cannot be enabled. A repeated activation never stacks a second copy. In a paused game use `RTSStep` after an order. A research completion applies at the end of its final tick. The simulation uses the new values for subsequent movement, combat, gathering and construction.

## How stacking works

For each unit type and attribute, add all flat values to the original base, then multiply once by one plus the sum of percentage points divided by 100. Round down once and clamp a modified result to 1 through 1,000,000. A zero net adjustment leaves the original base unchanged. For example, (15 + 5) × 1.25 gives 25 damage. With only the percentage bonus, 15 × 1.25 rounds down to 18. The calculation always starts from the base definition, so order and repeated toggles cannot accumulate rounding errors.

**Health is separate from maximum health.** Raising the limit preserves existing HP. New soldiers start at the upgraded maximum. Lowering the limit trims excess HP. Restoring the upgrade does not recover that HP. The new maximum is sent in the normal entity snapshot, including for stationary soldiers. Attribute queries and research receipts go to the requesting player.

## Author an upgrade

1. Duplicate an example in **Content → Upgrades** or create an **RTS Upgrade Definition** Data Asset there. Set schema 1, a unique ID and a permanent mobile unit key. IDs follow the [faction naming rules](Factions.md#author-a-faction).
2. Add one or more modifiers. Each attribute appears at most once per asset. Set Flat from −1,000,000 to 1,000,000 and Percent from −100 to 1,000. At least one value must be nonzero per row. Enter 20 for 20%.
3. Select MaxHealth or Speed for any supported mobile unit. Damage requires an existing attack. GatherRate and BuildRate require the corresponding worker capability. Modifiers cannot create new capabilities.
4. Add the upgrade ID to a technology's **Upgrades** array. Include the technology and prerequisites in the faction's **Technologies** list. Include the target key in **Units**. Within a faction, each upgrade must have a single grant source. Multiple different upgrades can affect the same attribute.
5. Save the assets. Run `RTSFactionValidate Vanguard` with your faction ID, then start a new game using a strategy such as [FieldTrials](../Content/Strategies/FieldTrials.uasset). Invalid definitions reject opted-in games before deployment.

Upgrades last for the current match. Timed effects, campaign carryover and graphical upgrade controls are outside this milestone. The editor test `RTS.Foundation.Upgrades` with `-RTSCreateUpgradeExamples` restores missing example assets and preserves existing ones.
