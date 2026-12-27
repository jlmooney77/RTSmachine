# Mission briefings and debriefings

[Campaigns](Campaigns.md) · [Controls](Controls.md) · [Acceptance tests](Testing.md#phase-58-mission-briefings-and-debriefings)

When a [decision](CampaignDecisions.md) appears, use Up or Down and confirm the highlighted route. Continue becomes available after confirmation.

## Play both routes

From the repository root with UE_ROOT configured, build the editor and start [FrontierOrders](../Content/Campaigns/FrontierOrders.uasset).

```bash
bash build.sh
bash play.sh campaign FrontierOrders
```

Read **Secure the crossing**. The world has deployed, but the simulation stays paused while you read. Press **Enter**, Xbox **A** or PlayStation **Cross** to begin. The scout has about 30 seconds to reach the checkpoint at (300, 0, 0). Use **I** to check orders again while playing. The clock keeps running when you reopen the report.

| What you do in FinalStand | Result | Next mission |
| --- | --- | --- |
| Move the scout into the checkpoint or run `RTSRun FinalStand` in the console | Victory, Captured | IndustrialExpansion |
| Let the deadline expire | Defeat, Timeout | HoldTheLine |

The debrief shows the personal result, outcome rule, simulation tick and the actual campaign destination. A loss can still advance the story. Press **Enter** or **A / Cross** to continue when a destination appears. To try the other route, enter `RTSCampaignRetry` before continuing. At the end of a route the panel shows the campaign state.

## Compare two players

Run `bash play.sh host-campaign ScoutOrders` and then `bash play.sh join 127.0.0.1` in another terminal. [ScoutOrders](../Content/Campaigns/ScoutOrders.uasset) waits for the LastScout roster to fill. Orders appear beside the battlefield. No acknowledgment is required and the report never pauses shared play.

Use `RTSStats` on the host to identify the East scout. On East, use `RTSRemove` with that scout's ID. West sees Victory and East sees Defeat. Both see EastLost and the same tick. Campaign state follows the campaign player's result, so a losing peer can see Completed. Only the host controls progression.

## Report controls

| Input | Effect |
| --- | --- |
| `RTSBriefing` | Print the original title and orders and show the current report. |
| `RTSBeginMission` or `RTSResume` | Release the initial standalone pause. |
| **I**, View, touchpad click or `RTSReportPanel` | Toggle the current report after deployment begins. |
| Xbox **B** or PlayStation **Circle** | Dismiss an open report after starting. |
| `RTSDebrief` | Reopen the result and print its details after resolution. |
| `RTSCampaignNext` / `RTSCampaignRetry` | Continue or replay through the existing campaign travel controls. |

Close the report and press **O** for the full mission panel. Reports show up to five current status rows visible to that player. A timer labeled **Running** was active at the displayed simulation tick. Its remaining ticks stay fixed during the initial pause and after the result. Opening cinematics take input priority. Finish or skip the opening before accepting orders. Developer commands such as `RTSStep` can still advance a paused simulation.

## Author a briefing

Open a [campaign definition](Campaigns.md) under `Content/Campaigns`. Add one entry to **Briefings** for each mission that needs reports. Omitted missions keep their existing startup behavior.

| Field | Requirement |
| --- | --- |
| Mission | Match one mission ID in this campaign. Matching ignores case and duplicate entries are rejected. |
| Title | Up to 64 UTF-8 bytes. |
| Orders | Up to 240 UTF-8 bytes describing the goal and any deadline. |
| Victory, Defeat, Draw | Up to 240 UTF-8 bytes each. Write from the recipient's perspective. |

Use nonblank single-line text without ASCII control characters. The default draw line can be replaced. A winner receives Victory and opponents receive Defeat. With no winner, an outcome with defeated players uses Defeat and one without uses Draw. Branches still come from the campaign links. Editing report text cannot change the outcome.

Save and run `RTSCampaignValidate FrontierOrders` with your campaign ID substituted. Repackage to ship updated text. Report visibility is local and resets on travel. Checkpoints retain campaign progress. Resuming a mission with orders presents its briefing again.
