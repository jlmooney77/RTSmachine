# Phase 7.3 — Command history and determinism

[Runtime](Runtime.md) · [Serialization](Serialization.md) · [Save and load](SaveLoad.md) · [Acceptance tests](Testing.md#phase-73-command-history-and-determinism)

Record completed simulation ticks, then run those ticks again in a detached simulation. The verifier compares the recorded fingerprints in order and stops at the first difference. It leaves the real game, its camera and its save slots alone. After stopping a recording, use the [replay viewer](ReplayViewer.md) to inspect it tick by tick in standalone play.

## Try a recording

Start a fresh standalone Development sandbox with `bash play.sh sandbox`. Open **~** and enter these commands individually.

```text
RTSPause
RTSStep
RTSHistoryStart
RTSSpawn 1
RTSBuy 5
RTSDamage 1 10
RTSStep
RTSStep
RTSHistoryStop
RTSStateHash
RTSHistoryVerify
RTSStateHash
RTSHistorySave Trial
```

Expect three admitted inputs in the first recorded tick and an idle second tick. The two live hashes should match. The verification hash describes the last recorded tick. Its value can differ from the current live hash if the game has moved on.

Close the game. Start the same scenario again under the same profile, pause and run `RTSHistoryVerifyFile Trial`. The terminal tick and hash should match the first verification. The new live match stays at its own tick.

| Command | Behavior |
| --- | --- |
| `RTSHistoryStart` | Snapshot the current running or paused match. A successful start replaces the previous in-memory recording. Stop an active recording before starting another. |
| `RTSHistory` | Show recording status, start and end ticks, external input count and up to 12 recent inputs. |
| `RTSHistoryStop` | Keep the completed prefix in memory. The live match keeps its existing pause state. |
| `RTSHistoryVerify` | Verify the completed prefix, even while recording. Requires at least one completed tick. |
| `RTSHistorySave Trial` | Write the completed prefix to the selected profile slot. |
| `RTSHistoryVerifyFile Trial` | Re-simulate a trusted local recording against the current map and content. It does not replace the in-memory recording. |

Only a local Development authority can issue these diagnostics. A listen host should begin after all seats have joined. Network clients do not receive history data. Dedicated servers have no local commander console. Each recording covers one initialized match. Save it before changing worlds, loading a match or starting another recording. Successful match loads clear history. Failed loads keep it.

## What gets replayed

1. The starting [simulation archive](Serialization.md) includes orders already waiting for the next tick. These stay in the seed and are excluded from the new input count.
2. At each fixed tick boundary, record new admitted commands and trades with their admission, execution and sequence stamps. Include the pause mode, a manual match start request and accepted host edits to variables and timers. Rejected admissions are excluded. Admitted commands that later fail still count. An order awaiting its execution tick when recording stops is outside the completed prefix.
3. Replay merges the two queues by admission sequence and resubmits each payload through the corresponding model API. The simulation retains its normal trade settlement and gameplay execution order. A formation is one admission. AI and mission triggers run again and generate their own effects. The recorder excludes orders generated inside the previous tick from external input.
4. Compare the model immediately after admission, then advance one simulation tick and the shared mission update. Compare the resulting model and the mission and planner fingerprint. The verifier drains transient outputs without publishing events, writing campaign checkpoints or changing worlds.

The simulation uses fixed ticks regardless of frame rate. Running frames with several catch-up ticks record each tick separately. The journal records simulation inputs, not mouse movements, network packets, frame-time debt, presentation, script text or profile changes. Initial player setup, roster changes during recording and out-of-band model mutations are outside the command stream. A change to a monitored value can surface as a divergence.

## Win64 order comparison

The runtime module uses precise floating-point arithmetic for Win64 editor and game targets. The [OrderKit comparison](Orders.md) includes a diagonal move because a one-bit difference in rotation can change a replay hash even when positions match. Recheck old recordings on the build that created them if they diverge after upgrading. The archive format is unchanged.

## Reading a result

- `RTS history verified` reports the last tick, external input count and resulting model hash. Equality covers the compared fingerprints for this build and scenario. It does not establish identical rendering or universal cross-platform determinism.
- `RTS history diverged` gives the first differing execution tick, comparison stage and expected and actual fingerprints. At `admission`, inspect command order, authorization and pending requests. At `model`, inspect fixed-tick simulation and outcomes. At `mission/planner`, inspect timers, triggers, objectives and AI cursors. An admission rejection can also stop verification before the model advances.
- `RTS history rejected` indicates an invalid recording or incompatible setup. Check the map, definitions, assigned factions, build and file integrity before investigating gameplay.
- `limited` retains a completed prefix if the recorder hits a size or edit limit or encounters a discontinuity. Check the end tick before relying on the recording.

## Storage and constraints

Files live under the Unreal profile's `Saved/CommandHistory/history_trial.rtsh`. Names follow the [match slot](SaveLoad.md) grammar and are case-insensitive. History has its own directory. Each overwrite rotates the old file to `.bak`. Preserve a copy before overwriting evidence.

The [schema 1 codec](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSCommandHistory.h) uses RTSH magic, schema, runtime tuple, map name, a length-prefixed seed, consecutive tick records and a trailing 64-bit FNV-1a checksum. The file limit is 32 MiB, with up to 1,024 explicit mission edits per tick. Verification is synchronous and can stall a long-running game. Pause before inspecting long recordings. Keep recordings private. They contain the full authority state, including hidden enemy information. The checksum detects damage and provides no authentication. Only open trusted files.

[Automated tests](Regression.md) cover interleaved command types, rejected orders, catch-up frames, mission edits, strategic AI, corruption, cross-process verification and a deliberately injected first divergence.
