source Tests/Regression/ue.sh
run_editor -game -RenderOffscreen -windowed -ResX=1600 -ResY=900 -seconds=6 ${RTS_RENDER_API:-} \
  -RTSVisualSmoke -RTSSelectionSmoke \
  "-ExecCmds=RTSPause,RTSStep,RTSSpawnAt 1 420 550 0,RTSSpawnAt 2 -430 580 0,RTSStep,RTSRotate 2 0 40 0,RTSStep"
grep -F "RTS selection viewport checks passed" "$RTS_CASE_DIR/output.txt"
