# Phase 3.6 — Health and damage

[Controls](Controls.md) · [Type definitions](Capabilities.md) · [Multiplayer](Multiplayer.md) · [Testing](Testing.md)

## Try it

Start a fresh Development game on Entry with default rules. Wait for the starter vehicle. Open the console with the tilde key and run one of the examples below. Watch the Output Log filtered by `LogRTS`. The examples step while paused and resume at the end. Each needs a fresh match.

| Command | Expected result |
| --- | --- |
| [RTSRun Health](../Scripts/Health.rts) | Vehicle #1 goes from 100 HP to 65, then 75 and 100. A further heal reports FullHealth. Damage of zero is rejected. A lethal hit removes the vehicle and the following heal reports Missing. |
| [RTSRun FactoryLoss](../Scripts/FactoryLoss.rts) | Factory #2 starts training, survives at 1/600 HP, then dies. Its order refunds once. After 45 more ticks only the starter remains, with 500 Metal, 250 Energy and nothing held. |

## Inspect damage one step at a time

In another fresh game run these commands on the host, one line at a time. Select the vehicle and save it in control group 1 before the final hit to check selection cleanup.

```text
RTSPause
RTSHealth 1
RTSDamage 1 35
RTSStep
RTSHealth 1
RTSHeal 1 10
RTSStep
RTSHealth 1
RTSDamage 1 75
RTSStep
RTSRecallGroup 1
RTSHealth 1
RTSResume
```

Expect 100/100, 65/100, 75/100 and finally a missing target. If labels are hidden, toggle `RTSLabels`. The HUD displays current and maximum HP. `RTSHealth` reads local state, so a remote client may briefly see the previous snapshot.

## Authority and timing

Only the local Development host can issue `RTSDamage id amount` and `RTSHeal id amount`. These diagnostics can affect any owner's entities. A remote player can inspect HP but cannot apply a hit or heal. Attack targeting, range and cooldowns belong to [Phase 3.7](Phase3.md).

Use positive integer entity IDs and amounts. The server processes health changes in the same queue as ordinary commands, in submission order after expiry and before construction, production, harvesting and movement. A paused match needs a step or resume. Healing saturates at the type's maximum. Damage at or above remaining HP kills immediately. Later commands cannot revive that ID.

## What survives destruction

- Every entity starts at its type's maximum, including deposits, depots and unfinished sites. Completing a building preserves its ID and remaining HP. Produced soldiers start at 150/150.
- Nonlethal damage preserves orders. Lethal damage reports Killed, then normal removal or site cancellation handles cleanup. A dead worker loses its cargo. A destroyed deposit or depot interrupts dependent gathering or delivery under the [delivery rules](Delivery.md).
- Destroying an unfinished site or its builder releases the construction hold. Destroying a completed building frees its footprint without refunding its construction price.
- A destroyed factory refunds all undelivered orders, including a blocked one. Soldiers already deployed remain in play.
- Selection, control groups, routes and visuals lose the dead ID. [Snapshots](Snapshots.md) replicate current and maximum HP and remove dead entities.
