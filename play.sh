#!/usr/bin/env bash
# Native desktop Development build.
set -euo pipefail
cd "$(dirname "$0")"
case "${1:-}" in
  mission|host-mission)
    if [[ $# != 2 || ! "${2:-}" =~ ^[A-Za-z][A-Za-z0-9_]{0,63}$ ]]; then
      echo 'Supply a mission ID such as FieldSurvey or BorderPatrol.' >&2
      exit 2
    fi
    map=/Engine/Maps/Entry
    if [[ $1 == host-mission ]]; then map+='?listen'; fi
    mode=("$map" "-RTSMission=$2")
    ;;
  practice) mode=(/Engine/Maps/Entry -RTSPractice) ;;
  host) mode=('/Engine/Maps/Entry?listen' -RTSReference) ;;
  join) mode=("${2:-127.0.0.1}") ;;
  *) echo 'Usage: bash play.sh practice | host | join [address] | mission ID | host-mission ID' >&2; exit 2 ;;
esac
case "$OSTYPE" in
  darwin*|linux*)
    exec "${RTS_PYTHON:-python3}" -B Tests/Regression/desktop.py play "${mode[@]}" -windowed -ResX=1280 -ResY=720 ;;
  msys*|cygwin*) ;;
  *) echo "Unsupported host: $OSTYPE" >&2; exit 2 ;;
esac
if [[ -n "${RTS_ARCHIVE:-}" ]]; then
  game=("$RTS_ARCHIVE/Windows/RTSmachine.exe")
else
  : "${UE_ROOT:?Set UE_ROOT to UE 5.9 or RTS_ARCHIVE to a packaged archive}"
  game=("$UE_ROOT/Engine/Binaries/Win64/UnrealEditor.exe" "$(cygpath -am RTSmachine.uproject)")
  mode+=(-game)
fi
[[ -f "${game[0]}" ]] || { echo "Missing ${game[0]}" >&2; exit 1; }
export MSYS2_ARG_CONV_EXCL='*'
exec "${game[@]}" "${mode[@]}" -windowed -ResX=1280 -ResY=720
