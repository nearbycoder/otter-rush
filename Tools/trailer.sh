#!/bin/bash
# With --mix-only reuse the raw gameplay from a completed capture.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ "${1:-}" != --mix-only ]]; then Tools/capture.sh; fi
mkdir -p Media
python3 Tools/score.py
ffmpeg -hide_banner -loglevel warning -y -f rawvideo -pixel_format bgra -video_size 2560x1440 -framerate 60 -i Saved/Rush.bgra \
  -i Saved/TrailerMix.wav -vf "scale=out_color_matrix=bt709,format=yuv420p,fade=in:d=0.23,fade=out:st=38.37:d=0.63" \
  -af "volume=-2dB" -c:v libx264 -threads 12 -preset fast -crf 16 -maxrate 19M -bufsize 30M \
  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -g 120 -movflags +faststart \
  -metadata title="Otter Rush | Glasswater Cup" -c:a aac -b:a 256k Saved/NewTrailer.mp4
mv Saved/NewTrailer.mp4 Media/Otter-Rush-Trailer.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames,channels,duration -of compact Media/Otter-Rush-Trailer.mp4
