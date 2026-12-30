#!/usr/bin/env bash
# Keep the X server alive while the last client disconnects and reconnects.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
clang -std=c11 -Wall -Wextra -Werror -fsyntax-only desktop/glx.c
blood build play.main -o build/alderstep
blood build play.smoke.main -o build/desktop-smoke
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x800x24 -noreset' \
    timeout 30 ./build/desktop-smoke
echo "Desktop passed depth, resize, both scenes, close and reopen"
