# Phase 3.2 — Resource harvesting

[Controls](Controls.md) · [Economy](Economy.md) · [Gameplay plan](Phase3.md) · [Tests](Testing.md)

## Try one load

Start a fresh default Development match in PIE or standalone. Wait for the starter vehicle at the origin. Open the console with **~**, enter `RTSRun Harvest` and close the console. The [example](../Scripts/Harvest.rts) spawns worker #2 and Metal deposit #3, issues an order and resumes the simulation. After about three seconds at 20 Hz, look for these values in the Output Log under LogRTS.

```text
Worker #2 resource=1 cargo=50 source=0
Deposit #3 resource=1 remaining=75
```

Source and destination zero mean the worker has finished. The 50 Metal is still on the worker. `RTSResources` should show the original 500 Metal and 250 Energy. This example has no depot. Try [delivery and return trips](Delivery.md) in a separate match. Start a fresh match before replaying the example because it assumes the first three IDs.

## Give the order yourself

In a separate fresh match, run these commands on the host.

```text
RTSPause
RTSSpawnAt 3 -500 450 0
RTSSpawnAt 7 450 450 0
RTSStep
RTSSelect 2
RTSGather 3
RTSResume
```

You can also select the worker with a left click and right-click the deposit instead of entering the select and gather commands. While paused, orders wait for a step or resume. Use `RTSHarvest` on either player to inspect the visible deposits, loaded workers and selected entities. Stock labels appear above deposits and cargo appears below loaded workers. Toggle world labels with `RTSLabels`. The Energy deposit has 32 units. Six transfers of five and a final transfer of two leave the worker carrying 32 Energy and the deposit empty. A depleted deposit remains visible.

| Native type key | Role | Resource | Initial quantity |
| --- | --- | --- | ---: |
| 3 | Worker | One resource at a time | 0 of 50 |
| 6 | Metal deposit | R1 | 125 |
| 7 | Energy deposit | R2 | 32 |

Type keys choose what to spawn. Gather orders take a live **entity ID**. The default starter vehicle cannot harvest. For a native match with workers as starters, launch the authority with `-RTSWorkers`. Custom matches use the first configured type.

## Rules and interruption

- Each worker must belong to the issuer and have Gather capability. A deposit is shared even when another player spawned it. Only its owner can remove it.
- The server plans a 3D path to the stationary deposit and stops up to 250 cm short on the final clear segment. The deposit must satisfy the worker's altitude rules. Extraction starts on the tick after arrival.
- Each tick transfers the smallest of gather rate, free capacity and remaining stock. Workers competing for the last units resolve in ascending worker ID order. Full workers and workers with a final partial load automatically [deliver](Delivery.md) if they have accessible storage. Without storage they stop loaded. Removing the source during extraction stops the order.
- Stop (**X**), an accepted move, an appended move or teleport cancels extraction and preserves cargo. An appended move retains the approach waypoints. An invalid replacement leaves the current order intact. A partial load accepts only the same resource. Removing or expiring a worker destroys its cargo without a refund or account credit.
- Every client receives remaining stock, cargo resource and quantity, and active source and destination IDs in the [snapshot](Snapshots.md). Account balances remain private. Clients submit IDs. Authority computes paths and amounts.

## Configure a deposit

Create a stationary [entity definition](Capabilities.md) with a positive Deposit Key matching a resource in the match and a positive Initial Stock. Zero in both fields disables extraction from that type. Set Lifetime Ticks to zero for a permanent deposit. Set worker Cargo Capacity and Gather Rate together on a mobile type. Values are whole units per worker and whole units per simulation tick. Invalid combinations or unknown resource keys fail match initialization.
