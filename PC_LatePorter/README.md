# THE LATE PORTER
THE LATE PORTER is a pinball mystery for Linux, Windows and macOS, in English and German, with voices. The ball is the ghost of a porter, and somebody is to blame for that. Between midnight and six o'clock he rolls through the house, looks for traces, knocks at doors, and has to name the culprit before the clock strikes. After forty years of service one does not leave with loose ends.

- **Three tables with rules of their own:** a grand hotel, a night train that stops four times on the way, and an opera house with a revolving stage.
- **A new case every night:** eighteen suspects, six in every house. Three places on the table each hide one trace of the culprit; the rooms tell which suspect it fits.
- **The finale:** nobody believes a ghost. So haunt the culprit's door three times, with a second ghost to help you, until there is a confession.
- **Three levels of difficulty:** on the hardest one of the three traces is planted.
- **Eighteen confessions** to collect, all of them spoken and all of them petty.

A night takes five to eight minutes.

![lateporter_title.jpg](documentation/lateporter_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [LatePorter-1.0.0-x64-setup.exe](binaries/LatePorter-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "The Late Porter" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [LatePorter-1.0.0-x64-portable.zip](binaries/LatePorter-1.0.0-x64-portable.zip) | Unpack anywhere and start `lateporter.exe`. Results and settings are kept in `LatePorter-Data` next to it as long as `portable.txt` is there. |
| Linux | [LatePorter-1.0.0-linux-x86_64.tar.gz](binaries/LatePorter-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf LatePorter-1.0.0-linux-x86_64.tar.gz` and start `LatePorter-1.0.0-linux-x86_64/lateporter`. Needs glibc 2.38 or newer. |
| Linux | `LatePorter-1.0.0-x86_64.flatpak` | Run `flatpak install --user LatePorter-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.LatePorter`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `LatePorter-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Flippers | arrow keys left and right, `A` and `D`, both `Shift` or both `Ctrl` keys | left and right button | shoulder buttons |
| Start the ball: hold and let go | `Space` | right button | A |
| Nudge the table (not too often) | `Space`, arrow up | middle button | A, left stick up |
| Leave a room sooner | a flipper key | a button | a shoulder button |
| Pause | `Esc` | | |
| Full screen / sound off | `F` or `F11` / `M` | | |

1. **Look for traces.** Blinking arrows show where: the two lanes at the sides and the pocket on the left.
2. **Knock at doors.** The first hit on a door is a knock, the second one takes you inside: now you know what this suspect smells of, drinks or wears. The notebook keeps everything.
3. **Name the culprit** when only one suspect fits all the traces: at the reception, to the guard in the nose of the engine or at the stage door.
4. **Haunt the culprit's door** three times. That brings the confession and three stars. Without it the culprit is only arrested: two stars.

Losing the ball costs ten minutes, a wrong name an hour. The pocket on the right gives ten minutes back, once a minute. Light all the lanes under the roof, and everything counts double for twenty seconds.

| House | What is special |
|:-|:-|
| Grand Hotel | Every second ring of the reception bell opens a room in the guest book. |
| Night Express | Before each of the four stations somebody packs. Hit the blinking door, or the passenger gets off: an innocent one costs ten minutes, the culprit your confession. |
| Opera House | The six dressing rooms are on a revolving stage, and only three doors face you at a time. The crank, the boxes and the flies turn it. Between the acts it is dark: only the ghost shines, and everything counts double. |

| Level | |
|:-|:-|
| Easy | the clock is slower, mistakes cost half as much, the ball is protected for longer |
| Normal | three traces, six suspects, six hours |
| Hard | one trace is planted, the opposite is true. Go to a place a second time to find out whether its trace is genuine. Solved cases count one and a half times. |

Results and settings are kept in `LatePorter-Data` next to it as long as `portable.txt` is there. |
| Linux | [LatePorter-1.0.0-linux-x86_64.tar.gz](binaries/LatePorter-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf LatePorter-1.0.0-linux-x86_64.tar.gz` and start `LatePorter-1.0.0-linux-x86_64/lateporter`. Needs glibc 2.38 or newer. |
| Linux | `LatePorter-1.0.0-x86_64.flatpak` | Run `flatpak install --user LatePorter-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.LatePorter`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `LatePorter-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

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
- Windows: `%APPDATA%\wagiminator\lateporter\` (portable version: `LatePorter-Data` next to the program),
- Linux: `~/.local/share/wagiminator/lateporter/` (Flatpak: `~/.var/app/io.github.wagiminator.LatePorter/data/wagiminator/lateporter/`),
- macOS: `~/Library/Application Support/wagiminator/lateporter/`.

![lateporter_hotel.jpg](documentation/lateporter_hotel.jpg)
![lateporter_train.jpg](documentation/lateporter_train.jpg)
![lateporter_theatre.jpg](documentation/lateporter_theatre.jpg)
![lateporter_confession.jpg](documentation/lateporter_confession.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `select`, `night`, `album`, `help`, `options`). The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen, up to 3840×2160. A frame takes about 1 ms of processor time at 1280×720; the table and the pictures are scaled once and then only copied.

## The Tables
`table.cpp` knows nothing about pictures or the story. A table consists of lines, arcs, posts, bumpers and holes; the ball is moved in 32 small steps per 1/60 s, so that it cannot slip through a wall at full speed. The flippers are accelerated like real ones, and the ball gets the speed of the spot where they touch it: early and late hits go to different places. Friction grows with the pressure, so a ball rolls freely down a slope but loses speed in a hard hit. The revolving stage is a hexagon whose sides move: it carries the ball along.

`tools/bot.cpp` plays hundreds of balls with human reaction times and counts what gets hit, where a ball is lost, and where one could get stuck; `tools/fan.cpp` draws all the shots a flipper can make. With them the walls were put where they are now.

| | Hotel | Train | Theatre |
|:-|-:|-:|-:|
| mean time of a ball | 26 s | 21 s | 22 s |

## The Cases
Every suspect has three traits with two values each, and no two suspects have all three in common. So three traces always point to exactly one of them, and often fewer are enough. On the hardest level the trace that is planted shows the opposite, and the notebook tells when nobody fits any more.

## Sound
All effects are calculated by `tools/make_sfx.py`. The four pieces of music are scores in plain text (`data/music/*.orc`), played live from the samples in `data/banks`: *The Night Porter* for string quartet, *Night Express* for a swing band, *The Last Curtain*, a waltz, and *The Haunting* for the finale. The scripts in `tools/music` wrote them.

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `table.cpp/.h` | the three tables: walls, flippers, balls, the stage |
| `night.cpp` | a night: the case, the notebook, the clock, the rules of the houses, the finale |
| `houses.cpp` | the suspects, the traces and everything that is said, in both languages |
| `view.cpp` | pictures, the table and what moves on it |
| `menus.cpp`, `ui.cpp` | title, choice of the house, confessions, help, options; text, buttons, gamepad pointer |
| `audio.cpp/.h`, `music/` | effects and voices; the music |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

Tools: `bot.cpp`, `fan.cpp` and `fan.py` (measuring a table), `make_sfx.py` (sound effects), `music/` (the scores; need the helpers of the sound generator), `check_glyphs.py` (characters the fonts cannot draw).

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
./build/lateporter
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
| `packaging/ci/linux.sh` | `dist/LatePorter-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/LatePorter-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\LatePorter-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/LatePorter-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_LatePorter`.

## Test Mode
`lateporter --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
lateporter --test --state night --house 1 --board 3 --auto --seconds 72 --shot train.png
lateporter --test --lang de --state night --house 2 --hard 2 --auto --every 60 --seconds 600
```

| Option | Effect |
|:-|:-|
| `--state S` | the screen to start from (`title`, `select`, `night`, `album`, `help`, `options`) |
| `--house N`, `--hard N`, `--board SEED` | hotel, train, theatre (0 to 2); easy to hard (0 to 2); the number of the case |
| `--level 1` | all the traces and rooms are known |
| `--auto` | the computer plays |
| `--lang de\|en`, `--set KEY=VALUE` | the language; a stored value |
| `--press KEY@sec`, `--hold-keys sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--seed N`, `--scale K`, `--every N`, `--series S PREFIX`, `--shot frame.png` | random numbers, size, draw every n-th frame, pictures |

Environment variables: `LP_AUDIO_WAV=file.wav` records the sound of a test run, `LP_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Limelight, Barlow Semi Condensed and Patrick Hand: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples: Versilian Studios Chamber Orchestra 2 Community Edition, Versilian Community Sample Library, FreePats, steel-string guitar by Jeff Learman (all CC0).
