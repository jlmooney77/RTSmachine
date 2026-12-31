# Phase 7.7 — Multiplayer lobby and match configuration

[Player profiles](PlayerSessions.md) · [Reconnection](Reconnection.md) · [Testing](Testing.md#phase-77-multiplayer-lobby-and-match-configuration)

For a graphical start, choose **Multiplayer** in the [game library](MultiplayerUI.md). Open arena and Hidden crossing initialize both seats with Reference. The terminal launch below uses the original lobby defaults.

## Host a match

Use matching protocol 5 builds on all machines. From the project root on the host run

```bash
bash play.sh lobby
```

On the other machine join with the host's address. Use the second command if you want to watch without taking an open seat.

```bash
bash play.sh join 192.168.1.20
bash play.sh observe 192.168.1.20
```

Each machine runs one command. The first seated player leads the lobby. The leader sets the rules. Each commander selects their own faction. Both players must press **Ready** for the same setup before the leader selects **Start match**. No units deploy and no simulation time passes while waiting.

For a private match, [enroll two profiles](PlayerSessions.md#host-a-two-player-reference-match) first. Launch with `bash play.sh reserved lobby` and `bash play.sh reserved join HOST`. West and East follow the enrolled roster. Swapping seats and observing are disabled. A returning player authenticates again. Before launch a disconnect clears both approvals. After launch [normal match recovery](Reconnection.md) applies.

## Controls

Click a control or use the arrow keys and Enter. Space toggles readiness. On a gamepad use the D-pad and bottom face button (Xbox A). Dimmed choices are unavailable. The two rows identify the commander by their server-assigned player number. Open the Development console with **~** to use the same controls by name.

| Command | Who | Effect |
| --- | --- | --- |
| `RTSLobby Status` | Everyone | Show the setup revision, seats, readiness and rules. |
| `RTSLobby Map` | Leader | Cycle between Open field and Divide. |
| `RTSLobby Teams` | Leader | Cycle initial Dawn–Dusk relations through Hostile, Neutral and Allied. |
| `RTSLobby Fog` | Leader | Toggle fog of war. It starts on. |
| `RTSLobby Observers` | Guest leader | Close or reopen observation while nobody is watching. |
| `RTSLobby West` / `RTSLobby East` | Respective commander | Cycle the installed factions in the assigned seat. |
| `RTSLobby Swap` | Guest leader | Exchange occupied sides. Players keep their faction choices. |
| `RTSLobby Role` | Guest participant | A nonleader can observe. An observer can take an open seat. |
| `RTSLobby Ready` / `RTSLobby Wait` | Commander | Approve the current setup or withdraw approval. |
| `RTSLobby Start` | Leader | Launch once both seats approve. |

## Match rules

- The two layouts use the project's shipped `/Engine/Maps/Entry` level. Open field uses the reference arena. Divide adds a blocked rectangle at the center, from −650 to 650 cm on X and −180 to 180 cm on Y. Units must route around it. This is a navigation constraint on the prototype terrain.
- West commands Dawn and East commands Dusk. Both use the headquarters victory condition. The starting relationship uses the existing [diplomacy rules](Diplomacy.md). Each faction supplies its normal starting units, wallet, technology and abilities.
- With fog enabled each player receives its own sight and retained contacts. Observers see public match facts only. With fog off, the shared world is visible. Guest lobbies allow up to four observers during setup. A normal guest join with both seats occupied watches if observation is open.
- Map, team, faction, fog, observer policy and commander changes clear both approvals. The leader transfers to the remaining commander if the leader leaves during setup. Closing a listen host terminates the world.
- The server validates and deploys a candidate opening before replacing the waiting world state. A failed launch leaves the setup open. After a successful launch the lobby is locked. Reopen a new lobby to change settings.

## Scope

This is an opt-in two-human skirmish lobby. Direct practice, strategy, campaign, mission and sandbox launches keep their existing behavior. Use `-RTSLobby` on a native host, or `-RTSLobby -RTSProfiles` for a reserved host. Do not combine it with a strategy, mission, campaign, practice mode or faction overrides. Join by address. Public server discovery and host migration are outside this milestone.
