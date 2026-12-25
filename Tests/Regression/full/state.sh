# Verify what East actually receives, including direct queries for inaccessible fields.
set -euo pipefail
logs=$(cygpath -am "$RTS_CASE_DIR")
port=${RTS_TEST_PORT:-17866}
common=(-game -NullRHI -NoSound -NoP4 -Unattended -NoAutoConnect -NoSplash -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "/Engine/Maps/Entry?listen?RTSMission=SignalRelay" "${common[@]}" \
  -port="$port" -MULTIHOME=127.0.0.1 -seconds=50 "-UserDir=$logs/host" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -q 'Mission waiting for players' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -F 'Mission waiting for players' "$logs/host.txt"
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
  -RTSStateSmoke -seconds=18 "-UserDir=$logs/client" > "$logs/client.txt" 2>&1
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs/host.txt" "$logs/client.txt"; then exit 1; fi
log="$logs/client.txt"
[[ $(grep -Fc 'Mission variable Supplies=10' "$log") == 2 ]]
grep -F 'Mission variable EastScore=11' "$log"
grep -F 'Mission timer EastClock ' "$log"
grep -F 'Mission timer Pulse ' "$log"
[[ $(grep -Fc 'Mission field unavailable' "$log") == 2 ]]
if grep -E 'Mission (variable (Reserve|WestScore)=|timer (InternalClock|WestClock) |variable Supplies=999)' "$log"; then exit 1; fi
grep -F 'Mission expiration id=InternalClock tick=100 count=1' "$logs/host.txt"
[[ $(grep -Fc 'Mission expiration id=Countdown ' "$logs/host.txt") == 1 ]]
grep -F 'Mission expiration id=Pulse tick=60 count=3' "$logs/host.txt"
