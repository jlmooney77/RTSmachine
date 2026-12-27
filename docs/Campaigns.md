# Phase 5.0 — Campaign definitions and runtime

A campaign orders [existing missions](MissionIntegration.md). This version plays the first mission and records its outcome. **The next mission is a preview.** There is no automatic advance, save file or cinematic yet. Starting the same mission with `bash play.sh mission ID` still plays it independently.

## Play an example

Build the Development editor with `bash build.sh` and set `UE_ROOT` to your Unreal 5.9 installation. On Windows you can instead set `RTS_ARCHIVE` to a [fresh Development archive](Packaging.md) containing the Windows directory. Run one command from the repository root and open the game console with **~**.

| Campaign | Launch | What to do |
| --- | --- | --- |
| [NorthernFront](../Content/Campaigns/NorthernFront.uasset) | `bash play.sh campaign NorthernFront` | Run `RTSRun IndustrialExpansion` promptly or [build the factory and train a soldier](MissionIntegration.md#industrial-expansion). Wait for victory. |
| [TrainingCampaign](../Content/Campaigns/TrainingCampaign.uasset) | `bash play.sh campaign TrainingCampaign` | Run `RTSRun FinalStand` within 30 seconds to capture the checkpoint. On a fresh launch, let the deadline expire to see failure. |
| [BorderCommand](../Content/Campaigns/BorderCommand.uasset) | `bash play.sh host-campaign BorderCommand` | In a second shell run `bash play.sh join`. On East's client enter `RTSRemove 2` to concede [LastScout](MissionOutcomes.md). |

Enter `RTSCampaignStatus` after the result. For NorthernFront expect `state=BetweenMissions entry=IndustrialExpansion next=HoldTheLine rule=IndustryOnline`. OperationNorthernPass is third. The resolved rule, simulation tick and winner come from the authoritative mission result. Compare with `RTSOutcome`.

TrainingCampaign ends in `Completed` on Captured or `Failed` on Timeout. In BorderCommand both peers see the same campaign result from West's perspective. East still sees an individual defeat when West wins. To join over LAN, pass the host address to `bash play.sh join ADDRESS`.

## Inspect or start from the console

Start an ordinary standalone game without a mission, campaign or special match arguments. Use a Development build. To choose with a controller, press **Menu / Options** and select **Campaign: NorthernFront** or **Campaign: TrainingCampaign**. Restart mission starts a fresh attempt.

| Command | Effect |
| --- | --- |
| `RTSCampaigns` | List locally installed assets, entry IDs, lengths and titles. |
| `RTSCampaignValidate NorthernFront` | Check the local definition and every referenced mission without changing the session. |
| `RTSCampaignLoad NorthernFront` | Stage the validated definition on the authority outside a campaign world. Existing gameplay continues. |
| `RTSCampaignMissions` | List the retained session's ordered IDs on the authority. |
| `RTSCampaignStart NorthernFront` | Validate again and reload Entry in standalone. Loading first is optional. This replaces the current game. |
| `RTSCampaignStatus` | Show the current world's public summary, including on remote clients. |
| `RTSCampaignAbort` | Stop tracking a loaded, active or between-missions run on the authority. The underlying mission can still finish. |

For direct launch supply exactly one `-RTSCampaign=ID` or map option `/Engine/Maps/Entry?RTSCampaign=ID`. For a listen server use `/Engine/Maps/Entry?listen?RTSCampaign=BorderCommand`. Only the host chooses the campaign. Avoid mixing mission, reference, worker, depot, player-count or objective startup overrides. Invalid startup blocks gameplay before roster deployment.

## Author a campaign

1. In the Content Browser open **Content → Campaigns**. Duplicate NorthernFront or create a **Data Asset** using **RTS Campaign Definition**.
2. Set **Schema Version** to 1. Give **Campaign Id** a unique value, a nonblank **Display Name** and an optional **Description**. IDs start with an ASCII letter and contain up to 64 ASCII letters, digits or underscores. Lookup ignores case.
3. Add 1–64 distinct mission IDs to **Missions** in order. Set **Starting Mission** to the first ID. Use IDs from `RTSMissions`, without file paths or extensions.
4. Use schema 2 missions with [authored outcomes](MissionOutcomes.md), the default catalog, Entry map and headquarters mode disabled. Check the first human slot carefully. Its victory determines campaign success. A loss or draw fails the run.
5. Save under `/Game/Campaigns`, launch a fresh game and run `RTSCampaignValidate YourId`. An unresolved later mission also prevents startup. Repackage to include changes in cooked builds.

The examples are checked in. Normal tests only read them. To restore missing examples from code, run the editor automation test `RTS.Foundation.Campaign` with `-RTSCreateCampaignExamples`. Existing packages are skipped.

## Lifetime

A game instance holds one campaign in memory. A successful campaign launch replaces the previous run. Leaving an active campaign for independent gameplay aborts tracking. The new world does not inherit campaign objectives or publish the old summary. Completed results stay in the instance until replacement or shutdown. Closing the game or ending PIE clears the instance.

[Acceptance tests](Testing.md#phase-50-campaigns) · [Phase 5 roadmap](Phase5.md) · [Architecture](Architecture.md)
