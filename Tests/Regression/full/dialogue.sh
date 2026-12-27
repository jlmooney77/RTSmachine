# Both peers see the first fallback cue. A replicated result clears it exactly once.
set -euo pipefail
bash Tests/Regression/full/mission-outcomes.sh dialogue
for side in host client; do
    log="$RTS_CASE_DIR/$side.txt"
    grep -F 'Sequencer fallback id=MissingApproach' "$log"
    [[ $(grep -Fc 'Dialogue cue=1 speaker=West line=East, do you read me?' "$log") == 1 ]]
    [[ $(grep -Fc 'Dialogue cleared' "$log") == 1 ]]
    [[ $(grep -Fc 'Cinematic state=Interrupted' "$log") == 1 ]]
done
