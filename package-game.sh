#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${UE_ROOT:?Set UE_ROOT to your UE 5.9 installation}"
if command -v cygpath >/dev/null; then
    export UE_ROOT="$(cygpath -am "$UE_ROOT")"
fi
exec python -B Tests/Regression/independent.py "$@"
