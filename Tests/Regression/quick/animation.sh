#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
steps=$(printf 'RTSStep,%.0s' {1..14})
for mode in normal interrupted; do
  RTS_CASE_DIR="$base/$mode"
  mkdir -p "$RTS_CASE_DIR"
  toggle=''
  if [[ $mode == interrupted ]]; then
    toggle='RTSAnimations 0,RTSAnimation 2,'
  fi
  run_editor '/Engine/Maps/Entry?RTSGame=FoundryLab' -game -NullRHI -seconds=6 \
    "-ExecCmds=RTSPause,RTSStep,RTSSpawnAt 102 -200 500 0,RTSSpawnEnemy 102 200 500 0,RTSStep,RTSSelect 2,RTSAttack 3,RTSStep,RTSStep,RTSStep,RTSAnimation 2,RTSAnimation 3,RTSHealth 3,${toggle}RTSStateHash,${steps}RTSHealth 3,RTSCombat,RTSStateHash,RTSAnimations 1,RTSAnimation 2"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Animation #2 ScoutMotion state=Fire age=2' "$log"
  grep -F 'Animation #3 ScoutMotion state=Hit age=2' "$log"
  grep -F 'Health #3 HP 78/90' "$log"
  grep -F 'Health #3 HP 66/90' "$log"
  grep -F 'Combat #2 target=3 nextFireTick=35' "$log"
  if [[ $mode == interrupted ]]; then
    grep -F 'Animation #2 disabled' "$log"
    grep -F 'Animation #2 ScoutMotion state=Idle' "$log"
  fi
  sed -nE 's/.*RTS state tick=([0-9]+) hash=([0-9A-F]{16}).*/\1 \2/p' "$log" >"$RTS_CASE_DIR/hashes"
  [[ $(wc -l <"$RTS_CASE_DIR/hashes") == 2 ]]
done
[[ $(<"$base/normal/hashes") == "$(<"$base/interrupted/hashes")" ]]
echo "Interrupting recoil preserved damage, cooldown and simulation hashes"
