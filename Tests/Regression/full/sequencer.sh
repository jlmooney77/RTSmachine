set -euo pipefail
bash Tests/Regression/full/mission-outcomes.sh sequencer
for side in host client; do
    log="$RTS_CASE_DIR/$side.txt"
    [[ $(grep -Fc 'Sequencer playing id=Approach' "$log") == 1 ]]
    [[ $(grep -Fc 'Sequencer release state=Interrupted' "$log") == 1 ]]
    [[ $(grep -Fc 'Camera shot released' "$log") == 1 ]]
done
