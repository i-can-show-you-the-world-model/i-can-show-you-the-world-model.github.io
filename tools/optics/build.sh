#!/bin/sh
# Usage: sh tools/optics/build.sh /path/to/mujoco_menagerie/franka_emika_panda
set -eu
model=${1:?Provide the path to the Franka Emika Panda model}
site=$(cd "$(dirname "$0")/../.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
node "$site/tools/optics/prepare.mjs" "$model" "$tmp"
c++ -std=c++17 -O3 "$site/tools/optics/render.cpp" -o "$tmp/render"
# Render once with a single CPU thread, then encode the mobile version from the same movie.
"$tmp/render" "$tmp" 144 1100 850 | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 1100x850 -framerate 24 -i - \
  -vf scale=960:742:flags=lanczos -c:v libx264 -threads 2 -preset slow -crf 24 -pix_fmt yuv420p -movflags +faststart "$tmp/volley-desktop.mp4"
ffmpeg -loglevel error -y -i "$tmp/volley-desktop.mp4" -vf scale=480:372:flags=lanczos -c:v libx264 -threads 2 -preset slow -crf 24 \
  -pix_fmt yuv420p -movflags +faststart "$tmp/volley-mobile.mp4"
frame_count=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$tmp/volley-desktop.mp4")
[ "$frame_count" = 144 ] || { echo "Incomplete hero render" >&2; exit 1; }
for pair in 'desktop poster' 'mobile mobile-poster'; do
  set -- $pair
  ffmpeg -loglevel error -y -i "$tmp/volley-$1.mp4" -frames:v 1 -c:v libwebp -quality 84 "$tmp/volley-$2.webp"
done
cp "$tmp"/*.mp4 "$tmp"/*.webp "$site/assets/"
