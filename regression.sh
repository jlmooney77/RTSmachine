#!/usr/bin/env bash
# Run from any directory. Each stage gets its own shell, log and exit status.
set -euo pipefail
cd "$(dirname "$0")"
suite=quick
build=1
list=0
for arg in "$@"; do
  case "$arg" in
    portable|quick|full) suite=$arg ;;
    --skip-build) build=0 ;;
    --list) list=1 ;;
    -h|--help) echo "Usage: bash regression.sh [portable|quick|full] [--skip-build] [--list]"; exit 0 ;;
    *) echo "Unknown option: $arg" >&2; exit 2 ;;
  esac
done

shopt -s nullglob
stages=(portable)
if [[ $suite != portable ]]; then
  if ((build)); then stages+=(build); fi
  stages+=(Tests/Regression/quick/*.sh)
fi
if [[ $suite == full ]]; then stages+=(Tests/Regression/full/*.sh); fi
if ((list)); then printf '%s\n' "${stages[@]}"; exit 0; fi

if [[ $suite != portable ]]; then
  : "${UE_ROOT:?Set UE_ROOT to the UE installation containing Engine}"
  export UE_ROOT
  export RTS_EDITOR="$UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
  [[ -f "$RTS_EDITOR" ]] || { echo "Missing $RTS_EDITOR" >&2; exit 2; }
  RTS_PROJECT=$(cygpath -am RTSmachine.uproject)
  export RTS_PROJECT
fi
mkdir -p Saved/Regression
out=$(mktemp -d "Saved/Regression/$(date +%Y%m%d-%H%M%S)-XXXXXX")
echo "Regression results: $out"
printf 'result\tseconds\tstage\tlog\n' > "$out/results.tsv"
{
  echo "Suite $suite"
  git rev-parse HEAD || true
  git status --short || true
  echo "UE_ROOT=${UE_ROOT:-unset}"
} > "$out/context.txt"

run_stage() {
  case "$1" in
    portable) bash check.sh ;;
    build)
      export RTS_BUILD_BATCH
      RTS_BUILD_BATCH=$(cygpath -aw "$UE_ROOT/Engine/Build/BatchFiles/Build.bat")
      MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c Tests\\Regression\\build.cmd ;;
    *) bash -euo pipefail "$1" ;;
  esac
}

failed=0
blocked=0
for stage in "${stages[@]}"; do
  label=${stage#Tests/Regression/}
  label=${label%.sh}
  label=${label//\//-}
  export RTS_CASE_DIR="$PWD/$out/$label"
  mkdir -p "$RTS_CASE_DIR"
  start=$SECONDS
  echo "Running $label"
  if ((blocked)); then
    result=SKIP
    echo 'Editor build failed' > "$out/$label.log"
  elif run_stage "$stage" > "$out/$label.log" 2>&1; then
    result=PASS
  else
    result=FAIL
    failed=$((failed+1))
    tail -n 15 "$out/$label.log" >&2
    if [[ $stage == build ]]; then blocked=1; fi
  fi
  elapsed=$((SECONDS-start))
  printf '%s\t%d\t%s\t%s.log\n' "$result" "$elapsed" "$label" "$label" | tee -a "$out/results.tsv"
done
echo "Failures: $failed. Report: $out/results.tsv"
exit "$((failed!=0))"
