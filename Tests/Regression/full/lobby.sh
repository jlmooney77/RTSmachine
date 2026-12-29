#!/usr/bin/env bash
set -euo pipefail
base=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17876}
peer() {
  local role=$1
  shift
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "$@" -game -NullRHI -NoSound -NoP4 -Unattended \
    -NoAutoConnect -NoSplash -stdout -nopause "-UserDir=$base/$role" \
    "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
    >"$base/$role.txt" 2>&1
}
await_line() {
  for ((i=0;i<120;i++)); do
    if grep -qF "$2" "$base/$1.txt"; then return; fi
    kill -0 "$3" || break
    sleep 1
  done
  tail -10 "$base/$1.txt"
  exit 1
}
peer host '/Engine/Maps/Entry?listen' -RTSLobby -RTSLobbyLeader -port="$port" -MULTIHOME=127.0.0.1 \
  -seconds=95 "-ExecCmds=RTSLobby Start,RTSLobby Map,RTSLobby Teams,RTSLobby West,RTSSpawn 1" &
host=$!
await_line host 'RTS lobby P1' "$host"
peer observer "127.0.0.1:$port?RTSObserve" -RTSObserverSmoke -seconds=60 &
observer=$!
await_line observer 'RTS lobby P2   /   Observer' "$observer"
peer east "127.0.0.1:$port?Seat=West" -RTSLobbyPeer -seconds=14
wait "$observer"
wait "$host"
grep -F 'RTS lobby denied owner=1 action=9' "$base/host.txt"
grep -F 'RTS lobby waiting for launch' "$base/host.txt"
grep -F 'RTS lobby denied owner=3 action=0' "$base/host.txt"
grep -F 'RTS lobby launched map=Divide relation=1 fog=1 west=1 east=3 tick=1' "$base/host.txt"
[[ $(grep -Fc 'RTS lobby launched' "$base/host.txt") == 1 ]]
grep -F 'RTS session guest owner=3 seat=East' "$base/east.txt"
grep -F 'RTS session guest owner=2 seat=Observer' "$base/observer.txt"
grep -F 'Intelligence rows=0 maps=0 remembered=0 shared=0' "$base/observer.txt"
grep -F 'Snapshot match' "$base/observer.txt"
if grep -E 'Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$base"/*.txt; then exit 1; fi
echo 'Lobby configuration, authority, readiness and observer privacy passed'
