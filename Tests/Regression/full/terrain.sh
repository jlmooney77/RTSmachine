#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-18785}
mkdir -p "$base/host" "$base/client"
RTS_CASE_DIR="$base/host" run_editor '/Engine/Maps/Entry?listen?RTSGame=TerrainLab' \
  -game -NullRHI -MULTIHOME=127.0.0.1 -port="$port" -seconds=70 >"$base/host.txt" 2>&1 &
host=$!
for ((i=0;i<100;i++)); do
  if grep -Fq 'Created   #1   P1' "$base/host.txt" || ! kill -0 "$host"; then break; fi
  sleep 1
done
result=0
if grep -Fq 'Created   #1   P1' "$base/host.txt"; then
  RTS_CASE_DIR="$base/client" run_editor "127.0.0.1:$port" -game -NullRHI -RTSTerrainSmoke -seconds=16 >"$base/client.txt" 2>&1 || result=1
else
  result=1
fi
wait "$host"
[[ $result == 0 ]]
grep -F 'RTS view level=/Game/Levels/RelayDeck home=(0,-900,0) client=0' "$base/host.txt"
grep -F 'RTS map seat=West player=1 spawn=(0,-1500,0)' "$base/host.txt"
grep -F 'RTS map seat=East player=2 spawn=(0,1500,0)' "$base/host.txt"
grep -F 'Created   #2   P2' "$base/host.txt"
grep -F 'RTS view level=/Game/Levels/RelayDeck home=(0,900,0) client=1' "$base/client.txt"
grep -F 'RTS presentation game=TerrainLab' "$base/client.txt"
grep -F 'Terrain HighRidge height=550.0 walk=0 build=0' "$base/client.txt"
grep -F 'Visibility #1 hidden' "$base/client.txt"
grep -F 'Terrain client entities=1' "$base/client.txt"
