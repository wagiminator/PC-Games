# MOSSLING MARCH
MOSSLING MARCH is a puzzle game for Linux, Windows and macOS. Little round moss sprites drop out of a hollow log and march straight on – over cliffs, into water, into trouble. Give them jobs so that enough of them reach the round door: climbers and floaters, bombers and blockers, builders, bashers, miners and diggers. Twenty levels in four ratings lead through a meadow, a forest, crystal caves and frost peaks. The game is inspired by Lemmings. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/mossling-march/) in C++. Everything is drawn with code, as in the browser, and the synthesizer that makes its music and sounds was ported to C++ as well.

- Twenty levels in four ratings: Sprout (meadow), Sapling (forest), Timber (crystal caves) and Ancient (frost peaks).
- Eight jobs:
  - for life: climber and floater (a mossling can be both);
  - for a moment: bomber and blocker;
  - with tools: builder, basher, miner and digger.
- Destructible ground at three pixels per cell, with soft, anti-aliased edges and textures made by code; steel, one-way stone with arrows, brick bridges, water and lava.
- A release rate to speed up the hatch, pause, fast forward and a bomb button for everyone.
- Scenery that grows on the ground: trees, flowers, toadstools, glowing crystals, snowy pines.
- Sound:
  - a synthesized song for every rating, played live by the ported synthesizer;
  - many sound effects;
  - spoken lines ("Off we go!", "Everyone made it!").
- Mouse, keyboard and gamepad; the best result of every level is kept.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 30 MB of memory at 1280×720 (60 MB at 2560×1440), 2 to 4 ms of CPU time per frame, no browser engine.

![mosslingmarch_title.jpg](documentation/mosslingmarch_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [MosslingMarch-1.0.0-x64-setup.exe](binaries/MosslingMarch-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Mossling March" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [MosslingMarch-1.0.0-x64-portable.zip](binaries/MosslingMarch-1.0.0-x64-portable.zip) | Unpack anywhere and start `mosslingmarch.exe`. Settings and progress are kept in `MosslingMarch-Data` next to it as long as `portable.txt` is there. |
| Linux | [MosslingMarch-1.0.0-linux-x86_64.tar.gz](binaries/MosslingMarch-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf MosslingMarch-1.0.0-linux-x86_64.tar.gz` and start `MosslingMarch-1.0.0-linux-x86_64/mosslingmarch`. Needs glibc 2.38 or newer. |
| Linux | `MosslingMarch-1.0.0-x86_64.flatpak` | Run `flatpak install --user MosslingMarch-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.MosslingMarch`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `MosslingMarch-1.0.0-macos-arm64.zip` | Unpack and move "Mossling March" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Pick a job | click it in the panel | `1` … `8` or `F1` … `F8`, `Q` / `E` | `LB` / `RB` |
| Give the job | click a mossling | move the pointer with the mouse, `Enter` | left stick moves the pointer, `A` |
| Release rate | the − and + buttons (hold) | `-` / `+` (also `[` `]` and the keypad) | `LT` / `RT` |
| Scroll | the screen edges, or drag in the map | `A` / `D` or the arrow keys | right stick or D-pad |
| Pause / fast forward | the buttons | `Space` or `P` / `X` | `Y` / `X` |
| Bomb everyone | click the bomb button twice | `N` twice | `Back` twice |
| Menu (restart, options, give up) | | `Esc` | `Start` |
| Fullscreen / window | | `F` or `F11` | |
| Sound on/off | | `M` | |

In the menus:
- The arrow keys, the D-pad or the left stick move a hand pointer from button to button.
- `Enter` or `A` presses the button; `Esc`, `Backspace` or `B` goes back.
- The volume sliders can be dragged, or moved with left/right.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a Quit button.

## Mosslings and Jobs
Mosslings drop out of the hollow log and walk on. They step up small ledges, turn around at walls and fall down cliffs; a fall of more than 64 cells is fatal, unless the mossling is a floater. Water and lava are fatal too. A mossling that reaches the round door is home.

![mosslingmarch_preview.jpg](documentation/mosslingmarch_preview.jpg)

| Job | Lasts | What it does |
|:-|:-|:-|
| Climber | for good | climbs any wall it walks into; turns back under an overhang |
| Floater | for good | opens a leaf after a few cells of falling and glides down safely |
| Bomber | 5 seconds | counts down and blasts a round hole (not into steel) |
| Blocker | until blown up | stands still and turns everyone around |
| Builder | 12 bricks | lays a rising bridge, a step every brick; shrugs when the bricks run out – give it another load |
| Basher | while there is ground ahead | tunnels straight ahead |
| Miner | until it breaks through | digs diagonally down |
| Digger | until it breaks through | digs straight down |

Nobody gets through steel. Stone with arrows only gives way in the direction of the arrows. A level ends when nobody is left (blockers without a fuse do not count) or when the time is up; the bomb button ends it quickly.

## Levels
| Rating | Levels | World |
|:-|:-|:-|
| Sprout | 1–5: Dig Down, Mind the Gap, Stand Firm, Bash On, Over the Top | meadow; one job at a time, with a tip |
| Sapling | 6–10: Miner's Path, Stairway Up, Bombs Away, Wet Feet, Read the Arrows | forest; two jobs at once, water, steel, one-way stone |
| Timber | 11–15: Crystal Floors, Steel Floor, Pillars, Lava Lakes, Tight Squeeze | crystal caves; deeper and trickier, lava |
| Ancient | 16–20: Avalanche, Ice Bridge, Frozen Fortress, Glacier Leap, Summit | frost peaks; everything you know |

Every level shows its whole map, the number of mosslings, how many must come home, the release rate, the time and the jobs on offer before it starts. Bringing home enough of them opens the next level; the best result of every level is kept.

![mosslingmarch_levels.jpg](documentation/mosslingmarch_levels.jpg)

![mosslingmarch_intro.jpg](documentation/mosslingmarch_intro.jpg)

![mosslingmarch_meadow.jpg](documentation/mosslingmarch_meadow.jpg)

![mosslingmarch_forest.jpg](documentation/mosslingmarch_forest.jpg)

![mosslingmarch_caves.jpg](documentation/mosslingmarch_caves.jpg)

![mosslingmarch_pillars.jpg](documentation/mosslingmarch_pillars.jpg)

![mosslingmarch_summit.jpg](documentation/mosslingmarch_summit.jpg)

![mosslingmarch_results.jpg](documentation/mosslingmarch_results.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voices on or off
- keep the screen awake (everywhere except in the pause)
- fullscreen
- reset progress

Settings, the progress and the best results are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/mosslingmarch/` (Flatpak: `~/.var/app/io.github.wagiminator.MosslingMarch/data/wagiminator/mosslingmarch/`) |
| Windows | `%APPDATA%\wagiminator\mosslingmarch\` (portable version: `MosslingMarch-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/mosslingmarch/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![mosslingmarch_options.jpg](documentation/mosslingmarch_options.jpg)

![mosslingmarch_pause.jpg](documentation/mosslingmarch_pause.jpg)

![mosslingmarch_help.jpg](documentation/mosslingmarch_help.jpg)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music and effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings, progress | localStorage | `settings.txt` in the user's data folder |

## Simulation
A level is a grid of cells, 180 high and 520 to 900 wide, built from rectangles, ellipses and rolling hills. The simulation runs in ticks of 1/16 second (three times as many with fast forward): mosslings walk one cell per tick, fall three, and every job changes the grid cell by cell. The native simulation is the same, step for step: the twenty levels, played with the solutions stored in `levels.js`, end with the same number of mosslings home after the same number of ticks as in the browser.

## Rendering
The game has no pictures: the mosslings, the hatch, the door and the scenery are drawn with paths, as in the browser. It is drawn on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); SDL uploads the picture as a texture and the graphics card scales it to the window or screen. If drawing a frame takes most of the frame's time, the resolution goes down in steps. The skies and the wooden boards and texts that stay the same are made once at that resolution and copied from there.

- The ground is painted once per level into a picture with three pixels per cell: every pixel samples the four nearest cells bilinearly, mixes in a softened copy of the ground, and gets a fine grain, so that the edges run smoothly and the earth blends. Only the cells around a change are painted again. Its textures come from the same value noise as in the browser; the browser's hash rounds a large product in double precision, and the native one does the same, so that the ground looks the same to the pixel.
- The mosslings are drawn once per pose, frame and direction at six pixels per cell and then reused.
- Blend2D clips only to rectangles. The browser clips three things to curved shapes, which are built differently here with the same result: the shade, belly and glint of a mossling and the moss on the door's mound are clipped as polygons, and the planks of the wooden boards are painted into a picture and cut to its rounded shape once.

The simulation and the screens run in fixed steps of 1/60 second, as in the browser; the picture is drawn once per display frame, by Blend2D with two worker threads. Measured on a small cloud machine with two cores, a frame takes 2 to 4 ms.

## Sound
The browser version has no sound files: its music and effects are built from oscillators, noise, filters and envelopes in Web Audio. `synth.cpp` reproduces this engine:
- **Voices:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's);
  - a frequency-modulated bell and a plucked lead;
  - noise;
  - biquad filters with the formulas of the Web Audio specification.
- **Automation:** gain, frequency and filter curves with the Web Audio rules for set, linear, exponential and target events.
- **Effects:**
  - the generated noise reverb as an FFT convolution, with the normalization of the ConvolverNode;
  - the echo of the lead voice;
  - Chrome's DynamicsCompressor algorithm with the game's settings (threshold, knee, ratio, attack, release, 6 ms look-ahead, makeup gain, adaptive release).
- **Songs:** the sequencer plays the seven songs of `audio.js` step by step: drums, bass, arpeggio, pad and lead.

Compared with Chrome, recorded offline with the original code, every song matches within about half a decibel in level and in every frequency band, and the effects within about the same (the ones made of noise differ a little from run to run, as in the browser).

The spoken lines were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`, with the raised pitch the game asks the browser for. As in the browser, a new line interrupts the old one, and the voices can be switched off in the options.

## Game Data
The `data` folder holds:
- the spoken lines (`voice`, 5 short MP3 files with `index.txt`);
- the font Fredoka (500, 600 and 700), as in the browser version;
- the window icon.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The start screen ("Click or press any key") is left out.
- The main menu has a Quit button.
- The spoken lines are recordings instead of the voice of the operating system.
- The meadow behind the menus has a simulation of its own. In the browser version it runs through the same simulation object as the game, so that opening the options from the pause menu replaces the level being played with the meadow.
- The meadow behind the menus moves with the simulation in steps of 1/60 second; the browser version moves it once per drawn frame, so that it runs faster on screens with more than 60 Hz.
- There is no touch control; the help leaves out the touch sentence.
- The mouse pointer is larger than the system's and drawn in the game's style (cream with a moss-green stripe); the same pointer replaces the small arrow that keyboard and gamepad move.
- "Keep the screen awake" holds off the screen saver everywhere except in the pause, not only while playing.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 485 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the mouse pointer, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 729 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, filled and outlined text |
| `src/core.h` | 42 | helpers: random numbers, interpolation |
| `src/game.h` | 204 | interfaces of the modules: drawing helpers, terrain, levels, simulation, sprites, screens |
| `src/draw.cpp` | 184 | drawing helpers, wooden boards, leafy buttons, sliders, pointer, selection frame, convex clipping |
| `src/terrain.cpp` | 253 | themes, value noise, building a level's ground, colours, the smooth painting, digging, bricks |
| `src/levels.cpp` | 220 | the twenty levels with their solutions |
| `src/sim.cpp` | 275 | the simulation: release, walking, falling, the eight jobs, blasts, hazards, the exit, the clock |
| `src/sprites.cpp` | 269 | the mosslings in thirteen poses, the hatch and the door |
| `src/play.cpp` | 576 | the play field (sky, hills, scenery, hazards, ground, mosslings), the panel with the job icons, the minimap, input, pause menu |
| `src/ui.cpp` | 443 | title, level choice, level intro, results, options, help, menu backdrop |
| `src/test.cpp` | 95 | autopilot with the stored solutions, still scene |
| `src/synth.h` `.cpp` | 775 | the Web Audio synthesizer: parameters, oscillators, filters, voices, reverb, echo, compressor, songs and effects |
| `src/audio.h` `.cpp` | 207 | miniaudio setup, the synthesizer as a node, spoken lines, volumes |
| `src/input.h` `.cpp` | 262 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and progress |
| `src/states.h`, `src/prof.h` | 51 | state machine interface, section timer for the test mode |
| `tools/make_voice.py` | 57 | records the spoken lines with the Kokoro speech model |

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
./build/mosslingmarch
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
| `packaging/ci/linux.sh` | `dist/MosslingMarch-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/MosslingMarch-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\MosslingMarch-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/MosslingMarch-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_MosslingMarch`.

## Test Mode
`mosslingmarch --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start from any screen or level; an autopilot can play.

Examples:
```
mosslingmarch --test --solve
mosslingmarch --test --level 1 --auto --seconds 2000 --every 600 --shot frame.png
mosslingmarch --test --level 14 --scene --seconds 0.05 --shot scene.png
```

| Option | Effect |
|:-|:-|
| `--solve` | plays the stored solution of every level without screens and prints the mosslings home and the ticks per level (the same numbers as in the browser) |
| `--state` | screen to start from (`title`, `levels`, `intro`, `options`, `help`, `results`) |
| `--level N` | plays level N (with `--state`: shows that level) |
| `--auto` | the autopilot gives the jobs of the stored solutions, follows the mosslings with the camera and goes on to the next level |
| `--scene` | a still scene of `--level` with mosslings in eight poses: the same as in the browser comparison |
| `--unlock` | opens all levels (kept in the settings) |
| `--seed N` | fixed random numbers |
| `--press KEY@sec` | presses a key at that time (for example `Escape@3`) |
| `--click X,Y@sec`, `--move X,Y@sec`, `--hold X,Y@sec`, `--release @sec` | clicks, moves, presses or releases the mouse at that time |
| `--song NAME`, `--sfx NAME@sec,...`, `--jingle NAME` | plays a song, effects or a jingle (to record them) |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

With the environment variable `ML_AUDIO_WAV=file.wav` the test run records its sound into a file. `ML_SAY_LOG=1` prints every spoken line and whether a recording exists.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Font Fredoka: SIL Open Font License 1.1 (`data/fonts/OFL-Fredoka.txt`).
- Spoken lines: recorded with the Kokoro speech model (Apache License 2.0).
