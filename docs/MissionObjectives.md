# Mission objectives

Use [RTS Mission Authoring](MissionAuthoring.md) to add a factory objective for a selected slot and edit the generated row.

[Run missions](Missions.md) · [Schema 2 rosters](MissionRosters.md) · [Regression suite](Regression.md)

## Play SupplyLine

After [building the editor target](Missions.md), run `bash play.sh mission SupplyLine`. You start with a worker, a Metal deposit and a depot. Use the tilde key to open the host Development console. Enter `RTSObjectives` to list the four goals. Use `RTSObjective Stockpile` to inspect just one.

| Goal | Requirement | Unlocks |
| --- | --- | --- |
| Stockpile | Deliver 100 Metal | Workshop |
| Workshop | Finish a factory | Recruit |
| Recruit | Produce one soldier | End of the required chain |
| Surplus | Deliver 125 Metal within 240 ticks | Optional bonus goal |

For an automated demonstration, enter `RTSRun SupplyLine` in a fresh mission. The [script](../Scripts/SupplyLine.rts) issues ordinary gameplay commands. Wait for “Script complete” and query `RTSObjectives` again. Stockpile, Workshop and Recruit should all be completed. Surplus can time out if you wait before issuing orders.

To play manually, start a fresh session. Enter each group separately, leaving the simulation running between groups.

1. Enter `RTSSelect 1` and `RTSGather 2`. Check `RTSObjective Stockpile` after each depot visit. The 800 starting Metal does not count. The factory and soldier cost 900 Metal and 300 Energy together, so the first 100 delivered Metal and initial 300 Energy cover the chain. Two full loads complete the goal. Let the worker make the final smaller delivery for Surplus.
2. When Workshop is active, enter `RTSBuild 4 450 -600 0` with the worker selected. Wait for `RTSObjective Workshop` to report completion.
3. Enter `RTSClearSelection`, `RTSSelect 4` and `RTSProduce`. After the soldier appears, enter `RTSObjective Recruit`. These IDs assume the original roster and no extra spawns.

## See a deadline fail

Run `bash play.sh mission RushOrder`. Leave the worker idle. At tick 241 Surplus fails independently. At tick 301 Stockpile fails and both downstream goals fail with reason `prerequisite`. Check `RTSObjectives`. At 20 Hz these deadlines are 12 and 15 simulation seconds after deployment. Pausing stops elapsed ticks. `RTSStep` while paused advances one tick.

Completion and failure are final for that launch. You can continue playing unless a [mission outcome rule](MissionOutcomes.md) ends the match. Host console queries and server logs include authoritative progress. [Triggers](MissionTriggers.md) can react to Completed and Failed transitions. Use AllRequiredCompleted to award victory. Set Visibility and Show Marker for the [player-facing panel](MissionView.md).

## Author a chain

Duplicate SupplyLine in **Content → Missions**. Change its Mission Id and keep Schema Version at 2. Edit the **Objectives** array, save, then launch the new ID. Up to 64 objectives are allowed. An empty array leaves existing missions unchanged.

| Field | Meaning |
| --- | --- |
| Id | Unique within objectives, ignoring case. Use an ASCII letter followed by letters, digits or underscores, up to 64 characters total. |
| Title | Nonblank text displayed in the report. |
| Slot Id | Existing roster slot whose successful work counts. |
| Kind and Target Key | Deliver uses a resource key (Metal 1). Construct uses a buildable type (factory 4). Produce uses a product type (soldier 5). |
| Target Count | Positive resource units, finished buildings or produced units. |
| Prerequisites | IDs that must all complete. Forward references are valid. Missing, repeated and cyclic dependencies block startup. |
| Optional | A required goal cannot depend on an optional one. Optional goals may depend on other goals. |
| Time Limit Ticks | Zero disables the deadline. A positive duration starts on activation. Negative values are rejected. |

## Read the result

Roots activate on deployment tick 1. A locked goal activates on the tick its last prerequisite completes. Only subsequent ticks count work, including the deadline tick itself. Completion wins a tie with timeout. A failed prerequisite blocks all its descendants on the same tick, even when the asset lists children first.

The report shows state, credited amount, target, requirement, last change tick, failure reason if any, slot and title. For example, `Mission objective Stockpile active 50/100 required tick=...` means that one load has reached storage. Only the amount accepted by storage counts. Spending it later leaves progress intact. Starting structures, spawned units, reservations, blocked production and canceled jobs do not count. Concurrent active goals can credit the same event independently, with progress capped at each target.

To test validation, add Recruit as a prerequisite of Stockpile. Relaunch and check the log for `Objective dependency cycle`. Remove the dependency and relaunch to recover.
