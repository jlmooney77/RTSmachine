source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for mission in ReliefColumn BlockedPass; do
  export RTS_CASE_DIR="$base/$mission"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  if [[ $mission == ReliefColumn ]]; then
    run_editor -game -NullRHI -seconds=12 -RTSMission=ReliefColumn "-ExecCmds=RTSPause,RTSRun ReliefColumn"
    grep -F 'Script complete' "$log"
    grep -F 'Mission trigger Dispatch skipped tick=' "$log"
    grep -F 'K5 XYZ (400.000, 400.000, 0.000)' "$log"
    grep -F 'K5 XYZ (400.000, 1000.000, 0.000)' "$log"
  else
    commands="RTSPause,RTSTeleport 1 300 0 0,RTSStep,RTSGroups,RTSVariable Sent,RTSResources"
    commands+=",RTSTeleport 2 -1200 1000 0,RTSTeleport 1 0 0 0,RTSStep,RTSTeleport 1 300 0 0,RTSStep"
    commands+=",RTSGroups,RTSTriggers,RTSVariable Sent,RTSResources"
    run_editor -game -NullRHI -seconds=7 -RTSMission=BlockedPass "-ExecCmds=$commands"
    grep -F 'Mission trigger Dispatch action-3-spawn-blocked tick=2' "$log"
    grep -F 'Mission group Escort slot=West live none' "$log"
    grep -F 'Mission variable Sent=false' "$log"
    grep -F 'Mission group Escort slot=West live #3 #4' "$log"
    grep -F 'Mission variable Sent=true' "$log"
    grep -F 'Mission trigger Dispatch fired=1 pending=0 skipped=0 errors=1' "$log"
  fi
  [[ $(grep -Fc 'Mission trigger Dispatch fired tick=' "$log") == 1 ]]
  [[ $(grep -Fc 'Mission notice Escort dispatched. Received 100 Metal.' "$log") == 1 ]]
  [[ $(grep -Fc 'Mission balance | Metal 600/2000 (0 held)' "$log") == 1 ]]
done
