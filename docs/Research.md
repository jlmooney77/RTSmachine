# Phase 6.1 — Technology trees and research

[Phase 6](Phase6.md) · [Factions](Factions.md) · [Acceptance checklist](Testing.md#phase-61-research)

For catalog-specific studies and conditional research access, see [RuleKit](Rules.md#research).

## Play ArmsRace

With UE_ROOT configured, run `bash build.sh` and then `bash play.sh strategy ArmsRace`. For a listen server use `bash play.sh host-strategy ArmsRace` and join from another process with `bash play.sh join`. Both seats use [Academy](../Content/Factions/Academy.uasset). In practice the east seat is passive.

On a fresh practice map open the console and enter `RTSRun ArmsRace`. The [script](../Scripts/ArmsRace.rts) checks a missing prerequisite, cancels a project, builds a factory, tries training too early, then completes both projects and trains one soldier. Expect one soldier and **50 Metal, 25 Energy** left. The script assumes the initial entity IDs and no intervening orders.

| Technology | Requires | Metal | Energy | Ticks at 20 Hz | Effect |
| --- | --- | ---: | ---: | ---: | --- |
| [Metallurgy](../Content/Technologies/Metallurgy.uasset) | None | 50 | 25 | 40 (2 s) | Enables Armaments |
| [Armaments](../Content/Technologies/Armaments.uasset) | Metallurgy | 100 | 50 | 60 (3 s) | Unlocks soldier, unit 5 |

## Research manually

1. On a new map enter `RTSTechTree`. Each row shows state, completed ticks, price, prerequisite IDs and unlocked unit keys. Available means prerequisites are met. The server checks funds and the active project when processing an order.
2. Enter `RTSResearch Metallurgy`. No selection is needed. Wait for completion, then enter `RTSResearch Armaments`. Use `RTSTechTree` again to see progress. IDs are case-insensitive.
3. Use `RTSCancelResearch` during either project to recover its full cost. A restart begins at zero. Completed technologies last for the match and cannot be refunded.
4. To build a factory on West, select worker 2 with `RTSSelect 2`, enter `RTSBuild 4 -600 -1150 0` and wait for completion. Move the builder away from the exit with `RTSMove -1250 -1150 0`. Select the finished factory and enter `RTSProduce`. The factory costs 600 Metal and 200 Energy. Training costs 300 Metal and 100 Energy.

Each commander has one research slot. A project holds funds immediately when the next simulation tick accepts the request. Duplicate, unknown, unaffordable, busy and premature requests spend nothing. Pausing freezes the clock and queued orders. A paused step processes the queue and counts as one tick. Unlocks take effect for orders processed on the following tick. Defeat or match end refunds unfinished work. Both players can research independently. Progress and receipts are private to the owner.

## Author a tree

1. In the Content Browser create **RTS Technology Definition** Data Assets under **Content → Technologies**. Use schema 1 and unique IDs with an ASCII letter followed by up to 63 ASCII letters, digits or underscores.
2. Set a positive Research Ticks value and at least one positive price. Both Metal and Energy must fit storage limits. Enter prerequisite IDs in any order. All are required. Missing, duplicate and circular dependencies invalidate the catalog.
3. Set Unlock Units to the product keys gated by the technology. An empty list is valid for an intermediate discovery. Each gated unit must be trainable by the faction, absent from its starters and gated by only one technology. For multiple requirements, put the prerequisite IDs on that final technology.
4. In the faction's Technologies list include every selected ID and all its prerequisites. Keep each gated product in Units and Production. The static catalog command `RTSFactionUnits Academy` lists potential products. Use `RTSTechTree` to see current progress.
5. Duplicate [ArmsRace](../Content/Strategies/ArmsRace.uasset), choose a unique strategy ID and assign both factions. Save, run `RTSFactionValidate Academy` or substitute the new faction ID, then launch a fresh game.

An empty technology list leaves the existing permissions intact. Headquarters presets are opt-in. Technologies can also grant [attribute upgrades](Upgrades.md) through the Upgrades list. Missions, campaign saves and the graphical tree editor are outside this milestone.

## Verification

Run `bash check.sh` for the model and `bash regression.sh selftest` for the runner. The quick suite covers saved assets and standalone research. The full suite includes a two-process client request. For a cooked build use [the archive procedure](CampaignIntegration.md#regression-coverage) with `research` as the argument to packaged.py. Editor automation `RTS.Foundation.Research` with `-RTSCreateResearchExamples` creates missing examples without replacing existing assets.
