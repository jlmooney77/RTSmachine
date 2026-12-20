#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p .build
inc=Plugins/RTSCore/Source/RTSCoreRuntime/Public
if command -v cl.exe >/dev/null && [[ -z ${CXX:-} ]]; then
  MSYS2_ARG_CONV_EXCL='*' cl.exe /nologo /EHsc /std:c++17 /W4 /WX "/I$inc" /Fo.build/model.obj /Fe.build/model.exe Tests/model.cpp
  .build/model.exe
else
  "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$inc" Tests/model.cpp -o .build/model
  .build/model
fi
