# NEST DUEL
NEST DUEL is a friendly falling-block duel for Linux, Windows and macOS. Two white storks build their nests on two village chimneys. Bundles of reed, moss, straw, twigs, bark, feathers and wool fall into each stork's basket; every full row is woven into the nest, and the stork clatters its bill with joy. Weave several rows at once and a rain shower drifts over to the other nest, where soggy mud rises from below – unless the other stork blows it back first by weaving rows of its own. Like CRANE DANCE, NEST DUEL was made for the PC from the start, in C++, with painted pictures and generated music.

- Two ways to play:
  - **Duel** (two players, or one against the Magpie): knockout – the last nest standing wins – or a race to weave 20, 30 or 40 rows; one round, best of three or best of five.
  - **The quiet nest** (one player): weave row after row as long as there is room; a little faster every ten rows, or always at the same pace.
- Three paces: Calm (starts slowly, plenty of time to think), Brisk (starts at level 4), Swift (starts at level 7). The Magpie plays at the chosen pace: careless and slow when calm, quick and clever when swift.
- Fair for both: the same order of pieces for both players (7-bag), and a tailwind for whoever falls behind.
- Modern, forgiving controls: the shadow shows where a piece will land, one piece can be put aside (hold), three pieces are shown in advance, a piece waits half a second on the ground before it settles (lock delay), wall kicks when turning (SRS).
- Painted storks in six poses: watching, resting on one leg, tucking a twig into the nest, clattering, spreading the wings for four rows, soaked by the rain. Their nests grow with the woven rows.
- Three paintings of a village in spring – morning, afternoon and a golden evening – one for each round.
- Cheerful folk music for the duel, calm piano and guitar for the quiet nest, bill-clattering, wind, rain, thunder and chimes.
- Records: the five best quiet nests and the duels won by each pair of names (the Magpie counts as a name).
- Players' names, typed or picked with the gamepad.
- Keyboard (both players on one keyboard), mouse in the menus, up to two gamepads.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.

![nestduel_title.jpg](documentation/nestduel_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [NestDuel-1.0.0-x64-setup.exe](binaries/NestDuel-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Nest Duel" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [NestDuel-1.0.0-x64-portable.zip](binaries/NestDuel-1.0.0-x64-portable.zip) | Unpack anywhere and start `nestduel.exe`. Settings and records are kept in `NestDuel-Data` next to it as long as `portable.txt` is there. |
| Linux | [NestDuel-1.0.0-linux-x86_64.tar.gz](binaries/NestDuel-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf NestDuel-1.0.0-linux-x86_64.tar.gz` and start `NestDuel-1.0.0-linux-x86_64/nestduel`. Needs glibc 2.38 or newer. |
| Linux | `NestDuel-1.0.0-x86_64.flatpak` | Run `flatpak install --user NestDuel-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.NestDuel`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `NestDuel-1.0.0-macos-arm64.zip` | Unpack and move "Nest Duel" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Player 1 | Player 2 | Gamepad |
|:-|:-|:-|:-|
| Move | `A` `D` | `←` `→` | D-pad or stick left and right |
| Drop faster | `S` | `↓` | down |
| Drop at once | `Space` | `Enter` (or `Enter` on the number pad) | up |
| Turn | `W` | `↑` | A or Y |
| Turn back | `Q` | `Right Ctrl` (or `1` on the number pad) | B |
| Put aside (hold) | `Left Shift` or `E` | `Right Shift` (or `0` on the number pad) | X, LB or RB |

With two gamepads, the first one belongs to player 1 and the second to player 2. A single gamepad belongs to player 2, so that player 1 can play on the left of the keyboard next to it. In a one-player game every key and every gamepad controls the one field.

| Action | Keyboard | Gamepad |
|:-|:-|:-|
| Menus | arrow keys or `W A S D`, `Enter` / `Space`, `Esc` back; the mouse works too | D-pad or stick, A, B back |
| Pause | `Esc` or `P` | Start (any gamepad) |
| Full screen / window | `F` or `F11` | |
| Sound off / on | `M` | |

## Building the Nest
The basket holds 10 columns and 20 rows. A piece moves one column per press; held down, it starts gliding after 170 ms (one column every 50 ms). It falls one row per second at level 1, 15 % faster with every level (0.05 s per row at the fastest). On the ground it waits 0.5 s before it settles; moving or turning it there starts that time again, up to 15 times. When a row is full, it is woven into the nest (a short pause of 0.4 s) and the rows above sink down. The round – or the quiet nest – ends when the nest overflows: when a new piece has no room, a piece settles entirely above the basket, or rising mud pushes the nest over the top.

| Rows at once | Points | Rain for the other stork |
|:-|:-|:-|
| 1 | 100 × level | – |
| 2 | 300 × level | 1 row |
| 3 | 500 × level | 2 rows |
| 4 | 800 × level | 4 rows |
| several pieces in a row that weave rows | + 50 × level × (pieces in a row − 1) | + 1 row from the third, + 2 from the fifth, + 3 from the seventh |
| a spotless nest (nothing left in the basket) | + 1000 × level | + 4 rows |

Dropping a piece faster earns 1 point per row, dropping it at once 2 points per row. In the quiet nest and the duel, the level goes up every ten woven rows (in the quiet nest only if SPEEDING UP is on).

## The Duel
Both storks get the same pieces in the same order. Rain is first used against your own rain still on its way: weave rows while a cloud drifts towards you and they blow it back. What is left drifts over as a cloud (one second) and waits beside the other basket – the bar at its inner side shows how many rows are coming, blinking when they are ready. The rain falls when that stork next settles a piece without weaving a row: up to 8 rows of soggy mud rise from below, each with one gap in the same column.

Tailwind: a stork whose nest is four or more rows higher than the other's gets a tailwind – its pieces take 40 % longer per row, and every shower sent to it is one row smaller (at least one row).

| Goal | The round is won by … |
|:-|:-|
| Last nest standing | the stork whose nest does not overflow |
| Weave 20 / 30 / 40 rows (Calm / Brisk / Swift) | the first to weave that many rows – or the last one standing |

The duel is played over one round, best of three or best of five. The paintings change with the rounds: morning, afternoon, evening.

## The Magpie
In a one-player duel the Magpie builds the other nest. It tries every place for the falling piece and for the piece in the hold, rates the nest that would result and moves the piece there, one press at a time. Calm: it thinks almost a second before each piece, moves slowly and now and then (22 %) picks a careless place; Brisk: about half a second, 7 % careless; Swift: quick and nearly faultless.

## Options and Files
| Option | Effect |
|:-|:-|
| MUSIC, SOUNDS | volume of the music and of the effects (in steps of 10 %) |
| SHADOW OF THE PIECE | shows where the falling piece will land |
| NAMES | the names of the two storks (used in the game and in the records) |
| SHARPNESS | auto, 720p or 1440p: the resolution the game is drawn in |
| FULL SCREEN | switches between full screen and window (also `F`) |

Settings and records are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\nestduel\` (portable version: `NestDuel-Data` next to the program),
- Linux: `~/.local/share/wagiminator/nestduel/` (Flatpak: `~/.var/app/io.github.wagiminator.NestDuel/data/wagiminator/nestduel/`),
- macOS: `~/Library/Application Support/wagiminator/nestduel/`.

Other entries in `settings.txt`: `renderScale=0` (automatic, up to 2560×1440; 1 to 2 fixed), `maxFps=N` (frame limit), `fullscreen=false`.

![nestduel_duel.jpg](documentation/nestduel_duel.jpg)
![nestduel_quietnest.jpg](documentation/nestduel_quietnest.jpg)
![nestduel_howto.jpg](documentation/nestduel_howto.jpg)
![nestduel_results.jpg](documentation/nestduel_results.jpg)

# How it Works
## Architecture
NEST DUEL uses the framework of CRANE DANCE and the other native games in this collection: SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `setup`, `match`, `results`, `options`, `howto`, `records`, `names`); the game runs in fixed steps of 1/60 s, so both fields always move at the same rate.

`board.cpp` holds the rules: the seven pieces with the rotation system SRS (Super Rotation System, with the usual wall kicks), the shared 7-bag (a linear congruential generator shuffles each bag of seven), gravity, the lock delay, woven rows, the points, the rain, and the Magpie. The Magpie rates each possible place with the six weights of Islam El-Ashi's "El-Tetris" (height of the piece, rows woven, row transitions, column transitions, holes, wells), plus some random noise and carelessness depending on the pace.

## Pictures
The storks, the chimney, the nests, the eight materials and the four paintings were made with [Higgsfield](https://higgsfield.ai/) (image model Nano Banana 3): first one standing stork on a transparent background, then five more poses with that stork as reference picture, so that they all show the same bird. `tools/prepare_art.py` crops the pictures, finds the anchors (between the feet, the middle of the bottom edge) and stores them at 30 %; the material tiles are stored at 128×128 (the wool a little bluer and the mud a cool wet grey, so that they can be told apart), the paintings as 2560×1440 JPEGs.

## Rendering
The game is drawn at the resolution of the screen, up to 2560×1440. Pictures are scaled once to the size they are needed in device pixels and then copied at whole pixels: the painting (3 % larger than the screen, drifting very slowly), the material tiles, the storks, nests and chimney. A stork's new pose fades in over the old one in 0.12 s. The nest grows with the woven rows: the half nest appears and grows, then the full nest fades in (after 30 % of 24 rows, or of the rows of the race). Woven rows fly into the nest as small bits along an arc. The rain clouds, rain streaks, blossom petals and sparkles are vector shapes.

Measured in the test mode on a two-core cloud machine: about 1.7 ms per frame and 60 MB of memory at 1280×720, about 5–6 ms and 150 MB at 2560×1440. If drawing takes more than 70 % of the frame time, the resolution goes down in quarter steps.

## Music and Sounds
The four songs were generated with ElevenLabs Music (through Higgsfield): a calm title song, two playful folk songs for the duel (one for the odd and one for the even rounds) and a calm evening song for the quiet nest. `tools/prepare_music.py` cuts them before their fade-out so that they loop with only a short dip, and evens out their loudness. All sound effects are synthesized by `tools/make_sfx.py`: the stork's bill-clattering (quick wooden knocks with a hollow ring, faster in the middle of a bout), a twig crack for turning, a thud on straw for landing, chimes for woven rows, a gust for sent rain, patter for falling rain, a muddy splash, thunder for four rows, and the menu sounds.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `main.cpp` | 410 | window, main loop, resolution, full screen, test mode |
| `board.cpp` | 417 | pieces, rotation, bag, gravity, lock delay, rows, points, rain, the Magpie |
| `play.cpp` | 703 | the match (duel and quiet nest), the pause, the results and the records |
| `screens.cpp` | 436 | title, choosing a game, options, how to play, records, names; menus and text helpers |
| `gfx.cpp` | 263 | paintings, tiles, sprites, effects, the stork |
| `audio.cpp/.h` | 311 | songs and effects with miniaudio |
| `canvas.cpp/.h` | 767 | the canvas layer over Blend2D |
| `input.cpp/.h` | 261 | keyboard, mouse, gamepads |
| `game.h`, `core.h`, `states.h`, `store.*`, `prof.h` | 355 | shared data, helpers, states, settings |

Tools: `prepare_art.py` (pictures), `prepare_music.py` (songs), `make_sfx.py` (sound effects).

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
./build/nestduel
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
| `packaging/ci/linux.sh` | `dist/NestDuel-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/NestDuel-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\NestDuel-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/NestDuel-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_NestDuel`.

## Test Mode
`nestduel --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
nestduel --test --state match --auto --race --pace 2 --rounds 3 --seconds 600 --every 60 --shot frame.png
nestduel --test --state match --auto --magpies 1,2 --pace 1 --rounds 1 --seconds 900 --every 600
nestduel --test --state match --mode solo --auto --seconds 120 --scale 2 --shot solo.png
nestduel --test --state match --players 2 --press KeyA@4.2 --press Space@4.6 --press Enter@4.8 --seconds 6
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `setup`, `match`, `results`, `options`, `howto`, `records`, `names`) |
| `--mode M` | `duel` or `solo` (the quiet nest) |
| `--players N`, `--pace N`, `--rounds N` | one or two players, pace 1 to 3, rounds |
| `--race`, `--steady` | the race goal; the quiet nest without speeding up |
| `--auto` | the Magpie plays every field |
| `--magpies A,B` | with `--auto`: the Magpie's pace (1 to 3) on each field |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--seed N` | fixed random numbers |
| `--scale K` | draw at K times 1280×720 |
| `--every N` | draw only every n-th frame |
| `--series S PREFIX` | save a picture every S seconds |
| `--shot frame.png` | where to save the last frame |
| `--prof` | time per frame of the marked drawing sections |

With the environment variable `ND_AUDIO_WAV=file.wav` the test run records its sound into a file; `ND_FPS=1` (normal run) prints the drawing time and resolution. `--window` starts the normal game in a window instead of full screen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Fredoka and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-Fredoka.txt`, `data/fonts/OFL-Nunito.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Pictures generated with Higgsfield (Nano Banana 3), music generated with ElevenLabs Music through Higgsfield.
