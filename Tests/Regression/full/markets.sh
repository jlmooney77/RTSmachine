#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
source Tests/Regression/market-balances.sh
base=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17860}
for count in 1 2 6 15; do
  RTS_CASE_DIR="$base/host$count"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  run_editor "/Engine/Maps/Entry?listen?RTSManifest=ExchangeKit?RTSEntry=Market$count" \
    -game -NullRHI -MULTIHOME=127.0.0.1 "-port=$port" -seconds=55 &
  host=$!
  for ((i=0;i<100;i++)); do
    if grep -Fq 'Account opened' "$log" 2>/dev/null || ! kill -0 "$host"; then break; fi
    sleep 1
  done
  RTS_CASE_DIR="$base/client$count"
  mkdir -p "$RTS_CASE_DIR"
  run_editor "127.0.0.1:$port?RTSJoinManifest=ExchangeKit" -game -NullRHI -RTSResourceSmoke -seconds=10
  wait "$host"
  grep -F 'RTS registry accepted peer' "$log"
  grep -F "Account opened | $(balances "$count" 0)" "$log"
  if grep -F 'Trade 1 type 102:' "$log"; then exit 1; fi
  grep -F "Account opened | $(balances "$count" 0)" "$RTS_CASE_DIR/output.txt"
  grep -F "Trade 1 type 102: Reserved | $(balances "$count" 1)" "$RTS_CASE_DIR/output.txt"
  grep -F "Trade 2 type 102: Refunded | $(balances "$count" 0)" "$RTS_CASE_DIR/output.txt"
done
