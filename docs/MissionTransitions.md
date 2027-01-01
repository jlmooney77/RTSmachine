# Phase 5.3 — Mission transitions and state carryover

Campaigns can add a limited amount of each human player's available Metal and Energy to the next mission. Existing campaigns have both limits set to zero. They keep their original opening balances.

## Standalone walkthrough

1. Launch `bash play.sh campaign SupplyConvoy` or select **Campaign: SupplyConvoy** in the standalone controller menu.
2. Open the console promptly and enter `RTSRun FinalStand`. After Captured, enter `RTSCampaignSave Convoy`.
3. Enter `RTSCampaignNext` or choose **Menu → Continue** with the D-pad and **A** on Xbox.
4. Enter `RTSResources`. IndustrialExpansion opens with **950 Metal and 360 Energy**. Its base amounts are 800 and 300. The previous scout brought 150 and 60.
5. Choose **Retry mission** or enter `RTSCampaignRetry`. Check the same opening amounts before gathering. Quit and run `bash play.sh resume Convoy` to verify the same result after a process restart.

[SupplyConvoy](../Content/Campaigns/SupplyConvoy.uasset) and [CheckpointTrail](../Content/Campaigns/CheckpointTrail.uasset) share their missions. CheckpointTrail demonstrates the default behavior without carryover.

## Two-player walkthrough

Use separate game processes with matching content. The host controls travel from the console. Network campaigns require a standalone process per player instead of the single-process PIE workflow.

1. Run `bash play.sh host-campaign BorderRelay`. In a second shell run `bash play.sh join` or supply the host address for LAN play.
2. West is the listen host. East is the joining player. On East, enter `RTSRemove 2` to concede LastScout. Check `RTSCampaignStatus` on both peers for BetweenMissions and CrossingGuard.
3. On West enter `RTSCampaignNext`. Both players travel together. Wait for roster deployment. Check `RTSMissionRoster` on West and `RTSResources` on each player.
4. In [CrossingGuard](../Content/Missions/CrossingGuard.uasset), West starts with **220 Metal and 90 Energy**. East starts with **320 Metal and 115 Energy**. There are two fresh scouts. East can still remove scout 2. If West wins again, the campaign reports Completed with two results.

[BorderRelay](../Content/Campaigns/BorderRelay.uasset) adds up to 120 Metal and 40 Energy per seat. A dedicated server advances automatically two seconds after an eligible result. On a listen server the local host chooses Continue or Retry with `RTSCampaignNext` or `RTSCampaignRetry`. Remote clients cannot advance, retry, save or restore server campaigns.

The server requires the participating players to be connected before travel. Returning controllers keep their assigned human slots. A spectator or a new connection cannot claim a reserved slot. The destination waits for all required seats before opening accounts and spawning units. If a player disconnects during travel, restart the session to rebuild the roster. Persistent account-based reconnection and multiplayer save files are outside this milestone.

## Authoring and state rules

In a [campaign definition](Campaigns.md#author-a-campaign), set **Metal Carry Limit** from 0 to 2,000 and **Energy Carry Limit** from 0 to 1,000. A zero limit disables that resource. Keep the same human slot IDs in the same order across missions. Passive slots may differ. Validate with `RTSCampaignValidate ID`.

For [additional resources](Economy.md#campaign-resources), add up to 13 rows under **Carryover → Additional Resources**. Each needs a unique key above 2, a distinct ASCII identifier as label, an opening amount from zero to its limit and a positive carry limit no larger than capacity. Keys 1 and 2 remain Metal and Energy for native campaigns. Additional rows define campaign balances independently of the standalone entity catalogs.

For each resource and human seat the game computes the following amounts.

```text
grant = min(available at mission end, campaign carry limit)
opening = min(destination starting amount + grant, resource storage limit)
```

Held funds, cargo, passive accounts, entities, production queues, timers and mission variables stay in the old mission. A routed loss can still transfer resources. Only the immediately preceding result supplies the grant. Retrying discards the current attempt and restores the same opening. Unspent supplies can contribute to a later grant, subject to the same cap.

Campaigns with additional resources use [format 4](CampaignPersistence.md#compatibility-for-authors). Otherwise campaigns with [decisions](CampaignDecisions.md) use format 3. Dedicated servers select the first authored option. Other carryover campaigns use format 2 for [standalone checkpoints](CampaignPersistence.md). Changes to resource limits or human seat IDs invalidate those saves. Campaigns without decisions or carryover use format 1. All formats allow up to 48 KiB and 64 results.

[Acceptance tests](Testing.md#phase-53-mission-transitions) · [Regression coverage](Regression.md) · [Phase 5 roadmap](Phase5.md)
