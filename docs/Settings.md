# Phase 8.11 — Settings and accessibility

[Phase 8](Phase8.md) · [Controls](Controls.md) · [Acceptance checks](Testing.md#phase-811-settings-and-accessibility)

## Try Comfort

From the repository root with a built UE 5.9 Development Editor and `UE_ROOT` configured, run

```bash
bash play.sh game SurveyLab Patrol
```

1. During regular gameplay, press **F7**. With an Xbox controller, press **Menu → Controller settings → Settings & accessibility**. The match clock keeps running. The settings panel consumes gameplay input and clears active targeting tools.
2. Choose **Comfort** to fill in the draft. Use **Apply & save** to keep the changes. **Cancel** or **F7** discards the draft. **Standard** followed by **Apply & save** restores the example defaults.
3. Close the game, then run the same command again. The full-size HUD, cyan accents and hidden grid should return. Select **Next** and right-click the gold objective marker on the [tactical map](TacticalMap.md). Complete the three checkpoints to win.

![Comfort selected in the settings panel before applying](images/Settings.png)

| Input | Navigate | Edit or activate | Discard |
| --- | --- | --- | --- |
| Keyboard | Up / Down | Left / Right adjust values, Enter activates the selected row | F7 or Escape in standalone |
| Mouse | Click a row | Left-click to advance, right-click to go back one value. Left-click a button to activate it. | Cancel |
| Controller, default bindings | D-pad Up / Down | D-pad Left / Right adjust values, A / Cross activates | B / Circle |

Controller actions follow saved button swaps. The panel is available during ordinary play. Close the lobby, strategy browser, mission report or other modal views first. Cinematic playback and replay viewing have their own input handling.

## What changes

| Preference | [Standard](../Content/Settings/Standard.uasset) | [Comfort](../Content/Settings/Comfort.uasset) | Behavior |
| --- | --- | --- | --- |
| Camera speed | 100% | 75% | Keyboard pan, edge pan, rotation and tilt from 50% to 150% in 25-point steps |
| Reverse mouse wheel | Off | Off | Swap wheel zoom direction |
| Edge scrolling | Off | Off | Pan near a window edge |
| World grid | On | Off | Show or hide the development grid |
| Command HUD size | Game default | Full | Follow the game, force compact (85%) or full (100%). The map and click targets scale together. |
| High contrast | Off | On | Black command panels, white text, cyan accent and yellow alerts. Other players use a cross on the tactical map. |
| Subtitles | On | On | Show timed dialogue without changing its playback |
| Subtitle size | 100% | 150% | 100%, 125% or 150% before wrapping and fitting to available space |

![Survey Lab after restoring Comfort in a new process](images/ComfortHUD.png)

[Controller bindings, sensitivity and dead zone](Gamepad.md) and the [audio mix](Audio.md) remain independent. Applying Standard leaves those preferences alone. The panel changes in-game presentation and controls. Window resolution and graphics quality remain Unreal settings.

## Persistence and authoring

The local commander reads the `RTSmachine.Accessibility` section of Unreal's `GameUserSettings.ini` at startup. Values are local to the user configuration directory and shared across games using that directory. The versioned record stores values, so changing a preset does not change previously saved choices. A malformed, unsupported or out-of-range record falls back to built-in defaults. No setting is sent as match state or written into a campaign save.

Use `RTSSettings` to toggle the panel. `RTSSettingsPreset Comfort` and `RTSSettingsPreset Standard` apply and save immediately. `RTSGrid`, `RTSEdgeScroll` and `RTSSubtitles` also save their toggles immediately, including when invoked from scripts that support them.

To make a preset, duplicate an example directly under `/Game/Settings`. Match **Settings Id** to the asset name, for example `QuietView`. Use a valid identifier, choose values from the ranges above and save. Select **Window → RTS Workspace → Validate all**. Try `RTSSettingsPreset QuietView`. The two built-in buttons load Standard and Comfort. Additional assets are available by command. Rebuild packaged content after edits.

## Verification

Run `bash regression.sh presentation`. Portable tests check ranges, wraparound, record parsing and pointer hit areas. `RTS.Foundation.Settings` checks both example definitions. The [settings stage](../Tests/Regression/full/settings.sh) reuses an isolated user directory across four processes to check discard, apply, restart, Patrol orders, console changes and reset. Inspect `full-settings/apply.txt`, `restore.txt`, `reset.txt` and `Saved/Screenshots` inside the stage directory. See [manual acceptance](Testing.md#phase-811-settings-and-accessibility) for device and packaged checks.
