set -euo pipefail
bash Tests/Regression/full/transitions.sh decisions
grep -F 'Campaign decision requires host authority' "$RTS_CASE_DIR/client.txt"
for peer in host client; do
  log="$RTS_CASE_DIR/$peer.txt"
  grep -F 'Decision mission=LastScout options=2' "$log"
  [[ $(grep -Fc 'Decision mission=LastScout options=0 selected=Crossing next=CrossingGuard' "$log") == 1 ]]
  grep -F 'current=CrossingGuard results=1 choice=Crossing' "$log"
done
