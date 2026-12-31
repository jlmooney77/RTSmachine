# Phase 7.2 — Save and load

[Console](Diagnostics.md) · [Testing](Testing.md#phase-72-save-and-load) · [Serialization](Serialization.md) · [Campaign checkpoints](CampaignPersistence.md)

Save a battle in a standalone Development game, exit, and continue from the saved tick. The simulation remembers pending orders, fractional time, AI decisions, economy, combat, fog of war, mission timers and campaign progress. A paused save loads paused. A running save resumes as the game advances.

For [mapped catalog games](Worlds.md), use the same level package and map ID. A CrossDeck slot named Deck can be reopened with `bash play.sh load Deck game AtlasLab CrossDeck`. LongDeck rejects it even though it uses the same level.

## Try it across two launches

Use the same game build, profile, map and scenario for both launches. In Bash, set `UE_ROOT` for the editor or `RTS_ARCHIVE` to the directory containing the packaged platform folder.

1. From the repository root run `bash play.sh strategy SummitRush`. Let units move for a few seconds.
2. Open the console with **~**. Enter these commands individually.

```text
RTSPause
RTSSave Battle
RTSStateHash
RTSStep
RTSStateHash
RTSSaves
```

3. Record both hashes. Exit the game completely. From Bash run `bash play.sh load Battle strategy SummitRush`.
4. Run `RTSStateHash`. The first hash and tick should match. Run `RTSStep` followed by `RTSStateHash`. Compare with the second pair. Run `RTSResume` to continue.

For an existing game, launch the matching scenario and enter `RTSLoad Battle`. Loading a valid slot immediately replaces unsaved progress. An invalid slot or mismatched scenario leaves the current game running. Confirm the `RTS loaded` message before issuing orders.

## Commands

| Command | Effect |
| --- | --- |
| `RTSSave Battle` | Write a named match. Reusing the name replaces its primary file and keeps the previous generation. |
| `RTSLoad Battle` | Restore the primary file into the matching world. |
| `RTSSaves` | List primary slots, byte counts and backup availability in the profile. Listing does not verify file contents. |
| `RTSLoadBackup Battle` | Load the previous generation directly. It leaves both files untouched. Use this if the primary file is missing or damaged. |
| `RTSQuickSave` / `RTSQuickLoad` | Write or load the shared Quick match slot. |
| `RTSLoad Auto` | Restore the latest timed match save. `RTSLoadBackup Auto` reads the previous one. |

Names are case-insensitive. Use 1–32 ASCII letters, digits and underscores, starting with a letter. Quick and Auto are reserved for their respective writers. Each slot is shared across scenarios in the same profile. Save important progress to a distinct named slot before changing scenarios.

By default the game attempts an autosave every 300 seconds of **simulation time**. Pausing freezes the clock. Manual steps count. Loading restarts the interval at the restored tick. Set `-RTSAutoSaveSeconds=60` on the executable for a shorter interval or `-RTSAutoSaveSeconds=0` to disable timed saves. The maximum interval is 86,400 seconds. Writes are synchronous and can briefly interrupt large matches.

A successful match load clears the in-memory [command history](CommandHistory.md). Use `RTSHistorySave Trial` before loading to keep a recording, then `RTSHistoryStart` after loading to start from the restored tick. Match files and history files use separate directories.

## Choosing a launch mode

```bash
bash play.sh load Quick sandbox
bash play.sh load Battle strategy SummitRush
bash play.sh load Auto practice
bash play.sh load Patrol mission HoldTheLine
bash play.sh load Defense campaign ReliefWatch
```

The launcher creates the requested scenario before issuing `RTSLoad`. It does not infer a map or a campaign branch from a filename. For custom rules or flags, launch with the original options and use the console. For a later campaign battle, reach the same mission with the same opening grants first, for example via its campaign checkpoint, then use `RTSLoad`.

Only the local authority in a single-player standalone world can use the commands. Network sessions, pending travel, incomplete rosters, active command scripts and benchmarks are excluded. Finish the briefing and cinematic before saving. Completed matches cannot be saved. Loading rebuilds visible meshes and snapshots, resets selections and control groups, and refreshes balances and mission views. The camera and input preferences stay local.

## Files and recovery

The profile's Unreal Saved directory contains `SaveGames/Matches/slot_battle.rtsg`. In a default editor run look under `Saved/SaveGames/Matches` in the project. A custom `-UserDir` changes the profile. Keep all files in the same profile across launches or copy the selected file into the target profile's Matches directory while the game is closed.

A write uses a temporary file and verifies its bytes before rotating the old primary to `.rtsg.bak`. If promotion fails, the game attempts to put the previous file back. If interrupted during rotation, try `RTSLoadBackup` before saving again. After recovery, save to a new name. A new write to the original slot replaces its backup.

The [disk format](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSMatchSave.h) wraps a [simulation archive](Serialization.md) with RTSG magic, a version byte, a little-endian 16-bit map byte count, the map name and a final 64-bit FNV-1a checksum. Reads are bounded before allocation. The loader checks the map, scenario definitions, [active systems](Systems.md), mode, starter, seat and identity before replacing state. Checksums detect accidental damage. Use trusted local saves only.

[Campaign checkpoints](CampaignPersistence.md) remain under `SaveGames/Campaigns` with the `.rts` extension. `RTSCampaignSave`, `RTSCampaignResume`, the controller campaign menu and `bash play.sh resume SLOT` retain their mission-boundary behavior. A campaign checkpoint and a match save can have the same name.
