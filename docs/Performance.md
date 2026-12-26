# Performance baseline

[Project home](../README.md) · [Regression guide](Regression.md) · [Test checklist](Testing.md)

## Reproduce a run

The reference results use Windows, UE 5.9 and DX11. For [other desktop platforms](CrossPlatform.md) use the native renderer and record a separate baseline. Follow the [regression prerequisites](Regression.md). Close the editor and other GPU workloads. In Bash from the project root, run the following commands.

```bash
bash regression.sh performance --list
bash regression.sh performance
```

The opt-in suite runs portable and framework checks, builds the Development Editor and launches the [fixture](../Tests/Regression/performance.sh). Use `--skip-build` only with current binaries. Use `RTS_TEST_PORT` to change loopback port 17859. The host renders offscreen at 1600 × 900. One headless client connects without simulated lag or loss.

The [development fixture](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSPerformance.h) starts with both players' vehicles, then adds 62 and 192 stationary vehicles on a grid. It waits three seconds at each population and samples the next five seconds. A fresh process starts each run. Within a run the same host grows through all three populations.

## Read a sample

Open `Saved/Regression/<run>/performance/baseline.json` alongside `host.txt` and `client.txt`. The [validator](../Tests/Regression/performance.py) checks the host capture dimensions, sample completeness, positive population-update traffic and client snapshot counts. Timing variation alone does not fail the suite.

| Metric | Interpretation |
| --- | --- |
| `tick_us` | Mean wall time per fixed simulation tick. Sums calls to Model.advance that executed ticks, divided by ticks completed. Excludes subsequent event publication and rendering. |
| `fps`, `p95_ms` | Host frame count divided by elapsed time and nearest-rank 95th percentile of intervals between game-mode updates. Includes scheduling and rendering stalls. Use a GPU profiler for GPU-only timing. |
| `resident_mib` | Physical memory used by the entire host process at the end of the sample. Includes engine caches. |
| `out_bytes_per_second` | Host connection outbound byte delta per second during the stationary sample, including protocol traffic. |
| `ramp_bytes` | Outbound bytes from requesting additional vehicles through settling. The initial two-player sample uses zero because no ramp was measured. |

Compare repeated runs on the same machine, revision, build type, power settings and driver. Compare like populations and record the run IDs. Use changes as a reason to profile before setting budgets. Moving units, combat, WAN conditions, multiple remote clients and packaged builds need separate measurements.

## Reference measurements

On 2026-12-23 the Phase 2.7.3 working tree based on `v0.2.8` (`064e295`) ran on Windows 11, AMD Ryzen AI 9 HX 370 and Radeon 890M, driver 25.10.30.02. The quick suite built the UE 5.9 Win64 Development Editor target. Three consecutive performance runs reused those binaries with `--skip-build`. Each cell is the median of three run-level values. The [raw samples](PerformanceBaseline.json) include run IDs and timing denominators.

| Vehicles | µs/tick | FPS | p95 frame ms | Host MiB | Steady B/s | Ramp bytes |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 3.5723 | 111.7 | 10.002 | 2584.39 | 3531.37 | 0 |
| 64 | 7.4951 | 98.97 | 11.1101 | 2592.64 | 4042.38 | 18427 |
| 256 | 32.0621 | 42.42 | 26.2249 | 2593.89 | 1822.73 | 24222 |

The host continued to advance at approximately 20 simulation ticks per second. Frame intervals include the entire rendered host workload. These data alone cannot identify which thread or device limits throughput. Outbound traffic includes engine messages and depends on frame cadence. The two ramps add different numbers of vehicles, so their byte totals cannot be compared as equal workloads.
