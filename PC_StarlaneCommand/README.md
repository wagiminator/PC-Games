# STARLANE COMMAND
STARLANE COMMAND is a real-time fleet command game for Linux, Windows and macOS, a homage to *SPACECOM*. The sector is a network of star systems joined by starlanes, and you win by moving fleets with a plan, not by clicking fast. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/starlane-command/) in C++: the simulation, the computer commanders, the map generator and the synthesizer were ported line by line.

- **Systems and starlanes:** fleets and supply travel only along the lanes.
  - Shipyards build ships.
  - Mining colonies send supply convoys to your nearest shipyard.
  - Repair docks mend damaged ships.
  - Outposts are stepping stones.
- **Three fleet types**, all drawn as one triangle with a stripe that names the role:
  - **Battle** (stripe at the tip) destroys other fleets.
  - **Siege** (stripe across the middle) breaks shields and battle stations, and can raze a system for good.
  - **Invasion** (stripe at the base) defeats the garrison and captures the system once no defences or enemy ships are left.
- **Supply and defences:** every shipyard builds the fleet type you choose as long as there is supply. Supply also buys recharging shields and battle stations, which shoot at enemy fleets and stop fleets from passing through. An enemy fleet seizes any convoy that enters its system.
- **Orders are final:** a fleet only stops where it was sent, or where enemy ships or a station block its way. Pause at any time to plan, or run at 2× or 4× speed.
- **A campaign of eight operations:**
  1. a sector with no enemies;
  2. supply runs past pirate stations;
  3. first contact;
  4. holding a chokepoint;
  5. razing enemy mines;
  6. a war on two fronts;
  7. a fortified gauntlet;
  8. a final battle against three powers.

  Each operation unlocks the next and records your best time.
- **Skirmish** against 1 to 3 computer commanders on generated maps of three sizes and three difficulty levels.
- A live battle between computer commanders plays behind the menus.
- Sound: a tracker-style soundtrack, a sound for every event and short spoken reports.
- Mouse, keyboard or gamepad.
- Everything is drawn by code, sharp up to 2560×1440.
- Lean native program:
  - memory: about 30 MB at 1280×720 and 65 MB at 2560×1440;
  - CPU time per frame: about 3 ms at 1280×720 and 7 ms at 2560×1440;
  - no browser engine.

![starlanecommand_title.jpg](documentation/starlanecommand_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [StarlaneCommand-1.0.0-x64-setup.exe](binaries/StarlaneCommand-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Starlane Command" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [StarlaneCommand-1.0.0-x64-portable.zip](binaries/StarlaneCommand-1.0.0-x64-portable.zip) | Unpack anywhere and start `starlanecommand.exe`. Settings and the campaign progress are kept in `StarlaneCommand-Data` next to it as long as `portable.txt` is there. |
| Linux | [StarlaneCommand-1.0.0-linux-x86_64.tar.gz](binaries/StarlaneCommand-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf StarlaneCommand-1.0.0-linux-x86_64.tar.gz` and start `StarlaneCommand-1.0.0-linux-x86_64/starlanecommand`. Needs glibc 2.38 or newer. |
| Linux | `StarlaneCommand-1.0.0-x86_64.flatpak` | Run `flatpak install --user StarlaneCommand-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.StarlaneCommand`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `StarlaneCommand-1.0.0-macos-arm64.zip` | Unpack and move "Starlane Command" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Select a system | click | arrow keys to move between systems, `Enter` | left stick (pointer), `A` |
| Send fleets | drag to the target, or right click it | `S`, then pick the target | `X`, then `A` on the target |
| Send half / all | the ½ button | `H` | `LT` / `RT` |
| Next system with fleets | | `Tab` | `Y` |
| Pause | the pause button | `Space` or `P` | `Back` / `Select` |
| Speed 1× / 2× / 4× | the speed buttons | `+` / `-` | `RB` / `LB` |
| Cancel a target, menu (pause) | the Menu button | `Esc` | `Start` |
| Fullscreen / window | | `F` or `F11` | |
| Sound on/off | | `M` | |

In the menus:
- Up/down (arrows or D-pad) chooses an entry, and left/right changes the volume sliders.
- `Enter` or `A` confirms; `Esc`, `Backspace` or `B` goes back.
- You can always point and click.

With keyboard or gamepad, the pointer jumps from system to system on the map and from button to button in the menus. Right of the last system it moves on to the command panel, and left of the panel it returns to the selected system.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## Getting Started
Start the campaign with *First Light*: there is no enemy yet, only the militias that hold the systems.
1. Drag from your shipyard to a neighbouring system: the route is shown before you let go.
2. Your invasion fleets fight the garrison (the ring inside the border of a system) and take the system when it is gone.
3. Select your shipyard and choose what it builds; each ship costs supply.
4. Keep your lanes connected: mining colonies only deliver to shipyards they can reach through your own systems.

Buy shields and battle stations for systems on the border, bring siege fleets against enemy defences, and watch the rivals: they fight each other too.

![starlanecommand_battle.jpg](documentation/starlanecommand_battle.jpg)

![starlanecommand_route.jpg](documentation/starlanecommand_route.jpg)

![starlanecommand_raze.jpg](documentation/starlanecommand_raze.jpg)

## Campaign and Skirmish
The campaign has eight operations with their own goals: take every system, deliver supply, defeat the enemy, hold a chokepoint for four minutes, raze three mining colonies, or capture two shipyards. Each won operation unlocks the next one and records the best time.

A skirmish is played on a generated sector against one to three computer commanders. Choose the size of the sector and the difficulty; hard commanders think faster and run a richer economy. "New map" picks another sector; the same map number always gives the same sector, in the browser version too.

![starlanecommand_campaign.jpg](documentation/starlanecommand_campaign.jpg)

![starlanecommand_briefing.jpg](documentation/starlanecommand_briefing.jpg)

![starlanecommand_skirmish.jpg](documentation/starlanecommand_skirmish.jpg)

![starlanecommand_results.jpg](documentation/starlanecommand_results.jpg)

## Menus
The pause menu (`Esc` or `Start`) can restart the operation, open the options or abandon it. The options set the volumes, the spoken reports, whether the screen is kept awake, and the fullscreen mode, and can reset the campaign progress. HOW TO PLAY explains the rules on five pages.

![starlanecommand_pause.jpg](documentation/starlanecommand_pause.jpg)

![starlanecommand_options.jpg](documentation/starlanecommand_options.jpg)

![starlanecommand_help.jpg](documentation/starlanecommand_help.jpg)

## Files
The settings, the campaign progress and the best times are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/starlanecommand/` (Flatpak: `~/.var/app/io.github.wagiminator.StarlaneCommand/data/wagiminator/starlanecommand/`) |
| Windows | `%APPDATA%\wagiminator\starlanecommand\` (portable version: `StarlaneCommand-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/starlanecommand/` |

`maxFps=60` in `settings.txt` limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Sound | Web Audio | the same oscillators, filters, envelopes, reverb, echo and compressor in C++ (`synth.cpp`), played with [miniaudio](https://miniaud.io/) |
| Spoken reports | Web Speech API (a voice of the operating system) | recordings |
| Settings, progress | localStorage | `settings.txt` in the user's data folder |

## Simulation
`game.cpp` is `game.js`, `ai.cpp` is `ai.js` and `maps.cpp` is `maps.js`:
- systems, lanes and shortest paths;
- fleets, convoys, production and supply;
- combat, invasion and razing;
- the goals of the operations;
- the computer commanders;
- the eight operations and the map generator of the skirmishes.

The simulation runs in double precision, like JavaScript, and sorts like Chrome (`jssort.h`). It matches the browser version exactly. Given the same random numbers, the native game and the browser code (run in Node.js) end in the same state, down to the last digit:
- battles of computer commanders on all eight operations, ten minutes each;
- battles in six skirmish sectors of every size;
- the generator's maps for 300 seeds in three sizes.

## Rendering
Blend2D draws everything on the CPU with two worker threads:
- the tactical background;
- lanes, systems and their icons, garrisons and defences;
- fleets, convoys, lasers and explosions;
- the panel, the menus and the text.

The picture is drawn at the resolution of the screen or window, up to 2560×1440, the browser version's limit. If drawing a frame takes most of the frame's time, the resolution goes down in steps.

The text is placed as Chrome places it. Its middle and top baselines come from the em square, and letter spacing keeps the kerning.

Measured on a small cloud machine with two cores, a battle of four commanders on a large map takes about 3 ms per frame at 1280×720 and 7 ms at 2560×1440.

## Sound
`synth.cpp` is the synthesizer of `audio.js`, the engine that Ironfall, Garden Siege, Feather Frenzy and Mole Mayhem share:
- band-limited oscillators, the noise buffer and biquad filters with the formulas of the Web Audio specification;
- automation of every parameter, sample by sample;
- the convolution reverb, the echo of the lead voice and the acid bass with its wave shaper;
- Chrome's DynamicsCompressor algorithm.

The seven songs are sequenced live, step by step, as in the browser. Compared with Chrome, recorded offline with the original code, their loudness matches within 0.1 dB.

The spoken reports were recorded once with the open Kokoro speech model (voice af_heart) at the pitch the browser version asks for (`tools/make_voice.py`).

## Changes to the Browser Version
- **Start:** no start picture; the game starts in the main menu with its music. The main menu has a QUIT entry.
- **Screen saver:** held off everywhere except while the game is paused (with the pause key, in the pause menu, or in the options or help opened from it). The browser version keeps the screen awake only during an operation. The option "Keep screen awake: off" still lets the screen saver run.
- **Mouse pointer:** larger than the system's and drawn in the game's style, as an arrow like the fleet triangles. Keyboard and gamepad move the same pointer (the browser draws a reticle for them).
- **Spoken reports:** recordings instead of the speech of the operating system.
- **Files and touch:** settings and the progress are a file instead of localStorage. The native version has no touch input, so the help names the keys and buttons instead.
- **Fixes:**
  - **Options from the pause menu.** In the browser, they replace the operation being played with the battle that runs behind the menus: after "Back", the player watches four computer commanders. Here the menu battle has a simulation of its own.
  - **Keyboard in the options.** In the browser, the focus moves twice per key press there, so that every other entry is skipped. Here it moves once.
  - **Fleet arrivals.** When two fleets of the same kind arrived in the same step, the second one could join the first after it had already merged into a fleet waiting there, and its ships were lost. Such a fleet is skipped here.
  - **Fleets sent by mistake.** Opening the pause menu while dragging kept the drag, and the click on "Resume" could send the fleets to whatever system lay under it. Opening the menu ends the drag here.
  - **Menu during a pause.** After pausing with the pause key, the pause menu did not open.
  - **Scorched Earth.** A target that was captured could no longer be razed, so that the objective was out of reach. The new owner can raze it now, and invasion fleets wait while your siege fleets raze a system.
  - **The Gauntlet.** The briefing called the two enemies allies, but they fight each other. Shipyards that somebody razes no longer block the objective.
  - **Results.** `Esc`, `Backspace` or `B` leaves the screen.

![starlanecommand_icon.png](documentation/starlanecommand_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 536 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the mouse pointer, the screen saver, frame limiter, test mode |
| `src/canvas.h` `.cpp` | 863 | canvas-like 2D layer on Blend2D: paths, dashes, gradients, filled text with Chrome's baselines, letter spacing and glow, fallback symbols |
| `src/core.h` | 49 | helpers: random numbers, Math.hypot as V8 computes it |
| `src/game.h` | 222 | the interfaces of the game modules |
| `src/game.cpp` | 570 | the simulation of `game.js` |
| `src/ai.cpp` | 204 | the computer commanders of `ai.js` |
| `src/maps.cpp`, `src/missions.inc` | 345 | the operations and the map generator of `maps.js` |
| `src/jssort.h` | 270 | Array.prototype.sort as Chrome sorts |
| `src/draw.cpp` | 272 | the look of the tactical display, icons, fleets, widgets, the pointer (`draw.js`) |
| `src/play.cpp` | 779 | the tactical map: drawing the sector, orders, the command panel, the pause menu, events and reports (`play.js`) |
| `src/ui.cpp` | 571 | title, campaign, briefing, skirmish, results, options and help (`ui.js`) |
| `src/synth.h` `.cpp` | 823 | the synthesizer, songs and effects of `audio.js` |
| `src/audio.h` `.cpp` | 234 | sound output with miniaudio, the spoken reports |
| `src/input.h` `.cpp` | 232 | keyboard, mouse and gamepad with the browser's key names, the standard button layout and the gamepad pointer |
| `src/store.h` `.cpp` | 76 | settings, data folder |
| `src/states.h`, `src/prof.h` | 58 | state machine, section timer for the test mode |
| `tools/make_voice.py` | 60 | records the spoken reports |

Folders in `sources`:
- `data`: fonts and the spoken reports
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
./build/starlanecommand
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
| `packaging/ci/linux.sh` | `dist/StarlaneCommand-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/StarlaneCommand-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\StarlaneCommand-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/StarlaneCommand-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_StarlaneCommand`.

## Test Mode
`starlanecommand --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start any screen, operation or skirmish, let the computer play for a while and give orders.

Examples:
```
starlanecommand --test --mission 3 --seed 5 --auto --sim 40 --freeze --shot contact.png
starlanecommand --test --mission 1 --hold 150,380@0.5 --move 330,250@0.7 --release @0.8 --seconds 5 --shot order.png
starlanecommand --test --skirmish 4,large,hard,777 --seed 2 --auto --sim 300 --dump state.txt --seconds 0.1
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `missions`, `skirmish`, `options`, `help`, `results`) |
| `--briefing N`, `--mission N` | the briefing of operation N (1–8), or the operation itself |
| `--skirmish P,SIZE,LEVEL,SEED` | a skirmish with P commands (2–4), `small`/`medium`/`large`, `easy`/`normal`/`hard` and a map number |
| `--auto` | the computer commands Blue too |
| `--sim SECONDS` | runs the operation that long without drawing first |
| `--dump FILE` | writes the state of the simulation as text |
| `--select KEY`, `--menu`, `--speed N`, `--freeze` | selects a system (its key, such as `ALT` or `S0`), opens the pause menu, sets the speed (0–2), stops the simulation for a still picture |
| `--seed N` | random numbers as `U.rng(N)` of the browser version, so that a run can be repeated in both |
| `--press KEY@sec`, `--click X,Y@sec`, `--rclick X,Y@sec`, `--move X,Y@sec`, `--hold X,Y@sec`, `--release @sec` | input at that time |
| `--song NAME`, `--sfx NAME@sec,...`, `--jingle NAME`, `--say TEXT` | plays music, effects or a report (to record them) |
| `--scale S` | resolution 1280×720 times S |
| `--prof`, `--every N` | the time of the parts of a frame; draw only every n-th frame |
| `--gendump FILE` | the generator's maps of seeds 1–300 in three sizes |
| `--shot frame.png` | where to save the last frame |

Environment variables:
- `SL_AUDIO_WAV=file.wav` records the sound of the test run into a file.
- `SL_SAY_LOG=1` lists every report the game asks for.
- `SL_FPS=1` logs the frame rate, the drawing time and the resolution in the normal game.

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
- Spoken reports: recorded with the Kokoro speech model (Apache License 2.0).
