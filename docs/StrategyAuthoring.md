# Phase 6.14 — Strategy UI and authoring

Use [RTS Workspace](Editor.md) to open this panel alongside related definitions.

[Strategy definitions](Factions.md) · [Victory rules](GameModes.md) · [Acceptance tests](Testing.md#phase-614-strategy-ui-and-authoring)

## Choose a match

Launch the standalone game without startup arguments. From the sandbox, click **Strategies**, press **F6** or press **View** on an Xbox controller. The menu lists the installed strategy assets by ID, seven per page. Selecting a row shows the goal, starting forces, resources, East controller, visibility, territories, movement and victory mode. M and E are Metal and Energy.

| Action | Mouse | Keyboard | Xbox defaults | PlayStation defaults |
| --- | --- | --- | --- | --- |
| Open | Strategies | F6 | View | Touchpad |
| Select a row | Click or wheel | Up / Down | D-pad up / down | D-pad up / down |
| Previous or next page | Previous / Next | Left / Right | D-pad left / right | D-pad left / right |
| Start practice | Practice | Enter | A | Cross |
| Host a match | Host match | H | X | Square |
| Close without travel | Back or right-click | Backspace or F6 | B | Circle |

Controller actions follow [your bindings](Gamepad.md). The browser intercepts play controls while open. The underlying sandbox clock continues. Starting a match replaces the sandbox. The browser is unavailable during reference matches, missions, campaigns and network sessions. Restart the standalone game to choose another strategy.

## Two examples

- [BastionWatch](../Content/Strategies/BastionWatch.uasset) pairs two Alchemists armies with fog, Stronghold and Sentinel guarding East. Choose **Practice**, scout the approach and destroy the opposing headquarters. Hosting an AI strategy reserves East for the computer. Later humans observe.
- [CrownCrossing](../Content/Strategies/CrownCrossing.uasset) puts Alchemists in the West and Infernal in the East. Choose **Host match**, then connect the other player with `bash play.sh join` on the same machine or supply the host address. Capture Ridge and hold for 100 ticks or destroy the opposing headquarters. In practice East is passive.

Direct launches remain available with `bash play.sh strategy BastionWatch` and `bash play.sh host-strategy CrownCrossing`. Use `RTSStrategies` in the standalone Development console to toggle the browser. Use `RTSStrategyValidate CrownCrossing` to check an asset without starting a game. Inspect the Output Log for the preview or the validation error.

## Create or edit a strategy

1. Build the editor and open **Window → RTS Strategy Authoring**. Use the asset picker to select an existing strategy. Changes in Details edit that asset directly. To experiment, enter a fresh ID and choose **Duplicate** before editing.
2. For a blank matchup, enter a unique ID and click **New**. Use 1–64 ASCII letters, digits or underscores beginning with a letter. The new asset lives under `/Game/Strategies` and starts with Reference on both sides.
3. Choose West and East faction IDs. Configure optional diplomacy, sight, intelligence, capture zones, navigation, formation, AI and victory settings. Keep schema version 1. A blank AI ID leaves East open to a player when hosted. A blank mode ID retains headquarters destruction.
4. Choose **Validate & Preview**. The check loads dependencies, validates rules and simulates deployment for one tick in an isolated model. It does not change an active match. For example, a KingOfTheHill strategy needs a territory matching the mode's hill ID. An East AI requires sight and compatible units.
5. Save referenced assets first. **Save** writes the current strategy. **Save & Test** opens a separate practice process. **Save & Host** starts a listen server. Fix any reported errors before launching. Rebuild the package to distribute new or edited assets.

For a saved matchup with strategic East AI, use [RTSBalance](StrategyIntegration.md#compare-openings) to check the full opening before playtesting.

The browser disables both launch actions when validation fails. Invalid IDs are omitted from discovery. Duplicate matching IDs and missing references are rejected. Validation checks the opening, not later balance or whether players can win. The editor test `RTS.Foundation.StrategyBrowser` with `-RTSCreateStrategyExamples` creates missing example assets.
