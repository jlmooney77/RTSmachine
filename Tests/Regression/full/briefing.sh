set -euo pipefail
bash Tests/Regression/full/mission-outcomes.sh briefing
for side in host client; do
  log="$RTS_CASE_DIR/$side.txt"
  grep -F 'Briefing mission=LastScout wait=0' "$log"
  [[ $(grep -Fc 'Debrief mission=LastScout' "$log") == 1 ]]
  if [[ $side == host ]]; then
    grep -F 'result=Victory rule=EastLost' "$log" | grep -F 'summary=Your scout held the border.'
    if grep -F 'Your scout was lost' "$log"; then exit 1; fi
  else
    grep -F 'result=Defeat rule=EastLost' "$log" | grep -F 'summary=Your scout was lost.'
    if grep -F 'Your scout held the border' "$log"; then exit 1; fi
  fi
done
