source Tests/Regression/ue.sh
run_editor -game -NullRHI -RTSPractice -seconds=72 "-ExecCmds=RTSPause,RTSStep,RTSRun Reference"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Script complete' "$log"
grep -F 'Placement rejected' "$log"
grep -F 'Metal 400/2000 (0 held)' "$log" | grep -F 'Energy 150/1000 (0 held)'
grep -E 'Victory [|] Match ended winner=P[0-9]+ tick=[0-9]+ objective=12' "$log"
[[ $(grep -c 'Fired   #18' "$log") == 10 ]]
