#!/usr/bin/env bash
# Run explicitly after building the Development Editor. Overwrites the generated art.
set -euo pipefail
cd "$(dirname "$0")/../../.."
: "${UE_ROOT:?Set UE_ROOT first}"
source Tests/Regression/ue.sh
logs="$PWD/Saved/TrusteeImport"
mkdir -p "$logs" Content/{Models,Animations}/ThoseInfernalFey
resolve_editor
export RTS_EDITOR="$editor" RTS_PROJECT="$project" RTS_CASE_DIR="$logs"
case "$OSTYPE" in
  msys*|cygwin*) python_cmd="${RTS_PYTHON:-python}" ;;
  *) python_cmd="${RTS_PYTHON:-python3}" ;;
esac
"$python_cmd" -B Games/ThoseInfernalFey/Art/trustee.py "$logs/Saved/Trustee.tri"
run_editor -NullRHI -TIFImportTrustee "-ExecCmds=Automation RunTests RTS.Game.ThoseInfernalFey.Art" \
  "-TestExit=Automation Test Queue Empty" -seconds=180
grep 'Test Completed.*Result={Success}.*Path={RTS.Game.ThoseInfernalFey.Art}' "$logs/output.txt"
