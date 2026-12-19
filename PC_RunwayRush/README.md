# RUNWAY RUSH
RUNWAY RUSH is a comic airport time-management game for Linux, Windows and macOS. You are the controller in the tower: land the planes, send them to the gates, fuel and repair them and clear them for take-off, before their passengers lose their patience. Twelve days at three airports lead from a green meadow field through the sunny sands to the snowy peaks. The game is inspired by Airport Mania. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/runway-rush/) in C++. It uses the original painted graphics; the synthesizer that makes its music and sounds was ported to C++ as well.

- Twelve days at three airports: Meadow Field, Sunny Sands and Snowpeak Airport.
- More to handle every few days:
  - a third and a fourth gate;
  - a fuel station;
  - a repair hangar for smoking planes;
  - a second runway.
- Four kinds of planes with faces – Hopper, Jetty, Chunky and Jumbo – in the four gate colours.
- Points for quick commands in a row (combos up to ×5) and for planes parked at a gate of their own colour.
- Coins for every day, to spend on five upgrades in the airport shop.
- Painted comic sprites: planes that tilt when they climb, bounce when they touch down and smoke when they need a repair, propellers that spin, sparks and puffs of smoke.
- Sound:
  - a synthesized song for every airport, played live by the ported synthesizer;
  - many sound effects;
  - a spoken announcer ("Cleared to land.", "Colour match!", "Ten seconds left!").
- Mouse, keyboard and gamepad, highscore list with optional name entry, hidden cheat.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 45 MB of memory at 1280×720 (85 MB at 2560×1440), 2 ms of CPU time per frame, no browser engine.

![runwayrush_title.jpg](documentation/runwayrush_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [RunwayRush-1.0.0-x64-setup.exe](binaries/RunwayRush-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Runway Rush" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [RunwayRush-1.0.0-x64-portable.zip](binaries/RunwayRush-1.0.0-x64-portable.zip) | Unpack anywhere and start `runwayrush.exe`. Settings and highscores are kept in `RunwayRush-Data` next to it as long as `portable.txt` is there. |
| Linux | [RunwayRush-1.0.0-linux-x86_64.tar.gz](binaries/RunwayRush-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf RunwayRush-1.0.0-linux-x86_64.tar.gz` and start `RunwayRush-1.0.0-linux-x86_64/runwayrush`. Needs glibc 2.38 or newer. |
| Linux | `RunwayRush-1.0.0-x86_64.flatpak` | Run `flatpak install --user RunwayRush-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.RunwayRush`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `RunwayRush-1.0.0-macos-arm64.zip` | Unpack and move "Runway Rush" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Select a plane | click it | move the pointer with the arrows or `W` `A` `S` `D`, then `Space` or `Enter` | move the pointer with the left stick or D-pad, then `A` |
| Send it somewhere | click the target | move the pointer to the target, then `Space` or `Enter` | move the pointer to the target, then `A` |
| Next waiting plane | | `Tab` | `RB` (`LB` goes back) |
| Deselect | right button | | `B` |
| Pause menu | | `Esc` or `P` | `Start` |
| Fullscreen / window | | `F` or `F11` | |
| Sound on/off | | `M` | |

`Tab`, `LB` and `RB` pick the waiting planes in the order of their hearts, the least happy first, and put the pointer on them.

In the menus:
- Up/down chooses an entry and left/right changes a value.
- `Enter`, `Space` or `A` confirms; `Esc` or `Backspace` goes back.
- You can also point and click, and the mouse wheel changes values.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## Planes and Commands
Planes arrive from the right and circle above the airport. Click a plane, then where it should go. The bubble above the plane shows what it needs next, and green outlines show where the selected plane may go:

| Bubble | Target | What happens |
|:-|:-|:-|
| landing plane | a runway | the plane lands and rolls to the end of the runway |
| wrench (smoke trail) | the repair hangar | the mechanics fix the plane (5 seconds) |
| gate door (ring in the plane's colour) | a gate | the passengers get off and on (3.5 to 8 seconds, by the size of the plane) |
| fuel can | the fuel station | the tanks are filled (3.6 seconds) |
| departing plane | a runway | the plane rolls to the holding point and takes off |

Every plane lands, visits a gate and takes off; some also need the repair hangar (after landing) or fuel (after the gate). A green ring around the bubble fills while the plane is being served.

![runwayrush_preview.jpg](documentation/runwayrush_preview.jpg)

Runways and stations can be booked ahead:
- A runway takes any number of orders. Planes land and take off one after the other: landing planes keep circling, departing planes wait at the holding point on the taxiway.
- A station takes one more plane while it is busy; that plane waits on the taxiway in front of it.
- A plane that is still landing, rolling or being served can already get its next order (a check mark appears on its bubble). It is carried out as soon as the plane is free.

## Hearts and Points
Every plane has five hearts. They go down while the plane waits for you: about one heart every 8.5 seconds, a little slower while it waits in a queue that you ordered. A finished service gives half a heart back. A plane in the sky with no hearts left flies somewhere else.

| Event | Points |
|:-|-:|
| A command | 10 × hearts |
| Combo: commands less than 1.6 seconds apart | +15 for each step, up to ×5 |
| Colour match: a plane at a gate of its own colour | +50 |
| Take-off | 30 × hearts + 20 (Hopper), 40 (Jetty), 50 (Chunky) or 70 (Jumbo) |
| A plane flies away | −150 |

## Days, Coins and the Shop
A day lasts 2½ minutes. The bar at the top shows the points of the day with the goal (one star) and the expert mark (two stars, 40 % more).

| Day | Airport | Gates | Fuel | Repair | Runways | New plane every | Goal | Expert |
|:-:|:-|:-:|:-:|:-:|:-:|:-|-:|-:|
| 1 | Meadow Field | 2 | | | 1 | 8.5–11 s | 3,000 | 4,200 |
| 2 | Meadow Field | 2 | ✓ | | 1 | 8–10.5 s | 3,500 | 4,900 |
| 3 | Meadow Field | 3 | ✓ | | 1 | 7.2–9.5 s | 4,000 | 5,600 |
| 4 | Meadow Field | 3 | ✓ | | 1 | 6.6–9 s | 4,500 | 6,300 |
| 5 | Sunny Sands | 3 | ✓ | ✓ | 1 | 6.8–9 s | 5,000 | 7,000 |
| 6 | Sunny Sands | 3 | ✓ | ✓ | 1 | 6.3–8.5 s | 5,500 | 7,700 |
| 7 | Sunny Sands | 4 | ✓ | ✓ | 1 | 5.8–8 s | 6,000 | 8,400 |
| 8 | Sunny Sands | 4 | ✓ | ✓ | 2 | 5.2–7.4 s | 7,000 | 9,800 |
| 9 | Snowpeak Airport | 4 | ✓ | ✓ | 2 | 5–7 s | 7,500 | 10,500 |
| 10 | Snowpeak Airport | 4 | ✓ | ✓ | 2 | 4.7–6.6 s | 8,000 | 11,200 |
| 11 | Snowpeak Airport | 4 | ✓ | ✓ | 2 | 4.4–6.2 s | 8,500 | 11,900 |
| 12 | Snowpeak Airport | 4 | ✓ | ✓ | 2 | 4.1–5.8 s | 9,000 | 12,600 |

From day to day there are more big planes, and more of them need fuel or a repair.

![runwayrush_intro.jpg](documentation/runwayrush_intro.jpg)

![runwayrush_meadow.jpg](documentation/runwayrush_meadow.jpg)

![runwayrush_desert.jpg](documentation/runwayrush_desert.jpg)

![runwayrush_snow.jpg](documentation/runwayrush_snow.jpg)

At the end of the day:
- **Goal reached:** the points of the day count, two stars add 1,000 more. You earn coins (a tenth of the day's points, plus 50 per star) and go to the shop.
- **Goal missed:** you earn a few coins (a twentieth of the points) and lose one of your three tries, then play the day again. Without tries the airport closes.
- After day 12 you are the super controller, worth another 25,000 points.

![runwayrush_dayover.jpg](documentation/runwayrush_dayover.jpg)

The airport shop sells five upgrades with three levels each, for 150, 300 and 500 coins:

| Upgrade | Effect per level |
|:-|:-|
| SPEEDY BOARDING | passengers get on and off 14 % faster |
| TURBO PUMPS | refuelling is 15 % faster |
| PRO MECHANICS | repairs are 15 % faster |
| TOW TRACTORS | planes roll 15 % faster on the taxiways |
| COMFY LOUNGE | waiting planes keep their hearts 25 % longer |

![runwayrush_shop.jpg](documentation/runwayrush_shop.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voice on or off
- fullscreen

Settings, the top 10 highscores and the last name entered are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/runwayrush/` (Flatpak: `~/.var/app/io.github.wagiminator.RunwayRush/data/wagiminator/runwayrush/`) |
| Windows | `%APPDATA%\wagiminator\runwayrush\` (portable version: `RunwayRush-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/runwayrush/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![runwayrush_options.jpg](documentation/runwayrush_options.jpg)

![runwayrush_highscores.jpg](documentation/runwayrush_highscores.jpg)

![runwayrush_pause.jpg](documentation/runwayrush_pause.jpg)

## Hidden Cheat
To switch it on:
- keyboard: type `TOWER`
- gamepad: press up, up, down, down, left, right, left, right, B, A

A jingle confirms it, and the same input switches it off again. With the cheat on, the planes never lose their hearts, and `N` (or SKIP DAY in the pause menu) skips a day. The run then counts as cheated: no points and no highscore.

![runwayrush_ending.jpg](documentation/runwayrush_ending.jpg)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music and effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings, highscores | localStorage | `settings.txt` in the user's data folder |

## Rendering
The game is drawn on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); SDL uploads the picture as a texture and the graphics card scales it to the window or screen. If drawing a frame takes most of the frame's time, the resolution goes down in steps. The airport of a day and texts that stay the same are made once at that resolution and copied from there.

- The sprites come from the painted atlas of the browser version. Every frame is cut out once and halved step by step (a mipmap chain); a sprite is drawn from the level just above its size on the screen, so that the planes high in the sky and the small icons stay smooth.
- The airport of every day – the painted background, the taxiways, stands and runways with their markings, the buildings and the tower – is baked once into a picture, as in the browser.
- The planes, their shadows, the bubbles with hearts and icons, the sparks and puffs of smoke, the points and the bar at the top are drawn every frame.

The simulation runs in fixed steps of 1/60 second, as in the browser; the picture is drawn once per display frame, by Blend2D with two worker threads. Measured on a small cloud machine with two cores, a frame takes about 2 ms, also on the busy days at Snowpeak Airport.

## Sound
The browser version has no sound files: its music and effects are built from oscillators, noise, filters and envelopes in Web Audio. `synth.cpp` reproduces this engine:
- **Voices:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's);
  - noise;
  - biquad filters with the formulas of the Web Audio specification.
- **Automation:** gain, frequency and filter curves with the Web Audio rules for set, linear, exponential and target events.
- **Effects:**
  - the generated noise reverb as an FFT convolution, with the normalization of the ConvolverNode;
  - the echo of the lead voice;
  - Chrome's DynamicsCompressor algorithm with the game's settings (threshold, knee, ratio, attack, release, 6 ms look-ahead, makeup gain, adaptive release).
- **Songs:** the sequencer plays the songs of `sound.js` step by step: drums, bass, arpeggio, pad and lead.

Compared with Chrome, recorded offline with the original code, every song matches within half a decibel in level and in every frequency band, and the effects within about the same (the ones made of noise differ a little from run to run, as in the browser). The synthesizer takes about 4 % of one CPU core.

The spoken lines were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`, with the slightly raised pitch the game asks the browser for. As in the browser, a new line interrupts the old one, and the voice can be switched off in the options.

## Game Data
The `data` folder holds:
- the painted sprite atlas and the three airport backgrounds (`img`), converted from WebP to PNG by `tools/export_assets.py`, which also writes the frame table of `js/sprites.js` to `gen/frames.txt`;
- the spoken lines (`voice`, 53 short MP3 files with `index.txt`);
- the fonts.

Fonts:
- Luckiest Guy and Nunito, as in the browser version;
- a few symbols (★ ☆ ◂ ▸ ␣) from DejaVu Sans Bold.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The painted start screen is left out.
- The main menu has a QUIT entry, so it starts a little higher.
- The announcer is a recording instead of the voice of the operating system.
- RESUME in the pause menu keeps the mouse pointer visible (the browser version hides it there).
- The screen saver is held off everywhere except in the pause, not only while playing.
- The mouse pointer is larger than the system's and drawn in the game's style (white with a signal-yellow stripe); the same pointer shows when keyboard or gamepad move it.

![runwayrush_gameover.jpg](documentation/runwayrush_gameover.jpg)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 508 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the mouse pointer, the cheat, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 741 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, filled and outlined text with fallback symbols |
| `src/core.h` | 73 | helpers: random numbers, interpolation, hash, colour type |
| `src/game.h` | 69 | the run, interfaces of the modules |
| `src/game.cpp` | 959 | airports and days, layout, the baked airports, planes and their states, commands, runway and station queues, hearts, points, HUD, intro, play with pause menu, day over, shop, game over, ending, test scene and autopilot |
| `src/gfx.cpp` | 82 | painted sprites with mipmaps, airport backgrounds |
| `src/screens.cpp` | 355 | title menu, options, controls, highscores, name entry, menus and text helpers |
| `src/synth.h` `.cpp` | 752 | the Web Audio synthesizer: parameters, oscillators, filters, voices, reverb, echo, compressor, songs and effects |
| `src/audio.h` `.cpp` | 203 | miniaudio setup, the synthesizer as a node, spoken lines, volumes |
| `src/input.h` `.cpp` | 217 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 51 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 37 | converts the pictures of the browser version and writes the frame table |
| `tools/make_voice.py` | 73 | records the spoken lines with the Kokoro speech model |

Folders in `sources`:
- `data`: game data
- `third_party/miniaudio`
- `packaging/icons`: icon drawn as SVG and framed with `frame.py`
- `packaging/windows`: installer script, resources
- `packaging/flatpak`: manifest, desktop entry, AppStream metadata, build script
- `packaging/macos`: Info.plist
- `packaging/ci`: build scripts for the packages

# Building
## Program
You need [CMake](https://cmake.org/) 3.16 or newer, a C++17 compiler and git. SDL3 and Blend2D are used if CMake finds them; otherwise they are downloaded from GitHub and built along. miniaudio is included.

**Linux** (Debian/Ubuntu; other distributions have packages with similar names):
```
sudo apt install build-essential cmake ninja-build git pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev
cd sources
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/runwayrush
```

**Windows** (Visual Studio 2022 with C++, or MSYS2/MinGW):
```
cd sources
cmake -S . -B build
cmake --build build --config Release
```

**macOS** (Xcode command line tools and CMake):
```
cd sources
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```
The build copies the `data` folder next to the program. `cmake --install build` installs the program, the data, and on Linux the desktop entry, the icons and the AppStream metadata.

## Packages
| Script | Result |
|:-|:-|
| `packaging/ci/linux.sh` | `dist/RunwayRush-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/RunwayRush-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\RunwayRush-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/RunwayRush-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_RunwayRush`.

## Test Mode
`runwayrush --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start from any screen or day; an autopilot can play.

Examples:
```
runwayrush --test --day 8 --auto --seed 3 --seconds 60 --shot frame.png
runwayrush --test --day 1 --auto --seed 5 --seconds 2000 --every 600 --shot frame.png
runwayrush --test --day 6 --money 640 --upgrades 2,1,0,3,1 --state shop --shot shop.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (`title`, `options`, `controls`, `highscores`, `nameentry`, `intro`, `play`, `dayover`, `shop`, `gameover`, `ending`) |
| `--day N` | starts a game at day N (with `--state`: shows that screen of the day) |
| `--money C`, `--upgrades A,B,C,D,E` | coins and upgrade levels for the shop |
| `--stats SCORE,SERVED,MATCHES` | the totals of the run (for game over and the ending) |
| `--scene` | a still scene on day 8 with planes in every state, the same as in the browser comparison |
| `--auto` | an autopilot plays: it gives every plane its next command, the least happy first, and goes on through the shop |
| `--cheat` | the cheat is on |
| `--seed N` | fixed random numbers, so that a run can be repeated |
| `--press KEY@sec` | presses a key at that time (for example `Escape@3`); `--hold SEC` keeps the keys down that long |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--song NAME`, `--sfx NAME@sec,...` | plays a song or effects (to record them) |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

With the environment variable `RR_AUDIO_WAV=file.wav` the test run records its sound into a file. `RR_SAY_LOG=1` prints every spoken line, `RR_DUMP=1` the state of all planes, stations and runways at the end.

`--window` starts the normal game in a window instead of fullscreen.

![runwayrush_controls.jpg](documentation/runwayrush_controls.jpg)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Fonts:
  - Luckiest Guy: Apache License 2.0 (`data/fonts/LICENSE-LuckiestGuy.txt`).
  - Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-Nunito.txt`).
  - DejaVu Sans Bold (symbols only): Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken lines: recorded with the Kokoro speech model (Apache License 2.0).
