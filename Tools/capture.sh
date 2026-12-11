#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved/BuildLogs
CHECK_W=2560 CHECK_H=1440 Tools/check.sh -ReefFilm -CleanFilm -NoSound > Saved/BuildLogs/capture.log 2>&1
grep -F 'Film complete | 2340 frames' Saved/BuildLogs/capture.log
test "$(stat -f%z Saved/Rush.bgra)" = 34504704000
test "$(stat -f%z Saved/Rush.pcm)" = 7488000
