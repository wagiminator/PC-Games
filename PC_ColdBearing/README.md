# COLD BEARING
COLD BEARING is a submarine duel for Linux, Windows and macOS, in English and German. The idea is as old as squared paper: Battleships. But here both ships move, and nobody says "miss". You sit in the control room at a sea chart and **never see the enemy, you only hear him**. You turn the hydrophone, listen for his screw, draw bearings with a pencil and guess where he is, where he is going and how deep he runs. Two hits sink a boat.

- **Listening with your ears:** the hydrophone points where the mouse points, and what lies to the right of it sounds on the right. The beat of the screw tells the speed. A freighter thumps, a whale sings, a decoy sounds almost like a boat – almost.
- **Silence has a price:** the faster you go, the farther you are heard and the less you hear yourself. A dashed circle on the chart shows how loud you are.
- **The ping:** one key press shows an echo of everything out there: the enemy, but also wrecks, whales and freighters. And from now on he knows where you are.
- **The layer:** at 60 metres cold water begins. Hardly any sound gets through, and torpedoes stay on their side of it.
- **The chart:** bearings cross where he is; a guess with course and speed sails on by itself. Every battle has a new chart with islands, shallows and wrecks.
- **Three captains** who get exactly the same reports as you do: Barnaby Finch is loud and impatient, Ingrid Holm knows the layer and decoys, Silas Grey is rarely heard and knows every wreck.
- **The replay:** after the battle the chart shows both courses, every torpedo, every ping, the freighters and the whales – and how close you really were.
- **A training** of about five minutes explains everything step by step.

A battle takes five to ten minutes. Headphones are recommended.

![coldbearing_title.jpg](documentation/coldbearing_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [ColdBearing-1.0.0-x64-setup.exe](binaries/ColdBearing-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Cold Bearing" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [ColdBearing-1.0.0-x64-portable.zip](binaries/ColdBearing-1.0.0-x64-portable.zip) | Unpack anywhere and start `coldbearing.exe`. Results and settings are kept in `ColdBearing-Data` next to it as long as `portable.txt` is there. |
| Linux | [ColdBearing-1.0.0-linux-x86_64.tar.gz](binaries/ColdBearing-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf ColdBearing-1.0.0-linux-x86_64.tar.gz` and start `ColdBearing-1.0.0-linux-x86_64/coldbearing`. Needs glibc 2.38 or newer. |
| Linux | `ColdBearing-1.0.0-x86_64.flatpak` | Run `flatpak install --user ColdBearing-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.ColdBearing`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `ColdBearing-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
| Action | Mouse / keyboard | Gamepad |
|:-|:-|:-|
| Point the hydrophone | move the mouse over the chart or the waterfall screen | left stick |
| Sail there | left click on the chart | A |
| Draw a bearing to the noise next to the pointer | right click | B |
| Draw a guess with course and speed (the arrow is the way of one minute) | drag with the right button | hold B and move |
| Engine faster / slower | `W` `S`, up / down, mouse wheel, the telegraph | D-pad up / down |
| Rudder | `A` `D`, left / right | D-pad left / right |
| Below or above the layer | `E` | LB |
| Ping | `Space` | Y |
| Aim a torpedo, then click; `E` or the wheel chooses its side of the layer | `T` | X, then A |
| Decoy | `C` | RB |
| Time ×4 (stops by itself when something happens) | `Tab` | RT |
| Erase the drawings | `X` | Select |
| Pause | `Esc` | Start |
| Full screen / sound off | `F` or `F11` / `M` | |

- **Bearings:** one line tells the direction, not the distance. Sail across it and take a second one: he is where they cross. With an old line think of how far he has gone since then.
- **Torpedoes:** eight, in two tubes that take 18 seconds to load. A torpedo runs straight to the place you clicked and then looks for the loudest thing nearby on its side of the layer. While you aim, a small blue ring shows where your guess will be when it arrives.
- **When one comes for you:** change depth, drop a decoy, get out of its way.
- **Where to hide:** behind islands, below the layer, in the noise of a freighter – or standing still, which is quiet, but still standing.
- When both boats have fired all their torpedoes, the battle ends; the less damaged boat wins.

Results and settings are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\coldbearing\` (portable version: `ColdBearing-Data` next to the program),
- Linux: `~/.local/share/wagiminator/coldbearing/` (Flatpak: `~/.var/app/io.github.wagiminator.ColdBearing/data/wagiminator/coldbearing/`),
- macOS: `~/Library/Application Support/wagiminator/coldbearing/`.

![coldbearing_battle.jpg](documentation/coldbearing_battle.jpg)
![coldbearing_bearing.jpg](documentation/coldbearing_bearing.jpg)
![coldbearing_torpedo.jpg](documentation/coldbearing_torpedo.jpg)
![coldbearing_replay.jpg](documentation/coldbearing_replay.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `help`, `options`, `room`, `debrief`). The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen, up to 3840×2160. A frame takes about 1 ms of processor time at 1280×720. The chart is painted once per battle and then only copied.

## The Sea
`sim.cpp` knows nothing about pictures or loudspeakers. Every source has a noise level that depends on its speed; it falls with the square of the distance, to 15 % through the layer and to 3 % behind land. What a boat hears is this level divided by its own noise floor, which grows with its own speed. Weak signals give inaccurate bearings, and a loud neighbour drowns a quiet one. Sound travels at 1.5 km/s as in the real sea, so an echo takes its time.

| Speed | Noise | Heard by a creeping boat at |
|:-|:-|:-|
| stop | 0.02 | about 1 km |
| slow | 0.12 | about 2 km |
| half | 0.5 | about 5 km |
| full (above / below the layer) | 2.0 / 1.3 | about 9 / 8 km |

## The Captains
`captain.cpp` steers the other boat. It never reads your position. It keeps 420 guesses of where you could be, how fast and how deep. Every bearing, every echo and also every silence makes some of them more likely and others less; unlikely ones die out, likely ones multiply (a particle filter). Before a shot the captain counts how many of his guesses the torpedo would find. He hears how fast a torpedo gets louder, works out its distance and its side of the layer, and dives at the last moment. The three captains differ in patience, accuracy, reaction and in how easily a decoy fools them. The only thing Silas Grey knows more than you are the places of the wrecks.

`tools/duel.cpp` lets two captains fight without pictures, a few hundred times faster than real time; the skills were tuned with it.

## Sound
The sea is calculated while the game runs (`seasound.cpp`): a screw is filtered noise that swells with every blade, and no two blades of a real screw are the same. The blade rate follows the speed of the boat. Pings, torpedo tubes and explosions are calculated by `tools/make_sfx.py`. There is no music during a battle, you are supposed to listen. The piece in the menus, *Deep Water* for piano, cello and double bass, is a score in plain text (`data/music/title.orc`), played live from the samples in `data/banks`.

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `sim.cpp/.h` | the chart, the boats, sound, torpedoes, echoes, traffic |
| `captain.cpp` | the captain of the other boat |
| `room.cpp` | the control room: chart, instruments, orders, reports, training |
| `paper.cpp` | the chart as a picture |
| `debrief.cpp` | the replay |
| `menus.cpp`, `ui.cpp` | title, help, options; text, buttons, gamepad pointer |
| `seasound.cpp/.h`, `audio.cpp/.h`, `music/` | the sea; effects and voices; the music |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

The texts stand in the source in both languages: `T("english", "deutsch")`. Tools: `duel.cpp` (captain against captain), `make_sfx.py` (sound effects), `check_glyphs.py` (characters the fonts cannot draw).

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
./build/coldbearing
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
| `packaging/ci/linux.sh` | `dist/ColdBearing-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/ColdBearing-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\ColdBearing-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/ColdBearing-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_ColdBearing`.

## Test Mode
`coldbearing --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
coldbearing --test --state room --level 1 --room 77 --auto --seconds 160 --every 60 --shot battle.png
coldbearing --test --state room --level 3 --auto --seconds 150 --every 60
```

| Option | Effect |
|:-|:-|
| `--state S` | the screen to start from (`title`, `help`, `options`, `room`, `debrief`) |
| `--level N`, `--room SEED` | the captain (0 to 2) or the training (3); the number of the chart |
| `--auto` | the computer plays your side, too |
| `--lang de\|en`, `--set KEY=VALUE` | the language; a stored value |
| `--press KEY@sec`, `--click X,Y@sec`, `--move X,Y@sec`, `--drag` / `--rdrag X0,Y0,X1,Y1@sec,dur` | input at that time |
| `--seed N`, `--scale K`, `--every N`, `--series S PREFIX`, `--shot frame.png` | random numbers, size, draw every n-th frame, pictures |

Environment variables: `CB_AUDIO_WAV=file.wav` records the sound of a test run, `CB_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Oswald, Source Sans 3 and Cormorant Garamond: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples of piano, cello and double bass: Versilian Studios Chamber Orchestra 2 Community Edition (CC0).
