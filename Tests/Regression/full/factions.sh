# East requests Fey locally. The server determines the actual faction.
set -euo pipefail
logs=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17889}
strategy=BorderClash
west=Fey
client_flags=()
host_flags=()
if [[ ${1:-} == research ]]; then
  strategy=ArmsRace
  west=Academy
  client_flags=(-RTSResearchSmoke)
elif [[ ${1:-} == upgrades ]]; then
  strategy=FieldTrials
  west=Vanguard
  client_flags=(-RTSUpgradeSmoke)
elif [[ ${1:-} == abilities ]]; then
  strategy=AbilityTrials
  west=Wardens
  client_flags=(-RTSAbilitySmoke)
elif [[ ${1:-} == visibility ]]; then
  strategy=ScoutWatch
  west=Alchemists
  client_flags=(-RTSVisibilitySmoke)
elif [[ ${1:-} == diplomacy ]]; then
  strategy=TreatyTrials
  west=Alchemists
  client_flags=(-RTSDiplomacySmoke)
  host_flags=(-RTSAcceptTreatySmoke)
elif [[ ${1:-} == status-effects ]]; then
  strategy=StatusTrials
  west=Alchemists
  client_flags=(-RTSStatusSmoke)
fi
peer() {
  local name=$1
  shift
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "$@" -game -NullRHI -NoSound -NoP4 -Unattended \
    -NoAutoConnect -NoSplash -stdout -nopause "-UserDir=$logs/$name" \
    "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
    >"$logs/$name.txt" 2>&1
}
peer host '/Engine/Maps/Entry?listen' -RTSReference -RTSStrategy="$strategy" -port="$port" -MULTIHOME=127.0.0.1 "${host_flags[@]}" -seconds=60 &
host=$!
for ((i=0;i<100;i++)); do
  if grep -Fq 'Base online' "$logs/host.txt" || ! kill -0 "$host"; then break; fi
  sleep 1
done
grep -F "Faction seat=West id=$west" "$logs/host.txt"
peer client "127.0.0.1:$port" -RTSEastFaction=Fey "${client_flags[@]}" -seconds=16
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs"/*.txt; then exit 1; fi
if [[ $strategy == ScoutWatch ]]; then
  grep -F 'Ability invalid target VenomDart #12' "$logs/client.txt"
  grep -F 'Visibility #4 remembered K5 at 0 -2050 0' "$logs/client.txt"
  awk '/Visibility #4 / {sub(/^.*Visibility #4 /,""); split($0,word," "); states=states " " word[1]}
       END {exit !(states ~ /^ hidden visible remembered hidden$/)}' "$logs/client.txt"
  exit 0
fi
if [[ $strategy == TreatyTrials ]]; then
  grep -F 'Diplomacy Hostile West=Dawn' "$logs/client.txt"
  grep -F 'Treaty rejected' "$logs/client.txt"
  grep -F 'Diplomacy JointVictory West=Dawn' "$logs/client.txt"
  for file in host client; do
    grep -E 'Victory [|] Match ended winner=P[0-9]+[+]P[0-9]+' "$logs/$file.txt"
  done
  exit 0
fi
if [[ $strategy == StatusTrials ]]; then
  grep -F 'Faction seat=East id=Alchemists' "$logs/client.txt"
  grep -F 'Ability completed VenomDart #12' "$logs/client.txt"
  grep -F 'Status #4 Venom stacks=1' "$logs/client.txt"
  grep -F 'Status #4 none' "$logs/client.txt"
  grep -F 'Health #4 HP 135/150' "$logs/client.txt"
  if grep -F 'Ability completed VenomDart #12' "$logs/host.txt"; then exit 1; fi
  exit 0
fi
if [[ $strategy == AbilityTrials ]]; then
  grep -F 'Faction seat=East id=Wardens' "$logs/client.txt"
  grep -F 'Ability forbidden #4' "$logs/client.txt"
  grep -F 'Ability interrupted ArcShot #12' "$logs/client.txt"
  grep -F 'Ability completed ArcShot #12 | Metal 500/2000 (0 held) | Energy 210/1000 (0 held)' "$logs/client.txt"
  grep -F 'Health #4 HP 75/150' "$logs/client.txt"
  grep -F 'Health #12 HP 150/150' "$logs/client.txt"
  grep -F 'Ability cooldown ArcShot #12' "$logs/client.txt"
  grep -F 'Ability triggered SecondWind #4' "$logs/host.txt"
  if grep -F 'Ability completed ArcShot #12' "$logs/host.txt"; then exit 1; fi
  if grep -F 'Ability triggered SecondWind #4' "$logs/client.txt"; then exit 1; fi
  exit 0
fi
if [[ $strategy == FieldTrials ]]; then
  grep -F 'Faction seat=East id=Vanguard' "$logs/client.txt"
  grep -F 'Upgrade unavailable SteelKit' "$logs/client.txt"
  grep -F 'Upgrade enabled SteelKit' "$logs/client.txt"
  grep -F 'Health #4 HP 150/150' "$logs/client.txt"
  grep -F 'Health #12 HP 150/180' "$logs/client.txt"
  grep -F 'Attributes K5 MaxHealth=180 Damage=20 Speed=500' "$logs/client.txt"
  if grep -F 'Upgrade enabled SteelKit' "$logs/host.txt"; then exit 1; fi
  exit 0
fi
if [[ $strategy == ArmsRace ]]; then
  grep -F 'Faction seat=East id=Academy' "$logs/client.txt"
  grep -F 'Tech Armaments Locked' "$logs/client.txt"
  grep -F 'Research prerequisites missing Armaments' "$logs/client.txt"
  grep -F 'Research completed Metallurgy | Metal 1050/2000 (0 held) | Energy 375/1000 (0 held)' "$logs/client.txt"
  if grep -F 'Research completed Metallurgy' "$logs/host.txt"; then exit 1; fi
  exit 0
fi
grep -F 'Faction assigned seat=East id=Infernal' "$logs/host.txt"
grep -F 'Faction seat=East id=Infernal' "$logs/client.txt"
grep -F 'Base online | Metal 700/2000 (0 held) | Energy 250/1000 (0 held)' "$logs/client.txt"
[[ $(grep -Fc '   Created   #' "$logs/host.txt") == 16 ]]
