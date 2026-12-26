#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${UE_ROOT:?Set UE_ROOT to the UE 5.9 installation containing Engine}"
export RTS_ARCHIVE="${RTS_ARCHIVE:-$PWD/.out/Packages}"
case "$OSTYPE" in
  msys*|cygwin*)
    UE_ROOT=$(cygpath -aw "$UE_ROOT")
    RTS_ARCHIVE=$(cygpath -aw "$RTS_ARCHIVE")
    MSYS2_ARG_CONV_EXCL='*' exec cmd.exe /d /c package.cmd ;;
  darwin*) platform=Mac ;;
  linux*) platform=Linux ;;
  *) echo "Unsupported host: $OSTYPE" >&2; exit 2 ;;
esac
[[ $RTS_ARCHIVE = /* ]] || RTS_ARCHIVE="$PWD/$RTS_ARCHIVE"
bash "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  "-project=$PWD/RTSmachine.uproject" -noP4 "-platform=$platform" -clientconfig=Development \
  -unattended -utf8output -build -cook -map=/Engine/Maps/Entry -stage -pak -archive \
  "-archivedirectory=$RTS_ARCHIVE"
exec "${RTS_PYTHON:-python3}" -B Tests/Regression/desktop.py archive
