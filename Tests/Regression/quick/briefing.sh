set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for rule in Captured Timeout; do
  export RTS_CASE_DIR="$base/$rule"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  commands='RTSRun FinalStand'
  result=Victory
  next=IndustrialExpansion
  if [[ $rule == Timeout ]]; then
    commands='RTSPause,RTSStartTimer Deadline 1,RTSStep'
    result=Defeat
    next=HoldTheLine
  fi
  run_editor -game -NullRHI -seconds=10 -RTSCampaign=FrontierOrders \
    "-ExecCmds=RTSBriefing,RTSDebrief,RTSStats,RTSBeginMission,$commands,RTSDebrief,RTSCampaignNext"
  grep -F 'Briefing mission=FinalStand wait=1' "$log"
  grep -F 'Paused | ' "$log"
  grep -F 'No mission debrief' "$log"
  grep -F 'Mission underway FinalStand' "$log"
  grep -F "Debrief mission=FinalStand result=$result rule=$rule" "$log"
  grep -F "campaign=BetweenMissions next=$next" "$log"
  grep -F "Briefing mission=$next wait=1" "$log"
done

# Aborting before acknowledgment must release the simulation and discard orders.
export RTS_CASE_DIR="$base/Abort"
mkdir -p "$RTS_CASE_DIR"
run_editor -game -NullRHI -seconds=8 -RTSCampaign=FrontierOrders \
  "-ExecCmds=RTSCampaignAbort,RTSBriefing,RTSStats"
grep -F 'No mission briefing' "$RTS_CASE_DIR/output.txt"
grep -F 'Running | ' "$RTS_CASE_DIR/output.txt"

# Retrying a victory should restore the original orders without the previous outcome.
export RTS_CASE_DIR="$base/Retry"
mkdir -p "$RTS_CASE_DIR"
run_editor -game -NullRHI -seconds=10 -RTSCampaign=FrontierOrders \
  "-ExecCmds=RTSResume,RTSRun FinalStand,RTSCampaignRetry"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Mission underway FinalStand' "$log"
[[ $(grep -Fc 'Briefing mission=FinalStand wait=1' "$log") == 2 ]]
[[ $(grep -Fc 'Debrief mission=FinalStand result=Victory' "$log") == 1 ]]
[[ $(grep -Fc 'current=FinalStand results=0' "$log") -ge 2 ]]
