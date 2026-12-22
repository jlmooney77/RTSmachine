# Automated regression suite

[Project home](../README.md) · [Manual acceptance](Testing.md) · [Windows packaging](Packaging.md)

Run [regression.sh](../regression.sh) from the repository root. The Windows suites need Git Bash or MSYS, UE 5.9 with Windows support, a C++17 compiler and Visual Studio C++ tools. For MSVC start Bash from an x64 Visual Studio developer prompt. The portable suite only needs Bash and a compiler supported by [check.sh](../check.sh).

```bash
export UE_ROOT="$HOME/Epic Games/UE_5.9"
bash regression.sh full --list
bash regression.sh quick
bash regression.sh full
```

Close the editor and game before rebuilding. If you only changed scripts or documentation and the editor binaries are current, use `bash regression.sh quick --skip-build` or `bash regression.sh full --skip-build`. Skipping the build after changing C++ can test old code.

| Mode | Checks | When to run |
| --- | --- | --- |
| `portable` | Compile and run the standalone model tests | While changing simulation logic |
| `quick` (default) | Portable tests, Development Editor build, every Unreal test under RTS., and PreciseMove in a fresh game | Before committing |
| `full` | Quick checks, movement and selection viewport tests, headless and rendered multiplayer, and late joining | Before tagging a milestone |

Full runs need a DX11-capable Windows desktop. The viewport stages use 1600 × 900 offscreen windows. The network checks launch local server and client processes sequentially by scenario. They use loopback ports 17857 and 17858 by default. The complete run takes several minutes. Physical input, manual visual inspection and packaged builds have separate [acceptance checks](Testing.md).

## Read the report

Each invocation prints its own directory under `Saved/Regression`. Open `results.tsv` in a text editor or spreadsheet. It lists each stage's status, elapsed seconds and log filename. `context.txt` records the commit, working tree status and engine path. The network stage logs point to the individual host and client logs under Saved. These generated files are ignored by Git.

The runner exits 0 for a successful run and nonzero for failures or invalid options. Independent stages continue after a failed check. A failed editor build skips dependent checks to prevent using stale binaries. CI can run the same commands and retain the report and referenced logs as artifacts.

## Add coverage

1. **Simulation rules.** Add assertions to [Tests/model.cpp](../Tests/model.cpp), invoke the new test function from main and run `bash regression.sh portable`.
2. **Unreal integration.** Register an automation test in the runtime module under `WITH_DEV_AUTOMATION_TESTS` with a unique name beginning with `RTS.`, for example `RTS.Economy.Reservation`. The runner automatically discovers it. The manual editor equivalent is `Automation RunTests ^RTS.`. The [result checker](../Tests/Regression/automation.awk) requires every discovered test to finish successfully. Add permanent test names to its baseline when you want removal or renaming to break the suite.
3. **Gameplay scenarios.** Save a deterministic fixture under Scripts. Copy [precise-move.sh](../Tests/Regression/quick/precise-move.sh) and change the fixture and expected observations. Its five checks cover movement, queue order, stopping, idle state and script completion. For scenarios with RTSWait, allow time for simulation ticks and omit immediate Quit.
4. **Other integration checks.** Put a new Bash file in `Tests/Regression/quick/` or `Tests/Regression/full/`. No registration or executable bit is required. Each file runs from the project root under Bash with `-euo pipefail`. Use `RTS_CASE_DIR` for stage artifacts. Return a nonzero status if the expected behavior is absent. Confirm discovery with `bash regression.sh full --list`.

### Example extension

Save the following as `Tests/Regression/quick/starter.sh` to check the default map's first committed snapshot. The [editor helper](../Tests/Regression/ue.sh) supplies the project, local user directory and log capture.

```bash
source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=12 \
  "-ExecCmds=RTSPause,RTSStep,RTSNetEntities,Quit"
grep -F 'Snapshot tick=1 entities=1' "$RTS_CASE_DIR/output.txt"
grep -F 'Net #1 owner=' "$RTS_CASE_DIR/output.txt"
```

Use exact log assertions for stable outcomes and avoid depending on player numbers or elapsed wall-clock time. Check a new case once with an intentionally incorrect expected value to verify that it can fail.
