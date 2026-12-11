#!/bin/bash
# Three 60 Hz timelines share the same cut list for gameplay, titles and audio.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ "${1:-}" != --mix-only ]]; then Tools/capture.sh; fi
mkdir -p Media
if [[ ! -d Tools/node_modules/@napi-rs/canvas ]]; then npm ci --prefix Tools --no-audit --no-fund; fi
python3 Tools/score.py
node Tools/edit.cjs | ffmpeg -hide_banner -loglevel warning -y -f rawvideo -pixel_format rgba -video_size 2560x1440 -framerate 60 -i - \
  -i Saved/TrailerMix.wav -vf "scale=out_color_matrix=bt709,format=yuv420p,fade=in:d=0.07,fade=out:st=29.63:d=0.37" \
  -af "volume=-2dB" -c:v libx264 -threads 12 -preset fast -crf 15 -maxrate 22M -bufsize 29M \
  -colorspace bt709 -color_primaries bt709 -color_trc bt709 -g 90 -movflags +faststart \
  -metadata title="Otter Rush | Own the Dome" -c:a aac -b:a 256k Saved/NewTrailer.mp4
mv Saved/NewTrailer.mp4 Media/Otter-Rush-Trailer.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames,channels,duration -of compact Media/Otter-Rush-Trailer.mp4
