source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for mission in SupplyLine RushOrder; do
  export RTS_CASE_DIR="$base/$mission"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  if [[ $mission == SupplyLine ]]; then
    run_editor -game -NullRHI -seconds=32 -RTSMission=SupplyLine "-ExecCmds=RTSPause,RTSObjectives,RTSRun SupplyLine"
    grep -F 'Mission objective Workshop locked 0/1 required' "$log"
    grep -F 'Mission objective Stockpile active 50/100' "$log"
    grep -F 'Mission objective Stockpile completed 100/100' "$log"
    grep -F 'Mission objective Surplus completed 125/125 optional' "$log"
    grep -F 'Mission objective Workshop completed 1/1' "$log"
    grep -F 'Mission objective Recruit completed 1/1' "$log"
    grep -F 'Metal 25/2000 (0 held) | Energy 0/1000 (0 held)' "$log"
    grep -F 'Script complete' "$log"
  else
    run_editor -game -NullRHI -seconds=21 -RTSMission=RushOrder "-ExecCmds=RTSObjective Stockpile"
    grep -F 'Mission objective Surplus failed 0/125 optional tick=241 timeout' "$log"
    grep -F 'Mission objective Stockpile failed 0/100 required tick=301 timeout' "$log"
    grep -F 'Mission objective Workshop failed 0/1 required tick=301 prerequisite' "$log"
    grep -F 'Mission objective Recruit failed 0/1 required tick=301 prerequisite' "$log"
  fi
done
