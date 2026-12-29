#!/usr/bin/env bash
# Keep the movement-only CPU benchmark independent of the graphics device.
set -euo pipefail
inc=Plugins/RTSCore/Source/RTSCoreRuntime/Public
out="$RTS_CASE_DIR/movement"
if command -v cl.exe >/dev/null && [[ -z ${CXX:-} ]]; then
  MSYS2_ARG_CONV_EXCL='*' cl.exe /nologo /O2 /bigobj /EHsc /std:c++17 /W4 /WX "/I$inc" \
    "/Fo$out.obj" "/Fe$out.exe" Tests/movement_profile.cpp
  out="$out.exe"
else
  flags=()
  case $("${CXX:-c++}" -dumpmachine) in
    *-cygwin*|*-msys*|*-mingw*) flags+=(-Wa,-mbig-obj); out="$out.exe" ;;
  esac
  "${CXX:-c++}" -O2 -std=c++17 -Wall -Wextra -Werror "${flags[@]}" -I"$inc" Tests/movement_profile.cpp -o "$out"
fi
"$out" > "$RTS_CASE_DIR/movement.txt"
