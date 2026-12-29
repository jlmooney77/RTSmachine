#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export RTS_BASH="$BASH"
if command -v cygpath >/dev/null; then
  RTS_BASH=$(cygpath -am "$BASH")
  if [[ -n ${UE_ROOT:-} ]]; then export UE_ROOT="$(cygpath -am "$UE_ROOT")"; fi
fi
if [[ -n ${RTS_PYTHON:-} ]]; then python_cmd=("$RTS_PYTHON")
elif command -v py >/dev/null && py -3 -V >/dev/null 2>&1; then python_cmd=(py -3)
elif command -v python3 >/dev/null && python3 -V >/dev/null 2>&1; then python_cmd=(python3)
else python_cmd=(python)
fi
exec "${python_cmd[@]}" -B Tests/Regression/release.py "$@"
