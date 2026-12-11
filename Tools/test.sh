#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved
c++ -std=c++20 -O2 -Wall -Wextra -Werror -ISource/OtterRush Source/OtterRush/Match.cpp Tests/MatchTests.cpp -o Saved/match-tests
Saved/match-tests
