#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
# Each invocation exits before the next opens this isolated profile.
profile="$RTS_CASE_DIR/Profile"
mkdir -p "$profile"
export RTS_CASE_DIR="$profile"
play() {
  local role=$1 commands=$2
  shift 2
  run_editor -game -NullRHI -seconds=8 "$@" "-ExecCmds=$commands"
  log="$profile/$role.txt"
  cp "$profile/output.txt" "$log"
}
practice=(-RTSPractice -RTSStrategy=SummitRush)
steps=$(printf 'RTSStep,%.0s' {1..250})
play save "RTSPause,${steps}RTSSave Battle,RTSQuickSave,RTSStateHash,RTSStep,RTSStateHash,RTSQuickLoad,RTSStateHash,RTSSave Auto,RTSSave ../Bad,RTSSaves" "${practice[@]}" -RTSAutoSaveSeconds=5
grep -F 'RTS saved slot=battle tick=250 ' "$log"
grep -F 'RTS saved slot=auto tick=200 ' "$log"
grep -F 'RTS loaded slot=quick tick=250 ' "$log"
grep -F 'RTS match slots=3' "$log"
[[ $(grep -c 'RTS invalid or reserved save slot' "$log") == 2 ]]
hashes() { sed -nE 's/.*RTS state tick=([0-9]+) hash=([0-9A-F]{16}).*/\1 \2/p' "$1"; }
mapfile -t baseline < <(hashes "$log")
[[ ${#baseline[@]} == 3 && ${baseline[0]} == "250 "* && ${baseline[1]} == "251 "* && ${baseline[2]} == "${baseline[0]}" ]]
slots="$profile/Saved/SaveGames/Matches"
test -s "$slots/slot_auto.rtsg.bak"
printf 'truncated' > "$slots/slot_broken.rtsg"
play restore "RTSPause,RTSLoad bAtTle,RTSHistoryStart,RTSStateHash,RTSStep,RTSHistoryVerify,RTSStateHash,RTSLoad Broken,RTSLoad Missing,RTSStateHash,RTSLoadBackup Auto,RTSHistory,RTSSnapshotCheck,RTSLoad Battle,RTSResume" "${practice[@]}"
grep -F 'RTS history verified tick=251 inputs=0 ' "$log"
grep -F 'RTS history empty' "$log"
grep -F 'RTS loaded slot=battle tick=250 ' "$log"
grep -F 'RTS load rejected: corrupt or incompatible match' "$log"
grep -F 'RTS load failed reading match file' "$log"
grep -F 'RTS loaded slot=auto tick=100 ' "$log" | grep -F 'backup=1'
grep -F 'RTS snapshot verified schema=1 tick=100 ' "$log"
grep -F 'Match ended winner=P2147483647 tick=341' "$log"
mapfile -t resumed < <(hashes "$log")
[[ ${#resumed[@]} == 3 && ${resumed[0]} == "${baseline[0]}" && ${resumed[1]} == "${baseline[1]}" && ${resumed[2]} == "${baseline[1]}" ]]
play mismatch 'RTSPause,RTSStateHash,RTSLoad Battle,RTSStateHash' -RTSPractice -RTSStrategy=SummitSiege
grep -F 'RTS load rejected: corrupt or incompatible match' "$log"
mapfile -t unchanged < <(hashes "$log")
[[ ${#unchanged[@]} == 2 && ${unchanged[0]} == "${unchanged[1]}" ]]
echo "Standalone mid-battle restore, continued victory, autosave, backup and rollback passed"
