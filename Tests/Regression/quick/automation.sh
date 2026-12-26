source Tests/Regression/ue.sh
run_editor -NullRHI -RTSAuthorLaunchSmoke "-ExecCmds=Automation RunTests ^RTS." "-TestExit=Automation Test Queue Empty" -seconds=300
awk -f Tests/Regression/automation.awk "$RTS_CASE_DIR/output.txt"
