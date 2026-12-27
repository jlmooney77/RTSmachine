# Verify that the preview destinations match actual campaign travel.
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for rule in Captured Timeout; do
  RTS_CASE_DIR="$base/$rule"
  mkdir -p "$RTS_CASE_DIR"
  cmds='RTSRun FinalStand'
  next=IndustrialExpansion
  if [[ $rule == Timeout ]]; then cmds='RTSPause,RTSStartTimer Deadline 1,RTSStep'; next=HoldTheLine; fi
  run_editor -game -NullRHI -seconds=9 -RTSCampaign=ConvoyRoad "-ExecCmds=$cmds,RTSCampaignNext"
  grep -F "next=$next rule=$rule" "$RTS_CASE_DIR/output.txt"
  grep -F "current=$next results=1" "$RTS_CASE_DIR/output.txt"
done
