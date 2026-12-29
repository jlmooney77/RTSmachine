set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for attempt in 1 2; do
  RTS_CASE_DIR="$base/$attempt"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -seconds=7 \
    "-ExecCmds=RTSPause,RTSVersion,RTSMatchInfo,RTSSessionInfo,RTSCompatibility 1 3 1,RTSCompatibility 1 1 1,RTSSimulationInfo,RTSStateHash,RTSSnapshotCheck,RTSStep,RTSSimulationInfo,RTSStateHash,RTSSnapshotCheck"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'RTS version simulation=1 protocol=3 content=1 wire=196865' "$log"
  grep -F 'RTS session guest owner=1 seat=Sandbox1 id=' "$log"
  for tick in 0 1; do
    grep -F "RTS snapshot verified schema=1 tick=$tick bytes=" "$log"
  done
  grep -F 'RTS compatible' "$log"
  grep -F 'RTS incompatible: protocol' "$log"
  grep -F 'RTS phase=Paused tick=0 hz=20 nextEntity=1 admitted=1 processed=0 queued=1' "$log"
  grep -F 'RTS phase=Paused tick=1 hz=20 nextEntity=2 admitted=1 processed=1 queued=0' "$log"
  sed -nE 's/.*RTS match=([0-9A-Fa-f]{32}) owner=1 seat=Sandbox1.*/\1/p' "$log" > "$RTS_CASE_DIR/id"
  sed -nE 's/.*RTS state tick=[01] hash=([0-9A-F]{16}).*/\1/p' "$log" > "$RTS_CASE_DIR/hashes"
  [[ $(wc -l < "$RTS_CASE_DIR/id") == 1 && $(sort -u "$RTS_CASE_DIR/hashes" | wc -l) == 2 ]]
done
[[ $(cat "$base/1/id") != "$(cat "$base/2/id")" ]]
[[ $(cat "$base/1/hashes") == "$(cat "$base/2/hashes")" ]]
echo "Distinct matches reproduced the same tick hashes"
