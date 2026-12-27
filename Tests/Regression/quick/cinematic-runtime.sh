# A local cancel must preserve the campaign. A real result must interrupt playback.
set -euo pipefail
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
run_editor -game -NullRHI -seconds=15 -RTSCampaign=SignalHeights \
  "-ExecCmds=RTSCampaignValidate TwinVigil,RTSCinematicPlay,RTSCinematicCancel,RTSCinematicCancel,RTSFocus 120 -90 17,RTSCinematicPlay,RTSRun FinalStand,RTSCinematicPlay,RTSCampaignNext"
grep -F 'Campaign validation passed: TwinVigil' "$log"
grep -F 'Camera shot rejected' "$log"
[[ $(grep -Fc 'Cinematic state=Cancelled shot=1/3' "$log") == 1 ]]
[[ $(grep -Fc 'Cinematic state=Interrupted shot=1/3' "$log") == 1 ]]
grep -F 'Camera shot released focus=120.0,-90.0,17.0 cursor=1' "$log"
grep -F 'No cinematic opening available' "$log"
grep -F 'current=IndustrialExpansion results=1' "$log"
grep -F 'Cinematic state=Playing shot=1/2' "$log"
grep -F 'Cinematic state=Playing shot=2/2' "$log"
[[ $(grep -Fc 'Cinematic state=Completed shot=2/2' "$log") == 1 ]]
[[ $(grep -Fc 'Camera shot released' "$log") == 3 ]]
