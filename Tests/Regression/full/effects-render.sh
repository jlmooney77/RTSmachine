#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
root=$RTS_CASE_DIR
for script in Effects Assembly; do
  RTS_CASE_DIR="$root/$script"
  mkdir -p "$RTS_CASE_DIR"
  camera="RTSFocus -130 -1320 0,RTSCameraShot 9 63 -53 1650 64"
  if [[ $script == Assembly ]]; then camera="RTSFocus -1550 -1600 0,RTSCameraShot 9 63 -68 1550 64"; fi
  run_editor '/Engine/Maps/Entry?RTSGame=EffectsLab' -game -RenderOffscreen ${RTS_RENDER_API:-} \
    -windowed -ResX=1280 -ResY=720 -ForceRes -RTSVisualSmoke -seconds=9 \
    "-ExecCmds=RTSHUD,RTSGrid,RTSLabels,RTSRun $script,RTSEffectStats,RTSClearSelection,$camera"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Script complete' "$log"
  grep -F 'taken with size: 1280 x 720' "$log"
  if [[ $script == Effects ]]; then
    grep -F 'active=3 fire=1 impact=1 heal=1 complete=0' "$log"
  else
    grep -F 'Site #3 type=101 builder=0 work=60/60' "$log"
    grep -F 'active=1 fire=0 impact=0 heal=0 complete=1' "$log"
  fi
done
