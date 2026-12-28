# Phase 6.5 — Diplomacy and teams

[Strategy roadmap](Phase6.md) · [Faction setup](Factions.md) · [Acceptance checklist](Testing.md#phase-65-diplomacy-and-teams)

## Try a treaty

With UE_ROOT configured and the editor target built, run `bash play.sh strategy TreatyTrials`. After both bases deploy, open the console with **~** and enter **`RTSRun TreatyTrials`**. In practice the passive East seat mirrors West's offers. The [example script](../Scripts/TreatyTrials.rts) demonstrates a truce that blocks VenomDart, then an alliance. It uses the host teleport diagnostic to bring worker 2 within support range of East soldier 12. Check the log for Sanctuary, a return to hostility and finally a victory with two player IDs. Start a fresh game to experiment manually.

For multiplayer run `bash play.sh host-strategy TreatyTrials` on West and `bash play.sh join` in a second shell on the same machine. Supply the host address after `join` on a separate computer. Both players need the same build. Each player enters their own offer.

| Command | Effect |
| --- | --- |
| `RTSDiplomacy` | Inspect the current agreement, West and East team IDs, player IDs, offers and whether joint victory is allowed. |
| `RTSTreaty 0` | Resume hostilities. Attacks and offensive casts are permitted across teams. |
| `RTSTreaty 1` | Offer neutrality. Neither side can attack or cast abilities on the other. |
| `RTSTreaty 2` | Offer alliance. Allies can heal, protect and cleanse one another within normal range. |
| `RTSTreaty 3` | Offer to finish the match with both teams victorious if the strategy permits it. |
| `RTSOutcome` | Check the local result. A shared win lists both player IDs. |

The lower of the two offers determines the agreement. For example, West offers 3 and East offers 2. They become allies and the game continues until East also offers 3 or a headquarters falls. Lowering an offer below the agreement resets both offers to that lower level. This prevents automatic renewal from old consent. A queued offer takes effect on a simulation tick. While paused, the host can use `RTSStep` to advance one tick. Check `RTSDiplomacy` after replication.

## Rules and scope

- Each reference seat leads one named team. The two teams can use the same faction. Orders, unit selection, storage, research and resources stay with the owner. An alliance grants support targeting. [Visibility strategies](Visibility.md) may also share sight. Spectators can inspect the agreement.
- A truce stops hostile pursuit before the next shot. A cast that loses its legal target is interrupted and its reservation refunded. Effects already applied continue until expiry or cleansing. Diagnostic damage commands bypass ordinary targeting.
- Both headquarters must survive the ratification tick. Losing one still awards the other side a solo win. Losing both produces a draw. Alliance alone never awards victory. A joint win freezes the match just like elimination.
- Existing strategies default to diplomacy disabled. Missions, campaigns and ordinary sandbox launches retain their existing rules. Larger teams, shared command and a negotiation panel are outside this milestone.

## Author a strategy

Duplicate a strategy Data Asset under `/Game/Strategies`, give it a unique Strategy ID and select two registered factions. Expand **Diplomacy**, enable it, and set each seat's **Team ID**. Use distinct case-insensitive IDs of 1–64 ASCII letters, digits or underscores beginning with a letter. Choose Hostile, Neutral or Allied for **Initial** and set **Shared Victory** to allow or reject offer 3. Save and launch using the new strategy ID. The server validates the definitions before deployment.

| Example strategy | West | East | Initial | Shared victory |
| --- | --- | --- | --- | --- |
| [TreatyTrials](../Content/Strategies/TreatyTrials.uasset) | Dawn | Dusk | Hostile | Enabled |
| [BorderTruce](../Content/Strategies/BorderTruce.uasset) | River | Hill | Neutral | Disabled |

Both examples use Alchemists. In BorderTruce either player can enter `RTSTreaty 0` to begin combat. The editor automation test `RTS.Foundation.Diplomacy` checks both saved assets. Running that test with `-RTSCreateDiplomacyExamples` creates missing examples without overwriting existing assets.
