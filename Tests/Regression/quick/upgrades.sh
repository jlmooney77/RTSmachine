set -euo pipefail
source Tests/Regression/ue.sh
run_editor -game -NullRHI -RTSPractice -RTSStrategy=FieldTrials -seconds=24 \
  "-ExecCmds=RTSPause,RTSStep,RTSRun FieldTrials"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Upgrade unavailable SteelKit' "$log"
grep -F 'Attributes K5 MaxHealth=150 Damage=15 Speed=500' "$log"
grep -F 'Attributes K5 MaxHealth=180 Damage=20 Speed=500' "$log"
grep -F 'Health #4 HP 150/216' "$log"
grep -F 'Health #12 HP 150/150' "$log"
grep -F 'Health #18 HP 216/216' "$log"
grep -F 'Attributes K5 MaxHealth=180 Damage=18 Speed=550' "$log"
grep -F 'Health #18 HP 180/180' "$log"
grep -F 'Health #18 HP 180/216' "$log"
[[ $(grep -Fc 'Attributes K5 MaxHealth=216 Damage=25 Speed=550' "$log") == 2 ]]
grep -F 'Metal 50/2000 (0 held) | Energy 25/1000 (0 held)' "$log"
grep -F 'Script complete' "$log"
