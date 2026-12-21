#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${UE_ROOT:?Set UE_ROOT to the UE 5.9 installation containing Engine}"
batch="$UE_ROOT/Engine/Build/BatchFiles"
case "$OSTYPE" in
  msys*|cygwin*)
    export RTS_BUILD="$(cygpath -aw "$batch/Build.bat")"
    export RTS_PROJECT="$(cygpath -aw RTSmachine.uproject)"
    export RTS_PROJECT_ARG="-Project=$RTS_PROJECT"
    MSYS2_ARG_CONV_EXCL='*' powershell.exe -NoProfile -NonInteractive -Command '& $env:RTS_BUILD RTSmachineEditor Win64 Development $env:RTS_PROJECT_ARG -WaitMutex; exit $LASTEXITCODE'
    ;;
  linux*) bash "$batch/Linux/Build.sh" RTSmachineEditor Linux Development "-Project=$PWD/RTSmachine.uproject" -WaitMutex ;;
  *) echo "Use Git Bash on Windows or native Linux" >&2; exit 2 ;;
esac
