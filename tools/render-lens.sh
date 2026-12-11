#!/bin/sh
# Run from any directory. Requires a C++17 compiler and FFmpeg with x264 and WebP.
set -eu
cd "$(dirname "$0")/.."
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
c++ -O3 -std=c++17 -pthread tools/render-lens.cpp -o "$stage/render"
"$stage/render" 1440 1032 144 > "$stage/frames.rgb"
for variant in desktop mobile; do
  if [ "$variant" = desktop ]; then
    width=960; height=688; quality=22; poster=lens-poster
  else
    width=480; height=344; quality=23; poster=lens-mobile-poster
  fi
  ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 1440x1032 -framerate 24 -i "$stage/frames.rgb" \
    -vf "scale=$width:$height:flags=lanczos" -pix_fmt yuv420p -c:v libx264 -preset slow -crf "$quality" \
    -an -movflags +faststart "$stage/lens-$variant.mp4"
  ffmpeg -loglevel error -y -i "$stage/lens-$variant.mp4" -frames:v 1 -c:v libwebp -quality 83 "$stage/$poster.webp"
done
cp "$stage"/*.mp4 "$stage"/*.webp assets/
