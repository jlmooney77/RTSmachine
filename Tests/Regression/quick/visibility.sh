set -euo pipefail
source Tests/Regression/ue.sh
run_editor -game -NullRHI -RTSPractice -RTSStrategy=ScoutWatch -seconds=14 \
  "-ExecCmds=RTSPause,RTSStep,RTSRun ScoutWatch"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Ability invalid target VenomDart #4' "$log"
grep -F 'Health #12 HP 150/150' "$log"
grep -F 'Health target missing' "$log"
grep -F 'Visibility #12 remembered K5 at 0 2050 0' "$log"
grep -F 'Script complete' "$log"
awk '/Visibility #12 / {sub(/^.*Visibility #12 /,""); states=states " " $1}
     END {exit !(states==" hidden visible remembered hidden visible remembered")}' "$log"

RTS_CASE_DIR="$RTS_CASE_DIR/pass"
mkdir -p "$RTS_CASE_DIR"
run_editor -game -NullRHI -RTSPractice -RTSStrategy=HighPass -seconds=10 \
  "-ExecCmds=RTSPause,RTSStep,RTSVisibility 10,RTSTeleport 2 0 -1150 800,RTSStep,RTSVisibility 10,RTSTeleport 2 0 -1150 0,RTSStep,RTSVisibility 10"
awk '/LogRTS: Display: Visibility #10 / {sub(/^.*Visibility #10 /,""); states=states " " $1}
     END {exit !(states==" hidden visible hidden")}' "$RTS_CASE_DIR/output.txt"
