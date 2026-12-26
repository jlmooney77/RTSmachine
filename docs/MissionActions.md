# Mission actions

[Triggers](MissionTriggers.md) · [Regions](MissionRegions.md) · [Economy](Economy.md) · [Testing](Testing.md)

A [trigger](MissionTriggers.md) can dispatch reinforcements, issue orders, adjust one player's resources and send that player a message. The server commits all changes in the list together. A failed action leaves the list's earlier changes unapplied.

## Dispatch an escort

After [building the editor](Missions.md), launch `bash play.sh mission ReliefColumn`. Enter `RTSRun ReliefColumn` in the Development console, then close the console to watch. The [script](../Scripts/ReliefColumn.rts) moves West's scout through Checkpoint and crosses again to test the guard.

The first entry awards 100 Metal and sends two soldiers to (400, 400, 0) and (400, 1000, 0) cm via an intermediate waypoint. A five-second banner announces the escort. After the script completes, enter the following commands individually.

```
RTSGroups
RTSTrigger Dispatch
RTSVariable Sent
RTSResources
```

Expect Escort members #2 and #3, one successful fire, one skipped condition, Sent true, 600 Metal and 250 Energy. The soldiers belong to West and accept normal player orders. To try the crossing manually on a fresh launch, enter `RTSSelect 1` and `RTSMove 300 0 0` while the clock runs.

## Recover from a blocked spawn

Launch `bash play.sh mission BlockedPass`. The second vehicle occupies the second soldier's position. Enter each line separately.

```
RTSPause
RTSTeleport 1 300 0 0
RTSStep
RTSGroups
RTSVariable Sent
RTSResources
```

Expect no escort, Sent false and 500 Metal. The server log contains `action-3-spawn-blocked`. The first soldier never becomes visible and no success notice is sent. Moving the obstruction alone does not repeat the event. Clear it and cross again.

```
RTSTeleport 2 -1200 1000 0
RTSTeleport 1 0 0 0
RTSStep
RTSTeleport 1 300 0 0
RTSStep
RTSGroups
RTSTrigger Dispatch
RTSResume
```

Expect #3 and #4, one recorded failure and one successful dispatch. The IDs show that the rejected wave consumed no IDs. Dispatch uses a repeating trigger with a `Sent Equal false` condition. It sets Sent true only on success. Use this pattern for retryable events because a one-shot consumes its attempt on failure.

## Call for help across two players

Run `bash play.sh host-mission AlliedRelief` in one terminal and `bash play.sh join` in another. After both players join, enter `RTSRun AlliedRelief` on West's host console. The [host script](../Scripts/AlliedRelief.rts) moves West's scout into Checkpoint. On East check the notice, the 600 Metal balance and ownership of both soldiers. West retains 500 Metal. The host can inspect `RTSGroups` and `RTSPosition 3`. Only the recipient receives the notification and updated balance.

## Author a group and actions

Duplicate ReliefColumn under **Content → Missions**, assign a unique Mission Id and keep Schema Version 2. Expand **Groups**. Each group has an Id, a Slot Id and an ordered Members array. Provide a mobile Type Key and an absolute world Position in centimeters for each member. The slot determines ownership. A definition supports up to 32 groups of 1–16 members each. Use distinct IDs that do not collide with slots or roster entities. Positions must fit the map and type altitude limits. Separate members by more than the larger of 150 cm and the navigation clearance along at least one axis.

Open **Triggers → Dispatch → Actions**. Configure the fields shown below. Leave unused fields at their defaults.

| Operation | Target | Other fields |
| --- | --- | --- |
| SpawnGroup | Group ID | Spawn every member at its authored position. No purchase cost is applied automatically. |
| Move | Group or named roster entity | Destination replaces the route. |
| QueueMove | Group or named roster entity | Destination appends a waypoint, or starts a route if idle. |
| Stop | Group or named roster entity | Cancel current movement using the normal simulation stop order. |
| AdjustResource | Slot ID | Resource Key and a signed, nonzero integer in Value. Use 1 for Metal or 2 for Energy in the default catalog. |
| Attack | Named roster attacker | Value names a starter or additional entity belonging to a different slot. |
| Notify | Slot ID | Value contains a single line of text, up to 160 UTF-8 bytes. |

The first member defines the destination anchor. Other members keep their authored offsets at each waypoint. Each unit navigates independently. Dead members are skipped. The group can spawn again once all previous members are gone. `RTSGroups` lists surviving members in authored order.

## Script an attack

In [Hold the Line](MissionIntegration.md#hold-the-line), Assault orders RaiderA and RaiderB to attack CommandPost. Target identifies the attacker and Value identifies its victim. Both names must resolve to roster entities. Groups cannot be used here. Validation rejects friendly fire, resource deposits and attackers without attack capability. A missing combatant or rejected order rolls back the list. An authored attack may direct a passive seat without granting it player input or a victory slot.

## Timing and failure handling

- Spawn and balance changes commit on the trigger tick. Movement starts on the next simulation step. New region membership appears immediately. Crossings caused by actions reach triggers on the following tick to prevent recursive dispatch.
- A blocked point rejects the entire group. Check navigation barriers, buildings and nearby units. The runtime does not search for substitute locations.
- A debit can use only available resources. Credits respect storage caps and existing reservations. Resource adjustments do not count as deliveries. Put a debit in the same list as a spawn to charge only for a successful wave.
- Notifications go to the assigned controller. The latest banner replaces the previous one. All notices are logged on the recipient. A passive slot has no player screen.
- Up to 16 gameplay lists may be attempted per tick within the [trigger limits](MissionTriggers.md). Excess attempts report `gameplay-limit`. Other results include `group-active`, `spawn-blocked`, `no-live-target`, `order-rejected` and `balance-rejected`. Look for `Mission trigger` in the server log and inspect `RTSTrigger ID` for totals.
