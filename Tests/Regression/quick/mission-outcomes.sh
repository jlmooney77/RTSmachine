source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for result in Captured Timeout; do
  export RTS_CASE_DIR="$base/$result"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  commands="RTSPause,RTSStartTimer Deadline 1"
  if [[ $result == Captured ]]; then
    commands+=",RTSRun FinalStand"
  else
    commands+=",RTSStep,RTSOutcome"
  fi
  run_editor -game -NullRHI -seconds=9 -RTSMission=FinalStand "-ExecCmds=$commands"
  grep -F 'Mission expiration id=Deadline' "$log"
  [[ $(grep -Fc "Mission outcome rule=$result " "$log") == 1 ]]
  if [[ $result == Captured ]]; then
    grep -F 'Script complete' "$log"
    grep -E 'Victory .*Match ended winner=P[0-9]+ .*rule=Captured' "$log"
  else
    grep -E 'Defeat .*Match ended winner=none .*rule=Timeout' "$log"
  fi
done
