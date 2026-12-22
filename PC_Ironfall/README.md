# IRONFALL
IRONFALL is a run-and-gun platformer for Linux, Windows and macOS, a tribute to *Turrican* and the great Amiga action games. A machine intelligence has swallowed a whole planet, and you put on the power suit to switch it off. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/ironfall/) in C++: rules, maps, enemies and bosses were ported line by line, with the same pixel art, music and voices.

- **Twelve huge stages in six worlds:** the canyons and caves of the Landing Zone, a crystal chasm with a drowned temple, a sunken city that you dive through, a living hive, a steel foundry, and the core of the machine with a flight on the jetpack.
- **Mazes to explore:** switches and gates, lifts, fans, belts, presses, force fields, crumbling ledges, false walls and hidden blocks. A map shows what you have seen and where the exit is.
- **Six bosses:** Iron Fist, Crystal Widow, Hive Mind, Titan Walker, the Dreadnought and the Overmind.
- **46 kinds of enemies.** Many of them live in one stage only.
- **Five weapons** in four strengths: spread shot, laser, rebound, flamer and homing missiles.
- **The suit's own tools:**
  - the lightning beam turns around you and reaches behind corners;
  - power lines sweep the whole screen;
  - as a gyroscope you are invincible, fit through low tunnels and drop mines.
- Pixel art with parallax backdrops, a title picture and an ending.
- Its own music for every stage, sound effects and a spoken announcer.
- Keyboard, mouse aiming or gamepad.
- Lean native program:
  - drawn at the resolution of the screen, up to 2560×1440;
  - CPU time per frame: about 1 ms at 1280×720 and 2 to 5 ms at 2560×1440;
  - no browser engine.

![ironfall_title.jpg](documentation/ironfall_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [Ironfall-1.0.0-x64-setup.exe](binaries/Ironfall-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Ironfall" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [Ironfall-1.0.0-x64-portable.zip](binaries/Ironfall-1.0.0-x64-portable.zip) | Unpack anywhere and start `ironfall.exe`. Settings, progress and highscores are kept in `Ironfall-Data` next to it as long as `portable.txt` is there. |
| Linux | [Ironfall-1.0.0-linux-x86_64.tar.gz](binaries/Ironfall-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf Ironfall-1.0.0-linux-x86_64.tar.gz` and start `Ironfall-1.0.0-linux-x86_64/ironfall`. Needs glibc 2.38 or newer. |
| Linux | `Ironfall-1.0.0-x86_64.flatpak` | Run `flatpak install --user Ironfall-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.Ironfall`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `Ironfall-1.0.0-macos-arm64.zip` | Unpack and move "Ironfall" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Run, aim, crouch | arrow keys or `WASD` | move: aim | left stick or D-pad, right stick aims |
| Jump (hold for higher) | `Space` or `K` | | `A` |
| Fire | `J`, `X` or `N` | left button | `X` or `RT` |
| Lightning beam (hold, turn with up and down) | `L` or `C` | right button | `Y` or `RB` |
| Power line | `I`, `V` or `B` | middle button | `LB` or `LT` |
| Gyroscope | `Shift`, `G` or `U` | wheel | `B` |
| Drop through a ledge | `↓` + jump | | down + `A` |
| Look up or down | hold `↑` or `↓` | | hold up or down |
| Boost under water | `Space` or `K` | | `A` |
| Map | `Tab` | | `Back` |
| Pause menu (open and close) | `Esc` or `P` | | `Start` |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `M` | | |

In the menus:
- Up/down chooses an entry, left/right changes a setting.
- `Enter`, `Space` or `A` confirms; `Esc` or `B` goes back.
- You can also point and click.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## Tips
- Red switches open gates. Shoot them; the map shows where they are.
- Diamond blocks, cracked rock and some empty places hide bonus items.
- The same weapon again makes it stronger, up to four times.
- 100 diamonds or 100,000 points give an extra life.
- Shoot the glowing part of a boss. The Overmind needs its hands destroyed first, the Dreadnought opens its core only for its big attacks.
- Supply capsules fall into the arena during long boss fights.

![ironfall_landing.jpg](documentation/ironfall_landing.jpg)

![ironfall_ridge.jpg](documentation/ironfall_ridge.jpg)

![ironfall_fist.jpg](documentation/ironfall_fist.jpg)

![ironfall_fall.jpg](documentation/ironfall_fall.jpg)

![ironfall_widow.jpg](documentation/ironfall_widow.jpg)

![ironfall_dive.jpg](documentation/ironfall_dive.jpg)

![ironfall_hive.jpg](documentation/ironfall_hive.jpg)

![ironfall_hivemind.jpg](documentation/ironfall_hivemind.jpg)

![ironfall_foundry.jpg](documentation/ironfall_foundry.jpg)

![ironfall_titan.jpg](documentation/ironfall_titan.jpg)

![ironfall_flight.jpg](documentation/ironfall_flight.jpg)

![ironfall_dreadnought.jpg](documentation/ironfall_dreadnought.jpg)

![ironfall_core.jpg](documentation/ironfall_core.jpg)

![ironfall_overmind.jpg](documentation/ironfall_overmind.jpg)

![ironfall_ending.jpg](documentation/ironfall_ending.jpg)

## Map, Menus and Progress
Five lives, and checkpoints in every stage. A stage you have reached can be started from the title menu at any time: STAGE < n >. The ten best scores are kept in the highscore list.

The options set the volumes, the announcer, the scanlines (off by default), the screen shake and the fullscreen mode. They can be opened from the pause menu, too.

![ironfall_map.jpg](documentation/ironfall_map.jpg)

![ironfall_pause.jpg](documentation/ironfall_pause.jpg)

![ironfall_options.jpg](documentation/ironfall_options.jpg)

![ironfall_controls.jpg](documentation/ironfall_controls.jpg)

## Files
Settings, progress and highscores are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/ironfall/` (Flatpak: `~/.var/app/io.github.wagiminator.Ironfall/data/wagiminator/ironfall/`) |
| Windows | `%APPDATA%\wagiminator\ironfall\` (portable version: `Ironfall-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/ironfall/` |

`maxFps=60` in `settings.txt` limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

# How it Works
## Architecture
| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Backdrops and the ground | HTML canvas | textures of the graphics card under the drawn picture |
| Pictures | WebP, decoded by the browser | the same WebP files, decoded with [simplewebp](https://github.com/MikuAuahDark/simplewebp) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Sound | Web Audio | a mixer with the same gains, loops and compressor (`audio.cpp`), played with [miniaudio](https://miniaud.io/) |
| Settings, progress, highscores | localStorage | `settings.txt` in the user's data folder |

## Rules
The rules run in fixed steps of 1/60 s and calculate in double precision, like JavaScript. They ask for random numbers in exactly the same order as the browser version.

That makes it possible to compare both games step by step: the original code runs in Node.js with the same random numbers and the same random player. Compared were
- all twelve stages, with every weapon,
- all 46 kinds of enemies,
- all six bosses, from the warning to the stage clear screen.

Positions, energy, shots, scores and the random numbers were the same. The only difference in about 100 runs was a rounding error in the last digits after two minutes in one of them.

## Rendering
One pixel of the graphics is two pixels of a 1280×720 picture, and nothing is ever smoothed.
- The backdrops and the ground lie on the graphics card and are moved there. Figures, shots, explosions and the HUD are drawn by Blend2D with two worker threads into a transparent picture above them. Lights are added without covering what is behind them.
- The ground is painted into chunks of 16×16 tiles, with edges, grass, shadows and dithered darkness in the depth of the rock. The next chunk is painted before it comes into view, and the 40 last used ones are kept.
- The breeds of the six worlds are the same sprites with shifted colours, calculated when an enemy first shows up.

The picture has the resolution of the screen or window, up to 2560×1440. If drawing takes most of the frame's time, the resolution goes down in steps.

## Sound
The mixer rebuilds the browser's signal path: effects and the announcer pass a compressor, the music does not. Measured against Chrome, the loudness agrees within 0.1 dB, and the music loops at the same sample. The small sounds that the browser version synthesizes (jump, menu clicks and others) were recorded from its own synthesizer.

## Pictures, Music and Voices
The pictures, animations and effects and the announcer were made with [Higgsfield](https://higgsfield.ai/), the music with ElevenLabs Music. `tools/export_assets.py` takes them unchanged from the browser version. The trooper on the icon was made with Higgsfield too.

## Changes to the Browser Version
- **Start:** no start picture; the game starts in the main menu with its music. The main menu has a QUIT entry.
- **Options:** scanlines are off by default. The synthesized soundtrack was left out, the recorded one is always used.
- **Screen saver:** held off everywhere except in the pause menu and the options opened from it.
- **Gamepad:** `Start` opens and closes the pause menu, and `B` closes it, too.
- **Files:** settings, progress and highscores are a file instead of localStorage.
- **Fixes:**
  - **The Lancers of the Reactor Run** never came: the waves turned them into ordinary swarms. Here they line up at the right edge and ram through.
  - **Lost and doubled key presses.** On screens with more than 60 Hz, a short press of jump, power line or gyroscope could get lost. On slow computers one press could set off two power lines. Here every press counts for exactly one step of the rules.
  - **Iron Fist's weak spot** was moved while drawing, so its place depended on the frame rate.
  - **Embers, dust and smoke** of the title, the tentacles and the shot-off turrets were scattered with every drawn frame, so there were more of them on faster screens. Here they follow the steps of the rules.
  - **Score numbers** over destroyed enemies used a font that was not loaded and appeared in Arial. Here they have the pixel font of the game.

![ironfall_icon.png](documentation/ironfall_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 490 | window, main loop with fixed steps, adaptive resolution, scanlines, fullscreen, the screen saver, frame limiter, test mode |
| `src/game.h` `.cpp` | 1292 | the game: player, weapons, items, camera, stage flow, drawing (`game.js`) |
| `src/phys.h` `.cpp` | 363 | tiles, physics, the stages and their maps (`phys.js`, `levels.js`) |
| `src/enemies.cpp`, `src/foes.h` | 449 | 21 kinds of enemies and the helpers they share (`enemies.js`) |
| `src/bestiary.cpp` | 326 | 25 more kinds of enemies (`bestiary.js`) |
| `src/bosses.cpp` | 616 | the six bosses (`bosses.js`) |
| `src/themes.cpp`, `src/theme.h` | 411 | the six worlds: backdrops, ground, liquids, weather (`themes.js`) |
| `src/sprites.cpp` | 144 | player, items and shots (`sprites.js`) |
| `src/gfx.h` `.cpp` | 608 | pictures, layers on the graphics card, colour variants, particles, explosions (`assets.js`, `gfx.js`) |
| `src/ui.cpp`, `src/states.h` | 635 | title, options, controls, HUD, map, pause, highscores, name entry, ending (`ui.js`) |
| `src/gen_atlas.h` | 500 | places of the sprites in the pictures, loop points of the music (generated) |
| `src/canvas.h` `.cpp` | 620 | canvas-like 2D layer on Blend2D: paths, gradients, text |
| `src/audio.h` `.cpp` | 452 | the mixer: music, effects, announcer, compressor |
| `src/input.h` `.cpp` | 214 | keyboard, mouse and gamepad with the browser's key names |
| `src/store.h` `.cpp` | 76 | settings, data folder |
| `src/core.h`, `src/prof.h` | 80 | helpers, section timer for the test mode |
| `tools/export_assets.py` | 88 | takes pictures, maps, music and sounds from the browser version |

Folders in `sources`:
- `data`: pictures, maps, music, effects and voices, font
- `third_party`: miniaudio, simplewebp
- `packaging/icons`: icon as SVG, framed with `frame.py`
- `packaging/windows`: installer script, resources
- `packaging/flatpak`: manifest, desktop entry, AppStream metadata, build script
- `packaging/macos`: Info.plist
- `packaging/ci`: build scripts for the packages

# Building
## Program
You need [CMake](https://cmake.org/) 3.16 or newer, a C++17 compiler and git. SDL3 and Blend2D are used if CMake finds them; otherwise they are downloaded from GitHub and built along. miniaudio and simplewebp are included.

**Linux** (Debian/Ubuntu; other distributions have packages with similar names):
```
sudo apt install build-essential cmake ninja-build git pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev
cd sources
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/ironfall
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
| `packaging/ci/linux.sh` | `dist/Ironfall-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/Ironfall-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\Ironfall-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/Ironfall-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_Ironfall`.

## Test Mode
`ironfall --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start any screen or stage and hold keys at given times.

Examples:
```
ironfall --test --level 1 --hold KeyD@2-5 --hold KeyX@2-5 --seconds 5 --shot canyon.png
ironfall --test --level 9 --boss --hunter --bot 3 --cheat --seconds 12 --shot titan.png
ironfall --test --level 5 --foe crab,squid,angler --seconds 4 --shot sea.png
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `options`, `controls`, `highscores`, `nameentry`, `gameover`, `victory`) |
| `--level N`, `--at X,Y`, `--boss` | a stage, the tile to start from, or its boss |
| `--foe A,B,...` | puts these enemies next to the player |
| `--weapon W`, `--power N`, `--cheat` | `spread`, `laser`, `bounce`, `flame` or `homing`; its strength; the player cannot lose |
| `--bot N`, `--hunter` | a player with random input; it aims at the boss |
| `--hold KEY@from-to`, `--press KEY@sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--set KEY=VALUE` | an entry of `settings.txt` for this run |
| `--seconds N`, `--every N` | length of the run; draw only every n-th frame |
| `--series SEC PREFIX` | saves a frame at that interval |
| `--scale S` | resolution 1280×720 times S |
| `--seed N`, `--dump FILE` | random numbers that can be repeated; writes the state of the game after every step |
| `--song NAME`, `--sfx NAME@sec,...`, `--say NAME@sec` | plays music, effects or a voice |
| `--prof` | the time of the parts of a frame |
| `--shot frame.png` | where to save the last frame |

Environment variables:
- `IF_AUDIO_WAV=file.wav` records the sound of the test run into a file.
- `IF_FPS=1` logs the frame rate, the drawing time and the resolution in the normal game.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- simplewebp: BSD 3-Clause license (`third_party/simplewebp/LICENSE.md`).
- Font Press Start 2P: SIL Open Font License 1.1 (`data/fonts`).
- Pictures, animations, effects and the announcer: made with Higgsfield. Music: made with ElevenLabs Music.
