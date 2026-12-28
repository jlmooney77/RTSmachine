# Phase 6.15 — Strategy integration and balancing

[Strategy authoring](StrategyAuthoring.md) · [Strategic AI](StrategicAI.md) · [Victory rules](GameModes.md) · [Acceptance checks](Testing.md#phase-615-strategy-integration-and-balancing)

## Play the same opening under two rules

Choose a strategy in the standalone browser with F6 or Xbox View, or run one of these commands from the repository root with UE_ROOT set.

| Strategy | Command | West's priority |
| --- | --- | --- |
| [SummitRush](../Content/Strategies/SummitRush.uasset) | `bash play.sh strategy SummitRush` | Send a worker into Ridge early. Contest the hill to reset the opponent's hold. |
| [SummitSiege](../Content/Strategies/SummitSiege.uasset) | `bash play.sh strategy SummitSiege` | Use the income to train soldiers and protect your headquarters. |

Both sides start as Academy with three workers, 1,100 Metal, 400 Energy, a depot and a headquarters. East runs Marshal under fog. It pays for Metallurgy, Armaments, a factory, an outpost and two soldiers. Use `host-strategy` instead of `strategy` for a listen host. Additional connections observe because East belongs to the AI.

Ridge spans X ±900, Y ±600 and Z ±100 cm. Capture takes 40 consecutive ticks. The owner earns 25 Metal every 40 eligible ticks. SummitRush requires 100 consecutive scoring ticks or destruction of the enemy headquarters. Only headquarters destruction wins SummitSiege. Both modes use the same territory and existing AI profile.

## Compare openings

In a Development game open the console and run each command separately. Read the Output Log or the game log under Saved/Logs.

```text
RTSBalance SummitRush
RTSBalance SummitSiege
```

Each command loads a fresh validated deployment, simulates an idle West against a strategic East AI synchronously for up to 1,400 ticks and discards the model. It can briefly stall the local frame. It issues no orders to the running game. Strategies without a strategic AI are rejected. A timeout means the simulation reached its limit without a result. The command is unavailable in Shipping builds.

| Milestone at 20 ticks/s | SummitRush | SummitSiege |
| --- | ---: | ---: |
| First East territory capture | 97 | 97 |
| Research plan complete | 101 | 101 |
| First assault launched | 301 | 301 |
| East victory | 341 (17.05 s) | 704 (35.20 s) |
| Final hold progress | 100 | 0 |
| Peak live entities | 20 | 20 |

Zero for a milestone means it was never reached. Training counts accepted orders. Both openings have two training orders and zero rejected AI orders. To follow the live opening, enter `RTSRun SummitOpening` at the start of a fresh example. The [script](../Scripts/SummitOpening.rts) resumes play, samples the territory and AI, and leaves the match running. Player intervention can change every result.

The tuning target was to let Marshal launch before a hill win while preserving time for a West response. With all other settings fixed, Y ±400 produced a headquarters win in both runs. Y ±800 ended the hill game at tick 178 before the assault. Y ±600 gives the two rules distinct endings and retains the same early spending and assault timing. These are idle-opponent baselines. The portable response test orders West worker 4 to (0, −500, 0) immediately after tick one. This delays East capture to tick 393 and the hill loss to tick 492, buying 7.55 seconds. One worker alone cannot hold the hill indefinitely. Assess competitive fairness separately with active players.

To tune a copy, duplicate either asset in [RTS Strategy Authoring](StrategyAuthoring.md), change one field, validate and save. Compare the new ID with the original using RTSBalance, then play it. Repackage after saving. To regenerate missing examples run `RTS.Foundation.StrategyIntegration` with `-RTSCreateIntegrationStrategies` in the editor.

## Measure simulation cost

Run `bash check.sh` to build the portable model tests. The integration fixture adds idle West vehicles outside the battle after tick one and measures the remaining steps, including processing the spawn orders and sampling the report. The initial population below includes those queued vehicles. The first tick and setup are excluded. Every size must preserve the milestones and result. Timing is diagnostic.

| Initial / peak entities | SummitRush µs/step | SummitSiege µs/step |
| --- | ---: | ---: |
| 16 / 20 | 82.76 | 87.34 |
| 64 / 68 | 291.57 | 282.39 |
| 256 / 260 | 1111.48 | 1126.47 |

Windows MSYS GCC 16.2.0, default check.sh flags, median of three consecutive runs of .build/model.exe during development. This measures one model including fog, economy and combat. Extra vehicles remain stationary. Rendering, network replication and large moving armies need separate measurements. See the [multiplayer performance baseline](Performance.md).
