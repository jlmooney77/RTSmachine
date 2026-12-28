set -euo pipefail
source Tests/Regression/ue.sh
run_editor -game -NullRHI -RTSPractice -RTSStrategy=StatusTrials -seconds=16 \
  "-ExecCmds=RTSPause,RTSStep,RTSRun StatusTrials"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Status #12 Venom stacks=1' "$log"
grep -F 'Status #12 Venom stacks=2' "$log"
grep -F 'Status #12 Chill stacks=1' "$log" | grep -F 'speedPercent=-50'
grep -F 'Status #4 Sanctuary stacks=1' "$log" | grep -F 'protection=50'
grep -F 'Health #4 HP 120/150' "$log"
grep -F 'Health #4 HP 140/150' "$log"
grep -F 'Status #4 none' "$log"
grep -F 'Status #12 none' "$log"
grep -F 'Health #12 HP 110/150' "$log"
grep -F 'Metal 500/2000 (0 held) | Energy 200/1000 (0 held)' "$log"
grep -F 'Script complete' "$log"
