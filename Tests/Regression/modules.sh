#!/usr/bin/env bash
# Exercise the actual world adapter with and without a local presentation.
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
RTS_CASE_DIR="$base/server"
mkdir -p "$RTS_CASE_DIR"
run_editor '/Engine/Maps/Entry?RTSGame=GlacierDemo' -server -NullRHI -seconds=7 \
  -MULTIHOME=127.0.0.1 "-port=${RTS_TEST_PORT:-17860}" "-LogCmds=LogTemp Verbose"
RTS_CASE_DIR="$base/travel"
mkdir -p "$RTS_CASE_DIR"
run_editor '/Engine/Maps/Entry?RTSMenu=ReferenceField' -game -NullRHI -RTSMenuSmoke \
  -seconds=18 "-LogCmds=LogTemp Verbose"
"$RTS_PYTHON" -B Tests/Regression/modules.py "$base"
