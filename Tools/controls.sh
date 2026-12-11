#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
Tools/check.sh -ReefControls -nosound > Saved/Controls.log 2>&1
grep 'LogTemp: Display: ReefControls' Saved/Controls.log
grep -q 'ReefControls done | 0 failures' Saved/Controls.log
Tools/check.sh -ReefLocal -nosound > Saved/LocalControls.log 2>&1
grep 'LogTemp: Display: ReefLocal' Saved/LocalControls.log
grep -q 'ReefLocal done | 0 failures' Saved/LocalControls.log
