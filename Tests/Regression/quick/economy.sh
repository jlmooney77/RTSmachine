source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=12 \
  "-ExecCmds=RTSPause,RTSStep,RTSResources,RTSCost 5,RTSBuy 5,RTSBuy 5,RTSStep,RTSCost 5,RTSRefund 5,RTSRefund 5,RTSStep,RTSBuy 4,RTSStep,RTSBuy 999,Quit"
for marker in 'Cost 5: Metal=300 Energy=100 Reserved=0' 'Trade 1 type 5: Reserved' \
  'Trade 2 type 5: Insufficient funds' 'Reserved=1 | Metal 200/2000 (300 held) | Energy 150/1000 (100 held)' \
  'Trade 3 type 5: Refunded' 'Trade 4 type 5: No reservation' \
  'Trade 5 type 4: Insufficient funds | Metal 500/2000 (0 held) | Energy 250/1000 (0 held)' \
  'Trade rejected: unavailable type'; do
  grep -F "$marker" "$RTS_CASE_DIR/output.txt" || { echo "Missing: $marker"; exit 1; }
done
