#!/usr/bin/env bash
set -euo pipefail
# Exercise the same visible reports on two layouts, with audio enabled on the client.
export RTS_TEST_PORT=${RTS_TEST_PORT:-18787}
bash Tests/Regression/full/effects.sh AudioLab
grep -F 'Audio routed fire=0 impact=1 heal=0 complete=0 started=1' "$RTS_CASE_DIR/Ridge/client.txt"
grep -F 'Audio routed fire=0 impact=2 heal=0 complete=0 started=2' "$RTS_CASE_DIR/Pass/client.txt"
