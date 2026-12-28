set -euo pipefail
source Tests/Regression/ue.sh
root="$RTS_CASE_DIR"
for strategy in FirstStrike TwinSpear; do
  RTS_CASE_DIR="$root/$strategy"
  mkdir -p "$RTS_CASE_DIR"
  profile=Raider
  wave=1
  if [[ $strategy == TwinSpear ]]; then profile=Marshal; wave=2; fi
  run_editor -game -NullRHI -RTSPractice "-RTSStrategy=$strategy" -seconds=65 \
    "-ExecCmds=RTSPause,RTSStep,RTSRun $strategy"
  log="$RTS_CASE_DIR/output.txt"
  grep -E "Strategy East=$profile research=2 builds=2 training=$wave gathers=[1-9][0-9]* assault=1" "$log"
  grep -F "Script complete" "$log"
  grep -F "Victory   #0   P2147483647" "$log"
  if grep -E "AI East=.* rejected=[1-9]" "$log"; then exit 1; fi
done
