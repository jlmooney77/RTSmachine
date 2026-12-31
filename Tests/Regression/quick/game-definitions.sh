# Exercise both definitions through the same runtime and reject a host-only entry in standalone.
set -euo pipefail
source Tests/Regression/ue.sh
root=$RTS_CASE_DIR
scenario() {
  RTS_CASE_DIR="$root/$1"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
}
scenario defense
run_editor '/Engine/Maps/Entry?RTSGame=IronFront' -game -NullRHI -seconds=8 -ExecCmds=RTSGames
grep -F 'RTS game selected id=IronFront host=0' "$log"
grep -F 'Strategy configured BastionWatch practice=1' "$log"
grep -F 'AI assigned East profile=Sentinel' "$log"
grep -F 'Game NorthernExpedition / Northern Expedition default=Story' "$log"

scenario story
run_editor '/Engine/Maps/Entry?RTSManifest=StrategyKit?RTSGame=NorthernExpedition?RTSEntry=Story' -game -NullRHI -seconds=12 \
  "-ExecCmds=RTSCampaignStatus,RTSCampaignRetry"
grep -F 'Campaign id=NorthernFront state=Active entry=IndustrialExpansion' "$log"
[[ $(grep -Fc 'RTS presentation game=NorthernExpedition ' "$log") == 2 ]]
[[ $(grep -Fc 'RTS mission initialized id=IndustrialExpansion ' "$log") == 2 ]]
[[ $(grep -Fc 'RTS manifest id=StrategyKit game=NorthernExpedition entry=Story' "$log") == 2 ]]
scenario training
run_editor '/Engine/Maps/Entry?RTSGame=NorthernExpedition?RTSEntry=Training' -game -NullRHI -seconds=8
grep -F 'RTS mission initialized id=IndustrialExpansion ' "$log"
if grep -F 'Campaign id=NorthernFront state=Active' "$log"; then exit 1; fi

scenario console
run_editor -game -NullRHI -seconds=12 "-ExecCmds=RTSPlayGame NorthernExpedition Training"
grep -F 'RTS game selected id=NorthernExpedition host=0' "$log"
grep -F 'RTS mission initialized id=IndustrialExpansion ' "$log"

scenario duel
run_editor '/Engine/Maps/Entry?listen?RTSGame=IronFront?RTSEntry=Duel' -game -NullRHI -seconds=8 "-port=${RTS_TEST_PORT:-17860}"
grep -F 'RTS game selected id=IronFront host=1' "$log"
grep -F 'Strategy configured CrownCrossing practice=0' "$log"

scenario dedicated
run_editor '/Engine/Maps/Entry?RTSGame=IronFront?RTSEntry=Duel' -server -NullRHI -seconds=8 \
  -RTSPackageSmoke -MULTIHOME=127.0.0.1 "-port=${RTS_TEST_PORT:-17860}"
grep -F 'RTS game selected id=IronFront host=1' "$log"
grep -F 'Dedicated authority ready' "$log"
if grep -E 'RTS presentation game=|RTS package assets loaded:|RTS preview mesh or tint unavailable' "$log"; then exit 1; fi

scenario rejected
if run_editor '/Engine/Maps/Entry?RTSGame=IronFront?RTSEntry=Duel' -game -NullRHI -seconds=5; then exit 1; fi
grep -F 'RTS game rejected: Entry requires a host' "$log"
grep -F 'RTS gameplay blocked after initialization failure' "$log"
if grep -E 'Strategy configured|RTS mission initialized|Created   #|Fatal error:|Assertion failed:|Ensure condition failed' "$log"; then exit 1; fi
if grep ': Error:' "$log" | grep -vF 'RTS game rejected: Entry requires a host'; then exit 1; fi
