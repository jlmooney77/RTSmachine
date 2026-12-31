#!/usr/bin/env bash
# Keep the movement-only CPU benchmark independent of the graphics device.
set -euo pipefail
inc=Plugins/RTSCore/Source/RTSCoreSimulation/Public
case ${1:-movement} in
  movement) source_file=Tests/movement_profile.cpp; out="$RTS_CASE_DIR/movement" ;;
  scale) source_file=Tests/scale.cpp; out="$RTS_CASE_DIR/army" ;;
  *) exit 2 ;;
esac
if command -v cl.exe >/dev/null && [[ -z ${CXX:-} ]]; then
  MSYS2_ARG_CONV_EXCL='*' cl.exe /nologo /O2 /bigobj /EHsc /std:c++17 /W4 /WX "/I$inc" \
    "/Fo$out.obj" "/Fe$out.exe" "$source_file"
  out="$out.exe"
else
  flags=()
  case $("${CXX:-c++}" -dumpmachine) in
    *-cygwin*|*-msys*|*-mingw*) flags+=(-Wa,-mbig-obj); out="$out.exe" ;;
  esac
  "${CXX:-c++}" -O2 -std=c++17 -Wall -Wextra -Werror "${flags[@]}" -I"$inc" "$source_file" -o "$out"
fi
if [[ ${1:-movement} == scale ]]; then
  "$out" > "$RTS_CASE_DIR/first.txt"
  "$out" > "$RTS_CASE_DIR/second.txt"
  "$RTS_PYTHON" -B Tests/Regression/scale.py
else
  "$out" > "$RTS_CASE_DIR/movement.txt"
fi
