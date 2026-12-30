# Phase 5.7 — Dialogue and subtitles

[Campaigns](Campaigns.md) · [Cinematic runtime](CinematicRuntime.md) · [Sequencer](Sequencer.md) · [Acceptance checklist](Testing.md#phase-57-dialogue-and-subtitles)

[Shared openings](MultiplayerCinematics.md) sample all captions from the coordinated clock, even if a player uses fallback shots. Subtitle visibility remains local.

## Play the examples

Run `bash build.sh` and then `bash play.sh campaign CheckpointRadio`. During the six-second camera approach the Scout reports on the road. After a quarter-second gap, Command replies. The panel shows the speaker above the line and disappears when the opening ends. Dialogue is text only.

Use `RTSCinematicPlay` to replay the opening while the mission is active. Run `RTSRun FinalStand`, then `RTSCampaignNext`. At the factory, the Engineer and Command exchange two lines during a regular tactical camera shot.

For a network test, run `bash play.sh host-campaign SilentRelay` and join from a second machine with `bash play.sh join HOST_IP`. Both players receive the West and East exchange after deployment. The example deliberately references MissingApproach so it uses fallback shots. Skipping or hiding subtitles on one machine leaves the other player's display alone. A match result interrupts the opening for both.

## Player controls

| Control | Effect |
| --- | --- |
| `RTSSubtitles` | Toggle and save captions locally. Adjust size in [Settings](Settings.md). The clock continues while text is hidden. |
| `RTSDialogueStatus` | Print the current line and speaker, even when hidden. Reports no active dialogue in gaps or after playback. |
| `RTSCinematicPlay` | Restart a finished or cancelled campaign opening from the first frame. |
| `RTSCinematicCancel` | Cancel the opening and clear the caption. |
| Space, Xbox A or PlayStation Cross | Skip the opening with the console closed. |

Subtitles default to on for each new controller. The toggle is local and is not saved to disk. A direct camera or sequence preview has no campaign dialogue. The game continues running during the exchange.

## Author a dialogue track

Open a campaign asset in Content/Campaigns. Expand **Opening Cameras**, select the mission and add entries to **Dialogue**. Times are seconds from the beginning of the whole opening, including any camera cuts. For example, CheckpointRadio uses these rows for FinalStand.

| Start Seconds | End Seconds | Speaker | Line |
| --- | --- | --- | --- |
| 0 | 2.75 | Scout | I can see the checkpoint. The road is clear. |
| 3 | 6 | Command | Secure the crossing. We need that road to reach the factory. |

- Leave Dialogue empty for a silent opening. Each opening supports up to 32 entries.
- Enter cues in time order. Each start is inclusive, each end exclusive. Times must be finite, nonnegative and have positive duration. Adjacent cues and gaps are allowed. Overlaps are rejected.
- Supply a speaker and line containing visible text. The limits are 48 and 240 UTF-8 bytes respectively. Avoid tabs, line breaks and control characters. The panel wraps at word boundaries and scales to fit the viewport.
- Fit every cue within the combined fallback shot duration. If a Level Sequence is present, keep it long enough for the final line. A sequence that ends too early triggers the fallback so the dialogue can finish.
- Save, run `RTSCampaignValidate ID`, and launch the campaign. Rebuild any packaged archive after editing the asset.

Sequencer uses the native playback position relative to the start of the sequence. Fallback shots use elapsed player time. A frame that crosses several boundaries shows only the line currently due. Checkpoints do not save partial dialogue.

## Regression checks

Run `bash regression.sh portable` for cue validation and timing, `bash regression.sh quick` for standalone replay and travel, and `bash regression.sh full` for two-player interruption. The package suite also runs the two dialogue checks. To check an existing archive, use the [archive test setup](Sequencer.md#check-an-existing-archive) with this last command.

```bash
python -B Tests/Regression/packaged.py dialogue
```

The report includes separate logs and screenshots for the checkpoint and factory. Inspect the speaker label, line contrast, wrapping and clearance above the skip prompt.
