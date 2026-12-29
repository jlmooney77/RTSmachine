# Profiling and optimization

[Project home](../README.md) · [Regression guide](Regression.md) · [Test checklist](Testing.md)

## Reproduce a run

The reference results use Windows, UE 5.9 and DX11. For [other desktop platforms](CrossPlatform.md) use the native renderer and record a separate baseline. Follow the [regression prerequisites](Regression.md). Close the editor and other GPU workloads. In Bash from the project root, run the following commands.

```bash
bash regression.sh performance --list
bash regression.sh performance
```

The opt-in suite runs portable and framework checks, builds the Development Editor and launches the [fixture](../Tests/Regression/performance.sh). Use `--skip-build` only with current binaries. Use `RTS_TEST_PORT` to change loopback port 17859. The host renders offscreen at 1600 × 900. One headless client connects without simulated lag or loss.

The [movement fixture](../Tests/movement_profile.cpp) runs separately before the host starts. It compiles with optimization enabled and moves 2, 64 and 256 workers east on a grid with 250 cm gaps. Each case runs once with traffic disabled and once with 90 cm spacing and four yield ticks. After 20 warmup ticks, the harness times 200 individual simulation steps with a monotonic clock. Outside the timing window it verifies movement event order and final positions. This isolates the cost of checking nearby traffic in clear lanes. It does not measure congestion, rendering or replication.

The [development fixture](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSPerformance.h) starts with both players' vehicles, then adds 62 and 192 stationary vehicles on a grid. It waits three seconds at each population and samples the next five seconds. A fresh process starts each run. Within a run the same host grows through all three populations.

## Read a sample

Open `Saved/Regression/<run>/performance/baseline.json` alongside `host.txt` and `client.txt`. The [validator](../Tests/Regression/performance.py) checks the host capture dimensions, sample completeness, positive population-update traffic and client snapshot counts. Timing variation alone does not fail the suite.

| Metric | Interpretation |
| --- | --- |
| `tick_us` | Mean wall time per fixed simulation tick. Sums calls to Model.advance that executed ticks, divided by ticks completed. Excludes subsequent event publication and rendering. |
| `advance_p95_us`, `advances` | Nearest-rank p95 in microseconds and count of advance calls that completed at least one tick. A catch-up call can execute up to eight ticks. |
| `traffic_median_us`, `traffic_p95_us` | Median and nearest-rank p95 of movement step times in microseconds with traffic enabled. The `free_` columns use the same orders with traffic disabled. |
| `fps`, `p95_ms` | Host frame count divided by elapsed time and nearest-rank 95th percentile of intervals between game-mode updates. Includes scheduling and rendering stalls. Use a GPU profiler for GPU-only timing. |
| `resident_mib` | Physical memory used by the entire host process at the end of the sample. Includes engine caches. |
| `out_bytes_per_second` | Host connection outbound byte delta per second during the stationary sample, including protocol traffic. |
| `ramp_bytes` | Outbound bytes from requesting additional vehicles through settling. The initial two-player sample uses zero because no ramp was measured. |

Compare repeated runs on the same machine, revision, build type, power settings and driver. Compare like populations and record the run IDs. Use changes as a reason to profile before setting budgets. Rendered movement, combat, WAN conditions, multiple remote clients and packaged builds need separate measurements.

## Compare repeated runs

Build and run each revision once, then repeat `bash regression.sh performance --skip-build` twice on each revision. Keep the six results folders and use the performance subdirectories. Replace the example run IDs below with the actual directory names.

```bash
python Tests/Regression/performance.py compare \
  --before Saved/Regression/{old1,old2,old3}/performance \
  --after Saved/Regression/{new1,new2,new3}/performance \
  > Saved/comparison.json
```

Each directory needs host.txt, client.txt and movement.txt. For a pre-7.9 reference, run the same [movement script](../Tests/Regression/movement.sh) and C++ fixture against that revision’s headers with RTS_CASE_DIR pointing to each recorded performance directory. Existing Phase 2.7.3 JSON alone cannot supply the new measurements. Use the same compiler and flags for each side.

The comparison checks distinct paths, matching Unreal host metadata and all sample populations. It computes the median of each run-level metric and reports signed percentage changes. A zero reference produces a null percentage. Higher FPS means faster rendering. Higher time, memory or traffic represents more cost. Compare the spread of individual runs before attributing changes to code. No timing threshold fails a build.

## Inspect the game thread

For a separate trace, add `-trace=cpu,frame -tracefile=D:/Traces/RTS.utrace` to a Development host launch with an existing writable trace directory. Open the recording in Unreal Insights Timing Insights. Filter for `RTS_AuthorityFrame` to see the game-mode update, `RTS_SimulationAdvance` for fixed ticks and their callbacks, and `RTS_PublishEvents` for publishing changes. Script execution can also publish inside the advance scope. Avoid adding nested timings to their parents. The benchmark reports elapsed times and resident memory. It does not estimate GPU time or total process CPU utilization.

## Phase 7.9 measurements

[Six runs and median changes](Performance79.json) compare the Phase 7.8 checkpoint `b36eee1` with the Phase 7.9 working tree on Windows 11, Ryzen AI 9 HX 370, Radeon 890M, driver 25.10.30.02, UE 5.9 Development Editor and DX11. The movement fixture used MSYS GCC 16.2.0 with -O2 against each version of the model. The first two candidate movement samples and the reference samples ran independently of the graphics fixture. The final candidate used the integrated suite. Each arrow shows the old and new medians across three runs.

| Workers | Traffic µs/tick | Traffic p95 µs | Traffic disabled µs/tick |
| ---: | ---: | ---: | ---: |
| 2 | 0.3 → 0.2 | 0.3 → 0.3 | 0.2 → 0.2 |
| 64 | 28.6 → 12.5 | 45.7 → 17.1 | 3.7 → 2.45 |
| 256 | 455.6 → 53.3 | 713.9 → 80.7 | 9.1 → 9.0 |

At 256 workers the [traffic index](Navigation.md#movement-and-traffic-rules) reduced the median time per step by 88.3%. The 2-worker case uses the linear path and is close to timer resolution. These results cover clear lanes. Units clustered in the same row, long vertical sweeps and frequent detours can reduce the benefit.

| Stationary vehicles | µs/tick | FPS | p95 frame ms | Host MiB | Outbound B/s |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 14.65 → 15.64 | 97.38 → 101.41 | 11.78 → 11.41 | 2807.54 → 2829.72 | 3651 → 3728 |
| 64 | 19.95 → 21.83 | 76.60 → 77.90 | 20.05 → 18.85 | 2807.40 → 2827.09 | 3162 → 3228 |
| 256 | 37.33 → 42.64 | 36.91 → 38.04 | 31.65 → 30.13 | 2811.71 → 2831.41 | 1603 → 1648 |

The stationary host never exercises traffic avoidance. At 256 vehicles, tick cost rose 14.2%, memory rose 0.7% and outbound traffic rose 2.8%. Frame p95 fell 4.8%. Tick measurements overlap across runs. These small samples cannot isolate instrumentation overhead or demonstrate a general rendering or networking improvement. See the [Phase 7.10 results](Scale.md) for the subsequent congestion and stationary checks.

A separate headless CPU trace exported 7,435 calls for each of the three scopes. Unreal Insights reported allocation tag errors during analysis. Memory figures above come from FPlatformMemory on the rendered host. No allocation attribution is inferred from the trace.

## Reference measurements

On 2026-12-23 the Phase 2.7.3 working tree based on `v0.2.8` (`064e295`) ran on Windows 11, AMD Ryzen AI 9 HX 370 and Radeon 890M, driver 25.10.30.02. The quick suite built the UE 5.9 Win64 Development Editor target. Three consecutive performance runs reused those binaries with `--skip-build`. Each cell is the median of three run-level values. The [raw samples](PerformanceBaseline.json) include run IDs and timing denominators.

| Vehicles | µs/tick | FPS | p95 frame ms | Host MiB | Steady B/s | Ramp bytes |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 3.5723 | 111.7 | 10.002 | 2584.39 | 3531.37 | 0 |
| 64 | 7.4951 | 98.97 | 11.1101 | 2592.64 | 4042.38 | 18427 |
| 256 | 32.0621 | 42.42 | 26.2249 | 2593.89 | 1822.73 | 24222 |

The host continued to advance at approximately 20 simulation ticks per second. Frame intervals include the entire rendered host workload. These data alone cannot identify which thread or device limits throughput. Outbound traffic includes engine messages and depends on frame cadence. The two ramps add different numbers of vehicles, so their byte totals cannot be compared as equal workloads.
