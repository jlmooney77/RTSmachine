source Tests/Regression/ue.sh
base=$RTS_CASE_DIR
for example in Delivery Unload; do
  export RTS_CASE_DIR="$base/$example"
  mkdir -p "$RTS_CASE_DIR"
  run_editor -game -NullRHI -seconds=14 "-ExecCmds=RTSPause,RTSStep,RTSRun $example"
  log="$RTS_CASE_DIR/output.txt"
  grep -F 'Script complete' "$log"
  grep -F 'Worker #2 resource=0 cargo=0 source=0 destination=0' "$log"
  grep -F 'Depot #4 owner=' "$log"
  if [[ $example == Delivery ]]; then
    grep -F 'Deposit #3 resource=1 remaining=0' "$log"
    for balance in 550 600 625; do
      grep -F "Cargo delivered | Metal $balance/2000 (0 held) | Energy 250/1000 (0 held)" "$log"
    done
    [[ $(grep -c 'Cargo delivered |' "$log") == 3 ]]
  else
    grep -F 'Worker #2 resource=2 cargo=32 source=0 destination=0' "$log"
    grep -F 'Cargo delivered | Metal 500/2000 (0 held) | Energy 282/1000 (0 held)' "$log"
    [[ $(grep -c 'Cargo delivered |' "$log") == 1 ]]
  fi
done

export RTS_CASE_DIR="$base/Starter"
mkdir -p "$RTS_CASE_DIR"
run_editor -game -RTSWorkers -RTSDepots -NullRHI -seconds=7 \
  "-ExecCmds=RTSPause,RTSStep,RTSSpawnAt 7 200 0 0,RTSStep,RTSHarvest,RTSSelect 1,RTSGather 3,RTSResume"
grep -F 'Depot #2 owner=' "$RTS_CASE_DIR/output.txt"
grep -F 'Cargo delivered | Metal 500/2000 (0 held) | Energy 282/1000 (0 held)' "$RTS_CASE_DIR/output.txt"
