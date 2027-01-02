#!/usr/bin/env bash
# Sourced from the project root. Leave the caller's UE_ROOT and shell settings intact.
check_editor_modules() {
  local mode=$1 platform=$2 root=$UE_ROOT
  local bundled="$UE_ROOT/Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe"
  local -a python_cmd
  if [[ $platform == Win64 ]]; then root=$(cygpath -am "$root"); fi
  if [[ -n ${RTS_PYTHON:-} ]]; then
    python_cmd=("$RTS_PYTHON")
  elif [[ $platform == Win64 && -f $bundled ]]; then
    python_cmd=("$bundled")
  elif command -v py >/dev/null && py -3 -V >/dev/null 2>&1; then
    python_cmd=(py -3)
  elif command -v python3 >/dev/null && python3 -V >/dev/null 2>&1; then
    python_cmd=(python3)
  elif command -v python >/dev/null; then
    python_cmd=(python)
  else
    echo "Install Python 3.9+ or set RTS_PYTHON to check Unreal editor modules." >&2
    return 2
  fi
  "${python_cmd[@]}" -B Tests/Regression/engine_modules.py "$mode" "$platform" "$root" >&2
}
