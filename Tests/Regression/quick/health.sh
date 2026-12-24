source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for example in Health FactoryLoss; do
  export RTS_CASE_DIR="$base/$example"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -seconds=10 "-ExecCmds=RTSPause,RTSStep,RTSRun $example"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Script complete' "$log"
  grep -F 'Health target missing' "$log"
  [[ $(grep -c 'Killed   #' "$log") == 1 ]]
  [[ $(grep -c 'Removed   #' "$log") == 1 ]]
  if [[ $example == Health ]]; then
    grep -F 'Health #1 HP 65/100' "$log"
    grep -F 'Health #1 HP 75/100' "$log"
    [[ $(grep -c 'Health #1 HP 100/100' "$log") == 2 ]]
    grep -F 'FullHealth   #1' "$log"
    grep -F 'Health requires a positive entity ID and amount' "$log"
    grep -F 'Missing   #1' "$log"
  else
    grep -F 'Health #2 HP 1/600' "$log"
    grep -F 'Factory #2 product=5 queue=1 work=1/40' "$log"
    grep -F 'Production refunded | Metal 500/2000 (0 held) | Energy 250/1000 (0 held)' "$log"
    [[ $(grep -c 'ProductionCancelled   #2' "$log") == 1 ]]
    grep -F 'Missing   #2' "$log"
    grep -F 'Active 1    Queued 0' "$log"
    if grep -F 'Produced   #' "$log"; then exit 1; fi
  fi
done
