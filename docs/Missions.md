# Running missions

[Phase 4 roadmap](Phase4.md) · [Create a definition](MissionDefinitions.md) · [Testing](Testing.md)

Choose [schema 2 rosters](MissionRosters.md) for complete bases or schema 1 for single starters. The new headquarters examples use the Phase 3 command panel and victory rule. Scripted objectives and timed events remain future work.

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
| [Frontier](../Content/Missions/Frontier.uasset) | 1 human, 1 passive | `bash play.sh mission Frontier` starts an asymmetric 19-entity match. |
| [TwinBases](../Content/Missions/TwinBases.uasset) | 2 humans | `bash play.sh host-mission TwinBases` waits for `bash play.sh join` before deploying both bases. |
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
| `RTSMissionRoster` | Inspect schema 2 seats, starting IDs and current balances on the host. |
| `RTSMissionInfo` | Inspect the active ID, schema, map, title and description. |
| `RTSMissionStatus` | Read elapsed simulation ticks and occupied slots. |
| `RTSMissionValidate` | Recheck the loaded definition against the current map and catalog. Restart to load edits. |

Use `RTSPause`, `RTSMissionStatus`, `RTSStep` and `RTSMissionStatus` in sequence. The second tick count should be exactly one greater. Use `RTSResume` to continue.

Schema 1 starts immediately and accepts observers. Schema 2 waits for all human seats and honors the observer policy. A disconnect leaves its slot assigned. Ordinary Phase 3 entity replication makes starters visible to clients. The mission definition and clock diagnostics stay on the authority.
