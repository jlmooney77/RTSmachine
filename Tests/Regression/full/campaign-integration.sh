set -euo pipefail
export RTS_TEST_PORT=${RTS_TEST_PORT:-17886}
"${RTS_PYTHON:-python}" -B Tests/Regression/packaged.py editor-chain
