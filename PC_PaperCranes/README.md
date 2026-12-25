# PAPER CRANES
PAPER CRANES is a calm game for one or two players for Linux, Windows and macOS. In Japan they say that whoever folds a thousand paper cranes may make a wish. Three games fill the garland crane by crane: fold the traditional paper crane step by step, blow paper cranes across a painted valley to the shrine on the hill, or solve folding puzzles in as few folds as you can. Every crane goes onto the string – forty strings of twenty-five that hang in the room of the main menu – and the thousandth crane makes the wish come true. Like CRANE DANCE, NEST DUEL, MOOR MEADOW and CRANE JOURNEY, PAPER CRANES was made for the PC from the start, in C++, with painted pictures and generated music.

- **Fold a Crane:** the traditional crane in 14 steps – triangle, square base, kite folds, petal folds, thin legs, neck, tail, head and wings – on a real folding engine. Pull the glowing corners to their dots; the closer you place them, the neater the crane.
- **Together:** steps that fold both sides at once belong to both players (one hand each); in the other steps one folds while the other holds the paper. **Fold-off:** each folds a crane of their own, the faster one wins. Alone you fold both sides yourself.
- **Cranes on the Wind:** paper cranes set off from the left and ride the breeze. Blow them home to the red gate of the shrine – lift them from below, push them from behind, mind your breath. Four seasons: spring (gentle), summer evening (lanterns on the river lift the cranes), autumn wind (gusts and maple branches) and winter (snow settles on the cranes). Together, or against each other with cranes in two colours.
- **Folding Puzzles:** 48 puzzles in four groups (Plum, Bamboo, Pine, Crane: two to five folds). Fold the square sheet along the lines of a quarter grid until it matches the goal – the outline and which side of the paper shows where. Take back, hints, par. Alone, taking turns on one sheet, or as a race.
- **The thousand cranes:** every crane folded, carried home or earned goes onto the string; every hundred cranes bring a new paper (ten washi patterns: waves, cherry blossom, hemp leaf, dots, checks, stripes, tortoise shell, arrow feathers, night sky, maple leaves). The thousandth crane brings the wish ceremony, then the next garland begins.
- **Music:** a different style for every game – Japanese koto and flute in the menus, acoustic folk for folding, laid-back country for the wind (a waltz in the evening), a cosy jazz trio for the puzzles.
- **Records:** the fastest crane, cranes with three stars, the most cranes brought home in every season, the puzzles solved and solved at par, races won.
- **Graphics:** drawn at the resolution of the screen, up to 2560×1440.

![papercranes_title.jpg](documentation/papercranes_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [PaperCranes-1.0.0-x64-setup.exe](binaries/PaperCranes-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Paper Cranes" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [PaperCranes-1.0.0-x64-portable.zip](binaries/PaperCranes-1.0.0-x64-portable.zip) | Unpack anywhere and start `papercranes.exe`. Settings, records and the cranes on the string are kept in `PaperCranes-Data` next to it as long as `portable.txt` is there. |
| Linux | [PaperCranes-1.0.0-linux-x86_64.tar.gz](binaries/PaperCranes-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf PaperCranes-1.0.0-linux-x86_64.tar.gz` and start `PaperCranes-1.0.0-linux-x86_64/papercranes`. Needs glibc 2.38 or newer. |
| Linux | `PaperCranes-1.0.0-x86_64.flatpak` | Run `flatpak install --user PaperCranes-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.PaperCranes`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `PaperCranes-1.0.0-macos-arm64.zip` | Unpack and move "Paper Cranes" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
Every player has a fingertip on the screen.

| Action | Player 1 | Player 2 | Gamepad |
|:-|:-|:-|:-|
| Move the fingertip | `W A S D` or the mouse | arrow keys | stick or D-pad |
| Fold, hold the paper, blow, choose (hold for dragging) | `Space` or left mouse button | `Enter` (or `0` on the number pad) | A |
| Second button: turn the crease (puzzles), draw the air in (wind) | `E`, right mouse button or wheel | `Right Shift` or `Right Ctrl` | B |
| Take a fold back (puzzles) | `Q` or middle mouse button | `Backspace` | X |
| Hint (puzzles) | `H` | | Y |

With one player both sets of keys work. Two gamepads: one each; one gamepad with two players: the gamepad belongs to player 2.

| Action | Keyboard | Gamepad |
|:-|:-|:-|
| Pause (go on, how to play, main menu) | `Esc` or `P` | Start |
| Menus | arrow keys or `W A S D`, `Enter` / `Space`, `Esc` back; the mouse works too | D-pad or stick, A, B back |
| Full screen / window | `F` or `F11` | |
| Sound off / on | `M` | |

## Fold a Crane
| | |
|:-|:-|
| Folding | A dashed line shows the next crease, a dotted arrow the way of the corner. Put the fingertip on the glowing corner, hold the button, pull it to the dot and let go when it lies on the dot. Let go too early and it springs back. |
| Neatness | Every placed corner is rated: neat (within about 10 pixels), good, a little off. The finished crane gets one to three stars. |
| Together | Orange handles belong to player 1, blue ones to player 2. In steps with one handle the other player holds the paper: fingertip on the dashed circle, button pressed – otherwise the paper slips halfway. |
| Fold-off | Each folds a crane of their own on one half of the table. The first finished crane wins; the second has 40 seconds more. |
| The steps | fold in half twice, squash into the square base, kite folds, petal fold, turn over, kite folds and petal fold again (the bird base), thin legs on both sides, neck and tail up between the wings, the head, the wings apart. |

## Cranes on the Wind
| | |
|:-|:-|
| Blowing | Hold the first button: the air pushes everything within about 160 pixels away from the fingertip, strongest close by. The ring around the fingertip is the breath; it runs out after a little more than two seconds of blowing and comes back while resting. |
| Drawing in | The second button draws the air gently towards the fingertip – to catch a crane or slow it down. |
| Home | A crane that reaches the red gate is home and hangs on the strings under the gate. |
| Lost | Cranes in the river float away; cranes pushed out of the picture on the left or carried past the shrine are lost. Cranes on the ground rest and can be blown up again. |
| Round | Two and a half minutes, about 55 cranes, more and more often. Together all cranes count, against each other only those in your colour (orange or blue). |
| Seasons | Spring: a mild breeze, rising warm air over the meadows. Summer evening: the river, lanterns whose warm air lifts the cranes, gusts from the hills. Autumn wind: a strong changing wind, many gusts, maple and ginkgo branches that catch cranes (blow them free). Winter: snow settles on the cranes and makes them sink – blow it off; warm air rises from the chimneys. |

## Folding Puzzles
| | |
|:-|:-|
| Goal | The panel shows the shape to fold: the outline and which side of the paper shows where (the patterned front or the plain back). Where on the mat it lies does not matter. |
| Folding | The fingertip chooses the crease: the line of the quarter grid nearest to it, in the direction shown next to the fingertip (`|`, `—`, `/`, `\`; the second button turns it). The part of the sheet on the fingertip's side is shown lighter and folds over when you press the first button (a valley fold: it comes to lie on top). |
| Par | Every puzzle can be solved in its number of folds (it was checked that no shorter way exists). Solved: one crane for the string, at par three; solved again: one crane. |
| Hint | Shows the next fold of a stored solution if the sheet is on its way, otherwise suggests taking the last fold back. |
| Taking turns | One sheet, the players fold one after the other. **Race:** each on a sheet of their own, the first to match wins (the winner's crane and the other's: three cranes). |

## Options and Files
| Option | Effect |
|:-|:-|
| MUSIC, SOUNDS | volume of the music and of the sounds (in steps of 10 %) |
| NAMES | the names of the two players (used in the records and results) |
| OUR WISH | the wish shown when the thousandth crane goes onto the string |
| SHARPNESS | auto, 720p or 1440p: the resolution the game is drawn in |
| FULL SCREEN | switches between full screen and window (also `F`) |

Settings, records and the cranes on the string are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\papercranes\` (portable version: `PaperCranes-Data` next to the program),
- Linux: `~/.local/share/wagiminator/papercranes/` (Flatpak: `~/.var/app/io.github.wagiminator.PaperCranes/data/wagiminator/papercranes/`),
- macOS: `~/Library/Application Support/wagiminator/papercranes/`.

Other entries in `settings.txt`: `cranes=N` (the cranes so far), `renderScale=0` (automatic, up to 2560×1440; 1 to 2 fixed), `maxFps=N` (frame limit), `fullscreen=false`.

![papercranes_fold.jpg](documentation/papercranes_fold.jpg)
![papercranes_crane.jpg](documentation/papercranes_crane.jpg)
![papercranes_spring.jpg](documentation/papercranes_spring.jpg)
![papercranes_summer.jpg](documentation/papercranes_summer.jpg)
![papercranes_autumn.jpg](documentation/papercranes_autumn.jpg)
![papercranes_winter.jpg](documentation/papercranes_winter.jpg)
![papercranes_puzzles.jpg](documentation/papercranes_puzzles.jpg)
![papercranes_puzzle.jpg](documentation/papercranes_puzzle.jpg)
![papercranes_wish.jpg](documentation/papercranes_wish.jpg)

# How it Works
## Architecture
PAPER CRANES uses the framework of CRANE DANCE, NEST DUEL, MOOR MEADOW and CRANE JOURNEY: SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `setup`, `fold`, `wind`, `puzzles`, `puzzle`, `wish`, `options`, `howto`, `records`, `names`); the game runs in fixed steps of 1/60 s.

## The Folding Engine
`fold.cpp` folds paper flat. A sheet is a set of convex facets; each knows its place on the table, the affine map from the original square to that place (so the pattern stays on the paper and the side facing up follows from the sign of the map), a layer and a group. A valley fold cuts every facet of the chosen groups along the crease, mirrors the parts on one side across it and lays them on top in reversed order. Parts can also be turned about a point (the inside reverse folds of neck, tail and head go between the layers), and the whole sheet can be turned over. While a fold is under way, the moving parts are drawn squashed across the crease by the cosine of the folding angle – the projection of a flap turning in space – so that the corner follows the fingertip on a straight line and the paper shows its other side after the half.

The crane is folded on this engine step by step; only the squash fold into the square base is a morph between two sets of faces. From the square base on both sides of a flap show the pattern, as the flaps are two layers of paper. The finished crane beats its wings by turning the two wing groups about the body and flies off the table.

## The Puzzles
`tools/gen_puzzles.cpp` uses the same engine. It folds the square randomly two to five times along the lines of the quarter grid (`|` and `—` at x or y = k/4, `/` and `\` at x ± y = k/4) and keeps a result only if it shows both sides of the paper, covers 16 to 72 % of the sheet, looks different from every puzzle so far and cannot be reached with fewer folds: a breadth-first search over all folds of all states (states are compared with their hidden layers, results by their top view on a 1/32 grid). Of three candidates per group the ones with the most interesting outlines are kept. In the game a sheet matches its goal when the top views agree, wherever the shape lies.

## Pictures
The title room, the folding table, the tatami mat, the four seasons and the shrine at night were painted with [Higgsfield](https://higgsfield.ai/) (image model Nano Banana 3) and stored as 2560×1440 JPEGs. Everything made of paper is drawn: the ten washi patterns are tiles drawn once at start (seigaiha waves, sakura, asanoha, mizutama, ichimatsu, shima, kikko, yagasuri, a night sky, momiji) with a faint fibre texture, used as fills that follow the folds. The flying paper crane of the wind game and the small cranes of the garlands are drawn from a few polygons in the same papers; the garlands are drawn once into a picture whenever a crane is added. The places of the gates, the ground, the river, the lanterns, the chimneys and the branches were measured in the paintings.

## Music and Sounds
The six songs were generated with ElevenLabs Music (through Higgsfield): koto, shakuhachi and piano for the title, acoustic folk with fiddle and guitar for folding, a country two-step with pedal steel and banjo for the wind in spring and autumn, a country waltz for the summer evening and the winter, a jazz piano trio for the puzzles and a luminous finale for the wish. All sounds are synthesized by `tools/make_sfx.py`: paper (filtered noise with the crackle of fibres) for grabbing, folding, creasing and slipping, koto plucks and bells on a pentatonic scale for menus, hints, solved puzzles and finished cranes, wind chimes when a crane is home, a splash, the breath of blowing, the river; the wind of spring and winter comes from CRANE JOURNEY.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `main.cpp` | 414 | window, main loop, resolution, full screen, test mode |
| `fold.cpp/.h` | 355 | the folding engine: facets, valley folds, turning parts, turning over, top views |
| `origami.cpp` | 598 | fold a crane: the steps of the crane, handles, holding, neatness, fold-off, the flying crane |
| `wind.cpp` | 481 | cranes on the wind: the four seasons, air, blowing, snow, branches, the shrine |
| `puzzle.cpp` | 480 | the puzzles, choosing, boards, folding and taking back, hints, race |
| `wish.cpp` | 73 | the thousandth crane |
| `screens.cpp` | 554 | title with the garlands, choosing a game, options, how to play, records, names and wish; menus, pause, text helpers |
| `gfx.cpp` | 476 | paintings, the papers and their patterns, folded sheets, paper cranes, garlands, effects |
| `common.cpp` | 115 | the thousand cranes, the players' controls, rewards |
| `audio.cpp/.h` | 322 | songs, effects and looping sounds with miniaudio |
| `canvas.cpp/.h` | 767 | the canvas layer over Blend2D |
| `input.cpp/.h` | 261 | keyboard, mouse, gamepads |
| `game.h`, `core.h`, `states.h`, `store.*`, `prof.h` | 333 | shared data, helpers, states, settings |

Tools: `gen_puzzles.cpp` (the puzzles, `data/puzzles.txt`), `make_sfx.py` (sound effects).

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
./build/papercranes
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

The puzzles: `g++ -O2 -std=c++17 -Isrc tools/gen_puzzles.cpp src/fold.cpp -o gen_puzzles && ./gen_puzzles > data/puzzles.txt` (about two minutes; a number as argument changes the random seed).

## Packages
| Script | Result |
|:-|:-|
| `packaging/ci/linux.sh` | `dist/PaperCranes-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/PaperCranes-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\PaperCranes-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/PaperCranes-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_PaperCranes`.

## Test Mode
`papercranes --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
papercranes --test --state fold --players 2 --auto --seconds 20 --series 0.5 fold
papercranes --test --state fold --players 1 --press Enter@0.8 --drag 640,117,640,642@1.5,1.2 --seconds 4
papercranes --test --state wind --season 3 --players 2 --auto --seconds 170 --every 60
papercranes --test --state puzzle --puzzle 40 --auto --seconds 8 --shot puzzle.png
papercranes --test --state title --cranes 999 --scale 2 --prof
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `setup_fold`, `setup_wind`, `setup_puzzle`, `fold`, `wind`, `puzzles`, `puzzle`, `wish`, `options`, `howto`, `records`, `names`) |
| `--players N`, `--versus` | one or two players; two against each other (fold-off, wind against each other, race) |
| `--season N`, `--puzzle N`, `--paper N` | season 1 to 4, puzzle 1 to 48, paper 1 to 10 |
| `--cranes N` | sets the cranes on the string (stored in the settings) |
| `--auto` | the game plays itself (folds, blows, follows the stored solution, goes on) |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--drag X0,Y0,X1,Y1@sec,dur` | presses the left mouse button at X0,Y0, moves to X1,Y1 in `dur` seconds and lets go |
| `--seed N`, `--scale K`, `--every N` | fixed random numbers, draw at K times 1280×720, draw only every n-th frame |
| `--series S PREFIX`, `--shot frame.png` | save a picture every S seconds, where to save the last frame |
| `--prof` | time per frame of the marked drawing sections |

With the environment variable `PC_AUDIO_WAV=file.wav` the test run records its sound into a file; `PC_FPS=1` (normal run) prints the drawing time and resolution. `--window` starts the normal game in a window instead of full screen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Cormorant Garamond and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-CormorantGaramond.txt`, `data/fonts/OFL-Nunito.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Pictures generated with Higgsfield (Nano Banana 3), music generated with ElevenLabs Music through Higgsfield.
