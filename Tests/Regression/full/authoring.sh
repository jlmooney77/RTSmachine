#!/usr/bin/env bash
# Exercise the same Slate widget used by the workspace with a real renderer.
set -euo pipefail
source Tests/Regression/ue.sh
run_editor -RenderOffscreen ${RTS_RENDER_API:-} -RTSRenderPreviews \
  "-ExecCmds=Automation RunTests RTS.Foundation.Authoring+RTS.Foundation.EditorTools" \
  "-TestExit=Automation Test Queue Empty" -seconds=180
for name in Authoring EditorTools; do
  grep -F "Result={Success} Name={$name} Path={RTS.Foundation.$name}" "$RTS_CASE_DIR/output.txt"
done
for name in PatrolWide RidgeContrast HighRidge Glacier ScoutMotion Sparks LatchAudio Arena Showcase Pass; do
  test -s "$RTS_CASE_DIR/Saved/Authoring/$name.png"
done
