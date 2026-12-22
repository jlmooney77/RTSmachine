source Tests/Regression/ue.sh
run_editor -game -NullRHI -seconds=12 "-ExecCmds=RTSPause,RTSStep,RTSRun PreciseMove,Quit"
# Assert the ordered observations, independently of timestamps or player IDs.
awk '
/LogRTS: Display:/ {
    if (step==0 && /#1 .*XYZ \(25\.000, 0\.000, 0\.000\)/) step++
    else if (step==1 && /#1 goal\(100\.0 0\.0 0\.0\) goal\(100\.0 100\.0 0\.0\)/) step++
    else if (step==2 && /#1 .*XYZ \(50\.000, 0\.000, 0\.000\)/) step++
    else if (step==3 && /#1 idle/) step++
    else if (step==4 && /Script complete/) step++
}
END { print "PreciseMove observations:", step+0, "of 5"; if (step!=5) exit 1 }
' "$RTS_CASE_DIR/output.txt"
