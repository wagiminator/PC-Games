# AVIATION GENERAL
AVIATION GENERAL is a turn-based hex strategy game for Linux, Windows and macOS, in the spirit of Panzer General, set in 2031. You command combined arms on aerial photo maps:
- tanks, infantry fighting vehicles and infantry;
- reconnaissance vehicles and UAVs;
- artillery and rocket artillery;
- engineers with mines and bridges;
- air defence;
- and attack helicopters, which fly low behind hills and forests, pop up to fire and land at a FARP to refuel and rearm.

Fly infantry across a river with transport helicopters, drop paratroopers, send long range attack drones around the enemy's air defence – and see only what your units spot. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/aviation-general/) in C++. It uses the original photo maps and unit pictures; the rules, the computer commander, the map generator of the campaigns and the synthesized sound were ported line by line.

- A tutorial, Operation Brückenkopf, with a coach that waits until you have tried each thing.
- Four campaigns of ten battles each, for Germany, Russia, the USA and China:
  - on ever larger maps (27 × 18 up to 40 × 25 hexes), each with its own aerial photo;
  - attacks and defences against an enemy that grows stronger, up to two elite battles;
  - prestige carries over from battle to battle.
- 78 systems of the four armies of 2031, each with its picture, its values and how to play it in the database.
- The rules:
  - Go, Slow Go and No Go for tracked, wheeled and foot units, roads, rivers, bridges and a ford;
  - line of sight over hills, forests and towns, spotting and fog of war, hidden units and ambushes;
  - combat with return fire, close terrain, height, entrenchment and veterans;
  - air defence that fires at everything it can see in its reach;
  - fuel and ammunition, FARPs, air assault, paratroopers, loitering munitions and long range attack drones;
  - minefields, lanes, scattered mines, assault bridges and blown bridges.
- A computer commander that only knows what its units have spotted and plays one unit after the other, so you can follow it.
- Sound: a quiet drum-and-pad loop and synthesized sounds for every weapon system, the engines of the vehicles, helicopters and drones, and the aircraft passing over.
- Mouse, keyboard or gamepad.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440. The map is drawn by the graphics card and sharpened when zoomed in.
- Lean native program:
  - memory: about 110 MB for the tutorial and up to 160 MB for the largest campaign map at 2560×1440;
  - CPU time per frame: about 3 ms at 1280×720 and 9 ms at 2560×1440;
  - no browser engine.

![aviationgeneral_title.jpg](documentation/aviationgeneral_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [AviationGeneral-1.0.0-x64-setup.exe](binaries/AviationGeneral-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Aviation General" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [AviationGeneral-1.0.0-x64-portable.zip](binaries/AviationGeneral-1.0.0-x64-portable.zip) | Unpack anywhere and start `aviationgeneral.exe`. Settings, the progress and the saved battle are kept in `AviationGeneral-Data` next to it as long as `portable.txt` is there. |
| Linux | [AviationGeneral-1.0.0-linux-x86_64.tar.gz](binaries/AviationGeneral-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf AviationGeneral-1.0.0-linux-x86_64.tar.gz` and start `AviationGeneral-1.0.0-linux-x86_64/aviationgeneral`. Needs glibc 2.38 or newer. |
| Linux | `AviationGeneral-1.0.0-x86_64.flatpak` | Run `flatpak install --user AviationGeneral-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.AviationGeneral`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `AviationGeneral-1.0.0-macos-arm64.zip` | Unpack and move "Aviation General" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Select a unit, move, attack, pick a hex | left click | `Enter` (at the pointer) | `A` |
| Cancel an order, deselect | right click | `Backspace` | `B` |
| Move the pointer | | | left stick |
| Scroll the map | drag with the left button | arrows or `W` `A` `S` `D` | right stick |
| Zoom | wheel | `+` / `-`, `Page Up` / `Page Down` | `LB` / `RB` |
| Next unit with something to do | | `Tab` or `N` | `Y` |
| End the turn | the button | `E` | `Back` / `Select` |
| Menu (pause) | the button | `Esc` | `Start` |
| Party plates, Go/No Go, sight, air defence | the buttons | `P`, `G`, `V`, `T` | |
| Fullscreen / window | | `F` or `F11` | |
| Sound on/off | | `M` | |

In the menus:
- Up/down (arrows or D-pad) chooses an entry, and left/right turns the pages of the help and the database.
- `Enter` or `A` confirms; `Esc`, `Backspace` or `B` goes back.
- You can always point and click.

With a gamepad, the left stick moves a crosshair that works like the mouse pointer.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## Getting Started
Start with the tutorial: it unlocks the campaigns. A coach in the corner explains one thing after the other and waits until you have tried it:
1. Select a unit; the panel on the right shows what it can do.
2. Click a lit hex to move it, a red ring to attack. The tooltip shows the expected result first.
3. Press `G` to colour the map: green Go, yellow Slow Go, red No Go.
4. Fly a helicopter. Press `T` to see the reach of the enemy air defence you know about.
5. End the turn; the enemy moves.
6. Land at a FARP, fly infantry across, drop the paratroopers and send the attack drones.

The attacker has to take all objectives (the flags) before the last turn; the defender wins by holding one.

![aviationgeneral_tutorial.jpg](documentation/aviationgeneral_tutorial.jpg)

![aviationgeneral_flight.jpg](documentation/aviationgeneral_flight.jpg)

## Units and Rules
Each ground unit moves once and then may fire; it cannot move after firing.
- **Helicopters** may move, fire and fly on with the rest of their move.
  - They use one fuel per hex and land at a FARP to refuel, rearm and repair; then they sit on the ground until your next turn.
  - To fire, they pop up over the trees: they see over forests and villages and have their full range into them, but air defence sees them better then.
  - Their flight route goes around known air defence where the move allows it.
- **Reconnaissance** vehicles move in several steps and under cover: the enemy only spots them from two hexes away.
- **Air defence** fires at every aircraft and drone it can see within its reach, also during your turn.
- **Artillery** fires at targets any of your units can see.
- **Close terrain:** in forests and towns direct fire from the ground reaches one hex, and infantry finds the most cover there.
- **Digging in:** units that stay put dig in a little each turn; infantry can dig in on purpose, two levels deeper.
- **Mines and bridges:**
  - engineers lay hidden minefields, rocket launchers scatter mines that last four turns;
  - mine clearers and engineers breach lanes;
  - bridge layers lay assault bridges, and engineers blow bridges – the enemy will.
- **Specials:** paratroopers jump from a transport aircraft, and once per turn a flight of ten long range attack drones strikes any enemy you have reconnoitred. Each air defence system on the way shoots down at most five of them.
- **Reinforcements:** every five turns each side receives a new reconnaissance UAV.

Prestige comes from hits and captured objectives and pays for reinforcements. The battle is saved at the start of each of your turns and can be continued from the main menu.

![aviationgeneral_strike.jpg](documentation/aviationgeneral_strike.jpg)

![aviationgeneral_mobility.jpg](documentation/aviationgeneral_mobility.jpg)

## Campaigns
Each army fights its own campaign of ten battles against its rival: Germany against Russia, the USA against China, and the other way round. Win a battle to open the next. The maps grow from 27 × 18 to 40 × 25 hexes, the enemy grows stronger, and the last two battles are elite battles against dug-in troops behind minefields and dense air defence.

Every battle is built from a fixed seed by the map generator of the browser version (rivers, heights, forests, towns, roads, bridges and a ford), so it is the same every time and fits its aerial photo.

![aviationgeneral_armies.jpg](documentation/aviationgeneral_armies.jpg)

![aviationgeneral_campaign.jpg](documentation/aviationgeneral_campaign.jpg)

![aviationgeneral_briefing.jpg](documentation/aviationgeneral_briefing.jpg)

![aviationgeneral_victory.jpg](documentation/aviationgeneral_victory.jpg)

## Database and Help
The database (main menu and pause menu) shows every system of the four armies, with its picture, its values, what the real system is and how to play it. HOW TO PLAY explains the rules on two pages.

![aviationgeneral_database.jpg](documentation/aviationgeneral_database.jpg)

![aviationgeneral_help.jpg](documentation/aviationgeneral_help.jpg)

![aviationgeneral_pause.jpg](documentation/aviationgeneral_pause.jpg)

## Files
The settings and the progress of the campaigns are stored in `settings.txt`, the saved battle in `save.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/aviationgeneral/` (Flatpak: `~/.var/app/io.github.wagiminator.AviationGeneral/data/wagiminator/aviationgeneral/`) |
| Windows | `%APPDATA%\wagiminator\aviationgeneral\` (portable version: `AviationGeneral-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/aviationgeneral/` |

`maxFps=60` in `settings.txt` limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`); the map as a texture of the graphics card through SDL |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Sound | Web Audio nodes | the same nodes in a small Web Audio graph in C++ (`webaudio.cpp`), played with [miniaudio](https://miniaud.io/) |
| The computer's turn | a generator that yields after each action | the same code on its own thread, which hands over after each action |
| Settings, progress, save | localStorage | `settings.txt` and `save.txt` in the user's data folder |

## Rules and Computer Commander
`rules.cpp` is `rules.js`: the hex grid, terrain and mobility, line of sight, spotting, movement with zones of control, combat, air defence, logistics, mines, bridges, air assault, paratroopers, drones and the turn order. `ai.cpp` is the computer commander of `ai.js`.

Both match the browser exactly: with the same random numbers, battles between two computer commanders (the tutorial and four campaign battles, seven turns each) end with the same log, line by line, and the same units in the same places with the same strength, ammunition and fuel.

## Campaign Maps
`scenarios.cpp` holds the tutorial of `maps.js` and the campaigns of `campaign.js`: the map generator, the orders of battle and the deployment. The generator throws dice inside the comparison function of a sort, so the order of the comparisons decides the map. `jssort.h` therefore sorts exactly as Chrome's JavaScript engine (since Chromium 149: binary insertion for short lists, else TimSort runs with the Powersort merge policy). It was checked against Chrome's sequence of comparisons for thousands of lists.

The terrain of all 40 campaign maps is identical to the browser version, as it has to be for the aerial photos. The deployment of the units is the one Chrome makes for the first battle it builds in a session. Note that the browser version itself deploys differently in other browsers (Firefox sorts in another way) and once Chrome has optimized the code.

## Rendering
The map is made once per battle, as in the browser: the aerial photo, the hex grid and the place names, at about two pixels per world unit, with a half and a quarter size copy for zoomed-out views. With a graphics card it is a texture that the graphics card draws under the CPU picture. Zoomed in further, the visible part is rebuilt in tiles of three or four pixels per world unit and sharpened with the browser version's unsharp mask; the tiles are made from the middle of the screen outwards within 10 ms per frame.

Blend2D draws everything else on the CPU with two worker threads:
- the overlays (fog of war, reach, mobility, air defence, sight);
- bridges, minefields and objectives;
- the units on their party plates, with photo sprites in three sizes (a mipmap chain), their shadows, and the rotors drawn and turned by code;
- shots, explosions, aircraft and the drone swarm;
- the panels and the interface.

The picture is drawn at the resolution of the screen or window, up to 2560×1440 (the browser version's limit). If drawing a frame takes most of the frame's time, the resolution goes down in steps.

Measured on a small cloud machine with two cores and no graphics card:
- the CPU part of a frame takes about 3 ms at 1280×720 and 9 ms at 2560×1440;
- without a usable graphics card (SDL's software renderer) the CPU scales the map too. It does so only when the view changes and copies it otherwise.

## Sound
The browser version builds every sound from Web Audio nodes at the moment it plays. `webaudio.cpp` is a small graph with the same nodes and rules:
- **Nodes:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's) and the game's noise buffer;
  - biquad filters with the formulas of the Web Audio specification;
  - gains, the stereo panner and parameters driven by other nodes (vibrato, throb);
  - the convolution reverb with Chrome's normalization, as a partitioned FFT convolution;
  - Chrome's DynamicsCompressor algorithm as the limiter.
- **Automation:** set, linear and exponential events, sample by sample.
- `audio.cpp` builds the weapon sounds, the engines, the aircraft and the music loop from these nodes, line by line from `audio.js`.

Compared with Chrome, recorded offline with the original code, the music loop matches within 0.1 dB and its loudness envelope correlates at 0.999; the weapon and movement sounds match within about 0.5 dB.

## Game Data
The `data` folder holds:
- the 40 campaign maps and the tutorial map (`maps`), converted from WebP to JPEG by `tools/export_assets.py`; the tutorial map is faded in the file, as the campaign maps already are;
- the 86 unit pictures (`units`) and the larger helicopter pictures of the database (`db`), as PNG;
- the title picture;
- the fonts.

Fonts:
- Orbitron and Rajdhani, as in the browser version;
- a few symbols (★ ☰ ◀ ▶ ● ○ ✓ ← ↑ → ↓ − ·) from DejaVu Sans Bold.

## Changes to the Browser Version
- **QUIT.** The main menu has a QUIT entry.
- **Gamepad.** The `Start` button opens and closes the pause menu, and `Back`/`Select` ends the turn. In the browser version it is the other way round.
- **Screen saver.** It is held off everywhere except in the pause menu. The browser version keeps the screen awake during a battle only.
- **Mouse pointer.** It is larger than the system's and drawn in the game's style (a gold arrow).
- **Files.** The save and the progress are files instead of localStorage.
- **Touch.** The native version has no touch input.
- **Fixes:**
  - Scattered mines (MARS II, ISDM, Volcano and the Chinese mine launcher) are seen by both sides, as the help says. The browser version marks them as known only to Germany and Russia, so in the campaigns of the USA and China nobody saw them.
  - The help said that helicopters fire two hexes into forests and towns and that each army fights eight battles. The rules give helicopters their full range there, and the campaigns have ten battles; the text says so now.
- **Timer of scattered mines.** It is a small drawn stopwatch, as none of the game's fonts has the ⏱ symbol.

![aviationgeneral_icon.png](documentation/aviationgeneral_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 511 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the mouse pointer, the screen saver, frame limiter, the saved battle, test mode |
| `src/canvas.h` `.cpp` | 837 | canvas-like 2D layer on Blend2D: paths, dashes, gradients (also conic), images with the canvas's shadows, filled and outlined text with fallback symbols |
| `src/core.h` | 73 | helpers: random numbers, interpolation, colour type |
| `src/rules.h` `.cpp` | 1371 | the rules of `rules.js` |
| `src/data.cpp` | 145 | the 78 unit types, sprites, rotors, nations and roles of `data.js` |
| `src/scenarios.cpp` | 607 | the tutorial, the campaigns: map generator, orders of battle, deployment, progress |
| `src/jssort.h` | 270 | Array.prototype.sort as Chrome sorts |
| `src/ai.h` `.cpp` | 431 | the computer commander on its own thread |
| `src/draw.h` `.cpp` | 700 | the map with its sharpened tiles and the texture of the graphics card, markers, units with rotors, effects, widgets |
| `src/play.cpp` | 933 | the battle screen: camera, orders, overlays, panel, tooltip, playing back events, the coach, results, pause menu |
| `src/ui.cpp` | 285 | title, briefing, armies, campaign and help screens |
| `src/db.cpp` | 315 | the database |
| `src/webaudio.h` `.cpp` | 543 | the Web Audio graph: parameters, oscillators, noise, filters, gains, panner, convolution, compressor |
| `src/audio.h` `.cpp` | 394 | the sounds of `audio.js`, the music loop, miniaudio |
| `src/input.h` `.cpp` | 220 | keyboard, mouse and gamepad with the browser's key names, the standard button layout and the gamepad pointer |
| `src/store.h` `.cpp` | 76 | settings, data folder |
| `src/game.h`, `src/states.h`, `src/prof.h` | 84 | interfaces of the screens, state machine, section timer for the test mode |
| `tools/export_assets.py` | 44 | converts the pictures of the browser version |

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
./build/aviationgeneral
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
| `packaging/ci/linux.sh` | `dist/AviationGeneral-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/AviationGeneral-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\AviationGeneral-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/AviationGeneral-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_AviationGeneral`.

## Test Mode
`aviationgeneral --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. The test mode draws everything on the CPU. It can start from any screen or battle, and a script can give orders.

Examples:
```
aviationgeneral --test --battle bridgehead --ov nocoach --select tiger --ov threat --hover 9,8 --seconds 1.5 --shot flight.png
aviationgeneral --test --battle bridgehead --ov nocoach --do sel:fennek:0@0.2 --do hex:12,4@0.3 --do strike:16,5@1.2 --cam 13,6,1.0 --seconds 2.25 --shot strike.png
aviationgeneral --test --battle camp-US-4 --ai 6 --seconds 1 --shot later.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (`title`, `armies`, `campaign`, `help`, `database`) |
| `--battle ID`, `--briefing ID` | starts a battle or its briefing: `bridgehead` (the tutorial) or `camp-DE-0` … `camp-CN-9` |
| `--ai N` | the computer plays both sides for N half-turns first, without drawing |
| `--select TID[:N]`, `--cam C,R,Z`, `--hover C,R`, `--ov KEY` | set before the last half second: a selection, the view (hex and zoom), the pointer over a hex, an overlay or state (`mob`, `threat`, `sight`, `noplates`, `menu`, `nocoach`, `win`) |
| `--do CMD@sec` | an order at that time: `sel:TID:N`, `hex:C,R` (a click on a hex), `end`, `strike:C,R`, `jump:C,R` |
| `--seed N` | fixed random numbers, so that a run can be repeated |
| `--press KEY@sec`, `--click X,Y@sec`, `--move X,Y@sec` | presses a key, clicks or moves the mouse at that time |
| `--sfx NAME@sec,...` | plays effects, also `move:KIND:DUR:HEAVY:PAN` and `flight:KIND:DUR:PEAK:P0:P1:N` (to record them) |
| `--scale S` | resolution 1280×720 times S |
| `--prof` | prints the time of the parts of a frame |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

Environment variables:
- `AG_AUDIO_WAV=file.wav` records the sound of the test run into a file (`AG_NOMUSIC=1` without the music).
- `AG_TESTGPU=1` leaves the map out as with a graphics card, to time the CPU part of a frame.
- `AG_NOGPU=1` keeps the normal game from using the graphics card for the map.
- `AG_BATTLE=ID` starts the normal game in a battle.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Fonts:
  - Orbitron and Rajdhani: SIL Open Font License 1.1 (`data/fonts/OFL-Orbitron.txt`, `data/fonts/OFL-Rajdhani.txt`).
  - DejaVu Sans Bold (symbols only): Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
