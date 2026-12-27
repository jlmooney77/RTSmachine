set -euo pipefail
source Tests/Regression/ue.sh
run_editor -game -NullRHI -RTSPractice -RTSStrategy=TreatyTrials -seconds=14 \
  "-ExecCmds=RTSPause,RTSStep,RTSRun TreatyTrials"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Diplomacy Neutral West=Dawn' "$log"
grep -F 'Ability invalid target VenomDart #4' "$log"
grep -F 'Diplomacy Allied West=Dawn' "$log"
grep -F 'Status #12 Sanctuary stacks=1' "$log"
grep -F 'Diplomacy Hostile West=Dawn' "$log"
grep -F 'Script complete' "$log"
grep -E 'Victory [|] Match ended winner=P[0-9]+[+]P[0-9]+' "$log"

# Separate the two games so neither can satisfy the other's assertions.
RTS_CASE_DIR="$RTS_CASE_DIR/truce"
mkdir -p "$RTS_CASE_DIR"
run_editor -game -NullRHI -RTSPractice -RTSStrategy=BorderTruce -seconds=10 \
  "-ExecCmds=RTSPause,RTSStep,RTSDiplomacy,RTSTreaty 3,RTSTreaty 0,RTSStep,RTSDiplomacy"
log="$RTS_CASE_DIR/output.txt"
grep -F 'Diplomacy Neutral West=River' "$log" | grep -F 'shared=0'
grep -F 'Treaty rejected' "$log"
grep -F 'Diplomacy Hostile West=River' "$log"
