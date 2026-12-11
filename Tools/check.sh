#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
UE_ROOT="${UE_ROOT:-$HOME/UnrealEngine-5.9.0}"
mkdir -p Saved/Checks
exec "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/OtterRush.uproject" -game -GameUserSettingsINI="$PWD/Saved/Checks/Settings.ini" -windowed -ResX="${CHECK_W:-1440}" -ResY="${CHECK_H:-810}" -ForceRes -RenderOffscreen -Unattended -NoSplash -NoScreenMessages -stdout -FullStdOutLogOutput -ReefCheck "$@"
