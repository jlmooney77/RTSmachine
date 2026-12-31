# Phase 4.10 — Mission integration

These three schema 2 missions run on the Entry map with one human seat. Each combines the [mission framework](Phase4.md) with normal gameplay orders. The server owns deadlines, progress and the final result. All durations below assume the default 20 Hz simulation.

For mouse controls without the console, open **Command Lab** from the [game library](FrontEnd.md). The [HUD walkthrough](HUD.md) covers all three missions.

For controller play, launch without mission arguments and press **Menu / Options**. Follow the [gamepad playthroughs](Gamepad.md#play-the-integrated-missions).

## Play or run an example

From Git Bash at the repository root, [build the editor](Missions.md) and choose one launch command. Start a new game for each attempt. For a scripted run, open the console immediately and enter the corresponding command. The scripts issue player orders and let the simulation determine the outcome.

| Launch | Console command | Victory rule |
| --- | --- | --- |
| `bash play.sh mission IndustrialExpansion` | [RTSRun IndustrialExpansion](../Scripts/IndustrialExpansion.rts) | IndustryOnline |
| `bash play.sh mission HoldTheLine` | [RTSRun HoldTheLine](../Scripts/HoldTheLine.rts) | LineHeld |
| `bash play.sh mission OperationNorthernPass` | [RTSRun OperationNorthernPass](../Scripts/OperationNorthernPass.rts) | PassSecured |

Use `RTSPause` on the host for planning, `RTSResume` to continue and `RTSOutcome` to verify the winner, end tick and rule. Script completion means the last order was issued. Wait for the outcome banner. The clock, economy and mission state freeze at the result.

## Industrial Expansion

[IndustrialExpansion](../Content/Missions/IndustrialExpansion.uasset) gives West one worker, a Metal deposit, a depot, 800 Metal and 300 Energy. Keep the worker alive through the 90-second contract.

1. Select worker #1 and order `RTSGather 2`. Two deliveries unlock Workshop and pay a single 100 Metal bonus. The separate 125 Metal objective is optional.
2. With the worker selected, use `RTSBuild 4 450 -600 0` after Workshop unlocks. Wait until the factory is complete.
3. Use `RTSClearSelection`, `RTSSelect 4` and `RTSProduce`. The soldier must finish training. A queued order alone earns no credit.

The required chain awards IndustryOnline. BuilderLost takes priority over completion. Completing the chain on the deadline beats ContractExpired. Starting balances and bonus payments do not count as deliveries.

## Hold the Line

[HoldTheLine](../Content/Missions/HoldTheLine.uasset) starts two guards (#1 and #2) beside the command factory (#3). Two raiders (#4 and #5) immediately open fire on the factory. Their passive seat receives a scripted [Attack order](MissionActions.md) and has no human controller. They use standard damage, range and cooldown rules.

At the default camera distance the guards and raiders are close enough for their labels to overlap. Toggle the diagnostics panel with `RTSHUD` if it covers the opening notice. Zoom with the mouse wheel or toggle the labels with `RTSLabels`. The guards are the two friendly units directly above the factory.

Pause promptly and enter the following orders individually.

```text
RTSSelect 1
RTSAttack 4
RTSClearSelection
RTSSelect 2
RTSAttack 5
RTSResume
```

Keep the factory alive until Relief expires at tick 601. Eliminating the raiders early still requires holding for the full 30 seconds. For a loss test, leave the defenders idle. PostLost wins any tie with LineHeld.

## Operation Northern Pass

[OperationNorthernPass](../Content/Missions/OperationNorthernPass.uasset) starts scout #1 at (−250, −400, 0). Follow the active checkpoint marker and cross the three boxes within 60 seconds. Press **O** to cycle the [mission panel](MissionView.md). Alternatively select the scout and enter these orders.

| Checkpoint | Order | RouteStage after entry |
| --- | --- | --- |
| Ridge | `RTSMove -250 400 0` | 1 |
| Beacon | `RTSQueueMove 600 400 0` | 2 |
| Extraction | `RTSQueueMove 600 -400 0` | 3 |

Each box extends 120 cm in X and Y and 80 cm in Z from its center. Only West's type 1 units qualify. Visiting a later gate early gives no credit. Leave and re-enter after its prerequisite. Inspect `RTSMissionView` for the current stage. ScoutLost takes precedence over extraction. PassSecured beats PassClosed on the last tick.

## Standalone and dedicated play

After [packaging](Packaging.md), run the following from the archived Windows folder. Substitute either other mission ID to switch scenarios.

```bash
./RTSmachine.exe -RTSMission=OperationNorthernPass -windowed -ResX=1600 -ResY=900
```

For a [dedicated session](Dedicated.md), start the server and client in separate shells from the repository root. Adjust the archive path if using a custom build. Use the player's move orders above on the remote client. Host-only scripts are unavailable there.

```bash
./.out/Dedicated/WindowsServer/RTSmachineServer.exe -RTSMission=OperationNorthernPass -MULTIHOME=127.0.0.1 -port=7777 -log
```

```bash
./.out/Dedicated/WindowsClient/RTSmachineClient.exe 127.0.0.1:7777 -windowed
```

The [regression suite](Regression.md) checks all three standalone missions. Dedicated tests first verify the existing two-player sandbox, then start a fresh server and compare Northern Pass on the server and client. See [acceptance checks](Testing.md#phase-410-mission-integration).
