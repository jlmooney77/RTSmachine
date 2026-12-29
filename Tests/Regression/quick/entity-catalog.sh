#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
steps=$(printf 'RTSStep,%.0s' {1..12})
run_editor '/Engine/Maps/Entry?RTSGame=FoundryLab' -game -NullRHI -seconds=9 \
  "-ExecCmds=RTSPause,RTSStep,RTSType 101,RTSType 102,RTSSelect 1,RTSHistoryStart,RTSProduce,RTSStep,RTSAnimation 1,${steps}RTSHistoryStop,RTSReplay,RTSReplaySeek 14,RTSAnimation 2,RTSAnimations 0,RTSAnimation 2,RTSReplayClose,RTSAnimation 2,RTSPosition 2,RTSResources,RTSSpawn 103,RTSSpawn 104,RTSSpawn 105,RTSStep,RTSVisuals,RTSStateHash,RTSSave Workshop,RTSStep,RTSLoad Workshop,RTSStateHash,RTSVisuals"
log="$RTS_CASE_DIR/output.txt"
for marker in 'RTS catalog id=Workshop types=5 starter=101' 'Entity AssemblyBay' 'Entity Surveyor' \
  'Animation #1 FactoryMotion state=Produce' 'Animation #2 ScoutMotion state=Idle' 'Product=102' 'Damage=12' 'K102 XYZ' 'Production completed | Metal 425/2000 (0 held)' 'RTS replay paused tick=14 range=1-14' 'RTS replay closed' 'RTS saved slot=workshop' 'RTS loaded slot=workshop'; do
  grep -F "$marker" "$log"
done
[[ $(grep -Fc 'Presented 5 entities' "$log") == 2 ]]
mapfile -t hashes < <(sed -nE 's/.*RTS state tick=([0-9]+) hash=([0-9A-F]{16}).*/\1 \2/p' "$log")
[[ ${#hashes[@]} == 2 && ${hashes[0]} == "${hashes[1]}" ]]
grep -F 'Animation #2 disabled' "$log"
[[ $(grep -Fc 'Animation #2 ScoutMotion state=Idle' "$log") == 2 ]]
echo "Catalog production and restoration matched"

# Keep the same user directory so the native game sees the Workshop save.
cp "$log" "$RTS_CASE_DIR/catalog.txt"
run_editor -game -NullRHI -seconds=6 '-ExecCmds=RTSPause,RTSStep,RTSStateHash,RTSLoad Workshop,RTSStateHash'
grep -F 'RTS load rejected: corrupt or incompatible match' "$log"
mapfile -t native < <(sed -nE 's/.*RTS state tick=([0-9]+) hash=([0-9A-F]{16}).*/\1 \2/p' "$log")
[[ ${#native[@]} == 2 && ${native[0]} == "${native[1]}" ]]
echo "Native match rejected the catalog save without changing state"
