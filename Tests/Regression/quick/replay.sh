#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=7 "-ExecCmds=RTSPause,RTSStep,RTSHistoryStart,RTSReplay,RTSSpawn 1,RTSStep,RTSStep,RTSHistoryStop,RTSStateHash,RTSReplay,RTSReplaySeek 3,RTSReplayStep -1,RTSReplaySeek 1,RTSReplaySpeed 2,RTSReplayPlay,RTSReplayPause,RTSReplaySpeed 9,RTSReplaySeek 4,RTSSpawn 1,RTSStep,RTSReplayClose,RTSStateHash,RTSReplay,RTSReplaySpeed 4,RTSReplayPlay"
log="$RTS_CASE_DIR/output.txt"
grep -F 'RTS replay unavailable' "$log"
grep -F 'RTS replay paused tick=1 range=1-3 speed=1.00 seat=Sandbox1 visible=1' "$log"
grep -F 'RTS replay paused tick=2 range=1-3 speed=1.00 seat=Sandbox1 visible=2' "$log"
grep -F 'RTS replay playing tick=1 range=1-3 speed=2.00' "$log"
grep -F 'RTS replay speed must be' "$log"
grep -F 'RTS replay tick outside recording' "$log"
[[ $(grep -Fc 'RTS replay read-only' "$log") == 2 ]]
grep -F 'RTS replay closed' "$log"
[[ $(grep -Fc 'RTS state tick=3 hash=' "$log") == 2 ]]
[[ $(grep -F 'RTS state tick=' "$log" | sed 's/.*RTS state //' | sort -u | wc -l) == 1 ]]
grep -F 'RTS replay paused tick=3 range=1-3 speed=4.00' "$log"
