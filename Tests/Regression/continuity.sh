#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
# Share only this run's isolated profile. Keep each process's output for the final audit.
play() {
  run_editor '/Engine/Maps/Entry?RTSGame=IronFront' -game -NullRHI -seconds=7 "-ExecCmds=$2"
  cp "$RTS_CASE_DIR/output.txt" "$RTS_CASE_DIR/$1.txt"
}
steps=$(printf 'RTSStep,%.0s' {1..20})
play baseline "RTSPause,RTSStep,RTSSave Drill,RTSStateHash,RTSBuy 5,${steps}RTSStateHash,RTSSave Drill"
slot="$RTS_CASE_DIR/Saved/SaveGames/Matches/slot_drill.rtsg"
test -s "$slot"
test -s "$slot.bak"
printf 'truncated' > "$slot"
play recovery "RTSPause,RTSStateHash,RTSLoad Drill,RTSStateHash,RTSLoadBackup Drill,RTSStateHash,RTSHistoryStart,RTSBuy 5,${steps}RTSHistoryStop,RTSHistoryVerify,RTSHistorySave Drill,RTSStateHash,RTSSnapshotCheck"
test -s "$RTS_CASE_DIR/Saved/CommandHistory/history_drill.rtsh"
play playback "RTSPause,RTSLoadBackup Drill,RTSStateHash,RTSHistoryVerifyFile Drill,RTSReplayOpen Drill,RTSReplaySeek 11,RTSStep,RTSReplaySeek 21,RTSReplayClose,RTSStateHash"
"$RTS_PYTHON" -B Tests/Regression/production.py recovery
