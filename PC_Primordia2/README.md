# PRIMORDIA 2 - The Second Evolution
PRIMORDIA 2 is a vertically scrolling shoot'em-up for Linux, Windows and macOS. The Astral Seed, a seed from the stars that was beaten once, has woken again and tears time rifts into every age of the earth's history. As the pilot of the last time fighter of the Chronos Institute you fly through eight ages, from the primeval ocean to the stars, to stop it. Between the battles Krix, the trader of all ages, sells you everything a ship can carry. The game is a tribute to the Amiga classic Xenon 2 Megablast; this native version is a rewrite of the [browser game](https://wagiminator.github.io/games/primordia-2/) in C++ and uses its original graphics, music, sounds and voices.

- Eight stages in eight ages of evolution, each with a huge end boss, story, ending sequence and credits
- Krix' trading post in the middle and at the end of every stage: 17 items, buy and sell
- Weapon add-ons that all fire at the same time: side and rear shots, cannon, laser, homing missiles, electro balls, drones, mines, zapper and rapid fire, plus speed and armour
- Fixed obstacles, enemies from the sides and from behind with warning arrows in the later ages
- Parallax backgrounds, walls with decorations and bitmap graphics in the style of the Amiga, glowing particles and explosions
- Sampled breakbeat soundtrack, sampled effects and a spoken announcer, trader and professor
- Keyboard, mouse and gamepad, highscore table with name entry, hidden cheat
- Sharp on large screens: texts, glows and effects are drawn at the resolution of the screen, up to 2560×1440, and the pixel art stays crisp.
- Lean native program: about 40 MB of memory at 1280×720 (100 MB at 2560×1440), a few milliseconds of CPU time per frame, no browser engine

![primordia2_title.png](documentation/primordia2_title.png)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [Primordia2-1.0.0-x64-setup.exe](binaries/Primordia2-1.0.0-x64-setup.exe) | run the installer; it installs for the current user without admin rights and adds "Primordia 2" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [Primordia2-1.0.0-x64-portable.zip](binaries/Primordia2-1.0.0-x64-portable.zip) | unpack anywhere and start `primordia2.exe`. Settings and highscores are kept in `Primordia2-Data` next to it as long as `portable.txt` is there. |
| Linux | [Primordia2-1.0.0-linux-x86_64.tar.gz](binaries/Primordia2-1.0.0-linux-x86_64.tar.gz) | `tar xzf Primordia2-1.0.0-linux-x86_64.tar.gz` and start `Primordia2-1.0.0-linux-x86_64/primordia2`. Needs glibc 2.38 or newer. |
| Linux | `Primordia2-1.0.0-x86_64.flatpak` | `flatpak install --user Primordia2-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.Primordia2`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `Primordia2-1.0.0-macos-arm64.zip` | unpack and move "Primordia 2" into Applications. The app is not notarized: open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Move | arrow keys or `W` `A` `S` `D` | the ship follows the pointer | left stick or D-pad |
| Fire (hold) | `Space`, `J`, `Z` or `Y` | left button | `A` or right trigger |
| Smart bomb | `C`, `L`, `B`, `X` or `Shift` | right button | `B`, `X`, `Y`, shoulder buttons or left trigger |
| Pause menu | `P` or `Esc` | | `Start` |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `M` | | |

In the menus: up/down to choose, left/right to change a value, `Enter`/`Space`/fire to confirm, `Esc`/`Backspace` to go back, or simply point and click. The game starts in fullscreen; the choice of fullscreen or window is remembered.

## The Game
Destroyed enemies leave golden credits, capsules and bubbles carry power-ups. Enemy shots and collisions cost energy, the walls push the ship back and hurt, and the ship is lost when the energy bar is empty. Losing a ship also costs one level of the blaster and one add-on. Every 60,000 points give an extra ship. A stage has two halves: after the first one Krix opens his trading post, at the end of the second one the boss of the age appears. Destroying at least 75 % (7,500 points) or 90 % (15,000 points) of the enemies of a stage gives a hunter bonus.

| Stage | Age | Boss |
|:-:|:-|:-|
| 1 | Primeval Ocean | AMMONEX - spiral of acid around its eye, aimed fans, spawns ammonites, rings of fire |
| 2 | Fossil Depths | OSSARIUS - fans of bones from its jaw, two eye beams that follow you, swarms of flies |
| 3 | Spore Jungle | VENOMBLOOM - shielded by orbiting spore guards, poisonous vine lanes, spore pods |
| 4 | Bio Core | THE OVERMIND - two claw arms shield the brain, violet spirals, a tracking beam, darters |
| 5 | Ice Age | MAMMOTHRAX - vulnerable only with open mouth, ice shard rain, tusk lasers, stalkers |
| 6 | Ember Age | PYRODRAKE - shielded by cinders, magma slams from the walls, rain of embers |
| 7 | Machine Age | THE IRON COLOSSUS - reactor behind hatch doors, gun turrets, seeker mines, triple lasers |
| 8 | Star Seed | THE ASTRAL SEED - four shield generators, laser fans, rings with gaps, homing plasma |

From the Ice Age on, skimmers cross the screen from the sides, stalkers rise from behind, hornets attack from every edge, saw discs race along the walls and gates, spurs and blocks narrow the way; red arrows at the edge warn of enemies from outside the screen.

![primordia2_ocean.png](documentation/primordia2_ocean.png)

## Capsules
| Capsule | Effect |
|:-:|:-|
| `P` | power up: one more level for the blaster (5 levels), afterwards bonus points |
| `W` | a random weapon add-on or the next level of one |
| `S` | speed up (3 levels) |
| `H` | repairs 40 energy |
| `B` | one more smart bomb (max. 5) |
| `O` | overdrive: all weapons at full power for 15 seconds |

## Krix' Trading Post
Choose an item with the arrow keys or the mouse and buy it with fire, `Enter` or a click. The bomb key, a right click or the SELL MODE button switch to selling: Krix pays half the price of the last level. LAUNCH starts the next half stage.

| Item | Price | Max | Effect |
|:-|-:|:-:|:-|
| Power Up | 3,000 / 6,000 / 10,000 / 15,000 | 5 | more barrels for the blaster |
| Side Shot | 4,000 / 7,000 | 2 | shots to the left and right, level 2 adds diagonal shots |
| Rear Shot | 3,000 / 5,000 | 2 | protects the tail, level 2 fires a spread |
| Cannon | 6,000 / 9,000 / 13,000 | 3 | slow heavy shells that pierce several enemies |
| Laser | 7,000 / 11,000 / 16,000 | 3 | fast piercing beams, up to three emitters |
| Homing Missiles | 8,000 / 12,000 / 16,000 | 3 | missiles that seek the nearest enemy |
| Electro Balls | 6,000 / 10,000 | 2 | balls that orbit the ship, burn enemies and block shots |
| Drones | 7,000 / 11,000 | 2 | escorts that follow your path and fire along |
| Mines | 4,000 / 7,000 | 2 | proximity mines dropped behind the ship |
| Zapper | 9,000 / 14,000 | 2 | lightning to the nearest enemy, level 2 jumps on |
| Rapid Fire | 5,000 / 9,000 | 2 | all guns fire 15 % faster per level |
| Speed Up | 2,000 / 3,500 / 5,000 | 3 | faster ship |
| Armour | 5,000 / 8,000 | 2 | +30 maximum energy per level |
| Health | 2,000 | - | repairs the ship completely |
| Smart Bomb | 3,000 | 5 | destroys all enemy shots and damages everything on screen |
| Overdrive | 12,000 | 1 | all weapons at full power for the first 20 seconds of the next stage |
| Extra Life | 15,000 | 9 | one more ship |

![primordia2_shop.png](documentation/primordia2_shop.png)

## Options and Files
The options menu sets the music and sound effect volume, switches the voices, screen shake, scanlines (off by default) and fullscreen. Settings and the top 10 highscores are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/primordia2/` (Flatpak: `~/.var/app/io.github.wagiminator.Primordia2/data/wagiminator/primordia2/`) |
| Windows | `%APPDATA%\wagiminator\primordia2\` (portable version: `Primordia2-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/primordia2/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

The screen saver is held off everywhere except in the pause (gamepad input does not reset it).

## Hidden Cheat
Type `BITMAP` (or press up, up, down, down, left, right, left, right, B, A on a gamepad). A jingle confirms it; the same input switches it off again. Your ship is invulnerable and the trading post is free, but the run counts as cheated: no hunter bonus and no highscore. During the game `G` (or Select on a gamepad) ends the current stage.

![primordia2_mammothrax.png](documentation/primordia2_mammothrax.png)

# How it Works
## Architecture
The browser version is written for the HTML canvas: every frame is drawn with paths, gradients, images, text and additive blending. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Sound | Web Audio, `<audio>` | [miniaudio](https://miniaud.io/) |
| Settings, highscores | localStorage | `settings.txt` in the user's data folder |

The canvas layer offers the current path, `save`/`restore`, transformations, global alpha, the composite operations the game uses (`lighter`, `source-atop`, `destination-in`), linear and radial gradients in user space, images with source rectangles and pixel-art scaling, text with alignment and baselines (symbols missing in the game fonts come from a fallback font) and `shadowBlur` glows behind text. Two details differ from the canvas and are handled inside the layer: Blend2D describes a radial gradient with the end circle as main circle and the start circle as focal circle, and it only clips to rectangles, so the one rounded picture frame of the game is cut out of a small off-screen picture.

## Rendering
The game draws every frame on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); if drawing a frame takes most of the frame's time, the resolution goes down in steps. The pixel art stays crisp: it is scaled without smoothing, as in the browser. SDL uploads the picture as a texture, the graphics card scales it to the window or screen and lays the optional scanlines over it as thin rectangles. Screen shake moves and slightly zooms the picture, a flash is a coloured overlay. The main loop runs the game in fixed steps of one display frame (60, 120 or 144 Hz, measured at runtime as in the browser) and waits for vsync; if vsync is not available, a frame limiter takes over.

To keep the CPU time low, everything that does not change is prepared once:
- Large pictures drawn axis-aligned at a fixed size (parallax layers, side panels, bosses, the trading post) are scaled once and then copied 1:1.
- The side panels with their glass screens and the logo are composed once; only the values are drawn every frame.
- Texts are rendered once into small pictures and reused while they stay the same; glowing texts keep their blurred shadow.
- Glows are 64×64 radial gradients per colour, created on first use.
- Only the layers of the two ages used last are kept in memory (all eight during the ending).

Measured on one core of a small cloud machine: 3 to 4 ms per frame in normal play, up to 9 ms in the heaviest boss fights with all weapons; on a desktop PC it is about half of that.

## Sound
Effects and voices are decoded once and kept in their original compact format (16 bit, mostly mono); the music is streamed from the MP3 files and loops with a cross-fade as in the browser. Effects and voices pass a compressor that follows the measured curve of the browser's compressor with the game's settings, the music bypasses it. A few menu and bomb sounds exist only as synthesizer code in the browser version; they were rendered once with that code into WAV files.

## Game Data
The `data` folder holds the original bitmaps (`spr`, `bg`), the music (`music`) and the effects and voices (`sfx`, taken out of `js/sfx.js`). Everything the browser version creates at runtime is exported once from it with `tools/export_assets.py` (headless Chromium): the sprites drawn by code, the baked and darkened parallax layers, the wall textures, smoke and vignette (`gen`) and the synthesizer effects. The fonts Orbitron and Rajdhani and the fallback font DejaVu Sans are cut down to the characters the game uses.

![primordia2_astral_seed.png](documentation/primordia2_astral_seed.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 405 | window, main loop with fixed steps, adaptive resolution, scaling, scanlines, fullscreen, frame limiter, cheat input, test mode |
| `src/canvas.h` `.cpp` | 596 | canvas-like 2D layer on Blend2D: paths, gradients, images, text with fallback font, glow shadows, picture and text caches |
| `src/core.h` | 73 | helpers: random numbers, interpolation, hash and noise functions, colour type |
| `src/gfx.h` `.cpp` | 581 | sprites and their white flash versions, glows, parallax layers, walls with decorations, particles and explosions |
| `src/world.h` `.cpp` | 1494 | stages 1-4: levels, player ship and all weapons, enemies, attack patterns, pickups, the first four bosses, drawing of the playfield |
| `src/deep.cpp` | 736 | stages 5-8: new enemies, obstacles, warning arrows, laser lines and the last four bosses, themes of the later ages |
| `src/ui.cpp` | 1216 | title, story, options, controls, highscores, trading post, HUD, pause, game over, ending sequence, victory, name entry |
| `src/audio.h` `.cpp` | 332 | music with cross-fades, effects, voices, compressor, volume levels |
| `src/input.h` `.cpp` | 209 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 51 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 116 | exports graphics and sounds from the browser version |

Folders in `sources`: `data` (game data), `third_party/miniaudio`, `packaging/icons` (icon drawn as SVG and framed with `frame.py`), `packaging/windows` (installer script, resources), `packaging/flatpak` (manifest, desktop entry, AppStream metadata, build script), `packaging/macos` (Info.plist) and `packaging/ci` (build scripts for the packages).

# Building
## Program
You need [CMake](https://cmake.org/) 3.16 or newer, a C++17 compiler and git. SDL3 and Blend2D are used if CMake finds them, otherwise they are downloaded from GitHub and built along; miniaudio is included.

**Linux** (Debian/Ubuntu; other distributions have packages with similar names):
```
sudo apt install build-essential cmake ninja-build git pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev
cd sources
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/primordia2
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
The `data` folder is copied next to the program after the build. `cmake --install build` installs the program, the data, the desktop entry, the icons and the AppStream metadata (Linux).

## Packages
| Script | Result |
|:-|:-|
| `packaging/ci/linux.sh` | `dist/Primordia2-<version>-linux-x86_64.tar.gz` and the Flatpak (skip it with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/Primordia2-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\Primordia2-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/Primordia2-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all three on GitHub's machines and commits the packages into `binaries`.

## Test Mode
`primordia2 --test --state play --level 0..7 --half 0|1 --seconds 20 --fire --god --max --prof --shot frame.png` runs the game without a window in fixed 60 Hz steps (from the title, a stage, the trading post or the ending), holds fire, makes the ship invulnerable, gives all weapons, saves the last frame and prints the time per frame. `--window` starts the normal game in a window instead of fullscreen.

![primordia2_ending.png](documentation/primordia2_ending.png)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

SDL3 and Blend2D: zlib license. miniaudio: public domain / MIT No Attribution. Fonts: Orbitron and Rajdhani under the SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`), DejaVu Sans under the Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
