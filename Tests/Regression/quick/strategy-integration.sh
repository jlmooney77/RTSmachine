set -euo pipefail
source Tests/Regression/ue.sh
root=$RTS_CASE_DIR
for strategy in SummitRush SummitSiege; do
  RTS_CASE_DIR="$root/$strategy"
  mkdir -p "$RTS_CASE_DIR"
  tick=341 hold=100 mode=KingOfTheHill
  if [[ $strategy == SummitSiege ]]; then tick=704 hold=0 mode=Stronghold; fi
  run_editor -game -NullRHI -RTSPractice "-RTSStrategy=$strategy" -seconds=50 \
    "-ExecCmds=RTSPause,RTSStep,RTSBalance $strategy,RTSRun SummitOpening"
  log="$RTS_CASE_DIR/output.txt"
  grep -F "Balance $strategy result=East tick=$tick research=101 capture=97 assault=301 training=2 rejected=0 hold=$hold peak=20" "$log"
  grep -F 'Strategy East=Marshal research=2 builds=2 training=2' "$log" | grep -F 'assault=1'
  grep -F 'Script complete' "$log"
  grep -F "Defeat | Match ended winner=P2147483647 tick=$tick objective=12 mode=$mode" "$log"
  if [[ $hold == 100 ]]; then grep -F ' hold=100/100' "$log"; fi
done
