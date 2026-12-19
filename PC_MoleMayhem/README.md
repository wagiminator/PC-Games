# MOLE MAYHEM
MOLE MAYHEM is a turn-based artillery game for Linux, Windows and macOS, a homage to the classic *Worms*. Two to four teams of moles fight on a crumbling island, one turn at a time: with rockets, grenades, air strikes and grappling hooks they knock the other teams into the sea. Play against friends on one computer or against computer players at three levels. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/mole-mayhem/) in C++. Everything is drawn with code, as in the browser, and the synthesizer that makes its music and sounds was ported to C++ as well.

- Destructible islands, generated from noise in four landscapes (meadow, desert, arctic, volcano), with caves, floating rocks, barrels and mines. Every blast tears a crater and throws moles around; falls hurt, and the sea is deadly.
- Turn-based battles for 2 to 4 teams with 2 to 6 moles each, played by people on one computer or by computer players at three levels. A clock for every turn, a short retreat after the shot, a new wind every turn, crates with health or weapons from the sky, and in sudden death a rising sea.
- Seventeen weapons and tools:
  - bazooka (pushed by the wind) and homing missile;
  - grenade and cluster bomb (fuse 1–5 s);
  - shotgun (two shots) and baseball bat;
  - dynamite, mine and air strike;
  - drill, blowtorch and girder;
  - teleport, jetpack and grappling hook (swing, climb, let go);
  - skip turn and surrender.
- Computer players that fly every possible shot in advance with the game's own physics, weigh the damage to rivals against the damage to their own team and aim with an error that depends on their level.
- Sound:
  - a synthesized song for every landscape and for sudden death, played live by the ported synthesizer;
  - many sound effects;
  - spoken calls ("Digby, your turn", "Air strike!").
- Mouse, keyboard and gamepad, zoom and a map that can be dragged around. A computer match plays behind the menus.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 45 MB of memory at 1280×720 (80 MB at 2560×1440), no browser engine.

![molemayhem_title.jpg](documentation/molemayhem_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [MoleMayhem-1.0.0-x64-setup.exe](binaries/MoleMayhem-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Mole Mayhem" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [MoleMayhem-1.0.0-x64-portable.zip](binaries/MoleMayhem-1.0.0-x64-portable.zip) | Unpack anywhere and start `molemayhem.exe`. Settings are kept in `MoleMayhem-Data` next to it as long as `portable.txt` is there. |
| Linux | [MoleMayhem-1.0.0-linux-x86_64.tar.gz](binaries/MoleMayhem-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf MoleMayhem-1.0.0-linux-x86_64.tar.gz` and start `MoleMayhem-1.0.0-linux-x86_64/molemayhem`. Needs glibc 2.38 or newer. |
| Linux | `MoleMayhem-1.0.0-x86_64.flatpak` | Run `flatpak install --user MoleMayhem-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.MoleMayhem`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `MoleMayhem-1.0.0-macos-arm64.zip` | Unpack and move "Mole Mayhem" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Walk | `←` `→` | | left stick / D-pad |
| Aim | `↑` `↓` | | left stick / D-pad |
| Jump / back-flip | `Enter` / `Backspace` | | `A` / `B` |
| Fire (hold for power) | `Space` | | `X` |
| Weapons | `W` or `Tab` | right click | `Y` |
| Grenade fuse | `1` … `5` | | |
| Targets (air strike, teleport, girder, homing missile) | | click | move the pointer with the stick, `A` |
| Look around / zoom | `+` / `-` | drag the map / wheel | right stick / `LT` `RT` |
| Pause menu | `Esc` | | `Start` |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `M` | | |

With the grappling hook, left and right swing, up and down change the length, and jump lets go. With the jetpack, up gives thrust and fire again stops it. Girders turn with up and down or the mouse wheel.

In the menus:
- The arrow keys, the D-pad or the left stick move the pointer from button to button.
- `Enter` or `A` presses the button; `Esc` or `B` goes back.
- The volume sliders can be dragged, or moved with left/right.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a Quit button.

## The Battle
In your turn you move one mole and use one weapon, then you have a few seconds to run for cover. Explosions tear the ground apart and throw moles around; the water is deadly. The last team with moles left wins. Crates drop from the sky: white ones heal, wooden ones hold a weapon.

![molemayhem_preview.jpg](documentation/molemayhem_preview.jpg)

Bazooka and grenades fly further the longer you hold fire. The wind (bottom right) pushes rockets and air bombs. Grenades bounce and go off after their fuse. Homing missile and air strike need a click on the target first; teleport and girder go where you click.

![molemayhem_weapons.jpg](documentation/molemayhem_weapons.jpg)

| Weapon | In a team's kit | What it does |
|:-|:-|:-|
| Bazooka | unlimited | a rocket that the wind pushes; blows up on impact |
| Homing Missile | 1 | flies to the target you clicked |
| Grenade | unlimited | bounces, goes off after its fuse |
| Cluster Bomb | 3 | bursts into five bomblets |
| Shotgun | unlimited | two shots in one turn |
| Baseball Bat | 2 | sends a mole flying |
| Dynamite | 1 | drop it and run: the biggest blast |
| Mine | 2 | goes off when someone comes near |
| Air Strike | 1 | five bombs fall where you click |
| Drill | 2 | digs straight down |
| Blowtorch | 2 | burns a tunnel ahead |
| Girder | 2 | a beam for bridges and shields |
| Teleport | 2 | takes you anywhere |
| Jetpack | 1 | flies; does not end the turn |
| Grappling Hook | 5 | swing, climb, let go; does not end the turn |
| Skip Turn, Surrender | unlimited | |

![molemayhem_airstrike.jpg](documentation/molemayhem_airstrike.jpg)

![molemayhem_blast.jpg](documentation/molemayhem_blast.jpg)

![molemayhem_girder.jpg](documentation/molemayhem_girder.jpg)

## Match Setup
Every team can be played by a person, by the computer at three levels (easy, normal, hard) or left out. The setup also chooses the number of moles per team, their health, the time per turn, the island (or a random one), mines and when sudden death starts.

![molemayhem_setup.jpg](documentation/molemayhem_setup.jpg)

![molemayhem_desert.jpg](documentation/molemayhem_desert.jpg)

![molemayhem_arctic.jpg](documentation/molemayhem_arctic.jpg)

![molemayhem_volcano.jpg](documentation/molemayhem_volcano.jpg)

![molemayhem_results.jpg](documentation/molemayhem_results.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voices on or off
- keep the screen awake (the screen saver is held off everywhere except in the pause)
- fullscreen

Settings and the last match setup are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/molemayhem/` (Flatpak: `~/.var/app/io.github.wagiminator.MoleMayhem/data/wagiminator/molemayhem/`) |
| Windows | `%APPDATA%\wagiminator\molemayhem\` (portable version: `MoleMayhem-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/molemayhem/` |

More entries in this file:
- `maxFps=60` limits the frame rate on fast displays to save CPU time.
- `renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![molemayhem_pause.jpg](documentation/molemayhem_pause.jpg)

![molemayhem_options.jpg](documentation/molemayhem_options.jpg)

![molemayhem_help.jpg](documentation/molemayhem_help.jpg)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music and effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings | localStorage | `settings.txt` in the user's data folder |

## The Island and the Simulation
The island is a grid of 2400×1000 cells: a height profile from value noise, cut by caves, with a few floating rocks. Every cell gets its colour once – an outline where ground meets air, grass on top, strata, stones and a scorched rim around craters – and is painted again only where it changes. The browser's noise hash multiplies large numbers in double precision, which rounds; the native one does the same, so the same seed gives the same island to the pixel.

The simulation runs in fixed steps of 1/60 second, as in the browser: moles walk, climb small steps, fall and get hurt by long falls; projectiles bounce off the surface normal or blow up on impact; blasts carve the ground, hurt and push the moles and set off barrels and mines. Started with the same seed and the same actions, the native match ends up with every mole at the same place as in the browser.

The computer players think in steps spread over several frames, so that the game keeps running smoothly: for every weapon, direction, angle and strength they fly the shot with the game's physics and score where it lands.

## Rendering
The game has no pictures: the moles, crates, barrels, weapons, waves and the island's colours are drawn or computed by code, as in the browser. The picture is drawn on the CPU – by Blend2D with two worker threads – in the game's 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440, the browser version's limit. The graphics card only scales it to the screen. If drawing a frame takes most of the frame's time, the resolution goes down in steps. Measured on a small cloud machine with two cores, a frame of a match takes about 7 ms at 1280×720 and 24 ms at 2560×1440 – there the game would settle at a lower resolution; a usual desktop computer is several times faster. Texts that stay the same are rasterized once at that resolution and copied from there.

The body shading of the moles is clipped to their round body in the browser; Blend2D clips only to rectangles, so the shade and the belly are clipped as polygons instead, with the same result.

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
- **Songs:** the sequencer plays the eight songs of `audio.js` step by step: drums with claps, bass, arpeggio, pad and lead.

Compared with Chrome, recorded offline with the original code, every song matches within about half a decibel in level and in every frequency band, and the effects within a few tenths of a decibel.

The spoken calls were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`, with the raised pitch the game asks the browser for. As in the browser, a new call interrupts the old one, except the cries of hurt moles, which wait their turn. The voices can be switched off in the options.

## Game Data
The `data` folder holds:
- the spoken calls (`voice`, 46 short MP3 files with `index.txt`);
- the fonts Luckiest Guy and Nunito (700, 800 and 900), as in the browser version, and the infinity sign from DejaVu Sans Bold, which the browser takes from a system font;
- the window icon.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The start screen ("Click or press any key") is left out.
- The main menu has a Quit button.
- The spoken calls are recordings instead of the voice of the operating system.
- The mouse pointer is larger than the system's and drawn in the game's comic style; the same pointer shows when keyboard or gamepad move it.
- The computer match behind the menus has a match of its own. In the browser version it runs through the same simulation object as the game, so that opening the options or the help from the pause menu replaces the match being played with the computer match.
- The computer match behind the menus moves with the simulation in steps of 1/60 second; the browser version moves it once per drawn frame, so that it runs faster on screens with more than 60 Hz.
- In the options, keyboard and gamepad move the pointer one entry per press; the browser version moves it twice and skips every other entry.
- The scorched rim around a crater is drawn completely. The browser version updates only the inner part of it on the screen, until the area is painted again.
- The screen saver is held off everywhere except in the pause, not only during the match.
- The computer players think a fixed number of steps per frame instead of 6 ms per frame, so that test runs repeat exactly.
- There is no touch control; the help leaves out the touch line.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 492 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the mouse pointer, frame limiter, test mode |
| `src/canvas.h` `.cpp` | 730 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, filled and outlined text with a cache |
| `src/core.h` | 42 | helpers: random numbers, interpolation |
| `src/game.h` | 280 | interfaces of the modules: drawing helpers, island, simulation, computer players, moles, screens |
| `src/draw.cpp` | 184 | drawing helpers, comic panels and buttons, sliders, the pointer, the reticle, convex clipping |
| `src/terrain.cpp` | 263 | landscapes, value noise, the island generator, colours, craters, girders |
| `src/game.cpp` | 884 | the simulation: teams and turns, walking, jumping, falling, the seventeen weapons, projectiles, blasts, barrels, mines, crates, water, sudden death |
| `src/ai.cpp` | 205 | the computer players |
| `src/moles.cpp` | 136 | the moles, the weapons in their paws, graves, crates, barrels and mines |
| `src/play.cpp` | 570 | the match screen: sky, hills, clouds, water, the island, objects, effects, camera, HUD, weapon menu, input, pause menu |
| `src/ui.cpp` | 426 | title, match setup, results, options, help, the computer match behind the menus |
| `src/test.cpp` | 59 | still scenes for the comparison with the browser |
| `src/synth.h` `.cpp` | 830 | the Web Audio synthesizer: parameters, oscillators, filters, voices, wave shaper, reverb, echo, compressor, songs and effects |
| `src/audio.h` `.cpp` | 222 | miniaudio setup, the synthesizer as a node, spoken calls, volumes |
| `src/input.h` `.cpp` | 262 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings |
| `src/states.h`, `src/prof.h` | 51 | state machine interface, section timer for the test mode |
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
./build/molemayhem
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
| `packaging/ci/linux.sh` | `dist/MoleMayhem-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/MoleMayhem-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\MoleMayhem-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/MoleMayhem-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_MoleMayhem`.

## Test Mode
`molemayhem --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
molemayhem --test --match --level hard --seconds 600 --every 60 --shot frame.png
molemayhem --test --scene 3 --seconds 0.05 --shot scene.png
molemayhem --test --state setup --scale 2 --shot setup.png
```

| Option | Effect |
|:-|:-|
| `--match` | a match of four computer teams (`--level easy/normal/hard`, `--theme meadow/desert/arctic/volcano`, `--moles N`, `--human N`: team N is played by a person) |
| `--scene N` | a still scene (1 to 4) as in the browser comparison; prints the place of every mole |
| `--state` | screen to start from (`title`, `setup`, `options`, `help`, `results`) |
| `--seed N` | fixed random numbers |
| `--scale K` | draw at K times 1280×720 |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec`, `--hold X,Y@sec`, `--release @sec` | clicks, moves, presses or releases the mouse at that time |
| `--song NAME`, `--sfx NAME@sec,...`, `--jingle NAME` | plays a song, effects or a jingle (to record them) |
| `--every N` | draw only every n-th frame |
| `--series S PREFIX` | save a picture every S seconds |
| `--shot frame.png` | where to save the last frame |

With the environment variable `MM_AUDIO_WAV=file.wav` the test run records its sound into a file. `MM_SAY_LOG=1` prints every spoken call and whether a recording exists, `MM_FPS=1` (normal run) the drawing time and resolution.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Font Luckiest Guy: Apache License 2.0 (`data/fonts/LICENSE-LuckiestGuy.txt`); font Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-Nunito.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken calls: recorded with the Kokoro speech model (Apache License 2.0).
