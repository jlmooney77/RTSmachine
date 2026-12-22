# Common launch settings for one isolated Unreal process per stage.
run_editor() {
  local user
  user=$(cygpath -am "$RTS_CASE_DIR")
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" \
    -NoSplash -Unattended -NoAutoConnect -NoP4 -nopause -stdout -NoSound \
    "-UserDir=$user" "-abslog=$user/engine.log" \
    "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
    "$@" | tee "$RTS_CASE_DIR/output.txt"
  if grep -E 'Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$RTS_CASE_DIR/output.txt"; then
    return 1
  fi
}
