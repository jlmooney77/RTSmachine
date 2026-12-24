source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for example in Combat CeaseFire; do
  export RTS_CASE_DIR="$base/$example"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -seconds=14 "-ExecCmds=RTSPause,RTSStep,RTSRun $example"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Script complete' "$log"
  grep -F 'Combat #2 target=0' "$log"
  if [[ $example == Combat ]]; then
    grep -F 'Combat #2 target=3 nextFireTick=0' "$log"
    grep -F 'Health #3 HP 80/80' "$log"
    grep -F 'Health #3 HP 65/80' "$log"
    grep -F 'K5 XYZ (-200.000, 400.000, 0.000)' "$log"
    grep -F 'Health target missing' "$log"
    [[ $(grep -c 'Killed   #3' "$log") == 1 ]]
    awk '/Fired   #2 / {
      match($0,/T[0-9]+   Fired/)
      tick=substr($0,RSTART+1)+0
      if (++shots>1 && tick-last!=20) exit 1
      last=tick
    } END { if (shots!=6) exit 1 }' "$log"
  else
    grep -F 'InvalidTarget   #2' "$log"
    grep -F 'Health #1 HP 100/100' "$log"
    [[ $(grep -c 'Fired   #2' "$log") == 1 ]]
    [[ $(grep -c 'Health #3 HP 65/80' "$log") == 3 ]]
  fi
done
