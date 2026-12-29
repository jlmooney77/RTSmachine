#!/usr/bin/env bash
set -euo pipefail
export RTS_TEST_PORT="${RTS_TEST_PORT:-17875}"
RTS_CASE_DIR="$RTS_CASE_DIR/fog" bash Tests/Regression/full/sessions.sh reconnect
RTS_CASE_DIR="$RTS_CASE_DIR/mission" bash Tests/Regression/full/sessions.sh TwinBases
