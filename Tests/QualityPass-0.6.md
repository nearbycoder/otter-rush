# Otter Rush 0.6.0 · Quality and performance

This is the second 20-round pass. [The first pass](QualityPass.md) covers 0.5.0. Each row below pairs a change with the playtest or check used to evaluate it.

## Rendering measurements

Headless Chrome on an Apple M5 Max using ANGLE Metal, seed 6531, High detail and the full crowd. Both builds averaged 60 FPS in these short samples. At 720p the four-player kickoff held at 150 median draw calls and a 16.7 ms 95th-percentile frame interval. The improvement here is less geometry submitted to the GPU. The tests did not establish a higher frame rate.

| Scene | 0.5.0 median triangles per frame | 0.6.0 median triangles per frame | Reduction |
| --- | ---: | ---: | ---: |
| Solo kickoff, 1280 × 720 | 465,344 | 371,236 | 20.2% |
| Four-player kickoff, 1280 × 720 | 1,592,952 | 1,227,706 | 22.9% |
| Four surface views, 3840 × 2160 | 1,712,124 | 1,462,782 | 14.6% |
| Four simultaneous dives, 3840 × 2160 | 2,006,144 | 1,527,918 | 23.8% |

The kickoff and surface measurements each cover 120 rendered frames after the live clock starts. The 720p test uses touch emulation with a 1080p ceiling. The 4K test uses a fixed 3840 × 2160 drawing buffer and desktop input. The harness counts WebGL triangle submissions including instances. Frame intervals come from animation timestamps on rendered frames, not a GPU timer.

A dive lasts at most 1.45 seconds. The earlier long test included automatic resurfacing. The new dive test waits 310 ms after all four dive badges appear, then samples 24 frames and rejects a window if any player surfaces. The table uses the median of three window medians. The old build recorded 1,949,308, 2,006,144 and 2,029,890 triangles per frame. The new build recorded 1,406,988, 1,527,918 and 1,557,806. Timing and scene visibility vary slightly between runs.

## Changes and checks

| Round | Improvement | Playtest or verification |
| --- | --- | --- |
| 1 | Replaced the displaced duplicate water mesh under the pool with a two-triangle bed in WebGL. | Repeated four simultaneous dives at 3840 × 2160. Removed 57,866 triangles per submerged view from the bed alone. |
| 2 | Updated only the moving actors' world transforms and rendered the sky after opaque geometry. | Played through kickoff, dive, surge, dash, camera change and touch controls. Checked the underwater capture. |
| 3 | Gave the bed a cheaper shader path with moving light patterns, field markings and depth shading. | Rebuilt both Unreal materials and checked the underwater ball, markings and waterline in Chrome. |
| 4 | Skipped distant swimmer wake and reflection work in the shared water shader. | Tested four players at 4K, mixed views at 1440p, then 1261 × 719 with an odd split. |
| 5 | Selected stadium and distant scenery detail by projected size, with separate thresholds for switching in and out. | Repeated the 120-frame solo and four-camera kickoffs with the full crowd enabled. |
| 6 | Prepared the underwater shader variants during loading. | The 0.5.0 shader count went from 18 to 22 on the first dive. The new game stayed at 22 through kickoff, the dive and a camera switch. |
| 7 | Paused the browser match on graphics loss and rebuilt the crowd texture and views on recovery. | Forced WebGL context loss and restoration during a two-player game. Verified the clock, both views and player two's overhead camera. |
| 8 | Cleared stale countdown and celebration taps while retaining the final 120 ms of kickoff buffering. | Tested solo dash and block and a second player's block. Early taps expired and new live taps worked. |
| 9 | Buffered a human block up to 90 ms before recharge. | Tested taps 75 and 190 ms early for each seat, timed saves, and the WebAssembly implementation. |
| 10 | Preserved partial stick direction at dome exit and eased camera roll. | Tested a held 36% input, a deliberate turn, the dome traversal and browser camera controls. |
| 11 | Hid the bed from surface cameras and the glass roof from overhead cameras in Unreal. Applied motion settings to split-screen shake. | Asserted visibility on separate surface, overhead and submerged views in the same native match. |
| 12 | Added local power shot, block and air smash feedback in the browser. | Steered player one into a timed power shot. Checked only that pane received the cue and that it expired. |
| 13 | Gave each native swimmer an independent action cue. | Injected a player three block during local play and checked player one's cue stayed empty. |
| 14 | Changed the dash meter into a dive charge meter with a release prompt. | Held dive, checked the 0.38-second threshold, released and spent the Surge. Checked all four meters and rebuilt Unreal. |
| 15 | Kept the remaining player's camera when a bot replaces the first controller in Unreal. | Disconnected player one in versus mode. Player two continued on Coral in a full-screen overhead view. |
| 16 | Reused the native mixer buffer and water parameter names, moved volume calculations out of the sample loop and skipped muted cues. | Ran the Unreal 4K scripted goal and results sequence with eight songs and 32 calls loaded. Replayed the full dome crossing and landing. |
| 17 | Canceled superseded music requests, retried interrupted songs and cleaned up outgoing loop nodes. | Interrupted one track, skipped to another, simulated a network failure and verified one retry and one outgoing loop ending. |
| 18 | Added a rolling 95th-percentile frame interval to browser and offline performance stats. | Tested outliers and history rollover. At the 30 FPS cap the display reported 30 FPS and 33.5 ms before and after pausing. |
| 19 | Sized underwater ball rings by camera-space depth, stabilized arrows behind the camera and skipped hidden player projections. | Checked four mixed cameras after a dive and validated marker centers through landscape, portrait and odd-size changes. |
| 20 | Refreshed lobby and pause labels only when seat occupancy or screen state changed. | Compared 90 idle DOM mutations in 30 frames with zero after the change. Exercised all player counts, teammate and versus play, reconnect and bot takeover. |

## Additional checks

The shared C++ match suite completed 150 seeded games across three difficulties. A second run under AddressSanitizer and UndefinedBehaviorSanitizer produced no diagnostics. Three WebAssembly matches finished and all 26 reduced meshes passed index validation. Unreal passed 29 controller and 30 local-play checks. The scripted native 5–0 sequence sets up a final goal to test the results screen. It is separate from the seeded match tests.

Controller and touch input were simulated. These checks do not measure physical controller latency, phone thermals or sustained performance on other hardware.

## Reproduce

Run from the repository root. The Playwright harness serves files from disk by intercepting the test origin. Set `CHROME` to a different executable when needed.

```sh
Tools/test.sh
npm --prefix Web ci
npm --prefix Web run build
npm --prefix Web test
npm install --prefix Saved/WebQA --no-save playwright-core@1.66.0
export NODE_PATH="$PWD/Saved/WebQA/node_modules"
mkdir -p Saved/compare
git archive v0.5.0 docs/play docs/fonts docs/images | tar -x -C Saved/compare
for GAME_FILES in Saved/compare/docs docs
do
  export GAME_FILES
  node Tests/quality.cjs bench || exit 1
  node Tests/quality.cjs dives || exit 1
done
unset GAME_FILES
for test in warm context boundaries feedback meter audio pressure views roster settings pad mobile recovery adaptive 4k match
do
  node Tests/quality.cjs "$test" || exit 1
done
```

With the Unreal Mac toolchain installed, run `Tools/build.sh`, `Tools/controls.sh`, `CHECK_W=3840 CHECK_H=2160 Tools/check.sh` and `Tools/check.sh -ReefRide -nosound`. For an offline package and launch check, run `npm --prefix Desktop ci` and `npm --prefix Desktop run package`.
