# Phase 7.4 — Replay viewer

[Command history](CommandHistory.md) · [Acceptance tests](Testing.md#phase-74-replay-viewer) · [Camera](Camera.md)

## Watch a battle

Launch a standalone Development sandbox with `bash play.sh sandbox`. Open the console with **~**, run `RTSHistoryStart` and close the console. Select a unit and send it across the map. Let it move for several seconds. Run these commands individually.

```text
RTSPause
RTSHistoryStop
RTSHistorySave Trial
RTSStateHash
RTSReplay
```

Close the console. The bottom panel opens paused at the first recorded tick. Press **Space** to play. Drag the timeline to rewind, then press **Period** to advance one tick. Use **End** to close the viewer and run `RTSStateHash` again. The paused live match should have the same tick and hash. Use `RTSResume` to continue it.

To watch later, start the same scenario under the same profile and run `RTSReplayOpen Trial`. Opening a slot leaves the last in-memory recording intact. Use the slot name without its extension or path.

## Playback controls

| Action | Keyboard or mouse | Xbox Series S controller | Console |
| --- | --- | --- | --- |
| Open latest stopped recording | | | `RTSReplay` |
| Play or pause | Space or panel button | A | `RTSReplayPlay` / `RTSReplayPause` |
| Step back or forward | Comma / Period | D-pad left / right | `RTSReplayStep -1` / `RTSReplayStep 1` |
| Jump and pause | Click or drag the timeline | | `RTSReplaySeek 240` |
| Restart paused | Backspace or Restart | | Seek to the first tick |
| Change speed | [ and ] or 0.25× to 4× buttons | LB / RB | `RTSReplaySpeed 1.5` |
| Return to live play | End or Close | B | `RTSReplayClose` |

The panel shows seat, absolute tick, elapsed and total seconds, visible entity count, playback state and speed. `RTSReplayStatus` prints the inclusive tick range. Seek uses the absolute tick, which may start above zero. Playback pauses automatically at the end. Play from there starts over. The camera moves independently with the normal keyboard and mouse controls or the sticks. Move the pointer off the panel to use camera controls.

## Scope and troubleshooting

- Finish setup, close strategy menus, wait for cinematics to end and stop recording. Include at least one complete simulation tick. Network sessions cannot open the viewer.
- Use matching map, content, player ID, seat and visibility setup. For [mapped catalogs](Worlds.md), both the Unreal level package and layout ID must match the recording. Unknown seats and observers cannot open recordings. The viewer rebuilds entity positions and applies the recorded seat's current sight and intelligence rules on each seek. It does not reproduce the original camera, menus, audio or cinematic tracks.
- Treat recordings as private authority data. The file contains underlying simulation state, including hidden entities. The display filter does not protect the file itself. Open only trusted local files.
- If a file fails validation, try `RTSHistoryVerifyFile Trial` for diagnostics. Opening verifies the full recording synchronously, so long battles can take time to load.
- [Audio settings](Audio.md#mix-controls) apply to live and replay playback. Entering replay stops live sounds. Seeking clears active sounds and establishes a new baseline.
- Gameplay commands and selection are disabled during playback. `RTSStateHash` still describes the live game. Closing restores the camera and the prior running or paused state. Seeking cannot branch the match or overwrite a save.
