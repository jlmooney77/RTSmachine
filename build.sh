#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${UE_ROOT:?Set UE_ROOT to the UE 5.9 installation containing Engine}"
batch="$UE_ROOT/Engine/Build/BatchFiles"
case "$OSTYPE" in
  msys*|cygwin*)
    export RTS_BUILD_BATCH="$(cygpath -aw "$batch/Build.bat")"
    export RTS_PROJECT="$(cygpath -aw RTSmachine.uproject)"
    MSYS2_ARG_CONV_EXCL='*' exec cmd.exe /d /c 'Tests\Regression\build.cmd'
    ;;
  darwin*) platform=Mac ;;
  linux*) platform=Linux ;;
  *) echo "Unsupported host: $OSTYPE" >&2; exit 2 ;;
esac
exec bash "$batch/$platform/Build.sh" RTSmachineEditor "$platform" Development "-Project=$PWD/RTSmachine.uproject" -WaitMutex
