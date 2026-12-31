#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
root=$RTS_CASE_DIR
for mode in left right muted; do
  RTS_CASE_DIR="$root/$mode"
  mkdir -p "$RTS_CASE_DIR"
  y=-3100
  mute=0
  if [[ $mode == right ]]; then y=1300; fi
  if [[ $mode == muted ]]; then mute=1; fi
  RTS_OFFLINE_AUDIO=1 run_editor '/Engine/Maps/Entry?RTSGame=AudioLab?RTSEntry=Pass' -game -NullRHI -seconds=6 \
    "-ExecCmds=RTSAudioMeasure,RTSPause,RTSStep,RTSMute Combat $mute,RTSSpawnAt 102 0 $y 0,RTSStep,RTSDamage 2 15,RTSStep,RTSAudio"
  grep -F 'RTS offline frames=' "$RTS_CASE_DIR/output.txt"
  awk -v mode="$mode" '/RTS offline frames=/ {
    split($(NF-2),f,"="); split($(NF-1),l,"="); split($NF,r,"=")
    if (f[2]+0<1 || l[2] !~ /^[0-9]+[.][0-9]+$/ || r[2] !~ /^[0-9]+[.][0-9]+$/) exit 1
    if (mode=="left" && l[2]>0.0001 && l[2]>1.2*r[2]) ok=1
    if (mode=="right" && r[2]>0.0001 && r[2]>1.2*l[2]) ok=1
    if (mode=="muted" && l[2]+r[2]<0.000001) ok=1
  } END {exit !ok}' "$RTS_CASE_DIR/output.txt"
done
RTS_CASE_DIR="$root/demo"
mkdir -p "$RTS_CASE_DIR"
RTS_OFFLINE_AUDIO=1 run_editor '/Engine/Maps/Entry?RTSGame=AudioLab?RTSEntry=Pass' -game -NullRHI -seconds=13 '-ExecCmds=RTSRun Audio'
grep -F 'Site #7 type=101 builder=0 work=60/60' "$RTS_CASE_DIR/output.txt"
grep -F 'Audio demonstration finished' "$RTS_CASE_DIR/output.txt"
grep -F 'Script complete' "$RTS_CASE_DIR/output.txt"
