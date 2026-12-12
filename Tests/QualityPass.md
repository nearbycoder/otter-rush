# Otter Rush 0.5.0 playtest report

## Measurements

Headless Chrome on an Apple M5 Max using ANGLE Metal. The before and after runs each sampled 120 rendered frames after kickoff at 1280 × 720, touch emulation on, with the 1080p ceiling, full render scale and full crowd. The reference build was b5bb424. The new build used High. Four-player testing used simulated standard gamepads. Both runs reached the browser's 60 Hz cadence.

| Median per frame | Solo before | Solo after | Four before | Four after |
|---|---:|---:|---:|---:|
| WebGL draws | 55 | 42 | 200 | 150 |
| Submitted triangles | 524,840 | 458,932 | 1,978,104 | 1,595,088 |
| Dynamic buffer uploads in bytes | 45,600 | 3,572 | 45,600 | 3,392 |
| Frame interval in ms | 16.7 | 16.7 | 16.7 | 16.7 |
| 95th percentile interval in ms | 16.8 | 16.8 | 16.7 | 16.8 |

These are renderer workload and frame delivery measurements. They do not measure GPU execution time, input latency or peak uncapped FPS. Bot paths, culling and particles vary between matches. Browser timing results do not establish native performance or performance on other computers.

## Twenty rounds

| Round | Change | Playtest or check |
|---|---|---|
| 1 | Cache split layout and update shared transforms once | Started one to four views, changed teams, disconnected and replaced pads, then returned to solo. |
| 2 | Reuse spray objects and upload active instances only | Repeated solo and four-view kickoff samples. Both retained 60 Hz presentation. |
| 3 | Build alternate indices for distant meshes | Ran a solo kickoff, dive, breach, dash, overhead view, pause, rotation and simultaneous touch movement and dash. |
| 4 | Cull and batch seating and rails by team | Measured 152 median four-view draws in the intermediate build. |
| 5 | Distribute crowd reductions across all sections and cap spray | Loaded the stadium with the full crowd and checked title rendering. A follow-up visual check at zero, half and full density showed glare on exposed risers. The final build uses matte seating and protects the edges of open surfaces. |
| 6 | Add frame pacing and adaptive resolution with a recovery delay | Tested five simulated refresh rates, 1080p, 1440p and 4K drawing buffers and the shared match tests. |
| 7 | Integrate the graphics and audio dialog into the match loop | Set a fixed limit through the new menu and ran solo and four-view samples. |
| 8 | Save custom slider values and add separate audio channels | Reloaded the page, checked all three mix values, canceled defaults, then measured 30.1 FPS at the 30 limit and restored full scale while paused. |
| 9 | Route gamepad input to the dialog while the game is paused | Used D-pad, bumpers, A, B and Menu across tabs, presets and four-player pause. Performance rendered at 896 × 504 in a 1280 × 720 window. |
| 10 | Show the target buffer and fit short touch screens | Adjusted the render slider at five sizes from 320 × 568 to 3840 × 2160. Applied all fixed limits without resuming. |
| 11 | Add native quality controls, audio levels and reusable particle batches | Built the Unreal module, fixed a compiler-detected name collision and exercised the new code through the native test runs. |
| 12 | Add the native panel and a shared settings screen during split play | Tested touch dragging, D-pad presets, timed display rollback, cancel, restoring 3,008 fans and reopening both views without advancing the clock. |
| 13 | Reuse simulation views and controller button arrays | Replayed the WebAssembly suite and controller join, versus, rejoin, bot takeover and return-to-solo cases. |
| 14 | Switch detail for a whole swimmer together with a distance dead band | Played a rendered solo game through a 0–5 result with movement, jump, dash, block input, camera switches and diving. Started the rematch. |
| 15 | Validate native preferences and restore invalid fields safely | Fixed registration of the isolated writable test file. Verified save, flush, disk reload and bad settings. All 29 solo and 26 local checks passed. The scripted dome traversal returned to the water. |
| 16 | Keep the pause roster current during settings edits | Tested damaged and blocked browser storage, a disconnect inside settings, a replacement gamepad and odd-sized resizing. |
| 17 | Isolate desktop smoke-test preferences | Packaged and launched the offline Apple silicon app. Verified apply, cancel, defaults, camera, local settings, controller replacement and all player counts. |
| 18 | Handle sustained overload and monitor density changes | Injected a slow animation callback during gameplay. Auto scaled from 1280 × 720 to 1120 × 630 and recovered to 1280 × 720. |
| 19 | Skip unchanged sector uploads and limit changed ranges | Four simultaneous underwater views at 4K, then mixed cameras at 1440p and an odd-sized window. Both fixed-size 60-frame samples averaged 60 FPS. |
| 20 | Count wall time in the FPS display and check reduced mesh indices | Verified 26 reduced meshes, ran the final benchmark above, and completed 150 seeded C++ matches in both optimized and ASan/UBSan builds. |

## Reproduce

Use a machine with Chrome, Node and the Web toolchain. The harness intercepts requests for the local test origin and serves the checked-in game files through Playwright. Set `CHROME` to the browser executable outside the default macOS installation.

```sh
npm --prefix Web ci
npm --prefix Web run build
npm --prefix Web test
npm install --prefix Saved/WebQA --no-save playwright-core@1.66.0
export NODE_PATH="$PWD/Saved/WebQA/node_modules"
for test in bench settings pad mobile recovery match adaptive 4k
do
  node Tests/quality.cjs "$test" || exit 1
done
Tools/test.sh
```

For native tests on the configured Unreal Mac, run `Tools/build.sh`, `Tools/controls.sh` and `Tools/check.sh -ReefRide -nosound`. For the offline shell run `npm --prefix Desktop ci` and `npm --prefix Desktop run package`. The browser automation drives real rendered matches using synthesized inputs. Physical controllers, phone hardware and subjective audio balance remain manual checks.
