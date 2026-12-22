# DREAMHOP
DREAMHOP is a cute and cheeky jump'n'run for Linux, Windows and macOS, a homage to *The Great Giana Sisters* and the great platformers of the 8- and 16-bit years. The grumpy Nightmare has stolen the morning clock, so the night never ends, and Lulu hops through her own dreams to get it back. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/dreamhop/) in C++: rules, levels, enemies and bosses were ported line by line, with the same painted pictures, music and voices.

- **15 levels in five worlds** on a patchwork map: Patchwork Meadow, a crystal cave, a land of sweets, a toy room and the night sky. Nearly every level has an idea of its own:
  - a stampede of sheep, a windmill row in a storm, a cave without light;
  - a wild ride in a mine cart and a dive into the whale's bedroom;
  - slides and loops, a giant gobstopper on your heels, a leaning tower with rising strawberry milk;
  - a toy train and cannons, a house where gravity turns over, a clockwork that keeps the beat;
  - low gravity on the moon, a flight on a pillow, and the Nightmare itself.
- **Five bosses:** Grumpy Toadstool, Mole King Rockbert, Bubblegum Blob, Jolly Jack and the Nightmare in two phases.
- **24 kinds of enemies**, from ladybirds and grumpy snails to winged donuts and gummy bears.
- **Power-ups:** the blanket cape glides and breaks bricks, the star wand shoots bouncing stars. The pillow bomb works always.
- **Three sleeping stars** hide in every level, 45 in all, and four secret rooms have their own music.
- Painted parallax landscapes with weather, lights and water; animated figures; a title picture, a story and an ending.
- Its own music for every world, sound effects and voices for the narrator and Lulu.
- Keyboard, gamepad or mouse.
- Lean native program:
  - drawn at the resolution of the screen, up to 2560×1440;
  - memory: about 200 to 350 MB, most of it for the pictures of the current world;
  - CPU time per frame: about 3 ms at 1280×720 and 6 to 12 ms at 2560×1440;
  - no browser engine.

![dreamhop_title.jpg](documentation/dreamhop_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [Dreamhop-1.0.0-x64-setup.exe](binaries/Dreamhop-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Dreamhop" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [Dreamhop-1.0.0-x64-portable.zip](binaries/Dreamhop-1.0.0-x64-portable.zip) | Unpack anywhere and start `dreamhop.exe`. Settings, progress and highscores are kept in `Dreamhop-Data` next to it as long as `portable.txt` is there. |
| Linux | [Dreamhop-1.0.0-linux-x86_64.tar.gz](binaries/Dreamhop-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf Dreamhop-1.0.0-linux-x86_64.tar.gz` and start `Dreamhop-1.0.0-linux-x86_64/dreamhop`. Needs glibc 2.38 or newer. |
| Linux | `Dreamhop-1.0.0-x86_64.flatpak` | Run `flatpak install --user Dreamhop-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.Dreamhop`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `Dreamhop-1.0.0-macos-arm64.zip` | Unpack and move "Dreamhop" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Gamepad | Mouse |
|:-|:-|:-|:-|
| Walk, swim, climb | arrow keys or `WASD` | left stick or D-pad | point left or right of Lulu |
| Jump (hold for higher) | `Space`, `↑`, `W` or `Y` | `A` or `Y` | left button |
| Glide (with the cape) | hold jump in the air | hold jump in the air | hold the left button |
| Pillow bomb (in the air) | `↓` or `S` | down | |
| Shoot stars (with the wand) | `X`, `K`, `C` or `Shift` | `B`, `X`, `RB` or `RT` | right button |
| Drop through a ledge | `↓` + jump | down + jump | |
| Burrow, door | `↓` in front of the burrow, `↑` in front of the door | down, up | |
| Swim, fly | direction keys | left stick or D-pad | Lulu follows the pointer |
| Pause menu (open and close) | `P` or `Esc` | `Start` | |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `M` | | |

In the menus:
- Up/down chooses an entry, left/right changes the volume sliders.
- `Enter`, `Space` or `A` confirms; `Esc` or `B` goes back.
- You can also point and click.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## Tips
- Hop onto enemies; things with spikes are better shot or avoided.
- Bump the blocks with a star or a heart from below. They hold gems, hearts, the cape and the wand.
- 100 gems give an extra life.
- Pillows are checkpoints and give back a heart.
- The pillow bomb smashes bricks under Lulu, sets off blocks and knocks out enemies close by.
- Hold jump while bouncing off an enemy to fly higher.
- Look for the three sleeping stars of the level: they show in the upper left corner once you have them.

![dreamhop_story.jpg](documentation/dreamhop_story.jpg)

![dreamhop_map.jpg](documentation/dreamhop_map.jpg)

![dreamhop_meadow.jpg](documentation/dreamhop_meadow.jpg)

![dreamhop_windmills.jpg](documentation/dreamhop_windmills.jpg)

![dreamhop_dark.jpg](documentation/dreamhop_dark.jpg)

![dreamhop_cart.jpg](documentation/dreamhop_cart.jpg)

![dreamhop_sea.jpg](documentation/dreamhop_sea.jpg)

![dreamhop_loop.jpg](documentation/dreamhop_loop.jpg)

![dreamhop_moon.jpg](documentation/dreamhop_moon.jpg)

![dreamhop_boss.jpg](documentation/dreamhop_boss.jpg)

![dreamhop_nightmare.jpg](documentation/dreamhop_nightmare.jpg)

## World Map, Menus and Progress
Every finished level opens the next one on the map, and you can go back to any level you have reached to look for its stars. CONTINUE on the title starts at the map with the cape or wand you had last, NEW DREAM starts the story from the beginning.

The pause menu leads back into the level, to the options, to the world map or to the title. The options set the volumes, the scanlines (off by default) and the fullscreen mode. The ten best scores are kept in the highscore list.

![dreamhop_pause.jpg](documentation/dreamhop_pause.jpg)

![dreamhop_options.jpg](documentation/dreamhop_options.jpg)

![dreamhop_controls.jpg](documentation/dreamhop_controls.jpg)

## Files
Settings, progress, equipment, stars and highscores are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/dreamhop/` (Flatpak: `~/.var/app/io.github.wagiminator.Dreamhop/data/wagiminator/dreamhop/`) |
| Windows | `%APPDATA%\wagiminator\dreamhop\` (portable version: `Dreamhop-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/dreamhop/` |

`maxFps=60` in `settings.txt` limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

# How it Works
## Architecture
| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Large pictures (skies, hills, title, story, map) | HTML canvas | textures of the graphics card under the drawn picture |
| Pictures | WebP, decoded by the browser | the same WebP files, decoded with [simplewebp](https://github.com/MikuAuahDark/simplewebp) in a background thread |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Sound | Web Audio | a mixer with the same gains, loops and compressors (`audio.cpp`), played with [miniaudio](https://miniaud.io/) |
| Settings, progress, highscores | localStorage | `settings.txt` in the user's data folder |

## Rules
`rules.cpp`, `things.cpp`, `bosses.cpp` and `levels.cpp` are `core.js`, `things.js`, `bosses.js` and `levels.js`. They know nothing about pictures and sounds, run in fixed steps of 1/60 s and calculate in double precision, like JavaScript.

The native game and the browser code (run in Node.js) were compared step by step with the same input:
- all 15 levels are built alike, tile by tile;
- 30 runs with random input through the levels, 20 boss fights, and runs through the special parts (cart, loops, cannons, lifts, doors, constellations, gobstopper, giant sheep, pillow flight) give the same positions, enemies and scores.

## Rendering
Every frame is drawn between the last two steps of the rules, so that scrolling is smooth at any frame rate.
- The skies and the rows of hills lie on the graphics card and are moved there. Everything else is drawn by Blend2D with two worker threads into a transparent picture above them. Lights are added without covering what is behind them, so they also brighten the background.
- The ground is painted into chunks of 4×4 tiles, once, at the resolution of the screen, and kept.
- The scenery of a level is painted in the background while the level card is shown.
- The darkness of level 2-1 is a mask at a quarter of the size. It is enlarged line by line.
- Pictures are loaded world by world and released when Lulu moves on.

The picture has the resolution of the screen or window, up to 2560×1440. If drawing takes most of the frame's time, the resolution goes down in steps.

## Sound
The mixer rebuilds the browser's signal path: music, effects and voices have their own volume and compressor, and the music steps back while the narrator speaks. Measured against Chrome, the loudness agrees within 0.05 dB, and the music loops at the same sample.

The effects start about 30 ms earlier than in the browser: the silence that the MP3 format adds at the start of a file is skipped.

## Pictures, Music and Voices
The pictures and animations, the effects and the voices were made with [Higgsfield](https://higgsfield.ai/), the music with ElevenLabs Music. `tools/export_assets.py` copies them unchanged from the browser version. Lulu on the icon was made with Higgsfield too.

## Changes to the Browser Version
- **Start:** no start picture; the game starts in the main menu with its music. The main menu has a QUIT entry.
- **Screen saver:** held off everywhere except in the pause menu and the options opened from it.
- **Gamepad:** `Start` opens and closes the pause menu.
- **Files and touch:** settings, progress and highscores are a file instead of localStorage. The native version has no touch buttons.
- **Fixes:**
  - **Pillow bomb after a drop.** After dropping through a ledge, the pillow bomb did not work any more until the next life.
  - **Lost key presses.** On screens with more than 60 Hz, a short press of jump or shoot could get lost. Here it waits for the next step of the rules.
  - **The Nightmare's fist.** Lulu could drop through the resting fist with down and jump, although it is solid.
  - **Bricks** burst into pieces of earth instead of pieces of brick.
  - **Ledges:** the grass or icing on ledges was cut off at its upper edge.
  - **Fireflies and spores** flashed brightly at their darkest moment.
  - **Sparks** of star shots and smoke were scattered with every drawn frame, so there were more of them on faster screens, and also during the pause. Here they follow the steps of the rules.
  - **Water:** the veil under the surface follows the waves instead of a row of steps.
  - **After the last fight,** Lulu fell out of the picture behind the ending. She stays in the air now.

![dreamhop_icon.png](documentation/dreamhop_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 462 | window, main loop with fixed steps, adaptive resolution, fullscreen, the screen saver, frame limiter, test mode |
| `src/rules.h` `.cpp` | 767 | the rules of `core.js`: tiles, slopes, Lulu, cart, flight, water, camera zones |
| `src/things.cpp` | 365 | enemies, items, platforms and machines of `things.js` |
| `src/bosses.cpp` | 288 | the five bosses of `bosses.js` |
| `src/levels.cpp` | 460 | the building kit and the 15 levels of `levels.js` |
| `src/game.h` `.cpp` | 925 | drawing the game: figures, cape, effects, HUD, light and dark (`game.js`) |
| `src/gfx.h` `.cpp` | 805 | pictures, backgrounds, scenery, ground chunks, liquids (`gfx.js`) |
| `src/ui.cpp`, `src/states.h` | 694 | title, story, map, level card, pause, options, highscores, ending (`ui.js`) |
| `src/assets.h` `.cpp` | 187 | loads and releases the pictures in the background |
| `src/gen_atlas.h` | 662 | places of the sprites in the pictures (generated) |
| `src/canvas.h` `.cpp` | 875 | canvas-like 2D layer on Blend2D: paths, gradients, text with Chrome's baselines, shadows |
| `src/audio.h` `.cpp` | 449 | the mixer: music, effects, voices, compressors |
| `src/input.h` `.cpp` | 183 | keyboard, mouse and gamepad with the browser's key names |
| `src/store.h` `.cpp` | 76 | settings, data folder |
| `src/core.h`, `src/prof.h` | 74 | helpers, section timer for the test mode |
| `tools/export_assets.py` | 54 | copies pictures, music and sounds from the browser version |

Folders in `sources`:
- `data`: pictures, music, effects and voices, fonts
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
./build/dreamhop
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
| `packaging/ci/linux.sh` | `dist/Dreamhop-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/Dreamhop-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\Dreamhop-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/Dreamhop-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_Dreamhop`.

## Test Mode
`dreamhop --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start any screen or level and hold keys at given times.

Examples:
```
dreamhop --test --level 1-3 --at 20,20 --power 1 --hold ArrowRight@0-1.4 --hold Space@0.5-1.2 --seconds 1.6 --shot mill.png
dreamhop --test --level 4-3 --boss --power 2 --seconds 5 --shot jack.png
dreamhop --test --state map --set reached=8 --seconds 1 --shot map.png
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `story`, `map`, `options`, `controls`, `highscores`) |
| `--level W-L`, `--at X,Y`, `--boss` | a level, the tile to start from (`X,Y,cart` in the cart, `X,Y,fly` on the pillow), or its boss |
| `--power N`, `--cheat` | 1 = cape, 2 = cape and wand; Lulu cannot lose |
| `--bot N` | a player with random input |
| `--hold KEY@from-to`, `--press KEY@sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--set KEY=VALUE` | an entry of `settings.txt` for this run |
| `--seconds N`, `--every N` | length of the run; draw only every n-th frame |
| `--series SEC PREFIX` | saves a frame at that interval |
| `--scale S` | resolution 1280×720 times S |
| `--seed N` | random numbers that can be repeated |
| `--song NAME`, `--sfx NAME@sec,...`, `--say NAME@sec` | plays music, effects or a voice |
| `--prof` | the time of the parts of a frame |
| `--shot frame.png` | where to save the last frame |

Environment variables:
- `DH_AUDIO_WAV=file.wav` records the sound of the test run into a file.
- `DH_FPS=1` logs the frame rate, the drawing time and the resolution in the normal game.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- simplewebp: BSD 3-Clause license (`third_party/simplewebp/LICENSE.md`).
- Fonts:
  - Lilita One and Fredoka: SIL Open Font License 1.1.
  - DejaVu Sans Bold (symbols only): Bitstream Vera license.
  - The license texts are in `data/fonts`.
- Pictures, animations, effects and voices: made with Higgsfield. Music: made with ElevenLabs Music.
