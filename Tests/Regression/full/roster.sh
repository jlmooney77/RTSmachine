# Drive the same match as Phase 3.9 using the two-player asset.
export RTS_TEST_PORT="${RTS_TEST_PORT:-17865}"
bash -euo pipefail Tests/Regression/full/reference.sh TwinBases
log="$RTS_CASE_DIR/host.txt"
grep -F 'Mission human slot=West' "$log"
grep -F 'Mission human slot=East' "$log"
[[ $(grep -Fc 'Mission deployed entities=16' "$log") == 1 ]]
[[ $(grep -c 'T1   Created   #' "$log") == 16 ]]
