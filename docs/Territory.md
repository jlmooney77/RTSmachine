# Phase 6.8 — Territory control

[Strategy roadmap](Phase6.md) · [Factions](Factions.md) · [Acceptance tests](Testing.md#phase-68-territory-control)

## Try a capture

Run `bash play.sh strategy RidgeControl` from the project root with `UE_ROOT` set to your UE 5.9 installation. For a packaged Development build set `RTS_ARCHIVE` to the directory containing the Windows folder. Both players use Alchemists. In practice, East holds its opening positions.

Open the console with **~** after deployment. Enter `RTSRun RidgeControl` for the [automated demonstration](../Scripts/RidgeControl.rts). To play manually in a fresh game, enter these commands one at a time.

```text
RTSSelect 4
RTSMove 0 0 0
RTSTerritory
```

Watch the strip below the resource bar. The outline marks the capture footprint. White indicates open ground, green your territory, blue another player's territory and amber a contest. A capture bar shows the claimant's progress. Recheck `RTSTerritory` for exact bounds, owner, claimant, progress and payout. A player ID of -1 means unassigned. In practice, P2147483647 is the passive East seat.

| Strategy | What to look for |
| --- | --- |
| [RidgeControl](../Content/Strategies/RidgeControl.uasset) | Fog enabled. Hold the central square from −350 to 350 cm on each horizontal axis for 40 ticks. After another 40 ticks, West's Metal goes from 500 to 525. Leaving the square preserves ownership. |
| [TwinWells](../Content/Strategies/TwinWells.uasset) | Open information. East starts with a soldier inside Spring at (0, 2050, 0). Run [RTSRun TwinWells](../Scripts/TwinWells.rts) in a fresh TwinWells practice game. West takes Ridge, challenges Spring and withdraws. Spring retains its owner and resumes paying 10 Energy per 40 eligible ticks. |

## Capture and income rules

- The server samples mobile unit centers after movement and combat. All three axes include the boundary. Passing through between samples gives no credit. Buildings, construction and deposits cannot claim land.
- One or more units from a single seat advance capture by one tick. Extra units provide no speed bonus. Losing exclusive presence clears partial progress. A successful challenger takes the region directly.
- Both seats in an open region contest it. On owned ground hostile and neutral challengers interrupt income even when the owner is absent. Allied units cannot take or interrupt their partner's holding. An unowned region requires a sole claimant even for allies.
- The first income tick follows capture. A challenge freezes accrued income time. A successful transfer discards it. Available storage limits payment, including space reserved by held funds. Excess is lost. Each region pays independently in asset order.
- The examples use 20 simulation ticks per second. Pausing stops the clocks. A manual step advances one tick. Match completion freezes territory state and stops payments. Headquarters still determine victory.
- Objectives are public even under [fog](Intelligence.md). An observer can infer a challenge from progress but receives no occupying unit IDs, counts or wallets. Only the beneficiary receives an income notice.

## Author a strategy

Duplicate a strategy asset under `/Game/Strategies`, assign a unique strategy ID and edit **Territories**. An empty list disables the feature. Configure up to eight independent boxes. Overlapping boxes can award both benefits.

| Field | Accepted values |
| --- | --- |
| TerritoryId | Unique ignoring case, 1–64 ASCII letters, digits or underscores, starting with a letter |
| Lower, Upper | Finite XYZ corners in world centimeters, strictly increasing on each axis and within world bounds |
| CaptureTicks | 1–72,000 consecutive ticks |
| IncomeTicks | 20–72,000 eligible ticks per payout |
| ResourceKey | 1 for Metal or 2 for Energy |
| Amount | 1–10,000 units per payout |

The editor test `RTS.Foundation.Territory` loads both saved strategies. Run it with `-RTSCreateTerritoryExamples` to generate missing examples. Rebuild both multiplayer peers and recook after changing definitions.
