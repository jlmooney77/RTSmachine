# Phase 8.9 — Command HUD

[Phase 8](Phase8.md) · [Game definitions](GameDefinitions.md) · [Controls](Controls.md) · [Acceptance tests](Testing.md#phase-89-hud)

The command HUD is an optional presentation asset. It displays a player's mission, funds, selection, current target and available orders. Two example games share the same three [integration missions](MissionIntegration.md). Each example uses a different HUD. The selected profile changes presentation only.

[Tactical Lab and Survey Lab](TacticalMap.md) add a map to these HUDs. Select a Tactical Map asset on the game profile to enable camera and order input on the grid.

Use [F7 settings](Settings.md) to override compact sizing and increase contrast. The same layout controls tactical map input and drawing.

[Ledger](DynamicInterfaces.md) enables the dynamic layout for catalog games. It shows three resources per page and uses authored labels and hints for desktop and controller orders.

## Start a game

From the project root with `UE_ROOT` set to Unreal Engine 5.9, run

```bash
bash build.sh
bash play.sh menu
```

Select **Command Lab** or **Compact Lab**. Choose **Defense**, **Industry** or **Patrol** and select **Play scenario**. Click **Library** or press **F10** to return. Direct launches below skip the library. The scenarios start running immediately.

| Game | HUD | Appearance |
| --- | --- | --- |
| [Command Lab](../Content/Games/CommandLab.uasset) | [Field Orders](../Content/HUDs/FieldOrders.uasset) | Teal controls and health bars for nearby on-screen units |
| [Compact Lab](../Content/Games/CompactLab.uasset) | [Compact Orders](../Content/HUDs/CompactOrders.uasset) | Amber controls at 85% scale, health bars for selection and target only |

## Win Defense

```bash
bash play.sh game CommandLab Defense
```

Two raiders are attacking factory #3. Orders take effect on simulation ticks. Give both guards their orders promptly.

1. Click **Next** to select soldier #1. Check that the target is #4. Click **Attack**.
2. Click **Next** to select soldier #2. Click **Next target** until the target reads #5, then click **Attack**.
3. Keep the factory alive until Relief expires after about 30 seconds. The result banner should show **Victory** and `LineHeld`. The order buttons disappear when the match ends.

![Field Orders showing soldier 2 targeting raider 5](images/FieldOrders.png)

## Win Industry

```bash
bash play.sh game CompactLab Industry
```

1. Click **Next** to select worker #1, then **Gather** for Metal #2. The worker returns cargo to the depot automatically. Wait for the delivery objective to reach 100 Metal and unlock construction.
2. Choose **Build Factory**, then click clear ground above and to the left of the worker, away from the depot and deposit. A colored outline shows the server's placement check. If the site is blocked, choose **Build Factory** again and try a different spot. Select **Confirm site** when the preview is valid.
3. Wait for construction to finish. Click the new factory or use **Previous** from the worker to select #4. Click **Train** once. The queue shows training progress. The soldier must finish before the deadline for `IndustryOnline`.

![Compact Orders showing the worker, resource deposit, delivery progress and available actions](images/CompactOrders.png)

## Win Patrol

```bash
bash play.sh game CommandLab Patrol
```

Click **Next** to select the scout. Click **Move**, then the ground at the tip of the Ridge marker. Wait for Beacon to appear. Repeat for Beacon and Extraction. Follow the active marker in order to earn `PassSecured`. Press **Home** to reset the camera if you lose the route.

![Patrol showing the active Beacon checkpoint](images/PatrolHUD.png)

## Controls and feedback

| Control | Behavior |
| --- | --- |
| Previous / Next | Cycle owned, selectable entities by ID. Clicking an owned model also selects it. |
| Next target | Cycle eligible visible targets. The target card shows the name, ID and current health or remaining stock. |
| Attack / Gather / Deliver | Use the displayed target. A worker carrying cargo can cycle to an owned depot. |
| Move / Set rally | Choose the command, then click ground. Right-click cancels a pending tool. |
| Build / Confirm site / Dismiss | Preview an authored building type, submit a valid site or discard the preview. Select an unfinished site to cancel construction. |
| Train / Refund last / Clear rally | Queue the factory product, cancel the newest queued order or remove its rally point. Train disappears at capacity. |
| Focus / Stop / Clear | Center on the selection, stop an order or clear the selection. Multiple selection provides group controls. |
| O | Page through objectives, hide them or bring them back. |
| WASD / wheel | Pan and zoom. Existing [gamepad controls](Gamepad.md) remain available. Returning to mouse input restores the pointer controls. |

The top strip shows mission state and the player's resource balance. In standalone play, the orders area shows the cost of the selected construction or training action when a price is available. The left panel shows progress and timers in simulation ticks. The example missions run at 20 ticks per second. Temporary notices appear above the controls. The diagnostic command `RTSHUD` controls the legacy debug panel. It does not select a command HUD.

## Author a profile

1. In Unreal Content Browser duplicate **Content → HUDs → FieldOrders**. Change **Hud Id** to a unique ID such as `MyOrders`. Use 1–64 letters, digits or underscores starting with an ASCII letter.
2. Choose a light, opaque **Accent**. Use linear RGB components between 0 and 1 and luminance of at least 0.25. Enable **Compact** for the smaller layout. Disable **World Health** to limit bars to the selection and target. With World Health enabled the HUD caps incidental bars at 64.
3. Set **Construction Key** to a positive, buildable type from the game's catalog. The examples use 4 for Factory. A missing or non-buildable type leaves the build action unavailable on the standalone authority. One profile offers one building type.
4. Duplicate **Content → Games → CommandLab**. Assign a unique **Game Id** and display name. Under **Presentation → Command HUD**, select the new asset. Leave that field empty to retain the game's previous interface.
5. Save both assets. In **Window → RTS Workspace** refresh, select the game and check **Related** for the HUD. Run **Validate all** and `bash validate-content.sh`. Test from the library. Repackage after editing cooked content.

The example assets are included. To recreate missing examples in a Development Editor run `RTS.Foundation.CommandHUD` with `-RTSCreateHUDExamples`. Existing packages are preserved.

## Authority and tests

The [panel model](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSCommandPanel.h) uses the local entity view and selection. The [runtime](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSCommandHUD.cpp) checks the clicked action against the last rendered selection, subject and target. A changed target or queue cannot silently redirect a click. Movement, combat, building and production use existing server checks. A visible action can still fail if resources, terrain, diplomacy or ownership change. The HUD does not create a second simulation or a separate RPC path.

Run `bash regression.sh presentation`. Portable tests cover hit areas, stale actions, ownership, capabilities and full queues. Unreal automation validates both examples and the workspace links. The [rendered regression](../Tests/Regression/full/hud.sh) clicks button centers through the live HUD input handler and projects ground locations in three separate games. It checks server results and the locked victory display. These are simulated inputs. See the [manual checklist](Testing.md#phase-89-hud) for physical controls.
