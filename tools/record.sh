#!/usr/bin/env bash
# record.sh -- capture the running poem as doc/poem.gif
#
# VHS records terminal sessions through ttyd, so it cannot see an OpenGL
# window; tools/source.tape is the VHS half of this project and records the
# source instead. This script grabs the real window: ask the compositor where
# it is, take a burst of frames with grim, crop to 16:9 and assemble with
# ffmpeg at the rate the burst actually achieved, so playback is real time.
#
# Needs: hyprland (for the window rectangle), grim, ffmpeg, python3.

cd "$(dirname "$0")/.." || exit 1

OUT=${OUT:-doc/poem.gif}
FRAMES=${FRAMES:-120}
GIF_W=${GIF_W:-640}
WARMUP=${WARMUP:-3}

TMP=$(mktemp -d)
PID=""
cleanup() { [ -n "$PID" ] && kill "$PID" 2>/dev/null; rm -rf "$TMP"; }
trap cleanup EXIT

make --no-print-directory addiction || exit 1

pkill -x addiction 2>/dev/null
sleep 0.5

./addiction &
PID=$!
sleep "$WARMUP"

# Where did the compositor put it? (read-only query, no dispatching)
GEOM=$(hyprctl clients -j | python3 -c '
import json, sys
for c in json.load(sys.stdin):
    if c["title"] == "ADDICTION":
        print(*c["at"], *c["size"])
        break
')
if [ -z "$GEOM" ]; then
    echo "could not find the ADDICTION window" >&2
    exit 1
fi
read -r X Y W H <<<"$GEOM"
echo "capturing ${FRAMES} frames of ${W}x${H} at ${X},${Y}"

START=$(date +%s.%N)
for i in $(seq 1 "$FRAMES"); do
    grim -g "$X,$Y ${W}x${H}" "$TMP/$(printf '%04d' "$i").png" || exit 1
done
END=$(date +%s.%N)

kill "$PID" 2>/dev/null
PID=""

FPS=$(python3 -c "print(round($FRAMES/($END-$START), 2))")
echo "captured at ${FPS} fps"

# Centre-crop to 16:9 whichever way the window was tiled, then palettise.
ffmpeg -loglevel error -y -framerate "$FPS" -i "$TMP/%04d.png" -vf "\
crop='min(iw,ih*16/9)':'min(ih,iw*9/16)',\
scale=${GIF_W}:-2:flags=lanczos,\
split[a][b];[a]palettegen=max_colors=160[p];[b][p]paletteuse=dither=bayer:bayer_scale=3" \
    -loop 0 "$OUT" || exit 1

echo "wrote $OUT ($(du -h "$OUT" | cut -f1))"
