#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17874}
mode=-RTSReference
extra=()
duration=105
participants=2
if [[ ${1:-} == reconnect ]]; then
  extra=(-RTSStrategy=SilentWatch)
  duration=145
  participants=3
fi
if [[ ${1:-} == TwinBases ]]; then
  mode=-RTSMission=TwinBases
  duration=145
  participants=3
fi
common=(-game -NullRHI -NoSound -NoSplash -Unattended -NoP4 -NoAutoConnect -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
# Provision disposable profiles in separate user directories. Only public keys cross profiles.
for role in host west; do
  RTS_CASE_DIR="$base/$role"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -RTSCreateProfile -seconds=4
  grep -F 'RTS profile public key exported' "$RTS_CASE_DIR/output.txt"
  test -s "$RTS_CASE_DIR/Saved/Identity/profile.pub"
done
cat "$base/west/Saved/Identity/profile.pub" "$base/host/Saved/Identity/profile.pub" > "$base/host/Saved/Identity/roster.txt"
# Host arrives first but owns East. An unsigned guest must not consume West.
MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "/Engine/Maps/Entry?listen" "${common[@]}" \
  -RTSProfiles "$mode" "${extra[@]}" -port="$port" -MULTIHOME=127.0.0.1 -seconds="$duration" "-UserDir=$base/host" > "$base/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -q 'RTS session verified owner=2 seat=East' "$base/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -F 'RTS session verified owner=2 seat=East' "$base/host.txt"
for role in guest west; do
  flags=()
  if [[ $role == west ]]; then
    flags=(-RTSUseProfile)
    if [[ ${1:-} == reconnect ]]; then flags+=(-RTSReconnectSmoke); fi
  fi
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port?Name=East?Owner=2?Seat=East" \
    "${common[@]}" "${flags[@]}" -seconds=14 "-UserDir=$base/$role" > "$base/$role.txt" 2>&1
done
if [[ $participants == 3 ]]; then
  returning=-RTSReconnectSmoke
  if [[ $mode == -RTSMission=TwinBases ]]; then returning=-RTSMissionViewSmoke; fi
  for ((i=0;i<25;i++)); do
    if grep -q 'RTS session disconnected reservation retained' "$base/host.txt"; then break; fi
    sleep 1
  done
  grep -F 'RTS session disconnected reservation retained' "$base/host.txt"
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port?Name=NewName?Seat=East" \
    "${common[@]}" -RTSUseProfile "$returning" -seconds=14 "-UserDir=$base/west" > "$base/return.txt" 2>&1
fi
wait "$host"
grep -F 'RTS profile admission denied' "$base/host.txt"
grep -F 'RTS session verified owner=1 seat=West' "$base/west.txt"
grep -F 'RTS session disconnected reservation retained' "$base/host.txt"
[[ $(grep -Fc 'RTS session admitted' "$base/host.txt") == "$participants" ]]
[[ $(grep -Ec 'Created +#[0-9]+ +P1[[:space:]]*$' "$base/host.txt") == 8 ]]
[[ $(grep -Ec 'Created +#[0-9]+ +P2[[:space:]]*$' "$base/host.txt") == 8 ]]
if [[ $mode == -RTSMission=TwinBases ]]; then
  grep -F 'Mission human slot=East player=2' "$base/host.txt"
  grep -F 'Mission human slot=West player=1' "$base/host.txt"
  [[ $(grep -Fc 'Mission deployed entities=16' "$base/host.txt") == 1 ]]
  grep -Fm1 "Mission view TwinBases" "$base/return.txt"
  grep -F "Account restored" "$base/return.txt"
fi
if grep -F 'RTS session verified' "$base/guest.txt"; then exit 1; fi
if grep -E 'Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$base/host.txt" "$base/west.txt"; then exit 1; fi
if [[ $participants == 3 ]]; then
  grep -F 'RTS session restored owner=1' "$base/host.txt"
  grep -F 'RTS session verified owner=1 seat=West' "$base/return.txt" | grep -F 'rejoined=1'
  [[ $(sed -nE 's/.*RTS session verified owner=1 seat=West id=([0-9A-F]+).*/\1/p' "$base/west.txt" "$base/return.txt" | sort -u | wc -l) == 2 ]]
  if grep -E 'Snapshot mismatch|: Error:|Fatal error:|Assertion failed:|Ensure condition failed' "$base/return.txt"; then exit 1; fi
fi
if [[ ${1:-} == reconnect ]]; then
  grep -F 'Trade 1 type 5: Reserved' "$base/west.txt"
  grep -F 'Order 1: Accepted' "$base/west.txt"
  for expected in "Account restored" "RTS recovered West position" "Snapshot match" \
      "Intelligence rows=8 maps=1 remembered=0 shared=0" "Trade 2 type 5: Refunded" "Order 2: Accepted"; do
    grep -F "$expected" "$base/return.txt"
  done
fi
echo "Authenticated seats, guest rejection and disconnect passed"
