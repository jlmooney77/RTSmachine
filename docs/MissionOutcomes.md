# Phase 4.7 — Mission outcomes

An optional `Outcomes` array lets a schema 2 mission decide when play ends. The server publishes the selected rule ID, winner, participants, defeated players and tick through the [match snapshot](Outcome.md). Use public names for rule IDs. A rule can depend on a private variable, but everyone can see which rule won.

The [integrated scenarios](MissionIntegration.md) combine required objectives, survival, entity loss, deadlines and route progress.

## Reach the checkpoint

Run `bash play.sh mission FinalStand`. Move West's scout to (300, 0, 0) before `Deadline` expires. The checkpoint spans X 200–400, Y −100–100 and Z −100–100 cm. Time starts on deployment. At 20 ticks per second, the 601-tick countdown leaves about 30 seconds.

For a repeatable test, open the game console immediately and run `RTSRun FinalStand`. The [script](../Scripts/FinalStand.rts) pauses, teleports the scout, steps once and queries `RTSOutcome`. Look for `Victory` and `rule=Captured`. For a same-tick race, enter these commands individually on a fresh launch.

```text
RTSPause
RTSStartTimer Deadline 1
RTSTeleport 1 300 0 0
RTSStep
RTSOutcome
```

The server records the expiration and the Capture trigger sets Secured. Captured has priority 10 and beats Timeout at 0. Repeat without teleporting to see `Defeat` with `winner=none` and `rule=Timeout`. Restart the mission between runs.

## Check both players

In separate shells run `bash play.sh host-mission LastScout` and `bash play.sh join`. The host waits for East. On the client use `RTSRemove 2` to remove EastScout. Check `RTSOutcome` on each side. West sees Victory and East sees Defeat. Both should report EastLost, the same winner ID and the same end tick. Removing WestScout instead gives East the win. If both disappear on one tick, EastLost comes first at equal priority and West wins.

## Author a result

Duplicate [FinalStand](../Content/Missions/FinalStand.uasset) or [LastScout](../Content/Missions/LastScout.uasset) using the [definition guide](MissionDefinitions.md). Give the copy a unique mission ID. Disable headquarters mode and add up to 64 rules. Set a unique case-insensitive ID and a signed integer Priority on each. Higher numbers win. The earlier row breaks a tie. Each row uses one condition.

| When | Source ID | Value |
| --- | --- | --- |
| VariableEquals | [Variable](MissionVariables.md) | Literal of the declared type |
| TimerExpired | [Timer](MissionTimers.md) | Leave blank. Matches the expiration tick only. |
| ObjectiveCompleted or ObjectiveFailed | [Objective](MissionObjectives.md) | Leave blank. Matches the final phase. |
| AllRequiredCompleted or AnyRequiredFailed | Leave blank | Leave blank. Requires at least one nonoptional objective. |
| EntityLost | Starter or additional placement ID | Leave blank. Checks whether the original ID is gone. |

Use [triggers](MissionTriggers.md) to combine conditions or turn a region crossing into a variable change. Unknown references, invalid values, extra fields and duplicate rules fail validation before deployment.

- **Victory** requires one human Winner Slot. All other human participants lose.
- **Defeat** ends play for all human participants with no winner. Leave Winner Slot empty.
- **Draw** ends play without a winner or defeated participants. Leave Winner Slot empty.

For an objective-driven variant of SupplyLine, add `AnyRequiredFailed` → Defeat at priority 20 and `AllRequiredCompleted` → Victory at 10 with the human slot as winner. Optional objectives only affect explicit objective rules. For a timed draw, add a TimerExpired rule with Draw as the result.

## Lifecycle

1. Wait for every human seat. Deployment starts the match on tick 1. Passive slots and observers cannot win.
2. After each gameplay tick the server updates regions, objectives and timers, runs due and immediate trigger actions, then evaluates outcomes against that final state. Paused time alone has no effect.
3. The first tick with any match commits exactly one result. Pending delayed actions are cancelled. The economy, mission fields, simulation and end tick freeze. Remaining units stay visible. Further gameplay orders and manual steps cannot change the result.
4. With no rules, existing sandbox and headquarters behavior continues. With rules, loss of all units only ends play if an authored condition matches. Include a failure path to avoid an unwinnable running mission.

See [automated coverage](Regression.md) and [manual acceptance](Testing.md). The [mission panel](MissionView.md) reports FINISHED when play ends.
