#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export RTS_BASH="$(cygpath -am "$BASH")"
if [[ -n ${RTS_PYTHON:-} ]]; then
  python_cmd=("$RTS_PYTHON")
elif command -v py >/dev/null; then
  python_cmd=(py -3)
else
  python_cmd=(python)
fi
exec "${python_cmd[@]}" -B Tests/Regression/source_engine.py "$@"
