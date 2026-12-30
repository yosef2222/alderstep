#!/usr/bin/env bash
# Linux integration checks. Keep the larger scale probe opt-in.
set -euo pipefail
cd "$(dirname "$0")/.."
export BLOOD_TOOLCHAIN_AUTO=0
export LIBGL_ALWAYS_SOFTWARE=1
blood --version
blood lint
scratch="$(mktemp -d)"
trap 'rm -rf -- "$scratch/engine"; rmdir "$scratch"' EXIT
cp -R engine "$scratch/"
(cd "$scratch/engine" && blood check && blood test --engine native)
blood test --engine vm
blood test --engine native --release
python3 tools/check.py --native
python3 tools/network.py
bash tools/desktop.sh
bash tools/editor.sh
xvfb-run -a -s '-screen 0 1280x800x24 -noreset' python3 tools/live.py --check
python3 tools/browser.py --check
git diff --check
