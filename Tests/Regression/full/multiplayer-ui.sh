#!/usr/bin/env bash
# Two rendered libraries, one listen lobby, one complete headquarters match.
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-18812}
mkdir -p "$base/host" "$base/client"
common=('/Engine/Maps/Entry?RTSMenu=Library' -game -windowed -ForceRes -RenderOffscreen ${RTS_RENDER_API:-}
        -ResX=1600 -ResY=900 -RTSRoomSmoke -RTSReferenceSmoke "-RTSRoomPort=$port")
RTS_CASE_DIR="$base/host" run_editor "${common[@]}" -RTSRoomHost -MULTIHOME=127.0.0.1 -seconds=155 >"$base/host.txt" 2>&1 &
host=$!
for ((i=0;i<90;i++)); do
  if grep -Fq 'RTS lobby P1' "$base/host.txt" || ! kill -0 "$host"; then break; fi
  sleep 1
done
grep -F 'RTS lobby P1' "$base/host.txt" || { tail -6 "$base/host.txt"; wait "$host"; exit 1; }
client_result=0
# The client expects a deliberate disconnect only after the first match ends.
user="$base/client"
if command -v cygpath >/dev/null; then user=$(cygpath -am "$user"); fi
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "${common[@]}" -seconds=106 \
  -NoSplash -Unattended -NoAutoConnect -NoP4 -nopause -stdout -NoSound \
  "-UserDir=$user" "-abslog=$user/engine.log" \
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
  >"$base/client.txt" 2>&1 || client_result=$?
wait "$host"
[[ $client_result == 0 ]]
awk '
  /Reference HUD Victory/ { won=1 }
  /RTS multiplayer retry available/ { returned=1 }
  /Fatal error:|Assertion failed:|Ensure condition failed/ { exit 1 }
  /: Error:/ && !(won && !returned && /LogNet: Error: UEngine::BroadcastNetworkFailure: FailureType = (FailureReceived|ConnectionLost),/) { print; exit 1 }
' "$base/client.txt"
grep -F "RTS multiplayer host Arena port=$port" "$base/host.txt"
grep -F "RTS multiplayer connect port=$port observe=0" "$base/client.txt"
grep -F 'RTS lobby launched map=Open relation=0 fog=0 west=1 east=2' "$base/host.txt"
result=$(grep -Eo 'Match ended winner=P2 tick=[0-9]+ objective=12' "$base/host.txt" | sort -u)
[[ -n "$result" ]]
grep -F "Reference HUD Defeat | $result" "$base/host.txt"
grep -F "Reference HUD Victory | $result" "$base/client.txt"
grep -F 'Snapshot match' "$base/client.txt"
grep -F "RTS multiplayer retry available port=$port" "$base/client.txt"
grep -F 'RTS library confirm paused=0' "$base/host.txt"
grep -F 'RTS multiplayer leave' "$base/host.txt"
grep -F "RTS multiplayer host Crossing port=$port" "$base/host.txt"
[[ $(grep -Fc "RTS multiplayer connect port=$port observe=0" "$base/client.txt") == 2 ]]
grep -F 'RTS lobby P2' "$base/client.txt" | grep -F 'Map   /   Divide'
