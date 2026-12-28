#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p .build
inc=Plugins/RTSCore/Source/RTSCoreRuntime/Public
if command -v cl.exe >/dev/null && [[ -z ${CXX:-} ]]; then
  MSYS2_ARG_CONV_EXCL='*' cl.exe /nologo /bigobj /EHsc /std:c++17 /W4 /WX "/I$inc" /Fo.build/model.obj /Fe.build/model.exe Tests/model.cpp
  .build/model.exe
else
  # The full serialization suite exceeds the default Windows COFF section count.
  flags=()
  case $("${CXX:-c++}" -dumpmachine) in
    *-cygwin*|*-msys*|*-mingw*) flags+=(-Wa,-mbig-obj) ;;
  esac
  "${CXX:-c++}" "${flags[@]}" -std=c++17 -Wall -Wextra -Werror -I"$inc" Tests/model.cpp -o .build/model
  .build/model
fi
