#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
blood build scenecli.main -o build/scenecli
blood build studio.main -o build/studio
blood build workshop.main -o build/workshop
blood build play.smoke.main -o build/desktop-smoke
tmp="$(mktemp -d)"
trap 'rm -f "$tmp"/{native,headless,roundtrip,invalid}.scene; rmdir "$tmp"' EXIT
for pair in examples/arena/hall.scene,-71 examples/checkpoints/river.scene,-319 editor/preview.scene,-114; do
    scene="${pair%,*}"
    x="${pair#*,}"
    LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x800x24 -noreset' \
        timeout 30 ./build/studio "$scene" --smoke "$tmp/native.scene"
    z=0
    vx=0
    if [[ "$scene" == editor/preview.scene ]]; then z=34; vx=2; fi
    count="$(awk 'END { print NR - 1 }' "$scene")"
    ./build/scenecli "$scene" set 1 "$x" "$z" "$vx" undo redo step \
        parent 1 -1 add 1 Node1 delete "$count" > "$tmp/headless.scene"
    cmp "$tmp/native.scene" "$tmp/headless.scene"
    ./build/scenecli "$tmp/native.scene" > "$tmp/roundtrip.scene"
    cmp "$tmp/native.scene" "$tmp/roundtrip.scene"
    if [[ "$scene" != editor/preview.scene ]]; then
        ./build/desktop-smoke "$tmp/native.scene"
        LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x800x24 -noreset' \
            timeout 30 ./build/workshop "$tmp/native.scene" --smoke
        cmp "$tmp/native.scene" "$tmp/headless.scene"
        echo "$scene: previewed unsaved edits, returned and restored editor history"
    fi
    if ./build/scenecli "$scene" set 1 500 0 0 > "$tmp/invalid.scene"; then exit 1; fi
    test ! -s "$tmp/invalid.scene"
    if ./build/scenecli "$scene" step add 0 Test delete 0 > "$tmp/invalid.scene"; then exit 1; fi
    test ! -s "$tmp/invalid.scene"
    if ./build/scenecli "$scene" parent 1 1 > "$tmp/invalid.scene"; then exit 1; fi
    test ! -s "$tmp/invalid.scene"
    echo "$scene: matching inspector and headless edits and reload"
done
