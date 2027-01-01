# Phase 6.11 — AI framework

[Phase 6 roadmap](Phase6.md) · [Intelligence](Intelligence.md) · [Acceptance tests](Testing.md#phase-611-ai-framework)

For scenarios with custom entity types and resources, use [generalized AI](GeneralizedAI.md). The reference strategies below retain their original loadouts.

## Play against East

From the repository root, use `UE_ROOT` with a built UE 5.9 editor or set `RTS_ARCHIVE` to the root of a Development package. Launch a fresh game for each example. You control West. The AI starts automatically when both bases deploy. The console scripts are optional demonstrations.

| Launch | East profile | Console demonstration |
| --- | --- | --- |
| `bash play.sh strategy GuardPost` | [Sentinel](../Content/AI/Sentinel.uasset) guards (0, 900, 0) | [RTSRun GuardPost](../Scripts/GuardPost.rts) moves West soldier 4 into sight and withdraws after one hit. |
| `bash play.sh strategy RiverPatrol` | [Outrider](../Content/AI/Outrider.uasset) cycles between (−600, 650, 0) and (600, 650, 0) | [RTSRun RiverPatrol](../Scripts/RiverPatrol.rts) samples the patrol twice without sending West into range. |

To play manually, open **~** after deployment. Enter `RTSSelect 4` and then `RTSMove 0 450 0`. Follow the soldier with `RTSFocusSelection`. Withdraw with `RTSMove 0 -2050 0`. East can pursue while it sees a hostile. Approach from another direction to see how the patrol reacts. Headquarters destruction still determines victory.

## Read the results

Use `RTSAIStatus` on the local Development host. It reports the profile ID, planning cycles, accepted move and attack orders, rejections and the most recent decision tick. An attack order can produce multiple shots. The HUD displays the opposing profile name. An ordinary strategy without an AI profile reports `AI inactive`.

- **GuardPost** starts with one guard move. The script uses a host teleport for reproducible exposure. Check for one attack order and two readings of `Health #4 HP 135/150`.
- **RiverPatrol** issues one move toward the first post and then alternates between posts. With no contact, attacks stay at zero. Watch the move count rise.
- **Pause and step** with `RTSPause`, `RTSStep` and `RTSResume`. The examples decide every ten simulation ticks, starting on the deployment tick. At 20 Hz that is twice per simulation second.

## Author a profile

Create a data asset of class `URTSAIProfileDefinition` under `/Game/AI` or duplicate one of the examples. Assign a unique ID and reference it in **East AI Profile** on a strategy in `/Game/Strategies`. See [GuardPost](../Content/Strategies/GuardPost.uasset) and [RiverPatrol](../Content/Strategies/RiverPatrol.uasset). Leave the reference empty for the existing human or passive East behavior.

| Field | Accepted values |
| --- | --- |
| Schema Version | 1 |
| Profile Id | Case-insensitive, 1–64 ASCII letters, digits or underscores, starting with a letter |
| Decision Ticks | 1–1,200 simulation ticks |
| Orders Per Decision | 1–16 new orders across the seat per cycle |
| Engagement Cm | 1–100,000 cm in XYZ. The unit must also see the target through its seat's current sight. |
| Posts | 1–16 distinct XYZ destinations in centimeters. One post guards a point. Multiple posts form an ordered loop. |

For a tactical profile keep `AttackWaveSize` at zero. Enable visibility and choose an East faction with a starting soldier (type 5). Keep posts at least 1 cm apart, in bounds, outside padded obstacles and at the soldier's permitted altitude. For layered navigation use the configured flight height if soldiers fly. An unreachable route can still fail at execution. Inspect the rejection counter and check the map.

## Decision and network rules

1. The server finishes the tick, resolves combat and updates each seat's visibility.
2. The planner receives eligible owned soldiers and current visible hostile positions. Deposits, remembered contacts, hidden enemies, private foreign orders and balances are excluded.
3. An unengaged soldier picks the nearest hostile within the engagement distance. Equal distances favor the lower entity ID. Otherwise it moves toward its assigned post when idle. The planner rotates through soldiers to distribute the order budget.
4. The server queues ordinary move or attack orders for the next tick. Existing ownership, sight, diplomacy, combat and path checks apply. Orders that fail can be reconsidered on later cycles. Planning stops when the seat is defeated or the match ends.

In `bash play.sh host-strategy GuardPost`, the first human takes West. East is reserved for Sentinel. Later connections observe the public match facts, including the profile name. Observers receive no unit rows, sight maps or private planner counters. Use `bash play.sh join` to check locally.

For worker starts, paid production and coordinated attacks see [strategic AI](StrategicAI.md). The editor test `RTS.Foundation.AIFramework` can create missing examples with `-RTSCreateAIFrameworkExamples`.
