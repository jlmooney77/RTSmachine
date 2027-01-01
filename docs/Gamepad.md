# Phase 4.12 — Gamepad Support

In [dynamic interfaces](DynamicInterfaces.md), D-pad Up opens the Orders list. Navigate with the D-pad or left stick. LB / RB cycle resource pages while the list is open. Confirm with A or cancel with B.

In the library press X / Square for [Network play](MultiplayerUI.md). Use Left or Right for setup, Y / Triangle to host, A / Cross to join or X / Square to observe. Use a keyboard for a new IP address.

In the [game library](FrontEnd.md), use D-pad Up / Down for games and Left / Right for scenarios. Press A / Cross to play or confirm and B / Circle to go back. To leave a library scenario, choose **Game library** in Mission Control or hold View / Touchpad and press Menu / Options.

In the standalone sandbox use **View / Touchpad** to [browse strategies](StrategyAuthoring.md). Use the D-pad to choose, A / Cross to practice, X / Square to host and B / Circle to close.

During [shared playback](MultiplayerCinematics.md), A / Cross votes to skip. All seated commanders must vote to end the opening early.

In a [campaign decision](CampaignDecisions.md), highlight a route with D-pad Up or Down. Use A / Cross to confirm, then press it again to travel. B / Circle dismisses the report.

[Controls](Controls.md) · [Mission walkthroughs](MissionIntegration.md) · [Physical acceptance](Testing.md#phase-412-gamepad-support)

**[Campaign saves](CampaignPersistence.md).** In standalone use **Menu / Options → Campaign saves**. Highlight **Save to Quick**, **Resume Quick** or **Resume Auto** and confirm with **A / Cross**. A save during play restarts that mission on resume. Quick replaces the previous Quick slot.

**Campaigns.** In an ordinary standalone game, press Menu / Options and select **Campaign: ForkedPass** with the D-pad and **A / Cross**. After the result, reopen Menu and select **Continue** to play the named destination. **Retry mission** restarts the current stage and preserves earlier results. Try [both routes](Campaigns.md#play-a-branch). Launching with a fixed mission or campaign ID hides the other choices. [BorderCommand](Campaigns.md) requires a second player and starts from the host shell.

Open **Menu / Options → Controller settings → Settings & accessibility** for [local display and camera preferences](Settings.md). Use the D-pad, Select and Back. Controller sensitivity and button swaps have their own settings.

## Start a mission

Launch the [Development game](Packaging.md) with no arguments. Alternatively, start the default Entry map in standalone play. Give the viewport focus. Press **Menu** on Xbox or **Options** on PlayStation to open Mission Control. Choose a mission with the D-pad or left stick and confirm with **A / Cross**. Use the same menu to restart, change settings or exit.

The mission list is available in a normal standalone session. A mission specified with `-RTSMission=` supports restart. Launch without that option to choose another mission. Reference games and network clients do not offer mission changes. Menus leave simulation time running, including mission deadlines. Adjust settings before starting a timed mission.

The game consumes standard Unreal gamepad keys. Connect through an OS driver or input layer that exposes these keys. The default labels are Xbox. Select **Controller settings → Labels** for PlayStation prompts. This changes the button names only. Check that the device supplies the corresponding inputs, particularly View / Touchpad click. Avoid duplicate input from simultaneous native and translated devices.

## Default bindings

| Xbox | PlayStation | Action |
| --- | --- | --- |
| Left stick | Left stick | Pan relative to camera yaw or navigate menus |
| Right stick | Right stick | Rotate horizontally and zoom vertically |
| A | Cross | Select on release, hold for an expanding group, confirm in menus |
| B | Circle | Back, cancel placement or clear selection |
| X | Square | Issue the contextual order shown below the reticle |
| Y | Triangle | Stop selected units |
| LB / RB | L1 / R1 | Select all eligible owned entities / only those in view |
| LT | L2 | Hold to accelerate panning |
| RT | R2 | Cycle types in the original selection |
| Left stick click | L3 | Reset camera to home |
| Right stick click | R3 | Focus the selected group |
| Menu | Options | Open or close Mission Control |
| View | Touchpad click | Toggle the [campaign report](Briefings.md) when available, otherwise cycle the mission panel |
| D-pad up | D-pad up | Open the radial command menu |
| D-pad down | D-pad down | Cycle owned workers |
| D-pad left | D-pad left | Cycle owned factories and headquarters |
| D-pad right | D-pad right | Recall the latest mission notice |

Move the battlefield under the center crosshair. A gold ring identifies the nearest target inside the assistance radius. The footer shows its ID. A tap only selects a unit you own. Hold Select to grow the teal circle and release to replace your selection. Use Filter repeatedly to switch between types. The game uses Stop, Home and worker cycling while special abilities, allied pings and army management remain future features.

## Play the integrated missions

- **Industrial Expansion** — select worker #1, aim at deposit #2 and issue Gather. After Workshop unlocks, press D-pad up and confirm Factory. Move to clear ground and press Select for a server preview. Confirm a green site or retry a red site. Select the completed factory and confirm Train. The fourth objective is optional.
- **Hold the Line** — select guard #1, aim at raider #4 and issue Attack. Repeat with #2 against #5. Protect the factory for the entire countdown.
- **Operation Northern Pass** — select scout #1. Center each successive checkpoint marker under the reticle and issue Move. Wait for the marker to advance before ordering the next leg.

Use the stick or D-pad to highlight a radial entry, then confirm. Factories support training, refunding the last queued order and setting or clearing a rally point. A selected construction site offers cancellation. A worker can deliver cargo to storage with the contextual order. Check the resource balance and displayed price before confirming. The server can reject orders based on available resources, ownership, terrain and capabilities.

## Settings and switching inputs

Use Up / Down for rows and Left / Right to adjust values. Defaults are an 18% per-axis dead zone, 100% camera sensitivity, 48 pixels of target assistance at 900p, a 350 ms group hold and normal zoom. The reticle keeps a small hit area at zero assistance. The right stick can invert zoom.

Under **Remap buttons**, select a command and press the desired replacement button. Its previous command swaps places. Prompts follow the new assignments immediately, including Confirm and Back. **Restore defaults** resets the layout and tuning. Settings persist in the local `GameUserSettings.ini` under `RTSmachine.Gamepad`. Analog stick axes are fixed.

Use a mouse click, wheel or gameplay key to return to desktop controls. A gamepad button or stick deflection beyond the dead zone restores controller prompts. Releasing focus or disconnecting clears pending controller interactions. Release held buttons before resuming.

## Input and authority

[RTSGamepad.cpp](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSGamepad.cpp) installs a local Enhanced Input mapping context and removes it on world teardown. [RTSGamepad.h](../Plugins/RTSCore/Source/RTSCoreRuntime/Public/RTSGamepad.h) handles thresholds, input edges, binding swaps and contextual actions. Camera and menus stay local. Gameplay uses the same [server order checks](Architecture.md#client-presentation-and-order-transport) used by desktop controls.

## Automated coverage

```bash
bash regression.sh portable
bash regression.sh full --timeout full-display=600
bash regression.sh dedicated-editor
bash regression.sh package --timeout package-smoke=1200
```

Run sequentially. The portable tests and `RTS.Foundation.Gamepad` cover thresholds, group radius, button swaps and interrupted input. [quick-gamepad](../Tests/Regression/quick/gamepad.sh) simulates a Menu key, then injects Enhanced Input actions for navigation, selection and orders. The industry run switches to PlayStation labels and swaps Select with Order before launching. Automation uses isolated defaults and skips saving settings.

Headless tests use the camera projection at 1600 × 900 when Unreal supplies no viewport. The packaged suite checks rendered play and victory rules in all three missions. The dedicated suite pairs a controller-driven client with a command-driven client, then runs a remote controller through Northern Pass. Rebuild older archives before using `--skip-build`.

Physical USB and Bluetooth devices, hot plugging, OS launchers and native Mac and Linux behavior require [manual verification](Testing.md#phase-412-gamepad-support). Record model, input layer, OS, connection and result for Xbox One, Xbox Series, DualShock 4, DualSense and third-party devices as available.
