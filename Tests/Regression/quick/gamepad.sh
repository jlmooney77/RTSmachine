# Enter each mission from the standalone controller menu using Enhanced Input.
source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for i in 3 1 2; do
  case $i in
    1) name=IndustrialExpansion; rule=IndustryOnline; order=Gather; seconds=38 ;;
    2) name=HoldTheLine; rule=LineHeld; order=Attack; seconds=43 ;;
    3) name=OperationNorthernPass; rule=PassSecured; order=Move; seconds=23 ;;
  esac
  export RTS_CASE_DIR="$base/$name"
  mkdir -p "$RTS_CASE_DIR"
  log="$RTS_CASE_DIR/output.txt"
  run_editor -game -NullRHI "-RTSPadTest=$i" "-seconds=$seconds"
  if [[ $i == 1 ]]; then grep -F 'Gamepad remap verified' "$log"; fi
  grep -F "Gamepad mission $name" "$log"
  grep -F "Gamepad order $order" "$log"
  grep -E "Victory .*Match ended .*rule=$rule" "$log"
done
