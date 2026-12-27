# Real network roles, separate profiles. Never inject a local camera release.
set -euo pipefail
logs=$RTS_CASE_DIR
port=${RTS_TEST_PORT:-17879}
mode=${1:-listen}
campaign=SharedApproach
host=("/Engine/Maps/Entry?listen" -game -RTSVoteSmoke)
viewer=host
seconds=15
client=(-RTSVoteSmoke)
case "$mode" in
  dedicated) host=(/Engine/Maps/Entry -server); campaign=JointWatch; viewer=west ;;
  disconnect) client=(); seconds=3 ;;
  interrupt) client=(-RTSOutcomeSmoke); campaign=JointWatch ;;
esac
launch_peer() {
  local role=$1
  shift
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" "$@" -NullRHI -NoSound -NoP4 -Unattended \
    -NoAutoConnect -NoSplash -stdout -nopause "-UserDir=$logs/$role" \
    "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
    >"$logs/$role.txt" 2>&1
}
launch_peer host "${host[@]}" "-RTSCampaign=$campaign" -port="$port" -MULTIHOME=127.0.0.1 -seconds=62 &
server=$!
for ((i=0;i<90;i++)); do
  if grep -Eq 'Dedicated authority ready|Mission waiting for players' "$logs/host.txt"; then break; fi
  kill -0 "$server" || break
  sleep 1
done
if [[ $mode == dedicated ]]; then
  launch_peer west "127.0.0.1:$port" -game -seconds=36 &
  west=$!
  for ((i=0;i<40;i++)); do grep -q 'Mission waiting for players' "$logs/host.txt" && break; sleep 1; done
fi
grep -F 'Mission waiting for players' "$logs/host.txt"
launch_peer client "127.0.0.1:$port" -game -seconds="$seconds" "${client[@]}"
if [[ $mode == dedicated ]]; then wait "$west"; fi
wait "$server"
if grep -E 'BroadcastNetworkFailure|Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$logs"/*.txt; then exit 1; fi
token=$(sed -n 's/.*Shared opening authority token=\([^ ]*\) players=2 .*/\1/p' "$logs/host.txt")
[[ -n "$token" ]]
if [[ $mode == disconnect ]]; then
  grep -F "Shared opening prepared token=$token" "$logs/client.txt"
  grep -F "Shared opening end token=$token state=Interrupted" "$logs/host.txt"
  [[ $(grep -Fc 'Camera shot released' "$logs/host.txt") == 1 ]]
  grep -F 'Dialogue cleared' "$logs/host.txt"
  exit 0
fi
for peer in "$viewer" client; do
  log="$logs/$peer.txt"
  grep -F "Shared opening prepared token=$token" "$log"
  [[ $(grep -Fc 'Camera shot released' "$log") == 1 ]]
  [[ $(grep -Fc 'Dialogue cleared' "$log") == 1 ]]
  case "$mode" in
    listen)
      grep -F 'Sequencer playing id=Approach' "$log"
      grep -F 'Sequencer camera moved' "$log"
      grep -F 'votes=2/2' "$log"
      grep -F "Shared opening end token=$token state=Skipped" "$log" ;;
    dedicated)
      grep -F 'Sequencer fallback id=MissingApproach' "$log"
      grep -F 'Dialogue cue=2 speaker=Patrol' "$log"
      grep -F 'votes=1/2' "$log"
      grep -F "Shared opening end token=$token state=Completed" "$log" ;;
    interrupt)
      grep -F "Shared opening end token=$token state=Interrupted" "$log" ;;
  esac
done
if [[ $mode != interrupt ]]; then
  clock=$(grep -oE 'start=[0-9.]+ votes=0/2' "$logs/$viewer.txt")
  [[ -n $clock && "$clock" == "$(grep -oE 'start=[0-9.]+ votes=0/2' "$logs/client.txt")" ]]
fi
# These processes share a machine and wall clock. Check real cue onset as
# well as the announced server timestamp, including across midnight.
if [[ $mode != interrupt ]]; then
  awk -v expected="$([[ $mode == dedicated ]] && echo 2 || echo 1)" '
    /Dialogue cue=[12] speaker=/ {
      split($1, t, /[.:-]/)
      stamp=((t[4]*60+t[5])*60+t[6])*1000+substr(t[7],1,3)
      cue=$0
      sub(/^.*Dialogue cue=/, "", cue)
      sub(/ .*/, "", cue)
      if (NR==FNR) { first[cue]=stamp; next }
      if (!(cue in first) || seen[cue]++) exit 1
      gap=stamp-first[cue]
      if (gap<0) gap=-gap
      if (gap>43200000) gap=86400000-gap
      print "Cue",cue,"separation",gap,"ms"
      if (gap>200) exit 1
      total++
    }
    END { if (total!=expected) exit 1 }
  ' "$logs/$viewer.txt" "$logs/client.txt"
fi
