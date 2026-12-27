# The normal LastScout result must still be replicated during local presentation.
set -euo pipefail
bash Tests/Regression/full/mission-outcomes.sh cinematics
for side in host client; do
    log="$RTS_CASE_DIR/$side.txt"
    [[ $(grep -Fc 'Camera shot acquired seconds=5.00 yaw=90.0' "$log") == 1 ]]
    [[ $(grep -Fc 'Camera shot released' "$log") == 1 ]]
done
