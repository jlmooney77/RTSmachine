# Exercise the saved multiplayer draft with an actual remote commander.
set -euo pipefail
bash Tests/Regression/full/mission-outcomes.sh campaign-authoring
grep -F 'Shared opening authority token=' "$RTS_CASE_DIR/host.txt"
result='Campaign id=RiverPatrol state=BetweenMissions entry=LastScout next=CrossingGuard rule=EastLost'
grep -F "$result" "$RTS_CASE_DIR/host.txt"
grep -F "Remote $result" "$RTS_CASE_DIR/client.txt"
