source Tests/Regression/ue.sh
# Start paused at the first committed roster tick. Only RTSStep advances this case.
commands="RTSPause,RTSHistoryStart,RTSMissionStatus,RTSVariables,RTSTimers,RTSSetVariable Ready true,RTSAddVariable Supplies -3,RTSAddVariable Multiplier 0.125"
commands+=",RTSSetVariable Scout Missing,RTSSetVariable Supplies 2147483647,RTSAddVariable Supplies 1,RTSVariable Supplies"
commands+=",RTSStartTimer Countdown 2,RTSStep,RTSPauseTimer Countdown,RTSStep,RTSTimer Countdown,RTSResumeTimer Countdown,RTSStep,RTSTimer Countdown"
commands+=",RTSResetTimer Countdown,RTSStartTimer Pulse 2,RTSStep,RTSStep,RTSStep,RTSStep,RTSStopTimer Pulse,RTSStep,RTSMissionStatus,RTSHistoryStop,RTSHistoryVerify"
run_editor -game -NullRHI -RTSMission=WatchPost -seconds=6 "-ExecCmds=$commands"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Mission status id=WatchPost tick=1 slots=1/1' "$log"
grep -F 'Mission variable Ready=true' "$log"
grep -F 'Mission variable Supplies=7' "$log"
grep -F 'Mission variable Multiplier=1.375' "$log"
grep -F 'Mission variable Scout=westscout entity=1' "$log"
grep -F 'Mission variable Commander=west player=' "$log"
[[ $(grep -Fc 'Mission variable change rejected' "$log") == 2 ]]
[[ $(grep -Fc 'Mission variable Supplies=2147483647' "$log") == 2 ]]
[[ $(grep -Fc 'Mission timer Countdown paused remaining=1' "$log") == 2 ]]
grep -F 'Mission timer Countdown expired remaining=0 period=2 fires=1' "$log"
grep -F 'Mission timer Countdown stopped remaining=60 period=60 fires=0' "$log"
grep -F 'Mission expiration id=Countdown tick=4 count=1' "$log"
grep -F 'Mission expiration id=Pulse tick=6 count=1' "$log"
grep -F 'Mission expiration id=Pulse tick=8 count=2' "$log"
[[ $(grep -Fc 'Mission expiration id=' "$log") == 3 ]]
grep -F 'RTS history verified tick=9 inputs=10 ' "$log"
grep -F 'Mission status id=WatchPost tick=9 slots=1/1' "$log"
