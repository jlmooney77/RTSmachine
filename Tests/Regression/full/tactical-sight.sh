#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
root=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-18786}
game=SurveyLab
for layout in Ridge Pass; do
  base="$root/$layout"
  mkdir -p "$base/host" "$base/client"
  RTS_CASE_DIR="$base/host" run_editor "/Engine/Maps/Entry?listen?RTSGame=$game?RTSEntry=$layout" \
    -game -NullRHI -MULTIHOME=127.0.0.1 -port="$port" -seconds=65 >"$base/host.txt" 2>&1 &
  host=$!
  for ((i=0;i<100;i++)); do
    if grep -Fq 'Created   #1   P1' "$base/host.txt" || ! kill -0 "$host"; then break; fi
    sleep 1
  done
  result=0
  if grep -Fq 'Created   #1   P1' "$base/host.txt"; then
    RTS_CASE_DIR="$base/client" run_editor "127.0.0.1:$port" -game -RenderOffscreen ${RTS_RENDER_API:-} \
      -ForceRes -windowed -ResX=1280 -ResY=720 -RTSTacticalSmoke -seconds=21 >"$base/client.txt" 2>&1 || result=1
  else
    result=1
  fi
  wait "$host"
  [[ $result == 0 ]]
  expected=1
  if [[ $layout == Pass ]]; then expected=2; fi
  grep -F "RTS tactical viewer=2 live=$expected" "$base/client.txt"
done
