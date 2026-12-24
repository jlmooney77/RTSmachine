source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for example in Construct CancelBuild; do
  export RTS_CASE_DIR="$base/$example"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -seconds=12 "-ExecCmds=RTSPause,RTSStep,RTSRun $example"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Script complete' "$log"
  grep -F 'Construction reserved | Metal 400/2000 (100 held) | Energy 200/1000 (50 held)' "$log"
  grep -E 'Site #3 type=11 builder=2 work=[1-5][0-9]?/60' "$log"
  if [[ $example == Construct ]]; then
    grep -F 'Placement valid' "$log"
    grep -F 'Site #3 type=11 builder=0 work=60/60' "$log"
    grep -F 'Construction completed | Metal 400/2000 (0 held) | Energy 200/1000 (0 held)' "$log"
  else
    grep -F 'Placement rejected' "$log"
    grep -F 'Occupied   #2' "$log"
    grep -F 'NoSite   #2' "$log"
    grep -F 'Construction refunded | Metal 500/2000 (0 held) | Energy 250/1000 (0 held)' "$log"
    [[ $(grep -c 'Construction refunded |' "$log") == 1 ]]
  fi
done

export RTS_CASE_DIR="$base/Factory"
mkdir -p "$RTS_CASE_DIR"
run_editor -game -NullRHI -seconds=21 "-ExecCmds=RTSPause,RTSStep,RTSRun Factory"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Placement rejected (result=34)' "$log"
grep -F 'Placement valid' "$log"
grep -F 'Cargo delivered | Metal 625/2000' "$log"
grep -F 'Construction reserved | Metal 25/2000 (600 held) | Energy 50/1000 (200 held)' "$log"
grep -F 'Construction completed | Metal 25/2000 (0 held) | Energy 50/1000 (0 held)' "$log"
grep -F 'Site #5 type=4 builder=0 work=100/100' "$log"
grep -F 'Script complete' "$log"
