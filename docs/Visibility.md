# Phase 6.6 — Visibility and fog of war

[Strategy roadmap](Phase6.md) · [Diplomacy](Diplomacy.md) · [Acceptance tests](Testing.md#phase-66-visibility-and-fog-of-war)

## Scout a base

With `UE_ROOT` set and the editor built, run `bash play.sh strategy ScoutWatch`. For a Development package set `RTS_ARCHIVE` to the archive root. Wait for both headquarters to deploy and open the console with **~**.

Enter **`RTSRun ScoutWatch`** to run the [demonstration](../Scripts/ScoutWatch.rts) in fresh practice. It tries a blind VenomDart, brings West soldier 4 close to East soldier 12, withdraws, waits for memory to expire and tests allied vision. The log should report **hidden → visible → remembered → hidden → visible → remembered** for 12. The passive seat automatically matches treaty offers in practice.

For a slower walkthrough, start a fresh game. Enter each command separately.

| Command | What to check |
| --- | --- |
| `RTSVisibility 12` | East soldier 12 starts hidden. The enemy HQ readout shows a question mark. |
| `RTSSelect 4` then `RTSCast VenomDart 12` | The server rejects the cast even though 12 is in spell range. |
| `RTSMove 0 850 0` | Follow the selected soldier with **F** after it arrives. Soldier 12 becomes visible. Check `RTSHealth 12`. |
| `RTSMove 0 -2050 0` | On withdrawal the enemy mesh disappears. `RTSVisibility 12` briefly shows the last known position and tick. `RTSHealth 12` reports a missing target. |
| `RTSTreaty 2` | The alliance shares current sight, including the other team's base. Unit ownership stays separate. |
| `RTSTreaty 0` | Shared vision ends. Previously observed contacts outside personal sight become remembered. |

## Read the sight map

The lower-left map covers the central 7,200 × 7,200 cm of the reference battlefield. Positive Y is up. Each of the 24 × 24 squares samples the ground at its center. Dark squares are unexplored, muted blue squares were previously seen and teal squares are in sight. Mint dots are yours, amber dots belong to the other seat and pale dots mark deposits. Hollow markers are last sightings. The map is a guide. Exact 3D tests decide whether an entity appears, including outside the map.

- **Visible** entities have live meshes, labels and contextual interaction. Own units and structures remain visible. Deposits require sight and never reveal terrain.
- **Remembered** markers retain only the last type, position, ID and observation tick. Hidden movement or destruction does not update them. They vanish on expiry or when a scout sees the empty location. Rediscovery replaces a marker with the live entity.
- **Hidden** contacts have no marker. Unseen, expired and nonexistent IDs give the same visibility response. Explored terrain persists for the match.
- Scouts and completed buildings provide sight. Construction sites provide none. The authority checks visibility on attacks, ability casts and new gathering orders. Losing sight cancels pursuit and interrupts a pending cast with a refund. Previously applied effects continue. Pausing stops the memory clock.
- Observers retain an unrestricted view. Development diagnostics such as host position queries and raw snapshot inspection can still access the simulation. **Phase 6.6 does not provide network secrecy.** Clients still receive the shared snapshot. Phase 6.7 will filter outgoing data per connection.

## Example definitions

Both examples use the Alchemists faction and two named teams. They embed visibility settings in strategy Data Assets.

| Strategy | Mobile / building range | Memory | Allied sight | Occlusion |
| --- | --- | --- | --- | --- |
| [ScoutWatch](../Content/Strategies/ScoutWatch.uasset) | 1,400 / 1,000 cm | 40 ticks (2 s at 20 Hz) | Shared | None |
| [HighPass](../Content/Strategies/HighPass.uasset) | 3,000 / 1,000 cm | None | Private | A central wall from (−900, −100) to (900, 100), top Z = 350 cm |

In `bash play.sh strategy HighPass`, use `RTSVisibility 10` to check East worker 10. Enter `RTSTeleport 2 0 -1150 800` and query again after one tick. The higher West worker can see over the wall. Return it with `RTSTeleport 2 0 -1150 0`. Contact is lost immediately. These are host diagnostics for the example.

## Author a strategy

Duplicate a [strategy](Factions.md) under `/Game/Strategies`, set a unique strategy ID and expand **Visibility**. Enable it and set both ranges to 1–100,000 cm and memory to 0–7,200 ticks. Enable **Share Allied Sight** only with [diplomacy](Diplomacy.md) enabled. Sharing follows the current alliance and grants no command privileges. Older strategies leave visibility disabled.

Optional **Walls** accept up to 32 finite rectangles with each lower coordinate strictly below its upper coordinate and a finite absolute top Z. Walls block sight only. They are independent of mesh geometry and navigation obstacles. Distance is measured between 3D origins, inclusive of the radius. The sight segment starts and ends 100 cm above those origins. Touching the wall at or below its top blocks the ray.

Save and launch with `bash play.sh strategy YourStrategyId`. The editor test `RTS.Foundation.Visibility` checks both examples. Running it with `-RTSCreateVisibilityExamples` creates missing examples without replacing existing files.
