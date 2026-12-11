#!/bin/bash
set -eu
cd "$(dirname "$0")"
export UE_ROOT="${UE_ROOT:-$HOME/UnrealEngine-5.9.0}"
Tools/build.sh
exec "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/OtterRush.uproject" "$@"
