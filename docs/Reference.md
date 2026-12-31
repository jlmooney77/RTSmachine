# Phase 3.9 — Integration and UI

[Controls](Controls.md) · [Match rules](Outcome.md) · [Tests](Testing.md) · [Packaging](Packaging.md)

The default objective is to destroy the opposing headquarters while keeping yours alive. [Game modes](GameModes.md) also support full elimination and holding a territory. By default practice uses a passive second side and a hosted match needs two human commanders. [AI strategies](AIFramework.md) assign East to the computer in both modes. [FirstStrike and TwinSpear](StrategicAI.md) start with workers and train an assault force. Launching normally keeps the single-vehicle sandbox and its diagnostic HUD.

To change the starting units and construction options, try the [BorderClash faction preset](Factions.md). The commands below keep the original symmetric setup.

## Start a game

In MSYS or Git Bash, open the project root. Use a Development editor build with the native catalog. Build once after source updates, with the editor closed.

```bash
export UE_ROOT="C:/Users/JohnM/Epic Games/UE_5.9"
bash build.sh
bash play.sh practice
```

For multiplayer, set `UE_ROOT` in both shells. Run `bash play.sh host` in one and `bash play.sh join` in the other. To connect from a second PC, use `bash play.sh join 192.168.1.20` with the host's actual LAN address. The host listens on the default game port. Use matching builds. Wait for the second commander before giving orders. Later connections observe. Restart for a new round. Disconnected players have no seat recovery or automatic surrender.

For a packaged build, set `RTS_ARCHIVE` to the folder containing `Windows/RTSmachine.exe` before running [play.sh](../play.sh). This takes precedence over `UE_ROOT`. You can also launch inside the staged Windows folder.

```bash
./RTSmachine.exe -RTSPractice
./RTSmachine.exe '/Engine/Maps/Entry?listen' -RTSReference
./RTSmachine.exe 127.0.0.1
```

Use one command per process. Under MSYS set `MSYS2_ARG_CONV_EXCL='*'` on the host command to preserve the map path. The server selects the mode. The joiner receives its camera position, prices and account from the server. Use the default Entry map without custom rules or other scenario flags.

## Play through the match

1. **Gather.** Click a mint worker, then right-click a Metal deposit. Send the other two to the second Metal deposit and the Energy deposit. Workers make return trips to the depot. Cargo becomes spendable on delivery. The top strip shows available resources, capacity and reservations. Each side starts with three workers, one depot and a 150 HP headquarters.
2. **Build.** Click **Worker** to cycle through your crew. Select **Factory**, then click open ground below the workers. A red outline means the site failed validation. Choose **Factory** again to retry. For a green outline click **Confirm**. The builder walks over and works. An amber bar shows progress. Select the unfinished structure and use **Cancel build** to refund the reservation.
3. **Train.** Select the completed factory and right-click a clear rally point. Click **Train soldier** twice, then **Refund last** before the first order finishes. If the exit is blocked, move units away from the door. The queue holds up to five orders.
4. **Attack.** Select the soldier. Click **View enemy** and right-click the enemy headquarters mesh. The soldier pursues and fires automatically. Watch both headquarters bars at the top. **Base** returns home. Use WASD to pan and the wheel to zoom. **C** clears selection and **X** stops orders.
5. **Check the result.** Victory and Defeat show the same winner and final simulation tick. Simultaneous losses produce Draw. Use `RTSOutcome` and `RTSNetCompare` to inspect the frozen result.

## Reproduce the opening

Open the console with the tilde key in a fresh practice game after the bases appear. Run one script per game. Both use fixed entity IDs and assume no previous orders.

| Command | Effect |
| --- | --- |
| [RTSRun Opening](../Scripts/Opening.rts) | Assign the three workers and leave play to you. |
| [RTSRun Reference](../Scripts/Reference.rts) | Play the entire sequence above in about one minute. The script ends when it orders the attack. Leave the simulation running for the result. |

Each base has two deposits of 400 Metal and one of 200 Energy. The example spends 600 Metal and 200 Energy on a factory and 300 Metal and 100 Energy per soldier.

| Checkpoint | Available Metal / Energy | Held Metal / Energy |
| --- | --- | --- |
| Start | 500 / 250 | 0 / 0 |
| All local deliveries | 1300 / 450 | 0 / 0 |
| Factory under construction | 700 / 250 | 600 / 200 |
| Two soldiers queued | 100 / 50 | 600 / 200 |
| Second order refunded | 400 / 150 | 300 / 100 |
| One soldier deployed | 400 / 150 | 0 / 0 |

The [reference setup](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSReference.h) mirrors the two bases. IDs 1 and 9 are headquarters, 2–4 and 10–12 workers, 5 and 13 depots, 6–8 and 14–16 deposits. The first new factory and soldier in the example are 17 and 18. In live play use selection and the [command panel](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSReference.cpp) because either side can build first.
