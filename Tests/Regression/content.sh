#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
run_editor -run=RTSValidateContent -NullRHI
grep -E 'RTS validation passed [|] [1-9][0-9]* definitions [|] 0 errors [|] [0-9]+ warnings' "$RTS_CASE_DIR/output.txt"
