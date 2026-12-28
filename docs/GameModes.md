# Phase 6.13 — Game modes

[Strategy setup](Factions.md) · [Territories](Territory.md) · [Acceptance checks](Testing.md#phase-613-game-modes)

## Play on Entry

Set `UE_ROOT` to the engine with the built editor or `RTS_ARCHIVE` to the root of a Development archive. Run one command from the repository root. You play West against a passive East in practice. All three examples use the same Entry arena, Alchemists on both sides, fog, two workers and a soldier per side, and one central territory named Ridge.

| Launch | Mode asset | How to win |
| --- | --- | --- |
| `bash play.sh strategy FortressDuel` | [Stronghold](../Content/GameModes/Stronghold.uasset) | Destroy the enemy headquarters. Surviving enemy troops cannot keep East in play. |
| `bash play.sh strategy LastForce` | [Elimination](../Content/GameModes/Elimination.uasset) | Destroy every enemy unit and completed building, including the depot. Deposits and unfinished sites do not count. |
| `bash play.sh strategy RidgeCrown` | [KingOfTheHill](../Content/GameModes/KingOfTheHill.uasset) | Capture Ridge and hold it continuously for 100 ticks, or destroy the opposing headquarters. |

Try RidgeCrown first. Select your soldier, then right-click the center of the map. Alternatively open **~**, enter `RTSSelect 4`, then `RTSMove 0 0 0`. Keep a mobile unit there. The territory indicator shows capture progress. The mode indicator shows who is scoring and how many ticks they have held the ridge. Clear selection to read the objective. Use `RTSTerritory` to inspect ownership and `RTSOutcome` for the active mode, progress and result.

## Capture and victory

- Ridge covers X and Y from −350 to 350 cm and Z from −100 to 100 cm. Capture requires 40 ticks of uncontested occupation. The capture tick is also hold tick one. At 20 Hz, 139 consecutive ticks in a neutral Ridge win in about seven seconds.
- At least one mobile unit belonging to the owner must remain inside. Leaving or contesting resets the hold counter to zero. A vacant ridge can retain its owner and pay income without scoring. Returning to a still-owned ridge restarts the count at one.
- Both sides losing their headquarters on the same tick produces a draw in Stronghold and KingOfTheHill. Headquarters loss takes priority over hill scoring. An agreed joint victory, where configured, also resolves before scoring.
- A hill victory ends the match even with both bases intact. The final snapshot keeps the board, holder and counter for inspection. Pausing stops the counter. Finished matches reject new gameplay orders.

## Demonstrations and multiplayer

In a fresh practice match, run the matching Development host script. [RTSRun FortressDuel](../Scripts/FortressDuel.rts) destroys East headquarters. [RTSRun LastForce](../Scripts/LastForce.rts) repeats that action, removes the soldiers and workers, then destroys the last depot. [RTSRun RidgeCrown](../Scripts/RidgeCrown.rts) places West's soldier at the center and steps through capture and victory. These scripts use host diagnostics and assume the original entity IDs. Start a new game for each script.

For a two-player match, run `bash play.sh host-strategy RidgeCrown` followed by `bash play.sh join` on the same machine, or supply the host address to join from another machine. The host selects the strategy. Both players need matching builds. The server publishes the mode name, objective, holder and progress even when fog hides the units inside. This reveals the public score without revealing unit identities. Use `RTSOutcome` on each side to compare the winner and final tick.

## Author a mode

Create a **RTS Game Mode Definition** data asset under `/Game/GameModes` and reference its `ModeId` in a strategy's `GameModeId` under `/Game/Strategies`. This selects simulation rules on the existing map. Leave the map's Unreal GameMode class unchanged.

| Field | Requirement |
| --- | --- |
| SchemaVersion | 1 |
| ModeId | Unique valid ID, matched without regard to case |
| Victory | Headquarters, Elimination or Hill |
| HillTerritory | For Hill, an existing territory ID in the selected strategy. Otherwise empty. |
| HoldTicks | 1–72,000 for Hill. Otherwise zero. |

An empty strategy reference preserves the original headquarters rules. Invalid references, duplicate matching IDs, unsupported schemas, missing hills and incompatible parameters fail setup. Configure capture time, box and income on the strategy's territory. Example assets can be generated when missing by running `RTS.Foundation.GameModes` with `-RTSCreateGameModeExamples`.

The mode affects victory conditions. It does not change AI priorities. The examples use passive practice opponents or two human commanders. The sandbox and authored mission outcomes retain their existing rules.
