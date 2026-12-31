#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
video=(-NullRHI)
if [[ ${1:-} == --render ]]; then
  video=(-RenderOffscreen -windowed -ResX=1280 -ResY=720 ${RTS_RENDER_API:-})
fi
for layout in Ridge Pass; do
  run_editor "/Engine/Maps/Entry?RTSGame=TerrainLab?RTSEntry=$layout" -game "${video[@]}" -seconds=6 \
    '-ExecCmds=RTSPause,RTSStep,RTSTerrain 0 0,RTSTerrain 2500 -1000,RTSSpawnEnemy 102 0 1500 0,RTSSpawnAt 103 -800 -1400 0,RTSSpawnAt 102 0 -1000 0,RTSStep,RTSVisibility 2,RTSSelect 3,RTSPreview 101 2500 -1000 0,RTSPreview 101 -1700 -1600 0,RTSClearSelection,RTSSelect 4,RTSHistoryStart,RTSMove 0 1000 0,RTSStep,RTSPosition 4,RTSHistoryStop,RTSHistorySave Hill,RTSHistoryVerifyFile Hill,RTSStateHash,RTSSave Hill,RTSStep,RTSLoad Hill,RTSStateHash,RTSSnapshotCheck,RTSReplayOpen Hill,RTSReplaySeek 3,RTSReplayClose,RTSStateHash'
  cp "$log" "$RTS_CASE_DIR/$layout.txt"
  grep -F 'height=150.0 walk=1 build=0' "$log"
  grep -F 'Placement rejected (result=14)' "$log"
  grep -F 'Placement valid' "$log"
  grep -F 'RTS loaded slot=hill tick=3' "$log"
  grep -F 'RTS snapshot verified schema=2 tick=3' "$log"
  visible=3
  if [[ $layout == Pass ]]; then visible=4; fi
  grep -F "RTS replay paused tick=3 range=2-3 speed=1.00 seat=Sandbox1 visible=$visible" "$log"
  mapfile -t hashes < <(sed -nE 's/.*RTS state tick=3 hash=([0-9A-F]{16}).*/\1/p' "$log")
  [[ ${#hashes[@]} == 3 && "${hashes[2]}" == "${hashes[0]}" && ${hashes[0]} == "${hashes[1]}" ]]
  printf '%s\n' "${hashes[0]}" > "$RTS_CASE_DIR/$layout.hash"
  grep -F "RTS history verified tick=3 inputs=1 hash=${hashes[0]}" "$log"
done
grep -F 'Terrain HighRidge height=550.0 walk=0 build=0' "$RTS_CASE_DIR/Ridge.txt"
grep -F 'Visibility #2 hidden' "$RTS_CASE_DIR/Ridge.txt"
grep -F '#4 P1 K102 XYZ (-31.354, -993.601, 0.000)' "$RTS_CASE_DIR/Ridge.txt"
grep -F 'Terrain OpenPass height=0.0 walk=1 build=1' "$log"
grep -F 'Visibility #2 visible' "$log"
grep -F '#4 P1 K102 XYZ (0.000, -968.000, 0.000)' "$log"
