#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export RTS_BASH="$BASH"
if command -v cygpath >/dev/null; then
  RTS_BASH=$(cygpath -am "$BASH")
  if [[ -n ${RTS_ARCHIVE:-} ]]; then
    export RTS_ARCHIVE
    RTS_ARCHIVE=$(cygpath -am "$RTS_ARCHIVE")
  fi
  if [[ -n ${UE_ROOT:-} ]]; then
    export UE_ROOT
    UE_ROOT=$(cygpath -am "$UE_ROOT")
  fi
fi
if [[ -n ${RTS_PYTHON:-} ]]; then
  python_cmd=("$RTS_PYTHON")
elif command -v py >/dev/null && py -3 -V >/dev/null 2>&1; then
  python_cmd=(py -3)
elif command -v python3 >/dev/null && python3 -V >/dev/null 2>&1; then
  python_cmd=(python3)
else
  python_cmd=(python)
fi
if ! "${python_cmd[@]}" -c 'import sys; sys.exit(sys.version_info < (3, 9))' 2>/dev/null; then
  echo 'Python 3.9+ required. Install Python or set RTS_PYTHON to its executable.' >&2
  exit 2
fi
exec "${python_cmd[@]}" -B Tests/Regression/runner.py "$@"
