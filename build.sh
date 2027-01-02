#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${UE_ROOT:?Set UE_ROOT to the UE 5.9 installation containing Engine}"
batch="$UE_ROOT/Engine/Build/BatchFiles"
source Tests/Regression/engine_modules.sh
case "$OSTYPE" in
  msys*|cygwin*) platform=Win64 ;;
  darwin*) platform=Mac ;;
  linux*) platform=Linux ;;
  *) echo "Unsupported host: $OSTYPE" >&2; exit 2 ;;
esac
check_editor_modules before "$platform"
case "$OSTYPE" in
  msys*|cygwin*)
    export RTS_BUILD_BATCH="$(cygpath -aw "$batch/Build.bat")"
    export RTS_PROJECT="$(cygpath -aw RTSmachine.uproject)"
    MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c 'Tests\Regression\build.cmd'
    ;;
  *)
    bash "$batch/$platform/Build.sh" RTSmachineEditor "$platform" Development "-Project=$PWD/RTSmachine.uproject" -WaitMutex
    ;;
esac
check_editor_modules after "$platform"
