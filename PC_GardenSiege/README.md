# GARDEN SIEGE
GARDEN SIEGE is a comic tower defense game for Linux, Windows and macOS. Zombies walk in from the street, and your plants are all that stands between them and your house: plant them on the lawn, collect the sun they need, and hold every lane. The game is inspired by Plants vs. Zombies. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/garden-siege/) in C++. It uses the original painted graphics; the synthesizer that makes its music and sounds was ported to C++ as well.

- Adventure of 50 levels in five areas: Front Yard, Night Yard, Backyard Pool, Foggy Pool and Rooftop.
  - A new plant after most levels.
  - Special levels: Nut Bowling, Whack-a-Zombie, Little Big Trouble, Vasebreaker and Bungee Blitz.
  - A conveyor-belt level at the end of every area.
  - The final battle against Dr. Zed in his giant robot.
- 48 plants: shooters, catapults, mushrooms that sleep in daylight, nuts, mines, bombs, water and roof plants, and eight upgrades from the shop.
- 28 zombies and Dr. Zed, among them pole vaulters, screen doors, disco dancers, snorkelers, ice resurfacers, bobsled teams, dolphin riders, balloons, miners, pogo hoppers, bungee droppers, ladder carriers, basketball catapults and the Gargantuar with an imp on his back.
- 18 mini-games, 20 puzzles (Vasebreaker and I, Zombie, each with an endless mode) and 11 survival levels with an endless mode and a high score table.
- Almanac of all plants and zombies, Gus's garden shop with seed slots, upgrades, pool and roof cleaners.
- Painted comic sprites:
  - plants that sway, recoil when they shoot and crack when they are bitten;
  - zombies built from cut-out parts and moved by inverse kinematics, so that they walk, eat, carry doors, ladders and flags, ride dolphins and swing clubs.
- Sound:
  - a synthesized soundtrack with songs for every area, played live by the ported synthesizer and arranged into long forms with improvised solos;
  - about 50 sound effects;
  - a spoken announcer ("Ready. Set. Plant!", "A huge wave of zombies is approaching!").
- Mouse, keyboard and gamepad.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 80 MB of memory at 1280×720 (110 MB at 2560×1440), 1 to 4 ms of CPU time per frame, no browser engine.

![gardensiege_title.jpg](documentation/gardensiege_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [GardenSiege-1.0.0-x64-setup.exe](binaries/GardenSiege-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Garden Siege" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [GardenSiege-1.0.0-x64-portable.zip](binaries/GardenSiege-1.0.0-x64-portable.zip) | Unpack anywhere and start `gardensiege.exe`. Settings, progress and highscores are kept in `GardenSiege-Data` next to it as long as `portable.txt` is there. |
| Linux | [GardenSiege-1.0.0-linux-x86_64.tar.gz](binaries/GardenSiege-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf GardenSiege-1.0.0-linux-x86_64.tar.gz` and start `GardenSiege-1.0.0-linux-x86_64/gardensiege`. Needs glibc 2.38 or newer. |
| Linux | `GardenSiege-1.0.0-x86_64.flatpak` | Run `flatpak install --user GardenSiege-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.GardenSiege`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `GardenSiege-1.0.0-macos-arm64.zip` | Unpack and move "Garden Siege" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
Everything is done with one pointer: the mouse, or a cursor that the arrow keys and the gamepad move.

| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Click (collect sun, pick a packet, plant) | left button | `Enter` or `Space` | `A` |
| Move the cursor | move the mouse | arrows: tile by tile; up from the top row reaches the seed bank | left stick (free) or D-pad (tile by tile) |
| Pick a seed packet | click it | `1` … `0` | |
| Cycle seed packets | | `Q` / `E` | `LB` / `RB` (or the triggers) |
| Shovel | click the shovel | `S` | `X` |
| Collect all sun and coins | | `C` | `Y` |
| Cancel the packet or shovel | right button | `Esc` or `Backspace` | `B` |
| Pause menu | the Menu button | `P` or `Esc` | `Start` |
| Fullscreen / window | | `F` or `F11` | |
| Sound on/off | | `M` | |

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a Quit button.

## The Garden
Zombies walk in from the street on the right; stop them before they reach your house. Click the falling sun to collect it, pick a seed packet, then click a tile to plant it. Packets need time to recharge.

Every lane has one lawn mower as a last line of defense. Mushrooms sleep in daylight unless you wake them with a Wake Bean. On water, plant a Lily Raft first; on the roof, a Clay Pot. Straight shots from the left half of the roof hit the slope, so catapult plants work best up there. Coins dropped by zombies buy upgrades and seed slots in Gus's shop.

![gardensiege_day.jpg](documentation/gardensiege_day.jpg)

## The Areas
| Levels | Area | Lanes | Special |
|:-:|:-|:-:|:-|
| 1-1 to 1-10 | Front Yard | 5 | sun falls from the sky |
| 2-1 to 2-10 | Night Yard | 5 | no sun from the sky, graves, mushrooms are awake |
| 3-1 to 3-10 | Backyard Pool | 6 | two water lanes in the middle |
| 4-1 to 4-10 | Foggy Pool | 6 | night, fog over the right side of the lawn |
| 5-1 to 5-10 | Rooftop | 5 | plants need pots, the slope stops straight shots |

Level 5 of every area is a special level, level 10 is played with plants from a conveyor belt, and 5-10 is the battle against Dr. Zed. Freeze his fireballs with a Frostcap and melt his iceballs with a Fire Pepper.

![gardensiege_adventure.jpg](documentation/gardensiege_adventure.jpg)

![gardensiege_choose.jpg](documentation/gardensiege_choose.jpg)

![gardensiege_night.jpg](documentation/gardensiege_night.jpg)

![gardensiege_preview.jpg](documentation/gardensiege_preview.jpg)

![gardensiege_fog.jpg](documentation/gardensiege_fog.jpg)

![gardensiege_roof.jpg](documentation/gardensiege_roof.jpg)

![gardensiege_boss.jpg](documentation/gardensiege_boss.jpg)

## Plants
| Area | Plants |
|:-|:-|
| Day | Pea Popper, Sunbloom, Cherry Blast, Stone Nut, Spud Mine, Frost Popper, Snapjaw, Double Popper |
| Night | Puffcap, Dawncap, Fumecap, Grave Muncher, Swirlcap, Shycap, Frostcap, Doomcap |
| Pool | Lily Raft, Squasher, Trio Popper, Kelp Snare, Fire Pepper, Spikegrass, Torchstump, Tower Nut |
| Fog | Seacap, Lantern Bloom, Needle Cactus, Gust Clover, Twin Popper, Star Fruit, Gourd Shell, Magnetcap |
| Roof | Cabbage Catapult, Clay Pot, Corn Catapult, Wake Bean, Garlic Clove, Shield Leaf, Coin Flower, Melon Catapult |
| Shop (upgrades) | Twin Sunbloom, Quad Popper, Gloomcap, Reed Cat, Frost Melon, Gold Magnet, Spike Rock, Corn Cannon |

The almanac describes every plant and every zombie you have met.

![gardensiege_almanac.jpg](documentation/gardensiege_almanac.jpg)

![gardensiege_newplant.jpg](documentation/gardensiege_newplant.jpg)

## Mini-games, Puzzles and Survival
They unlock as the adventure goes on (mini-games and the shop at level 2-1, puzzles at 3-1, survival at 4-1).
- **Mini-games:** Nut Bowling, Slot Machine, Raining Seeds, Whack-a-Zombie, Column Gardening, Invisi-Ghouls, Nimble Zombies, Zombotany, Dark Stormy Night, Grave Danger, Little Big Trouble, Last Stand, Bobsled Bash, Dig It Up, Air Raid, Bungee Blitz, Pogo Party and Dr. Zed's Revenge.
- **Vasebreaker:** break the vases, plant what you find and stop the zombies inside.
- **I, Zombie:** the roles are swapped. Send zombies through a garden and eat the five brains.
- **Survival:** five flags (ten on hard) in every area, with new plants after each flag. Endless survival goes on until the zombies win; the flags survived go into the high score table.

![gardensiege_bowling.jpg](documentation/gardensiege_bowling.jpg)

![gardensiege_vase.jpg](documentation/gardensiege_vase.jpg)

![gardensiege_izombie.jpg](documentation/gardensiege_izombie.jpg)

## Gus's Shop
Gus sells:
- seed slots 7 to 10;
- the eight plant upgrades;
- pool cleaners and roof cleaners, which guard the water and roof lanes like lawn mowers.

![gardensiege_shop.jpg](documentation/gardensiege_shop.jpg)

## Options and Files
The options menu covers:
- music volume and effect volume
- voice on or off
- collecting sun and coins automatically
- keeping the screen awake (everywhere except in the pause)
- fullscreen
- unlocking everything, and resetting the progress

Settings, progress, coins, the top 10 of endless survival and the last name entered are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/gardensiege/` (Flatpak: `~/.var/app/io.github.wagiminator.GardenSiege/data/wagiminator/gardensiege/`) |
| Windows | `%APPDATA%\wagiminator\gardensiege\` (portable version: `GardenSiege-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/gardensiege/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![gardensiege_options.jpg](documentation/gardensiege_options.jpg)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music and effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings, progress, highscores | localStorage | `settings.txt` in the user's data folder |

## Rendering
The game is drawn on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); SDL uploads the picture as a texture and the graphics card scales it to the window or screen. If drawing a frame takes most of the frame's time, the resolution goes down in steps. The lawns and the fog and texts that stay the same are made once at that resolution and copied from there.

The sprites come from the painted atlas of the browser version:
- Every frame is cut out once and halved step by step (a mipmap chain). A sprite is drawn from the level just above its size on the screen.
- Tinted copies (slowed, hypnotized, asleep, the robot when it is hit) are made on first use, like the browser's source-atop canvases.
- Plants are single sprites that sway, recoil, swell before they explode, or change to a cracked picture when they are bitten.
- Zombies are built from cut-out parts (head, jaw, torso, upper arm, forearm, hand, thigh, shin): a two-bone inverse kinematics places the arms and legs for walking, eating and holding doors, ladders, flags, poles, pogo sticks and clubs.
- Every lawn is baked once from the painted area, the checkered tiles and the pool water.
- The fog is painted into a layer, the holes around the lanterns are cut out of it, and the layer is drawn over the lawn.

The simulation runs in fixed steps of 1/60 second, as in the browser; the picture is drawn once per display frame, by Blend2D with two worker threads. Measured on a small cloud machine with two cores, a frame takes 1 to 4 ms.

## Sound
The browser version has no sound files: its music and effects are built from oscillators, noise, filters and envelopes in Web Audio. `synth.cpp` reproduces this engine:
- **Voices:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's);
  - noise;
  - biquad filters with the formulas of the Web Audio specification;
  - frequency modulation for the bell-like lead.
- **Automation:** gain, frequency and filter curves with the Web Audio rules for set, linear, exponential and target events.
- **Effects:**
  - the generated noise reverb as an FFT convolution, with the normalization of the ConvolverNode;
  - the echo of the lead voices;
  - Chrome's DynamicsCompressor algorithm with the game's settings.
- **Songs:** the sequencer plays the songs of `audio.js` step by step: drums with fills, bass, arpeggio, pad, lead and a second voice. Songs with several parts run through a long form with intro, breaks, a drum break, solos that are improvised anew on every pass and a key change at the end. In a level, the area's song comes first and then the other songs of the same time of day.

Compared with Chrome, recorded offline with the original code, the songs and all sound effects match within about half a decibel in level and in every frequency band. The synthesizer takes a few percent of one CPU core.

The spoken lines were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`, with the low pitch the game asks the browser for. As in the browser, a new line interrupts the old one, and the voice can be switched off in the options.

## Game Data
The `data` folder holds:
- the painted sprite atlas, the five lawns and the pool water (`img`), converted from WebP to PNG by `tools/export_assets.py`, which also writes the frame table of `js/sprites.js` to `gen/frames.txt`;
- the spoken lines (`voice`, 15 short MP3 files with `index.txt`);
- the fonts.

Fonts:
- Luckiest Guy and Nunito, as in the browser version;
- two symbols (✓ ␣) from DejaVu Sans Bold.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The painted start screen is left out.
- The main menu has a Quit button next to "How to play".
- The announcer is a recording instead of the voice of the operating system.
- "Keep the screen awake" holds off the screen saver everywhere except in the pause.
- The mouse pointer is larger than the system's and drawn in the game's style (cream with a leaf-green stripe); the same pointer replaces the small arrow that keyboard and gamepad move.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 486 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the mouse pointer, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 730 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, filled and outlined text with fallback symbols |
| `src/core.h` | 42 | helpers: random numbers, interpolation, lists |
| `src/game.h` | 395 | plants, zombies, the boss, levels, board, screens: types and interfaces |
| `src/draw.cpp` | 241 | drawing helpers, buttons, panels, seed packets, the baked lawns, the fog |
| `src/gfx.cpp` | 563 | painted sprites with mipmaps and tints, plant animation, the zombie skeleton with inverse kinematics, items, shots, the robot of Dr. Zed |
| `src/plants.cpp` | 429 | all 48 plants and the two bowling nuts: stats and behaviour |
| `src/zombies.cpp` | 359 | all zombies: stats, special behaviour, Dr. Zed |
| `src/levels.cpp` | 394 | board geometry, areas, adventure, mini-games, puzzles, survival, wave generator, save game |
| `src/board.cpp` | 1936 | the board: planting, zombies, damage, shots, sun and coins, waves, special modes, play input, drawing, test autopilot and scenes |
| `src/ui.cpp` | 951 | title, adventure map, lists, seed chooser, play and pause, results, game over, almanac, shop, options, help, highscores, name entry |
| `src/synth.h` `.cpp` | 1031 | the Web Audio synthesizer: parameters, oscillators, filters, voices, reverb, echo, compressor, songs with their arrangement, effects |
| `src/audio.h` `.cpp` | 210 | miniaudio setup, the synthesizer as a node, spoken lines, volumes |
| `src/input.h` `.cpp` | 234 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings, progress and highscores |
| `src/states.h`, `src/prof.h` | 51 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 37 | converts the pictures of the browser version and writes the frame table |
| `tools/make_voice.py` | 58 | records the spoken lines with the Kokoro speech model |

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
./build/gardensiege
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
| `packaging/ci/linux.sh` | `dist/GardenSiege-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/GardenSiege-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\GardenSiege-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/GardenSiege-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_GardenSiege`.

## Test Mode
`gardensiege --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start from any screen or level; an autopilot can play.

Examples:
```
gardensiege --test --adv 3 --auto --seconds 120 --shot frame.png
gardensiege --test --unlock --surv s-pool --auto --god --seed 7 --seconds 1200 --every 600 --shot frame.png
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `adventure`, `list`, `almanac`, `shop`, `options`, `help`, `highscores`, `nameentry`); `--kind K` gives the list (`mini`, `puzzle`, `survival`) |
| `--adv N` | starts adventure level N (1 to 50) |
| `--mini ID`, `--puzzle ID`, `--surv ID` | starts a mini-game, puzzle or survival level by its id (for example `bowling`, `vase3`, `iz5`, `s-fog`, `endless`) |
| `--stage N` | a planted garden in adventure level N (9, 17, 27, 37 or 47) with zombies on the way, as in the pictures here |
| `--scene S` | a still scene to compare with the browser: `garden` (all plants), `zoo` and `zoo2` (all zombies) |
| `--unlock` | everything unlocked, and money to spend |
| `--auto` | an autopilot collects sun, picks seeds, plants, breaks vases and sends zombies |
| `--god` | zombies that reach the house vanish, and Dr. Zed loses health on his own |
| `--seed N` | fixed random numbers, so that a run can be repeated |
| `--press KEY@sec`, `--click X,Y@sec`, `--move X,Y@sec` | key presses and mouse clicks at given times, can be given several times |
| `--song NAME`, `--sfx NAME@sec,…` | plays a song or sound effects (with `GS_AUDIO_WAV`) |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

With the environment variable `GS_AUDIO_WAV=file.wav` the test run records its sound into a file. The test mode uses the normal settings file; set `XDG_DATA_HOME` (Linux) to keep test runs away from your progress.

`--window` starts the normal game in a window instead of fullscreen.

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
