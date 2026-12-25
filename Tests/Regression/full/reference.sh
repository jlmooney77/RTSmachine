# Exercise a complete reference match through the remote commander and both canvases.
set -euo pipefail
logs=$(cygpath -am "$RTS_CASE_DIR")
port=${RTS_TEST_PORT:-17863}
mode=-RTSReference
ready='Base online'
if [[ "${1:-}" == TwinBases ]]; then
  mode=-RTSMission=TwinBases
  ready='Mission waiting for players'
fi
common=(-game -dx11 -RenderOffscreen -windowed -ResX=1600 -ResY=900 -RTSReferenceSmoke -NoSound -NoP4 -Unattended -NoAutoConnect -NoSplash -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "/Engine/Maps/Entry?listen" "${common[@]}" \
  "$mode" -port="$port" -MULTIHOME=127.0.0.1 -seconds=110 "-UserDir=$logs/host" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -q "$ready" "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -F "$ready" "$logs/host.txt"
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
  -seconds=80 "-UserDir=$logs/client" > "$logs/client.txt" 2>&1
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs/host.txt" "$logs/client.txt"; then exit 1; fi
result=$(grep -Eo 'Match ended winner=P[0-9]+ tick=[0-9]+ objective=12' "$logs/host.txt" | sort -u)
[[ -n "$result" ]]
for log in "$logs/host.txt" "$logs/client.txt"; do
  grep -F 'Reference HUD build' "$log"
  grep -F 'Reference HUD queue' "$log"
done
grep -F "Reference HUD Defeat | $result" "$logs/host.txt" | grep -F 'Metal 500/2000 (0 held)' | grep -F 'Energy 250/1000 (0 held)'
grep -F "Reference HUD Victory | $result" "$logs/client.txt" | grep -F 'Metal 400/2000 (0 held)' | grep -F 'Energy 150/1000 (0 held)'
grep -F 'Forbidden or missing target' "$logs/client.txt"
grep -F 'Placement rejected' "$logs/client.txt"
grep -F 'Snapshot match' "$logs/client.txt"
[[ $(grep -c 'ProductionCancelled   #17' "$logs/host.txt") == 1 ]]
[[ $(grep -c 'Fired   #18' "$logs/host.txt") == 10 ]]
grep -F 'Production refunded | Metal 400/2000 (300 held) | Energy 150/1000 (100 held)' "$logs/client.txt"
