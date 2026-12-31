#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
steps=$(printf 'RTSStep,%.0s' {1..13})
for mode in on off; do
  RTS_CASE_DIR="$base/$mode"
  mkdir -p "$RTS_CASE_DIR"
  toggle=''
  if [[ $mode == off ]]; then toggle='RTSEffects 0,'; fi
  run_editor '/Engine/Maps/Entry?RTSGame=EffectsLab' -game -NullRHI -seconds=6 \
    "-ExecCmds=RTSPause,RTSStep,${toggle}RTSSpawnAt 102 -250 -1050 0,RTSSpawnEnemy 102 250 -1050 0,RTSStep,RTSEffectStats,RTSHistoryStart,RTSSelect 2,RTSAttack 3,RTSStep,RTSEffectStats,RTSStateHash,RTSStop,RTSHeal 3 5,RTSStep,RTSEffectStats,${steps}RTSEffectStats,RTSHistoryStop,RTSStateHash,RTSReplay,RTSReplaySeek 3,RTSEffectStats,RTSReplayClose,RTSEffects 0,RTSEffects 1"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Effects enabled=1 active=0' "$log"
  grep -F 'RTS replay paused tick=3' "$log"
  if grep -F 'RTS replay read-only' "$log"; then exit 1; fi
  if [[ $mode == on ]]; then
    grep -F 'active=2 fire=1 impact=1 heal=0' "$log"
    grep -F 'active=3 fire=1 impact=1 heal=1' "$log"
    grep -F 'active=1 fire=0 impact=0 heal=1' "$log"
  else
    grep -F 'Effects enabled=0 active=0' "$log"
    if grep -E 'Effects enabled=[01] active=[1-9]' "$log"; then exit 1; fi
  fi
  sed -nE 's/.*RTS state tick=([0-9]+) hash=([0-9A-F]{16}).*/\1 \2/p' "$log" >"$RTS_CASE_DIR/hashes"
  [[ $(wc -l <"$RTS_CASE_DIR/hashes") == 2 ]]
done
[[ $(<"$base/on/hashes") == "$(<"$base/off/hashes")" ]]
echo "Effects toggles preserved combat and healing hashes"
