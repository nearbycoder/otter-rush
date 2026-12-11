#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
UE_ROOT="${UE_ROOT:-$HOME/UnrealEngine-5.9.0}"
mkdir -p Saved
args=(-NoSound)
case "${1:-}" in
  --regenerate) blender -b --factory-startup --python-exit-code 1 -P Art/wordmark.py
                blender -b --factory-startup --python-exit-code 1 -P Art/reef.py ;;
  --logo) blender -b --factory-startup --python-exit-code 1 -P Art/wordmark.py
          args+=(-LogoOnly) ;;
  --shaders) args+=(-ShadersOnly) ;;
  *) blender -b Art/Wordmark.blend -o "$PWD/Saved/Wordmark" -f 1
     mv Saved/Wordmark0001.png Saved/Wordmark.png
     blender -b Art/Glasswater.blend --python-exit-code 1 -P Art/export.py ;;
esac
exec "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/OtterRush.uproject" -run=ReefBake -nullrhi -unattended -nosplash -noaudio -stdout -FullStdOutLogOutput "${args[@]}"
