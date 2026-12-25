# MOOR MEADOW
MOOR MEADOW is a calm cooperative game for Linux, Windows and macOS about bringing a drained moor back to life. Long ago ditches were dug to drain it: the peat has dried out, breathes out CO2, and birches move in. Two rangers – or one – bring the water home. They build dams of peat sods and boards across the ditches, fell the thirsty birches for their wood, gather peat moss where it grows thick and plant it where the peat is wet again. Season by season the water rises, sedge, cotton grass, reed and peat moss come back, and with them the animals: moor frogs, sundew, dragonflies, curlews – and at last a pair of cranes. Like CRANE DANCE and NEST DUEL, MOOR MEADOW was made for the PC from the start, in C++, with painted pictures and generated music.

- Four moors, each with three goals: **The Little Fen** (to learn), **Birch Hollow** (overgrown with birches), **The Old Peat Cut** (old pits that want to become pools) and **Crane Fen** (a wide hollow behind an old sluice).
- One ranger, or two together on one keyboard, with keyboard and mouse, or with up to two gamepads. Every ranger has their own cursor and their own tool.
- Four tools: dam, cut, gather moss, plant moss. The bottom bar always says what is under a ranger's cursor and what the tool would do there.
- A small water model: rain, evaporation, water running downhill on the surface and slowly through the peat, ditches that drain the peat around them, dams that hold the water back, an outlet that carries it away.
- Plants follow the water: dry peat gets heather and birches, damp peat sedge, wet peat cotton grass and peat moss, pools reed. Birches that stand in water too long die.
- The seasons change the moor: fresh green in spring, cotton grass in summer, golden autumn, frost and ice in winter. Weather with clouds, rain, heavy rain with distant thunder, and snow.
- Animals come back by themselves when the moor suits them, and stay in the field journal: moor frogs hop between the pools, dragonflies hunt over the water, curlews walk the wet meadow, the cranes fly in and nest in the reeds.
- No hurry and no way to lose. Three speeds (1×, 2×, 4×). The game saves at every new season; CONTINUE picks it up again.
- The CO2 of the moor: the top bar shows how much the moor breathes out (dry peat) or stores (living moss) per year.
- Records: the fastest restoration of each moor, with the names of the rangers.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.

![moormeadow_title.jpg](documentation/moormeadow_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [MoorMeadow-1.0.0-x64-setup.exe](binaries/MoorMeadow-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Moor Meadow" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [MoorMeadow-1.0.0-x64-portable.zip](binaries/MoorMeadow-1.0.0-x64-portable.zip) | Unpack anywhere and start `moormeadow.exe`. Settings, records and the saved game are kept in `MoorMeadow-Data` next to it as long as `portable.txt` is there. |
| Linux | [MoorMeadow-1.0.0-linux-x86_64.tar.gz](binaries/MoorMeadow-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf MoorMeadow-1.0.0-linux-x86_64.tar.gz` and start `MoorMeadow-1.0.0-linux-x86_64/moormeadow`. Needs glibc 2.38 or newer. |
| Linux | `MoorMeadow-1.0.0-x86_64.flatpak` | Run `flatpak install --user MoorMeadow-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.MoorMeadow`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `MoorMeadow-1.0.0-macos-arm64.zip` | Unpack and move "Moor Meadow" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Ranger 1 | Ranger 2 | Gamepad |
|:-|:-|:-|:-|
| Move the cursor | `W` `A` `S` `D` or the mouse | arrow keys | D-pad or stick |
| Work with the tool | `Space` or left click | `Enter` (or `Enter` on the number pad) | A |
| Next tool | `E`, right click or the mouse wheel | `Right Shift` | RB or B |
| Previous tool | `Q` or the mouse wheel | `Right Ctrl` | LB or X |
| Choose a tool | `1` `2` `3` `4`, or click it in the top bar | `1` `2` `3` `4` on the number pad | |

With one ranger the arrow keys and `Enter` work as well. Two gamepads: one each; one gamepad with two rangers: the gamepad is ranger 2.

| Action | Keyboard | Gamepad |
|:-|:-|:-|
| Faster (1× → 2× → 4×) | `Tab`, or click the speed in the top bar | Y |
| Field journal | `J` | Select |
| Pause (go on, journal, the goals again, save and leave) | `Esc` or `P` | Start |
| Menus | arrow keys or `W A S D`, `Enter` / `Space`, `Esc` back; the mouse works too | D-pad or stick, A, B back |
| Full screen / window | `F` or `F11` | |
| Sound off / on | `M` | |

## The Tools
| Tool | Where | Effect |
|:-|:-|:-|
| Dam | on a ditch | 2 boards. The ditch is closed; the water rises behind the dam up to its top and soaks the peat around it. The ground slopes towards the outlet, so one dam every few cells holds the water like a staircase. Closing the old sluice of Crane Fen takes 4 boards. |
| Cut | on a tree or a dam | A birch or willow gives a board (a young birch nothing), a dead birch too; the stump stays for a while. Cutting a dam takes it down again (1 board back, the sluice 2). |
| Gather moss | on thick peat moss | 2 pieces of moss into the basket (at most 12). The cell is bare for a while and grows over again from its neighbours if it stays wet. |
| Plant moss | on wet peat (bare, heather, sedge or cotton grass, not in deep water) | 1 piece of moss. Moss spreads from moss into wet sedge, cotton grass and bare peat; on peat that is too dry it dries out and disappears. |

Every spring the village brings 3 boards.

## Water, Plants and the CO2
Every cell has a height, water standing on it, and a wetness of the peat (how high the water table is). Rain falls everywhere; the sun and the plants take water out of the peat, birches most of all, peat moss least. Water runs downhill on the surface and slowly through the peat. The ditches lie 0.7 m below the surface and pull the water table of the peat next to them down; the outlet carries their water off the moor. A dam stops that: its top is a little higher than the ground, so the ditch fills, and with it the peat around.

| Wetness | Plants |
|:-|:-|
| dry | bare peat, heather; birches spread from birch to birch |
| damp | sedge, a few willows |
| wet | sedge turns to cotton grass, peat moss spreads from its neighbours |
| shallow pools | reed comes; birches and willows drown and die |
| open water | reed at the shallow edges |

Dry peat releases CO2, living peat moss stores it (sedge, cotton grass and reed a little). The top bar shows the yearly amount as the moor is now: ↑ released, ↓ stored.

## The Moors and Their Goals
| Moor | Goals |
|:-|:-|
| The Little Fen | 50 % of the moor wet · peat moss on 15 % · moor frogs return |
| Birch Hollow | birches on at most 5 % · peat moss on 20 % · curlews return |
| The Old Peat Cut | a year that stores more CO2 than it releases · cotton grass on 10 % · dragonflies return |
| Crane Fen | 70 % of the moor wet · peat moss on 30 % · cranes return |

A goal counts as soon as it is reached once. When all three are reached, a pair of cranes flies over the moor and the game shows how long it took. KEEP TENDING goes back to the moor.

## The Field Journal
| Animal or plant | Comes when … |
|:-|:-|
| Moor frogs | there are 8 or more shallow pools in spring or summer |
| Sundew | peat moss covers 10 % of the moor |
| Dragonflies | there are 12 pools or brimming ditches in summer |
| Curlews | half of the moor is wet and almost no birches are left (spring or summer) |
| Cotton grass sea | cotton grass covers 8 % of the moor (spring or summer) |
| Cranes | in spring: reed on 6 cells, 12 pools, 60 % of the moor wet, birches on at most 10 % |

The animals stay in their seasons: frogs in spring and summer, dragonflies in summer, curlews in spring and summer; the cranes fly south in winter and come back in spring.

## Options and Files
| Option | Effect |
|:-|:-|
| MUSIC, SOUNDS | volume of the music and of the sounds of nature and the tools (in steps of 10 %) |
| NAMES | the names of the two rangers (used in the records) |
| SHARPNESS | auto, 720p or 1440p: the resolution the game is drawn in |
| FULL SCREEN | switches between full screen and window (also `F`) |

Settings, records and the saved game are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\moormeadow\` (portable version: `MoorMeadow-Data` next to the program),
- Linux: `~/.local/share/wagiminator/moormeadow/` (Flatpak: `~/.var/app/io.github.wagiminator.MoorMeadow/data/wagiminator/moormeadow/`),
- macOS: `~/Library/Application Support/wagiminator/moormeadow/`.

Other entries in `settings.txt`: `renderScale=0` (automatic, up to 2560×1440; 1 to 2 fixed), `maxFps=N` (frame limit), `fullscreen=false`.

![moormeadow_setup.jpg](documentation/moormeadow_setup.jpg)
![moormeadow_start.jpg](documentation/moormeadow_start.jpg)
![moormeadow_birch.jpg](documentation/moormeadow_birch.jpg)
![moormeadow_cranefen.jpg](documentation/moormeadow_cranefen.jpg)
![moormeadow_winter.jpg](documentation/moormeadow_winter.jpg)
![moormeadow_journal.jpg](documentation/moormeadow_journal.jpg)
![moormeadow_results.jpg](documentation/moormeadow_results.jpg)

# How it Works
## Architecture
MOOR MEADOW uses the framework of CRANE DANCE and NEST DUEL: SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `setup`, `play`, `results`, `options`, `howto`, `records`, `names`); the game runs in fixed steps of 1/60 s.

`world.cpp` holds the moor: the four maps (made from a seed: a sloping, slightly bumpy peat surface, the ditches, the old pits or the hollow; then two years of weather to let the water settle, then the plants after the wetness), the water (in steps of 0.1 s of game time), the plants (every second), the figures, goals and animals, the tools, saving and loading, and a computer ranger for the test mode. A season lasts 50 s at normal speed.

## Pictures
The ground textures, the plants, the dam, the sluice, the animals and the three paintings (title, the drained moor, the restored moor) were made with [Higgsfield](https://higgsfield.ai/) (image model Nano Banana 3); the cranes are the painted cranes of CRANE DANCE. `tools/prepare_art.py` crops the sprites, finds their anchors (the middle of the stem or the feet) and scales them down, makes the sedge a little warmer green, stores the four textures at 512×512 and the paintings as 2560×1440 JPEGs.

## Rendering
The moor is one picture at the resolution of the screen. `terrain.cpp` mixes it pixel by pixel from the four textures (dry peat, peat moss, water, mud), steered by the wetness, the moss, the meadow plants, the ditches and the water of the cells. These values are interpolated between the cell centres and broken up with a little noise, so that pools, moss carpets and ditches have soft, natural edges; the slope of the ground gives a little light and shade. The plants are painted on top, sorted from back to front, with the colours of the season (golden in autumn, bare birches and straw-coloured grass in winter); winter adds frost and ice. When a cell changes, only the cells around it are painted again (within 3 ms per frame); a new season is painted row by row into a second picture and then faded in. Animals, rain, snow, cloud shadows, glints on the water and the cursors are drawn on top every frame.

Measured in the test mode on a two-core cloud machine: about 1.5–2 ms per frame at 1280×720 and about 5–6 ms at 2560×1440. If drawing takes more than 70 % of the frame time, the resolution goes down in quarter steps.

## Music and Sounds
The six songs were generated with ElevenLabs Music (through Higgsfield): a calm title song, one song for each season and a short piece for the restored moor. The sounds of nature – skylarks and curlews in spring, frogs and crickets on a summer evening, rain, winter wind – were generated with the same model as "field recordings". `tools/prepare_audio.py` cuts the songs before their fade-out, blends the end of each nature sound into its start so that it loops without a seam, and evens out the loudness. The crane calls come from CRANE DANCE. All other sounds are synthesized by `tools/make_sfx.py`: wooden knocks and a slosh for a dam, axe chops and rustling leaves, squelching moss, a moor frog's soft "wog wog", a splash, chimes for the seasons, bells for goals and animals, distant thunder.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `main.cpp` | 410 | window, main loop, resolution, full screen, test mode |
| `world.cpp` | 626 | maps, water, plants, figures, goals, animals, tools, saving, the computer ranger |
| `terrain.cpp` | 446 | the picture of the moor: ground mixed from textures, plants, cell by cell |
| `play.cpp` | 893 | rangers and tools, bars, animals, weather, seasons, pause, journal, results |
| `screens.cpp` | 451 | title, choosing a moor, options, how to play, records, names; menus and text helpers |
| `gfx.cpp` | 218 | paintings, sprites (also turned), effects |
| `audio.cpp/.h` | 322 | songs, effects and looping nature sounds with miniaudio |
| `canvas.cpp/.h` | 767 | the canvas layer over Blend2D |
| `input.cpp/.h` | 261 | keyboard, mouse, gamepads |
| `game.h`, `core.h`, `states.h`, `store.*`, `prof.h` | 380 | shared data, helpers, states, settings |

Tools: `prepare_art.py` (pictures), `prepare_audio.py` (songs and nature sounds), `make_sfx.py` (sound effects).

# Building
## Program
You need [CMake](https://cmake.org/) 3.16 or newer, a C++17 compiler and git. SDL3 and Blend2D are used if CMake finds them; otherwise they are downloaded from GitHub and built along. miniaudio and stb_vorbis are included.

**Linux** (Debian/Ubuntu; other distributions have packages with similar names):
```
sudo apt install build-essential cmake ninja-build git pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev
cd sources
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/moormeadow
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
| `packaging/ci/linux.sh` | `dist/MoorMeadow-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/MoorMeadow-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\MoorMeadow-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/MoorMeadow-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_MoorMeadow`.

## Test Mode
`moormeadow --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
moormeadow --test --state play --map 1 --auto --skip 400 --seconds 60 --every 30 --shot frame.png
moormeadow --test --state play --map 4 --auto --skip 900 --seconds 5 --scale 2 --prof --shot fen.png
moormeadow --test --state results --map 2 --auto --seconds 3
moormeadow --test --state play --players 2 --press Space@1 --press KeyD@1.5 --press Space@2 --seconds 3
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `setup`, `play`, `results`, `options`, `howto`, `records`, `names`) |
| `--map N`, `--players N` | the moor (1 to 4), one or two rangers |
| `--auto` | the computer rangers work (dams, birches, moss) |
| `--skip S` | let the moor run S game seconds first (with `--auto` the rangers work); `results`: until it is restored |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--seed N` | fixed random numbers (the moors themselves are always the same) |
| `--scale K` | draw at K times 1280×720 |
| `--every N` | draw only every n-th frame |
| `--series S PREFIX` | save a picture every S seconds |
| `--shot frame.png` | where to save the last frame |
| `--prof` | time per frame of the marked drawing sections |

With the environment variable `MM_AUDIO_WAV=file.wav` the test run records its sound into a file; `MM_FPS=1` (normal run) prints the drawing time and resolution. `--window` starts the normal game in a window instead of full screen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Cormorant Garamond and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-CormorantGaramond.txt`, `data/fonts/OFL-Nunito.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Pictures generated with Higgsfield (Nano Banana 3), music and nature sounds generated with ElevenLabs Music through Higgsfield.
