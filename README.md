# Otter Rush

[Watch the 30-second trailer and replay four moves](https://nearbycoder.github.io/otter-rush/) · [1440p trailer](Media/Otter-Rush-Trailer.mp4)

[![Otter Rush cover illustration](docs/images/cover.jpg)](https://nearbycoder.github.io/otter-rush/)

**Single-player aquatic soccer for Mac.** Play for Tide alongside an AI teammate against two Coral otters. Attack the orange net and protect the blue one. The first team to score five wins. Otherwise, the leader after two minutes wins, with sudden death for a tie.

## Play on Mac

This is an Unreal Engine project with a local game launcher. The Mac development setup uses Unreal Engine 5.9.0, Xcode with the Metal toolchain, and an Apple silicon Mac. The Blender source is included. All game assets are already built.

1. Clone this repository or download the main branch and extract it.
2. Double-click **Play Otter Rush.command**. If the engine lives outside the launcher's search paths, launch from Terminal with the engine root set as shown below. The first run builds the project module and may take several minutes while Metal shaders compile.
3. Choose Calm, Sport or Pro bots, then select **Play 2v2**. Choose **Display** for native fullscreen or a specific resolution up to 3840 × 2160, subject to display support. Confirm a new setting within 12 seconds or the previous mode returns.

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
- **Block** — Press just before contact to reach beyond your normal collision radius and deflect an incoming shot. The active window lasts 0.41 seconds with 1.45 seconds between attempts.
- **Air smash** — Jump, then dash through the ball while airborne to flip forward and drive the ball down.
- **Breach** — Release Dive under the ball for a rising shot. Hold Dive while airborne to cut a jump short and plunge back into the water.
- **Surge** — A successful block, a wall launch, or surfacing after at least 0.38 seconds underwater gives you a short window to dash even if your normal dash is recharging.

## Project

The arena is 68 meters across, with a 59.2-meter flat water section and a 38.4-meter crown. The desktop stands have 3,008 instanced spectators. Match simulation runs at a fixed 120 Hz independently of rendering. The crowd animation moves spectators while the seating and rails remain anchored.

| Location | What it contains |
| --- | --- |
| [Source/OtterRush](Source/OtterRush) | Match physics, AI, camera, controls, HUD, audio and capture |
| [Art/Glasswater.blend](Art/Glasswater.blend) and [Art/Wordmark.blend](Art/Wordmark.blend) | Editable Blender 5.3 scenes for the game and title lettering |
| [Shaders](Shaders) and [Source/ReefBake](Source/ReefBake) | Material code and Unreal asset importer |
| [Content](Content) | Runtime meshes, materials, title and mixed sound bank |
| [docs](docs) | Static GitHub Pages site with captioned 1080p trailer |

## Rebuild and test

Run commands from the project root. Build and capture tools default to the engine path above. The simulation tests only require a C++20 compiler.

```sh
Tools/build.sh
Tools/test.sh
Tools/controls.sh
CHECK_W=3840 CHECK_H=2160 Tools/check.sh
Tools/check.sh -ReefRide -nosound
```

The tests exercise 150 seeded matches, goal physics, overtime, climbing and dismounts, blocking, air smashes and simulated input events. Screenshots go into `Saved/Checks`. The visual check stages match end states. The trailer combines two AI rallies with staged starts and scripted inputs for the dive, save, jump and dome crossing. Gameplay runs in Unreal. The edit adds slow motion, side cameras, animated type and a separate illustrated title card. The playbook shows isolated moves, and the gallery includes gameplay with the HUD. Controller and touch events have been tested at the input boundary. Physical devices and mobile packaging still need validation.

After editing the Blender scenes, run `Tools/art.sh`. Use `Tools/art.sh --shaders` for material-only changes. The optional `--regenerate` switch rebuilds both Blender scenes from their scripts and overwrites edits to those scenes.

For the trailer, run `Tools/trailer.sh` and then `Tools/web-video.sh`. The capture needs about 35 GB of temporary disk space in `Saved`, Python with NumPy, FFmpeg, cwebp and Node with npm. The first edit installs the locked motion graphics dependencies in Tools. The gameplay mix includes stadium, impact and water effects plus commentary. [Tools/cuts.json](Tools/cuts.json) keeps video and sound in sync. [Tools/edit.cjs](Tools/edit.cjs) adds motion graphics and [Tools/score.py](Tools/score.py) mixes the trailer’s 160 BPM arrangement of High Water. The trailer can be rebuilt from the included game bank without a voice service.

## Audio and credits

The game cycles through eight instrumental loops. Each plays twice before advancing unless repeat is selected. The tracks are Breakwater, Slipstream, Deep Blue, Overdrive, Riptide, High Water, Sunflare and Extra Time. The soundtrack uses Eleven Music, with an original brass part on High Water by [Tools/horns.py](Tools/horns.py). The bank includes 32 ElevenLabs recordings across gameplay and the trailer, including separate takes for blocks, air smashes and Surge. No live service or API key is required during play. The sound bank is included for use in the game. [Tools/soundbank.py](Tools/soundbank.py) describes the offline audio preparation process using the original local source recordings.

Check the applicable [ElevenLabs music terms](https://elevenlabs.io/music-terms) before commercial distribution. The [cover illustration](Media/Key-Art.png) was generated from a render of the Blender otters for the website and trailer end card. The website uses Barlow and Barlow Condensed under the [SIL Open Font License](docs/fonts/Barlow-LICENSE.txt).
