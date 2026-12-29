#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for theme in Glacier Ember; do
  RTS_CASE_DIR="$base/$theme"
  mkdir -p "$RTS_CASE_DIR"
  run_editor "/Engine/Maps/Entry?RTSGame=${theme}Demo" -game -NullRHI -seconds=7 \
    "-ExecCmds=RTSPause,RTSStep,RTSStateHash,RTSVisuals"
  log="$RTS_CASE_DIR/output.txt"
  grep -F "RTS theme id=$theme library=BasicForms models=1" "$log"
  grep -F 'Strategy configured BastionWatch practice=1' "$log"
  if grep -E 'RTS theme fallback|RTS presentation using fallback' "$log"; then exit 1; fi
  grep -E 'Presented [1-9][0-9]* entities, [1-9][0-9]* mesh instances' "$log"
  sed -nE 's/.*RTS state tick=1 hash=([0-9A-F]{16}).*/\1/p' "$log" > "$RTS_CASE_DIR/hash"
  [[ $(wc -l < "$RTS_CASE_DIR/hash") == 1 ]]
done
[[ $(cat "$base/Glacier/hash") == "$(cat "$base/Ember/hash")" ]]
echo "Theme variants produced identical tick 1 hashes"
RTS_CASE_DIR="$base/server"
mkdir -p "$RTS_CASE_DIR"
run_editor '/Engine/Maps/Entry?RTSGame=GlacierDemo' -server -NullRHI -seconds=7 \
  -RTSPackageSmoke -MULTIHOME=127.0.0.1 "-port=${RTS_TEST_PORT:-17860}"
grep -F 'Dedicated authority ready' "$RTS_CASE_DIR/output.txt"
if grep -E 'RTS theme id=|RTS presentation game=|RTS package assets loaded:' "$RTS_CASE_DIR/output.txt"; then exit 1; fi
