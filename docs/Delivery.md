# Phase 3.3 — Storage and delivery

[Harvesting](Harvesting.md) · [Economy](Economy.md) · [Controls](Controls.md) · [Testing](Testing.md)

## Watch a worker deliver three loads

Start a fresh Development match with the default rules. Wait for starter #1, open the console with **~**, run `RTSRun Delivery` and close the console. The [Delivery example](../Scripts/Delivery.rts) creates worker #2, Metal deposit #3 and depot #4. It resumes the simulation automatically. At 20 Hz the script prints its final report after 7.5 seconds.

| After delivery | Metal credited | Available Metal | Metal left in deposit |
| --- | ---: | ---: | ---: |
| Start | 0 | 500 | 125 |
| First load | 50 | 550 | 75 |
| Second load | 50 | 600 | 25 |
| Last load | 25 | 625 | 0 |

The worker stops empty. Energy stays at 250. Run `RTSHarvest` to inspect the worker and depot, then `RTSResources` to check your balance. You can now try `RTSBuy 4`. At the default price, the reservation leaves 25 Metal and 50 Energy available. Use `RTSRefund 4` to release it. To [construct a factory](Construction.md) after refunding, select worker #2 and issue `RTSBuild 4 450 -600 0`.

## Deliver a single load

Run `RTSRun Unload` in a **new** default match. The [Unload example](../Scripts/Unload.rts) collects 32 Energy before creating a depot. Look for cargo 32 and a balance of 250 Energy in LogRTS. After delivery the worker is empty and the balance is 282. Both examples assume no other spawns or startup flags.

To do this yourself, run the following on the host in another fresh match. Enter one command per line.

```text
RTSRun Harvest
```

Wait for the worker to stop with 50 Metal. Then enter

```text
RTSSpawnAt 8 -400 450 0
RTSHarvest
RTSSelect 2
RTSDeliver 4
```

Wait one running tick after spawning. Use the live depot ID printed by `RTSHarvest` if it differs. You can also select the worker and right-click the depot. The balance reaches 550 Metal. A manual delivery ends at the depot. Issue `RTSGather 3` or right-click the deposit to resume automatic trips.

## How storage works

- **Ownership.** Deposits are shared sources. Depots accept loads only from workers owned by the same player. All of a player's depots use that player's [account limits](Economy.md). Adding depots gives more drop-off locations without increasing capacity. Held funds occupy space.
- **Automatic trips.** When a worker fills up or extracts the last units, it looks for an owned depot reachable under its altitude and navigation rules. The server chooses the shortest straight-line 3D distance among reachable depots, breaking ties by lowest entity ID. Without a suitable depot the worker stops loaded. Adding a depot later requires a new order.
- **Transfer.** The worker unloads on the simulation tick after arrival. Workers resolve in ascending ID order. Each credits only what fits and retains the remainder. A complete automatic unload starts another trip if the original deposit still has stock and the account still has space. The last partial load is delivered too.
- **Interruption.** Stop (**X**), a new move or teleport cancels the trip and preserves carried units. If the depot disappears before transfer, issue a new delivery order to another depot. Losing the original deposit during delivery still allows unloading. Removing the worker destroys its cargo. Previously credited balances survive depot removal.
- **Diagnostics.** The source ID identifies the deposit for the next return trip. The destination ID identifies the current depot. Both are zero when idle. A one-off delivery has source zero. A rejected replacement order leaves the existing order intact. Account totals are private. Cargo, target IDs and storage roles are public.

## Multiplayer and authored types

Launch the native authority with `-RTSWorkers -RTSDepots` for one worker and one owned depot per player. These optional flags change the starting entities and IDs. Spawn a deposit on the host, then have the remote player select their own worker and right-click that deposit. Use `RTSResources` in both windows to confirm only the worker owner receives the credit.

Type 8 is the native storage depot. To author a depot, enable **Stationary** and **Storage** on a [type asset](Capabilities.md), leave Deposit Key and Initial Stock at zero, and choose zero Lifetime Ticks for persistent storage. The existing match resource limits apply to every depot. The default starter and the [single-load example](Harvesting.md) remain unchanged.
