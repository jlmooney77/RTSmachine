# Build RTSmachine on macOS

Use a Mac to compile the UE 5.9 editor target and package a standalone Development game. This procedure still needs a native Mac build and launch check. The [shared desktop scripts](CrossPlatform.md) select the Mac editor bundle, native packaging and regression commands. Install Python 3.9+ for the launch and test tools. The Windows batch files remain Windows-specific.

## Set up the Mac once

1. Install the full Xcode app. [Epic's UE 5.9 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes) recommend Xcode 26.1.1. [Apple's compatibility table](https://developer.apple.com/xcode/system-requirements) lists macOS Sequoia 15.6 through Tahoe 26.x for that version. Choose a compatible pair before installing.
2. Open Xcode, accept the license and install requested components. If the active developer directory points to the standalone Command Line Tools, select the full Xcode installation. Adjust the path for a renamed app. The first command changes the system-wide selection.

```bash
sudo xcode-select --switch /Applications/Xcode.app/Contents/Developer
sudo xcodebuild -runFirstLaunch
xcode-select -p
xcodebuild -version
xcrun --sdk macosx --show-sdk-version
git --version
```

3. Install Epic Games Launcher and Unreal Engine **5.9** for Mac. Launch the editor once to finish setup. Use the same engine version as [RTSmachine.uproject](../RTSmachine.uproject).

## Get the source

For a new checkout, use Terminal with a GitHub account that can read the repository.

```bash
mkdir -p "$HOME/projects"
cd "$HOME/projects"
git clone --branch feature/phase-4 https://github.com/jlmooney77/RTSmachine.git
cd RTSmachine
```

For an existing checkout, preserve local edits before switching branches. If the pull cannot fast-forward, resolve the branch divergence before proceeding.

```bash
cd "$HOME/projects/RTSmachine"
git status -sb
git switch feature/phase-4
git pull --ff-only origin feature/phase-4
```

Use a revision containing [the Mac script-number parsing fix](https://github.com/jlmooney77/RTSmachine/commit/e58cd8f53b78f37a58a3303fa8fccbfd47fdbb3c). It landed after `v0.4.8`. Run `git merge-base --is-ancestor e58cd8f HEAD && echo "Mac fix present"` to check. Git transfers committed and pushed changes only.

## Compile and open the editor

Close any editor or game using this checkout. Run from the repository root. Set `UE_ROOT` to the directory containing `Engine` on your Mac. The example uses a common Launcher path. Set it again in each new Terminal session.

```bash
export UE_ROOT="/Users/Shared/Epic Games/UE_5.9"
bash build.sh
```

The equivalent direct command is shown below.

```bash
bash "$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" \
  RTSmachineEditor Mac Development \
  -Project="$PWD/RTSmachine.uproject" -WaitMutex
```

After a successful build, open the project.

```bash
open -a "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app" "$PWD/RTSmachine.uproject"
```

If Unreal offers to convert the project, check that the selected engine is 5.9. For a missing SDK or compiler, recheck the Xcode selection above. A successful editor build still requires a packaging step to create the standalone game.

## Package the game

Choose one method. In the editor, open **Platforms → Mac**, choose **Development**, select **Package Project** and choose an empty output directory. See [Epic's packaging instructions](https://dev.epicgames.com/documentation/en-us/unreal-engine/packaging-your-project).

For the shared scripts, close the editor and run the following from the repository root.

```bash
export RTS_ARCHIVE="$PWD/.out/MacPackages"
bash package.sh
bash play.sh mission Waypoints
```

Close the game and run `bash regression.sh package --skip-build` with that same archive. For editor play again, run `unset RTS_ARCHIVE`.

Alternatively, close the editor and use Unreal Automation Tool from the repository root. This example cooks the project's Entry map and archives under `.out/MacPackages`.

```bash
bash "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  -project="$PWD/RTSmachine.uproject" -noP4 -platform=Mac \
  -clientconfig=Development -build -cook -map=/Engine/Maps/Entry \
  -stage -pak -archive -archivedirectory="$PWD/.out/MacPackages"
```

Check the final exit status and packaging log. Locate the app in the chosen archive, keeping the app bundle and accompanying files together.

```bash
find "$PWD/.out/MacPackages" -name RTSmachine.app -prune -print
```

## Verify the standalone app

Use the path returned above, or substitute the output location chosen in the editor. Start with the editor closed.

```bash
open -n "$PWD/.out/MacPackages/Mac/RTSmachine.app" --args \
  -windowed -ResX=1600 -ResY=900 -RTSMission=Waypoints
```

Look for the Stockpile marker and the objective panel. Open the game console, run `RTSRun SupplyLine` and verify that the marker advances to Workshop after delivery and Recruit completes. See the [Waypoints guide](MissionView.md). Record the commit, Mac model, macOS and Xcode versions, engine version, build result and launch result in the [acceptance checklist](Testing.md#macos-build-and-launch).

## Signing and distribution

Local development and personal testing generally do not require a paid Apple Developer Program membership. If Xcode requests a team, check [Apple's Personal Team guidance](https://developer.apple.com/support/compare-memberships/) and [Unreal's Xcode settings](https://dev.epicgames.com/documentation/unreal-engine/using-modern-xcode-in-unreal-engine). For distribution outside the Mac App Store, plan for Developer ID signing and [notarization](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution). These services and App Store distribution require paid membership. This guide covers local Development builds only.
