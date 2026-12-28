set -euo pipefail
source Tests/Regression/ue.sh
root="$RTS_CASE_DIR"
for shape in Line Wedge; do
  RTS_CASE_DIR="$root/$shape"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -RTSPractice "-RTSStrategy=${shape}Pass" -seconds=24 \
    "-ExecCmds=RTSPause,RTSStep,RTSRun ${shape}Pass"
  log="$RTS_CASE_DIR/output.txt"
  front=900
  wing=900
  if [[ $shape == Wedge ]]; then front=1100; wing=800; fi
  grep -F "Formation $shape slots=3 spacing=300" "$log"
  grep -F '#3 via(' "$log"
  grep -F '#4 via(' "$log"
  grep -F "XYZ (0.000, $front.000, 0.000)" "$log"
  grep -F "XYZ (-300.000, $wing.000, 0.000)" "$log"
  grep -F "XYZ (300.000, $wing.000, 0.000)" "$log"
  for id in 2 3 4; do grep -F "#$id idle" "$log"; done
  grep -F 'Script complete' "$log"
done
