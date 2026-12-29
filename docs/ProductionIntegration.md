# Phase 7.15 — Production integration

Use this suite to test the Phase 7 systems together in one working copy. It builds the editor, runs isolated game processes and checks that independent observations agree. It does not publish, package or modify Git refs.

## Run it

Set `UE_ROOT` as described in the [regression guide](Regression.md). Close the editor and game windows, leave the loopback test port available and avoid changing project inputs during the run.

```bash
bash regression.sh production --list
bash regression.sh production
```

The default is an incremental Development Editor build. Use `--rebuild` for a clean Windows editor rebuild. This suite always runs the build stage and rejects `--skip-build`. Stage timeouts use the existing runner syntax, for example `--timeout scale=1800`.

## What has to agree

| Stage | Evidence |
| --- | --- |
| portable | C++ simulation and serialization checks |
| framework | Regression tooling, including tests that deliberately change evidence or omit stages |
| build | The local editor target compiles successfully |
| content | The [validation commandlet](ContentValidation.md) reports definitions and zero errors |
| quick-automation | Unreal automation includes game definitions, workspace navigation, mission and campaign test launches, strategy authoring, reconnection and large armies |
| continuity | Three independent IronFront processes agree on the results of a purchase after backup recovery and file replay |
| full-game-definitions | A listen host and remote client agree on the winning player, hill holder and end tick in IronFront Duel. The client snapshot must match |
| scale | Two independent [scale passes](Scale.md) agree on checkpoint digests and exact event totals, including 72,000 simulation ticks for 1,024 movers |
| audit | The recorded plan and successful exit codes are complete. The validator rereads the logs and compares the capacity report with the raw runs |

### Recovery and replay

The first process saves Drill at tick 1, reserves a type 5 unit, advances to tick 21 and saves again. The runner truncates **only the new test profile's primary slot** after checking that a backup exists.

The second process must reject that corrupt save without changing its live state, restore tick 1 from backup, record the same purchase and reach the original tick-21 state hash. It verifies the history, exports it and checks the simulation snapshot. A third process verifies the recording from disk, seeks to ticks 11 and 21 and attempts a live step during playback. The replay must reject the step. Closing the viewer must leave the live state hash unchanged.

### Reading a result

Use the printed `Saved/Regression/<run>/` directory. Require `status: PASS` in `results.json`, all nine stages passing and a matching `audit/production.json`. The latter records checkpoint hashes, the multiplayer winner and tick, content counts and endurance totals. It also records the largest tested march within the p95 tick budget. Timing is descriptive. Correctness and repeatability determine the scale result.

The runner compares a SHA-256 fingerprint before the run and during the audit. This covers the project and plugin descriptors, project configuration, content, scripts, source, tests and the main build and regression scripts. Developer and collection folders, Python caches, documentation and themes are outside the fingerprint. See `context.txt` for the starting Git revision and working changes. A changed fingerprint requires a new run.

On failure, read the failed stage's log before the audit log. Preserve the run directory. Use `continuity/{baseline,recovery,playback}.txt`, `full-game-definitions/{host,client}.txt` and `scale/{first,second}.txt` to compare the observations. Rerun in a fresh directory after a fix.

## Release scope

This focused editor suite complements the [full regression suite](Regression.md), [release archive checks](ReleaseEngineering.md) and [deployment acceptance](../Deployment/Deployment.md). The one-hour scenario runs in simulation time. It does not establish one hour of rendered, networked play or capacity for a particular production server. Keep clean-machine, native-platform and physical-controller acceptance results separate.
