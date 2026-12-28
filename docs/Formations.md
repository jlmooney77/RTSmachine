# Phase 6.10 — Formations

[Strategy roadmap](Phase6.md) · [Navigation](Navigation.md) · [Selection](Selection.md) · [Acceptance tests](Testing.md#phase-610-formations)

## Watch a group cross the pass

From the repository root, use `UE_ROOT` for a built editor or set `RTS_ARCHIVE` to a Development archive. Launch a fresh practice match for each example. Open the console with **~** after the two headquarters appear.

| Launch | Console | Destination of workers 2, 3 and 4 in XY centimeters |
| --- | --- | --- |
| `bash play.sh strategy LinePass` | [RTSRun LinePass](../Scripts/LinePass.rts) | (0, 900), (−300, 900), (300, 900) |
| `bash play.sh strategy WedgePass` | [RTSRun WedgePass](../Scripts/WedgePass.rts) | (0, 1100), (−300, 800), (300, 800) |

Each script selects three workers and forms up around (0, −1000). At 20 Hz the group receives its crossing order after 3.75 simulation seconds. Watch the wings narrow through the gap and spread out again around (0, 900). The gap measures 440 cm between the marked walls. The planner reserves 160 cm on each side, leaving 120 cm for unit centers.

The HUD shows the current pattern and slot spacing. The scripts enable the host route overlay and print the waypoints, final positions and idle routes in **LogRTS**. Use `RTSNavigation` to toggle the overlay and `RTSFocusSelection` to recenter the camera.

## Command a formation

In fresh LinePass practice enter one command at a time. The following orders send a column through the pass and queue a wedge farther north.

```text
RTSSelect 2
RTSAddSelection 3
RTSAddSelection 4
RTSFormation Column
RTSMove 0 900 0
RTSFormation Wedge
RTSQueueMove 0 1800 0
RTSRoutes
```

You can also drag-select mobile units, right-click open ground to move and Shift-right-click to queue. The mode applies to future group moves for this commander. Changing it does not change a route already issued. Use `RTSStop` to discard the selected units' routes.

| Mode | Layout |
| --- | --- |
| `Default` | Use the strategy's starting pattern. |
| `Line` | Spread across the direction of travel, filling central slots first. |
| `Wedge` | Place the tip first, then alternate the two wings one row farther back per pair. |
| `Column` | Place one unit behind the next along the travel direction. |
| `Free` | Preserve current XY offsets using the original group movement rules. |

## How orders resolve

- Select 2–64 owned mobile units for a formation. Single-unit moves and contextual actions use the existing controls. A stationary member or busy builder prevents the formation order from taking effect.
- The server centers the pattern on the requested XY destination and faces it along the direction from the group center. A zero-length direction faces +Y. Queued legs use the previous route endpoints. Each member keeps its assigned flight or ground height.
- Slots go to the closest remaining member by horizontal distance. The lower entity ID wins a tie. The server validates the whole set before replacing or extending any route. A blocked slot, invalid member or queue overflow preserves the existing routes.
- Units travel independently at their own speeds. A unit follows moving traffic toward a shared exit, then tries a detour if the obstruction stalls. The formation can stretch or compress in transit. A later loss, stop or obstruction affects individual routes. Issue another group order to close gaps after losses.
- Snapshots carry the strategy default and spacing. Only the issuing commander receives the order confirmation. Existing strategies keep their original movement unless formations are enabled.

## Author a strategy

Duplicate [LinePass](../Content/Strategies/LinePass.uasset) or [WedgePass](../Content/Strategies/WedgePass.uasset) in `/Game/Strategies` and assign a unique strategy ID. Both examples use Reference for West and East. Enable [Navigation](Navigation.md#author-a-strategy), then edit **Formation**.

| Field | Accepted values |
| --- | --- |
| Enabled | Opt in for this strategy. |
| Pattern | Line, Wedge or Column, ignoring case. |
| Slot Spacing Cm | At least twice Navigation's Spacing Cm and at most 2,000 cm. Both examples use 300 cm with 90 cm traffic spacing. |

The editor test `RTS.Foundation.Formations` loads both assets. Use `-RTSCreateFormationsExamples` with that test to create missing examples. Rebuild both multiplayer peers and recook after editing.
