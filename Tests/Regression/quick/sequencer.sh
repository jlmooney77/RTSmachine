set -euo pipefail
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
run_editor -game -NullRHI -seconds=14 -RTSCampaign=HighApproach \
  "-ExecCmds=RTSCinematicStatus,RTSCinematicCancel,RTSSequencePreview MissingApproach,RTSFocus 120 -90 17,RTSCinematicPlay"
grep -F 'Sequencer playback active' "$log"
grep -F 'Sequencer unavailable id=MissingApproach' "$log"
[[ $(grep -Fc 'Sequencer playing id=Approach' "$log") == 2 ]]
[[ $(grep -Fc 'Sequencer release state=Cancelled' "$log") == 1 ]]
grep -F 'Sequencer camera moved' "$log"
[[ $(grep -Fc 'Sequencer release state=Completed' "$log") == 1 ]]
grep -F 'Camera shot released focus=120.0,-90.0,17.0 cursor=1' "$log"
cp "$log" "$RTS_CASE_DIR/playback.txt"
run_editor -game -NullRHI -seconds=10 -RTSCampaign=SafeLanding
grep -F 'Sequencer fallback id=MissingApproach' "$log"
grep -F 'Cinematic state=Completed shot=2/2' "$log"
[[ $(grep -Fc 'Camera shot released' "$log") == 1 ]]
