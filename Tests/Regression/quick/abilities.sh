set -euo pipefail
source Tests/Regression/ue.sh
run_editor -game -NullRHI -RTSPractice -RTSStrategy=AbilityTrials -seconds=12 \
  "-ExecCmds=RTSPause,RTSStep,RTSRun AbilityTrials"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Ability invalid target ArcShot #4' "$log"
grep -F 'Ability passive SecondWind #4' "$log"
grep -F 'cast=19/20 cooldown=0/60' "$log"
grep -F 'Ability interrupted ArcShot #4 | Metal 500/2000 (0 held) | Energy 250/1000 (0 held)' "$log"
grep -F 'Ability completed ArcShot #4' "$log"
grep -F 'Health #12 HP 75/150' "$log"
grep -F 'Ability cooldown ArcShot #4' "$log"
grep -F 'Ability triggered SecondWind #4' "$log"
grep -F 'Health #4 HP 75/150' "$log"
grep -F 'Ability completed Mend #2 | Metal 500/2000 (0 held) | Energy 190/1000 (0 held)' "$log"
grep -F 'Health #4 HP 105/150' "$log"
grep -F 'Script complete' "$log"
