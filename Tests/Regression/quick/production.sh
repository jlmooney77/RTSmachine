source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for example in Produce BlockedExit; do
  export RTS_CASE_DIR="$base/$example"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -seconds=20 "-ExecCmds=RTSPause,RTSStep,RTSRun $example"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Script complete' "$log"
  [[ $(grep -c 'Produced   #' "$log") == 1 ]]
  if [[ $example == Produce ]]; then
    grep -F 'Factory #5 product=5 queue=2 work=1/40 blocked=0 rally=500.0 -600.0 0.0 orders: 1 2' "$log"
    grep -F 'Production refunded | Metal 325/2000 (300 held) | Energy 150/1000 (100 held)' "$log"
    grep -F 'Production completed | Metal 325/2000 (0 held) | Energy 150/1000 (0 held)' "$log"
    grep -F 'K5 XYZ (500.000, -600.000, 0.000)' "$log"
  else
    grep -F 'Factory #2 product=5 queue=1 work=40/40 blocked=1' "$log"
    [[ $(grep -c 'ExitBlocked   #2' "$log") == 1 ]]
    grep -F 'Production blocked | Metal 200/2000 (300 held) | Energy 150/1000 (100 held)' "$log"
    grep -F 'Production completed | Metal 200/2000 (0 held) | Energy 150/1000 (0 held)' "$log"
    grep -F 'K5 XYZ (-320.000, -600.000, 0.000)' "$log"
  fi
done
