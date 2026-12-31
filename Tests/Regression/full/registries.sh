#!/usr/bin/env bash
# A peer offering only the child cannot take the seat reserved for a compatible client.
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17860}
mkdir -p "$base/host" "$base/child" "$base/client"
RTS_CASE_DIR="$base/host"
run_editor '/Engine/Maps/Entry?listen?RTSManifest=AllianceKit?RTSGame=AllianceKit.Battle?RTSEntry=Duel' \
  -game -NullRHI -MULTIHOME=127.0.0.1 "-port=$port" -seconds=105 &
host=$!
log="$base/host/output.txt"
for ((i=0;i<100;i++)); do
  if grep -Fq 'Base online' "$log" 2>/dev/null || ! kill -0 "$host"; then break; fi
  sleep 1
done
grep -F 'RTS manifest id=AllianceKit game=IronFront entry=Duel' "$log"
RTS_CASE_DIR="$base/child"
if run_editor "127.0.0.1:$port?RTSJoinManifest=NorthPack" -game -NullRHI -seconds=9; then
  echo "Expected the child-only join to fail" >&2
  exit 1
fi
grep -F 'RTS registry rejected incompatible peer' "$log"
grep -F 'Incompatible RTS registry' "$base/child/output.txt"
if grep ': Error:' "$base/child/output.txt" | grep -vF 'Incompatible RTS registry'; then exit 1; fi
if grep -E 'Fatal error:|Assertion failed:|Ensure condition failed|Faction seat=East' "$base/child/output.txt"; then exit 1; fi
RTS_CASE_DIR="$base/client"
run_editor "127.0.0.1:$port" -game -NullRHI -RTSTerritorySmoke -seconds=18
wait "$host"
grep -F 'RTS registry accepted peer' "$log"
grep -F 'Faction seat=East id=Infernal' "$base/client/output.txt"
grep -F 'Snapshot match' "$base/client/output.txt"
if grep -F 'Snapshot mismatch' "$base/client/output.txt"; then exit 1; fi
