# Positive paths use normal player orders. Also try skipping the first checkpoint.
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for mission in IndustrialExpansion HoldTheLine OperationNorthernPass; do
  export RTS_CASE_DIR="$base/$mission"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  commands="RTSPause,RTSMissionValidate"
  case "$mission" in
    IndustrialExpansion) rule=IndustryOnline; duration=30 ;;
    HoldTheLine) rule=LineHeld; duration=38 ;;
    OperationNorthernPass)
      rule=PassSecured; duration=18
      commands+=",RTSTeleport 1 600 -400 0,RTSStep,RTSVariable RouteStage,RTSTeleport 1 -250 -400 0,RTSStep"
      ;;
  esac
  run_editor -game -NullRHI -RTSMissionViewSmoke "-seconds=$duration" "-RTSMission=$mission" "-ExecCmds=$commands,RTSRun $mission"
  grep -F 'Mission validation passed' "$log"
  grep -F 'Script complete' "$log"
  grep -E "Victory .*Match ended .*rule=$rule" "$log"
  [[ $(grep -Fc "Mission outcome rule=$rule " "$log") == 1 ]]
  case "$mission" in
    IndustrialExpansion)
      [[ $(grep -Fc 'Mission trigger DeliveryBonus fired tick=' "$log") == 1 ]]
      grep -F 'Mission objective Recruit completed 1/1' "$log" ;;
    HoldTheLine)
      grep -F 'Mission trigger Assault fired tick=1' "$log"
      grep -F 'Mission outcome rule=LineHeld tick=601' "$log" ;;
    OperationNorthernPass)
      grep -F 'Mission trigger Extraction skipped tick=' "$log"
      grep -F 'Mission variable RouteStage=0' "$log"
      for gate in Ridge Beacon Extraction; do
        grep -E "View row $gate Checkpoint .*marker=1" "$log"
        [[ $(grep -Fc "Mission trigger $gate fired tick=" "$log") == 1 ]]
      done ;;
  esac
done
