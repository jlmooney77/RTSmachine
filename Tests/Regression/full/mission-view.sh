# Public, private and server-only rows, followed by a late observer.
set -euo pipefail
logs=$(cygpath -am "$RTS_CASE_DIR")
port=${RTS_TEST_PORT:-17869}
common=(-game -RTSMissionViewSmoke -NullRHI -NoSound -NoP4 -Unattended -NoAutoConnect -NoSplash -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "/Engine/Maps/Entry?listen?RTSMission=SplitOrders" "${common[@]}" \
  -port="$port" -MULTIHOME=127.0.0.1 -seconds=105 "-UserDir=$logs/host" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -q 'Mission waiting for players' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -F 'Mission waiting for players' "$logs/host.txt"
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
  -seconds=18 "-UserDir=$logs/client" > "$logs/client.txt" 2>&1
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port?SpectatorOnly=1" "${common[@]}" \
  -seconds=15 "-UserDir=$logs/observer" > "$logs/observer.txt" 2>&1
wait "$host"
grep -F 'Mission observer player=' "$logs/host.txt"
[[ $(grep -Fc 'Mission trigger OpeningGrant fired' "$logs/host.txt") == 1 ]]
for role in host client observer; do
  log="$logs/$role.txt"
  if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:|View row (Audit|InternalClock)|View field Reserve=' "$log"; then exit 1; fi
  grep -F 'View row Shared Active  0/1 marker=1' "$log"
  grep -F 'View field Supplies=15' "$log"
  if grep -F 'View field Supplies=20' "$log"; then exit 1; fi
  for side in West East; do
    if [[ $role == host && $side == West || $role == client && $side == East ]]; then
      grep -F "View row ${side}Plan Active" "$log" | grep -F marker=1
      grep -F "View row ${side}Clock " "$log"
      grep -F "View field ${side}Score=" "$log"
    elif grep -E "View row ${side}(Plan|Clock)|View field ${side}Score=" "$log"; then exit 1; fi
  done
done
