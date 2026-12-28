set -euo pipefail
source Tests/Regression/ue.sh
root="$RTS_CASE_DIR"
for strategy in SkyPass StormFront; do
  RTS_CASE_DIR="$root/$strategy"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -RTSPractice "-RTSStrategy=$strategy" -seconds=18 \
    "-ExecCmds=RTSPause,RTSStep,RTSRun $strategy"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Navigation air=K5 altitude=600 ground=1 air=1' "$log"
  grep -F 'XYZ (0.000, 700.000, 0.000)' "$log"
  grep -F 'XYZ (0.000, 700.000, 600.000)' "$log"
  grep -F 'Script complete' "$log"
  if [[ $strategy == SkyPass ]]; then
    grep -F '#2 via(' "$log"
    grep -F '#4 goal(0.0 700.0 600.0)' "$log"
  else
    grep -F '#3 goal(0.0 700.0 0.0)' "$log"
    grep -F '#4 via(' "$log"
    grep -F 'Traffic detour #3' "$log"
  fi
done
