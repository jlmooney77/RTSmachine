#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
root=$RTS_CASE_DIR
patrol() {
  local game=$1 map=$2 width=$3 height=$4
  local RTS_CASE_DIR="$root/$width"
  mkdir -p "$RTS_CASE_DIR"
  local log="$RTS_CASE_DIR/output.txt"
  run_editor "/Engine/Maps/Entry?RTSGame=$game?RTSEntry=Patrol" -game -windowed -ForceRes \
    -RenderOffscreen ${RTS_RENDER_API:-} "-ResX=$width" "-ResY=$height" -seconds=21 \
    -RTSVisualSmoke -RTSTacticalSmoke
  grep -F "taken with size: $width x $height" "$log"
  [[ $(grep -Fc "RTS tactical $map ${width}x$height checkpoint " "$log") == 3 ]]
  [[ $(grep -Ec 'Order [0-9]+: Accepted' "$log") == 3 ]]
  grep -F "Victory" "$log" | grep -F "rule=PassSecured"
  if grep -E 'Order [0-9]+: (Rejected|Forbidden|Invalid)' "$log"; then exit 1; fi
}
patrol TacticalLab SectorMap 960 540
patrol SurveyLab SurveyMap 1024 768
patrol TacticalLab SectorMap 1920 1080
