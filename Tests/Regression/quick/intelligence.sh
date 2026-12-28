set -euo pipefail
source Tests/Regression/ue.sh
root="$RTS_CASE_DIR"
for strategy in SilentWatch FieldReports; do
  RTS_CASE_DIR="$root/$strategy"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -RTSPractice "-RTSStrategy=$strategy" -seconds=12 \
    "-ExecCmds=RTSPause,RTSStep,RTSRun SilentWatch"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Intelligence rows=8 maps=1 remembered=0 shared=0' "$log"
  grep -F 'Intelligence rows=16 maps=1 remembered=0 shared=0' "$log"
  grep -F 'Visibility #12 remembered' "$log"
  grep -F 'Ability completed VenomDart #4' "$log"
  grep -F 'Script complete' "$log"
  # Check actual serialized row lists before, during and after scouting.
  awk '/LogRTS: Display: Snapshot tick=/ {phase++}
       /LogRTS: Display: Net #12 / {if (phase!=2) bad=1; found++}
       END {exit !(phase==3 && found==1 && !bad)}' "$log"
  if [[ $strategy == SilentWatch ]]; then
    grep -F 'Status #12 none' "$log"
  else
    grep -F 'Status #12 Venom stacks=1' "$log"
  fi
done
