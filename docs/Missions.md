# Running missions

[Phase 4 roadmap](Phase4.md) · [Create a definition](MissionDefinitions.md) · [Testing](Testing.md)

Phase 4.0 loads a saved mission definition into the server's existing simulation. The examples are open-ended starting scenarios. They use the sandbox HUD and economy. Objectives, timed events and scripted outcomes are later milestones.

## Try a mission

From MSYS or Git Bash at the repository root, close the editor and build once after pulling the changes.

```bash
export UE_ROOT="C:/Users/JohnM/Epic Games/UE_5.9"
bash build.sh
bash play.sh mission FieldSurvey
```

Select the worker and right-click the grid to move it. Open the console with the tilde key and run `RTSMissionInfo`. Use `RTSPosition 1` to inspect the first starter.

| Mission | Players | Expected start on /Engine/Maps/Entry |
| --- | --- | --- |
| [FieldSurvey](../Content/Missions/FieldSurvey.uasset) | 1 | West receives a worker (key 3) at (0, 0, 0). |
| [BorderPatrol](../Content/Missions/BorderPatrol.uasset) | 2 | West and East receive one vehicle each (key 1) at (0, −600, 0) and (0, 600, 0) cm. |

For multiplayer, configure `UE_ROOT` in each terminal. In the first run `bash play.sh host-mission BorderPatrol`. In the second run `bash play.sh join`. The server chooses the mission. A remote client joins by host address as in [reference play](Reference.md). To test a packaged archive, set `RTS_ARCHIVE` to the directory containing `Windows/RTSmachine.exe` in each shell.

## Launch options

Use `-RTSMission=FieldSurvey` on the game or server, or specify `/Engine/Maps/Entry?listen?RTSMission=BorderPatrol` as the map URL. Supply the ID once. The level must already match the asset. The Bash shortcuts use Entry. For a different level, launch its map directly and include it in the cook.

Do not combine a mission with practice, reference, worker, depot, automatic match player or objective overrides. With no mission selection the existing startup modes remain available. Restart to change the mission. Invalid startup blocks gameplay. Check the log for `RTS mission rejected` and correct the ID, catalog or map.

## Development host diagnostics

| Console command | Result |
| --- | --- |
| `RTSMissions` | List mission IDs and asset package paths, including in a normal sandbox. |
| `RTSMissionInfo` | Inspect the active ID, schema, map, title and description. |
| `RTSMissionStatus` | Read elapsed simulation ticks and occupied slots. |
| `RTSMissionValidate` | Recheck the loaded definition against the current map and catalog. Restart to load edits. |

Use `RTSPause`, `RTSMissionStatus`, `RTSStep` and `RTSMissionStatus` in sequence. The second tick count should be exactly one greater. Use `RTSResume` to continue.

The clock begins at mission initialization. Players receive slots in server login order without waiting for a full roster. Remaining connections observe without a starter or account. A disconnect leaves its slot assigned. Ordinary Phase 3 entity replication makes starters visible to clients. The mission definition and clock diagnostics stay on the authority.
