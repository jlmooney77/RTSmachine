# Phase 3.5 — Unit production

[Construction](Construction.md) · [Economy](Economy.md) · [Controls](Controls.md) · [Testing](Testing.md)

## Try it

Start a fresh Development game on Entry with default rules. Wait for the starter vehicle, open the console with the tilde key and run **one** example. Close the console to watch. Filter the Output Log by `LogRTS`.

| Command | What to watch |
| --- | --- |
| [RTSRun Produce](../Scripts/Produce.rts) | Worker #2 delivers 125 Metal. Factory #5 queues two soldiers and cancels order 2. Soldier #6 travels to (500, -600, 0). Expect 325 Metal and 150 Energy available, with nothing held. |
| [RTSRun BlockedExit](../Scripts/BlockedExit.rts) | Vehicle #3 blocks factory #2 for five ticks after training finishes. The log shows 40/40 and blocked=1. Removing #3 releases soldier #4 at (-320, -600, 0). Expect 200 Metal and 150 Energy, with nothing held. |

These fixtures spawn a free factory to isolate unit costs. To use a constructed one, run [RTSRun Factory](../Scripts/Factory.rts) in a fresh game. After construction you have 25 Metal and 50 Energy. Deliver at least 275 more Metal and 50 more Energy before training a soldier. Each full Metal deposit yields 125 and each Energy deposit yields 32. Use [worker delivery](Delivery.md) to gather from three new Metal deposits and two Energy deposits.

## Operate a factory

1. Select one completed factory you own. Use `RTSSelect 5` if the factory's **entity ID** is 5. Type key 4 identifies the factory design.
2. Right-click open ground on the camera focus plane or enter `RTSRally 500 -600 0`. This sets the destination for future deployments. `RTSClearRally` leaves new units at the exit.
3. Press **P** in the viewport or enter `RTSProduce` once per soldier. `RTSProduction` lists the selected factory's order IDs in queue order, progress, blocked flag and rally coordinates. `RTSResources` shows the balance.
4. To cancel, use an ID from that list, for example `RTSCancelProduction 2`. IDs are unique across factories for this match. The number is independent of the queue position and the resulting unit ID.
5. The simulation must advance for changes to take effect. If paused, use `RTSStep` on the host for a single tick or `RTSResume` for continuous play.

## Timing and spending

The server processes orders in submission order. The native factory trains type 5 for 300 Metal and 100 Energy. Each factory holds up to five orders including the active one. Only the front order gains work, starting on the acceptance tick if idle. Training takes 40 ticks (two seconds at 20 Hz). A factory can deploy at most one soldier per tick.

Every accepted order reserves the entire price. Cancellation refunds that order in full even when blocked. Removing a factory refunds all undelivered orders. Cancelling a waiting order preserves active work. Cancelling the front order lets the next one start from zero. Repeating a cancellation returns UnknownOrder. `RTSRefund 5` only releases a separate trade reservation. Successful deployment consumes the hold exactly once.

## Exit and rally rules

The exit is on the world +X side at the factory's altitude. Its offset in centimeters is the half width plus the larger of 160 and navigation clearance, plus 40. The default offset is 380. An exit outside the world or the product's altitude range rejects the order before payment.

At deployment, the server checks the exit against navigation obstacles and nearby entities, including construction sites. The horizontal clearance square extends at least 150 cm from the exit (160 by default). A blocked order stays at full progress and retries every tick. Factories resolve simultaneous attempts in entity ID order. Without a rally, move the previous unit away to make room.

The server validates a rally when set and replans from the exit when deploying. An invalid replacement leaves the previous rally intact. If construction cuts off the destination, change or clear the rally. A unit already deployed keeps its own route. Use [movement commands](Movement.md) to redirect it.

For custom rules, give a stationary producer a positive `ProductionTicks` value and a `ProductKey` referencing a priced mobile type. [Snapshots](Snapshots.md) carry public factory state. Only the owner receives balance updates.
