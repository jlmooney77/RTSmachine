# Force a host advance after the first result and verify the same remote seat can act twice.
set -euo pipefail
logs=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17871}
common=(-NullRHI -NoSound -NoP4 -Unattended -NoAutoConnect -NoSplash -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
campaign=BorderRelay
role=("/Engine/Maps/Entry?listen" -game -RTSTransitionSmoke)
if [[ ${1:-} == dedicated ]]; then role=(/Engine/Maps/Entry -server); fi
if [[ ${1:-} == decisions || ${2:-} == decisions ]]; then
  campaign=ScoutCouncil
  if [[ ${1:-} == decisions ]]; then role+=(-RTSDecisionSmoke); fi
  common+=(-RTSCampaignSmoke)
fi
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "${role[@]}" "-RTSCampaign=$campaign" "${common[@]}" \
  -port="$port" -MULTIHOME=127.0.0.1 -seconds=95 "-UserDir=$logs/host" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -Eq 'Mission waiting for players|Dedicated authority ready' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
if [[ ${1:-} == dedicated ]]; then
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
    -game -seconds=60 "-UserDir=$logs/west" > "$logs/west.txt" 2>&1 &
  west=$!
  for ((i=0;i<35;i++)); do grep -q 'Mission waiting for players' "$logs/host.txt" && break; sleep 1; done
fi
grep -F 'Mission waiting for players' "$logs/host.txt"
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
  -game -seconds=24 -RTSOutcomeSmoke "-UserDir=$logs/client" > "$logs/client.txt" 2>&1
wait "$host"
if [[ ${1:-} == dedicated ]]; then wait "$west"; fi
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs"/*.txt; then exit 1; fi
[[ $(grep -Fc 'Campaign server travel target=CrossingGuard' "$logs/host.txt") == 1 ]]
[[ $(grep -Fc 'Mission deployed entities=2' "$logs/host.txt") == 2 ]]
for seat in West East; do
  [[ $(grep -Fc "Mission human slot=$seat " "$logs/host.txt") == 2 ]]
done
grep -F 'Campaign opening seat=West metal=220 energy=90' "$logs/host.txt"
grep -F 'Campaign opening seat=East metal=320 energy=115' "$logs/host.txt"
grep -F 'Base online | Metal 320/2000 (0 held) | Energy 115/1000 (0 held)' "$logs/client.txt"
grep -F "Remote Campaign id=$campaign state=Completed" "$logs/client.txt" | grep -F 'current=CrossingGuard results=2'
[[ $(grep -Fc 'Snapshot match' "$logs/client.txt") == 2 ]]
