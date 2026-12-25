# Display and viewport testing

The [reference panel](Reference.md) centers a 1280 × 720 logical layout using the smaller viewport scale. Button drawing and hit testing share the same coordinates. Portable tests check 4:3, 16:9 and ultrawide hit regions. The rendered match runs at 1600 × 900. The separate display matrix below covers the sandbox.

[Camera controls](Camera.md) · [Multiplayer](Multiplayer.md) · [Acceptance tests](Testing.md)

**16:9 is the current test reference.** The [camera adapter](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSCamera.cpp) sets a 75° field of view. It does not explicitly lock the viewport to an aspect ratio. Movement and multiplayer use 1600 × 900. The [display stage](../Tests/Regression/full/display.sh) covers every size below.

## Automated checks

Close Unreal Editor and run `bash regression.sh full --timeout full-display=600`. Each case starts a new offscreen DX11 window with forced resolution. The stage requires the requested viewport and HUD canvas dimensions, a camera focus within one pixel of center, and four edge rays that project back to their original pixels on the focus plane. It also checks center picking, toggling, reverse drag, type selection and separation of the host, selection, network and grid panels.

Inspect `Saved/Regression/<run>/full-display/<width>x<height>/` for engine logs and `Saved/Screenshots/WindowsEditor/` captures. The first failing size stops the stage. When both diagnostics are enabled, the network overlay sits above the camera caption.

## Resolution matrix

| Viewport | Aspect | Purpose |
| --- | --- | --- |
| 1280 × 720 | 16:9 | Smallest tested viewport and convenient two-window test size |
| 1600 × 900 | 16:9 | Automated reference for [movement](../Tests/Regression/full/movement.sh), [selection](../Tests/Regression/full/selection.sh) and the [rendered client](../Tests/multiplayer.sh) |
| 1920 × 1080 | 16:9 | Candidate baseline for the Phase 3 interface |
| 2560 × 1440 and 3840 × 2160 | 16:9 | Scaling and readability checks |
| 1920 × 1200 | 16:10 | Taller-viewport check |
| 3440 × 1440 and 5120 × 1440 | Ultrawide | Framing, edge scrolling and competitive visibility checks |

## Check a viewport

Use New Editor Window (PIE) and set the play window size in the editor's Play settings. For a standalone game window use launch arguments such as `-windowed -ResX=1920 -ResY=1080`. Record the actual viewport dimensions, display scaling and window mode.

- [ ] Inspect the grid, entity labels, host panel, selection count and network overlay together. Check that text remains readable and controls do not clip or overlap.
- [ ] Pick vehicles near all four edges and at the center. Drag in both directions. Verify selection rings stay aligned after resizing, orbiting and zooming.
- [ ] Right-click known grid intersections. Compare destinations before and after resizing. Check edge scrolling only while the intended viewport has focus.
- [ ] Compare the same camera position and zoom on both clients. Record differences in visible world area before choosing an ultrawide policy.

Offscreen checks leave physical DPI scaling, interactive resizing, input focus, text readability and competitive framing for manual review. Record new results in [development status](DevelopmentStatus.md) before promoting a proposed size to a supported configuration.
