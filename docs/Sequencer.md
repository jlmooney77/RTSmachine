# Phase 5.6 — Sequencer integration

[Campaign guide](Campaigns.md) · [Playback controls](CinematicRuntime.md) · [Packaging](Packaging.md) · [Acceptance checklist](Testing.md#phase-56-sequencer-integration)

For [shared multiplayer openings](MultiplayerCinematics.md), match the sequence duration to the total shot duration within 1 ms. Each viewer samples the paused transform track from the common timeline. A missing or mismatched asset uses the authored shots.

Optional [dialogue and subtitles](Dialogue.md) follow campaign playback. Direct camera and sequence previews run without campaign text.

## Run the examples

Build the editor target with `bash build.sh` and run one of these commands from the project root.

| Command | Expected opening |
| --- | --- |
| `bash play.sh campaign HighApproach` | The camera moves from a high southwest view toward the FinalStand checkpoint over six seconds. Tactical control returns automatically. |
| `bash play.sh host-campaign RelayApproach` | Connect with `bash play.sh join HOST_IP`. After both seats fill, each player runs Approach locally. A match result interrupts both views. |
| `bash play.sh campaign SafeLanding` | The optional MissingApproach asset is deliberately absent. Two fallback views run for two seconds each. |

Open the console while idle and enter `RTSSequencePreview Approach` to play the asset directly. Use `RTSCinematicStatus` to check playback. Close the console and press Space, Xbox A or PlayStation Cross to skip. Use `RTSCinematicCancel` to stop from the console. `RTSCinematicPlay` replays the current mission opening while the campaign remains active. A preview does not replace that opening.

## Author a camera move

1. In the Content Browser duplicate **Content → Cinematics → Approach**. Keep the copy directly under Content/Cinematics. Choose a name of at most 64 ASCII letters, digits or underscores starting with a letter.
2. Open the Level Sequence in Sequencer. Keep one possessable binding and a single Transform track. The binding may appear unbound in the editor because the game supplies a temporary camera at runtime. Key the world-space position and rotation in centimeters and degrees. Approach aims toward world origin. The runtime uses a 65-degree field of view.
3. Set the playback range between 0.25 and 60 seconds. Avoid spawnables, camera cuts, event tracks, sub-sequences and additional tracks. The RTS camera manager reads the animated camera directly. Preview the saved copy in game with `RTSSequencePreview AssetName`.
4. In the campaign data asset, add or edit **Cinematics → Opening Cameras** for a mission. Set **Level Sequence Id** to the asset name alone. Keep the [first shot](CinematicCameras.md) and any [follow-up shots](CinematicRuntime.md) valid. These define the fallback. Leave the ID empty for regular shot playback.
5. Save and run `RTSCampaignValidate CampaignId`. Validation checks identifier syntax and the fallback, while actual asset availability is checked locally at playback. Repackage after asset changes.

## Recovery and ownership

The campaign sends only the identifier and fallback settings to each seated player. The local player loads the asset from /Game/Cinematics, rebinds the transform to its own camera and starts Unreal's Level Sequence player. The camera uses absolute positions, so panning before replay changes the return view only.

Missing assets, unsupported layouts and failed starts select the fallback. A missing direct preview leaves the current view alone. A lost player or camera, or playback running more than two seconds past its expected duration, returns control to the tactical camera. Completion, skip, cancellation, mission result, travel and teardown release temporary actors. The simulation continues throughout. Skipping affects only the local player.

For playback evidence look for `Sequencer playing id=Approach`, `Sequencer camera moved` and `Sequencer release state=Completed`. SafeLanding logs `Sequencer fallback id=MissingApproach` followed by `Cinematic state=Completed shot=2/2`. The [regression suite](Regression.md) exercises editor and packaged playback.

## Check an existing archive

To run just the two packaged cases from Bash, point RTS_ARCHIVE at the folder containing Windows, Mac or Linux. Use a fresh report directory for each run. With MSYS on Windows, convert both paths for native Python.

```bash
export RTS_ARCHIVE="${RTS_ARCHIVE:-$PWD/.out/Packages}"
mkdir -p Saved/Regression
export RTS_CASE_DIR="$(mktemp -d "$PWD/Saved/Regression/sequence-XXXXXX")"
if command -v cygpath >/dev/null; then
  RTS_ARCHIVE=$(cygpath -am "$RTS_ARCHIVE")
  RTS_CASE_DIR=$(cygpath -am "$RTS_CASE_DIR")
fi
python -B Tests/Regression/packaged.py sequencer
```

Use Python 3.9 or later. Both checks also run as part of `bash regression.sh package`.
