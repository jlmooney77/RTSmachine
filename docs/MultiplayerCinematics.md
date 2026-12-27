# Multiplayer cinematic playback

[Campaigns](Campaigns.md) · [Sequencer](Sequencer.md) · [Acceptance tests](Testing.md#phase-510-multiplayer-cinematic-playback)

## Try a shared opening

With UE_ROOT configured, run the following commands from the project root.

```bash
bash build.sh
bash play.sh host-campaign SharedApproach
```

Open a second terminal in the same directory and run `bash play.sh join 127.0.0.1`. For a LAN test use the host's LAN address. Both players need matching builds and content.

| Campaign | What to look for |
| --- | --- |
| [SharedApproach](../Content/Campaigns/SharedApproach.uasset) | A six-second Approach camera move with West and East captions. After a West victory, continue to CrossingGuard for a new three-second opening. |
| [JointWatch](../Content/Campaigns/JointWatch.uasset) | An intentionally missing optional sequence triggers two three-second tactical shots and Patrol captions. A West victory leads to RidgeGuard. |
| TwinVigil | Independent playback. One player can skip without stopping the other. |

The host waits for the roster. When the opening starts, press **Space**, Xbox **A** or PlayStation **Cross** on one machine. The counter changes to **1/2**. Repeating the input adds no votes. Vote on the other machine to skip together. If a player abstains, both cameras return at the scheduled end. A dedicated server has no vote.

## Console controls

| Command | Shared opening behavior |
| --- | --- |
| `RTSCinematicStatus` | Show waiting or voting status and camera state. |
| `RTSCinematicSkip`, `RTSCinematicCancel`, `RTSCameraReturn` | Submit one vote once playback starts. |
| `RTSSubtitles` | Toggle captions on this machine only. |
| `RTSCinematicPlay` | Shared openings play once per deployment. Retry the mission to see a new opening. |

The simulation continues during playback. Normal tactical controls are disabled while the camera is active. Mission results and campaign aborts interrupt the opening. Completion, skip and interruption restore each player's own camera and cursor. No vote changes a mission result, checkpoint or resource balance.

## Author an opening

In a campaign asset, expand **Opening Cameras**. Enable **Shared Playback** on the desired mission. Supply [valid fallback shots](CinematicRuntime.md) and optional [dialogue](Dialogue.md). Their combined shot duration defines the timeline. A [Level Sequence](Sequencer.md) must match that duration within 1 ms. If it cannot be played, that viewer uses the tactical shots on the same timeline. Each tactical view is relative to its own commander's starting focus.

Run `RTSCampaignValidate SharedApproach` with the campaign ID substituted, then test with separate game processes. The flag is off by default. Standalone play and unflagged openings keep local replay and skip behavior.

## Timing and recovery

The authority assigns a new opening ID and waits up to eight seconds for all participating controllers to prepare. It schedules playback 350 ms after the last acknowledgment. Each peer estimates the local start from server time and half its measured round trip, limiting the clock correction to 25 ms around the estimated arrival delay. Vote updates retain that start. This coordinates presentation across machines without guaranteeing identical rendered frames.

The server checks the opening ID and the sender's roster membership. Spectators cannot vote. A missing participant or readiness timeout interrupts the opening for everyone. A local watchdog releases the camera if the server's end message never arrives. Travel and retries discard the old opening ID. For diagnosis compare the `Shared opening clock` and `Shared opening end` log lines on both peers.
