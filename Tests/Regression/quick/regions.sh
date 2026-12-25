source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for mission in GateRun HighPass; do
  export RTS_CASE_DIR="$base/$mission"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  if [[ $mission == GateRun ]]; then
    run_editor -game -NullRHI -seconds=7 -RTSMission=GateRun \
      "-ExecCmds=RTSPause,RTSRun GateRun,RTSRegions,RTSRemove 1,RTSStep,RTSRegion overlook"
    grep -F 'Script complete' "$log"
    grep -F 'Mission region Beam occupants=0 entries=1 exits=1' "$log"
    grep -F 'Mission region Overlook occupants=1 entries=2 exits=1 #1' "$log"
    grep -F 'Mission region Overlook occupants=0 entries=2 exits=2' "$log"
    awk '
      BEGIN {
        expected[1]="StartPad enter 1 spawn"
        expected[2]="StartPad exit 2 travel"
        expected[3]="Beam enter 2 travel"
        expected[4]="Beam exit 2 travel"
        expected[5]="Gate enter 2 travel"
        expected[6]="Gate exit 4 teleport"
        expected[7]="Overlook enter 4 teleport"
        expected[8]="Overlook exit 5 teleport"
        expected[9]="Overlook enter 6 teleport"
        expected[10]="Overlook exit 7 remove"
      }
      /Mission crossing / {
        sub(/^.*Mission crossing /,"")
        gsub(/tick=|cause=/,"")
        if ($3!="entity=1" || ($1 " " $2 " " $4 " " $5)!=expected[++n]) bad=1
      }
      END { if (bad || n!=10) exit 1 }
    ' "$log"
  else
    run_editor -game -NullRHI -seconds=7 -RTSMission=HighPass \
      "-ExecCmds=RTSPause,RTSRegions,RTSTeleport 1 0 0 0,RTSStep,RTSRegions,RTSRegion Unknown"
    grep -F 'Mission region Ridge occupants=1 entries=1 exits=0 #1' "$log"
    grep -F 'Mission region WestAir occupants=1 entries=1 exits=0 #1' "$log"
    grep -F 'Mission region Valley occupants=1 entries=1 exits=0 #1' "$log"
    grep -F 'Mission region WestAir occupants=0 entries=1 exits=1' "$log"
    grep -F 'Mission region Ridge occupants=0 entries=1 exits=1' "$log"
    grep -F 'Mission region unavailable' "$log"
  fi
done
