# An active cue may be hidden, cancelled and replayed without changing simulation state.
set -euo pipefail
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
run_editor -game -NullRHI -seconds=14 -RTSCampaign=CheckpointRadio \
  "-ExecCmds=RTSSubtitles,RTSDialogueStatus,RTSSubtitles,RTSCinematicCancel,RTSDialogueStatus,RTSCinematicPlay"
grep -F 'Subtitles off' "$log"
grep -F 'Dialogue 1/2 | Scout | I can see the checkpoint.' "$log"
grep -F 'Subtitles on' "$log"
grep -F 'No active dialogue' "$log"
[[ $(grep -Fc 'Dialogue cue=1 speaker=Scout' "$log") == 2 ]]
grep -F 'Dialogue gap' "$log"
[[ $(grep -Fc 'Dialogue cue=2 speaker=Command' "$log") == 1 ]]
[[ $(grep -Fc 'Dialogue cleared' "$log") == 2 ]]
grep -F 'Sequencer release state=Completed' "$log"
cp "$log" "$RTS_CASE_DIR/replay.txt"
run_editor -game -NullRHI -seconds=14 -RTSCampaign=CheckpointRadio \
  "-ExecCmds=RTSRun FinalStand,RTSCampaignNext"
grep -F 'Sequencer release state=Interrupted' "$log"
grep -F 'current=IndustrialExpansion results=1' "$log"
grep -F 'Dialogue cue=1 speaker=Engineer' "$log"
grep -F 'Dialogue cue=2 speaker=Command line=Bring the factory online.' "$log"
[[ $(grep -Fc 'Dialogue cleared' "$log") == 2 ]]
