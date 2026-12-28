set -euo pipefail
source Tests/Regression/ue.sh
run_editor -game -NullRHI -RTSPractice -RTSStrategy=ArmsRace -seconds=24 \
  "-ExecCmds=RTSPause,RTSStep,RTSRun ArmsRace"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Tech Armaments Locked 0/60' "$log"
grep -F 'Research prerequisites missing Armaments' "$log"
grep -F 'Tech Metallurgy Active 1/40' "$log"
grep -F 'Research refunded Metallurgy | Metal 1100/2000 (0 held) | Energy 400/1000 (0 held)' "$log"
grep -F 'Restricted   #17' "$log"
grep -F 'Research completed Metallurgy' "$log"
grep -F 'Tech Armaments Complete 60/60' "$log"
grep -F 'Production completed | Metal 50/2000 (0 held) | Energy 25/1000 (0 held)' "$log"
[[ $(grep -Fc 'Produced   #17' "$log") == 1 ]]
grep -F 'Script complete' "$log"
