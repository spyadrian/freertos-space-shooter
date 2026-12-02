#!/usr/bin/env bash
# Record a simulated game (both players are bots) and turn it into a GIF.
#
#   ./make_demo_gif.sh [out.gif]
#   environment: SEED (1), START_MS (0), DURATION_MS (30000), FPS (20)
set -euo pipefail

out=$(realpath -m "${1:-demo.gif}")
seed=${SEED:-1}
start_ms=${START_MS:-0}
duration_ms=${DURATION_MS:-30000}
fps=${FPS:-20}

cd "$(dirname "$0")"
make -s build/sim

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

./build/sim demo --seed "$seed" --duration $((start_ms + duration_ms)) --fps "$fps" --video "$tmp/game.rgb"

ffmpeg -loglevel error -f rawvideo -pix_fmt rgb24 -s 240x344 -r "$fps" -i "$tmp/game.rgb" \
    -ss "$(awk "BEGIN { print $start_ms / 1000 }")" \
    -vf "split[a][b];[a]palettegen=max_colors=32:stats_mode=diff[p];[b][p]paletteuse=dither=none" \
    -loop 0 "$tmp/raw.gif"

if command -v gifsicle > /dev/null; then
    gifsicle -O3 "$tmp/raw.gif" -o "$out"
else
    cp "$tmp/raw.gif" "$out"
fi
echo "$out: $(du -h "$out" | cut -f1)"
