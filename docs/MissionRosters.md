# Mission rosters and player configuration

[Launch missions](Missions.md) · [Definition fields](MissionDefinitions.md) · [Phase 4 plan](Phase4.md)

Schema 2 lets each player start with a base, named units, deposits, a camera focus and a resource balance. It uses the existing fixed-tick simulation. The two examples use the same Entry map and headquarters rules as the [reference match](Reference.md).

## Play the examples

Use Git Bash or MSYS in the project root. Close the editor before building. For a previously packaged game set `RTS_ARCHIVE` to the folder containing `Windows/RTSmachine.exe` and skip the editor build.

```bash
export UE_ROOT="C:/Users/JohnM/Epic Games/UE_5.9"
bash build.sh
bash play.sh mission Frontier
```

**Frontier** gives you West. East owns an operating factory, two additional workers and a larger stockpile. The passive player takes no independent actions. Gather, build a factory, train a soldier and destroy the opposing headquarters. Use **Base** or Home to return to your starting view. The [reference walkthrough](Reference.md#play-through-the-match) explains the orders. The numerical IDs in the Reference script assume a 16-entity start and will target the wrong units in Frontier.

**TwinBases** needs two human connections. Close Frontier and run `bash play.sh host-mission TwinBases`. In a second terminal with the same environment run `bash play.sh join`. An ordinary solo launch stays at the waiting screen. The host receives West and the second commander East. Additional players observe. A player can also request an observer connection using `127.0.0.1?SpectatorOnly=1` as the join address. Frontier declines observers.

| Starting assets | TwinBases, both sides | Frontier West | Frontier East |
| --- | ---: | ---: | ---: |
| Metal / Energy available | 500 / 250 | 500 / 250 | 800 / 400 |
| Headquarters | 1 | 1 | 1 |
| Workers | 3 | 3 | 5 |
| Depots | 1 | 1 | 1 |
| Factories | 0 | 0 | 1 |
| Metal deposits | 2 × 400 | 2 × 400 | 2 × 400 |
| Energy deposits | 1 × 200 | 1 × 200 | 1 × 200 |

## Create a variant

1. In **Content → Missions**, duplicate [Frontier](../Content/Missions/Frontier.uasset). Give the copy and its **Mission Id** a unique name such as `NorthWorks`. Set a descriptive display name.
2. Keep **Schema Version** at 2. Leave **Headquarters Match** enabled to use the two-player command panel, native type catalog and headquarters victory rule. Keep both starters at key 12. Use [TwinBases](../Content/Missions/TwinBases.uasset) as a symmetric template.
3. On West, set **Camera Home** to (20, −1550, 0). This is the focus point in world centimeters. The starter position independently locates the headquarters.
4. In **Starting Resources**, change key 1 to 900 and key 2 to 350. Omitted keys inherit catalog defaults. A value of zero explicitly grants zero. The native limits are 2,000 Metal and 1,000 Energy. Starting units cost nothing.
5. In **Additional Entities**, add `WestSoldier` with type 5 at (−700, −1600, 0). Use zero for **Deposit Stock**. Select **Passive** on East for a solo scenario or clear it for two players. Save.
6. Launch `bash play.sh mission NorthWorks` for the passive variant. Open the host console and run `RTSMissionRoster`, `RTSMissionValidate` and `RTSCamera`. Find `westsoldier` in the bindings. Use its number with `RTSPosition`. Confirm the new balances and press Home after panning.

## Placement and admission rules

- One to eight slots, at least one human. Each slot has one persistent, non-deposit starter and up to 127 additional placements. A placement inherits its slot owner. Deposits remain harvestable under the existing [gathering rules](Harvesting.md).
- Slot, starter and additional entity IDs share a case-insensitive namespace. Entity bindings record the deployment IDs. A destroyed entity retains its original binding for diagnostics. Use `RTSPosition` to check whether it still exists.
- A positive **Deposit Stock** replaces the catalog amount for one deposit. Zero uses the catalog amount. Negative stock, positive stock on non-deposits, invalid type keys and out-of-bounds placements fail validation.
- Structures and deposits occupy XY columns. Placement checks use the configured navigation clearance plus each object's half-width. Headquarters use 145 cm, other stationary objects without building footprints use 120 cm. Mobile centers separated vertically by more than the clearance can share XY. Map obstacles, headquarters and completed construction footprints share a 32-barrier limit.
- With **Headquarters Match** off, schema 2 uses the ordinary catalog and sandbox HUD. Select a persistent starter from that catalog. Mission-specific objectives and the mission UI are planned separately.
- The server reserves human seats in login order, skipping passive seats. The clock stays at zero until the last human arrives. All accounts and entities appear together at tick 1 in slot order, starter first. The server rejects partial deployments. Disconnected seats remain assigned. Restart the session to reset assignments.
- `RTSMissionRoster` is a development host diagnostic. It shows both sides' balances, modes, owners and named entity IDs. Ordinary remote clients receive their own balance and the existing entity and outcome snapshots.
