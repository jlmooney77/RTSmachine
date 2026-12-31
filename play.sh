#!/usr/bin/env bash
# Native desktop Development build.
set -euo pipefail
cd "$(dirname "$0")"
reserved=
if [[ ${1:-} == reserved ]]; then
  shift
  case "${1:-}" in
    lobby|host|host-mission|host-strategy|host-game) reserved=-RTSProfiles ;;
    join) reserved=-RTSUseProfile ;;
    *) echo "Use reserved with lobby, host, host-mission, host-strategy, host-game or join." >&2; exit 2 ;;
  esac
fi
match_slot=
if [[ ${1:-} == load ]]; then
  if [[ ! ${2:-} =~ ^[A-Za-z][A-Za-z0-9_]{0,31}$ ]]; then
    echo 'Supply a match slot name.' >&2
    exit 2
  fi
  match_slot=$2
  shift 2
  case "${1:-}" in
    sandbox|practice) [[ $# == 1 ]] || exit 2 ;;
    strategy|mission|campaign|game) ;;
    *) echo 'Choose the same standalone scenario used to save the match.' >&2; exit 2 ;;
  esac
fi
case "${1:-}" in
  menu)
    if [[ $# -gt 2 || ! ${2-Library} =~ ^[A-Za-z][A-Za-z0-9_]{0,63}$ ]]; then
      echo 'Supply one optional front end ID.' >&2
      exit 2
    fi
    mode=("/Engine/Maps/Entry?RTSMenu=${2-Library}")
    ;;
  game|host-game)
    if [[ $# -lt 2 || $# -gt 3 || ! "${2:-}" =~ ^[A-Za-z][A-Za-z0-9_]{0,63}$ ||
          ( $# == 3 && ! "${3:-}" =~ ^[A-Za-z][A-Za-z0-9_]{0,63}$ ) ]]; then
      echo 'Supply a game ID and optional entry ID.' >&2
      exit 2
    fi
    map=/Engine/Maps/Entry
    if [[ $1 == host-game ]]; then map+='?listen'; fi
    map+="?RTSGame=$2"
    if [[ $# == 3 ]]; then map+="?RTSEntry=$3"; fi
    mode=("$map")
    ;;
  profile) mode=(/Engine/Maps/Entry -RTSCreateProfile) ;;
  sandbox) mode=(/Engine/Maps/Entry) ;;
  mission|host-mission|campaign|host-campaign)
    if [[ $# != 2 || ! "${2:-}" =~ ^[A-Za-z][A-Za-z0-9_]{0,63}$ ]]; then
      echo 'Supply a mission or campaign ID.' >&2
      exit 2
    fi
    map=/Engine/Maps/Entry
    if [[ $1 == host-* ]]; then map+='?listen'; fi
    if [[ $1 == *campaign ]]; then mode=("$map" "-RTSCampaign=$2")
    else mode=("$map" "-RTSMission=$2"); fi
    ;;
  resume)
    if [[ $# != 2 || ! "${2:-}" =~ ^[A-Za-z][A-Za-z0-9_]{0,31}$ ]]; then
      echo 'Supply a checkpoint slot name.' >&2
      exit 2
    fi
    mode=(/Engine/Maps/Entry "-ExecCmds=RTSCampaignResume $2")
    ;;
  strategy|host-strategy)
    if [[ $# != 2 || ! "${2:-}" =~ ^[A-Za-z][A-Za-z0-9_]{0,63}$ ]]; then
      echo 'Supply a strategy ID.' >&2
      exit 2
    fi
    if [[ $1 == strategy ]]; then mode=(/Engine/Maps/Entry -RTSPractice)
    else mode=('/Engine/Maps/Entry?listen' -RTSReference); fi
    mode+=("-RTSStrategy=$2")
    ;;
  practice) mode=(/Engine/Maps/Entry -RTSPractice) ;;
  lobby) mode=('/Engine/Maps/Entry?listen' -RTSLobby) ;;
  observe) mode=("${2:-127.0.0.1}?RTSObserve") ;;
  host) mode=('/Engine/Maps/Entry?listen' -RTSReference) ;;
  join) mode=("${2:-127.0.0.1}") ;;
  *) echo 'Usage: bash play.sh [reserved] [load SLOT] profile | sandbox | menu [ID] | game ID [ENTRY] | host-game ID [ENTRY] | practice | strategy ID | host-strategy ID | lobby | observe [address] | host | join [address] | mission ID | host-mission ID | campaign ID | host-campaign ID | resume SLOT' >&2; exit 2 ;;
esac
if [[ -n $reserved ]]; then mode+=("$reserved"); fi
if [[ -n $match_slot ]]; then mode+=("-ExecCmds=RTSLoad $match_slot"); fi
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
