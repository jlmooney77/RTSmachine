# Phase 5.1 — Campaign progression and branching

[SignalChain and PassageOfDawn](CampaignIntegration.md) combine branching, briefings, cinematic openings and carryover. Use SignalChain to test two network transitions and PassageOfDawn to resume a decision.

[SharedApproach and JointWatch](MultiplayerCinematics.md) demonstrate opt-in server timing and unanimous skip voting for two commanders.

[Crossroads and ScoutCouncil](CampaignDecisions.md) offer several destinations for one outcome. Use `RTSCampaignChoices` to inspect the options and `RTSCampaignChoose Supply` to select by ID.

[FrontierOrders and ScoutOrders](Briefings.md) demonstrate optional mission orders, branching after a defeat and personal multiplayer debriefs.

[CheckpointRadio and SilentRelay](Dialogue.md) demonstrate timed speaker captions in standalone and two-player openings.

[Sequencer examples](Sequencer.md) include HighApproach for a moving camera, RelayApproach for two players and SafeLanding for missing-asset recovery.

[Cinematic openings](CinematicCameras.md) are optional. Try Ridgeline or CrossingWatch for a single view per opening. [SignalHeights and TwinVigil](CinematicRuntime.md) demonstrate multi-shot playback.

A campaign links [existing missions](MissionIntegration.md). The authority resolves the route from the mission outcome. In standalone, use **Continue** or `RTSCampaignNext` to accept the result and enter the next mission. There is no automatic travel. Use [campaign checkpoints](CampaignPersistence.md) to retain history across launches. Starting with `bash play.sh mission ID` still plays an independent mission.

## Play an example

Build the Development editor with `bash build.sh` and set `UE_ROOT` to your Unreal 5.9 installation. On Windows you can instead set `RTS_ARCHIVE` to a [fresh Development archive](Packaging.md) containing the Windows directory. Run one command from the repository root and open the game console with **~**.

| Campaign | Launch | What to do |
| --- | --- | --- |
| [NorthernFront](../Content/Campaigns/NorthernFront.uasset) | `bash play.sh campaign NorthernFront` | Run `RTSRun IndustrialExpansion` promptly or [build the factory and train a soldier](MissionIntegration.md#industrial-expansion). Wait for victory. |
| [TrainingCampaign](../Content/Campaigns/TrainingCampaign.uasset) | `bash play.sh campaign TrainingCampaign` | Run `RTSRun FinalStand` within 30 seconds to capture the checkpoint. On a fresh launch, let the deadline expire to see failure. |
| [ForkedPass](../Content/Campaigns/ForkedPass.uasset) | `bash play.sh campaign ForkedPass` | Capture the checkpoint or miss the deadline to try two different paths. |
| [FactoryRelief](../Content/Campaigns/FactoryRelief.uasset) | `bash play.sh campaign FactoryRelief` | Finish the factory contract or let it expire with the builder alive. |
| [CheckpointTrail](../Content/Campaigns/CheckpointTrail.uasset) | `bash play.sh campaign CheckpointTrail` | Capture FinalStand and resume at IndustrialExpansion. |
| [ReliefWatch](../Content/Campaigns/ReliefWatch.uasset) | `bash play.sh campaign ReliefWatch` | Save after a capture or timeout to test the earned route. |
| [SupplyConvoy](../Content/Campaigns/SupplyConvoy.uasset) | `bash play.sh campaign SupplyConvoy` | Take Metal and Energy from FinalStand to IndustrialExpansion. |
| [BorderRelay](../Content/Campaigns/BorderRelay.uasset) | `bash play.sh host-campaign BorderRelay` | Travel from LastScout to CrossingGuard with both players. |
| [BorderCommand](../Content/Campaigns/BorderCommand.uasset) | `bash play.sh host-campaign BorderCommand` | In a second shell run `bash play.sh join`. On East's client enter `RTSRemove 2` to concede [LastScout](MissionOutcomes.md). |

Enter `RTSCampaignStatus` after the result. For NorthernFront expect `state=BetweenMissions entry=IndustrialExpansion next=HoldTheLine rule=IndustryOnline`. Use `RTSCampaignNext`, run `RTSRun HoldTheLine`, wait for LineHeld, then advance again and run `RTSRun OperationNorthernPass`. Wait for PassSecured and check `RTSCampaignHistory` for the three results. The resolved rule, simulation tick and winner come from the authoritative mission result. Compare with `RTSOutcome`.

TrainingCampaign ends in `Completed` on Captured or `Failed` on Timeout. In BorderCommand both peers see the same campaign result from West's perspective. East still sees an individual defeat when West wins. To join over LAN, pass the host address to `bash play.sh join ADDRESS`.

## Play a branch

Launch ForkedPass. In the console enter `RTSRun FinalStand` within 30 seconds. Check `RTSCampaignStatus` for Captured, then enter `RTSCampaignNext`. You should go directly to OperationNorthernPass. Enter `RTSRun OperationNorthernPass` and wait for Completed.

To try the longer path, launch ForkedPass again. Let the timer expire, or enter these commands individually before the deadline.

```text
RTSPause
RTSStartTimer Deadline 1
RTSStep
RTSCampaignStatus
```

The mission is lost, but Timeout opens a recovery path. Choose `RTSCampaignNext` to defend HoldTheLine or `RTSCampaignRetry` to try FinalStand again. After a retry, a successful capture takes the short route. Once you advance, retry only replays the new current mission.

| Campaign | Source mission | Outcome rule | Destination |
| --- | --- | --- | --- |
| ForkedPass | FinalStand | Captured | OperationNorthernPass |
| ForkedPass | FinalStand | Timeout | HoldTheLine |
| ForkedPass | HoldTheLine | LineHeld | OperationNorthernPass |
| FactoryRelief | IndustrialExpansion | IndustryOnline | HoldTheLine |
| FactoryRelief | IndustrialExpansion | ContractExpired | FinalStand |
| FactoryRelief | FinalStand | Captured | HoldTheLine |

FactoryRelief ends immediately on BuilderLost. A FinalStand timeout in that campaign also ends the run. An outcome rule only selects a route within its own campaign and source mission.

## Inspect or start from the console

Start an ordinary standalone game without a mission, campaign or special match arguments. Use a Development build. To choose with a controller, press **Menu / Options** and select a campaign with the D-pad and **A / Cross**. After a routed result, reopen the menu and choose **Continue** followed by the destination name. **Retry mission** replays the current stage.

| Command | Effect |
| --- | --- |
| `RTSCampaigns` | List locally installed assets, entry IDs, lengths and titles. |
| `RTSCampaignValidate NorthernFront` | Check the local definition and every referenced mission without changing the session. |
| `RTSCampaignLoad NorthernFront` | Stage the validated definition on the authority outside a campaign world. Existing gameplay continues. |
| `RTSCampaignMissions` | List the retained session's ordered IDs on the authority. |
| `RTSCampaignStart NorthernFront` | Validate again and reload Entry in standalone. Loading first is optional. This replaces the current game. |
| `RTSCampaignStatus` | Show the current world's public summary, including on remote clients. |
| `RTSCampaignNext` | Standalone or listen host. Continue to the resolved destination. No target argument is required or used. |
| `RTSCampaignRetry` | Standalone or listen host. Restart the current stage during play or after a result. This discards that stage’s result and any pending route. |
| `RTSCampaignHistory` | Inspect the retained results in play order on the authority. Each includes the mission, rule, tick and winner. |
| `RTSCampaignAbort` | Stop tracking a loaded, active or between-missions run on the authority. The underlying mission can still finish. |

In the public summary, `entry` is the original start, `current` identifies the stage being played, and `results` counts retained outcomes. AwaitingChoice means the host must choose a route. BetweenMissions means a destination is ready. An active stage starts with no current result. After an abort you must start a new run. Network peers see the server’s route and result. See [network travel and carryover](MissionTransitions.md) for host controls and roster requirements.

For direct launch supply exactly one `-RTSCampaign=ID` or map option `/Engine/Maps/Entry?RTSCampaign=ID`. For a listen server use `/Engine/Maps/Entry?listen?RTSCampaign=BorderCommand`. Only the host chooses the campaign. Avoid mixing mission, reference, worker, depot, player-count or objective startup overrides. Invalid startup blocks gameplay before roster deployment.

## Author a campaign

Use **Window → RTS Campaign Authoring** for [guided editing and test launches](CampaignAuthoring.md). Try ConvoyRoad for branching or RiverPatrol for shared playback. The same rules apply when editing assets directly.

1. In the Content Browser open **Content → Campaigns**. Duplicate NorthernFront or create a **Data Asset** using **RTS Campaign Definition**.
2. Set **Schema Version** to 1 for a linear list or 2 for explicit links. Give **Campaign Id** a unique value, a nonblank **Display Name** and an optional **Description**. IDs start with an ASCII letter and contain up to 64 ASCII letters, digits or underscores. Lookup ignores case.
3. Add 1–64 distinct mission IDs to **Missions** in order. Set **Starting Mission** to the first ID. Use IDs from `RTSMissions`, without file paths or extensions.
4. Use schema 2 missions with [authored outcomes](MissionOutcomes.md), the default catalog, Entry map and headquarters mode disabled. Keep human slot IDs and order consistent. Check the first human slot carefully. Its victory determines campaign success when no route applies.
5. Save under `/Game/Campaigns`, launch a fresh game and run `RTSCampaignValidate YourId`. An unresolved later mission also prevents startup. Repackage to include changes in cooked builds.

**Schema 1** follows the list on victory and stops on defeat or draw. Leave Links empty. Winning the final mission completes the campaign.

**Schema 2** uses only explicit links. For each row set **Source Mission**, **Outcome Rule** and **Target Mission**. Copy the outcome ID from the source mission’s Outcomes, including for losses. Each source and rule pair can have one automatic route or two to four [decision routes](CampaignDecisions.md) with distinct choice IDs and destinations. The target must appear later in Missions. Multiple paths may join at a target. Every mission after the first needs an incoming link. Validation rejects unknown endpoints or rules, backward edges, cycles, duplicates and unreachable entries. There can be at most 4,096 links.

An unmapped outcome is terminal. Victory for the first human completes the campaign. Other results fail it. The order of the mission’s own outcome priorities still selects the single winning rule.

The examples are checked in. Normal tests only read them. To restore CrossingGuard, first run `RTS.Foundation.MissionOutcomes` with `-RTSCreateMissionExamples`. For ConvoyRoad and RiverPatrol see [restore examples](CampaignAuthoring.md#restore-examples). To restore the earlier campaigns, run the editor automation test `RTS.Foundation.Campaign` with `-RTSCreateCampaignExamples`. Existing packages are skipped.

## Lifetime

A game instance holds one campaign in memory. A successful campaign launch replaces the previous run. Leaving an active campaign for independent gameplay aborts tracking. The new world does not inherit campaign objectives or publish the old summary. Completed results stay in the instance until replacement or shutdown. Closing the game or ending PIE clears the instance. [Saved slots](CampaignPersistence.md) remain on disk.

[Acceptance tests](Testing.md#phase-51-campaign-progression) · [Phase 5 roadmap](Phase5.md) · [Architecture](Architecture.md)
