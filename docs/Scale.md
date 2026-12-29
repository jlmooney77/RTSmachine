# Phase 7.10 — Large-scale simulation

[Navigation](Navigation.md) · [Profiling](Performance.md) · [Acceptance checklist](Testing.md#phase-710-large-scale-simulation)

## Run the workloads

From the project root in Bash, use a 64-bit C++17 compiler, Python 3.9+ and the [regression prerequisites](Regression.md). Close unrelated CPU-intensive applications for comparable timings.

```bash
bash regression.sh scale
```

The supervisor runs the portable and framework checks, builds the optimized [scale fixture](../Tests/scale.cpp), then runs it twice in separate processes. The scale suite needs no editor, graphics device, server or network. Find the run ID in the console output. Keep `Saved/Regression/<run>/results.json` and the scale directory containing first.txt, second.txt and capacity.json.

## Scenarios

All cases use the authoritative C++ model at 20 Hz, worker speed 350 cm/s, traffic spacing 90 cm and a four-tick yield interval. The command queue still admits at most 1,024 units of work per tick. Large marches submit successive cohorts on consecutive ticks. There is no increase in the player selection or formation limits.

| Scenario | Workers | Timed ticks | Expected result per pass |
| --- | ---: | ---: | --- |
| idle | 256, 1,024, 4,096 | 240 each | No movement or lost units |
| march | 256, 1,024, 4,096 | 240, 240, 243 | Every worker travels 4,200 cm east, arriving 240 ticks after starting |
| row | 1,024 | 240 | A single file spaced 150 cm apart reaches its destinations |
| jam | 1,024 | 120 | Two workers approach each of 512 destinations. The nearer worker arrives and the other reports a blocked route |
| endurance | 1,024 | 72,000 | Workers reverse every 240 ticks, complete 300 legs each and finish where they began |

The endurance workload advances one simulated hour as fast as the machine allows. It checks the command sequence, queue and population every step. Each pass folds model digests at 240-tick intervals and at the final tick into one value per scenario. The report compares those values across both processes. Timing values stay outside simulation state.

## Interpreting capacity

Each raw row gives scenario, population, ticks, movement events, arrivals, blocked routes, ticks above 50 ms, median microseconds, p95 microseconds, maximum microseconds and checkpoint digest. The [validator](../Tests/Regression/scale.py) checks required rows, exact event counts and digest agreement. Incorrect outcomes fail even on fast hardware.

The 50,000 µs budget is one 20 Hz tick. `largest_march_within_p95_budget` is the largest tested march whose nearest-rank p95 fits that budget in both passes. Zero means none qualified. Check maximum time and over-budget counts as well. Hardware timing alone does not fail correctness tests. The jam includes idle ticks after routes resolve, so its median understates the cost of contention.

Only Model.step is timed, including application of queued orders. Setup, submission, event inspection, hashing, rendering, AI, fog, combat and replication are outside this measurement. The largest passing sample is a lower bound for this movement workload. It does not set a supported multiplayer population or determine the maximum army size.

## Additional coverage

- The portable suite saves 1,024 active routes immediately before a cell crossing. It checks restored and uninterrupted hashes through arrival and tests a long sweep against an intermediate blocker.
- The editor automation case `RTS.Foundation.LargeScale` tests queue saturation and moves two opposing 1,024-unit armies across one another. Run it in the Development Editor or through the quick suite.
- Use `bash regression.sh performance` for the separate rendered host and remote snapshot test at 2, 64 and 256 vehicles.

## Local measurements

[Raw measurements and checkpoint digests](Scale710.json) cover three alternating pairs of runs using the same scale fixture compiled against v0.7.9 and Phase 7.10. The host ran Windows 11 on a Ryzen AI 9 HX 370 with MSYS GCC 16.2.0 and -O2. An initial pair overlapped editor automation and was excluded. The table uses microseconds per tick. Each median and p95 column shows the median of three run-level values. The maximum is the slowest tick across all three candidate runs.

| Scenario | Units | v0.7.9 median | 7.10 median | 7.10 p95 | 7.10 maximum |
| --- | ---: | ---: | ---: | ---: | ---: |
| Idle | 256 | 0.60 | 0.80 | 0.80 | 1.80 |
| Idle | 1,024 | 3.50 | 3.20 | 3.40 | 11.30 |
| Idle | 4,096 | 13.80 | 13.60 | 14.70 | 70.50 |
| March | 256 | 108.30 | 41.65 | 63.40 | 245.70 |
| March | 1,024 | 469.50 | 184.45 | 291.60 | 996.20 |
| March | 4,096 | 2,146.75 | 856.55 | 1,192.80 | 2,660.30 |
| Packed row | 1,024 | 6,200.65 | 179.00 | 241.40 | 829.50 |
| Contested destinations | 1,024 | 6.30 | 3.70 | 192.50 | 559.00 |
| Endurance | 1,024 | 460.20 | 192.90 | 288.70 | 1,993.20 |

All nine scenarios produced matching checkpoint digests across versions. None of the candidate ticks exceeded 50 ms. The temporary [XY grid](Navigation.md#movement-and-traffic-rules) reduced median tick time by 60.1% in the 4,096-worker march and 97.1% in the packed row. The idle case bypasses grid construction. Its 256-worker median increased by 0.2 µs, close to timer resolution. Stacking many entities inside a single cell can still force many exact checks.

## Integrated checks

The two passes of scale run `20261228-225442-36au5zpf` matched all nine reference digests and had zero ticks above 50 ms. Unreal automation passed the 2,048-unit opposing armies case.

The separate Windows Development Editor performance run `20261228-225628-7zocyh8k` verified client snapshots at 2, 64 and 256 stationary vehicles. At 256, the rendered host measured 42.11 µs per tick, 41.19 FPS, 27.46 ms p95 frame time, 2,833.93 MiB resident memory and 1,773 B/s outbound. The smaller 16-column movement fixture measured 65.05 µs per step at 256 workers with traffic enabled, above the [Phase 7.9 median](Performance.md#phase-79-measurements) of 53.3 µs. Five additional alternating runs per version on the 16-column layout measured 48.40 µs for the old index and 52.35 µs for the grid, an 8.2% higher median. Individual samples overlap. This smaller layout remains a tuning opportunity. The 64-column scale fixture exercises a different distribution.
