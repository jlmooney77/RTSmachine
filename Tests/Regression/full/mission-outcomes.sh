# A remote player removes its last unit, then attempts another gameplay order.
set -euo pipefail
logs=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17868}
common=(-game -NullRHI -NoSound -NoP4 -Unattended -NoAutoConnect -NoSplash -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
option=RTSMission=LastScout
client_args=()
if [[ ${1:-} == campaign ]]; then
  option=RTSCampaign=BorderCommand
  client_args+=(-RTSCampaignSmoke)
elif [[ ${1:-} == campaign-authoring ]]; then
  option=RTSCampaign=RiverPatrol
elif [[ ${1:-} == cinematics ]]; then
  option=RTSCampaign=CrossingWatch
elif [[ ${1:-} == cinematic-runtime ]]; then
  option=RTSCampaign=TwinVigil
elif [[ ${1:-} == sequencer ]]; then
  option=RTSCampaign=RelayApproach
elif [[ ${1:-} == dialogue ]]; then
  option=RTSCampaign=SilentRelay
elif [[ ${1:-} == briefing ]]; then
  option=RTSCampaign=ScoutOrders
fi
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "/Engine/Maps/Entry?listen?$option" "${common[@]}" \
  -port="$port" -MULTIHOME=127.0.0.1 -seconds=50 "-UserDir=$logs/host" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -q 'Mission waiting for players' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -F 'Mission waiting for players' "$logs/host.txt"
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
  -seconds=18 -RTSOutcomeSmoke "${client_args[@]}" "-UserDir=$logs/client" > "$logs/client.txt" 2>&1
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs/host.txt" "$logs/client.txt"; then exit 1; fi
result=$(grep -Eo 'Match ended winner=P[0-9]+ tick=[0-9]+ objective=0 rule=EastLost' "$logs/host.txt")
[[ -n "$result" ]]
grep -F "Victory | $result" "$logs/host.txt"
grep -F "Defeat | $result" "$logs/client.txt"
grep -F 'Snapshot match' "$logs/client.txt"
grep -F 'Match finished or player eliminated' "$logs/client.txt"

if [[ ${1:-} == campaign ]]; then
  grep -F 'Remote Campaign id=BorderCommand state=Active' "$logs/client.txt"
  grep -F 'Campaign save requires standalone authority' "$logs/client.txt"
  grep -F 'Campaign resume requires standalone authority' "$logs/client.txt"
  grep -F 'Campaign load requires authority' "$logs/client.txt"
  [[ $(grep -Fc 'Campaign progression requires host authority' "$logs/client.txt") == 2 ]]
  grep -F 'Campaign abort requires authority' "$logs/client.txt"
  grep -F 'Campaign start requires standalone authority' "$logs/client.txt"
  status=$(grep -Eo 'Campaign id=BorderCommand state=Completed entry=LastScout next=none rule=EastLost tick=[0-9]+ winner=[0-9]+' "$logs/host.txt")
  [[ -n "$status" ]]
  grep -F "Remote $status" "$logs/client.txt"
fi
