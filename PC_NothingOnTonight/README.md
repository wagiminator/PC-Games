# NOTHING ON TONIGHT
NOTHING ON TONIGHT is a shooting gallery for people who cannot sleep, for Linux, Windows and macOS, in English and German with voices. It is seven minutes past three in the morning, there is nothing on, and the only weapon in the house is the remote control. Eight programmes are waiting to be shot to pieces, **and none of them is like the others.** The game is an homage to the PC classic *Moorhuhn* (1999).

- **Channel 4, wildlife film:** the shy giants of the steppe are concert grands. They graze, they drink, they stampede, and removal men hunt them in pairs.
- **Channel 7, the weather:** mostly grannies, scattered umbrellas. Shoot the symbols off the map, and that is the weather you get.
- **Channel 9, opera:** a tenor dies in fourteen farewells, and the audience has brought tomatoes.
- **Channel 11, teleshopping:** whatever you hit, you get two of it. Please do not inflate the duck.
- **Channel 13, art:** every shot is a brush stroke, and every painting you hit repaints the whole programme in its own manner.
- **Channel 14, live from the moon:** the stars hang on strings, and the moon objects.
- **Channel 16, crime:** a murder in the dining car. Everybody did it, and now and then the light goes out.
- **Channel 1, close of transmission:** you will see.

What you shoot out of one programme turns up in the next. Golden beetles carry five buttons that nobody should ever have pressed: silent film, rewind, subtitles that fall on people, fast forward, and a picture in the picture. There are more than a hundred surprises to discover, and a hen that has no business here.

A programme takes a minute and a half, a whole night about fifteen minutes.

![nothingon_title.jpg](documentation/nothingon_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [NothingOnTonight-1.0.0-x64-setup.exe](binaries/NothingOnTonight-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Nothing On Tonight" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [NothingOnTonight-1.0.0-x64-portable.zip](binaries/NothingOnTonight-1.0.0-x64-portable.zip) | Unpack anywhere and start `nothingon.exe`. Results and settings are kept in `NothingOnTonight-Data` next to it as long as `portable.txt` is there. |
| Linux | [NothingOnTonight-1.0.0-linux-x86_64.tar.gz](binaries/NothingOnTonight-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf NothingOnTonight-1.0.0-linux-x86_64.tar.gz` and start `NothingOnTonight-1.0.0-linux-x86_64/nothingon`. Needs glibc 2.38 or newer. |
| Linux | `NothingOnTonight-1.0.0-x86_64.flatpak` | Run `flatpak install --user NothingOnTonight-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.NothingOnTonight`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `NothingOnTonight-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
| Action | Mouse / keyboard | Gamepad |
|:-|:-|:-|
| Aim | move the mouse | left stick |
| Zap | left click | A |
| Slap the remote control (new batteries) | right click, mouse wheel, `Space` or `R` | B or X |
| Look around | pointer at the edge of the screen, `←` `→` | push the pointer to the edge |
| Freeze frame | `Esc` | Start |
| Full screen / sound off | `F` or `F11` / `M` | |

The batteries last for six shots, then the remote control wants to be slapped. Every hit brings viewers. What is small and far away brings more of them than what stands in front of you. You cannot lose, people can only fall asleep.

| Good to know | |
|:-|:-|
| Shoot at everything | The sun, the map, the emergency brake, the sign on the wall: a lot of things react that do not look like it. |
| Golden beetles | They run along the bottom of the picture, two or three in every programme, and each of them presses a button. |
| Things that come towards you | Shoot them in time, otherwise they stick to the screen for a while. |
| Cracks in the glass | They stay for a while, too. |
| The whole night | Some surprises need a guest from an earlier programme, so they can only be found on a night that starts at ten past three. |
| The programme guide | Shows every programme on its own, your best result, and how many surprises you have found. The close of transmission is only for those who stay up. |

The night is saved after every programme, so you can carry on the next day.

Results and settings are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\nothingon\` (portable version: `NothingOnTonight-Data` next to the program),
- Linux: `~/.local/share/wagiminator/nothingon/` (Flatpak: `~/.var/app/io.github.wagiminator.NothingOnTonight/data/wagiminator/nothingon/`),
- macOS: `~/Library/Application Support/wagiminator/nothingon/`.

![nothingon_steppe.jpg](documentation/nothingon_steppe.jpg)
![nothingon_weather.jpg](documentation/nothingon_weather.jpg)
![nothingon_opera.jpg](documentation/nothingon_opera.jpg)
![nothingon_shop.jpg](documentation/nothingon_shop.jpg)
![nothingon_art.jpg](documentation/nothingon_art.jpg)
![nothingon_moon.jpg](documentation/nothingon_moon.jpg)
![nothingon_train.jpg](documentation/nothingon_train.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine, and every programme is one of them. The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen; text and buttons always have its full resolution.

## A Programme
`show.cpp` is the television set: aiming, shooting, slapping, the buttons, the subtitles, the noise between the programmes. A programme (`Show`) only says who comes when (`plan`), how they move (`move`), what they look like (`pose`) and what happens when they are hit (`struck`). Everything in the picture is an `Act`, a handful of plain numbers without pointers. That is why a tape of them can run backwards: REWIND keeps a copy of all actors fifteen times a second and plays them back to front.

Whether a shot hits is decided by the picture itself: the alpha of the pixel under the pointer, turned and mirrored like the actor, with a finger's breadth of mercy. Things are worth more the smaller they are on the screen. Most of the time only a few targets are in sight, and for a few seconds in every 24 a lot of them.

A programme can also be a guest in another one. Then it has no sound of its own, its points go to the host, and a shot into the small picture is passed on in its own coordinates. The picture in the picture works like that, and the whole of channel 1.

## The Manners
In the gallery the finished picture is painted again by somebody else (`paint.cpp`): comic print with halftone dots, pointillism, pencil with hatching, mosaic, neon, and upside down. Each of them goes through the pixels once, row by row and in place. On large screens every second pixel is enough for a brush this coarse.

## Sound
The music is a set of scores in plain text (`data/music/*.orc`), played live from the samples in `data/banks`. Every programme has its own tune in three versions of the same length: quiet, with everybody, and for a piano under a silent film. All three run in step, and the game only moves the faders. The scripts in `tools/music` wrote them. Many of the effects are calculated or played by the same instruments (`tools/make_sfx.py`).

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `show.cpp/.h` | the television set: everything the programmes have in common |
| `steppe.cpp`, `weather.cpp`, `opera.cpp`, `shop.cpp`, `art.cpp`, `moon.cpp`, `train.cpp`, `finale.cpp` | the programmes |
| `paint.cpp`, `things.cpp` | the manners; pictures, noise, silent film, cracks |
| `menus.cpp`, `ui.cpp` | living room, programme guide, options, results; text, buttons, gamepad pointer |
| `audio.cpp/.h`, `music/` | effects and voices; the music |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

Tools: `cutout.py`, `cutout2.py` (cut the things out of the painted sheets), `halves.py` (the pantomime horse), `host_hair.py` (the hairdresser), `cut_voice.py` (cuts the recordings; the sheets and recordings themselves are not in the repository), `make_sfx.py` (sound effects), `music/` (the scores).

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
./build/nothingon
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
| `packaging/ci/linux.sh` | `dist/NothingOnTonight-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/NothingOnTonight-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\NothingOnTonight-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/NothingOnTonight-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_NothingOnTonight`.

## Test Mode
`nothingon --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
nothingon --test --state opera --auto --seed 3 --seconds 68 --shot opera.png
nothingon --test --lang de --state train --auto --series 5 night_ --seconds 90
```

| Option | Effect |
|:-|:-|
| `--state S` | the screen to start from (`title`, `guide`, `options`, `steppe`, `weather`, `opera`, `shop`, `art`, `moon`, `train`, `finale`, `result`, `morning`) |
| `--time S`, `--power N`, `--evening` | seconds into the programme; a button that is pressed at once (0 to 4); as part of a whole night |
| `--auto`, `--seed N` | the computer plays; random numbers |
| `--lang de\|en`, `--set KEY=VALUE` | the language; a stored value |
| `--press KEY@sec`, `--hold-keys sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--scale K`, `--every N`, `--series S PREFIX`, `--shot frame.png`, `--prof` | size, draw every n-th frame, pictures, slow frames |

Environment variables: `NT_AUDIO_WAV=file.wav` records the sound of a test run, `NT_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Bungee, VT323, Limelight and Barlow Semi Condensed: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples: Versilian Studios Chamber Orchestra 2 Community Edition, Versilian Community Sample Library, FreePats, steel-string guitar by Jeff Learman (all CC0).
