set -euo pipefail
source Tests/Regression/ue.sh
root="$RTS_CASE_DIR"
for strategy in FortressDuel LastForce RidgeCrown; do
  RTS_CASE_DIR="$root/$strategy"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -RTSPractice "-RTSStrategy=$strategy" -seconds=14 \
    "-ExecCmds=RTSPause,RTSStep,RTSRun $strategy"
  log="$RTS_CASE_DIR/output.txt"
  grep -F "Script complete" "$log"
  case "$strategy" in
    FortressDuel) goal="objective=12 mode=Stronghold" ;;
    LastForce)
      goal="objective=0 mode=Elimination"
      [[ $(grep -Fc "Playing | objective=0 remaining=2 mode=Elimination" "$log") -ge 3 ]] ;;
    RidgeCrown)
      goal="objective=12 mode=KingOfTheHill"
      grep -F " hold=1/100" "$log"
      grep -F " hold=100/100" "$log" ;;
  esac
  grep -F "Victory | Match ended" "$log" | grep -F "$goal"
done
