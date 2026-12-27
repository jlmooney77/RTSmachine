# East requests Fey locally. The server's strategy still assigns Infernal.
set -euo pipefail
logs=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17889}
peer() {
  local name=$1
  shift
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "$@" -game -NullRHI -NoSound -NoP4 -Unattended \
    -NoAutoConnect -NoSplash -stdout -nopause "-UserDir=$logs/$name" \
    "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
    >"$logs/$name.txt" 2>&1
}
peer host '/Engine/Maps/Entry?listen' -RTSReference -RTSStrategy=BorderClash -port="$port" -MULTIHOME=127.0.0.1 -seconds=60 &
host=$!
for ((i=0;i<100;i++)); do
  if grep -Fq 'Base online' "$logs/host.txt" || ! kill -0 "$host"; then break; fi
  sleep 1
done
grep -F 'Faction seat=West id=Fey' "$logs/host.txt"
peer client "127.0.0.1:$port" -RTSEastFaction=Fey -seconds=16
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs"/*.txt; then exit 1; fi
grep -F 'Faction assigned seat=East id=Infernal' "$logs/host.txt"
grep -F 'Faction seat=East id=Infernal' "$logs/client.txt"
grep -F 'Base online | Metal 700/2000 (0 held) | Energy 250/1000 (0 held)' "$logs/client.txt"
[[ $(grep -Fc '   Created   #' "$logs/host.txt") == 16 ]]
