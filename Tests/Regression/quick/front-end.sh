#!/usr/bin/env bash
set -euo pipefail
source Tests/Regression/ue.sh
root=$RTS_CASE_DIR
for menu in Library Showcase MissingMenu; do
  RTS_CASE_DIR="$root/$menu"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  if [[ $menu == MissingMenu ]]; then
    run_editor "/Engine/Maps/Entry?RTSMenu=$menu" -game -NullRHI -seconds=5
    grep -F 'RTS library unavailable: Unknown ID MissingMenu' "$log"
    if grep -F 'RTS runtime authority' "$log"; then exit 1; fi
    continue
  fi
  run_editor "/Engine/Maps/Entry?RTSMenu=$menu" -game -NullRHI -seconds=15 -RTSMenuSmoke
  [[ $(grep -Fc 'RTS runtime authority match=' "$log") == 1 ]]
  [[ $(grep -Fc 'RTS library ready menu=' "$log") == 2 ]]
  [[ $(grep -Fc 'RTS library confirm paused=1' "$log") == 2 ]]
  grep -F 'RTS library resumed' "$log"
  if [[ $menu == Showcase ]]; then
    grep -F 'RTS library ready menu=Showcase games=3 game=AudioLab entry=Ridge' "$log"
    grep -F 'RTS library launch RTSGame=AudioLab?RTSEntry=Pass' "$log"
    grep -F 'RTS map=Pass world=RelayWorld level=/Game/Levels/RelayDeck' "$log"
    grep -F 'RTS library ready menu=Showcase games=3 game=AudioLab entry=Pass' "$log"
  else
    grep -F 'RTS library launch RTSGame=IronFront?RTSEntry=Defense' "$log"
    grep -F 'Strategy configured BastionWatch practice=1' "$log"
    grep -F 'RTS library return RTSMenu=Library?RTSFocusGame=IronFront?RTSFocusEntry=Defense' "$log"
  fi
done

# The same game exposes a campaign and its standalone training mission.
for entry in Story Training; do
  RTS_CASE_DIR="$root/$entry"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  option=-RTSMenuDefaultEntry
  if [[ $entry == Training ]]; then option=-RTSMenuRestart; fi
  run_editor '/Engine/Maps/Entry?RTSMenu=Showcase?RTSFocusGame=NorthernExpedition' \
    -game -NullRHI -seconds=18 -RTSMenuSmoke "$option"
  grep -F "RTS library launch RTSGame=NorthernExpedition?RTSEntry=$entry" "$log"
  grep -F 'RTS library resumed' "$log"
  grep -F "RTS library return RTSMenu=Showcase?RTSFocusGame=NorthernExpedition?RTSFocusEntry=$entry" "$log"
  [[ $(grep -Fc 'RTS library ready menu=Showcase' "$log") == 2 ]]
  if [[ $entry == Story ]]; then
    grep -F 'Campaign id=NorthernFront state=Active entry=IndustrialExpansion' "$log"
  else
    grep -F 'Gamepad mission IndustrialExpansion' "$log"
    [[ $(grep -Fc 'RTS mission initialized id=IndustrialExpansion ' "$log") == 2 ]]
    [[ $(grep -Fc 'RTS game selected id=NorthernExpedition host=0' "$log") == 2 ]]
    if grep -F 'Campaign id=NorthernFront state=Active' "$log"; then exit 1; fi
  fi
done
