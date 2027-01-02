# WELL, WE SHOULD BE GOING
WELL, WE SHOULD BE GOING is an homage to Plants vs. Zombies (2009) for Linux, Windows and macOS, in English and German with voices. It is late, **and nobody is leaving.** Guests stroll across the floor towards the best seats, and once three of them are sitting, the party goes on until breakfast.

Nobody is fought here. You put household remedies in their way: holiday slides, a niece with a recorder, a grandpa whose yawning is catching, a cuckoo clock. They make the guests tired until they go home by themselves. Almost by themselves. Somebody always forgets a jacket.

- **Six parties with 31 evenings:** a garden party, an eightieth birthday, Christmas Eve, New Year's Eve on the roof, a castle where the guests have been staying since 1723, and a coffee parlour between here and the hereafter, where Death only came to pick somebody up and stays for cake.
- **Every party has a rule of its own:** musical chairs, presents to open, a countdown with fireworks, secret passages, and a place where time does what it likes.
- **Twenty-two guests, each with an excuse:** Kalle and one last apple juice, Aunt Gerda with her plastic boxes, Jürgen and his drone film, a magician who vanishes, a sleepwalker, a conga line, a White Lady who walks through everything, a dog with three heads, and always the first of all, two hours early: Waltraut Moldenauer.
- **Last guests who do not find the door:** Uncle Herbert says goodbye seven times, Pepe the clown has brothers, the Old Year turns back the clock, and the Count leaves as a bat and comes down in another lane.
- **Thirteen household remedies and one taxi.** Eight of them fit on the table for an evening, and you choose which.
- **An open end for every party:** more and more guests, and you count how many you have sent home.
- **Music that cannot leave:** the tune says goodbye every eight bars, and every time the last chord slips away to one more thing. With every guest who goes, the band gets smaller.

![shouldbegoing_title.jpg](documentation/shouldbegoing_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [ShouldBeGoing-1.0.0-x64-setup.exe](binaries/ShouldBeGoing-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Well, We Should Be Going" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [ShouldBeGoing-1.0.0-x64-portable.zip](binaries/ShouldBeGoing-1.0.0-x64-portable.zip) | Unpack anywhere and start `shouldbegoing.exe`. Progress and settings are kept in `ShouldBeGoing-Data` next to it as long as `portable.txt` is there. |
| Linux | [ShouldBeGoing-1.0.0-linux-x86_64.tar.gz](binaries/ShouldBeGoing-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf ShouldBeGoing-1.0.0-linux-x86_64.tar.gz` and start `ShouldBeGoing-1.0.0-linux-x86_64/shouldbegoing`. Needs glibc 2.38 or newer. |
| Linux | `ShouldBeGoing-1.0.0-x86_64.flatpak` | Run `flatpak install --user ShouldBeGoing-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.ShouldBeGoing`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `ShouldBeGoing-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Choose a card | click | `1` to `8` | LB, RB |
| Put it down | click a square | arrows or `W` `A` `S` `D`, then `Enter` or `Space` | stick or D-pad, then A |
| Clear something away | card with the cross | `X` | X |
| Taxi | card, then lane | `T`, then `Enter` | Y, then A |
| Collect cups, jackets | touch them | move the frame over them | move the frame over them |
| Open a present | click | `Enter` | A |
| Pause | button at the top right | `Esc` or `P` | Start |
| Full screen / sound off | | `F` or `F11` / `M` | |

Everything is paid for in nerves. Coffee pots pour new cups, and some fall from the sky.

| Good to know | |
|:-|:-|
| Coffee | Guests who get hold of a pot are wide awake again. Keep it at the back. |
| Two who meet | They get talking and recover. Keep them apart. |
| Jackets | Touch one within a few seconds, or its owner comes back for it. |
| Uncle Theo | He walks in his sleep, so slides and yawning do not reach him. One loud noise, and he goes home, embarrassed. |
| Sir Kunibert | His armour keeps almost everything off. Except water. |
| The White Lady | Slides, water and wind go right through her. Noise, yawning and above all the vacuum cleaner do not. |
| The leftovers parcel | Needs a moment to be wrapped. The first guest who reaches it takes it home. Birgit does not, she cannot have anything. |
| The dog | Runs off with the first thing it finds. Make it tired on the way out, and it drops it. |
| Death | What he touches is over. But he cannot walk past a buffet. |
| Three lanterns | For an evening on which nobody sat down. |

Progress and settings are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\shouldbegoing\` (portable version: `ShouldBeGoing-Data` next to the program),
- Linux: `~/.local/share/wagiminator/shouldbegoing/` (Flatpak: `~/.var/app/io.github.wagiminator.ShouldBeGoing/data/wagiminator/shouldbegoing/`),
- macOS: `~/Library/Application Support/wagiminator/shouldbegoing/`.

![shouldbegoing_garden.jpg](documentation/shouldbegoing_garden.jpg)
![shouldbegoing_birthday.jpg](documentation/shouldbegoing_birthday.jpg)
![shouldbegoing_xmas.jpg](documentation/shouldbegoing_xmas.jpg)
![shouldbegoing_newyear.jpg](documentation/shouldbegoing_newyear.jpg)
![shouldbegoing_castle.jpg](documentation/shouldbegoing_castle.jpg)
![shouldbegoing_parlour.jpg](documentation/shouldbegoing_parlour.jpg)
![shouldbegoing_map.jpg](documentation/shouldbegoing_map.jpg)
![shouldbegoing_choice.jpg](documentation/shouldbegoing_choice.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine. The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen; text and buttons always have its full resolution.

## An Evening
The parties, guests, remedies and evenings are tables in `levels.cpp`. An evening is one line of text:
```
".W.....K....P.....K.G....U....F.K..J...P.K..G.....|KPKUFG....J.G..F.P"
```
A capital letter is a guest, a dot three seconds, and `|` sends the next ones all at once. `W` is Waltraut, who is always the first. Guests who follow `L` without a dot walk behind Gisela in the conga line. The lanes are chosen while you play, rather where nobody is yet. In the open ends the program writes the line itself and never stops.

Every remedy works through one of six channels: sight, yawning, noise, water, wind, or anything at all. What a guest does not feel goes past him, and that is all it takes for a sleepwalker, a ghost and a suit of armour.

## Pictures
The guests were painted on sheets, every pose at the same size, and walk in painted pictures: eight for a round of two steps. `tools/figures.py` cuts them out. Every picture is a JPEG with the colours and a grey PNG that says what is solid.

On the screen each picture is shrunk once to exactly the size at which it is shown. Every point of the original counts, and the result is copied point by point, so the figures are as sharp as the screen allows.

## The Music
The tune says goodbye every eight bars, and every time the last chord slips from C to A minor. Only the jingle after the last guest lands on C. Each party has it in a style of its own, as a waltz, with sleigh bells, as a polka, in minor, as a music box, mixed with a second tune, and each last guest has a piece as well. The Old Year's is Auld Lang Syne. All pieces exist in five layers of equal length that run in step: tune, answers, drums, bass and music box. The game only moves the faders, according to how many guests are left.

The pieces are scores in plain text (`data/music/*.orc`), played live from the samples in `data/banks`. The scripts in `tools/music` wrote them.

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `levels.cpp` | parties, guests, remedies, evenings |
| `play.h`, `play.cpp` | the course of an evening, guests, remedies, what is special about each party, the choice, the test player |
| `draw.cpp`, `things.cpp` | how a party looks; pictures |
| `menus.cpp`, `ui.cpp` | title, how to play, options, the parties, endings; text, buttons, gamepad focus |
| `audio.cpp/.h`, `music/` | effects and voices; the music |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

Tools: `cutout.py` and `figures.py` (cut the figures out of the painted sheets), `cut_voice.py` (cuts the recordings; the sheets and recordings themselves are not in the repository), `make_sfx.py` (sound effects), `render_music.py` (renders and measures the music), `music/` (the scores).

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
./build/shouldbegoing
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
| `packaging/ci/linux.sh` | `dist/ShouldBeGoing-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/ShouldBeGoing-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\ShouldBeGoing-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/ShouldBeGoing-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_ShouldBeGoing`.

## Test Mode
`shouldbegoing --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
shouldbegoing --test --state play --room 20 --auto --seconds 80 --shot oldyear.png
shouldbegoing --test --state play --room 0 --auto --one --seconds 900 --every 99999999
```

| Option | Effect |
|:-|:-|
| `--state S` | the screen to start from (`title`, `evening`, `play`, `options`, `help`, `end`) |
| `--room N`, `--one` | evening 0 to 30, 31 to 36 for the open ends; stop after this evening |
| `--auto`, `--two`, `--seed N` | the computer plays; it does so at random; random numbers |
| `--lang de\|en`, `--set KEY=VALUE` | the language; a stored value |
| `--press KEY@sec`, `--pad BUTTON@sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--scale K`, `--scene K`, `--every N`, `--series S PREFIX`, `--shot frame.png`, `--prof` | size, size of the scene alone, draw every n-th frame, pictures, slow frames |

Environment variables: `WG_AUDIO_WAV=file.wav` records the sound of a test run, `WG_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box, `WG_RICH=1` starts with plenty of nerves. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Lilita One and Fredoka: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples: Versilian Studios Chamber Orchestra 2 Community Edition, Versilian Community Sample Library, FreePats, steel-string guitar by Jeff Learman (all CC0).
