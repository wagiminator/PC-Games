# MAGIC SMOKE
MAGIC SMOKE is a logic puzzle for Linux, Windows and macOS, in English and German. Everybody who has ever held a soldering iron knows that electronic devices run on magic smoke: once it gets out, they stop working. So find the faulty parts on the board **without letting their smoke out**. It is Minesweeper on a circuit: the squares are parts, and the neighbours are not the parts nearby but those **at the other ends of the traces**.

- **Measuring:** the meter shows on every good part how many of the directly connected parts are faulty. A part without faulty neighbours passes the current on, and the next ones are measured by themselves.
- **The smoke:** measure a faulty part, and it goes up in smoke. You have three spare parts; with the third the board is lost.
- **Parts with their own rules:** a light-emitting diode cannot count, it is only green (nothing faulty next to it) or red. A diode looks in one direction only.
- **No guessing:** every board can be solved by thinking. The hint button explains the next step: which reading to look at and what follows from it.
- **Five orders** from customers with peculiar devices, from Hilda Klopp's doorbell to the synthesizer of Gerhard (71), up to three stars each.
- **The board of the day:** the same for everybody, small at the start of the week and large at the weekend. Whoever solves one every day collects days in a row.
- **Odds and ends:** new boards without end in three sizes, with best times.

A board takes between one and ten minutes.

![magicsmoke_title.jpg](documentation/magicsmoke_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [MagicSmoke-1.0.0-x64-setup.exe](binaries/MagicSmoke-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Magic Smoke" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [MagicSmoke-1.0.0-x64-portable.zip](binaries/MagicSmoke-1.0.0-x64-portable.zip) | Unpack anywhere and start `magicsmoke.exe`. Results and settings are kept in `MagicSmoke-Data` next to it as long as `portable.txt` is there. |
| Linux | [MagicSmoke-1.0.0-linux-x86_64.tar.gz](binaries/MagicSmoke-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf MagicSmoke-1.0.0-linux-x86_64.tar.gz` and start `MagicSmoke-1.0.0-linux-x86_64/magicsmoke`. Needs glibc 2.38 or newer. |
| Linux | `MagicSmoke-1.0.0-x86_64.flatpak` | Run `flatpak install --user MagicSmoke-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.MagicSmoke`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `MagicSmoke-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Choose a part (its traces light up) | point at it | arrow keys | left stick |
| Measure | left click | `Space` or `Enter` | A |
| Put red tape on a part that must be faulty, or take it off | right click | `X` | B |
| Measure everything around a number that has enough tape | click on the number | `Space` on the number | A |
| Hint | button | `H` | Y |
| New board (board of the day: start again) | button | `N` | |
| Pause | | `Esc` | |
| Full screen | | `F` or `F11` | |

- **Start with the easy ones:** a number that is as large as the number of its open neighbours marks them all. A number with enough tape around it makes the rest safe.
- **Compare two numbers** that share neighbours: what one of them does not explain must be found next to the other one.
- **The slip** on the left tells how many parts are faulty. This often decides the last ones.
- In the odds and ends and on the board of the day the clock is running: smoke costs 30 seconds, a hint 15. On the board of the day it keeps counting when you start again, and the first solution of the day is the one that counts.

Results and settings are kept in `MagicSmoke-Data` next to it as long as `portable.txt` is there. |
| Linux | [MagicSmoke-1.0.0-linux-x86_64.tar.gz](binaries/MagicSmoke-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf MagicSmoke-1.0.0-linux-x86_64.tar.gz` and start `MagicSmoke-1.0.0-linux-x86_64/magicsmoke`. Needs glibc 2.38 or newer. |
| Linux | `MagicSmoke-1.0.0-x86_64.flatpak` | Run `flatpak install --user MagicSmoke-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.MagicSmoke`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `MagicSmoke-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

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
- Windows: `%APPDATA%\wagiminator\magicsmoke\` (portable version: `MagicSmoke-Data` next to the program),
- Linux: `~/.local/share/wagiminator/magicsmoke/` (Flatpak: `~/.var/app/io.github.wagiminator.MagicSmoke/data/wagiminator/magicsmoke/`),
- macOS: `~/Library/Application Support/wagiminator/magicsmoke/`.

![magicsmoke_job.jpg](documentation/magicsmoke_job.jpg)
![magicsmoke_smoke.jpg](documentation/magicsmoke_smoke.jpg)
![magicsmoke_power.jpg](documentation/magicsmoke_power.jpg)
![magicsmoke_day.jpg](documentation/magicsmoke_day.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `options`, `job`). The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen, up to 2560×1440. A frame takes about 1 ms of processor time at 1280×720. The board is painted once and then only copied.

## The Boards
`board.cpp` knows nothing about pictures. It puts parts on a grid, leaves a few holes, connects everything with a random tree and adds further traces; at most one diagonal per square, so no trace crosses another. What a part is follows from its legs: one leg is a test point, two in line a resistor or a diode, two around a corner a capacitor or an LED, three a transistor, more a chip.

Then the faults are spread, and the program solves the board itself, only with what a player can see:

1. one reading alone tells it,
2. two readings together tell it,
3. all readings and the number of faults together tell it (every arrangement that fits is tried).

A board on which this gets stuck is thrown away, and so is one that is too easy for its size. The hints use the same three steps, so they always name the easiest conclusion that is possible at the moment.

| Board | Parts | Faults | LEDs | Diodes |
|:-|-:|-:|-:|-:|
| Doorbell | 10 | 2 | | |
| Toaster | 17 | 4 | | |
| Kitchen radio | 21 | 6 | 2 | |
| Cleaning robot | 26 | 8 | 2 | 2 |
| Synthesizer | 32 | 10 | 3 | 3 |
| Odds and ends: small / medium / large | 17 / 26 / 32 | 4 / 8 / 10 | 1 / 2 / 3 | 1 / 2 / 3 |

The date is the seed of the board of the day. It needs no server: the generator uses its own shuffling instead of the one of the C++ library, which differs from compiler to compiler.

## Sound
All effects are calculated by `tools/make_sfx.py`, from the beep of the meter to the doorbell and the synthesizer. The music, *Late at the Bench* for guitar, flute and accordion, is a score in plain text (`data/music/workshop.orc`), played live from the samples in `data/banks`; `tools/workshop_tune.py` wrote it.

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `board.cpp/.h` | making boards, measuring, drawing conclusions |
| `job.cpp` | an order: measuring, tape, smoke, hints, the invoice |
| `view.cpp` | the board as a picture: parts, traces, print |
| `menus.cpp`, `ui.cpp` | title, options, the customers and the board of the day; text, buttons, gamepad pointer |
| `audio.cpp/.h`, `music/` | effects; the music |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

The texts stand in the source in both languages: `T("english", "deutsch")`. Tools: `boards.cpp` (makes and solves hundreds of boards and counts), `make_sfx.py` (sound effects), `workshop_tune.py` (the music; needs the score helpers of the sound generator), `check_glyphs.py` (characters the fonts cannot draw).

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
./build/magicsmoke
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
| `packaging/ci/linux.sh` | `dist/MagicSmoke-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/MagicSmoke-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\MagicSmoke-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/MagicSmoke-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_MagicSmoke`.

## Test Mode
`magicsmoke --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
magicsmoke --test --state job --level 2 --board 3 --auto --seconds 9.6 --shot power.png
magicsmoke --test --lang de --state job --level 8 --seconds 2 --press KeyH@1 --shot day.png
```

| Option | Effect |
|:-|:-|
| `--state S` | the screen to start from (`title`, `options`, `job`) |
| `--level N`, `--board SEED` | the order (0 to 4), odds and ends (5 to 7), the board of the day (8); the number of the board |
| `--auto` | the computer solves the board |
| `--lang de\|en`, `--set KEY=VALUE` | the language; a stored value |
| `--press KEY@sec`, `--click X,Y@sec`, `--move X,Y@sec`, `--rdrag X,Y,X,Y@sec,dur` | input at that time (`--rdrag`: right button) |
| `--seed N`, `--scale K`, `--every N`, `--series S PREFIX`, `--shot frame.png` | random numbers, size, draw every n-th frame, pictures |

Environment variables: `MS_AUDIO_WAV=file.wav` records the sound of a test run, `MS_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Righteous, Barlow Semi Condensed and Patrick Hand: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples: FreePats nylon guitar, steel strings by Jeff Learman, flute from Versilian Studios Chamber Orchestra 2 Community Edition, percussion from the Versilian Community Sample Library (all CC0); the accordion is calculated.
