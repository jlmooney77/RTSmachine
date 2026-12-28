# Reuse one isolated user directory across real process exits.
source Tests/Regression/ue.sh
profile="$RTS_CASE_DIR/Profile"
mkdir -p "$profile"
export RTS_CASE_DIR="$profile"
play_case() {
  local name=$1
  shift
  run_editor -game -NullRHI -seconds=10 "$@"
  log="$profile/$name.txt"
  cp "$profile/output.txt" "$log"
}

play_case Save -RTSCampaign=ReliefWatch \
  "-ExecCmds=RTSCampaignValidate CheckpointTrail,RTSCampaignSave First,RTSCampaignSave First,RTSPause,RTSStartTimer Deadline 1,RTSSave First,RTSStartTimer Deadline 99,RTSLoad First,RTSStep,RTSCampaignSave Route,RTSCampaignSaves"
grep -F 'RTS saved slot=first ' "$log"
grep -F 'RTS loaded slot=first ' "$log"
test -s "$profile/Saved/SaveGames/Matches/slot_first.rtsg"
grep -F 'Campaign validation passed: CheckpointTrail' "$log"
grep -F 'Campaign saved slot=Auto id=ReliefWatch state=BetweenMissions' "$log"
grep -F 'Campaign slot=route id=ReliefWatch state=BetweenMissions' "$log"
saves="$profile/Saved/SaveGames/Campaigns"
test -s "$saves/slot_first.rts.bak"
test -s "$saves/slot_route.rts"
play_case Resume "-ExecCmds=RTSCampaignResume rOuTe,RTSCampaignResume First"
grep -F 'Campaign travel pending' "$log"
grep -F 'current=IndustrialExpansion results=1' "$log"
grep -F 'Campaign saved slot=Auto id=ReliefWatch state=Active' "$log"
play_case Auto "-ExecCmds=RTSCampaignResume Auto"
grep -F 'current=IndustrialExpansion results=1' "$log"
play_case Active "-ExecCmds=RTSCampaignResume First"
grep -F 'current=FinalStand results=0' "$log"

# Only damage a new fixture in this test profile.
printf 'truncated' > "$saves/slot_broken.rts"
play_case Rejected -RTSCampaign=CheckpointTrail \
  "-ExecCmds=RTSCampaignSave ../Bad,RTSCampaignSave Auto,RTSCampaignResume Broken,RTSCampaignResume Missing,RTSCampaignResume Route,RTSCampaignStatus"
grep -F 'Save rejected: Invalid slot' "$log"
grep -F 'Auto is reserved' "$log"
grep -F 'Resume rejected: Damaged checkpoint' "$log"
grep -F 'Resume rejected: Slot unavailable' "$log"
grep -F 'Resume rejected: different pinned campaign' "$log"
grep -F 'Campaign id=CheckpointTrail state=Active' "$log"
[[ $(grep -Fc 'RTS mission initialized id=' "$log") == 1 ]]
