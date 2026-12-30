#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
# Keep the same isolated config between launches. Muting must survive a restart.
for mode in audible muted; do
  controls=''
  if [[ $mode == audible ]]; then
    controls='RTSMute Combat 1,RTSVolume Combat 35,RTSMute Master 1,RTSMute Master 0,'
  fi
  RTS_OFFLINE_AUDIO=1 run_editor '/Engine/Maps/Entry?RTSGame=AudioLab' -game -NullRHI -seconds=6 \
    "-ExecCmds=RTSEffects 0,RTSRun Effects,RTSAudio,RTSStateHash,${controls}RTSVolume Combat 101,RTSAudio"
  cp "$log" "$RTS_CASE_DIR/$mode.txt"
  grep -F 'render mode: Deterministic' "$log"
  grep -F 'Script complete' "$log"
  grep -F 'Use Master, Combat, Support or Construction' "$log"
  grep -F 'Audio mix Combat=35(muted)' "$log"
  sed -nE 's/.*RTS state tick=22 hash=([0-9A-F]{16}).*/\1/p' "$log" >"$RTS_CASE_DIR/$mode.hash"
  [[ $(wc -l <"$RTS_CASE_DIR/$mode.hash") == 1 ]]
done
grep -F 'Audio routed fire=1 impact=2 heal=1 complete=0 started=4 active=4' "$RTS_CASE_DIR/audible.txt"
grep -F 'started=4 active=1' "$RTS_CASE_DIR/audible.txt"
grep -F 'started=4 active=0' "$RTS_CASE_DIR/audible.txt"
grep -F 'Audio routed fire=0 impact=0 heal=1 complete=0 started=1 active=1' "$log"
[[ $(<"$RTS_CASE_DIR/audible.hash") == "$(<"$RTS_CASE_DIR/muted.hash")" ]]
RTS_OFFLINE_AUDIO=1 run_editor '/Engine/Maps/Entry?RTSGame=AudioLab' -game -NullRHI -seconds=6 \
  '-ExecCmds=RTSRun Assembly,RTSAudio,RTSVolume Construction 0,RTSVolume Combat 100,RTSMute Combat 0'
grep -F 'Audio routed fire=0 impact=0 heal=0 complete=1 started=1 active=1' "$log"
grep -F 'started=1 active=0' "$log"

# Entering replay stops live playback. Seeking has no historical one-shots.
mkdir -p "$RTS_CASE_DIR/history"
RTS_CASE_DIR="$RTS_CASE_DIR/history" RTS_OFFLINE_AUDIO=1 run_editor '/Engine/Maps/Entry?RTSGame=AudioLab' -game -NullRHI -seconds=6 \
  '-ExecCmds=RTSPause,RTSStep,RTSSpawnAt 102 0 -1200 0,RTSStep,RTSHistoryStart,RTSDamage 2 5,RTSStep,RTSAudio,RTSHistoryStop,RTSReplay,RTSReplaySeek 3,RTSAudio,RTSVolume Support 44,RTSReplayClose,RTSAudio,RTSHeal 2 5,RTSStep,RTSAudio,RTSRemove 2,RTSStep,RTSAudio'
history="$RTS_CASE_DIR/history/output.txt"
grep -F 'RTS replay paused tick=3' "$history"
grep -F 'Audio routed fire=0 impact=0 heal=0 complete=0 started=0 active=0' "$history"
grep -F 'Support=44' "$history"
grep -F 'started=1 active=0' "$history"
grep -F 'started=2 active=1' "$history"
grep -F 'started=2 active=0' "$history"
if grep -F 'RTS replay read-only' "$history"; then exit 1; fi

# Use fresh output directories for the left, right and muted mixer probes.
bash Tests/Regression/audio-spatial.sh
