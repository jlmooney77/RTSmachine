# Exercise real Entry reloads. A second command in the same frame cannot queue another world.
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for route in Captured Timeout Retry; do
  export RTS_CASE_DIR="$base/$route"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  commands=RTSRun\ FinalStand
  next=OperationNorthernPass
  action=RTSCampaignNext
  case "$route" in
    Timeout) commands='RTSPause,RTSStartTimer Deadline 1,RTSStep'; next=HoldTheLine ;;
    Retry) action=RTSCampaignRetry ;;
  esac
  run_editor -game -NullRHI -seconds=10 -RTSCampaign=ForkedPass \
    "-ExecCmds=RTSCampaignValidate FactoryRelief,RTSCampaignNext,$commands,RTSCampaignHistory,$action,RTSCampaignNext"
  grep -F 'Campaign validation passed: FactoryRelief' "$log"
  grep -F 'No eligible next mission' "$log"
  grep -F 'Campaign travel pending' "$log"
  grep -F 'Campaign result mission=FinalStand rule=' "$log"
  [[ $(grep -Fc 'RTS mission initialized id=' "$log") == 2 ]]
  if [[ $route == Retry ]]; then
    [[ $(grep -Ec 'Campaign id=ForkedPass state=Active .*current=FinalStand results=0' "$log") == 2 ]]
    grep -F 'Campaign saved slot=Auto id=ForkedPass state=Active current=FinalStand results=0' "$log"
  else
    grep -F "next=$next rule=$route" "$log"
    grep -F "RTS mission initialized id=$next " "$log"
    grep -F "current=$next results=1" "$log"
  fi
done
