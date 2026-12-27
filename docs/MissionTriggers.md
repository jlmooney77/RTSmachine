# Mission triggers

The [authoring tab](MissionAuthoring.md) can add a Completed trigger that notifies the owner of the selected objective.

[Launch a mission](Missions.md) · [Variables](MissionVariables.md) · [Timers](MissionTimers.md) · [Regions](MissionRegions.md) · [Objectives](MissionObjectives.md)

A trigger listens for a named event, checks all its conditions and executes an ordered list of actions. The server owns the rules. A Development host can inspect results in the console and server log.

See [mission integration](MissionIntegration.md) for working examples of completion rewards, opening attacks and conditional region entry.

## Try SignalGate

After [building the editor](Missions.md), launch `bash play.sh mission SignalGate`. Open the console with the tilde key. Enter these commands individually in a fresh session.

```
RTSRun SignalGate
RTSTriggers
RTSVariable Score
```

Expect **12 points**. Arm sets Armed to true on deployment. The [script](../Scripts/SignalGate.rts) pauses, enters Gate, leaves and enters again. Visit adds a point on each entry. Bonus sees the first point, schedules ten more points for three ticks later and ignores the second entry. The last step pays the bonus. Visit shows two fires, Bonus one fire and no pending work. The simulation stays paused.

To see the delay, relaunch and enter each line below. The first query shows one pending action list. Pausing for real time leaves it pending. Three further steps fire Bonus and bring the score to 11 for this single visit.

```
RTSPause
RTSTeleport 1 50 0 0
RTSStep
RTSTrigger Bonus
RTSStep
RTSStep
RTSStep
RTSTrigger Bonus
RTSVariable Score
RTSResume
```

## Try PulseChain

Launch `bash play.sh mission PulseChain`. After one second of simulation, inspect `RTSTriggers`, `RTSTimer Pulse` and `RTSVariables`. Arm starts a repeating two-tick clock on deployment at tick 1. Count increments Score on ticks 3, 5 and 7. Finish sees the updated value on each expiration. It skips twice, then stops Pulse and sets Armed to false at Score 3. Moving Finish ahead of Count in a copy of the asset changes when the threshold is seen.

## Author a trigger

Duplicate SignalGate under **Content → Missions**, give it a unique Mission Id and keep Schema Version at 2. Open **Triggers** and edit Bonus. Change Delay Ticks to 5, save and launch your copy. The same script will leave Bonus pending for two more manual steps. To test startup validation, change its Source Id to a missing region. The rejection identifies the trigger and invalid source.

Use up to 64 triggers. An ID starts with an ASCII letter and contains up to 64 letters, digits or underscores. IDs are unique among triggers ignoring case. Source and target identifiers are also case-insensitive.

| Event | Source Id | When it occurs |
| --- | --- | --- |
| Start | Leave blank | Deployment tick, after all required players join |
| Enter or Exit | Region ID | Each crossing, including spawn entries and removal exits |
| Completed or Failed | Objective ID | Transition to the specified state, including failed prerequisites |
| Expired | Timer ID | Each expiration, including repeating timers |

### Conditions

Add zero to eight conditions. With no conditions the rule qualifies automatically. Every condition names a variable and a literal of its [declared kind](MissionVariables.md). Equal and NotEqual compare typed values. Name values preserve case. AtLeast and AtMost require Integer or Fixed. For example, Visit checks Armed Equal true and Bonus checks Score AtLeast 1. A false condition increments skipped and leaves a one-shot available for the next event.

### Actions

Add one to eight actions. Values are literal text. Validation rejects missing targets, incompatible values and unsupported operations before deployment.

| Operation | Target | Value |
| --- | --- | --- |
| Set | Any variable | New typed value |
| Add | Integer or Fixed variable | Signed delta |
| StartTimer | Timer | Positive duration in ticks. Restarts the timer and clears its fire count. |
| StopTimer | Timer | Leave blank. Stops the timer with zero ticks left. |
| ResetTimer | Timer | Leave blank. Restores the authored duration and stops. |

Actions run in listed order as a single transaction. An overflow discards every change in that list. Earlier successful rules remain committed. See [gameplay actions](MissionActions.md) to spawn reinforcements, move or stop units, adjust balances and notify a player. These share the same transaction with variable and timer operations.

## Order and limits

1. Each committed tick collects crossings, objective transitions and timer expirations. A timer started by an action first counts down on the next tick. Collected events survive a later change to their source.
2. Due action lists run first, ordered by due tick and then scheduling order. Deferred crossings from the previous tick’s gameplay actions come next. New events follow in this order — Start, region crossings in travel order, objective transitions in asset order and expirations in case-insensitive timer ID order.
3. For each event, matching triggers run in asset order. Immediate changes are visible to later conditions. Delay Ticks zero executes immediately. A positive delay schedules execution at the event tick plus that delay. Conditions are checked at scheduling time only.
4. Once reserves a trigger when a qualifying event is accepted, including while delayed work is pending. Execution failure consumes the attempt. Clearing Once allows independent activations, including overlapping delays. Match termination cancels pending lists and prevents new actions.

The scheduler allows 256 pending lists and up to 256 new rule evaluations per tick, in addition to due work. Actions cannot recursively dispatch more events in the same tick. Search the server log for `Mission trigger` to see the trigger ID, result, tick, due tick and source. Tick numbers are relative to mission launch.

| Diagnostic | Meaning |
| --- | --- |
| `RTSTriggers` or `RTSTrigger ID` | Successful fires, pending lists, skipped conditions, errors, mode and delay |
| `action-2-rejected` | The second action failed. Inspect arithmetic bounds and the action value. |
| `queue-full` | A delayed list was rejected. A one-shot remains available. |
| `tick-limit` | Evaluation stopped at this rule for this tick. Remaining events are dropped. |
| `cancelled` | A pending action was discarded at match end. |

Counters reset on relaunch. Trigger diagnostics are host-only. Runtime variable reports still use [field visibility](MissionVariables.md).
