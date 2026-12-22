# Display and viewport testing

[Camera controls](Camera.md) · [Multiplayer](Multiplayer.md) · [Acceptance tests](Testing.md)

**16:9 is the current test reference.** The [camera adapter](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSCamera.cpp) sets a 75° field of view. It does not explicitly lock the viewport to an aspect ratio. The rendered tests use 1600 × 900. Other sizes need separate validation.

## Resolution matrix

| Viewport | Aspect | Purpose and status |
| --- | --- | --- |
| 1280 × 720 | 16:9 | Proposed minimum and convenient two-window test size |
| 1600 × 900 | 16:9 | Automated reference for [movement](../Tests/Regression/full/movement.sh), [selection](../Tests/Regression/full/selection.sh) and the [rendered client](../Tests/multiplayer.sh) |
| 1920 × 1080 | 16:9 | Proposed baseline for the Phase 3 interface |
| 2560 × 1440 and 3840 × 2160 | 16:9 | Proposed scaling and readability checks |
| 1920 × 1200 | 16:10 | Proposed taller-viewport check |
| 3440 × 1440 and 5120 × 1440 | Ultrawide | Proposed framing, edge scrolling and competitive visibility checks |

## Check a viewport

Use New Editor Window (PIE) and set the play window size in the editor's Play settings. For a standalone game window use launch arguments such as `-windowed -ResX=1920 -ResY=1080`. Record the actual viewport dimensions, display scaling and window mode.

- [ ] Inspect the grid, entity labels, host panel, selection count and network overlay together. Check that text remains readable and controls do not clip or overlap.
- [ ] Pick vehicles near all four edges and at the center. Drag in both directions. Verify selection rings stay aligned after resizing, orbiting and zooming.
- [ ] Right-click known grid intersections. Compare destinations before and after resizing. Check edge scrolling only while the intended viewport has focus.
- [ ] Compare the same camera position and zoom on both clients. Record differences in visible world area before choosing an ultrawide policy.

A successful reference run establishes behavior at that size only. Record new results in [development status](DevelopmentStatus.md) before promoting a proposed size to a supported configuration.
