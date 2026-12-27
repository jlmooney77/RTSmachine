set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
run_editor -game -NullRHI -RTSPractice -RTSStrategy=borderclash -seconds=10 \
  "-ExecCmds=RTSPause,RTSStep,RTSFactions,RTSFactionStatus,RTSFactionInfo Infernal,RTSFactionValidate Fey,RTSFactionUnits Fey,RTSFactionBuildings Fey,RTSPosition 4,RTSPosition 12,RTSRun BorderClash"
log="$base/output.txt"
grep -F 'Faction available: Reference' "$log"
grep -F 'Faction validation passed: Fey' "$log"
grep -F 'Faction seat=West id=Fey' "$log"
grep -F 'Faction assigned seat=East id=Infernal' "$log" | grep -F 'starters=3,3,5'
grep -F 'Fey units=1,3,5 production=5' "$log"
grep -F 'Fey buildings=4,8,12 construction=4' "$log"
grep -F 'K1 XYZ (0.000, -2050.000, 0.000)' "$log"
grep -F 'K5 XYZ (0.000, 2050.000, 0.000)' "$log"
grep -F 'Restricted   #2' "$log"
grep -F 'Started   #17' "$log"
grep -F 'Script complete' "$log"
export RTS_CASE_DIR="$base/reverse"
mkdir -p "$RTS_CASE_DIR"
run_editor -game -NullRHI -RTSPractice -RTSWestFaction=INFERNAL -seconds=6 \
  "-ExecCmds=RTSPause,RTSStep,RTSSelect 2,RTSBuild 11 -600 -1150 0,RTSStep"
grep -F 'Faction assigned seat=East id=Reference' "$RTS_CASE_DIR/output.txt"
grep -F 'Faction seat=West id=Infernal' "$RTS_CASE_DIR/output.txt"
grep -F 'Started   #17' "$RTS_CASE_DIR/output.txt"

# Reject the whole preset before even West receives a wallet or starting unit.
for bad in unknown conflict duplicate; do
  export RTS_CASE_DIR="$base/$bad"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  case "$bad" in
    unknown) args=(-RTSWestFaction=Fey -RTSEastFaction=MissingFaction); reason='Unknown faction MissingFaction' ;;
    conflict) args=(-RTSStrategy=BorderClash -RTSWestFaction=Infernal); reason='Use a strategy or seat IDs' ;;
    duplicate) args=(-RTSStrategy=BorderClash -RTSStrategy=BorderClash); reason='Expected a single valid ID' ;;
  esac
  if run_editor -game -NullRHI -seconds=5 -RTSPractice "${args[@]}"; then exit 1; fi
  grep -F "RTS faction configuration rejected: $reason" "$log"
  grep -F 'RTS gameplay blocked after initialization failure' "$log"
  if grep -E 'Created   #|Base online|Faction assigned|Fatal error:|Assertion failed:|Ensure condition failed' "$log"; then exit 1; fi
  if grep ': Error:' "$log" | grep -vF "RTS faction configuration rejected: $reason"; then exit 1; fi
done
