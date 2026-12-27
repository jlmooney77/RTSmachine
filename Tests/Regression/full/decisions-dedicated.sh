set -euo pipefail
bash Tests/Regression/full/transitions.sh dedicated decisions
grep -F 'Campaign decision requires host authority' "$RTS_CASE_DIR/client.txt"
for peer in west client; do
  log="$RTS_CASE_DIR/$peer.txt"
  [[ $(grep -Fc 'Decision mission=LastScout options=0 selected=Crossing next=CrossingGuard' "$log") == 1 ]]
  if grep -F 'state=AwaitingChoice' "$log"; then exit 1; fi
done
