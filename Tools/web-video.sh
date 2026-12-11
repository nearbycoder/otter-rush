#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p docs/images docs/media Saved
# Each muted highlight can stream separately from the full, narrated trailer.
for pair in '16 3 Block 17.59' '19 3 Smash 20.04' '22 6 Over 24.89' '2 3.7 Dive 2.97' '12 2 Live 12.41'; do
  read -r at duration label frame <<< "$pair"
  raw=(-f rawvideo -pixel_format bgra -video_size 2560x1440 -framerate 60)
  ffmpeg -v error "${raw[@]}" -ss "$frame" -i Saved/Rush.bgra -frames:v 1 -vf scale=1920:-2 -y "Saved/$label.png"
  cwebp -quiet -q 90 "Saved/$label.png" -o "docs/images/$label.webp"
  if [[ "$label" != Live ]]; then
    ffmpeg -loglevel error "${raw[@]}" -ss "$at" -i Saved/Rush.bgra -t "$duration" -vf 'scale=1280:720,format=yuv420p' -an -c:v libx264 -crf 21 -maxrate 4900k -bufsize 6400k -g 60 -movflags +faststart -y "docs/media/$label.mp4"
  fi
done
ffmpeg -loglevel error -xerror -i Media/Otter-Rush-Trailer.mp4 -vf scale=1920:1080 -c:v libx264 -preset medium -crf 19 -maxrate 9M -bufsize 12000k -g 90 -movflags +faststart -c:a aac -b:a 192k -y docs/media/trailer.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames,channels,duration -of compact docs/media/trailer.mp4
