# Reuse the same profile across launches to exercise the saved decision boundary.
set -euo pipefail
source Tests/Regression/ue.sh
play_decision() {
  local name=$1
  shift
  run_editor -game -NullRHI -seconds=10 "$@"
  log="$RTS_CASE_DIR/$name.txt"
  cp "$RTS_CASE_DIR/output.txt" "$log"
}
play_decision Choose -RTSCampaign=Crossroads \
  "-ExecCmds=RTSBeginMission,RTSRun FinalStand,RTSCampaignChoices,RTSCampaignNext,RTSCampaignChoose Missing,RTSCampaignSave Pending,RTSCampaignChoose supply,RTSCampaignChoose Defend,RTSCampaignHistory,RTSCampaignSave Chosen,RTSCampaignNext"
grep -F 'Campaign option Supply' "$log"
grep -F 'Campaign option Defend' "$log"
grep -F 'Choose a campaign route first' "$log"
grep -F 'Invalid campaign choice' "$log"
grep -F 'state=AwaitingChoice' "$log"
grep -F 'No pending campaign decision' "$log"
grep -F 'Campaign result mission=FinalStand rule=Captured' "$log" | grep -F 'choice=Supply'
grep -F 'current=IndustrialExpansion results=1 choice=Supply' "$log"
[[ $(grep -Fc 'Decision mission=FinalStand options=0 selected=Supply' "$log") == 1 ]]

play_decision Resume "-ExecCmds=RTSCampaignResume Chosen"
grep -F 'current=IndustrialExpansion results=1 choice=Supply' "$log"
play_decision Pending "-ExecCmds=RTSCampaignResume Pending,RTSCampaignChoose Missing,RTSCampaignChoose Defend"
grep -F 'Campaign option Defend' "$log"
grep -F 'Invalid campaign choice' "$log"
grep -F 'current=HoldTheLine results=1 choice=Defend' "$log"
play_decision Fixed -RTSCampaign=Crossroads \
  "-ExecCmds=RTSBeginMission,RTSPause,RTSStartTimer Deadline 1,RTSStep,RTSCampaignChoose Supply,RTSCampaignNext"
grep -F 'No pending campaign decision' "$log"
grep -F 'current=HoldTheLine results=1 choice=-' "$log"
