# Phase 5.5 — Cinematic runtime

[Camera settings](CinematicCameras.md) · [Controls](Controls.md) · [Acceptance checklist](Testing.md#phase-55-cinematic-runtime)

The local controls below apply to independent openings. For [shared openings](MultiplayerCinematics.md), skip and cancel submit one vote per commander. Only the server ends playback.

Optional [dialogue and subtitles](Dialogue.md) follow campaign playback. Direct camera and sequence previews run without campaign text.

## Play SignalHeights

Build with `bash build.sh` and launch `bash play.sh campaign SignalHeights`. The opening looks down on FinalStand for three seconds, cuts to an oblique view for two seconds and finishes with a closer two-second shot. Each shot uses the focus at playback start. The camera returns directly to the saved tactical view.

Open the console and run `RTSCinematicPlay`. Close the console and press Space, Xbox A or PlayStation Cross to skip the entire sequence. Check `RTSCinematicStatus` for the last state and shot number. To cancel from the console use `RTSCinematicCancel` or `RTSCameraReturn`. A second cancellation has no effect. Play while busy is rejected.

To see interruption, enter these commands separately within seven seconds.

```text
RTSCinematicPlay
RTSRun FinalStand
```

The scripted result interrupts playback. Use `RTSCampaignNext` to enter IndustrialExpansion and watch two shots lasting two seconds each. Replay is available while the current mission is active and has an opening.

## Play TwinVigil

Run `bash play.sh host-campaign TwinVigil` and connect a second player with `bash play.sh join HOST_IP`. Both players receive the opening once the roster fills. Skip on one machine and leave the other playing. Each player controls their own camera. The simulation continues, and a result or campaign abort interrupts any remaining multi-shot opening. CrossingGuard has no opening to replay.

## Author a sequence

In the campaign asset, edit **Cinematics → Opening Cameras**. The existing camera is shot one. Add **Follow Up Shots** in playback order using the same [angle, range, field of view and duration limits](CinematicCameras.md#author-a-campaign). Use one opening per mission, up to 16 shots total and at most 60 seconds per opening. Run `RTSCampaignValidate ID` before launch. Any invalid shot rejects the campaign.

Cuts are instantaneous. Time left over at a cut advances the next shot, even across several cuts in a long frame. A simulation pause leaves the local camera clock running. Playback never issues orders, changes the simulation clock or advances the campaign.

| Status | Meaning |
| --- | --- |
| Idle | No playback since camera setup |
| Playing | Local controller owns the cinematic view |
| Completed | Final shot elapsed |
| Skipped | Player used the keyboard or controller shortcut |
| Cancelled | Player returned through the console |
| Interrupted | Mission result, abort or camera lifecycle ended the sequence |

Returning restores the original focus, orientation, distance, cursor and tactical input. Single-shot previews retain their previous timeout behavior on match results. Travel and teardown release the view. Checkpoints restart the opening on deployment and do not save playback time. An optional [Level Sequence](Sequencer.md) can replace the opening shots. Coordinated multiplayer skips remain a later milestone.
