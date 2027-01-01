#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
source Tests/Regression/market-balances.sh
base=$RTS_CASE_DIR
for count in 1 2 6 15; do
  RTS_CASE_DIR="$base/Market$count"
  mkdir -p "$RTS_CASE_DIR"
  run_editor "/Engine/Maps/Entry?RTSManifest=ExchangeKit?RTSEntry=Market$count" -game -NullRHI -seconds=7 \
    "-ExecCmds=RTSPause,RTSStep,RTSBuy 102,RTSStep,RTSSnapshotCheck,RTSSave Ledger,RTSStep,RTSLoad Ledger,RTSCost 102,RTSRefund 102,RTSStep"
  log="$RTS_CASE_DIR/output.txt"
  grep -F "Trade 1 type 102: Reserved | $(balances "$count" 1)" "$log"
  grep -F 'RTS snapshot verified schema=1' "$log"
  grep -F 'RTS loaded slot=ledger tick=2' "$log"
  grep -F "Reserved=1 | $(balances "$count" 1)" "$log"
  grep -F "Trade 2 type 102: Refunded | $(balances "$count" 0)" "$log"
done
RTS_CASE_DIR="$base/route"
mkdir -p "$RTS_CASE_DIR"
run_editor -game -NullRHI -seconds=12 -RTSCampaign=ReserveRoute \
  "-ExecCmds=RTSSnapshotCheck,RTSRun FinalStand,RTSCampaignSave Parts,RTSCampaignNext"
grep -F 'RTS snapshot verified schema=5' "$RTS_CASE_DIR/output.txt"
grep -F 'Parts 100/100 (0 held)' "$RTS_CASE_DIR/output.txt"
run_editor -game -NullRHI -seconds=12 "-ExecCmds=RTSCampaignResume Parts"
grep -F 'Resuming campaign slot=Parts id=ReserveRoute' "$RTS_CASE_DIR/output.txt"
grep -F 'Parts 100/100 (0 held)' "$RTS_CASE_DIR/output.txt"
