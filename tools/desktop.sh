#!/usr/bin/env bash
# Keep the X server alive while the last client disconnects and reconnects.
set -euo pipefail
cd "$(dirname "$0")/.."
clang -std=c11 -Wall -Wextra -Werror -fsyntax-only desktop/glx.c
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x800x24 -noreset' \
    python3 tools/desktop.py --only play
