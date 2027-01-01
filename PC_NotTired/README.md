# NOT TIRED!
NOT TIRED! is an homage to Bubble Bobble (1986) for one or two players, for Linux, Windows and macOS, in English and German with voices. Two dormice, Nick and Nuck, cannot stop yawning, **and yawning is catching.** That comes in handy in a house with a hundred rooms where a lot of monster children are bouncing on the sofas and not one of them is tired.

Yawn at a child, and it floats up to the ceiling in a snore bubble. Jump against the bubble, plop, it lands in bed, and its dream falls out. If you take too long, it is wide awake. Whoever stands close by is set off as well, and the longer the row, the more it counts.

- **A hundred rooms on eight floors**, from the parlour to the roof, with trampolines, a toy train, soap on the floor, boards that keep time with the music, fans, little gravity, and a dark attic.
- **Ten kinds of monster children**, each with an excuse of its own: one is thirsty, one needs the potty again, one is a superhero, one hides in flower pots, one is fast asleep already and only walks about.
- **Eight big ones**, from Bommel, who wants one more story, to somebody who wakes up much too early.
- **For two on one computer:** two yawns that meet become a giant yawn, you can stand on each other's heads, and whoever has been caught can be hugged awake.
- **Pillow fights and dream rain** in between, sixty dreams for the album, and three stars to earn in every room.
- **The music falls asleep as well:** with every child in bed an instrument goes quiet, until only a music box is left, and the sleepers snore along in tune.

![nottired_title.jpg](documentation/nottired_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [NotTired-1.0.0-x64-setup.exe](binaries/NotTired-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Not Tired" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [NotTired-1.0.0-x64-portable.zip](binaries/NotTired-1.0.0-x64-portable.zip) | Unpack anywhere and start `nottired.exe`. Progress and settings are kept in `NotTired-Data` next to it as long as `portable.txt` is there. |
| Linux | [NotTired-1.0.0-linux-x86_64.tar.gz](binaries/NotTired-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf NotTired-1.0.0-linux-x86_64.tar.gz` and start `NotTired-1.0.0-linux-x86_64/nottired`. Needs glibc 2.38 or newer. |
| Linux | `NotTired-1.0.0-x86_64.flatpak` | Run `flatpak install --user NotTired-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.NotTired`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `NotTired-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
| Action | Nick | Nuck | Gamepad |
|:-|:-|:-|:-|
| Walk | `A` `D` | `←` `→` | left stick or D-pad |
| Jump | `W` | `↑` | A or Y |
| Yawn | `Space` or left `Shift` | `Enter` or right `Shift` | X, B or right shoulder |
| Drop through a board | `S` + jump | `↓` + jump | down + jump |
| Short nap (pause) | `Esc` or `P` | | Start |
| Full screen / sound off | `F` or `F11` / `M` | | |

Alone you may use all keys. Two gamepads belong to Nick and Nuck; a single one belongs to Nuck when two are playing.

| Good to know | |
|:-|:-|
| Hold the yawn button | After a moment it becomes a bigger yawn that reaches further and gets through to everybody. |
| Hold jump | You ride on clouds and bubbles instead of popping them, and bounce higher from a trampoline. |
| A row of bubbles | Bubbles that touch burst together. The second child of a row drops a letter; D-R-E-A-M is an extra life. |
| The defiant one | She covers her ears when she sees you coming. Jump over her and yawn from behind, before she wonders where you are. |
| The twins | They only sleep together. The thread between them shows how long you have left. |
| The sleepwalker | Leave her alone, and she finds her bed by herself. |
| The candle | When it has burned down, the alarm clock climbs out of its corner. A big yawn makes it nod off for a while. |
| Three stars | One for the room, one if nobody caught you, one if you were quick. |
| For little ones | In the options: no alarm clock, nine lives, slower children who sleep longer. |

In the house you can go back to every room you have reached.

Progress and settings are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\nottired\` (portable version: `NotTired-Data` next to the program),
- Linux: `~/.local/share/wagiminator/nottired/` (Flatpak: `~/.var/app/io.github.wagiminator.NotTired/data/wagiminator/nottired/`),
- macOS: `~/Library/Application Support/wagiminator/nottired/`.

![nottired_parlour.jpg](documentation/nottired_parlour.jpg)
![nottired_train.jpg](documentation/nottired_train.jpg)
![nottired_pool.jpg](documentation/nottired_pool.jpg)
![nottired_blubb.jpg](documentation/nottired_blubb.jpg)
![nottired_ballroom.jpg](documentation/nottired_ballroom.jpg)
![nottired_shed.jpg](documentation/nottired_shed.jpg)
![nottired_rocket.jpg](documentation/nottired_rocket.jpg)
![nottired_pillow.jpg](documentation/nottired_pillow.jpg)
![nottired_mirrors.jpg](documentation/nottired_mirrors.jpg)
![nottired_roof.jpg](documentation/nottired_roof.jpg)
![nottired_house.jpg](documentation/nottired_house.jpg)
![nottired_album.jpg](documentation/nottired_album.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine. The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen; text and buttons always have its full resolution.

## A Room
The hundred rooms are a table in `levels.cpp`. Every line has the picture, the board, the layout, the children and the furniture:
```
{22, 24, "m1-9/11-20/m1-9/12-19/0-31", "HTTSt", "l4", "All aboard for bed!", "Alles einsteigen, Richtung Bett!"}
```
The layout has five rows from top to bottom with columns from 0 to 31, and `m` mirrors a board to the other side. The capital letters are the children, small ones only come when two are playing. `l4` lets the train run along the lowest row. Places for glasses, pots, the potty and the children themselves are found by the program, always the same ones for a room.

The firm boards are drawn into the picture of the room once. Boards that travel, break or keep time are drawn every frame. The pictures of the boards have a left end, a right end and a middle that can be repeated; `tools/seams.py` finds the place where the seam does not show.

## The Children
All of them share one walk: along the board, up a storey now and then, down through the board. What makes them different is where they want to go and what a yawn does to them. Nobody looks for the shortest way, and that is why one can outwit them.

Yawning is catching within 150 pixels, 0.4 s after the yawn began. That delay makes the rows visible: one can watch the yawn walk from child to child.

## The Music
The tune is a taunt every child can sing, and it ends in a yawn. Every floor has it in its own style, mixed with a second tune of its own. Every piece exists in five layers of equal length that run in step: tune, answers, drums, bass and music box. The game only moves the faders, according to how many children are asleep. A list of the chords goes with every piece, so that the sleepers can snore the root and whistle a note of the chord. Boards and kettledrums follow the bars of the same piece.

The pieces are scores in plain text (`data/music/*.orc`), played live from the samples in `data/banks`. The scripts in `tools/music` wrote them.

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `levels.cpp` | the hundred rooms, and how a room is put together |
| `play.h`, `play.cpp` | the dormice, yawns, things to pick up, the alarm clock, the course of a room, the test player |
| `kids.cpp`, `bosses.cpp`, `gear.cpp` | the children; the big ones; boards, trampolines, drums, train, bubbles, wind |
| `draw.cpp`, `boards.h`, `things.cpp` | how a room looks; the seams of the boards; pictures |
| `menus.cpp`, `ui.cpp` | title, house, options, album, ending; text, buttons, gamepad focus |
| `audio.cpp/.h`, `music/` | effects and voices; the music |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

Tools: `cutout.py` (cuts the figures out of the painted sheets), `seams.py` (the boards), `cut_voice.py` (cuts the recordings; the sheets and recordings themselves are not in the repository), `make_sfx.py` (sound effects), `render_music.py` (renders and measures the music), `music/` (the scores).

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
./build/nottired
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
| `packaging/ci/linux.sh` | `dist/NotTired-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/NotTired-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\NotTired-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/NotTired-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_NotTired`.

## Test Mode
`nottired --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
nottired --test --state play --room 18 --two --auto --safe --seconds 12 --shot train.png
nottired --test --state play --room 0 --auto --safe --seconds 9000 --every 99999999
```

| Option | Effect |
|:-|:-|
| `--state S` | the screen to start from (`title`, `floors`, `house`, `play`, `album`, `options`, `help`, `over`, `end`) |
| `--room N`, `--two`, `--one` | room 0 to 99; two players; stop after this room |
| `--auto`, `--safe`, `--seed N` | the computer plays; nobody loses a life; random numbers |
| `--lang de\|en`, `--set KEY=VALUE` | the language; a stored value |
| `--press KEY@sec`, `--pad BUTTON@sec`, `--hold-keys sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--scale K`, `--every N`, `--series S PREFIX`, `--shot frame.png`, `--prof` | size, draw every n-th frame, pictures, slow frames |

Environment variables: `GM_AUDIO_WAV=file.wav` records the sound of a test run, `GM_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Lilita One and Fredoka: SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples: Versilian Studios Chamber Orchestra 2 Community Edition, Versilian Community Sample Library, FreePats, steel-string guitar by Jeff Learman (all CC0).
