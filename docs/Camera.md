# Phase 2.1 | Camera and input

See [cinematic cameras](CinematicCameras.md) for temporary camera ownership, skip controls and campaign shots.

[Project home](../README.md) · [Console reference](Diagnostics.md) · [Acceptance tests](Testing.md) · [Display and viewport testing](Display.md)

During [replay playback](ReplayViewer.md), the camera starts at the live view. Move the pointer away from the timeline to pan, orbit and zoom. Closing playback restores the original camera. Selection and movement orders remain disabled until you leave the viewer.

## First flight

Close the editor, build the editor target and reopen RTSmachine.uproject. Start a single-player session on the entry map using RTSMatch. Click the game viewport and close the console before using the keyboard. In development builds, a perspective grid gives you a reference around the starter. Use RTSGrid to inspect the meshes without grid lines. The center cross marks the focus. The orange X axis and green Y axis intersect at world XY zero. The grid follows the focus elevation. The lower readout reports centimeters and degrees.

Hold W, release it, then hold E for about one second. W now pans along the new view heading. Turn the wheel forward to zoom in. Press Home to return to the first entity type's configured spawn point. The camera does not follow a particular entity.

| Input | Action |
| --- | --- |
| W / S or up / down | Pan forward or backward relative to the current yaw |
| A / D or left / right | Strafe left or right |
| Shift plus pan | Increase keyboard or edge speed by 2.4 times |
| Middle mouse drag | Pull the grid with the cursor |
| Wheel forward / back | Zoom in / out around the focus |
| Q / E | Orbit left / right at 90 degrees per second |
| Page Up / Page Down | Tilt toward the horizon / toward overhead |
| Home | Reset focus, range, pitch and yaw |

Left-click and left-drag [select units](Selection.md). Right-click issues [movement orders](Movement.md) using the current focus plane. The camera uses native key state with the project's current input configuration. No custom input assets are required.

## Local console commands

| Command | Behavior |
| --- | --- |
| `RTSCamera` | Print focus, eye, angles, range and toggles under LogRTSCamera |
| `RTSFocus 1200 -600 400` | Set the absolute focus XYZ in cm and keep existing angles and range |
| `RTSResetCamera` | Same view reset as Home |
| `RTSEdgeScroll` | Toggle panning within 16 pixels of a viewport edge. [Saved locally](Settings.md), initially off |
| `RTSGrid` | Toggle the development grid, cross and readout. [Saved locally](Settings.md), initially on |

The host's RTSHUD panel is independent of the grid. Toggle RTSHUD if it obscures the center on a small viewport. The panel remains host-only. Each local camera can move during RTSPause. Pressing Home preserves the grid and edge choices. For keyboard-only testing, turn edge scrolling off so the pointer cannot introduce motion.

## Behavior and limits

- Initial yaw is 0° and pitch is −55°. Orbit keeps the focus fixed. Pitch stays between −85° and −25°. The perspective field of view is 75°.
- Range is the straight-line distance from the eye to the focus, initially 2,400 cm and bounded to 300–12,000 cm. A positive wheel unit multiplies range by 0.85. Pan speed scales with range. Diagonal movement is normalized.
- Keyboard and drag pan on the horizontal plane at focus Z. Use RTSFocus to change elevation. Pan clamps at the world edges. Explicit out-of-bounds focus requests are rejected. The eye can extend beyond the world box so a point on the boundary stays viewable.
- Grid spacing changes at 1,000 and 5,000 cm range. This HUD overlay is a visual aid. It does not implement terrain, collision, unit visualization or picking.
- The server sends the match bounds and starting focus to each owning player at login. Subsequent camera input stays local. There is no camera movement RPC or entity mutation.
- Keyboard and drag input require a focused game viewport with the console closed. Leaving the viewport ends the drag. Frame time for camera motion is capped at 100 ms to limit jumps after stalls.
