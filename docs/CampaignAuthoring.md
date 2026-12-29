# Phase 5.11 — Campaign authoring

Use [RTS Workspace](Editor.md) to open this panel alongside related definitions.

[Campaign rules](Campaigns.md#author-a-campaign) · [Mission authoring](MissionAuthoring.md) · [Acceptance tests](Testing.md#phase-511-campaign-authoring)

Build with `bash build.sh`, open RTSmachine in Unreal Editor and choose **Window → RTS Campaign Authoring**. The panel edits campaign data assets under **Content → Campaigns**. The game and packaged builds read those assets without the editor module.

## Try a draft

1. Select **ConvoyRoad** in the asset picker. Enter **MyConvoy** in the new ID field and click **Duplicate**. The copy gets its own ID and display name. Its mission references still point to the original missions.
2. Click **Validate & Preview**. Read the entry mission, seats, carry limits, timed dialogue and routes in the lower pane. Captured leads to IndustrialExpansion. Timeout leads to HoldTheLine.
3. Expand **Links**. Change Captured to MissingRule and validate. The error identifies the source mission and the missing rule. Undo the change, then validate again. This check does not save or start a session.
4. Edit the first dialogue line under **Opening Cameras**. Save any edited [mission assets](MissionAuthoring.md) separately before testing. The panel validates in-memory data, while the test process reads from disk.
5. Choose **Save** to persist the campaign or **Save & Test** to validate, save and open a separate windowed game at the entry mission. The game uses normal campaign saves. Use a distinct ID for experiments. Close the game before rebuilding.

**New** creates an unsaved schema 2 campaign with FinalStand as its only mission. Use 1–64 ASCII letters, digits or underscores beginning with a letter. IDs must be unique regardless of case. Replace the starter and the first Missions row together. Follow the [schema rules](Campaigns.md#author-a-campaign) when adding links. Increment Progress Revision for incompatible changes to existing checkpoints.

The preview lists authored data. Use the test game to see actual camera motion, [Sequencer fallback](Sequencer.md), subtitles and debrief screens. Missing optional sequences can fall back to shots. An outcome with no applicable route ends the run. For examples of selectable routes and orders, preview [Crossroads](CampaignDecisions.md).

## Play the supplied examples

| Asset | Command | Expected result |
| --- | --- | --- |
| [ConvoyRoad](../Content/Campaigns/ConvoyRoad.uasset) | `bash play.sh campaign ConvoyRoad` | Run `RTSRun FinalStand` promptly for the factory route. Let the deadline expire on a fresh run for the defensive route. |
| [RiverPatrol](../Content/Campaigns/RiverPatrol.uasset) | `bash play.sh host-campaign RiverPatrol` | Join from a second shell with `bash play.sh join`. Watch the shared opening, then have East enter `RTSRemove 2`. EastLost unlocks CrossingGuard. |

**Save & Test** selects a listen server for multiple human seats. Connect the remaining players separately. Inspect the result with `RTSCampaignStatus` and advance as host with `RTSCampaignNext`. Repackage after editing to refresh standalone binaries and content.

## Restore examples

Run the editor test `RTS.Foundation.CampaignAuthoring` with the startup flag `-RTSGenerateCampaignDrafts` to create missing example packages. Existing packages are preserved. Normal automation reads the checked-in assets.
