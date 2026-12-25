source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=32 -RTSMission=Waypoints -RTSMissionViewSmoke \
  "-ExecCmds=RTSPause,RTSRun SupplyLine"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Mission view Waypoints LIVE rows=4' "$log"
grep -F 'View row Stockpile Active  0/100 marker=1' "$log"
grep -F 'View row Stockpile Completed  100/100 marker=0' "$log"
grep -F 'View row Workshop Active  0/1 marker=1' "$log"
grep -F 'View row Workshop Completed  1/1 marker=0' "$log"
grep -F 'View row Recruit Completed  1/1 marker=0' "$log"
grep -F 'Script complete' "$log"
