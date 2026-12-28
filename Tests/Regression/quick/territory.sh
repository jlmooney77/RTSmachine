set -euo pipefail
source Tests/Regression/ue.sh
root="$RTS_CASE_DIR"
for strategy in RidgeControl TwinWells; do
  RTS_CASE_DIR="$root/$strategy"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -RTSPractice "-RTSStrategy=$strategy" -seconds=14 \
    "-ExecCmds=RTSPause,RTSStep,RTSRun $strategy"
  log="$RTS_CASE_DIR/output.txt"
  grep -E 'Territory Ridge owner=[0-9]+ claimant=-1 progress=0/40 contested=0' "$log"
  grep -F 'Territory Ridge +25 Metal | Metal 525/2000' "$log"
  grep -F 'Script complete' "$log"
  if [[ $strategy == TwinWells ]]; then
    awk '/Territory Spring owner=2147483647 / {s=s substr($0,index($0,"contested=")+10,1)}
         END {exit !(s=="010")}' "$log"
  else
    grep -E 'Territory Ridge owner=-1 claimant=[0-9]+ progress=[1-9][0-9]?/40' "$log"
  fi
done
