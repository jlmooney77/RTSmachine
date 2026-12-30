# Standalone snapshot and multiplayer scripts can also run outside the runner.
resolve_editor() {
  project="$PWD/RTSmachine.uproject"
  case "$OSTYPE" in
    msys*|cygwin*)
      editor="$UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
      project=$(cygpath -am "$project")
      logs=$(cygpath -am "$logs")
      RTS_RENDER_API=-dx11 ;;
    darwin*) editor="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ;;
    linux*) editor="$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" ;;
    *) exit 2 ;;
  esac
}

# Common launch settings for one isolated Unreal process per stage.
run_editor() {
  local user audio=-NoSound
  if [[ ${RTS_OFFLINE_AUDIO:-0} == 1 ]]; then audio=-DeterministicAudio; fi
  user=$RTS_CASE_DIR
  if command -v cygpath >/dev/null; then user=$(cygpath -am "$user"); fi
  MSYS2_ARG_CONV_EXCL='*' "$RTS_EDITOR" "$RTS_PROJECT" \
    -NoSplash -Unattended -NoAutoConnect -NoP4 -nopause -stdout "$audio" \
    "-UserDir=$user" "-abslog=$user/engine.log" \
    "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
    "$@" | tee "$RTS_CASE_DIR/output.txt"
  if grep -E 'Fatal error:|Assertion failed:|Ensure condition failed|: Error:' "$RTS_CASE_DIR/output.txt"; then
    return 1
  fi
}
