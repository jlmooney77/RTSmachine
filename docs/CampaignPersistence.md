# Phase 5.2 — Campaign persistence

For an exact in-battle restore use [match slots](SaveLoad.md). The commands below retain their original mission-boundary behavior.

Save **standalone campaign progress** at a mission boundary. You can close the game, restart and follow the same earned route. Each mission starts with authored units, positions and timers. [Carryover limits](MissionTransitions.md) can increase its opening balances. Saving during a battle creates a checkpoint at the beginning of that mission.

## Try a save across launches

From the repository root, set `UE_ROOT` for the Development editor or `RTS_ARCHIVE` for a [packaged build](Packaging.md). Use the same profile for both launches.

1. Run `bash play.sh campaign CheckpointTrail`. Within 30 seconds, open the console with **~** and enter `RTSRun FinalStand`.
2. After Captured, enter `RTSCampaignSave Trail`, then `RTSCampaignSaves`. Look for CheckpointTrail, BetweenMissions and one result.
3. Exit the game completely. Run `bash play.sh resume Trail`.
4. Enter `RTSCampaignStatus`. Expect `current=IndustrialExpansion results=1`. Check `RTSCampaignHistory` for Captured. Run `RTSRun IndustrialExpansion` to finish.

[CheckpointTrail](../Content/Campaigns/CheckpointTrail.uasset) uses schema 1. [ReliefWatch](../Content/Campaigns/ReliefWatch.uasset) uses schema 2. In ReliefWatch, capturing FinalStand takes you to HoldTheLine. A timeout opens IndustrialExpansion instead. Winning the industrial contract rejoins HoldTheLine. To test the longer route, let FinalStand expire, close the game and run `bash play.sh resume Auto`.

## Slots and commands

| Action | Effect |
| --- | --- |
| `RTSCampaignSave Trail` | Write a named checkpoint or replace the previous Trail save. |
| `RTSCampaignSaves` | List local slots and their saved campaign, state, stage and number of results. Damaged slots report an error. |
| `RTSCampaignResume Trail` | Validate the save and installed content, then replace the current game on success. |
| `bash play.sh resume Auto` | Start a fresh standalone process and request the latest automatic checkpoint. |
| Xbox **Menu → Campaign saves** | Use the D-pad and **A** to save to Quick, resume Quick or resume Auto. **B** goes back. PlayStation uses Options, Cross and Circle. |

Slot names are case-insensitive. Use 1–32 ASCII letters, digits or underscores starting with a letter. **Auto** is reserved. Each profile has one Auto slot shared by all campaigns. It updates on a mission result and after continuing, retrying or restoring. A fresh campaign launch alone leaves it alone. Save to a named slot before switching campaigns or trying a different branch. **Quick** is a regular named slot shared with the controller menu.

| Saved state | What happens on resume |
| --- | --- |
| Active | Restart the current mission and retain earlier outcomes. |
| AwaitingChoice | Open the [saved decision](CampaignDecisions.md) in a fresh standalone game. Confirm to enter the chosen mission. |
| BetweenMissions | Recalculate the earned route, advance once and preserve the result. |
| Failed | Retry the failed mission and keep earlier history. |
| Completed | Report completion and leave the current game alone. Start a new run to replay. |
| Empty, Loaded or Aborted | Saving is unavailable. Aborting leaves existing files in place. |

Use a default standalone game to resume any campaign. A launch pinned with `-RTSCampaign=ID` can only resume that same campaign. Independent mission launches, special match modes and network players cannot resume campaigns. A missing or invalid slot does not replace the running game.

## Files and recovery

The game uses Unreal’s project Saved directory under `SaveGames/Campaigns/slot_<name>.rts`. For a normal editor launch look in `Saved/SaveGames/Campaigns` under the project. A packaged game or a custom `-UserDir` can use a different Saved directory. Copy the desired slot between profiles while the game is closed. The file references campaign and mission assets, which must also be installed.

A write stages a temporary file and keeps the previous file as `.rts.bak` when replacing it. To recover, close the game, keep a copy of the damaged file and copy the backup to a new slot such as `slot_recovered.rts`. Run `bash play.sh resume Recovered`. Backup and temporary files are excluded from the slot list.

## Compatibility for authors

Format 4 stores additional grants as sorted resource key and amount pairs, with a flag for campaign decisions. Each solo result carries up to 13 additional keys alongside Metal and Energy. Resume validates the complete key set and limits. The file limit is 48 KiB with at most 64 results.

When adding resources to a campaign that already transferred supplies, an otherwise matching format 2 or 3 checkpoint keeps its old grants. New keys start with zero carried units and the destination still receives its normal opening balance. The next checkpoint uses format 4. Changing the progress revision blocks this migration. Keyed checkpoints require matching definitions. This migration applies to campaign checkpoints only.

Format 3 stores an optional choice ID on each result and a carryover flag for decision campaigns. Replay rejects missing or unavailable selections when a route requires them. Campaigns without choices or additional resources retain the earlier formats.

Format 2 adds the solo seat and capped Metal and Energy grants for carryover campaigns. Campaigns without choices or carryover keep format 1. All formats record the campaign ID, layout fingerprint, phase, current stage and ordered mission results. Each row contains a mission ID, rule, end tick and historical winner. IDs are checked against installed assets. The loader replays the results in order to derive the route. A checksum detects accidental corruption. Local files are unsuitable as network authority.

Changing the campaign schema, ordered mission IDs or route mappings invalidates earlier saves. Renaming a display title or reordering equivalent link rows does not. Increase **Progress Revision** on the campaign asset when a mission changes incompatibly without changing its ID or routes. The default is 1. Missing assets, retired outcome rules, incompatible revisions and unsupported save versions block resume. Keep old saves if you plan to restore the matching content.

[Campaign guide](Campaigns.md) · [Acceptance checklist](Testing.md#phase-52-campaign-persistence) · [Roadmap](Phase5.md)
