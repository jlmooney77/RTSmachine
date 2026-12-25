source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=6 -RTSMission=Frontier \
  "-ExecCmds=RTSPause,RTSMissionRoster,RTSMissionValidate,RTSCamera,RTSPosition 17,RTSOutcome"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Mission validation passed' "$log"
grep -F 'Mission deployed entities=19' "$log"
grep -F 'Mission seat=West mode=human' "$log" | grep -F 'Metal 500/2000 (0 held) | Energy 250/1000 (0 held)'
grep -F 'Mission seat=East mode=passive' "$log" | grep -F 'Metal 800/2000 (0 held) | Energy 400/1000 (0 held)'
grep -F 'Mission binding eastfactory #17' "$log"
grep -F 'K4 XYZ (-600.000, 1150.000, 0.000)' "$log"
grep -F 'Focus 20.0 -1750.0 0.0' "$log"
grep -F 'Playing | objective=12 remaining=2' "$log"
[[ $(grep -c 'Created   #' "$log") == 19 ]]
