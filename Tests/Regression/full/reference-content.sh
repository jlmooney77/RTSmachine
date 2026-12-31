#!/usr/bin/env bash
# One menu, two independent game definitions and identical scenario inputs.
set -euo pipefail
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
case_dir() {
  RTS_CASE_DIR="$base/$1"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
}
check_profile() {
  grep -F "RTS presentation game=$game overrides=0" "$log"
  grep -F "RTS theme id=$theme library=BasicForms models=1" "$log"
  if grep -E 'RTS theme fallback|RTS presentation using fallback|Order [0-9]+: (Rejected|Forbidden|Invalid)' "$log"; then exit 1; fi
}
case_dir menu
run_editor '/Engine/Maps/Entry?RTSMenu=ReferenceField' -game -NullRHI -RTSMenuSmoke -seconds=17
grep -F 'RTS library ready menu=ReferenceField games=2 game=PolarField entry=Patrol' "$log"
grep -F 'RTS library launch RTSGame=PolarField?RTSEntry=Ridge' "$log"
grep -F 'RTS library ready menu=ReferenceField games=2 game=PolarField entry=Ridge' "$log"
for game in PolarField CinderField; do
  theme=Glacier
  map=SectorMap
  if [[ $game == CinderField ]]; then theme=Ember; map=SurveyMap; fi
  case_dir "$game-Ridge"
  run_editor "/Engine/Maps/Entry?RTSGame=$game?RTSEntry=Ridge" -game -NullRHI -seconds=7 \
    '-ExecCmds=RTSRun Effects,RTSStateHash,RTSStep,RTSStateHash'
  check_profile
  grep -F 'RTS map=Ridge world=RelayWorld level=/Game/Levels/RelayDeck' "$log"
  grep -F 'Script complete' "$log"
  for tick in 22 23; do
    sed -nE "s/.*RTS state tick=$tick hash=([0-9A-F]{16}).*/\\1/p" "$log" > "$RTS_CASE_DIR/$tick.hash"
    [[ $(wc -l < "$RTS_CASE_DIR/$tick.hash") == 1 ]]
  done
  case_dir "$game-Patrol"
  run_editor "/Engine/Maps/Entry?RTSGame=$game" -game -windowed -ForceRes -ResX=1280 -ResY=720 \
    -RenderOffscreen ${RTS_RENDER_API:-} -seconds=21 -RTSVisualSmoke -RTSTacticalSmoke
  check_profile
  grep -F 'RTS mission initialized id=OperationNorthernPass ' "$log"
  grep -F 'taken with size: 1280 x 720' "$log"
  route=$(sed -nE "s/.*RTS tactical $map 1280x720 checkpoint ([A-Za-z]+).*/\\1/p" "$log")
  [[ $route == $'Ridge\nBeacon\nExtraction' ]]
  [[ $(grep -Ec 'Order [0-9]+: Accepted' "$log") == 3 ]]
  grep -F Victory "$log" | grep -F 'rule=PassSecured'
done
for tick in 22 23; do
  [[ $(<"$base/PolarField-Ridge/$tick.hash") == "$(<"$base/CinderField-Ridge/$tick.hash")" ]]
  echo "Matching Ridge tick $tick: $(cat "$base/PolarField-Ridge/$tick.hash")"
done
