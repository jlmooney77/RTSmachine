# Phase 9.15 — Integration

[Phase 9](Phase9.md) · [Regression](Regression.md) · [Independent packages](IndependentPackages.md) · [Reference games](ReferenceGames.md)

The Track A test asks whether games built from different combinations of shared systems keep their behavior as the engine evolves. Polar Field and Cinder Field control for presentation changes. Courier, Intercept, Rolling Mill and Permit exercise movement, combat, production and research.

## Run on each desktop

Use a writable UE 5.9 installation with its native compiler and a signed-in desktop for the rendered tests. Set `UE_ROOT` and install Pillow in the Python 3.9+ environment used by `regression.sh`. Set `RTS_PYTHON` to that interpreter if necessary. Check [Windows firewall setup](DevelopmentFirewall.md) before launching local packages. Run one package suite at a time on the same host.

```bash
bash regression.sh phase9 --list
bash regression.sh phase9 --timeout build=3600 --timeout package-build=5400 --timeout presentation-compare=2400
```

The runner creates a new `Saved/Regression/<run>` directory. The build stages allow incremental compilation. The suite rejects `--skip-build`. Read `results.json` for the final status and each stage log for failures. A complete run writes `phase9-evidence/integration.json` after all preceding stages pass. A failed build blocks downstream launches to protect against stale binaries. Rerun the suite after correcting failures.

## What the report proves

- **Compatibility.** Check the architecture contracts, automation, module lifecycles, save and replay continuity, mission views, systems, registries and markets. Compare editor and Development package outcomes, including the two Ridge checkpoints, rules, scenario variations, planner choices and the extension. Windows also records the native and scripted order hash.
- **Scale.** Parse both raw benchmark runs again, verify event totals and compare all nine checkpoint digests to the baseline. The longest case advances 1,024 units for 72,000 ticks. The largest march has 4,096 units. The report includes median, p95, maximum tick time and overruns against a 50,000 µs budget. Timings describe movement on that host. They do not establish rendered frame rates or multiplayer capacity.
- **Windows.** The 19 stages include independent Desk and Field installs plus four reference games. Compare each reference receipt's manifest, registry, scripts and asset list, then compare final state hashes. After successful same-game round trips, copy one save and recording per source to test-only profiles. Permit feeds Courier, Courier feeds Intercept, Intercept feeds Mill, and Mill feeds Permit. Require explicit incompatibility messages and unchanged tick and hash after each attempt. This samples four directed pairs out of twelve.
- **Other desktops.** The 17 stages run the four manifests in the editor and shared native package. The Win64 independent cooker is platform-specific. `independent_win64` is null on other hosts. A pass applies only to the host named in the report.

## Review a change

`Tests/Regression/phase9_baseline.json` records the 9.14 reference receipts and outcomes, legacy comparison values and contract versions, plus movement checkpoints confirmed on Windows and Apple silicon. Logs and timings stay out of the baseline. If a value changes, compare the stage logs and package content with the previous release. Document an intentional behavior change and any migration before updating the relevant fixture. Preserve loading coverage for supported archives.

## Native fingerprints

The [history contract](CommandHistory.md) compares exact state within a build. Two known native fingerprints differ at this checkpoint. The verifier requires the exact value in the relevant column for both editor and packaged games. `native_differences` makes these cases visible in the Mac report.

| Test | Win64 | Apple silicon |
| --- | --- | --- |
| Courier tick 23 | `AA55EF671EA5905C` | `87939A48669F5C61` |
| Harvest tick 161 | `5298FD181EE48C14` | `970A92101830F30B` |

Courier reaches (260, 0, 0) and (260, 260, 0) on both machines. Harvest records 40 decisions, seven moves and zero rejections on both. Comparing the Harvest save payloads showed three coordinate values differing in their least significant bit. Keep recordings with their originating platform and build. Cross-platform replay interchange remains unverified.

## Verification

Apple silicon UE 5.9 run `20270101-132726-q_qxd8sg` passed all 16 prerequisite stages, including 94 Unreal tests, native packaging and rendered comparisons. The initial evidence stage failed on the Windows-only fingerprint assumption. Rechecking those same logs against the native baselines passed. The recheck retains the original failure in `results.json` and writes `phase9-evidence/recheck.json` separately. Use `python3 -B Tests/Regression/phase9.py --recheck Saved/Regression/<run>` only after an analysis-only failure on a non-Windows host. It refuses a failed runtime stage. A subsequent Mac framework run passed. No Linux host was available.

Win64 UE 5.9 run `20270101-141239-a107ih37` passed all 19 stages. It covered 66 portable groups, 96 framework cases (one platform skip), 94 Unreal tests and 228 content definitions. Three warnings concern the optional `MissingApproach` sequence. Both hosts matched all nine movement checkpoints and sustained the 4,096-unit march within the p95 tick budget. All four Windows foreign save and history pairs were rejected without changing the destination state.
