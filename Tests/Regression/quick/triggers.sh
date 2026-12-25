source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for mission in SignalGate PulseChain; do
  export RTS_CASE_DIR="$base/$mission"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  if [[ $mission == SignalGate ]]; then
    commands="RTSPause,RTSRun SignalGate,RTSTriggers,RTSVariable Score,RTSTrigger unknown"
    run_editor -game -NullRHI -seconds=7 -RTSMission=SignalGate "-ExecCmds=$commands"
    grep -F 'Script complete' "$log"
    grep -F 'Mission trigger Visit fired=2 pending=0 skipped=0 errors=0' "$log"
    grep -F 'Mission trigger Bonus scheduled tick=2 due=5' "$log"
    grep -F 'Mission trigger Bonus fired tick=5' "$log"
    [[ $(grep -Fc 'Mission trigger Bonus scheduled tick=' "$log") == 1 ]]
    [[ $(grep -Fc 'Mission trigger Bonus fired tick=' "$log") == 1 ]]
    grep -F 'Mission variable Score=12' "$log"
    grep -F 'Mission trigger unavailable' "$log"
  else
    commands="RTSPause,RTSStep,RTSStep,RTSStep,RTSStep,RTSStep,RTSStep,RTSStep,RTSStep"
    commands+=",RTSTrigger finish,RTSTimer Pulse,RTSVariable Score,RTSVariable Armed"
    run_editor -game -NullRHI -seconds=7 -RTSMission=PulseChain "-ExecCmds=$commands"
    for tick in 3 5 7; do grep -F "Mission trigger Count fired tick=$tick " "$log"; done
    grep -F 'Mission trigger Finish fired tick=7' "$log"
    grep -F 'Mission trigger Finish fired=1 pending=0 skipped=2 errors=0' "$log"
    grep -F 'Mission timer Pulse stopped remaining=0 period=2 fires=3' "$log"
    grep -F 'Mission variable Score=3' "$log"
    grep -F 'Mission variable Armed=false' "$log"
  fi
done
