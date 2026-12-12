# Otter Rush

[Play in a browser](https://nearbycoder.github.io/otter-rush/play/) · [Desktop downloads](https://github.com/nearbycoder/otter-rush/releases/tag/v0.6.0) · [Watch the trailer](https://nearbycoder.github.io/otter-rush/) · [1440p video](Media/Otter-Rush-Trailer.mp4)

[![Otter Rush cover illustration](docs/images/cover.jpg)](https://nearbycoder.github.io/otter-rush/)

**2v2 aquatic soccer.** Play solo or share one computer with up to three friends. Bots fill all open spots. Attack the opposite color and protect your own net. The first team to score five wins. Otherwise, the leader after two minutes wins, with sudden death for a tie.

## Local play for 1–4 people

Choose **Local Play** or press **X** on the title screen. Press **A** on each gamepad to join. Press **Menu / Start** when your group is ready. Each person has a camera and **Y** switches just that view. Solo play also supports keyboard and mouse or touch.

| Players | Teams | Screen |
| --- | --- | --- |
| 1 | You and a bot against two bots | Full screen |
| 2 | Teammates against two bots, or press **Y** in the lobby for a bot on each side | Side by side |
| 3 | Two on Tide against one player and a bot on Coral | Two views above, one below |
| 4 | Two players per team | Four equal views |

Select Calm, Sport or Pro for the bots. Press **Menu / Start** to pause and **B** from pause to exit. If a controller disconnects, the match freezes. Press **A** on a replacement and **Menu / Start** to resume, or **X** on a remaining controller to let a bot take over. Both options keep the score and clock. Button names use the Xbox layout.

[![Four independent cameras during a local game](docs/images/Split.webp)](https://nearbycoder.github.io/otter-rush/play/)

## Play in a browser

Open [the arena](https://nearbycoder.github.io/otter-rush/play/) in a WebGL 2 browser, choose Calm, Sport or Pro, then select **Play solo**. The match runs locally. No account or voice service is needed. The first play loads the music and announcer. On phones, turn the screen sideways for the largest view of the field. If you switch tabs, play pauses automatically.

### Graphics and audio

Open **Settings** from the title or pause menu. Press **G** to pause directly into settings or **RB** in a menu. Use Tab and the arrow keys, a pointer, touch or the D-pad. **Apply** saves on this device. **Cancel** discards pending changes. **Defaults** restores the original values for review before applying.

- Start with **High** for full detail, **Balanced** for a lighter load or **Performance** for lower-powered devices. Fine-tune render scale, model detail, crowd density and water spray separately. The resolution limit applies before render scale. The score and controls stay at display resolution.
- Choose **Auto** to adapt to frame time, or use a fixed 1080p, 1440p or 4K limit. The arena renders up to the display's available pixels. Choose 30, 60 or 120 FPS, or leave presentation uncapped up to your refresh rate. Enable **Performance stats** to check FPS, render dimensions and the 95th-percentile frame interval in milliseconds. Higher frame intervals mean slower frames.
- The **Audio** tab controls music, announcer and sound effects. One mix applies to everyone on the same screen.

The [0.6.0 playtest report](Tests/QualityPass-0.6.md) covers 20 more rounds of testing. In four simultaneous 4K dives on an Apple M5 Max, the browser submitted 23.8% fewer triangles per frame than 0.5.0. Both versions averaged 60 FPS in the short comparison.

A separate 3,600-frame run of the public game averaged 59 FPS with four players sharing one 4K screen, with a 16.8 ms 95th-percentile frame interval. One short dive window dropped to 32 FPS while another load test ran. All three dive windows averaged 60 FPS on an isolated rerun. Start with **Auto** for split screen. If frame times stay high, try a 1440p limit or Balanced detail.

Press F for fullscreen where supported. Browsers can reserve Escape for leaving fullscreen, so P always pauses.

## Play offline

The [desktop preview](https://github.com/nearbycoder/otter-rush/releases/tag/v0.6.0) packages the WebGL edition and all eight songs in Electron. It shares the C++ match, camera, Blender models and material code with the Unreal project.

- **Mac** — choose Apple silicon or Intel, unzip and open Otter Rush.app.
- **Windows x64** — extract the full ZIP and run Otter Rush.exe in its folder.
- **Debian / Ubuntu x64** — install the DEB using the system package installer and open Otter Rush from Games.

The preview is unsigned on Windows. Mac downloads use an ad hoc signature and have not been notarized. If your system blocks a preview, you can use the browser version.

## Play on Mac

The native Unreal Engine project includes a local game launcher. The Mac development setup uses Unreal Engine 5.9.0, Xcode with the Metal toolchain, and an Apple silicon Mac. The Blender source is included. All game assets are already built.

1. Clone this repository or download the main branch and extract it.
2. Double-click **Play Otter Rush.command**. If the engine lives outside the launcher's search paths, launch from Terminal with the engine root set as shown below. The first run builds the project module and may take several minutes while Metal shaders compile.
3. Select **Solo 2v2** with Calm, Sport or Pro bots, or select **Local Play** with one to four controllers. Open **Settings** to adjust render scale, crowd, spray, shake and flash, frame limit, FPS and the audio mix. From the title screen or solo pause menu, choose **Settings → Display** for native fullscreen or a specific resolution up to 3840 × 2160, subject to display support. Confirm a new setting within 12 seconds or the previous mode returns.

```sh
export UE_ROOT="$HOME/UnrealEngine-5.9.0"
bash "Play Otter Rush.command"
```

Use **Edit Otter Rush.command** to open the editor. The arena is assembled at runtime. Press Play to see it. Use a separate game window to change resolution. Optional launcher arguments include `-Kickoff` to skip the menu, `-Spectate` for a bot exhibition and `-TouchLayout` to display the touch interface.

## Controls

| Move | Keyboard and mouse | Xbox-style gamepad | Touch |
| --- | --- | --- | --- |
| Swim | WASD or arrows | Left stick | Drag on the left |
| Dash | Shift or left click | X or RT | Dash |
| Jump | Space | A | Jump |
| Dive | Hold E or right click | Hold B or LT | Hold Dive |
| Block | Q or middle click | RB | Block |
| Wide view | C | Y | View |
| Pause | Esc or P | Menu | Pause |
| Next track | N | D-pad right in play | Double arrow on title or pause screen |
| Repeat track | L | LB | Circular arrow on title or pause screen |
| Toggle sound | M | | Speaker on title screen |

- **Chase camera** — Move relative to the camera as it follows the ball. Switch to the wide view for a fixed, overhead view of both teams.
- **Dome ride** — Swim straight into the curved side away from the goal mouth. Hold that direction across the crown. Steer to curve your line. Jump or dive to detach early.
- **Block** — Press just before contact to reach beyond your normal collision radius and deflect an incoming shot. The active window lasts 0.41 seconds with 1.45 seconds between attempts. You can press up to 90 ms before the cooldown ends.
- **Air smash** — Jump, steer with small stick or key adjustments, then dash through the ball while airborne to flip forward and drive the ball down.
- **Breach** — Follow the yellow ball marker through the transparent surface. Release Dive under the ball for a rising shot. Hold Dive while airborne to cut a jump short and plunge back into the water.
- **Surge** — A successful block, a wall launch, or surfacing after at least 0.38 seconds underwater gives you a short window to dash even if your normal dash is recharging. Watch the meter change from **Hold dive** to **Release**, then press Dash while it says **Surge**.

## Project

The arena is 68 meters across, with a 59.2-meter flat water section and a 38.4-meter crown. The desktop stands have 3,008 instanced spectators. Match simulation runs at a fixed 120 Hz independently of rendering. The crowd animation moves spectators while the seating and rails remain anchored.

| Location | What it contains |
| --- | --- |
| [Source/OtterRush](Source/OtterRush) | Match physics, AI, camera, controls, HUD, audio and capture |
| [Art/Glasswater.blend](Art/Glasswater.blend) and [Art/Wordmark.blend](Art/Wordmark.blend) | Editable Blender 5.3 scenes for the game and title lettering |
| [Shaders](Shaders) and [Source/ReefBake](Source/ReefBake) | Material code and Unreal asset importer |
| [Content](Content) | Runtime meshes, materials, title and mixed sound bank |
| [Web](Web) | WebAssembly interface, 3D renderer, browser audio, input and tests |
| [Desktop](Desktop) | Offline application shell and packaging scripts |
| [docs](docs) | Published game, captioned 1080p trailer, replays and gallery |

## Rebuild and test

Run commands from the project root. Build and capture tools default to the engine path above. The simulation tests only require a C++20 compiler.

```sh
Tools/build.sh
Tools/test.sh
Tools/controls.sh
CHECK_W=3840 CHECK_H=2160 Tools/check.sh
Tools/check.sh -ReefRide -nosound
```

The tests exercise every combination of human and bot slots, one to four local views, simultaneous controls, disconnect recovery, rematches, 150 seeded matches, goal physics, overtime, climbing and dismounts, blocking, air smashes and simulated input events. Screenshots go into `Saved/Checks`. The visual check stages match end states. The trailer combines two AI rallies with staged starts and scripted inputs for the dive, save, jump and dome crossing. Gameplay runs in Unreal. The edit adds slow motion, side cameras, animated type and a separate illustrated title card. The playbook shows isolated moves, and the gallery includes gameplay with the HUD. Controller and touch events have been tested at the input boundary. Physical devices and mobile packaging still need validation.

After editing the Blender scenes, run `Tools/art.sh`. Use `Tools/art.sh --shaders` for material-only changes. The optional `--regenerate` switch rebuilds both Blender scenes from their scripts and overwrites edits to those scenes.

For the trailer, run `Tools/trailer.sh` and then `Tools/web-video.sh`. The capture needs about 35 GB of temporary disk space in `Saved`, Python with NumPy, FFmpeg, cwebp and Node with npm. The first edit installs the locked motion graphics dependencies in Tools. The gameplay mix includes stadium, impact and water effects plus commentary. [Tools/cuts.json](Tools/cuts.json) keeps video and sound in sync. [Tools/edit.cjs](Tools/edit.cjs) adds motion graphics and [Tools/score.py](Tools/score.py) mixes the trailer’s 160 BPM arrangement of High Water. The trailer can be rebuilt from the included game bank without a voice service.

## Browser builds and desktop CI

The playable static files are in [docs/play](docs/play). Serve the full docs folder through a static web host so the game can fetch its local siblings. The simulation and chase camera compile to WebAssembly from the same portable C++ as Unreal. The browser draws the Blender meshes using Three.js and a GLSL adaptation of the project shaders. To keep the stands affordable, the web renderer draws the twelve spectator models into a shared texture and instances the results.

Use Node 24 or later. For renderer or input edits, run `npm --prefix Web ci`, `npm --prefix Web run build` and `npm --prefix Web test`. After editing the simulation, run `Tools/web.sh --code` with Zig 0.17.1. Run `Tools/web.sh` without arguments to also regenerate the packed meshes and audio from the Blender file and sound bank. The full rebuild uses Blender 5.3, Python with NumPy and FFmpeg with libmp3lame. Commit the updated static files and simulation checksum.

[Desktop builds](https://github.com/nearbycoder/otter-rush/actions/workflows/desktop.yml) runs on changes to the web game, shared gameplay and desktop shell on main, and supports manual dispatch. It verifies the C++ match tests, rebuilds the JavaScript bundle, checks the WebAssembly source signature and plays a match at each bot level. The matrix packages Windows x64, Linux x64 and both Mac architectures. Each job launches the packaged game, waits for kickoff, switches view and pauses before uploading an archive. The Intel Mac executable is tested under translation on an Apple silicon runner. Linux tests run against the installed DEB. The workflow keeps artifacts for 30 days.

To package the WebGL edition locally, run `npm --prefix Desktop ci` and `npm --prefix Desktop run package` on the target OS. On Linux, run `Desktop/linux.sh` after npm ci to build the DEB. CI smoke tests enable software rendering on Windows and Linux. Regular launches use the default GPU settings.

### Native Unreal packaging

[Unreal Shipping builds](https://github.com/nearbycoder/otter-rush/actions/workflows/unreal.yml) is a separate, manually dispatched workflow on main. It requires an isolated self-hosted runner with the relevant operating system label and `ue-5.9`, Python 3, the platform SDK, and a licensed UE 5.9 installation. Set `UE_ROOT` in the runner environment to the directory that contains Engine. Only select platforms with available runners. To run this process directly on a prepared host, use `python3 Tools/package-unreal.py` or `python Tools/package-unreal.py` on Windows. It builds the editor and Shipping targets, cooks, stages, packages, verifies the launcher and game data, and archives the result in Saved/Archives.

## Audio and credits

The game cycles through eight instrumental loops. Each plays twice before advancing unless repeat is selected. The tracks are Breakwater, Slipstream, Deep Blue, Overdrive, Riptide, High Water, Sunflare and Extra Time. The soundtrack uses Eleven Music, with an original brass part on High Water by [Tools/horns.py](Tools/horns.py). The bank includes 32 ElevenLabs recordings across gameplay and the trailer, including separate takes for blocks, air smashes and Surge. No live service or API key is required during play. The sound bank is included for use in the game. [Tools/soundbank.py](Tools/soundbank.py) describes the offline audio preparation process using the original local source recordings.

Check the applicable [ElevenLabs music terms](https://elevenlabs.io/music-terms) before commercial distribution. The [cover illustration](Media/Key-Art.png) was generated from a render of the Blender otters for the website and trailer end card. The website uses Barlow and Barlow Condensed under the [SIL Open Font License](docs/fonts/Barlow-LICENSE.txt).
