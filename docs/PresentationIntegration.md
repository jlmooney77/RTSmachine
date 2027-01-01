# Phase 8.15 — Presentation integration

[Phase 8](Phase8.md) · [Reference scenarios](ReferenceContent.md) · [Manual review](Testing.md#phase-815-integration)

The comparison also runs QuietWorkshop once per target. It checks attack, damage and casting rejection, schema 4 snapshot verification, identical save and load hashes and continued restrictions after load. These [system checks](Systems.md) run separately from the original reference timings.

## Run on one desktop host

The eight reference launches use [game manifests](GameManifests.md). Patrol checks the inherited PolarField default and an explicit CinderField entry. Ridge resolves [NorthPack.Arena and SouthPack.Arena](Registries.md) through AllianceKit. Architecture controls launch directly with `RTSGame`.

Use the UE 5.9 installation and native compiler for that host. Set `UE_ROOT` as described in [packaging](Packaging.md). Run from the repository root with Bash, Python 3.9+ and Pillow installed in the interpreter used by the regression runner. Pillow is required only for this comparison. Use a new archive directory to keep previous builds intact.

```bash
export RTS_PYTHON=python
"$RTS_PYTHON" -m pip install Pillow
export RTS_ARCHIVE="$PWD/.out/Phase815"
bash regression.sh integration
```

Use `python3` instead where appropriate. Skip installation if Pillow is already available. The runner builds the editor and package, runs portable and framework checks, validates content and runs Unreal automation. A failed build blocks testing stale binaries. With a matching editor build and Development package already available, use `bash regression.sh integration --skip-build`. The comparison also needs the source project and editor on that machine.

The [runner](../Tests/Regression/runner.py) writes a unique directory under `Saved/Regression`. Check `results.json` for stage status and `presentation-compare.log` for errors. Open `presentation-compare/comparison.json` for measurements and relative capture paths. Keep the whole directory with `context.txt`. Run `bash regression.sh presentation` separately for the wider editor suite, including multiplayer and authoring.

## Interpret the eight runs

Each target runs [Polar Field and Cinder Field](ReferenceContent.md). Each launch uses a separate user directory. Windows uses DX11. The other desktop platforms use their native default renderers. The comparison uses Development automation flags and disables sound.

| Scenario | Evidence required per game and target |
| --- | --- |
| Patrol | 1600 × 900 PNG, correct theme and tactical map, Ridge → Beacon → Extraction, three accepted orders, P1 victory under PassSecured and a timing sample |
| Ridge | RelayDeck, completed Effects script, accepted order and distinct state hashes at ticks 22 and 23. Each tick must match across all four runs. |

**Visual checks.** The [analyzer](../Tests/Regression/integration.py) checks for cyan or amber pixels inside the header, tactical map title and order strip. Phase 9.0 samples fixed interiors for each HUD size to exclude moving grid lines and map pings. Each region needs at least 80 accent pixels and at most 25% accent coverage. Packaged counts must be between half and twice the corresponding editor count. These fixture-specific limits catch blank or solid captures, swapped palettes and large layout changes. A passing result still needs visual review for clipping, readability, world objects and motion.

**Timing.** With `-RTSTacticalSmoke -RTSPatrolTiming`, the local HUD samples wall time between tactical draws from the Ridge order to the Extraction order. The nearest-rank median, 95th percentile and maximum include capture stalls. Sampling windows with fewer than 30 samples or a saturated 4096-sample buffer fail validation. A positive `package_minus_editor_p95_ms` means longer packaged frame intervals. Timing is diagnostic. Compare repeated runs under the same load before deciding on a performance budget. The script compares outcomes instead of exact Patrol completion ticks because inputs arrive on rendered frames.

**Scope.** Ridge uses NullRHI to isolate simulation behavior. The direct game launches bypass the menu. Use the [acceptance checklist](Testing.md#phase-815-integration) for audio and navigation. Verify each native target separately and retain its own report.

## Win64 Development baseline

UE 5.9, DX11, offscreen, 1600 × 900. The editor and fresh package were built separately with `bash build.sh` and `bash package.sh`. The verification run used `RTS_ARCHIVE="$PWD/.out/Phase815" bash regression.sh integration --skip-build`.

| Game | Target | Intervals | Median ms | P95 ms | Max ms | Victory tick |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Polar Field | Editor | 335 | 9.065 | 10.224 | 373.175 | 107 |
| Polar Field | Package | 331 | 9.094 | 11.745 | 79.830 | 101 |
| Cinder Field | Editor | 334 | 9.077 | 10.021 | 372.177 | 107 |
| Cinder Field | Package | 351 | 8.768 | 11.377 | 54.840 | 101 |

All four Ridge runs reported `2431A0AFA0405475` at tick 22 and `E19DF80A7AAB1FAE` at tick 23. All four Patrol runs reached PassSecured. The editor maxima exceeded 370 ms during a window that included a screenshot. This single run does not establish the cause of the spikes.

The four captures show the expected HUDs, tactical maps and selected vehicles. At the transition, the caption already directs the player to Beacon while the objectives panel still reads “Reach Ridge”. The route subsequently advances correctly. The captures do not establish how long the labels differ.
