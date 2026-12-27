# Campaign decisions

[Phase 5](Phase5.md) · [Campaign definitions](Campaigns.md) · [Acceptance checklist](Testing.md#phase-59-campaign-decisions)

## Play Crossroads

From the repository root with UE_ROOT set, run the following commands.

```bash
bash build.sh
bash play.sh campaign Crossroads
```

1. Press **Enter** or **A / Cross** to begin FinalStand. Move the scout to (300, 0, 0) within 30 seconds, or enter `RTSRun FinalStand` in the console.
2. At the debrief use **Up / Down** or the **D-pad** to highlight a route. Press **Enter** or **A / Cross** once to confirm. The highlighted option starts at the first row. Closing the report with **I** or **B / Circle** leaves the choice pending. Use **I** to reopen it.
3. Read the confirmed choice and destination. Press **Enter** or **A / Cross** again to travel. Retry the source mission before travelling if you want to earn a different choice.

| FinalStand result | Choice ID | Mission that follows |
| --- | --- | --- |
| Captured | Supply | IndustrialExpansion |
| Captured | Defend | HoldTheLine |
| Timeout | Automatic fallback | HoldTheLine |

The [Crossroads asset](../Content/Campaigns/Crossroads.uasset) gives the same victory two possible consequences. A timeout sends the convoy straight to the defensive route. Neither decision awards extra resources.

## Try the console and checkpoints

Enter each command separately after capturing the checkpoint.

```text
RTSCampaignChoices
RTSCampaignSave Pending
RTSCampaignChoose Supply
RTSCampaignHistory
RTSCampaignSave Chosen
RTSCampaignNext
```

While the campaign is in **AwaitingChoice**, there is no destination. An unknown ID leaves the options intact. Confirmation records one ID on the existing outcome and changes the state to **BetweenMissions**. A second selection is rejected. Use `RTSCampaignStatus` to see the last result's choice and `RTSCampaignHistory` on the host to inspect earlier choices. A dash means the result has no selected ID.

Exit and run `bash play.sh resume Pending` from a fresh standalone process. Select Defend to resume directly into HoldTheLine. Closing this preview cancels the restore and leaves the saved slot intact. Run `bash play.sh resume Chosen` in a fresh process to enter IndustrialExpansion without another prompt. Auto updates at the outcome, on confirmation and after travel. A destination retry preserves its incoming choice and reconstructs its starting balances once. Retrying the source discards that attempt's result and selection.

## Compare host and client

Start [ScoutCouncil](../Content/Campaigns/ScoutCouncil.uasset) with `bash play.sh host-campaign ScoutCouncil`. In another terminal run `bash play.sh join 127.0.0.1`. Have East concede its scout with `RTSRemove 2` on a fresh match.

Both players receive EastLost and the same two routes. Only the listen host can confirm **Crossing** for CrossingGuard or **Ridge** for [RidgeGuard](../Content/Missions/RidgeGuard.uasset). The latter starts the scouts on opposite ends of the east–west axis. Each player carries up to 120 Metal and 40 Energy. Both players must remain connected for travel. If West loses first, the campaign ends without a decision.

A dedicated server has no local commander. It selects the first matching link in asset order and uses the existing automatic travel delay. Keep the intended default first. There is no vote or random selection.

## Author a decision

Use schema 2 and add a [briefing](Briefings.md) for the source mission. In **Links**, create two to four rows with the same **Source Mission** and **Outcome Rule**. Each row needs a distinct later **Target Mission**, a **Choice Id** and a **Choice Label**.

- IDs start with an ASCII letter, followed by letters, digits or underscores, up to 64 characters total. Comparisons ignore case within a source and rule.
- Labels are single-line, nonblank text of at most 64 UTF-8 bytes. The panel appends the target ID. Use clear, distinct descriptions of the consequences.
- For an automatic route, leave both choice fields empty on a single link. Mixing automatic and selectable links for the same outcome fails validation.
- Existing checks for real outcome rules, matching human seats, forward links and reachable missions still apply. Validate with `RTSCampaignValidate Crossroads`, substituting your own campaign ID.
- Changing an ID or target invalidates prior checkpoints. Editing a label preserves them. Reordering choices changes the displayed order and dedicated default. Saved choices resolve by ID.

Decisions select authored next missions. Their effect is the route itself, with the existing [carryover policy](MissionTransitions.md) applied at deployment.
