# Phase 8.8 — Front end

[Phase 8](Phase8.md) · [Game definitions](GameDefinitions.md) · [Acceptance checks](Testing.md#phase-88-front-end)

The library offers standalone scenarios and [Network play](MultiplayerUI.md). Pick a game on the left, then a scenario on the right. One game can expose strategies, campaigns, missions and catalog maps. No console commands are needed to start or leave a scenario.

For a curated two-game example, run `bash play.sh menu ReferenceField`. [Polar Field and Cinder Field](ReferenceContent.md) share the same two entries and use different presentation assets.

## Play a scenario

With `UE_ROOT` set to Unreal Engine 5.9, run these commands from the repository root. Use a fresh [desktop package](Packaging.md) and `RTS_ARCHIVE` instead of the editor if available.

```bash
bash build.sh
bash play.sh menu
```

[Library](../Content/FrontEnds/Library.uasset) discovers installed games and initially selects Iron Front. Only Defense is available locally. Duel requires a host. Six game titles fit on the screen at once. **Previous** and **Next** step through all games and wrap at the ends.

![Library with Iron Front and its standalone Defense entry selected](images/Library.png)

1. Choose **Northern Expedition**. Switch from **Story** to **Training** with the right arrow beside the scenario name.
2. Choose **Play scenario**. Training starts IndustrialExpansion as a standalone mission. Story would start the NorthernFront campaign.
3. Choose **Library** at the top of the game or press **F10**. The confirmation pauses the standalone world. **Resume** closes the prompt. **Leave** discards unsaved progress and returns to the selected game and scenario. Save first if you want to resume later.
4. Choose **Quit** in the library and confirm to exit the application.

Launching the Development game normally still opens the sandbox. **Library** and **F10** open the leave prompt there too. The existing **Strategies** button and **F6** remain available. Direct `bash play.sh game ...` launches bypass the library. Use the menu launch when testing the return flow.

The automatically discovered list includes **Command Lab** and **Compact Lab**. Choose Defense, Industry or Patrol to try the [command HUD](HUD.md).

## Try a curated menu

```bash
bash play.sh menu Showcase
```

[Showcase](../Content/FrontEnds/Showcase.uasset) uses an amber accent and an explicit list in this order — Audio Lab, Northern Expedition and Iron Front. Choose Audio Lab and change Ridge to Pass to enter RelayDeck with the open terrain layout. Returning keeps Pass selected. The selection is local to this trip and does not replace the authored default on a new launch.

![Showcase at 1024 by 768 with Northern Expedition selected](images/Showcase.png)

| Action | Mouse | Keyboard | Xbox / PlayStation |
| --- | --- | --- | --- |
| Select game | Title or Previous / Next | Up / Down | D-pad Up / Down |
| Select scenario | Arrows beside scenario | Left / Right | D-pad Left / Right |
| Play or confirm | Play scenario or confirmation button | Enter | A / Cross |
| Quit prompt or cancel a prompt | Quit, Back, Cancel or Resume | Esc | B / Circle |
| Ask to leave gameplay | Library | F10 | Menu / Options → Game library, or hold View / Touchpad and press Menu / Options |

The library uses fixed UI buttons. Gameplay bindings still apply in Mission Control. During an opening cinematic the cursor may be hidden. Use F10 or the two-button shortcut. The scenario list offers standalone play. Choose **Multiplayer** for direct hosting and joining. Existing [host and join commands](GameDefinitions.md#play-the-examples) remain available separately.

## Author a front end

1. In the Content Browser duplicate **Content → FrontEnds → Showcase**. Name the asset `MyLibrary` and change **Menu Id** to `MyLibrary`. Renaming the file alone leaves a duplicate ID.
2. Set **Title** to a nonblank heading of at most 48 characters. Choose a light, opaque **Accent** for dark text. Use linear RGB components from 0 to 1 and luminance of at least 0.25.
3. Leave **Game Ids** empty to discover games under `/Game/Games` in case-insensitive ID order. Alternatively enter `NorthernExpedition` and `AudioLab` to present exactly those games in that order. Use game IDs, not display titles or package paths.
4. Set **Default Game** to `AudioLab` to open on the second game, or leave it empty for the first. The game definition controls the default scenario. If that entry requires a host the first local entry is selected.
5. Save the asset. In **Window → RTS Workspace**, refresh, find **Front end / MyLibrary** and use **Related** to check the game links. Run **Validate all** and `bash validate-content.sh`. Launch `bash play.sh menu MyLibrary`.
6. Repackage after changing definitions. A direct Development executable can use `RTSmachine.exe "/Engine/Maps/Entry?RTSMenu=MyLibrary"`.

IDs start with a letter and contain up to 64 ASCII letters, digits or underscores. Lookup ignores case. Empty lists discover local games automatically and skip host-only titles. Explicit lists reject unknown, duplicate and host-only games. At least one playable game is required. Invalid dependencies block the library and show a diagnostic. Fix the reported asset and relaunch. A curated list controls presentation only. It does not restrict direct access to installed games.

## Runtime and tests

The local [game engine](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSGameEngine.cpp) routes the menu URL to a [Slate interface](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSFrontEnd.cpp) in a separate game mode. Browsing creates no RTS match. Choosing Play validates the game and entry again through the normal resolver, including the authored level for a map. The library remembers the selection using local travel options. The menu assets add no gameplay rules or replicated state.

Run `bash regression.sh presentation`. `RTS.Foundation.FrontEnd` checks discovery, ordering, access and malformed definitions. [Front-end regression](../Tests/Regression/quick/front-end.sh) drives Slate with simulated input, checks the loaded match, cancels a leave request and returns to the library. It also checks a missing menu, campaign launch and standalone mission restart. The Development package suite includes a Showcase round trip. Use the [manual checklist](Testing.md#phase-88-front-end) to verify physical controls.

The example assets are included. For maintainers, running `RTS.Foundation.FrontEnd` with `-RTSCreateFrontEnds` in a Development Editor creates missing examples and leaves existing packages intact.
