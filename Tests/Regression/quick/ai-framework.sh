set -euo pipefail
source Tests/Regression/ue.sh
root="$RTS_CASE_DIR"
for strategy in GuardPost RiverPatrol; do
  RTS_CASE_DIR="$root/$strategy"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -RTSPractice "-RTSStrategy=$strategy" -seconds=16 \
    "-ExecCmds=RTSPause,RTSStep,RTSRun $strategy"
  log="$RTS_CASE_DIR/output.txt"
  if [[ $strategy == GuardPost ]]; then
    grep -F 'AI East=Sentinel decisions=7 moves=1 attacks=0 rejected=0' "$log"
    grep -F 'AI East=Sentinel decisions=11 moves=1 attacks=1 rejected=0' "$log"
    [[ $(grep -Fc 'Health #4 HP 135/150' "$log") == 2 ]]
  else
    grep -F 'AI East=Outrider decisions=7 moves=1 attacks=0 rejected=0' "$log"
    grep -F 'AI East=Outrider decisions=14 moves=3 attacks=0 rejected=0' "$log"
  fi
  grep -F 'Script complete' "$log"
done
