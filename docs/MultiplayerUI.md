# Phase 8.12 — Multiplayer interface

[Phase 8](Phase8.md) · [Game library](FrontEnd.md) · [Lobby controls](Lobby.md) · [Acceptance checks](Testing.md#phase-812-multiplayer-interface)

## Start a two-player match

Use the same build on both Windows PCs. For a local test, launch two separate game windows on one machine. With a Development Editor built and `UE_ROOT` set, run this command from the repository root in each terminal.

```bash
bash play.sh menu
```

1. On the host, select **Multiplayer** or press **M**. Choose **Open arena** and leave the game port at **7777** unless another game is using it. Click **Host lobby**. Wait until you see West occupied and East open.
2. On the second machine, choose **Multiplayer**, enter the host's LAN IPv4 address and the same port, then click **Join**. Use `127.0.0.1` or `localhost` only for two windows on the same PC. The screenshot uses a separate regression port.
3. The leader can change the map, relations, fog and observation policy. Each player can change their own faction. Changing the setup clears both approvals. For the first game, keep the hostile teams and Reference factions.
4. Both players select **Ready** or press Space. The leader selects **Start match**. The clock starts when the server accepts both approvals.
5. Follow the [headquarters walkthrough](Reference.md). Gather metal and energy, build a factory, train a soldier and destroy the opposing headquarters. Check for **Victory** and **Defeat** on the two screens.
6. Press **F10** or click **Library**. **Resume** keeps playing. **Leave** disconnects a client or closes the session for everyone if the host leaves. The match clock continues during this prompt.

![Network play with the Open arena setup and a local test address](images/NetworkPlay.png)

## Controls

| Action | Keyboard | Xbox / PlayStation |
| --- | --- | --- |
| Open Multiplayer from the library | M | X / Square |
| Cycle initial setup | Left or Right | D-pad Left or Right |
| Host | H | Y / Triangle |
| Join | J | A / Cross |
| Observe | O | X / Square |
| Back | Esc | B / Circle |
| Open leave confirmation | F10 | Hold View / Touchpad and press Menu / Options |
| Resume or leave | Esc or Enter | B / Circle or A / Cross |

Use the pointer to edit the address and game port. While editing, use the on-screen buttons. Host uses the port field and ignores the client address. Connect accepts dotted-decimal IPv4 or `localhost`. Enter the port separately as a decimal integer between 1 and 65535. Arbitrary travel options, hostnames, IPv6 and combined address-and-port strings are outside this interface.

## Recovery and seats

After losing the host, wait for Unreal to finish disconnecting. **Retry** or **R** repeats the previous connection role with the displayed address and port. Correct the fields first if necessary. A host must be listening again before Retry can succeed. You can also choose **Back**, start another lobby or join a different host. Connection details remain in memory for this run.

**Observe** requests a spectator seat. Guest lobbies admit observers only while allowed by the server. Guest commanders returning after launch may observe or be denied. They cannot reclaim an army by entering an old player number. For authenticated seat recovery use the existing [reserved session workflow](Reconnection.md). This screen uses direct connections. It does not enroll profiles, discover servers or provide matchmaking.

## Author a setup

The library discovers [multiplayer definitions](../Content/Multiplayer) independently of the single-player game list. The following presets start the same two-player headquarters lobby with different initial rules.

| Asset | Display title | Map | Fog | Observers |
| --- | --- | --- | --- | --- |
| [Arena](../Content/Multiplayer/Arena.uasset) | Open arena | Open field | Off | Open |
| [Crossing](../Content/Multiplayer/Crossing.uasset) | Hidden crossing | Divide | On | Closed |

Duplicate either **RTSMultiplayerDefinition** asset in `/Game/Multiplayer`. Choose a unique **Room Id**, a title of 1–36 characters, and initial values for **Divide**, **Fog** and **Observers**. Save and run **Window → RTS Workspace → Validate all**. Restart the library and choose **Change setup**. The host resolves the preset locally and initializes both seats with the [Reference faction](../Content/Factions/Reference.uasset). The lobby remains authoritative. Direct command-line lobby launches retain their original defaults.

## Automated checks

Run `bash regression.sh presentation`. The portable tests exercise the address and port parsers. `RTS.Foundation.MultiplayerUI` checks asset discovery and validation. The [two-process regression](../Tests/Regression/full/multiplayer-ui.sh) drives Slate shortcuts, activates the lobby controls, runs the existing automated reference match, compares the result and final snapshot, then exercises host leave and client retry. Inspect `full-multiplayer-ui/host.txt` and `client.txt` in the regression report directory. The exercise uses loopback. See [manual checks](Testing.md#phase-812-multiplayer-interface) for actual devices and separate machines.
