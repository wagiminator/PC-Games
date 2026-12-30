# ODD STEPS
ODD STEPS is a rhythm game turned upside down, for Linux, Windows and macOS, in English and German. Something enormous listens below the desert. It has no eyes, its head is one great ear made of petals, and it learns how you walk. So walk as if nobody were walking: **whoever keeps time gets eaten.**

- **One button, one step.** What counts is only the pause between two steps, and it must never be the one that is expected.
- **A listener that really learns:** it remembers your last pauses, and it notices habits such as limping, waltzing or going round in circles. The rings in the sand show what it expects.
- **Eight crossings with rules of their own:** booming sand, a feast with treacherously good music, quicksand, a sandstorm, a canyon that answers, and a goat that has decided to come along. At the last one everything is the other way round.
- **An open desert** without end, and a **desert of the day** that is the same for everybody.
- **Three levels of difficulty**, and three ways to play: with rings, with rings that only flash up, or by ear alone.

A crossing takes less than a minute.

![oddsteps_title.jpg](documentation/oddsteps_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [OddSteps-1.0.0-x64-setup.exe](binaries/OddSteps-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Odd Steps" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [OddSteps-1.0.0-x64-portable.zip](binaries/OddSteps-1.0.0-x64-portable.zip) | Unpack anywhere and start `oddsteps.exe`. Results and settings are kept in `OddSteps-Data` next to it as long as `portable.txt` is there. |
| Linux | [OddSteps-1.0.0-linux-x86_64.tar.gz](binaries/OddSteps-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf OddSteps-1.0.0-linux-x86_64.tar.gz` and start `OddSteps-1.0.0-linux-x86_64/oddsteps`. Needs glibc 2.38 or newer. |
| Linux | `OddSteps-1.0.0-x86_64.flatpak` | Run `flatpak install --user OddSteps-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.OddSteps`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `OddSteps-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| One step | arrow left or right, `A`, `D`, `Space` | left or right button | A, shoulder buttons |
| Put up a thumper | arrow down, `T` | middle button | B, X |
| Pause | `Esc` | | Start |
| Full screen / sound off | `F` or `F11` / `M` | | |

After every step a bright wave runs over the sand. Every pause that you have used leaves a red ring at the place where the wave was, and it fades from step to step. **Take the next step while the wave is white**, that is between the rings. Steps that were expected make the listener attentive, and it comes nearer; when it is quite sure, it opens its petals. Do not wait for too long either: the water runs out.

| In the desert | |
|:-|:-|
| Shining plates | They boom: a step on them is always heard. |
| Thumper | It lures the listener away for eight paces. Then it is eaten. |
| Violet quicksand | You sink if you stand still for too long. |
| The goat | It hops after you when it likes, and its hooves leave rings too. If you step before it jumps, both land together, and nobody hears the goat. |
| Sandstorm | A gust hides the rings, but it hides most of your steps as well. |
| Echo | A turquoise ring: a step at that very moment is never heard, whatever the red rings say. |

Every crossing has three petals to earn: for getting across, for being expected by 20 percent at most, and for a quarter of the water left. Results are kept for every level of difficulty and every way to play.

Results and settings are kept in `OddSteps-Data` next to it as long as `portable.txt` is there. |
| Linux | [OddSteps-1.0.0-linux-x86_64.tar.gz](binaries/OddSteps-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf OddSteps-1.0.0-linux-x86_64.tar.gz` and start `OddSteps-1.0.0-linux-x86_64/oddsteps`. Needs glibc 2.38 or newer. |
| Linux | `OddSteps-1.0.0-x86_64.flatpak` | Run `flatpak install --user OddSteps-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.OddSteps`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `OddSteps-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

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
- Windows: `%APPDATA%\wagiminator\oddsteps\` (portable version: `OddSteps-Data` next to the program),
- Linux: `~/.local/share/wagiminator/oddsteps/` (Flatpak: `~/.var/app/io.github.wagiminator.OddSteps/data/wagiminator/oddsteps/`),
- macOS: `~/Library/Application Support/wagiminator/oddsteps/`.

![oddsteps_goat.jpg](documentation/oddsteps_goat.jpg)
![oddsteps_swallowed.jpg](documentation/oddsteps_swallowed.jpg)
![oddsteps_canyon.jpg](documentation/oddsteps_canyon.jpg)
![oddsteps_journey.jpg](documentation/oddsteps_journey.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `journey`, `walk`, `help`, `options`). The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen, up to 3840×2160. During a crossing the desert is a picture of its own, at most 2560×1440 and coarser when the computer is slow, while texts and buttons are always drawn at the full resolution. A frame takes about 3 ms of processor time at 1280×720.

## The Listener
`listener.h` has a few dozen lines and depends on nothing. It works with the logarithms of the pauses, because half a second more matters less after two seconds than after a tenth. The expectation of a step after the time *t* is made up of two parts:

- Every one of the last five to seven pauses leaves a bell curve around itself that fades with every step. They are combined like independent chances, so the gaps between them stay open.
- What followed the last time after a similar pause counts as well, and that memory is three times as long. It gives away limping and every other pattern.

The rings are drawn directly from this function, so they show exactly what the listener knows. `tools/walkers.cpp` sends different walkers over the sand and counts who arrives:

| Walker (normal, crossings 1, 2 and 4) | gets across |
|:-|-:|
| walks evenly, limps or waltzes | never |
| tries to walk at random | sometimes |
| looks at the rings, somewhat inexactly | 90 / 34 / 37 % |
| looks at the rings, exactly | almost always |

## Figures
The walker, the goat and the listener are painted cut-out puppets. `figures.cpp` bends every part of them on a coarse grid in each frame: cloak, scarf and petals also move while everybody stands still. The legs have a hip and a knee, and the foot that stands on the sand really stays in its place. Every figure is coloured once for the light of each desert. The near petals of the listener are a layer of their own, so that somebody can stand between them.

## Sound
All effects are calculated by `tools/make_sfx.py`, apart from the voice of the goat and the gust. The four pieces of music are scores in plain text (`data/music/*.orc`), played live from the samples in `data/banks`. *Listening Sand* and *Two Moons* have no beat at all, on purpose. *The Feast* has far too much of it, also on purpose. *The Ride* is the tune that is walked note for note at the end. The scripts in `tools/music` wrote them.

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `listener.h` | what the listener expects, and the levels of difficulty |
| `stages.cpp` | the crossings, the desert of the day, results |
| `walk.cpp` | a crossing: steps, rings, goat, storm, echo, the call, the result |
| `figures.cpp` | the puppets |
| `desert.cpp` | skies, dunes, sand, wind |
| `menus.cpp`, `ui.cpp` | title, journey, help, options; text, buttons, gamepad pointer |
| `audio.cpp/.h`, `music/` | effects; the music |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

Tools: `walkers.cpp` (measuring the difficulty), `cutout.py` (cuts the figures out of the paintings in `tools/img`), `make_sfx.py` (sound effects), `music/` (the scores; need the helpers of the sound generator), `check_glyphs.py` (characters the fonts cannot draw).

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
./build/oddsteps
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
| `packaging/ci/linux.sh` | `dist/OddSteps-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/OddSteps-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\OddSteps-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/OddSteps-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_OddSteps`.

## Test Mode
`oddsteps --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
oddsteps --test --state walk --stage 5 --board 3 --auto --press Enter@1 --seconds 12 --shot canyon.png
oddsteps --test --lang de --state walk --stage 3 --ease 2 --auto --every 30 --press Enter@2 --seconds 90
```

| Option | Effect |
|:-|:-|
| `--state S` | the screen to start from (`title`, `journey`, `walk`, `help`, `options`) |
| `--stage N`, `--ease N`, `--board SEED` | the crossing (0 to 7, 8 open desert, 9 desert of the day); easy to hard (0 to 2); the number of the desert |
| `--day YYYYMMDD` | the date for the desert of the day |
| `--auto`, `--level N` | the computer walks: 0 inexactly, 1 evenly, 2 exactly |
| `--lang de\|en`, `--set KEY=VALUE` | the language; a stored value |
| `--press KEY@sec`, `--hold-keys sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--seed N`, `--scale K`, `--every N`, `--series S PREFIX`, `--shot frame.png` | random numbers, size, draw every n-th frame, pictures |

Environment variables: `OS_AUDIO_WAV=file.wav` records the sound of a test run, `OS_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Italiana, Cormorant Garamond and Barlow Semi Condensed: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples: Versilian Studios Chamber Orchestra 2 Community Edition, Versilian Community Sample Library, FreePats, steel-string guitar by Jeff Learman (all CC0).
