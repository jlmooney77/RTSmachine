#!/usr/bin/env bash
# Verify independent orders, presentation and convergence with real UE connections on desktop.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${UE_ROOT:?Set UE_ROOT to your UE 5.9 directory}"
logs="${RTS_CASE_DIR:-$PWD/Saved/MultiplayerTests/run-$$}"
source Tests/Regression/ue.sh
resolve_editor
mkdir -p "$logs"
echo "Multiplayer logs in $logs"
port=${RTS_TEST_PORT:-17858}
common=("-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" -game -PktLag=80 -PktLoss=5 -Unattended -NoSound -NoSplash -NoP4 -NoAutoConnect -stdout -nopause)
MSYS2_ARG_CONV_EXCL='*' "$editor" "$project" "/Engine/Maps/Entry?listen" "${common[@]}" \
  -NullRHI -RTSWorkers -RTSHarvestSmoke -port="$port" -MULTIHOME=127.0.0.1 -seconds=80 "-UserDir=$logs/host" \
  "-ExecCmds=RTSPause,RTSStep,RTSHistoryStart,RTSSelect 1,RTSMove 600 0 0,RTSSnapshotCheck,RTSLoad Quick,RTSStep,RTSHistoryStop,RTSHistoryVerify,RTSReplay,RTSResume" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0; i<120; i++)); do
  if grep -q 'LogRTS: Display: T2   Moving' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -q 'LogRTS: Display: T2   Moving' "$logs/host.txt" || {
  echo "Host did not publish the fixture. Check host.txt." >&2
  exit 1
}
video=(-NullRHI)
if [[ "${RTS_RENDER:-0}" == 1 ]]; then
  video=(-RenderOffscreen -windowed -ResX=1600 -ResY=900 ${RTS_RENDER_API:-} -RTSVisualSmoke)
fi
client="$logs/client.txt"
MSYS2_ARG_CONV_EXCL='*' "$editor" "$project" "127.0.0.1:$port" "${common[@]}" \
  "${video[@]}" -seconds=40 -RTSEconomySmoke -RTSMultiplayerSmoke -RTSSnapshotSmoke "-UserDir=$logs/client" > "$client" 2>&1
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs/host.txt" "$client"; then exit 1; fi
for expected in 'Remote presentation and owned selection passed' 'Forbidden or missing target' \
  'Invalid or stale request' 'Rejected #2 (result=8)' 'Order 4: Accepted' 'Order 5: Accepted' \
  'Order 6: Accepted' 'Independent movement converged' 'Remote harvest converged' 'Remote delivery converged' 'Placement valid' 'Remote construction converged' 'Remote production converged' 'Remote attack replicated' 'Remote combat converged' 'Health #7 HP 105/150' 'Remote lethal damage cleanup passed' 'Snapshot match' 'Remote removal and group cleanup passed'; do
  grep -F "LogRTS: Display: " "$client" | grep -F "$expected"
done
grep -F 'RTS replay requires standalone play' "$logs/host.txt"
grep -F 'RTS match saves require standalone play' "$logs/host.txt"
grep -F 'RTS history verified tick=2 inputs=1 ' "$logs/host.txt"
if grep -F 'RTS history input' "$client"; then exit 1; fi
grep -F 'RTS snapshot verified schema=1 tick=1 bytes=' "$logs/host.txt"
if grep -F 'RTS snapshot verified' "$client"; then exit 1; fi
grep -F 'Stopped   #2' "$logs/host.txt"
grep -F 'Queued   #2' "$logs/host.txt"
[[ $(grep -c 'Fired   #7' "$logs/host.txt") == 6 ]]
grep -F 'Killed   #1' "$logs/host.txt"
grep -F 'Damaged   #7' "$logs/host.txt"
[[ $(grep -c 'Killed   #7' "$logs/host.txt") == 1 ]]
[[ $(grep -c 'Removed   #7' "$logs/host.txt") == 1 ]]
grep -F 'Removed   #2' "$logs/host.txt"
if [[ "${RTS_RENDER:-0}" == 1 ]]; then grep -F "Remote viewport pick passed" "$client"; fi
grep -F 'Trade 1 type 5: Reserved' "$client"
grep -F 'Trade 2 type 5: Insufficient funds | Metal 200/2000 (300 held) | Energy 150/1000 (100 held)' "$client"
if grep -F 'Trade 1 type 5: Reserved' "$logs/host.txt"; then exit 1; fi
grep -F 'Cargo delivered | Metal 200/2000 (300 held) | Energy 182/1000 (100 held)' "$client"
if grep -F 'Cargo delivered' "$logs/host.txt"; then exit 1; fi
match=$(sed -nE 's/.*RTS runtime authority match=([0-9A-Fa-f]{32}) phase=Initializing.*/\1/p' "$logs/host.txt")
[[ ${#match} == 32 ]]
grep -F "RTS runtime owner=1 match=$match" "$logs/host.txt"
grep -F "RTS runtime owner=2 match=$match" "$logs/host.txt"
grep -F "RTS runtime replica match=$match" "$client"
echo "RTS multiplayer checks passed"
