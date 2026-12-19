# ALIEN ARMADA
ALIEN ARMADA is a retro alien-invasion shooter for Linux, Windows and macOS, in the spirit of the classic *Space Invaders*. Formations of pixel-art aliens march down from the sky, faster with every alien you shoot. Steer the cannon along the ground, hide behind the bunkers and stop them before they land. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/alien-armada/) in C++. Everything is drawn with code, as in the browser, and the synthesizer that makes its music and sounds was ported to C++ as well.

- Five worlds with animated backdrops:
  - Earth Orbit: a turning planet and a satellite;
  - Moon Base: scrolling craters and blinking domes;
  - Neon City: a striped synthwave sun, a skyline and a moving grid;
  - Asteroid Belt: tumbling rocks in a nebula;
  - Alien Hive: a wormhole spiral, pulsing veins and spores.
- Three waves per world, then a mothership with three attack patterns that gets faster and angrier as it loses health.
- Aliens grown from seeds as pixel art, with two animation frames and their own kind of shot in every world.
- The classics: the marching formation speeds up with the four-note beat, bunkers crumble under shots and under the aliens, a mystery UFO, an extra life every 20,000 points.
- Power-ups: double shot, rapid fire, shield, laser beam and bomb.
- Particle explosions, screen shake and retro scanlines.
- Sound:
  - a synthesized techno track for every world, the title, the motherships and the ending, played live by the ported synthesizer;
  - retro sound effects;
  - spoken announcements ("Warning! Mothership approaching!").
- A highscore list (Top Gunners); entering a name is optional.
- Keyboard, mouse and gamepad.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 20 MB of memory at 1280×720 (40 MB at 2560×1440), no browser engine.

![alienarmada_title.jpg](documentation/alienarmada_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [AlienArmada-1.0.0-x64-setup.exe](binaries/AlienArmada-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Alien Armada" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [AlienArmada-1.0.0-x64-portable.zip](binaries/AlienArmada-1.0.0-x64-portable.zip) | Unpack anywhere and start `alienarmada.exe`. Settings and highscores are kept in `AlienArmada-Data` next to it as long as `portable.txt` is there. |
| Linux | [AlienArmada-1.0.0-linux-x86_64.tar.gz](binaries/AlienArmada-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf AlienArmada-1.0.0-linux-x86_64.tar.gz` and start `AlienArmada-1.0.0-linux-x86_64/alienarmada`. Needs glibc 2.38 or newer. |
| Linux | `AlienArmada-1.0.0-x86_64.flatpak` | Run `flatpak install --user AlienArmada-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.AlienArmada`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `AlienArmada-1.0.0-macos-arm64.zip` | Unpack and move "Alien Armada" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Move | `←` `→` or `A` `D` | move the mouse | left stick / D-pad |
| Fire (hold) | `Space`, `X`, `K`, `C` or left `Ctrl` | left or right button | `A`, `B`, `X`, `RB` or `RT` |
| Pause menu | `Esc` or `P` | | `Start` |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `M` | | |

In the menus:
- The arrow keys, the D-pad or the left stick move from entry to entry; left and right change a value.
- `Enter`, `Space` or `A` chooses; `Esc` or `B` goes back.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a Quit button.

## The Invasion
Five rows of eleven aliens march from side to side and drop one step whenever they reach an edge. The fewer are left, the faster they march. They shoot from the lowest alien of a column, more often from the column above the cannon. You can have two shots in the air at once; a shot can cancel an alien shot. If the formation reaches the ground, you lose a life and it is pushed back up.

![alienarmada_preview.jpg](documentation/alienarmada_preview.jpg)

The bunkers stop shots from both sides and crumble a little with every hit; the aliens chew through them on the way down. Now and then a mystery UFO flies across the top: it is worth 50 to 300 points and always drops a power-up. Aliens drop one now and then as well. Clearing a wave quickly gives a time bonus.

| Power-up | Effect |
|:-|:-|
| D – Double shot | two shots side by side, for 10 seconds |
| R – Rapid fire | faster shots, up to five in the air, for 10 seconds |
| S – Shield | takes one hit |
| L – Laser | a beam that burns through everything above the cannon, for 5 seconds |
| B – Bomb | destroys the two lowest rows, hurts the mothership and clears all alien shots |

![alienarmada_asteroids.jpg](documentation/alienarmada_asteroids.jpg)

![alienarmada_laser.jpg](documentation/alienarmada_laser.jpg)

![alienarmada_orbit.jpg](documentation/alienarmada_orbit.jpg)

![alienarmada_moon.jpg](documentation/alienarmada_moon.jpg)

![alienarmada_hive.jpg](documentation/alienarmada_hive.jpg)

## The Motherships
After three waves the mothership of the world arrives. It flies from side to side, sinks lower as it loses health and fires in three patterns: a fan of orbs, a burst aimed at the cannon and a curtain of the world's own shots. Destroying it is worth 5,000 points times the world's number; the last one ends the game with a bonus of 30,000.

![alienarmada_warning.jpg](documentation/alienarmada_warning.jpg)

![alienarmada_mothership.jpg](documentation/alienarmada_mothership.jpg)

![alienarmada_hiveboss.jpg](documentation/alienarmada_hiveboss.jpg)

![alienarmada_ending.jpg](documentation/alienarmada_ending.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voices on or off
- fullscreen

The screen saver is held off everywhere except in the pause, because gamepad input does not reset it.

Settings and highscores are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/alienarmada/` (Flatpak: `~/.var/app/io.github.wagiminator.AlienArmada/data/wagiminator/alienarmada/`) |
| Windows | `%APPDATA%\wagiminator\alienarmada\` (portable version: `AlienArmada-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/alienarmada/` |

More entries in this file:
- `maxFps=60` limits the frame rate on fast displays to save CPU time.
- `renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![alienarmada_pause.jpg](documentation/alienarmada_pause.jpg)

![alienarmada_options.jpg](documentation/alienarmada_options.jpg)

![alienarmada_controls.jpg](documentation/alienarmada_controls.jpg)

![alienarmada_gameover.jpg](documentation/alienarmada_gameover.jpg)

![alienarmada_nameentry.jpg](documentation/alienarmada_nameentry.jpg)

![alienarmada_highscores.jpg](documentation/alienarmada_highscores.jpg)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music and effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings and highscores | localStorage | `settings.txt` in the user's data folder |

## Pixel Art from Seeds
The aliens are not drawn by hand: every alien type grows from a number. A small random generator (xorshift, the same as in the browser) fills the left half of an 11×8 grid with a chance that depends on the row, the middle columns are filled in, lonely pixels are removed and the half is mirrored. The second animation frame moves the legs. Every sprite is "baked" once into a small picture with a dark outline, a light top edge and a shaded bottom edge, exactly as in the browser, so that the same number gives the same alien to the pixel. The motherships grow the same way from an oval with noise, the bunkers are grids of cells that are baked again when a shot takes some away.

The game runs in fixed steps of 1/60 second, as in the browser.

## Rendering
The picture is drawn on the CPU – by Blend2D with two worker threads – in the game's 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440, the browser version's limit. The graphics card only scales it to the screen. The pixel sprites are scaled without smoothing, as in the browser, so that their pixels stay sharp. If drawing a frame takes most of the frame's time, the resolution goes down in steps. Measured on a small cloud machine with two cores, a frame takes 1 to 2 ms at 1280×720 and 3 to 5 ms at 2560×1440; a usual desktop computer is several times faster. Texts that stay the same are rasterized once at that resolution and copied from there.

The browser clips the planets and the synthwave sun to circles; Blend2D clips only to rectangles, so the shapes inside are cut as polygons against the circle instead, with the same result. The hit flash of the motherships (`filter: brightness(3)`) is a brightened copy of the sprite, made once.

## Sound
The browser version has no sound files: its music and effects are built from oscillators, noise, filters and envelopes in Web Audio. `synth.cpp` reproduces this engine:
- **Voices:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's);
  - a plucked lead and soft pads;
  - noise;
  - biquad filters with the formulas of the Web Audio specification.
- **Automation:** gain, frequency and filter curves with the Web Audio rules for set, linear, exponential and target events.
- **Effects:**
  - the generated noise reverb as an FFT convolution, with the normalization of the ConvolverNode;
  - the echo of the lead voice;
  - Chrome's DynamicsCompressor algorithm with the game's settings.
- **Songs:** the sequencer plays the eight songs of `sound.js` step by step: drums, bass, arpeggio, pad and lead.

Compared with Chrome, recorded offline with the original code, every song matches within a few tenths of a decibel in level (the mothership song within 1.1 dB in one frequency band), and the effects within a few tenths of a decibel.

The spoken announcements were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`, with the low pitch the game asks the browser for. The voices can be switched off in the options.

## Game Data
The `data` folder holds:
- the spoken announcements (`voice`, 22 short MP3 files with `index.txt`);
- the fonts Press Start 2P and Rajdhani (500, 600 and 700), as in the browser version, and a few arrows and symbols from DejaVu Sans Bold, which the browser takes from a system font;
- the window icon.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The start screen ("Press any key") is left out.
- The main menu has a Quit button.
- The spoken announcements are recordings instead of the voice of the operating system.
- The right mouse button fires, as the help says. The browser version checks the middle button instead.
- Left `Ctrl` fires, as the game's key list intends. The browser version ignores every key while `Ctrl` is held.
- The screen saver is held off everywhere except in the pause, not only during a wave.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 439 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the secret, frame limiter, test mode |
| `src/canvas.h` `.cpp` | 767 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, filled and outlined text with a cache |
| `src/core.h` | 73 | helpers: random numbers, hash, interpolation |
| `src/game.h` | 47 | interfaces of the modules |
| `src/game.cpp` | 1056 | worlds, pixel sprites from seeds, the five backdrops, the formation, shots, bunkers, UFO, power-ups, motherships, HUD, wave intro, pause, game over, ending, autopilot and test scenes |
| `src/screens.cpp` | 357 | title, options, controls, highscores and name entry, the drawing helpers and menus |
| `src/synth.h` `.cpp` | 755 | the Web Audio synthesizer: parameters, oscillators, filters, voices, reverb, echo, compressor, songs and effects |
| `src/audio.h` `.cpp` | 203 | miniaudio setup, the synthesizer as a node, spoken announcements, volumes |
| `src/input.h` `.cpp` | 256 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 50 | state machine interface, section timer for the test mode |
| `tools/make_voice.py` | 59 | records the spoken announcements with the Kokoro speech model |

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
./build/alienarmada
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
| `packaging/ci/linux.sh` | `dist/AlienArmada-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/AlienArmada-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\AlienArmada-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/AlienArmada-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_AlienArmada`.

## Test Mode
`alienarmada --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
alienarmada --test --world 1 --wave 1 --auto --seconds 600 --every 60 --shot frame.png
alienarmada --test --scene 4 --seconds 0.05 --shot scene.png
alienarmada --test --state highscores --scale 2 --shot scores.png
```

| Option | Effect |
|:-|:-|
| `--world N`, `--wave N` | starts a game in world N (1 to 5) at wave N (1 to 3, 4 = mothership) |
| `--auto` | an autopilot plays |
| `--cheat` | nothing hurts the cannon (points do not count, as with the secret) |
| `--scene N` | a still scene (1 to 5) as in the browser comparison |
| `--state` | screen to start from (`title`, `options`, `controls`, `highscores`, `nameentry`, `gameover`, `ending`) |
| `--seed N` | fixed random numbers |
| `--scale K` | draw at K times 1280×720 |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--song NAME`, `--sfx NAME@sec,...`, `--jingle NAME` | plays a song, effects or a jingle (to record them) |
| `--every N` | draw only every n-th frame |
| `--series S PREFIX` | save a picture every S seconds |
| `--shot frame.png` | where to save the last frame |

With the environment variable `AA_AUDIO_WAV=file.wav` the test run records its sound into a file. `AA_SAY_LOG=1` prints every spoken announcement and whether a recording exists, `AA_FPS=1` (normal run) the drawing time and resolution.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Fonts Press Start 2P and Rajdhani: SIL Open Font License 1.1 (`data/fonts/OFL-PressStart2P.txt`, `data/fonts/OFL-Rajdhani.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken announcements: recorded with the Kokoro speech model (Apache License 2.0).
