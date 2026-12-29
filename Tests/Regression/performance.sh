# Run only through the regression supervisor, which owns both process trees.
set -euo pipefail
logs=$RTS_CASE_DIR
bash Tests/Regression/movement.sh
port=${RTS_TEST_PORT:-17859}
export MSYS2_ARG_CONV_EXCL='*'
common=(-game -Unattended -NoSound -NoSplash -NoP4 -NoAutoConnect -stdout -nopause
  "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
"$RTS_EDITOR" "$RTS_PROJECT" "/Engine/Maps/Entry?listen" "${common[@]}" \
  -RTSPerformance -RTSVisualSmoke -RenderOffscreen -windowed -ForceRes -ResX=1600 -ResY=900 ${RTS_RENDER_API:-} \
  -port="$port" -MULTIHOME=127.0.0.1 -seconds=70 "-UserDir=$logs/host" > "$logs/host.txt" 2>&1 &
host=$!
for ((i=0; i<120; ++i)); do
  if grep -q 'LogRTS: Display: T1   Created' "$logs/host.txt"; then break; fi
  kill -0 "$host" || break
  sleep 1
done
grep -q 'LogRTS: Display: T1   Created' "$logs/host.txt" || { echo "Host startup failed. Inspect host.txt"; exit 1; }
"$RTS_EDITOR" "$RTS_PROJECT" "127.0.0.1:$port" "${common[@]}" \
  -NullRHI -seconds=36 -RTSSnapshotSmoke "-UserDir=$logs/client" > "$logs/client.txt" 2>&1
wait "$host"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs/host.txt" "$logs/client.txt"; then exit 1; fi
"$RTS_PYTHON" -B Tests/Regression/performance.py "$logs"
