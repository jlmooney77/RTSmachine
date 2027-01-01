#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
exec python -I -B Tests/Regression/windows_firewall.py "$@"
