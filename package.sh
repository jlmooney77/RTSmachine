#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${UE_ROOT:?Set UE_ROOT to the UE 5.9 installation containing Engine}"
export RTS_ARCHIVE="${RTS_ARCHIVE:-$PWD/.out/Packages}"
case "$OSTYPE" in
  msys*|cygwin*)
    UE_ROOT=$(cygpath -aw "$UE_ROOT")
    RTS_ARCHIVE=$(cygpath -aw "$RTS_ARCHIVE")
    MSYS2_ARG_CONV_EXCL='*' exec cmd.exe /d /c package.cmd ;;
  darwin*) platform=Mac ;;
  linux*) platform=Linux ;;
  *) echo "Unsupported host: $OSTYPE" >&2; exit 2 ;;
esac
[[ $RTS_ARCHIVE = /* ]] || RTS_ARCHIVE="$PWD/$RTS_ARCHIVE"
bash "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  "-project=$PWD/RTSmachine.uproject" -noP4 "-platform=$platform" -clientconfig=Development \
  -unattended -utf8output -build -cook -map=/Engine/Maps/Entry -stage -pak -archive \
  "-stagingdirectory=$PWD/Saved/StagedBuilds" "-archivedirectory=$RTS_ARCHIVE"
if [[ $platform == Mac ]]; then
  stage="$PWD/Saved/StagedBuilds/Mac"
  app="$RTS_ARCHIVE/Mac/RTSmachine.app"
  [[ -d "$app" && -d "$stage/RTSmachine/Content/Paks" && -d "$stage/Engine" ]] || {
    echo 'Missing staged Mac app or cooked content' >&2
    exit 1
  }
  # UAT archives the app but can retain old embedded data from an earlier build.
  # Assemble a fresh bundle from the current staging directory before signing it.
  tmp=$(mktemp -d "$RTS_ARCHIVE/.mac-package.XXXXXX")
  cleanup_mac_package() {
    if [[ -d "$tmp/previous.app" && ! -e "$app" ]]; then
      if ! mv "$tmp/previous.app" "$app"; then
        echo "Previous app retained at $tmp/previous.app" >&2
        return
      fi
    fi
    rm -rf "$tmp"
  }
  trap cleanup_mac_package EXIT
  ditto "$app" "$tmp/RTSmachine.app"
  bundle="$tmp/RTSmachine.app"
  rm -rf "$bundle/Contents/UE"
  mkdir -p "$bundle/Contents/UE"
  for item in RTSmachine Engine UECommandLine.txt; do
    ditto "$stage/$item" "$bundle/Contents/UE/$item"
  done
  if [[ -f "$stage/NOTICES.txt" ]]; then ditto "$stage/NOTICES.txt" "$bundle/Contents/UE/NOTICES.txt"; fi
  codesign --force --sign - --preserve-metadata=entitlements "$bundle"
  mv "$app" "$tmp/previous.app"
  if ! mv "$bundle" "$app"; then
    mv "$tmp/previous.app" "$app"
    exit 1
  fi
  rm -rf "$tmp"
  trap - EXIT
fi
exec "${RTS_PYTHON:-python3}" -B Tests/Regression/desktop.py archive
