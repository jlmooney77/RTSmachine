#!/usr/bin/env bash
# Reuse a single isolated user directory across native game processes.
set -euo pipefail
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
game='/Engine/Maps/Entry?RTSGame=SurveyLab?RTSEntry=Patrol'
video=(-game -windowed -ForceRes -RenderOffscreen ${RTS_RENDER_API:-} -ResX=1024 -ResY=768)
standard='1,100,0,0,1,0,0,1,100'
comfort='1,75,0,0,0,2,1,1,150'
run_editor "$game" "${video[@]}" -seconds=10 -RTSVisualSmoke -RTSSettingsSmoke -ExecCmds=RTSSettings
grep -F 'RTS settings draft discarded' "$log"
grep -F "RTS settings saved $comfort" "$log"
grep -F 'taken with size: 1024 x 768' "$log"
cp "$log" "$RTS_CASE_DIR/apply.txt"
run_editor "$game" "${video[@]}" -seconds=18 -RTSTacticalSmoke -RTSVisualSmoke
grep -F "RTS settings loaded $comfort" "$log"
grep -F 'rule=PassSecured' "$log"
[[ $(grep -Ec 'Order [0-9]+: Accepted' "$log") == 3 ]]
cp "$log" "$RTS_CASE_DIR/restore.txt"
run_editor "$game" -game -NullRHI -seconds=5 "-ExecCmds=RTSSettingsPreset Standard,RTSGrid,RTSEdgeScroll,RTSSubtitles"
grep -F "RTS settings saved $standard" "$log"
grep -F "RTS settings saved 1,100,0,1,0,0,0,0,100" "$log"
cp "$log" "$RTS_CASE_DIR/reset.txt"
run_editor "$game" -game -NullRHI -seconds=5 "-ExecCmds=RTSSettingsPreset Standard"
grep -F "RTS settings loaded 1,100,0,1,0,0,0,0,100" "$log"
grep -F "RTS settings saved $standard" "$log"
