# East requests Fey locally. The server determines the actual faction.
set -euo pipefail
logs=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17889}
strategy=BorderClash
host_seconds=60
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
elif [[ ${1:-} == ai-framework ]]; then
  strategy=GuardPost
  profile=Sentinel
  west=Alchemists
  client_flags=(-RTSObserverSmoke)
elif [[ ${1:-} == strategy-integration ]]; then
  strategy=SummitSiege
  profile=Marshal
  west=Academy
  client_flags=(-RTSObserverSmoke)
elif [[ ${1:-} == strategic-ai ]]; then
  strategy=TwinSpear
  profile=Marshal
  west=Academy
  client_flags=(-RTSObserverSmoke)
elif [[ ${1:-} == formations ]]; then
  strategy=LinePass
  west=Reference
  client_flags=(-RTSFormationSmoke)
elif [[ ${1:-} == navigation ]]; then
  strategy=SkyPass
  west=Alchemists
  client_flags=(-RTSLaneSmoke)
elif [[ ${1:-} == territory ]]; then
  strategy=RidgeControl
  west=Alchemists
  client_flags=(-RTSTerritorySmoke)
elif [[ ${1:-} == game-modes ]]; then
  strategy=RidgeCrown
  west=Alchemists
  client_flags=(-RTSTerritorySmoke)
elif [[ ${1:-} == strategy-ui || ${1:-} == game-definitions ]]; then
  strategy=CrownCrossing
  west=Alchemists
  client_flags=(-RTSTerritorySmoke)
elif [[ ${1:-} == intelligence ]]; then
  strategy=SilentWatch
  west=Alchemists
  client_flags=(-RTSVisibilitySmoke -RTSIntelSmoke)
  host_seconds=90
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
if [[ ${1:-} == game-definitions ]]; then
  start=('/Engine/Maps/Entry?listen?RTSGame=IronFront?RTSEntry=Duel')
  host_seconds=75
elif [[ $strategy == CrownCrossing ]]; then
  start=(-RTSPadTest=8)
  host_seconds=75
else
  start=('/Engine/Maps/Entry?listen' -RTSReference -RTSStrategy="$strategy")
fi
peer host "${start[@]}" -port="$port" -MULTIHOME=127.0.0.1 "${host_flags[@]}" -seconds="$host_seconds" &
host=$!
for ((i=0;i<100;i++)); do
  if grep -Fq 'Base online' "$logs/host.txt" || ! kill -0 "$host"; then break; fi
  sleep 1
done
grep -F "Faction seat=West id=$west" "$logs/host.txt"
peer client "127.0.0.1:$port" -RTSEastFaction=Fey "${client_flags[@]}" -seconds=16
if [[ $strategy == SilentWatch ]]; then
  peer observer "127.0.0.1:$port" -RTSObserverSmoke -seconds=8
fi
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs"/*.txt; then exit 1; fi
if [[ $strategy == SilentWatch ]]; then
  grep -Fm1 'Wire rows=8 own=1 west=0 memory=0' "$logs/client.txt"
  grep -Fq 'own=1 west=1' "$logs/client.txt"
  grep -E 'Wire rows=8 own=1 west=0 memory=[1-9]' "$logs/client.txt" | tail -1
  grep -F 'Intelligence rows=8 maps=1 remembered=0 shared=0' "$logs/client.txt"
  grep -F 'Intelligence rows=0 maps=0 remembered=0 shared=0' "$logs/observer.txt"
  for file in client observer; do
    grep -F 'Snapshot match' "$logs/$file.txt"
    if grep -F 'Snapshot mismatch' "$logs/$file.txt"; then exit 1; fi
  done
  exit 0
fi
if [[ $strategy == GuardPost || $strategy == TwinSpear || $strategy == SummitSiege ]]; then
  grep -F "AI assigned East profile=$profile" "$logs/host.txt"
  grep -F "Observer East AI=$profile" "$logs/client.txt"
  if [[ $strategy == SummitSiege ]]; then
    grep -F 'Defeat | Match ended winner=P2147483647 tick=704 objective=12 mode=Stronghold' "$logs/host.txt"
  fi
  if [[ $strategy == TwinSpear ]]; then grep -F 'Victory   #0   P2147483647' "$logs/host.txt"; fi
  grep -F 'Intelligence rows=0 maps=0 remembered=0 shared=0' "$logs/client.txt"
  grep -F 'Snapshot match' "$logs/client.txt"
  if grep -E 'Faction seat=East|AI East=.* decisions=|Strategy East=|Snapshot mismatch' "$logs/client.txt"; then exit 1; fi
  exit 0
fi
if [[ $strategy == LinePass ]]; then
  grep -F 'Formation Wedge slots=3 spacing=300' "$logs/client.txt"
  grep -F 'Remote wedge reformed' "$logs/client.txt"
  grep -F 'Snapshot match' "$logs/client.txt"
  if grep -F 'Formation Wedge slots=' "$logs/host.txt"; then exit 1; fi
  exit 0
fi
if [[ $strategy == SkyPass ]]; then
  grep -F 'Navigation mixed group arrived' "$logs/client.txt"
  grep -F 'Snapshot match' "$logs/client.txt"
  exit 0
fi
if [[ $strategy == CrownCrossing ]]; then
  if [[ ${1:-} == game-definitions ]]; then
    grep -F 'RTS game selected id=IronFront host=1' "$logs/host.txt"
    grep -F 'RTS presentation game=IronFront ' "$logs/host.txt"
    grep -F 'RTS presentation game=IronFront ' "$logs/client.txt"
  else
    grep -F 'Browser launching listen?RTSReference?RTSStrategy=CrownCrossing' "$logs/host.txt"
  fi
  grep -F 'Strategy configured CrownCrossing practice=0' "$logs/host.txt"
  grep -F 'Faction seat=East id=Infernal' "$logs/client.txt"
fi
if [[ $strategy == RidgeCrown || $strategy == CrownCrossing ]]; then
  grep -F 'Victory | Match ended' "$logs/client.txt" | grep -F 'mode=KingOfTheHill' | grep -F 'hold=100/100'
  grep -F 'Defeat | Match ended' "$logs/host.txt" | grep -F 'mode=KingOfTheHill' | grep -F 'hold=100/100'
  grep -F 'Snapshot match' "$logs/client.txt"
  if grep -F 'Snapshot mismatch' "$logs/client.txt"; then exit 1; fi
  exit 0
fi
if [[ $strategy == RidgeControl ]]; then
  grep -F 'Territory Ridge owner=-1' "$logs/client.txt"
  grep -E 'Territory Ridge owner=[0-9]+ claimant=-1 progress=0/40 contested=0' "$logs/client.txt"
  grep -F 'Territory Ridge +25 Metal | Metal 525/2000' "$logs/client.txt"
  grep -F 'Snapshot match' "$logs/client.txt"
  if grep -F 'Territory Ridge +25 Metal' "$logs/host.txt"; then exit 1; fi
  exit 0
fi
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
