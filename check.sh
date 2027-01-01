#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p .build
inc=Plugins/RTSCore/Source/RTSCoreRuntime/Public
sim=Plugins/RTSCore/Source/RTSCoreSimulation/Public
if command -v cl.exe >/dev/null && [[ -z ${CXX:-} ]]; then
  MSYS2_ARG_CONV_EXCL='*' cl.exe /nologo /bigobj /EHsc /std:c++17 /W4 /WX "/I$sim" /Fo.build/authority.obj /Fe.build/authority.exe Tests/authority.cpp
  .build/authority.exe
  MSYS2_ARG_CONV_EXCL='*' cl.exe /nologo /bigobj /EHsc /std:c++17 /W4 /WX "/I$inc" "/I$sim" /Fo.build/model.obj /Fe.build/model.exe Tests/model.cpp
  .build/model.exe
else
  # The full serialization suite exceeds the default Windows COFF section count.
  set --
  case $("${CXX:-c++}" -dumpmachine) in
    *-cygwin*|*-msys*|*-mingw*) set -- -Wa,-mbig-obj ;;
  esac
  "${CXX:-c++}" "$@" -std=c++17 -Wall -Wextra -Werror -I"$sim" Tests/authority.cpp -o .build/authority
  .build/authority
  "${CXX:-c++}" "$@" -std=c++17 -Wall -Wextra -Werror -I"$sim" -I"$inc" Tests/model.cpp -o .build/model
  .build/model
fi
