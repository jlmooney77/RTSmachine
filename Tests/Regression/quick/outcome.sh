source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for example in Victory Draw; do
  export RTS_CASE_DIR="$base/$example"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -seconds=9 "-ExecCmds=RTSPause,RTSStep,RTSRun $example"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Script complete' "$log"
  [[ $(grep -c 'MatchStarted   #0' "$log") == 1 ]]
  if [[ $example == Victory ]]; then
    grep -F 'Playing | objective=11 remaining=2' "$log"
    grep -E 'Victory [|] Match ended winner=P[0-9]+ tick=124 objective=11' "$log"
    grep -F 'Match finished or player eliminated' "$log"
    grep -F 'Finished | Tick 124' "$log" | grep -F 'Active 3    Queued 0'
    [[ $(grep -c 'Victory   #0' "$log") == 1 ]]
  else
    grep -F 'Draw | Match ended winner=none tick=4 objective=0' "$log"
    grep -F 'Finished | Tick 4 ' "$log" | grep -F 'Active 0    Queued 0'
    [[ $(grep -c 'Draw   #0' "$log") == 1 ]]
  fi
done
