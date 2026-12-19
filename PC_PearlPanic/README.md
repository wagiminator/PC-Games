# PEARL PANIC
PEARL PANIC is a marble shooter for Linux, Windows and macOS, in the spirit of the classic *Zuma*. Chains of coloured pearls roll along grooves on the sea floor towards a hungry clam. Puff the pufferfish sits in the middle, turns and spits pearls into the chains: three or more of a colour pop, and the gaps pull together for chain reactions. Clear every pearl before the first one reaches the clam. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/pearl-panic/) in C++. Everything is drawn with code, as in the browser, and the synthesizer that makes its music and sounds was ported to C++ as well.

- Twenty levels in four worlds – Coral Reef, Kelp Forest, Sunken Ruins and The Abyss – with spirals, snakes, flowers, square spirals and levels with two tracks at once.
- Pearl chains that are pushed from behind, slow down near the clam, pull back together when a gap closes in the same colour and set off combos.
- Four power pearls: slow down, reverse, sharp eye (a laser shows where the shot lands, and shots fly faster) and blast. Gold coins drift across the screen for extra points; every 10,000 points give an extra life.
- Three stars per level: one for clearing it, one for clearing it without losing a life, one for beating the ace time. Best scores and stars are saved; the map opens the next level after each win.
- Sound:
  - a synthesized song for every world, the menus, the map, the results and the moment the chain gets close to the clam, played live by the ported synthesizer;
  - many sound effects;
  - spoken calls (level names, "Combo!", "Extra life!", the powers).
- Mouse, keyboard and gamepad.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 30 MB of memory at 1280×720 (80 MB at 2560×1440), no browser engine.

![pearlpanic_title.jpg](documentation/pearlpanic_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [PearlPanic-1.0.0-x64-setup.exe](binaries/PearlPanic-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Pearl Panic" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [PearlPanic-1.0.0-x64-portable.zip](binaries/PearlPanic-1.0.0-x64-portable.zip) | Unpack anywhere and start `pearlpanic.exe`. Settings and progress are kept in `PearlPanic-Data` next to it as long as `portable.txt` is there. |
| Linux | [PearlPanic-1.0.0-linux-x86_64.tar.gz](binaries/PearlPanic-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf PearlPanic-1.0.0-linux-x86_64.tar.gz` and start `PearlPanic-1.0.0-linux-x86_64/pearlpanic`. Needs glibc 2.38 or newer. |
| Linux | `PearlPanic-1.0.0-x86_64.flatpak` | Run `flatpak install --user PearlPanic-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.PearlPanic`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `PearlPanic-1.0.0-macos-arm64.zip` | Unpack and move "Pearl Panic" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Aim | `←` `→` (`↑` `↓`), slower with `Shift` held | point | left or right stick, D-pad |
| Shoot | `Space` | left click | `A` or `RT` |
| Swap the two pearls | `S`, `Tab` or `Shift` | right click, or click on Puff | `B`, `X` or `LT` |
| Pause menu | `Esc` or `P` | the pause button at the top right | `Start` |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `M` | | |

In the menus:
- The arrow keys, the D-pad or the left stick move the pointer from button to button.
- `Enter` or `A` presses the button; `Esc` or `B` goes back.
- The volume sliders can be dragged, or moved with left/right.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a Quit button.

## The Pearls
Puff holds two pearls: the one in its mouth and the next one on its back. Shoot a pearl into a chain, and it slips in where it hits. Three or more of the same colour in a row pop. When a gap closes and the pearls on both sides have the same colour, they pull together and pop as well – a combo, worth more with every step. Only colours that are still on the board come out of Puff's mouth.

![pearlpanic_preview.jpg](documentation/pearlpanic_preview.jpg)

At the start of a level the pearls stream in fast until a fifth of the track is filled. Near the clam the chain slows down a little – a last chance. If a pearl reaches the clam, you lose a life and the level starts again; with no lives left, the game is over.

| Power pearl | Effect |
|:-|:-|
| Slow down | the chains roll slowly for a while |
| Reverse | the chains roll back for a moment |
| Sharp eye | a laser shows where the shot lands, and shots fly faster |
| Blast | pops all pearls close by |

Gold coins appear now and then; shoot through them for 300 points.

![pearlpanic_abyss.jpg](documentation/pearlpanic_abyss.jpg)

![pearlpanic_kelp.jpg](documentation/pearlpanic_kelp.jpg)

![pearlpanic_reef.jpg](documentation/pearlpanic_reef.jpg)

![pearlpanic_lastpearl.jpg](documentation/pearlpanic_lastpearl.jpg)

## Levels and Stars
The map shows the twenty levels of the four worlds with their stars. A won level opens the next one. Clearing a level gives 1,000 points, 50 points for every second under the ace time and 1,000 more without a lost life.

| World | Levels |
|:-|:-|
| Coral Reef | Shallow Spiral, Sea Snake, Lagoon Ring, Starfish Swirl, Coral Corners |
| Kelp Forest | Kelp Curls, Swaying Weeds, Twin Currents, Sea Anemone, The Thicket |
| Sunken Ruins | Temple Steps, Broken Columns, Mosaic Spiral, Old Aqueduct, Throne Room |
| The Abyss | Deep Whirl, Lantern Trail, Two Tides, Black Star, The Last Pearl |

![pearlpanic_map.jpg](documentation/pearlpanic_map.jpg)

![pearlpanic_results.jpg](documentation/pearlpanic_results.jpg)

![pearlpanic_gameover.jpg](documentation/pearlpanic_gameover.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voices on or off
- keep the screen awake (the screen saver is held off everywhere except in the pause)
- fullscreen
- reset the progress (not shown when the options are opened from the pause menu)

Settings, best scores, stars and the opened levels are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/pearlpanic/` (Flatpak: `~/.var/app/io.github.wagiminator.PearlPanic/data/wagiminator/pearlpanic/`) |
| Windows | `%APPDATA%\wagiminator\pearlpanic\` (portable version: `PearlPanic-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/pearlpanic/` |

More entries in this file:
- `maxFps=60` limits the frame rate on fast displays to save CPU time.
- `renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![pearlpanic_pause.jpg](documentation/pearlpanic_pause.jpg)

![pearlpanic_options.jpg](documentation/pearlpanic_options.jpg)

![pearlpanic_help.jpg](documentation/pearlpanic_help.jpg)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music and effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings and progress | localStorage | `settings.txt` in the user's data folder |

## Tracks and Chains
Every track is a list of points, built from spirals, snakes, flowers and square spirals and sampled into a path with its length along the way, as in the browser (where it is a `Float32Array`; the native version keeps the values in single precision, so that the pearls sit at exactly the same places). A pearl is only a distance along its path and a colour. The chains are pushed from the start; a pearl that is shot in takes its place in the chain, pushes the pearls ahead and is checked for matches once it has settled. The simulation runs in fixed steps of 1/60 second, as in the browser, and started with the same level it puts every pearl at the same place as the browser.

## Rendering
The game has no pictures: Puff, the clam, the pearls, the grooves, corals, kelp, columns, jellyfish and the light rays are drawn by code, as in the browser. The picture is drawn on the CPU – by Blend2D with two worker threads – in the game's 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440, the browser version's limit. The graphics card only scales it to the screen. If drawing a frame takes most of the frame's time, the resolution goes down in steps. Measured on a small cloud machine with two cores, a frame takes about 3 ms at 1280×720 and 12 ms at 2560×1440; a usual desktop computer is several times faster.

What does not change is drawn once at the resolution of the screen and copied from there: the background of each world, the grooves of the level, the pearls of every colour (at four times their size on large screens) and the texts.

Puff's belly and the shading of the pearls are clipped to round shapes in the browser; Blend2D clips only to rectangles, so they are clipped as polygons instead, with the same result. The browser draws the soft shadows of crystals and jellyfish with `shadowBlur`; the native version blurs a copy of the shape in the same way.

## Sound
The browser version has no sound files: its music and effects are built from oscillators, noise, filters and envelopes in Web Audio. `synth.cpp` reproduces this engine:
- **Voices:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's);
  - a frequency-modulated bell, a plucked lead and a 303-style acid bass through a wave shaper;
  - noise;
  - biquad filters with the formulas of the Web Audio specification.
- **Automation:** gain, frequency and filter curves with the Web Audio rules for set, linear, exponential and target events.
- **Effects:**
  - the generated noise reverb as an FFT convolution, with the normalization of the ConvolverNode;
  - the echo of the lead voice;
  - Chrome's DynamicsCompressor algorithm with the game's settings.
- **Songs:** the sequencer plays the eight songs of `audio.js` step by step.

Compared with Chrome, recorded offline with the original code, every song matches within about half a decibel in level and almost every frequency band (the danger song within 1.3 dB in one band), and the effects within a few tenths of a decibel.

The spoken calls were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`, with the raised pitch the game asks the browser for. The voices can be switched off in the options.

## Game Data
The `data` folder holds:
- the spoken calls (`voice`, 31 short MP3 files with `index.txt`);
- the font Baloo 2 (600, 700 and 800), as in the browser version, and the star from DejaVu Sans Bold, which the browser takes from a system font;
- the window icon.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The start screen ("Click or press any key") is left out.
- The main menu has a Quit button.
- The spoken calls are recordings instead of the voice of the operating system.
- The mouse pointer in the menus is larger than the system's and drawn in the game's style; the same pointer shows when keyboard or gamepad move it. In a level the system pointer is hidden and the aiming reticle of the browser version is drawn.
- The kelp stems in the Kelp Forest are drawn. In the browser version the path of the leaves replaces the stem before it is stroked, so that only the leaves show.
- In the options, keyboard and gamepad move the pointer one entry per press; the browser version moves it twice and skips every other entry.
- The bubbles and fish behind the menus move with the simulation in steps of 1/60 second; the browser version moves them once per drawn frame, so that they move faster on screens with more than 60 Hz.
- The colours and places of the decoration (corals, stones, weeds) stay the same while the game runs; the browser version picks new ones every time the page is loaded.
- The screen saver is held off everywhere except in the pause, not only during a level.
- There is no touch control; the help leaves out the touch line.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 478 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the mouse pointer, frame limiter, test mode |
| `src/canvas.h` `.cpp` | 767 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, soft shadows, images, filled and outlined text with a cache |
| `src/core.h` | 42 | helpers: random numbers, interpolation |
| `src/game.h` | 167 | interfaces of the modules: drawing helpers, worlds and levels, simulation, sprites, screens |
| `src/draw.cpp` | 163 | drawing helpers, glassy panels and buttons, sliders, the pointer, convex clipping |
| `src/levels.cpp` | 127 | the four worlds, the track shapes and the twenty levels |
| `src/game.cpp` | 419 | the simulation: chains, shots, inserting, matching, chain reactions, combos, power pearls, coins, the clam, stars |
| `src/sprites.cpp` | 488 | Puff, the clam, the pearls, the grooves, the backgrounds and decoration of the four worlds |
| `src/play.cpp` | 317 | the level screen: HUD, aiming, input, pause menu, the danger song |
| `src/ui.cpp` | 462 | title, map, results, options, help, the bubbles behind the menus |
| `src/test.cpp` | 91 | the autopilot and still scenes for the comparison with the browser |
| `src/synth.h` `.cpp` | 818 | the Web Audio synthesizer: parameters, oscillators, filters, voices, wave shaper, reverb, echo, compressor, songs and effects |
| `src/audio.h` `.cpp` | 221 | miniaudio setup, the synthesizer as a node, spoken calls, volumes |
| `src/input.h` `.cpp` | 259 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and progress |
| `src/states.h`, `src/prof.h` | 57 | state machine interface, section timer for the test mode |
| `tools/make_voice.py` | 61 | records the spoken calls with the Kokoro speech model |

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
./build/pearlpanic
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
| `packaging/ci/linux.sh` | `dist/PearlPanic-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/PearlPanic-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\PearlPanic-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/PearlPanic-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_PearlPanic`.

## Test Mode
`pearlpanic --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
pearlpanic --test --level 1 --auto --seconds 600 --every 60 --shot frame.png
pearlpanic --test --scene 12 --seconds 0.05 --shot scene.png
pearlpanic --test --state map --unlock --scale 2 --shot map.png
```

| Option | Effect |
|:-|:-|
| `--level N` | starts level N (1 to 20) |
| `--auto` | an autopilot plays and goes on to the next level after a win |
| `--unlock` | opens all levels |
| `--scene N` | a still scene of level N as in the browser comparison; prints the place of every pearl |
| `--state` | screen to start from (`title`, `map`, `options`, `help`, `results`) |
| `--seed N` | fixed random numbers |
| `--scale K` | draw at K times 1280×720 |
| `--press KEY@sec` | presses a key at that time |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--song NAME`, `--sfx NAME@sec,...` | plays a song or effects (to record them) |
| `--every N` | draw only every n-th frame |
| `--series S PREFIX` | save a picture every S seconds |
| `--shot frame.png` | where to save the last frame |

With the environment variable `PP_AUDIO_WAV=file.wav` the test run records its sound into a file. `PP_SAY_LOG=1` prints every spoken call and whether a recording exists, `PP_FPS=1` (normal run) the drawing time and resolution.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Font Baloo 2: SIL Open Font License 1.1 (`data/fonts/OFL-Baloo2.txt`); star from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken calls: recorded with the Kokoro speech model (Apache License 2.0).
