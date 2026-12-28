set -euo pipefail
source Tests/Regression/ue.sh
run_editor -game -NullRHI -RTSPadTest=7 -seconds=18 \
  "-ExecCmds=RTSStrategyValidate BastionWatch,RTSStrategyValidate CrownCrossing"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Strategy validation passed: BastionWatch' "$log"
grep -F 'Strategy validation passed: CrownCrossing' "$log"
grep -F '2 workers, 1 soldier' "$log"
grep -F 'Strategy browser opened' "$log"
grep -F 'Browser launching RTSPractice?RTSStrategy=BastionWatch' "$log"
grep -F 'Strategy configured BastionWatch practice=1' "$log"
grep -F 'AI assigned East profile=Sentinel' "$log"
grep -F 'mode=Stronghold' "$log"
