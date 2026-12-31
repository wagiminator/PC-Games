# ALL AS USUAL
ALL AS USUAL is a spot-the-difference game played from the other side, for Linux, Windows and macOS, in English and German with voices. You hang upside down from the window frame, you have one endlessly long arm and a crate full of rubbish. Swap the golden egg for a potato, the general for a walrus and the grandfather clock for an ironing board, **and hope that nobody notices.**

- **They remember what they saw last.** So nobody misses the general if there was a walrus yesterday. Go in small steps, and in the end a child's drawing hangs on the wall.
- **Four homes, and everybody sees badly in a way of their own:** a short-sighted widow, a captain with a parrot that tells on you, a night watchman who only sees outlines in the dark, and a painter without her glasses who only sees colours.
- **32 treasures and 64 stand-ins**, each of them worth a line in the local paper.
- **Music that takes part:** as long as the gramophone is there, a band plays. Once it is stolen, the burglar has to make the music himself.
- **An order of the day** that is the same for everybody, a catalogue to fill, three levels of difficulty, and an ending that you will not see coming.

A visit takes four minutes at most.

[▶ Play ALL AS USUAL in the browser](https://wagiminator.github.io/games/all-as-usual/) (in English, nothing to install)

![allasusual_title.jpg](documentation/allasusual_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [AllAsUsual-1.0.0-x64-setup.exe](binaries/AllAsUsual-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "All as Usual" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [AllAsUsual-1.0.0-x64-portable.zip](binaries/AllAsUsual-1.0.0-x64-portable.zip) | Unpack anywhere and start `allasusual.exe`. Results and settings are kept in `AllAsUsual-Data` next to it as long as `portable.txt` is there. |
| Linux | [AllAsUsual-1.0.0-linux-x86_64.tar.gz](binaries/AllAsUsual-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf AllAsUsual-1.0.0-linux-x86_64.tar.gz` and start `AllAsUsual-1.0.0-linux-x86_64/allasusual`. Needs glibc 2.38 or newer. |
| Linux | `AllAsUsual-1.0.0-x86_64.flatpak` | Run `flatpak install --user AllAsUsual-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.AllAsUsual`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `AllAsUsual-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
| Action | Mouse / keyboard | Gamepad |
|:-|:-|:-|
| Move the arm | move the mouse | left stick |
| Take a stand-in from the crate, swap it for a treasure | left click | A |
| Put a stand-in back | click an empty compartment of the crate | A |
| Hold the arm still | `Space` or right button | let go of the stick |
| Move the arm slowly | `Shift` | |
| Pause | `Esc` | Start |
| Full screen / sound off | `F` or `F11` / `M` | |

1. Pick something from the crate that looks like one of the treasures.
2. Move the arm to the treasure and click: one goes in, the other comes out.
3. Bring the treasure to the window, and that is the money.

The little card above your hand shows what they remember, what is coming, and a face that tells whether they would notice.

| Good to know | |
|:-|:-|
| Somebody looks towards the arm | Do not move! A still arm is taken for a coat hook, a moving one makes them suspicious at once. |
| Several new things on one side | They are noticed much more easily than one alone. |
| A pause to look round | One look only covers one side of the room. |
| Naps, tea, sandwiches | A good time for the big pieces. Whoever has just woken up sees even less than usual. |
| The parrot | Squawks when the arm is fast on the side it is watching. After a false alarm nobody believes it the next time. |
| Suspicion | It goes down slowly while everything is quiet. When it is full, the visit is over. |

There are three moustaches to earn at every address: for getting away with anything at all, for all eight treasures, and for 75 percent cheek on top of it. Cheek is how far the room has got from what it was.

Results and settings are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\allasusual\` (portable version: `AllAsUsual-Data` next to the program),
- Linux: `~/.local/share/wagiminator/allasusual/` (Flatpak: `~/.var/app/io.github.wagiminator.AllAsUsual/data/wagiminator/allasusual/`),
- macOS: `~/Library/Application Support/wagiminator/allasusual/`.

![allasusual_addresses.jpg](documentation/allasusual_addresses.jpg)
![allasusual_captain.jpg](documentation/allasusual_captain.jpg)
![allasusual_museum.jpg](documentation/allasusual_museum.jpg)
![allasusual_painter.jpg](documentation/allasusual_painter.jpg)
![allasusual_difference.jpg](documentation/allasusual_difference.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `route`, `visit`, `den`, `end`, …). The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen, up to 3840×2160. Pictures that are drawn small come from a chain of halved copies, so their edges stay smooth in every size and position.

## Who Notices What
How different two things look is measured on the pictures themselves (`differs` in `things.cpp`). Every thing is reduced to a grid of 18×18 fields, about as much as somebody with thick glasses can make out. Then the outlines and the colours are compared. The night watchman gets only the outlines, the painter only the colours, wherever they are. The result lies between 0 (the same) and 1 (nothing in common). What a picture cannot tell, such as that this composer is a cauliflower, is set per group.

Everybody carries a memory of the eight places. When a glance falls on a place, it is compared with the memory, not with the original. Below a threshold nothing happens and the new thing *becomes* the memory. Above it, suspicion rises. That is the whole trick of the game: a potato is too far from a golden egg, but not from a boiled one.

`allasusual --test --likeness` prints how far everything is from everything else.

## The Arm
The sleeve is one ribbon along a curve that starts below the window frame and comes into the wrist in the direction of the hand, whatever the hand is doing. The stripes are counted from the wrist, so they do not run along the arm while it grows. The hand on the frame that is missing is the one at the end of the arm.

## Sound
The music is a set of scores in plain text (`data/music/*.orc`), played live from the samples in `data/banks`. Every home has its own tune in three versions of the same length: the band, the burglar's own version for kazoo, humming and tongue clicks, and what is left of it while somebody is looking. All three run in step, and the game only moves the faders. The scripts in `tools/music` wrote them. Snoring, the rush of the arm and the parrot are calculated by `tools/make_sfx.py`.

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `things.cpp` | treasures, stand-ins and headlines, the homes, the measure of likeness, the dark |
| `visit.cpp` | a visit: looking, remembering, the parrot, the arm, the crate |
| `den.cpp` | the end of the story |
| `arm.cpp/.h` | the arm and the heads that hang from the window |
| `menus.cpp`, `ui.cpp` | title, addresses, order of the day, catalogue, results; text, buttons, gamepad pointer |
| `audio.cpp/.h`, `music/` | effects and voices; the music |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

Tools: `cutout.py`, `cutout2.py` (cut the things out of the painted sheets), `cut_voice.py`, `cut_voice2.py` (cut the recordings; the sheets and recordings themselves are not in the repository), `make_sfx.py` (sound effects), `music/` (the scores; need the helpers of the sound generator).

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
./build/allasusual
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
| `packaging/ci/linux.sh` | `dist/AllAsUsual-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/AllAsUsual-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\AllAsUsual-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/AllAsUsual-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_AllAsUsual`.

## Test Mode
`allasusual --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
allasusual --test --state visit --home 2 --auto --board 3 --seconds 20 --shot museum.png
allasusual --test --lang de --state visit --home 1 --ease 2 --auto --every 30 --seconds 245
```

| Option | Effect |
|:-|:-|
| `--state S` | the screen to start from (`title`, `route`, `daily`, `visit`, `den`, `album`, `help`, `options`) |
| `--home N`, `--ease N`, `--board SEED` | the address (0 to 3); easy to hard (0 to 2); random numbers of the visit |
| `--day YYYYMMDD` | the date for the order of the day |
| `--auto`, `--level N` | the computer plays; start in a certain situation (1 nap, 2 going out, 3 coming back, 4 looking, 5 alarm, 6 to 8 results) |
| `--likeness` | the table of likeness |
| `--lang de\|en`, `--set KEY=VALUE` | the language; a stored value |
| `--press KEY@sec`, `--hold-keys sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--scale K`, `--every N`, `--series S PREFIX`, `--shot frame.png` | size, draw every n-th frame, pictures |

Environment variables: `AU_AUDIO_WAV=file.wav` records the sound of a test run, `AU_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Patrick Hand and Barlow Semi Condensed: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`); Luckiest Guy: Apache License 2.0 (`data/fonts/LICENSE-LuckiestGuy.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples: Versilian Studios Chamber Orchestra 2 Community Edition, Versilian Community Sample Library, FreePats, steel-string guitar by Jeff Learman (all CC0).
