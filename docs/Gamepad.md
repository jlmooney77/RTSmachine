# Phase 4.12 — Gamepad Support

[Roadmap](Roadmap.md) · [Phase 4](Phase4.md) · [Current controls](Controls.md) · [Acceptance checklist](Testing.md#phase-412-gamepad-support-planned)

**Planned after Phase 4.11 and before Phase 5.** The goal is to launch the packaged game, use its menus, finish [all three integrated missions](MissionIntegration.md) and exit using only a gamepad. This includes mission selection and restart without a developer console or launch arguments.

Target Xbox One and Series controllers, DualShock 4, DualSense and compatible third-party devices on Windows, macOS and Linux. Verify USB and Bluetooth separately where available. Track results by device and platform. These are desktop targets. Console builds are outside this milestone.

## Delivery plan

| Step | Deliverable | Check |
| --- | --- | --- |
| 4.12.0 | Enhanced Input actions and mapping contexts | Existing mouse and keyboard orders still work. |
| 4.12.1 | Detection, reconnection and input switching | A deliberate input changes prompts. Stick drift does not. |
| 4.12.2 | Analog pan, rotation and zoom | Speed scales with deflection and respects camera limits. |
| 4.12.3 | Center reticle and adjustable targeting assistance | Highlight the intended target as the camera moves. |
| 4.12.4 | Single, radius, visible and type selection | Only eligible owned units enter the selection. |
| 4.12.5 | Context-sensitive orders | Show the intended order before confirmation. |
| 4.12.6 | Radial menus, placement and production | Construct a factory, train a unit and set a rally point. |
| 4.12.7 | HUD prompts and menu navigation | Reach mission selection, settings, restart and exit from the controller. |
| 4.12.8 | Remapping and accessibility | Persist dead zones, sensitivity, inversion, hold timing and assistance. |
| 4.12.9 | Multiplayer and desktop integration | Mix controller and mouse clients while preserving server authority. |
| 4.12.10 | Regression and physical acceptance | Record controller-only wins and platform results. |

## Proposed defaults

Move the map under a fixed center reticle. Highlight the candidate under it and preview the action. Hold Select to grow a selection circle and release to commit. Cancel backs out of the current interaction before clearing selection.

| Xbox | PlayStation | Action |
| --- | --- | --- |
| Left stick | Left stick | Pan or navigate a menu |
| Right stick | Right stick | Rotate horizontally and zoom vertically |
| A | Cross | Select, hold for a group, open a building menu or confirm |
| B | Circle | Cancel, go back or deselect |
| X | Square | Issue the previewed contextual order |
| Y | Triangle | Use a special action when available |
| LB / RB | L1 / R1 | Select all owned units / owned units in view |
| LT | L2 | Hold for faster panning |
| RT | R2 | Cycle unit types within the selection |
| Left stick click | L3 | Allied ping when available |
| Right stick click | R3 | Focus the selection |
| D-pad up / down | D-pad up / down | Commander menu / cycle armies |
| D-pad left / right | D-pad left / right | Cycle bases / focus the latest alert |
| Menu | Options | Open the game menu |
| View | Touchpad click | Show mission objectives |

Offer a remappable fallback for missing buttons. Reserve pings, special abilities and army shortcuts until the underlying gameplay supports them. Hide unavailable actions. In menus, use the stick or D-pad to highlight a choice and confirm explicitly. Suppress battlefield orders until the menu closes. Opening a remote menu must leave the server clock running.

## Input and authority

Map physical inputs to shared actions in Unreal Enhanced Input. Keep camera, targeting assistance and menu focus local. Use the [existing order transport](Architecture.md#client-presentation-and-order-transport) for entity IDs and world positions. The server checks ownership, target validity, capabilities and match state for every order.

- A worker targeting a deposit gathers. A loaded worker targeting storage delivers.
- A soldier targeting an enemy attacks. Mobile units targeting terrain move.
- A worker's radial menu begins construction. Preview the site under the reticle, then confirm or cancel placement.
- A factory's menu offers training, cancellation and rally placement. Show costs and availability before confirmation.

Clear held actions on disconnect or focus loss. Restore navigation on reconnect without replaying the last order. Keep keyboard and mouse available throughout.

## Automated coverage

1. Test stick thresholds, tap versus hold, radius selection, target priority and contextual orders with deterministic inputs.
2. Inject input through Unreal mappings to check menu focus, prompt changes, cancellation, reconnection and remapped actions.
3. Exercise all three packaged missions through controller navigation. Verify the same victory rules as the existing scripted runs. Scripts alone cannot verify input routing.
4. Compare accepted orders and final snapshots in mixed-input dedicated sessions. Include rejected orders against another player's units.
5. Run existing keyboard and mouse regression checks alongside the new cases. Record [physical controller checks](Testing.md#phase-412-gamepad-support-planned) separately.
