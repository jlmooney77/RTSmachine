source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=10 \
  "-ExecCmds=RTSPause,RTSStep,RTSType 3,RTSType 4,RTSType 5,RTSType 999,RTSSpawnAt 4 400 0 0,RTSStep,RTSSelect 2,RTSMove 800 0 0,RTSStep,RTSPosition 2,Quit"
for marker in 'Type 3: Move Gather Build' 'Type 4: Produce' 'Type 5: Move Attack' \
  'Unknown RTS type key' 'Restricted   #2' 'K4 XYZ (400.000, 0.000, 0.000)'; do
  grep -F "LogRTS: Display:" "$RTS_CASE_DIR/output.txt" | grep -F "$marker"
done
