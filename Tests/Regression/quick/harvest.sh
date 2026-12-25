source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=12 \
  "-ExecCmds=RTSPause,RTSStep,RTSSpawn 3,RTSSpawnAt 7 250 0 0,RTSStep,RTSSelect 2,RTSGather 3,RTSStep,RTSStep,RTSHarvest,RTSStep,RTSStep,RTSStep,RTSStep,RTSStep,RTSStep,RTSHarvest,RTSGather 3,RTSStep,RTSResources,Quit"
for marker in 'Worker #2 resource=2 cargo=5 source=3' 'Deposit #3 resource=2 remaining=27' \
  'Worker #2 resource=2 cargo=32 source=0' 'Deposit #3 resource=2 remaining=0' \
  'Order 2: Rejected #2' 'Metal 500/2000 (0 held) | Energy 250/1000 (0 held)'; do
  grep -F "$marker" "$RTS_CASE_DIR/output.txt" || { echo "Missing: $marker"; exit 1; }
done

# Exercise the example's script dispatch, movement and capacity limit.
run_editor -game -NullRHI -seconds=10 "-ExecCmds=RTSPause,RTSStep,RTSRun Harvest"
grep -F 'Worker #2 resource=1 cargo=50 source=0' "$RTS_CASE_DIR/output.txt"
grep -F 'Deposit #3 resource=1 remaining=75' "$RTS_CASE_DIR/output.txt"
