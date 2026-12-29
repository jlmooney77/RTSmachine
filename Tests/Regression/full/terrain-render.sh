#!/usr/bin/env bash
set -euo pipefail
base=$RTS_CASE_DIR
mkdir -p "$base/headless" "$base/rendered"
RTS_CASE_DIR="$base/headless" bash Tests/Regression/quick/terrain.sh
RTS_CASE_DIR="$base/rendered" bash Tests/Regression/quick/terrain.sh --render
for layout in Ridge Pass; do
  [[ $(<"$base/headless/$layout.hash") == "$(<"$base/rendered/$layout.hash")" ]]
  echo "$layout rendered and headless tick 3 agree at $(<"$base/rendered/$layout.hash")"
done

# Commit the previewed orders in a fresh match and drive them to completion.
source Tests/Regression/ue.sh
RTS_CASE_DIR="$base/construction"
mkdir -p "$RTS_CASE_DIR"
steps=$(printf 'RTSStep,%.0s' {1..60})
run_editor '/Engine/Maps/Entry?RTSGame=TerrainLab' -game -NullRHI -seconds=6 \
  "-ExecCmds=RTSPause,RTSStep,RTSSpawnAt 103 -800 -1400 0,RTSSpawnAt 102 1600 -1000 0,RTSStep,RTSSelect 2,RTSBuild 101 2500 -1000 0,RTSStep,RTSBuild 101 -1700 -1600 0,RTSStep,RTSClearSelection,RTSSelect 3,RTSMove 2500 -1000 0,${steps}RTSPosition 3,RTSSites,RTSPosition 4,RTSSnapshotCheck"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Blocked   #2   P1' "$log"
grep -F 'Site #4 type=101 builder=0 work=60/60' "$log"
grep -F '#3 P1 K102 XYZ (2500.000, -1000.000, 150.000)' "$log"
grep -F '#4 P1 K101 XYZ (-1700.000, -1600.000, 0.000)' "$log"
grep -F 'RTS snapshot verified schema=2 tick=64' "$log"
