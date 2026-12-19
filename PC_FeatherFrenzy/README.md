# FEATHER FRENZY
FEATHER FRENZY is a grouse-shooting arcade game for Linux, Windows and macOS. You have 90 seconds per hunting ground to shoot the grouse that fly across a wide panorama, peek out of hiding places or waddle over the meadow. Far birds score more than near ones, and every landscape hides bonus targets. Eight hunting grounds lead from the highland moor to a moonlit night where only your lamp lights the way. The game is inspired by Moorhuhn. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/feather-frenzy/) in C++. Everything is drawn with code, as in the browser, and the synthesizer that makes its music and sounds was ported to C++ as well.

- Eight hunting grounds: Highland Moor, Sunny Farmyard, Deep Pine Forest, Silver Lake, Castle Ruins, Snowy Valley, Autumn Village and Moonlit Moor.
- A panorama three screens wide with three parallax layers. Move the crosshair to the edge to look around.
- Grouse that fly, walk, peek out of windows, chimneys, haystacks and bushes, sit in balloons, rowing boats and gondolas, or dive past close to the screen.
- Bonus targets: a windmill, a scarecrow, a tractor, mushrooms, a beehive, a lighthouse, a church bell, a plane with a banner, shooting stars, golden grouse and more.
- Animals you must not shoot: sheep, cows, horses, a deer, a swan, a hare, a cat and an owl.
- A shotgun with eight shells: reload in time.
- Reach the goal score to open the next hunting ground; a top 10 list for every hunting ground.
- Sound:
  - a synthesized folk tune for every hunting ground, played live by the ported synthesizer;
  - about 40 sound effects;
  - a spoken announcer ("Go!", "Golden!", "Reload!").
- Mouse, keyboard and gamepad.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 45 MB of memory at 1280×720 (150 MB at 2560×1440), 3 to 8 ms of CPU time per frame, no browser engine.

![featherfrenzy_title.jpg](documentation/featherfrenzy_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [FeatherFrenzy-1.0.0-x64-setup.exe](binaries/FeatherFrenzy-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Feather Frenzy" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [FeatherFrenzy-1.0.0-x64-portable.zip](binaries/FeatherFrenzy-1.0.0-x64-portable.zip) | Unpack anywhere and start `featherfrenzy.exe`. Settings and highscores are kept in `FeatherFrenzy-Data` next to it as long as `portable.txt` is there. |
| Linux | [FeatherFrenzy-1.0.0-linux-x86_64.tar.gz](binaries/FeatherFrenzy-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf FeatherFrenzy-1.0.0-linux-x86_64.tar.gz` and start `FeatherFrenzy-1.0.0-linux-x86_64/featherfrenzy`. Needs glibc 2.38 or newer. |
| Linux | `FeatherFrenzy-1.0.0-x86_64.flatpak` | Run `flatpak install --user FeatherFrenzy-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.FeatherFrenzy`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `FeatherFrenzy-1.0.0-macos-arm64.zip` | Unpack and move "Feather Frenzy" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Aim | move the mouse | arrow keys | left stick or D-pad |
| Shoot | left button | `Space` or `Enter` | `A` or `RT` |
| Reload | right button | `R`, `Shift` or `Ctrl` | `B`, `X` or `LT` |
| Look left / right | move the crosshair to the edge of the screen | `A` / `D` or `Q` / `E` (or the crosshair at the edge) | right stick or `LB` / `RB` |
| Pause menu | | `Esc` or `P` | `Start` |
| Fullscreen / window | | `F` or `F11` | |
| Sound on/off | | `M` | |

In the menus:
- The arrow keys, the D-pad or the left stick move a hand pointer from button to button.
- `Enter`, `Space` or `A` presses the button; `Esc`, `Backspace` or `B` goes back.
- In the high score tables, `A` / `D`, `Q` / `E` or `LB` / `RB` switch the hunting ground.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a Quit button.

## The Hunt
A round lasts 90 seconds. After "3, 2, 1, Go!" the grouse fly across the panorama in three layers: far away, in the middle and close to you. Shoot them before they leave the screen. A shot that misses close to the ground startles the walking grouse nearby, and they take off.

![featherfrenzy_preview.jpg](documentation/featherfrenzy_preview.jpg)

| Target | Points |
|:-|-:|
| Far grouse | 25 |
| Middle grouse (flying or walking) | 10 |
| Near grouse (flying or walking) | 5 |
| Grouse peeking out of a hiding place | 25 |
| Golden grouse (rare, fast) | 75 |
| Grouse in a falling balloon's parachute | 25 |
| Grouse in a rowing boat or a gondola | 25 |
| Grouse diving past close to the screen | 15 |
| Balloon | 10 |
| Plane with a banner | 50 |
| Shooting star | 50 |
| Bonus targets of the landscape | 10 to 25 |
| An animal that is not a grouse | −25 |

Trees flush one or two grouse when you shoot into them. The gun holds eight shells; reloading puts them back one after the other and ends with the pump. A click on an empty gun gives only a click.

## Hunting Grounds
| | Hunting ground | Goal | Bonus targets | Animals | Specials |
|:-:|:-|-:|:-|:-|:-|
| 1 | Highland Moor | 400 | windmill, signpost, scarecrow | sheep | plane, balloon |
| 2 | Sunny Farmyard | 500 | weathervane, tractor | cow, horse | barn windows, apple tree, plane, balloon |
| 3 | Deep Pine Forest | 550 | three mushrooms, beehive | deer | hunting stand, pines, balloon |
| 4 | Silver Lake | 650 | lighthouse, buoy, signpost | swan | rowing boat, plane |
| 5 | Castle Ruins | 700 | three banners, suit of armour | horse | tower windows, battlements, plane, balloon |
| 6 | Snowy Valley | 750 | two snowmen | hare | white grouse, ski-lift gondolas, plane, snowfall |
| 7 | Autumn Village | 800 | church bell, clock, laundry, three pumpkins | cat | chimneys, falling leaves, balloon |
| 8 | Moonlit Moor | – | – | owl | darkness, glowing eyes, lanterns that light up, shooting stars |

From ground to ground the grouse fly faster, more of them are in the air at the same time, and golden grouse turn up more often. Reaching the goal score opens the next hunting ground; the last one is for the high score.

![featherfrenzy_levels.jpg](documentation/featherfrenzy_levels.jpg)

![featherfrenzy_moor.jpg](documentation/featherfrenzy_moor.jpg)

![featherfrenzy_forest.jpg](documentation/featherfrenzy_forest.jpg)

![featherfrenzy_lake.jpg](documentation/featherfrenzy_lake.jpg)

![featherfrenzy_castle.jpg](documentation/featherfrenzy_castle.jpg)

![featherfrenzy_winter.jpg](documentation/featherfrenzy_winter.jpg)

![featherfrenzy_village.jpg](documentation/featherfrenzy_village.jpg)

![featherfrenzy_night.jpg](documentation/featherfrenzy_night.jpg)

After the round the results show the grouse by kind, the specials, bonus targets and animals hit, the shots, hits and accuracy, and whether you reached the goal. A place in the top 10 of the hunting ground asks for your name.

![featherfrenzy_results.jpg](documentation/featherfrenzy_results.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voice on or off
- edge scrolling speed (slow, normal, fast)
- keep the screen awake (everywhere except in the pause)
- fullscreen
- reset scores and progress

Settings, the progress, the top 10 lists of all hunting grounds and the last name entered are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/featherfrenzy/` (Flatpak: `~/.var/app/io.github.wagiminator.FeatherFrenzy/data/wagiminator/featherfrenzy/`) |
| Windows | `%APPDATA%\wagiminator\featherfrenzy\` (portable version: `FeatherFrenzy-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/featherfrenzy/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![featherfrenzy_options.jpg](documentation/featherfrenzy_options.jpg)

![featherfrenzy_highscores.jpg](documentation/featherfrenzy_highscores.jpg)

![featherfrenzy_nameentry.jpg](documentation/featherfrenzy_nameentry.jpg)

![featherfrenzy_pause.jpg](documentation/featherfrenzy_pause.jpg)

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
The game has no pictures: every grouse, animal, tree and house is drawn with paths, as in the browser. It is drawn on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); SDL uploads the picture as a texture and the graphics card scales it to the window or screen. If drawing a frame takes most of the frame's time, the resolution goes down in steps. The painted layers of a level, the tartan borders, the level pictures and the darkness of the night and texts that stay the same are made once at that resolution and copied from there.

- Each hunting ground is a panorama of three layers – far, middle and near – that scroll at 30, 60 and 100 % of the camera's speed. The painted landscape of each layer (ridges, houses, trees, fences, heather) is drawn once when the round starts, into pictures 2,048, 2,816 and 3,840 pixels wide, as in the browser. Only the hunting ground being played and the moor of the menus are kept.
- The sky, the props (hiding places, bonus targets, animals), the grouse, the movers, feathers, dust, leaves and snow, the points and the HUD are drawn every frame.
- The night is a dark layer with soft holes for the lamp at the crosshair, the moon and the lit lanterns, cut out with radial gradients.
- Blend2D clips only to rectangles. The browser clips two things to curved shapes, which are built differently here with the same result: the yellow stripes of the balloon are computed as the parts of the ellipse between their edges, and the tartan border of the panels is painted into a picture and cut to its rounded shape once.
- The thumbnails of the level choice are rendered the first time the screen opens; the layers painted for them are then released again.

The simulation runs in fixed steps of 1/60 second, as in the browser; the picture is drawn once per display frame, by Blend2D with two worker threads. Measured on a small cloud machine with two cores, a frame takes 3 to 6 ms in daylight and about 8 ms at night.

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
- **Songs:** the sequencer plays the eleven songs of `audio.js` step by step: drums, bass, arpeggio, pad and lead.

Compared with Chrome, recorded offline with the original code, every song matches within about half a decibel in level and in every frequency band, and the effects within about the same (the ones made of noise differ a little from run to run, as in the browser).

The spoken lines were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`, with the lowered pitch the game asks the browser for. As in the browser, a new line interrupts the old one, and the voice can be switched off in the options.

## Game Data
The `data` folder holds:
- the spoken lines (`voice`, 7 short MP3 files with `index.txt`);
- the fonts: Lilita One and Nunito, as in the browser version, and three symbols (◀ ▶ ␣) from DejaVu Sans Bold;
- the window icon.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The start screen ("Click or press any key") is left out.
- The main menu has a Quit button.
- The announcer is a recording instead of the voice of the operating system.
- A grouse that is startled from the ground or flushed out of a tree climbs for the time the game gives it (one second, or 0.8 seconds from a tree). In the browser version it climbs on until it has left the screen, because the timer stays "true" once it is below zero, so that these grouse soon fly out of reach above the top of the screen.
- The backdrop of the menus moves with the simulation in steps of 1/60 second; the browser version moves it once per drawn frame, so that it runs faster on screens with more than 60 Hz.
- There is no touch control; the help leaves out the touch paragraph.
- "Keep the screen awake" holds off the screen saver everywhere except in the pause, not only while hunting.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 418 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 731 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, filled and outlined text with fallback symbols |
| `src/core.h` | 42 | helpers: random numbers, interpolation |
| `src/game.h` | 199 | interfaces of the modules: drawing helpers, sprites, levels, the round, screens |
| `src/draw.cpp` | 234 | drawing helpers, wooden buttons, tartan panels, landscape tools (ridges, pines, trees, clouds, tufts, houses, fences), crosshair, shells |
| `src/birds.cpp` | 253 | the grouse in all its poses and skins, parachute, the animals, plane, balloon, boat, gondola, shooting star, feathers |
| `src/scenes.cpp` | 755 | the eight hunting grounds: skies, painted layers, hiding places, bonus targets, trees, animals, movers |
| `src/game.cpp` | 931 | one round: camera, spawning, grouse, props, movers, shooting and hit tests, particles, the night, HUD, test scenes and autopilot |
| `src/ui.cpp` | 619 | title, level choice with thumbnails, pause, results, high scores, name entry, options, help, menu backdrop |
| `src/synth.h` `.cpp` | 821 | the Web Audio synthesizer: parameters, oscillators, filters, voices, reverb, echo, compressor, songs and effects |
| `src/audio.h` `.cpp` | 207 | miniaudio setup, the synthesizer as a node, spoken lines, volumes |
| `src/input.h` `.cpp` | 242 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 51 | state machine interface, section timer for the test mode |
| `tools/make_voice.py` | 54 | records the spoken lines with the Kokoro speech model |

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
./build/featherfrenzy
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
| `packaging/ci/linux.sh` | `dist/FeatherFrenzy-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/FeatherFrenzy-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\FeatherFrenzy-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/FeatherFrenzy-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_FeatherFrenzy`.

## Test Mode
`featherfrenzy --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start from any screen or hunting ground; an autopilot can hunt.

Examples:
```
featherfrenzy --test --level 2 --auto --seed 3 --seconds 100 --shot frame.png
featherfrenzy --test --level 6 --scene birds --seconds 0.05 --shot scene.png
featherfrenzy --test --state levels --unlock --shot levels.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (`title`, `levels`, `options`, `help`, `highscores`, `nameentry`) |
| `--level N` | starts a round on hunting ground N (with `--state nameentry` or `highscores`: shows that ground) |
| `--unlock` | opens all hunting grounds (kept in the settings) |
| `--scene birds` | a still scene of `--level` with grouse in all layers, a golden one, a walker, the plane, the balloon, a hit ring and points: the same as in the browser comparison |
| `--auto` | an autopilot hunts: it aims at the most valuable grouse on the screen, reloads when the gun is empty, and plays on from the results |
| `--seed N` | fixed random numbers, so that a run can be repeated |
| `--press KEY@sec` | presses a key at that time (for example `Escape@3`) |
| `--click X,Y@sec`, `--rclick X,Y@sec`, `--move X,Y@sec` | clicks, right-clicks or moves the mouse at that time |
| `--song NAME`, `--sfx NAME@sec,...`, `--jingle NAME` | plays a song, effects or a jingle (to record them) |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

With the environment variable `FF_AUDIO_WAV=file.wav` the test run records its sound into a file. `FF_SAY_LOG=1` prints every spoken line and whether a recording exists.

`--window` starts the normal game in a window instead of fullscreen.

![featherfrenzy_help.jpg](documentation/featherfrenzy_help.jpg)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Fonts:
  - Lilita One: SIL Open Font License 1.1 (`data/fonts/OFL-LilitaOne.txt`).
  - Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-Nunito.txt`).
  - DejaVu Sans Bold (symbols only): Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken lines: recorded with the Kokoro speech model (Apache License 2.0).
