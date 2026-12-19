# SUNSET HIGHWAY
SUNSET HIGHWAY is a pseudo-3D arcade road racer for Linux, Windows and macOS. Pick a radio station, then drive a red convertible from Palm Beach along the coast, across deserts, canyons and mountain passes into the night. A fork waits at the end of every stage, and the road you choose decides the next landscape and which of the five goals you reach. The driver and his passenger comment on every bend, and they take it out on each other after a crash. The game is a homage to the 1986 arcade classic Out Run. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/sunset-highway/) in C++. It uses the original graphics, music, sounds and voices.

- Five rows of stages with a fork at the end of each. Keep left or right to choose: 15 stages in ten landscapes (beach, desert, forest, canyon, farmland, alps, volcano, city, autumn lake, sunset coast) at day, sunset or night.
- Curves, hills, traffic (cars, taxis, beetles, vans, trucks), checkpoints with extended time, a time limit, a route map, and five goals with their own little ending.
- Two gears (LOW pulls hard, HIGH is fast) with automatic or manual gearbox.
- Pixel art in a 640×360 frame buffer:
  - The traffic turns with the road and shows its flanks, and the convertible leans into the steering.
  - Parallax panoramas grow darker at sunset and at night.
  - Windmills, crowds, the flagman, seagulls, clouds and tumbleweeds are animated.
- Sound:
  - Three sampled radio stations to pick before the start (and during the race): latin fusion, city pop and synth rock.
  - A sampled engine whose pitch follows the revs, tyre squeal, off-road rumble and wind.
  - Voices for the two in the car and an announcer.
- Keyboard, mouse and gamepad (analog steering and triggers), highscore table with optional name entry, hidden cheat.
- Sharp on large screens: the menus and the HUD are drawn at the resolution of the screen, up to 2560×1440; the road keeps its 640×360 pixel look.
- Lean native program: about 55 MB of memory at 1280×720 (100 MB at 2560×1440), 3 ms of CPU time per frame, no browser engine.

![sunsethighway_title.png](documentation/sunsethighway_title.png)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [SunsetHighway-1.0.0-x64-setup.exe](binaries/SunsetHighway-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Sunset Highway" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [SunsetHighway-1.0.0-x64-portable.zip](binaries/SunsetHighway-1.0.0-x64-portable.zip) | Unpack anywhere and start `sunsethighway.exe`. Settings and highscores are kept in `SunsetHighway-Data` next to it as long as `portable.txt` is there. |
| Linux | [SunsetHighway-1.0.0-linux-x86_64.tar.gz](binaries/SunsetHighway-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf SunsetHighway-1.0.0-linux-x86_64.tar.gz` and start `SunsetHighway-1.0.0-linux-x86_64/sunsethighway`. Needs glibc 2.38 or newer. |
| Linux | `SunsetHighway-1.0.0-x86_64.flatpak` | Run `flatpak install --user SunsetHighway-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.SunsetHighway`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `SunsetHighway-1.0.0-macos-arm64.zip` | Unpack and move "Sunset Highway" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Steer | `←` `→` or `A` `D` | pointer left / right | left stick or D-pad |
| Accelerate | `↑`, `W` or `Space` | left button | `A` or right trigger |
| Brake | `↓`, `S` or `K` | right button | `B` or left trigger |
| Gear low/high (manual gearbox) | `Shift`, `X` or `G` | wheel or middle button | `X`, `Y` or shoulder buttons |
| Next radio station | `R` | | `Back` / `Select` |
| Pause menu | `P` or `Esc` | | `Start` |
| Fullscreen / window | `F` | | |
| Sound on/off | `M` | | |

In the menus:
- Up/down chooses an entry and left/right changes a value.
- `Enter`, `Space` or accelerate confirms; `Esc` or `Backspace` goes back.
- You can also point and click.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## The Race
Reach each checkpoint before the time runs out. The clock starts at 75 seconds, and every checkpoint adds about a minute. Speed gives points: the faster you drive, the more.

The road hurts in two ways:
- Palm trees, rocks, signs and buildings at the roadside throw the car into the air. The two fly out, sit dazed on the road and lose precious seconds.
- Running into traffic costs speed, or worse, at a big difference in speed.

Off the road the car slows down. In sharp curves it drifts outwards unless you ease off.

At the end of every stage the road splits. Stay left or right until the fork locks your choice. The sign and the names at the top of the screen tell you where each road leads.

At the goal, every second left is worth 20,000 points, plus 100,000 for reaching it.

![sunsethighway_fork.png](documentation/sunsethighway_fork.png)

## The Route
| Stage | Landscapes |
|:-:|:-|
| 1 | Palm Beach |
| 2 | Cactus Flats · Pine Valley |
| 3 | Red Canyon · Windmill Fields · Glacier Pass |
| 4 | Lava Ridge (sunset) · Neon City (night) · Maple Lake (sunset) · Sunset Coast (sunset) |
| 5 | Ember Desert (night) · Midnight Boulevard (night) · Harvest Moon (night) · Summit Lodge (sunset) · Paradise Bay (sunset) |

Each of the five landscapes of the last stage ends in its own goal scene: a campfire under the stars, a dance on the boulevard, a cow that tries to reach the moon, a snowball fight at the lodge, and a handbrake someone forgot at the bay.

![sunsethighway_autumn.png](documentation/sunsethighway_autumn.png)

![sunsethighway_night.png](documentation/sunsethighway_night.png)

## Radio
Before the start you pick one of three stations on the dashboard radio:
- FM 88.5 Coastline Cruise
- FM 95.7 Palm Avenue
- FM 102.9 Breeze Rider

`R` (or `Back` on a gamepad) switches to the next station during the race; the pause menu can do it too.

![sunsethighway_radio.png](documentation/sunsethighway_radio.png)

## Options and Files
The options menu covers:
- music and sound effect volume
- voices
- gearbox (automatic or manual)
- scanlines (off by default)
- fullscreen

Settings and the top 10 highscores are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/sunsethighway/` (Flatpak: `~/.var/app/io.github.wagiminator.SunsetHighway/data/wagiminator/sunsethighway/`) |
| Windows | `%APPDATA%\wagiminator\sunsethighway\` (portable version: `SunsetHighway-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/sunsethighway/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

The screen saver is held off everywhere except in the pause (gamepad input does not reset it).

## Hidden Cheat
To switch it on:
- keyboard: type `HOTROD`
- gamepad: press up, up, down, down, left, right, left, right, B, A

A jingle confirms it, and the same input switches it off again. With the cheat on, the car passes through traffic and scenery. The race then counts as cheated: no points, no time bonus and no highscore.

![sunsethighway_goal_city.png](documentation/sunsethighway_goal_city.png)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Radio stations, jingles | `<audio>` elements that cross-fade at the loop point | [miniaudio](https://miniaud.io/), two streams per track that cross-fade the same way |
| Engine, tyres, effects, voices | Web Audio | miniaudio: looping samples whose speed follows the revs, filtered noise for rumble and wind |
| Settings, highscores | localStorage | `settings.txt` in the user's data folder |

The track is built with the same seeded random generator as in the browser, so every stage has the same curves, hills, scenery and traffic.

## Rendering
As in the original, the race is drawn into a 640×360 picture:
- The road is a classic pseudo-3D road made of segments. It is projected from back to front, with ground strips, rumble strips, asphalt and lane markings painted as separate layers so that no seams show. Hill crests hide what lies behind them.
- The scenery, traffic and the convertible are bitmaps scaled to their distance.
- Sunset and night tint the picture with a `multiply` overlay; lamps, neon signs and tail lights glow on top.

This picture is then blown up without smoothing, and the text of the menus and the HUD is drawn on top at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); if drawing a frame takes most of the frame's time, that resolution goes down in steps. SDL uploads the result as a texture; the graphics card scales it to the window or screen and lays the optional scanlines over it, one line per pixel row of the 640×360 picture.

The main loop runs the game in fixed steps of one display frame and waits for vsync. The step rate is 60, 120 or 144 Hz, measured at runtime as in the browser. If vsync is not available, a frame limiter takes over.

On a steep downhill the road can end below the horizon behind a crest; the rows between the panorama and the crest are filled with the ground colour.

The evening and night versions of the panoramas (the browser makes them with canvas filters) are computed once at start.

Measured on one core of a small cloud machine, a frame takes about 3 ms; on a desktop PC it takes less.

## Sound
- **Radio stations:** streamed from the MP3 files of the browser version. Every track is opened twice, and the two copies cross-fade at the loop point, as the browser does with two audio elements.
- **Engine and tyres:**
  - The engine and the tyre squeal are looping samples. Their speed and volume follow the revs, throttle and grip with the time constants of the browser version.
  - Off-road rumble and wind are filtered noise, as in the original.
- **Effects and voices:** decoded once and kept in their compact original format. They pass a compressor that follows the measured curve of the browser's compressor with the game's settings; the music bypasses it.
- **Synthesizer effects:** the menu sounds, the countdown beeps and a few others exist only as synthesizer code in the browser version. They were rendered once with that code into WAV files.
- **Not included:** the browser version's alternative synthesizer soundtrack.

## Game Data
The `data` folder holds:
- the original bitmaps (`spr`, `bg`)
- the radio stations and jingles (`music`)
- the engine, effects and voices (`sfx`, taken out of `js/sfx.js`)
- the synthesizer effects, rendered once from the browser version with `tools/export_assets.py` (headless Chromium), which also measured the compressor curve

Fonts: Press Start 2P and Rajdhani as in the browser version, plus DejaVu Sans and DejaVu Sans Mono. The DejaVu fonts supply the symbols (► ■ ♪) and the small monospace lettering of signs and speech bubbles.

![sunsethighway_volcano.png](documentation/sunsethighway_volcano.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 426 | window, main loop with fixed steps, adaptive resolution, scaling, scanlines, fullscreen, frame limiter, timers, cheat input, test mode |
| `src/canvas.h` `.cpp` | 736 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations (including `multiply`), images, text with fallback fonts |
| `src/core.h` | 73 | helpers: random numbers (the seeded generator of the browser version), interpolation, colour type |
| `src/gfx.h` `.cpp` | 321 | bitmaps, roadside sprites, the ten themes, panoramas for day, sunset and night, sky, sun, moon and clouds, fork signs, glows |
| `src/race.h` `.cpp` | 876 | route and track building, driving physics, gears, traffic, collisions, forks and checkpoints, the pseudo-3D renderer, the convertible and its two passengers, autopilot for tests |
| `src/ui.cpp` | 791 | title, options, controls, highscores, radio, race with HUD and pause menu, route maps, game over, the five goal scenes, name entry |
| `src/audio.h` `.cpp` | 426 | radio with cross-fading loops, jingles, engine and tyre loops, rumble and wind, effects, voices, compressor |
| `src/input.h` `.cpp` | 215 | keyboard, mouse and gamepad (analog triggers) with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 55 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 95 | exports graphics, sounds and music from the browser version |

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
./build/sunsethighway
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
| `packaging/ci/linux.sh` | `dist/SunsetHighway-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/SunsetHighway-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\SunsetHighway-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/SunsetHighway-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_SunsetHighway`.

## Test Mode
`sunsethighway --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start from the title, any menu, the race, the game over screen, a goal scene or the name entry.

Example:
```
sunsethighway --test --state race --auto --route LRRL --cheat --seconds 120 --every 30 --shot frame.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (for example `race`) |
| `--auto` | an autopilot drives; it keeps to the road and passes traffic |
| `--route LRRL` | how the autopilot takes the four forks (left or right) |
| `--cheat` | the cheat is on |
| `--col 0..4 --time T` | show the goal scenes |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

With the environment variable `SH_AUDIO_WAV=file.wav` the test run records its sound into a file.

`--window` starts the normal game in a window instead of fullscreen.

![sunsethighway_goal_beach.png](documentation/sunsethighway_goal_beach.png)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Fonts:
  - Press Start 2P and Rajdhani: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`).
  - DejaVu Sans and DejaVu Sans Mono: Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
