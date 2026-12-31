#!/usr/bin/env bash
# Exercise the displayed buttons and the same hit testing used for live pointer input.
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
play_hud() {
  local game=$1 entry=$2 hud=$3 width=$4 height=$5 seconds=$6 rule=$7
  local RTS_CASE_DIR="$base/$entry"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  run_editor "/Engine/Maps/Entry?RTSGame=$game?RTSEntry=$entry" -game -windowed -ForceRes \
    -RenderOffscreen ${RTS_RENDER_API:-} "-ResX=$width" "-ResY=$height" "-seconds=$seconds" \
    -RTSVisualSmoke -RTSHUDSmoke
  grep -F "RTS HUD ready id=$hud size=${width}x$height" "$log"
  grep -F "taken with size: $width x $height" "$log"
  grep -F 'RTS HUD finished locked=1 Victory' "$log" | grep -F "rule=$rule"
  if grep -E 'Order [0-9]+: (Rejected|Forbidden|Invalid)' "$log"; then exit 1; fi
}
play_hud CommandLab Defense FieldOrders 1280 720 40 LineHeld
grep -F 'RTS HUD action=Attack unit=1 target=4' "$log"
grep -F 'RTS HUD action=Attack unit=2 target=5' "$log"
play_hud CompactLab Industry CompactOrders 1024 768 32 IndustryOnline
grep -F 'RTS HUD action=Gather unit=1 target=2' "$log"
grep -F 'Placement valid' "$log"
grep -F 'RTS HUD action=Confirm site unit=1' "$log"
grep -F 'RTS HUD action=Train unit=4' "$log"
play_hud CommandLab Patrol FieldOrders 1600 900 21 PassSecured
[[ $(grep -Fc 'RTS HUD action=Move unit=1' "$log") == 3 ]]
[[ $(grep -Fc 'RTS HUD checkpoint ' "$log") == 3 ]]
