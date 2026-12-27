source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for size in 1280x720 1600x900 1920x1080 2560x1440 3840x2160 1920x1200 3440x1440 5120x1440; do
  echo "Checking $size"
  export RTS_CASE_DIR="$base/$size"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -RenderOffscreen -windowed -ForceRes -ResX=${size%x*} -ResY=${size#*x} -seconds=5 ${RTS_RENDER_API:-} \
    -RTSVisualSmoke -RTSSelectionSmoke -RTSDisplaySmoke \
    "-ExecCmds=RTSPause,RTSStep,RTSSpawnAt 1 250 430 0,RTSSpawnAt 2 -250 430 0,RTSStep,RTSNetOverlay,disableallscreenmessages"
  for marker in "RTS actual viewport $size" "RTS HUD bounds passed $size" "RTS selection viewport checks passed"; do
    grep -F -m1 "$marker" "$RTS_CASE_DIR/output.txt" || { echo "Missing $marker at $size" >&2; exit 1; }
  done
done
