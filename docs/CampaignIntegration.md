# Phase 5.12 — Campaign integration

[Campaign authoring](CampaignAuthoring.md) · [Phase 5](Phase5.md) · [Acceptance checklist](Testing.md#phase-512-campaign-integration)

Use the same campaign definitions in separate editor game processes and packaged Development games. Build the editor with `bash build.sh`. For a Windows package, run `bash package.sh` and set `RTS_ARCHIVE` to the archive directory containing **Windows** in each terminal. Unset it to return to the editor launcher. Use matching builds on both peers. PIE does not support this project's network travel.

## SignalChain — two players

[SignalChain](../Content/Campaigns/SignalChain.uasset) combines three shared openings, dialogue, orders, a host decision, per-seat resources and personal debriefs. Start the host first and join from another terminal.

```bash
bash play.sh host-campaign SignalChain
```

```bash
bash play.sh join 127.0.0.1
```

West hosts and East joins. Open the console with **~**. The following walkthrough uses East conceding after each opening so both players can check the same route. Use `RTSStats` to confirm East owns entity 2 in each fresh mission.

| Mission | Action | Expected result |
| --- | --- | --- |
| LastScout | Watch the Scout and Command captions over the Approach sequence. East enters `RTSRemove 2`. | West receives Victory and the route choice. East receives Defeat. |
| Decision | West enters `RTSCampaignChoose Crossing` followed by `RTSCampaignNext`. | Both players travel to CrossingGuard with one recorded result. Choosing Ridge instead goes directly to RidgeGuard. |
| CrossingGuard | Wait for the Engineer caption. East enters `RTSRemove 2`. West enters `RTSCampaignNext`. | CrossingGuard starts with 220 Metal and 90 Energy for West, 320 and 115 for East. The next stop is RidgeGuard. |
| RidgeGuard | Wait for the Keeper caption. East enters `RTSRemove 2`. | Both peers report Completed with no destination. West wins the final mission and East loses. |

Compare `RTSCampaignStatus` on both peers. The long route records three results and the shortcut records two. Run `RTSCampaignHistory` on the host. The campaign follows West's outcome. Losing West's scout ends the route in failure. Each transition carries at most 120 Metal and 40 Energy per seat. Neither player needs to reconnect. Each opening starts with a new vote count.

## PassageOfDawn — standalone

[PassageOfDawn](../Content/Campaigns/PassageOfDawn.uasset) offers a checkpoint before a decision. Use a fresh save name if Dawn is already in use.

1. Start `bash play.sh campaign PassageOfDawn`. Begin the briefing with Enter, then run `RTSRun FinalStand` before the deadline. Save with `RTSCampaignSave Dawn` before choosing.
2. Enter `RTSCampaignChoose Defend` and `RTSCampaignNext` to go straight to HoldTheLine. Begin the mission and run `RTSRun HoldTheLine`. Wait for LineHeld.
3. Close the game and run `bash play.sh resume Dawn`. Enter `RTSCampaignChoose Supply` to resume directly at IndustrialExpansion. Check for 950 Metal and 360 Energy, including one grant of 150 Metal and 60 Energy.
4. Begin the mission and enter `RTSRun IndustrialExpansion`. Wait for IndustryOnline, advance with `RTSCampaignNext`, then begin HoldTheLine and run `RTSRun HoldTheLine`. Check for Completed and three results.
5. On a fresh run, let FinalStand time out after starting it. The fallback route leads to HoldTheLine without a choice.

## Regression coverage

- `bash regression.sh quick` includes the [pending checkpoint test](../Tests/Regression/quick/campaign-integration.sh). It copies only the pending slot into a fresh profile and verifies both destinations.
- `bash regression.sh full` adds the [two-player run](../Tests/Regression/full/campaign-integration.sh). It waits for each opening to finish before East concedes. It compares the two results, checks both travels and rejects repeated playback tokens.
- `bash regression.sh package` builds the archive and includes both tests with a rendered game client. To run only these checks against an existing archive from MSYS Bash on Windows, use the following commands.

```bash
mkdir -p Saved/Integration
export RTS_CASE_DIR="$(cygpath -am "$(mktemp -d Saved/Integration/run-XXXXXX)")"
python -B Tests/Regression/packaged.py campaign-integration
```

The package test defaults to `.out/Packages` and loopback port 17860. Set `RTS_ARCHIVE` and `RTS_TEST_PORT` to override them. Inspect chain-host.log, chain-client.log, dawn.log and dawn-resume.log in the case directory. Normal tests never regenerate the assets. Restore missing definitions with the editor test `RTS.Foundation.Campaign` and startup flag `-RTSCreateCampaignExamples`.
