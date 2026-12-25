source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for id in FieldSurvey BorderPatrol; do
  export RTS_CASE_DIR="$base/$id"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -seconds=6 "-RTSMission=$id" \
    "-ExecCmds=RTSPause,RTSStep,RTSMissions,RTSMissionInfo,RTSMissionValidate,RTSMissionStatus,RTSPosition 1"
  log="$RTS_CASE_DIR/output.txt"
  [[ $(grep -Fc "RTS mission initialized id=$id " "$log") == 1 ]]
  grep -F "Mission id=$id version=1 map=/Engine/Maps/Entry" "$log"
  grep -F 'Mission asset id=FieldSurvey ' "$log"
  grep -F 'Mission asset id=BorderPatrol ' "$log"
  grep -F 'Mission validation passed' "$log"
  if [[ $id == FieldSurvey ]]; then
    grep -F 'Mission status id=FieldSurvey tick=1 slots=1/1' "$log"
    grep -F 'K3 XYZ (0.000, 0.000, 0.000)' "$log"
  else
    grep -F 'Mission status id=BorderPatrol tick=1 slots=1/2' "$log"
    grep -F 'K1 XYZ (0.000, -600.000, 0.000)' "$log"
  fi
done

# A rejected request must never silently start the default sandbox.
export RTS_CASE_DIR="$base/Rejected"
mkdir -p "$RTS_CASE_DIR"
if run_editor -game -NullRHI -seconds=5 -RTSMission=MissingExample; then exit 1; fi
log="$RTS_CASE_DIR/output.txt"
grep -F 'RTS mission rejected: Unknown mission ID MissingExample' "$log"
grep -F 'RTS gameplay blocked after initialization failure' "$log"
if grep -E 'Account opened|Mission account opened|Created   #|Fatal error:|Assertion failed:|Ensure condition failed' "$log"; then exit 1; fi
if grep ': Error:' "$log" | grep -vF 'RTS mission rejected: Unknown mission ID MissingExample'; then exit 1; fi
