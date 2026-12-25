# Only the server specifies the mission. A second connection receives the East slot.
set -euo pipefail
logs=$(cygpath -am "$RTS_CASE_DIR")
port=${RTS_TEST_PORT:-17864}
common=(-game -NullRHI -NoSound -NoP4 -Unattended -NoAutoConnect -NoSplash -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "/Engine/Maps/Entry?listen?RTSMission=BorderPatrol" "${common[@]}" \
  -port="$port" -MULTIHOME=127.0.0.1 -seconds=50 "-UserDir=$logs/host" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -q 'Created   #1' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -F 'Created   #1' "$logs/host.txt"
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
  -seconds=18 "-UserDir=$logs/client" > "$logs/client.txt" 2>&1
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs/host.txt" "$logs/client.txt"; then exit 1; fi
log="$logs/host.txt"
[[ $(grep -Fc 'RTS mission initialized id=BorderPatrol' "$log") == 1 ]]
[[ $(grep -c 'Created   #' "$log") == 2 ]]
grep -F 'Mission slot=West starter=WestScout type=1' "$log"
grep -F 'Mission slot=East starter=EastScout type=1' "$log"
[[ $(grep 'Mission slot=' "$log" | cut -d= -f5 | sort -u | wc -l) == 2 ]]
