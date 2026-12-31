# Phase 3.8 — Defeat and match outcome

A catalog can also award a [rule victory](Rules.md#victory) in a started match. Use `RTSOutcome` to inspect the winning rule.

For schema 2 [mission outcomes](MissionOutcomes.md), authored rules decide when play ends. `RTSOutcome` includes the rule ID. A defeat for all participants and a draw both show `winner=none`. Only the defeat marks participants as lost.

The [reference match](Reference.md) defaults to two sides and the headquarters objective (type 12). [Game modes](GameModes.md) can select elimination or add a territory hold victory. The sandbox examples below use the original catalog.

[Controls](Controls.md) · [Combat](Combat.md) · [Multiplayer](Multiplayer.md) · [Acceptance tests](Testing.md)

## See a result

Start a fresh Development game on Entry with the default rules. Wait for your starter, open the console with the tilde key and run **one** example. Both examples step the simulation while paused so the end screen appears immediately. Use `RTSOutcome` to inspect the result and filter the Output Log by `LogRTS` for the sequence of events.

| Example | What happens |
| --- | --- |
| [RTSRun Victory](../Scripts/Victory.rts) | Each side gets an outpost. Your soldier destroys the opposing outpost in seven shots. Its owner's surviving worker is removed. Your starter, outpost and soldier remain. A subsequent movement request is rejected. |
| [RTSRun Draw](../Scripts/Draw.rts) | Both players lose their last vehicle on the same tick. The result shows no winner and the clock stays frozen after a resume attempt. |

Restart the session to play again. If you never start a match, the sandbox continues to work after the last entity disappears.

## Start a match

The local Development host requests a start. The server checks the board at the end of the next simulation tick. Use `RTSStep` or `RTSResume` if paused. A match needs at least two owners. Each owner of a non-deposit entity must have a qualifying objective. A pending construction site cannot satisfy either rule.

| Host command | Defeat rule |
| --- | --- |
| `RTSStartMatch 0` | Lose the last completed, non-deposit entity, including units, buildings and depots. |
| `RTSStartMatch 11` | Lose the last completed outpost. Workers, soldiers and factories do not prevent defeat. |
| `RTSStartMatch 4` | Lose the last completed factory. |

A positive key designates a stationary, non-deposit type as the headquarters. The rule uses a **type key**, while attacks take **entity IDs**. Directly spawned buildings count as complete. Shared Metal and Energy deposits never create players or keep them alive. A practice enemy counts as an owner. Keep practice fixtures separate from live games.

`MatchNotReady` leaves the sandbox open. Finish preparing each side and issue the command again. The tick that establishes the roster is the starting state. Wait for `RTSOutcome` to show Playing before destroying objectives.

## Watch a live match

On a fresh default map, run these lines individually on the host. Pause first so both sides are ready before combat starts.

```text
RTSPause
RTSSpawnAt 11 -900 500 0
RTSSpawnAt 5 -600 500 0
RTSSpawnEnemy 11 600 500 0
RTSStartMatch 11
RTSStep
RTSOutcome
RTSSelect 3
RTSAttack 4
RTSResume
```

The soldier closes to range and attacks. Watch for Victory and the final tick. In a real two-player session use the [two-window test](Multiplayer.md#match-outcome) instead of a practice enemy.

## Automatic start

In the match rules asset, set **Match Players** to the expected number of owners and **Objective Key** to the rule above. Zero players keeps manual start. One is invalid. Server launch arguments override the asset. For example, add `-RTSMatchPlayers=2 -RTSObjective=0` to a listen or dedicated server to begin when both starters exist. Use `-RTSObjective=11` with the same player count to wait for both outposts. Configure the server for exactly the expected number of owners. Automatic start waits for that number and all objectives. Manual start is unavailable while automatic start is configured.

## Reading the result

The server evaluates all owners after commands, expiry, construction, production, harvesting, combat and movement. It determines every loss before cleaning up defeated players. Any number of players can be eliminated together. More than one survivor continues play unless both teams have agreed to [joint victory](Diplomacy.md). One survivor wins. Zero survivors produce a draw. [Combat](Combat.md) still resolves shots in ID order. Two weapons ready on the same tick do not guarantee a draw.

Elimination removes remaining non-deposit assets through normal destruction and releases unfinished construction and production holds. A defeated player cannot submit new gameplay orders. Later connections observe without a starter or a new economy account. Disconnection alone does not eliminate an owner.

The final snapshot contains the participant and defeated IDs, rule, winner and exact server tick. The HUD and `RTSOutcome` show Victory, Defeat, Draw or Observer. The final simulation state stays available for inspection, including outstanding work on the winning side. Time, damage, orders and resource trades cannot advance it. Camera movement and selection remain local. A script waiting for more ticks stops when the match ends.
