#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${UE_ROOT:?Set UE_ROOT to the UE 5.9 installation containing Engine}"
case "$OSTYPE" in
  msys*|cygwin*)
    export UE_ROOT="$(cygpath -aw "$UE_ROOT")"
    MSYS2_ARG_CONV_EXCL='*' exec cmd.exe /d /c validate-content.cmd ;;
  darwin*) editor="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ;;
  linux*) editor="$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" ;;
  *) echo "Unsupported host: $OSTYPE" >&2; exit 2 ;;
esac
bash build.sh
mkdir -p Saved
log=Saved/ContentValidation.log
if ! "$editor" "$PWD/RTSmachine.uproject" -run=RTSValidateContent -NullRHI -unattended \
    -NoSound -NoP4 -nopause -stdout >"$log" 2>&1 || ! grep -F 'RTS validation passed' "$log"; then
  echo "Content validation failed. See $log." >&2
  tail -30 "$log" >&2
  exit 1
fi
