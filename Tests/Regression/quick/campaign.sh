# Validate launch, terminal state, ordered preview and fail-closed startup.
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
scenario() {
  export RTS_CASE_DIR="$base/$1"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
}

scenario NorthernFront
run_editor -game -NullRHI -seconds=32 -RTSCampaign=NorthernFront \
  "-ExecCmds=RTSPause,RTSCampaigns,RTSCampaignValidate NorthernFront,RTSCampaignMissions,RTSRun IndustrialExpansion"
grep -F 'Campaign asset id=TrainingCampaign ' "$log"
grep -F 'Campaign validation passed: NorthernFront' "$log"
grep -F 'Campaign mission 3: OperationNorthernPass' "$log"
grep -F 'RTS mission initialized id=IndustrialExpansion ' "$log"
grep -F 'Campaign id=NorthernFront state=Active entry=IndustrialExpansion next=none' "$log"
[[ $(grep -Fc 'Campaign id=NorthernFront state=BetweenMissions entry=IndustrialExpansion next=HoldTheLine rule=IndustryOnline' "$log") == 1 ]]
[[ $(grep -Fc 'RTS mission initialized id=' "$log") == 1 ]]

scenario Controller
run_editor -game -NullRHI -RTSPadTest=6 -seconds=38
grep -F 'Campaign id=NorthernFront state=Active' "$log"
grep -F 'Gamepad order Gather' "$log"
grep -F 'Campaign id=NorthernFront state=BetweenMissions entry=IndustrialExpansion next=HoldTheLine rule=IndustryOnline' "$log"

grep -F 'current=HoldTheLine results=1' "$log"

scenario Training
run_editor -game -NullRHI -seconds=7 -RTSCampaign=trainingcampaign \
  "-ExecCmds=RTSRun FinalStand,RTSCampaignStatus"
grep -F 'Campaign id=TrainingCampaign state=Completed entry=FinalStand next=none rule=Captured' "$log"

scenario Timeout
run_editor -game -NullRHI -seconds=7 -RTSCampaign=TrainingCampaign \
  "-ExecCmds=RTSPause,RTSStartTimer Deadline 1,RTSStep,RTSCampaignStatus"
grep -F 'Campaign id=TrainingCampaign state=Failed entry=FinalStand next=none rule=Timeout' "$log"

scenario Abort
run_editor -game -NullRHI -seconds=7 -RTSCampaign=TrainingCampaign \
  "-ExecCmds=RTSCampaignAbort,RTSRun FinalStand,RTSCampaignStatus"
grep -F 'Campaign id=TrainingCampaign state=Aborted' "$log"
grep -F 'Mission outcome rule=Captured' "$log"
if grep -F 'state=Completed' "$log"; then exit 1; fi

scenario Travel
run_editor -game -NullRHI -seconds=14 \
  "-ExecCmds=RTSCampaignLoad NorthernFront,RTSCampaignStatus,RTSCampaignStart NorthernFront"
grep -F 'Campaign id=NorthernFront state=Loaded' "$log"
grep -F 'Campaign id=NorthernFront state=Active' "$log"

for bad in Unknown Conflict Duplicate; do
  scenario "$bad"
  args=(-RTSCampaign=TrainingCampaign)
  reason='Specify one campaign without other startup modes'
  case "$bad" in
    Unknown) args=(-RTSCampaign=MissingCampaign); reason='Unknown campaign ID MissingCampaign' ;;
    Conflict) args+=(-RTSMission=FinalStand) ;;
    Duplicate) args+=(-RTSCampaign=NorthernFront) ;;
  esac
  if run_editor -game -NullRHI -seconds=5 "${args[@]}"; then exit 1; fi
  grep -F "RTS campaign rejected: $reason" "$log"
  grep -F 'RTS gameplay blocked after initialization failure' "$log"
  if grep -E 'Created   #|Account opened|RTS mission initialized|Fatal error:|Assertion failed:|Ensure condition failed' "$log"; then exit 1; fi
  if grep ': Error:' "$log" | grep -vF "RTS campaign rejected: $reason"; then exit 1; fi
done
