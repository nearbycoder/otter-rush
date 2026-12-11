#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p docs/images docs/media Saved
for pair in '17.73 Block' '20.27 Smash'; do
  read -r offset label <<< "$pair"
  ffmpeg -v error -ss "$offset" -i Media/Otter-Rush-Trailer.mp4 -frames:v 1 -vf scale=1920:-2 -y "Saved/$label.png"
  cwebp -quiet -q 90 "Saved/$label.png" -o "docs/images/$label.webp"
done
ffmpeg -loglevel error -xerror -i Media/Otter-Rush-Trailer.mp4 -vf scale=1920:1080 -c:v libx264 -preset medium -crf 21 -maxrate 7900k -bufsize 10000k -g 90 -movflags +faststart -c:a aac -b:a 160k -y docs/media/trailer.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames,channels,duration -of compact docs/media/trailer.mp4
