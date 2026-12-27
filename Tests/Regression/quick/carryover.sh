# Fresh, restored and repeated loads use the same source result.
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
run_editor -game -NullRHI -seconds=10 -RTSCampaign=SupplyConvoy \
  "-ExecCmds=RTSRun FinalStand,RTSCampaignSave Convoy,RTSCampaignNext,RTSCampaignNext"
grep -F 'Campaign travel pending' "$log"
grep -F 'Campaign saved slot=Convoy id=SupplyConvoy state=BetweenMissions' "$log"
check_opening() {
  [[ $(grep -Fc 'Campaign opening seat=West metal=950 energy=360' "$log") == 1 ]]
  [[ $(grep -Fc 'Base online | Metal 950/2000 (0 held) | Energy 360/1000 (0 held)' "$log") == 1 ]]
  grep -F 'current=IndustrialExpansion results=1' "$log"
}
check_opening
cp "$log" "$RTS_CASE_DIR/travel.txt"
for slot in Convoy Auto; do
  run_editor -game -NullRHI -seconds=10 "-ExecCmds=RTSCampaignResume $slot"
  grep -F "Resuming campaign slot=$slot id=SupplyConvoy" "$log"
  check_opening
  cp "$log" "$RTS_CASE_DIR/$slot.txt"
done
