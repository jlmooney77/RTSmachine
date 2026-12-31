#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for name in ManualDefense BasicBattle; do
  RTS_CASE_DIR="$base/$name"
  mkdir -p "$RTS_CASE_DIR"
  run_editor "/Engine/Maps/Entry?RTSManifest=$name" -game -NullRHI -seconds=8 \
    "-ExecCmds=RTSPause,RTSStep,RTSStep,RTSSnapshotCheck"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Strategy configured BastionWatch practice=1' "$log"
  grep -F 'RTS snapshot verified schema=3' "$log"
  if [[ $name == ManualDefense ]]; then
    grep -F 'RTS systems combat=1 abilities=1 ai=0' "$log"
    if grep -F 'AI assigned' "$log"; then exit 1; fi
  else
    grep -F 'RTS systems combat=1 abilities=0 ai=1' "$log"
    grep -F 'AI assigned East profile=Sentinel' "$log"
  fi
done
