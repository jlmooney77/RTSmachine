# Exercise editor-authored assets using only the runtime game.
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for scenario in FoundryLesson FoundryRush Timeout; do
  export RTS_CASE_DIR="$base/$scenario"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  if [[ $scenario == Timeout ]]; then
    run_editor -game -NullRHI -seconds=38 -RTSMission=FoundryRush
    grep -F 'Mission objective Factory1 failed 0/1 required tick=601 timeout' "$log"
    grep -F 'Defeat | Match ended winner=none tick=601 objective=0 rule=DeadlineMissed' "$log"
    if grep -F 'Mission notice Objective complete.' "$log"; then exit 1; fi
    continue
  fi
  run_editor -game -NullRHI -seconds=14 -RTSMission="$scenario" \
    "-ExecCmds=RTSPause,RTSMissionValidate,RTSSelect 1,RTSBuild 4 500 0 0,RTSResume"
  grep -F 'Mission validation passed' "$log"
  grep -F 'Mission objective Factory1 completed 1/1' "$log"
  [[ $(grep -Fc 'Mission trigger Report1 fired tick=' "$log") == 1 ]]
  [[ $(grep -Fc 'Mission notice Objective complete.' "$log") == 1 ]]
  if [[ $scenario == FoundryRush ]]; then
    grep -E 'Victory .*Match ended .*rule=FactoryOnline' "$log"
  elif grep -F 'Match ended' "$log"; then
    exit 1
  fi
done
