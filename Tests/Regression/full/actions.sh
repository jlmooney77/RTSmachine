# West crosses the checkpoint. Only East receives the escort, funds and notice.
set -euo pipefail
logs=$(cygpath -am "$RTS_CASE_DIR")
port=${RTS_TEST_PORT:-17867}
common=(-game -NullRHI -NoSound -NoP4 -Unattended -NoAutoConnect -NoSplash -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "/Engine/Maps/Entry?listen?RTSMission=AlliedRelief" "${common[@]}" \
  -port="$port" -MULTIHOME=127.0.0.1 -seconds=55 "-ExecCmds=RTSRun AlliedRelief" "-UserDir=$logs/host" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -q 'Mission waiting for players' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -F 'Mission waiting for players' "$logs/host.txt"
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
  -seconds=22 "-UserDir=$logs/client" > "$logs/client.txt" 2>&1
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs/host.txt" "$logs/client.txt"; then exit 1; fi
hostlog="$logs/host.txt"
client="$logs/client.txt"
grep -F 'Script complete' "$hostlog"
east=$(sed -n 's/.*Mission human slot=East player=\([0-9]*\).*/\1/p' "$hostlog")
[[ -n $east ]]
grep -F "#3 P$east K5 XYZ (400.000, 400.000, 0.000)" "$hostlog"
grep -F "#4 P$east K5 XYZ (400.000, 1000.000, 0.000)" "$hostlog"
[[ $(grep -Fc 'Mission notice Escort dispatched. Received 100 Metal.' "$client") == 1 ]]
grep -F 'Mission balance | Metal 600/2000 (0 held)' "$client"
if grep -E 'Mission notice Escort|Mission balance \| Metal 600' "$hostlog"; then exit 1; fi
