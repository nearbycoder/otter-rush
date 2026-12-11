#!/bin/bash
# Opens this project directly in Unreal's game window. Pass -Kickoff to skip the menu.
set -eu
cd "$(dirname "$0")"
if [[ -z "${UE_ROOT:-}" ]]; then
  for engine in "$HOME/UnrealEngine-5.9.0" "/Users/Shared/Epic Games/UE_5.9" "$HOME/UnrealEngine"; do
    if [[ -x "$engine/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ]]; then
      export UE_ROOT="$engine"
      break
    fi
  done
fi
if [[ -z "${UE_ROOT:-}" ]]; then
  echo "Set UE_ROOT to an Unreal Engine 5.9 installation before opening Otter Rush."
  exit 1
fi
bin="$UE_ROOT/Engine/Binaries/Mac"
editor="$bin/UnrealEditor.app/Contents/MacOS/UnrealEditor"
modules=Binaries/Mac/UnrealEditor.modules
game=Binaries/Mac/libUnrealEditor-OtterRush.dylib
bake=Binaries/Mac/libUnrealEditor-ReefBake.dylib
build_id() { /usr/bin/plutil -extract BuildId raw -o - "$1" 2>/dev/null || true; }
if [[ ! -s "$game" || ! -s "$bake" || ! -s "$modules" || "$(build_id "$modules")" != "$(build_id "$bin/UnrealEditor.modules")" || OtterRush.uproject -nt "$game" ]] || \
   [[ -n "$(find Source -type f -newer "$game" -print -quit 2>/dev/null)" ]]; then
  echo "Building Otter Rush for Unreal Engine 5.9…"
  Tools/build.sh
fi
exec "$editor" "$PWD/OtterRush.uproject" -game -nosplash -NoScreenMessages "$@"
