#!/usr/bin/env bash
# Exercise a late join and subsequent deltas with real UE connections on desktop.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${UE_ROOT:?Set UE_ROOT to your UE 5.9 directory}"
logs="${RTS_CASE_DIR:-$PWD/Saved/SnapshotTests/run-$$}"
source Tests/Regression/ue.sh
resolve_editor
mkdir -p "$logs"
echo "Snapshot logs in $logs"
port=${RTS_TEST_PORT:-17857}
common=("-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" -game -NullRHI -Unattended -NoSound -NoSplash -NoP4 -NoAutoConnect -stdout -nopause)
# Pace the headless fixture so the initial pose is still live when the client joins.
MSYS2_ARG_CONV_EXCL='*' "$editor" "$project" "/Engine/Maps/Entry?listen" "${common[@]}" \
  -port="$port" -MULTIHOME=127.0.0.1 -seconds=62 "-UserDir=$logs/host" \
  "-ExecCmds=t.MaxFPS 60,RTSRun SnapshotTest" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0; i<120; i++)); do
  if grep -q 'LogRTS: Display: Snapshot ready for join' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -q 'LogRTS: Display: Snapshot ready for join' "$logs/host.txt" || {
  echo "Host did not publish the fixture. Check host.txt." >&2
  exit 1
}
client="$logs/client.txt"
MSYS2_ARG_CONV_EXCL='*' "$editor" "$project" "127.0.0.1:$port" "${common[@]}" \
  -seconds=33 -RTSSnapshotSmoke "-UserDir=$logs/client" > "$client" 2>&1
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs/host.txt" "$client"; then exit 1; fi
# Compare the complete initial pose and final survivor against the host, including owner and tick.
initial=$(sed -n 's/.*LogRTS: Display: \(Net #1 owner=.*\)/\1/p' "$logs/host.txt" | tr -d '\r')
survivor=$(sed -n 's/.*LogRTS: Display: \(Net #2 owner=.*\)/\1/p' "$logs/host.txt" | tr -d '\r')
[[ "$initial" == *'XYZ=(120.000,-80.000,50.000)'* && "$initial" == *'0.707107,0.707107) tick=2' ]]
[[ "$survivor" == *'key=1'* ]]
grep -F "$initial" "$client" | sed -n '1p'
grep -F 'Net #' "$client" | tail -1 | grep -F "$survivor"
grep -F 'Received Snapshot tick=543 entities=2' "$client"
grep -F 'Net #3 owner=' "$client" | grep -F 'key=2' | sed -n '1p'
grep -F 'Net #1 owner=' "$client" | grep -F 'XYZ=(220.000,-80.000,50.000)' | sed -n '1p'
grep -F 'Received Snapshot tick=' "$client" | tail -1 | grep -F 'tick=573 entities=1'
echo "RTS network snapshot checks passed"
