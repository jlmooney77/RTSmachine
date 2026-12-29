#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
run_editor '/Engine/Maps/Entry?RTSGame=AtlasLab' -game -NullRHI -seconds=6 \
  '-ExecCmds=RTSPause,RTSStep,RTSMap,RTSPosition 1,RTSStateHash,RTSSave Deck,RTSStep,RTSLoad Deck,RTSStateHash,RTSHistoryStart,RTSSpawn 102,RTSStep,RTSHistoryStop,RTSHistorySave Deck,RTSHistoryVerifyFile Deck,RTSReplayOpen Deck,RTSReplaySeek 2,RTSReplayClose,RTSFocus 5001 0 0,RTSSpawnAt 102 0 0 2001,RTSStep'
grep -F 'RTS map=CrossDeck world=RelayWorld level=/Game/Levels/RelayDeck starts=2' "$log"
grep -F 'RTS level=/Game/Levels/RelayDeck home=(0,-1350,0) bounds=(-5000,-5000,-500)-(5000,5000,2000)' "$log"
grep -F '#1 P1 K101 XYZ (0.000, -1500.000, 0.000)' "$log"
grep -F 'RTS loaded slot=deck tick=1' "$log"
mapfile -t hashes < <(sed -nE 's/.*RTS state tick=1 hash=([0-9A-F]{16}).*/\1/p' "$log")
[[ ${#hashes[@]} == 2 && ${hashes[0]} == "${hashes[1]}" ]]
grep -F 'RTS history verified tick=2 inputs=1' "$log"
grep -F 'RTS replay paused tick=2 range=1-2' "$log"
grep -F 'Focus outside world bounds.' "$log"
grep -F 'OutsideBounds' "$log"
cp "$log" "$RTS_CASE_DIR/cross.txt"

# Same level and catalog, different player starts. Never restore the first layout.
run_editor '/Engine/Maps/Entry?RTSGame=AtlasLab?RTSEntry=LongDeck' -game -NullRHI -seconds=6 \
  '-ExecCmds=RTSPause,RTSStep,RTSMap,RTSPosition 1,RTSLoad Deck,RTSPosition 1,RTSHistoryVerifyFile Deck,RTSReplayOpen Deck'
grep -F 'RTS map=LongDeck world=RelayWorld level=/Game/Levels/RelayDeck starts=2' "$log"
grep -F 'RTS level=/Game/Levels/RelayDeck home=(-2250,0,0)' "$log"
grep -F 'RTS history rejected: invalid or incompatible recording' "$log"
grep -F 'RTS replay rejected' "$log"
grep -F 'RTS load rejected: corrupt or incompatible match' "$log"
[[ $(grep -Fc '#1 P1 K101 XYZ (-2500.000, 0.000, 0.000)' "$log") == 2 ]]
