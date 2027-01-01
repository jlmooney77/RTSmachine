# Contributing to RTSmachine

[Project home](README.md) · [Roadmap](docs/Roadmap.md) · [Architecture](docs/Architecture.md) · [Tests](docs/Testing.md)

## Prepare a change

Run commands from the folder containing `RTSmachine.uproject`. Check the branch and working tree before editing.

```bash
git status -sb
git log -1 --oneline
```

Phase 2 work is integrated on `feature/phase-2`. Preserve unrelated edits and untracked files. Start a topic branch from the intended base when you need isolated work. Check [the roadmap](docs/Roadmap.md) for the expected behavior and write down a reproducible acceptance case.

## Build and test

Use the [regression runner](docs/Regression.md) with Python 3.9+ for repeatable checks. Run `bash regression.sh selftest` after framework changes. Include a case for each new failure mode and preserve logs in RTS_CASE_DIR. Add a failing case before a bug fix and verify it passes afterward. New Bash cases in Tests/Regression/quick or Tests/Regression/full are discovered automatically.

On Windows use Unreal Engine 5.9, Visual Studio 2022 C++ tools, the Windows SDK and Git Bash. Start Git Bash from an x64 developer prompt to expose MSVC. Use the engine directory containing `Engine` and adjust the example path for your machine.

```bash
export UE_ROOT="$HOME/Epic Games/UE_5.9"
bash check.sh
bash build.sh
```

Close the editor and game before the external editor build if Live Coding is active. The first script runs the portable C++17 suite. The second builds the Development editor target. Open the project and run `Automation RunTests ^RTS.` in the editor console. Check the Output Log for the individual test results and the completed count.

| Change | Evidence to collect |
| --- | --- |
| Model or command behavior | A portable regression case covering the normal path and at least one rejection or boundary. Check pause and tick ordering where relevant. |
| Unreal adapter or asset | Editor build, affected automation tests and a session using the changed configuration. |
| Input, HUD or rendering | The [manual checks](docs/Testing.md) for the changed interaction. Capture a screenshot when appearance matters. Synthetic picking cannot verify physical input. |
| Networking or ownership | A listen-server and remote-client check. Record both the accepted owner action and the rejected action. |
| Documentation only | Check relative links, command names, examples, release status and `git diff --check`. |

## Follow the existing code boundaries

- Keep simulation code in portable C++17 under `Plugins/RTSCore/Source/RTSCoreSimulation/Public`. See [module boundaries](docs/Modules.md) and register new headers in the architecture scanner. Use the existing `rts` namespace and standard types. Put Unreal conversion and presentation logic in the runtime adapter.
- Follow nearby formatting and naming. Use Unreal reflection conventions for editor-facing types. Keep the generated header last among includes in a reflected header.
- Submit gameplay changes through the model's command path. Derive ownership on the server. Keep local controls responsive during simulation pause.
- Cover new behavior in `Tests/model.cpp` or an Unreal automation test as appropriate. Use a unique test name beginning with `RTS.`. Keep foundation checks under `RTS.Foundation` and use a subsystem prefix for new areas. Update the [required test list](Tests/Regression/automation.awk) when a case becomes part of the baseline.
- Update the relevant guide and [changelog](CHANGELOG.md). Check [controls](docs/Controls.md) and [diagnostics](docs/Diagnostics.md) when changing input or console signatures. Record architectural trade-offs in [design decisions](docs/DesignDecisions.md).

## Review and commit

```bash
git status --short
git diff --check
git diff
```

Stage the intended files by name with `git add -- <paths>`, replacing the placeholder with real paths. Include new source files and guides. Review the staged result before committing.

```bash
git diff --cached --check
git diff --cached --stat
git diff --cached
```

Keep generated binaries, caches, local credentials and machine-specific configuration out of commits. Use a subject such as `Phase 2.3: Add local entity selection and control groups`. In the review description, identify the behavior, tests run, manual checks still outstanding and any compatibility impact.

Keep untagged milestones under one **Unreleased** heading. At release time, move the delivered entries under the actual version, update [milestone status](docs/Roadmap.md) and confirm the tag points at the intended commit. A phase number alone does not establish a release. Follow the [release process](docs/ReleaseProcess.md) for candidate verification and tag checks.
