#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17874}
mode=-RTSReference
if [[ ${1:-} == TwinBases ]]; then mode=-RTSMission=TwinBases; fi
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
  -RTSProfiles "$mode" -port="$port" -MULTIHOME=127.0.0.1 -seconds=105 "-UserDir=$base/host" > "$base/host.txt" 2>&1 &
host=$!
for ((i=0;i<120;i++)); do
  if grep -q 'RTS session verified owner=2 seat=East' "$base/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -F 'RTS session verified owner=2 seat=East' "$base/host.txt"
for role in guest west; do
  flags=()
  if [[ $role == west ]]; then flags=(-RTSUseProfile); fi
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port?Name=East?Owner=2?Seat=East" \
    "${common[@]}" "${flags[@]}" -seconds=14 "-UserDir=$base/$role" > "$base/$role.txt" 2>&1
done
wait "$host"
grep -F 'RTS profile admission denied' "$base/host.txt"
grep -F 'RTS session verified owner=1 seat=West' "$base/west.txt"
grep -F 'RTS session disconnected reservation retained' "$base/host.txt"
[[ $(grep -Fc 'RTS session admitted' "$base/host.txt") == 2 ]]
[[ $(grep -Ec 'Created +#[0-9]+ +P1[[:space:]]*$' "$base/host.txt") == 8 ]]
[[ $(grep -Ec 'Created +#[0-9]+ +P2[[:space:]]*$' "$base/host.txt") == 8 ]]
if [[ $mode == -RTSMission=TwinBases ]]; then
  grep -F 'Mission human slot=East player=2' "$base/host.txt"
  grep -F 'Mission human slot=West player=1' "$base/host.txt"
fi
if grep -F 'RTS session verified' "$base/guest.txt"; then exit 1; fi
if grep -E 'Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$base/host.txt" "$base/west.txt"; then exit 1; fi
echo "Authenticated seats, guest rejection and disconnect passed"
