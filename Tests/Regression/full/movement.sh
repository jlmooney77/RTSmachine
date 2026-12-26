source Tests/Regression/ue.sh
run_editor -game -RenderOffscreen -windowed -ResX=1600 -ResY=900 -seconds=6 ${RTS_RENDER_API:-} \
  -RTSVisualSmoke -RTSNavigationDemo -RTSMovementSmoke \
  "-ExecCmds=RTSPause,RTSStep,RTSSelect 1,disableallscreenmessages"
grep -F "RTS movement viewport checks passed" "$RTS_CASE_DIR/output.txt"
