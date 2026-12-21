# Phase 2.0 regression checklist

[Project home](../README.md) · [Diagnostics](Diagnostics.md)

Record the commit, engine version, platform and results when using this checklist for a release. The manual checks below describe expected behavior.

## Automated checks

- [ ] Run `bash check.sh` from the repository root. Expect `RTS spatial tests passed`, `RTS diagnostics tests passed` and `RTS lifecycle tests passed`. These tests exercise the model without starting Unreal.
- [ ] Close the editor, set UE_ROOT and run `bash build.sh`. Verify the Development editor build succeeds.
- [ ] Open the editor. In the Output Log command field run `Automation RunTests RTS.Foundation`. Look for **Success** on `RTS.Foundation.Spatial`, `RTS.Foundation.Diagnostics` and `RTS.Foundation.Lifecycle`. Confirm three tests ran. These exercise model behavior inside Unreal. They do not verify the rendered HUD or network ownership.

## Standalone smoke test

Start a fresh single-player session with the native game mode. Use the in-game console one line at a time.

| Check | Action | Expected observation |
| --- | --- | --- |
| [ ] | Press Play | One persistent starter. Record its ID. |
| [ ] | RTSPause | Record tick T. It stays fixed. |
| [ ] | RTSSpawn 2 | Active 1, Queued 1. |
| [ ] | RTSStep | Tick T+1, Active 2, Queued 0. New entity age 0. |
| [ ] | RTSStep | Tick T+2. Temporary entity age 1. |
| [ ] | RTSStats | LogRTS lists both owners and keys. |
| [ ] | RTSResume | Temporary entity expires at T+41. Active returns to 1. |
| [ ] | RTSRemove followed by the starter ID, twice on separate lines | Removed followed by Missing. Active 0. |
| [ ] | RTSHUD twice | Panel hides and returns. |

## Spatial regression

- [ ] Follow the [3D exercise](Spatial.md). Verify one sphere hit and two horizontal hits. Check negative Z and all three angles after the second step.
- [ ] With default rules and a live starter, enter `RTSPause`, `RTSTeleport 1 0 0 100001` and `RTSStep`. Expect OutsideBounds. Confirm the position is unchanged with `RTSPosition 1`. Resume.
- [ ] Configure a stationary type. Confirm rotation and teleport produce Restricted while owner removal still succeeds.
- [ ] From a remote client try RTSSpawnAt and verify no new entity appears. From the host try teleporting the client's entity and verify Forbidden.

## Two-player authority test

- [ ] Start two PIE players using a listen server. Use the host's RTSStats output to match the two starter IDs to their owners.
- [ ] On the remote client, try RTSPause and RTSSpawn 1. The host clock continues and the active count stays at two.
- [ ] On the client, request removal of the host's ID. Verify Forbidden on the server and both entities still present.
- [ ] Remove the client's own ID from the client. Expect Removed, then Missing on retry. Verify the host can still remove its own entity.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| External build reports Live Coding active | Save work and close the editor and game before rebuilding. |
| No panel | Use standalone or the listen-server host, confirm RTSMatch is active, then toggle RTSHUD. Check LogRTS for a starter event. |
| Queued commands stay pending | Use RTSStep while paused or RTSResume. |
| Unknown key | Inspect RTSStats and the assigned Rules catalog. |
| Fewer than three tests appear | Rebuild the editor target with Phase 2.0 sources and reopen the project. |
| Headless startup fails before tests | Run the editor checks above. The successful UE 5.9 headless retry used a memory cache and omitted the earlier NoSound and NoShaderCompile flags. The exact cause remains undetermined. |
