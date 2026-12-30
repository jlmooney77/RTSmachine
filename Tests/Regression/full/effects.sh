#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
root=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-18786}
game=${1:-EffectsLab}
for layout in Ridge Pass; do
  base="$root/$layout"
  mkdir -p "$base/host" "$base/client"
  RTS_CASE_DIR="$base/host" run_editor "/Engine/Maps/Entry?listen?RTSGame=$game?RTSEntry=$layout" \
    -game -NullRHI -RTSEffectSmoke -MULTIHOME=127.0.0.1 -port="$port" -seconds=65 >"$base/host.txt" 2>&1 &
  host=$!
  for ((i=0;i<100;i++)); do
    if grep -Fq 'Created   #1   P1' "$base/host.txt" || ! kill -0 "$host"; then break; fi
    sleep 1
  done
  result=0
  if grep -Fq 'Created   #1   P1' "$base/host.txt"; then
    offline=0
    if [[ $game == AudioLab ]]; then offline=1; fi
    RTS_OFFLINE_AUDIO="$offline" RTS_CASE_DIR="$base/client" run_editor "127.0.0.1:$port" -game -NullRHI -RTSEffectSmoke -seconds=18 >"$base/client.txt" 2>&1 || result=1
  else
    result=1
  fi
  wait "$host"
  [[ $result == 0 ]]
  [[ $(grep -Fc 'Damaged   #1' "$base/host.txt") == 1 ]]
  [[ $(grep -Fc 'Damaged   #2' "$base/host.txt") == 1 ]]
  if [[ $layout == Ridge ]]; then
    grep -F 'Visibility #1 hidden' "$base/client.txt"
    grep -F 'active=1 fire=0 impact=1' "$base/client.txt"
  else
    grep -F 'Visibility #1 visible' "$base/client.txt"
    grep -F 'active=2 fire=0 impact=2' "$base/client.txt"
  fi
  port=$((port+1))
done
