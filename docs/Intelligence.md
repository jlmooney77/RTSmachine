# Phase 6.7 — Intelligence and networking

[Visibility](Visibility.md) · [Diplomacy](Diplomacy.md) · [Snapshots](Snapshots.md) · [Acceptance checklist](Testing.md#phase-67-intelligence-and-networking)

The [AI planner](AIFramework.md) consumes current visible contacts from its own seat. It ignores remembered markers when selecting targets.

## Try the examples

Build the editor target, set `UE_ROOT` and run `bash play.sh strategy SilentWatch`. With a packaged Development game, set `RTS_ARCHIVE` to its archive root. Open the console with **~** after deployment and enter **`RTSRun SilentWatch`**. Repeat in a fresh `bash play.sh strategy FieldReports` game using the same script.

Both strategies use Alchemists and share vision while allied. They differ in the detail provided for visible units belonging to the other commander.

| Strategy | Foreign cargo | Foreign status effects | Expected result after VenomDart |
| --- | --- | --- | --- |
| [SilentWatch](../Content/Strategies/SilentWatch.uasset) | Withheld | Withheld | `Status #12 none` |
| [FieldReports](../Content/Strategies/FieldReports.uasset) | Type and amount | Reported | `Status #12 Venom stacks=1` |

The spell takes effect in both cases. An empty status list in SilentWatch means no status information was disclosed. Health and damage remain visible while the unit is in sight.

The [script](../Scripts/SilentWatch.rts) uses a host teleport to reveal the opposing soldier, then withdraws and tests allied sight. Inspect **LogRTS** for the following values in a fresh match.

| Stage | Live rows | Remembered contacts |
| --- | ---: | ---: |
| Opening | 8 | 0 |
| West soldier scouts at (0, 850, 0) | 14 | 0 |
| Scout returns home | 8 | 6 |
| After memory expiry | 8 | 0 |
| Allied sight | 16 | 0 |
| Treaty ends | 8 | 8 |

## Inspect a connection

- `RTSIntelligence` reports live rows, sight maps, remembered contacts and whether the shared GameState contains entities or a map. A deployed player in these examples should see `maps=1` and `shared=0`. A late observer should see `rows=0 maps=0 remembered=0 shared=0`. In a game without fog the private view is unavailable.
- `RTSNetEntities` lists records in the current snapshot. A remembered unit has no live row. Use `RTSVisibility 12` to inspect the last sighting.
- `RTSNetCompare` compares the caller's publication tick and digest with the corresponding server view. Wait for movement to settle before comparing. Different players can legitimately have different digests.
- `RTSNetReset` on a client rebuilds local presentation from received records. It does not fetch the full simulation.

## Author a strategy

Duplicate a strategy in `/Game/Strategies`, assign a unique ID and configure [Visibility](Visibility.md#author-a-strategy). Visibility automatically selects private replication for both seats. Under **Intelligence**, enable **Report Foreign Cargo** or **Report Foreign Statuses** as desired. Existing fog strategies default to withholding cargo and reporting statuses. Settings apply equally to visible enemies and allies. They do not change ownership or visibility. Launches with visibility disabled retain shared replication.

The editor test `RTS.Foundation.Intelligence` loads both examples. The flag `-RTSCreateIntelligenceExamples` creates missing assets when running that test. The examples use the existing strategy cook directory.

## What travels over the network

The server derives the seat from its player controller. A fog match publishes only public match facts on GameState, including the participant list, treaty offers and result. Each controller receives its own replicated Fast Array. Its header contains the seat's explored terrain, live IDs and unexpired sightings. Each remembered contact contains the last observed type, position, ID and tick. The other seat's map remains private even during an alliance.

A visible foreign unit can report its type, position, orientation, health and construction progress. Its production queue, rally orders, harvest destinations, attack target and fire timing are withheld. References to contacts outside the live set are removed, including from the player's own records. Rediscovery sends the current state. Loss of sight removes the row. Previously learned information cannot be recalled from a client.

Observers receive match facts only in fog matches. This changes the unrestricted observer behavior from Phase 6.6. A guest cannot reclaim a seat. A [verified returning player](Reconnection.md) receives the current owner-only view. A listen host still runs the authoritative simulation and can use host diagnostics. Use matching client and server builds. This milestone covers snapshot contents. It does not address traffic analysis or encrypted transport.
