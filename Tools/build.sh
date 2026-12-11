#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
UE_ROOT="${UE_ROOT:-$HOME/UnrealEngine-5.9.0}"
exec "$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" OtterRushEditor Mac Development -Project="$PWD/OtterRush.uproject" -NoHotReloadFromIDE "$@"
