#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
# Same profile, separate processes. A verification never applies replay state to the live game.
play() {
  local role=$1 commands=$2
  run_editor -game -NullRHI -seconds=6 "-ExecCmds=$commands"
  log="$RTS_CASE_DIR/$role.txt"
  cp "$RTS_CASE_DIR/output.txt" "$log"
  [[ $(grep -F 'RTS state tick=' "$log" | sed 's/.*RTS state //' | sort -u | wc -l) == 1 ]]
  [[ $(grep -Fc 'RTS state tick=' "$log") == 2 ]]
}
play record 'RTSPause,RTSStep,RTSHistoryStart,RTSSpawn 1,RTSBuy 5,RTSDamage 1 10,RTSStep,RTSStep,RTSHistoryStop,RTSStateHash,RTSHistoryVerify,RTSStateHash,RTSHistorySave Trial,RTSHistorySave ../Bad'
grep -F 'RTS history stopped start=1 end=3 inputs=3' "$log"
grep -F 'RTS history input tick=2 sequence=3 trade' "$log"
grep -F 'RTS invalid history slot' "$log"
hash=$(sed -nE 's/.*RTS state tick=3 hash=([0-9A-F]{16}).*/\1/p' "$log" | head -1)
# Phase 7.4 sandbox fingerprint. Network-only changes must preserve playback.
[[ "$hash" == 4C3A9F8C45A7EAD8 ]]
grep -F "RTS history verified tick=3 inputs=3 hash=$hash" "$log"
folder="$RTS_CASE_DIR/Saved/CommandHistory"
test -s "$folder/history_trial.rtsh"
printf 'damaged' > "$folder/history_broken.rtsh"
play replay 'RTSPause,RTSStateHash,RTSHistoryVerifyFile tRial,RTSHistoryVerifyFile Broken,RTSHistoryVerifyFile Missing,RTSReplayOpen Broken,RTSReplayOpen Trial,RTSReplaySeek 3,RTSReplayClose,RTSStateHash'
grep -F "RTS history verified tick=3 inputs=3 hash=$hash" "$log"
grep -F 'RTS history rejected: invalid or incompatible recording' "$log"
grep -F 'RTS replay rejected' "$log"
grep -F 'RTS replay paused tick=3 range=1-3' "$log"
grep -F 'RTS history file unavailable' "$log"
grep -F 'RTS state tick=0 hash=' "$log"
