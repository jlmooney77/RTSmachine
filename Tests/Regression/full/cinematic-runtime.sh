# LastScout ends while both peers are watching. The result still reaches both players.
set -euo pipefail
bash Tests/Regression/full/mission-outcomes.sh cinematic-runtime
for side in host client; do
    log="$RTS_CASE_DIR/$side.txt"
    [[ $(grep -Fc 'Cinematic state=Playing shot=1/2' "$log") == 1 ]]
    [[ $(grep -Fc 'Cinematic state=Interrupted shot=' "$log") == 1 ]]
    [[ $(grep -Fc 'Camera shot released' "$log") == 1 ]]
    if grep -F 'Cinematic state=Completed' "$log"; then exit 1; fi
done
