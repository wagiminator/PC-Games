# KUMITE CROWN
KUMITE CROWN is a 2D arcade fighting game in the style of the early 1990s for Linux, Windows and macOS. Eight fighters from eight countries meet in a world tournament for the Kumite Crown: a karate master, a shield-maiden, a capoeira queen, a steppe wrestler, a pop idol, an ice princess, a carnival queen and a visitor from a dying star. Fight your way through the other seven, then face your own shadow. Or fight a friend in versus mode. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/kumite-crown/) in C++. It uses the original graphics, music, sounds and voices.

- Eight fighters, each with
  - two special moves (fireballs, uppercuts, shock waves, charges, a grab slam, a kiss that makes you dizzy, a teleport),
  - throws, sweeps, jump attacks and combos (light attacks cancel into specials),
  - a dizzy state when too many hits land in a row.
- Arcade mode:
  - a ladder of seven opponents, each in their home stage,
  - the shadow of your own fighter as the last boss,
  - continues,
  - an ending with the champions you have finished the game with so far.
- Versus mode for two players on one keyboard or with two gamepads, including mirror matches with alternative colours.
- Eight parallax stages with crowds, falling petals, snow, confetti, dust, roses and spores: temple, fjord harbour, carnival street, steppe festival, neon stage, ice palace, grand canal and mothership.
- Pixel art in a 640×360 picture, scaled up without smoothing. The scanlines are on by default.
- Sound:
  - a sampled soundtrack with a theme for every stage,
  - voices for every fighter,
  - an announcer.
- Keyboard, mouse (menus) and gamepads, highscore, three difficulty levels.
- Lean native program: about 60 MB of memory, less than 1 ms of CPU time per frame, no browser engine.

![kumitecrown_title.png](documentation/kumitecrown_title.png)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [KumiteCrown-1.0.0-x64-setup.exe](binaries/KumiteCrown-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Kumite Crown" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [KumiteCrown-1.0.0-x64-portable.zip](binaries/KumiteCrown-1.0.0-x64-portable.zip) | Unpack anywhere and start `kumitecrown.exe`. Settings and the highscore are kept in `KumiteCrown-Data` next to it as long as `portable.txt` is there. |
| Linux | [KumiteCrown-1.0.0-linux-x86_64.tar.gz](binaries/KumiteCrown-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf KumiteCrown-1.0.0-linux-x86_64.tar.gz` and start `KumiteCrown-1.0.0-linux-x86_64/kumitecrown`. Needs glibc 2.38 or newer. |
| Linux | `KumiteCrown-1.0.0-x86_64.flatpak` | Run `flatpak install --user KumiteCrown-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.KumiteCrown`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `KumiteCrown-1.0.0-macos-arm64.zip` | Unpack and move "Kumite Crown" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Player 1 | Player 2 | Gamepad |
|:-|:-|:-|:-|
| Move, jump, crouch | `W` `A` `S` `D` (or arrow keys) | arrow keys | left stick or D-pad |
| Light punch | `U` (or `Z`) | `Num 4` (or `,`) | `X` |
| Heavy punch | `I` (or `X`) | `Num 5` (or `.`) | `Y` |
| Light kick | `J` (or `C`) | `Num 1` (or `M`) | `A` |
| Heavy kick | `K` (or `V`) | `Num 2` (or `N`) | `B` |
| Special 1 | `O` | `Num 6` (or `/`) | `LB` or `LT` |
| Special 2 | `L` | `Num 3` (or `B`) | `RB` or `RT` |
| Pause menu, move list | `Esc`, `P` or `Enter` | `Num Enter` or `Backspace` | `Start` |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `M` | | |

In one-player mode, the arrow keys and `Z` `X` `C` `V` also work for player 1. In versus mode, the first gamepad belongs to player 1 and the second to player 2.

In the menus:
- The direction keys choose; `Enter`, `Space` or a punch confirms.
- `Esc` or `Backspace` goes back.
- The mouse works in the menus and on the character select screen.

The game starts in fullscreen. The main menu has a QUIT entry.

![kumitecrown_select.png](documentation/kumitecrown_select.png)

## Fighting
Every fighter controls the same way:

| Move | Input |
|:-|:-|
| Special 1 | down, down-forward, forward + punch (or `Special 1`) |
| Special 2 | down, down-forward, forward + kick (or `Special 2`) |
| Throw | forward or back + heavy punch, close to the opponent |
| Sweep | down + heavy kick (knocks down) |
| Block | hold back; crouch to block low attacks, stand to block jump attacks |
| Cancel | a light attack that hits can be cancelled into a special move |

Blocked special moves still take a little energy. Many hits in a row make a fighter dizzy for a while; hammering the buttons wakes them up faster.

The pause menu shows the move list of your fighter.

![kumitecrown_pause.png](documentation/kumitecrown_pause.png)

![kumitecrown_fireball.png](documentation/kumitecrown_fireball.png)

## The Fighters
| Fighter | Country | Special 1 | Special 2 |
|:-|:-|:-|:-|
| TORA | Japan | TORA BLAST: fireball | RISING FANG: uppercut that beats jumps |
| VALKA | Norway | FROST HAMMER: ground shock wave (block low) | STORM SPIN: spinning arms |
| GINGA | Brazil | MEIA LUA: dashing spin kick | SAMBA FLIP: flip kick from above |
| BATU | Mongolia | STEPPE CHARGE: armoured shoulder charge | EAGLE SLAM: grab slam up close |
| MIRAE | Korea | HEART BEAT: fast sound wave | ENCORE KICK: spinning kick that beats jumps |
| FRIDA | Sweden | FROST SHARD: slow ice shard | GLACIER GLIDE: sliding kick (block low) |
| SERAFINA | Italy | BACIO FATALE: dizzying kiss | TARANTELLA: spinning heel kicks |
| XENTH | unknown | PLASMA ORB: plasma ball | PHASE SHIFT: teleports behind the opponent and slashes |

The fighters differ in size, speed, jump, stamina and strength. Batu is the heaviest and hits hardest; Mirae and Ginga are the quickest.

![kumitecrown_frost_shard.png](documentation/kumitecrown_frost_shard.png)

![kumitecrown_bacio_fatale.png](documentation/kumitecrown_bacio_fatale.png)

## Arcade Mode
Pick a fighter and beat the other seven, one after the other, on their home stages. The last opponent is your own shadow. If you lose a match you have nine seconds to continue; the score then starts again from zero.

Points:
- every hit: ten times its damage
- every round won: 100 per second left on the clock, up to 10,000 for the energy left, and 20,000 for a perfect round

The best score is kept as the highscore. Every fighter you finish the game with is added to the list of champions on the ending screen.

![kumitecrown_ladder.png](documentation/kumitecrown_ladder.png)

![kumitecrown_shadow.png](documentation/kumitecrown_shadow.png)

![kumitecrown_ending.png](documentation/kumitecrown_ending.png)

## Versus Mode
Both players pick their fighter on the same screen; if they pick the same one, player 2 gets the alternative colours. The stage is chosen at random from the first four.

## The Stages
| Stage | Country | |
|:-|:-|:-|
| Tiger Temple | Japan | cherry petals |
| Fjord Harbor | Norway | snow under the northern lights |
| Carnival Street | Brazil | confetti |
| Steppe Festival | Mongolia | dust |
| Neon Stage | Korea | confetti |
| Ice Palace | Sweden | snow |
| Grand Canal | Italy | roses |
| Mothership | orbit | spores |

![kumitecrown_temple.png](documentation/kumitecrown_temple.png)

![kumitecrown_fjord.png](documentation/kumitecrown_fjord.png)

![kumitecrown_carnival.png](documentation/kumitecrown_carnival.png)

![kumitecrown_steppe.png](documentation/kumitecrown_steppe.png)

![kumitecrown_neon.png](documentation/kumitecrown_neon.png)

![kumitecrown_ice_palace.png](documentation/kumitecrown_ice_palace.png)

![kumitecrown_canal.png](documentation/kumitecrown_canal.png)

![kumitecrown_mothership.png](documentation/kumitecrown_mothership.png)

## Options and Files
The options menu covers:
- difficulty (easy, normal, hard)
- rounds to win (1 to 3)
- round timer
- music, effect and voice volume
- screen shake
- scanlines (on by default)

Settings, the highscore and the champions are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/kumitecrown/` (Flatpak: `~/.var/app/io.github.wagiminator.KumiteCrown/data/wagiminator/kumitecrown/`) |
| Windows | `%APPDATA%\wagiminator\kumitecrown\` (portable version: `KumiteCrown-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/kumitecrown/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

The screen saver is held off everywhere except in the pause (gamepad input does not reset it).

![kumitecrown_options.png](documentation/kumitecrown_options.png)

# How it Works
## Architecture
The browser version is written for the HTML canvas and plain `<audio>` elements. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music, effects, voices | `<audio>` elements | [miniaudio](https://miniaud.io/) |
| Settings, highscore | localStorage | `settings.txt` in the user's data folder |

The fighters, moves, frame data and the computer opponent are the same as in the browser, tick for tick.

## Rendering
The whole game is drawn into a 640×360 picture, the HUD and the pixel font included. SDL uploads it as a texture, and the graphics card scales it to the window or screen without smoothing. When the scale is almost a whole number (at least 90 % of it), it is rounded down to that number so that every game pixel has the same size; the rest becomes a black border. The scanlines are laid over it, one line per row of the 640×360 picture, as soon as the picture is at least twice as big.

The game logic runs in fixed steps of 1/60 second, as in the browser; the picture is drawn once per display frame. On slow machines up to five steps are made per frame.

The big fighter sheets and stage pictures are loaded when they are needed; before every fight, the pictures of the previous one are released.

Measured on one core of a small cloud machine, a frame takes about 0.5 ms.

## Sound
As in the browser version, every effect has a small pool of players, so that the same sound can play several times at once. Music, effects and voices are mixed without a compressor, as the browser does with its `<audio>` elements. The announcer and each of the two fighters have their own voice channel, so a new line cuts off the previous one of the same speaker.

## Game Data
The `data` folder holds:
- the original pictures (`img`): fighter sheets, stage layers, effects, portraits, title and logo
- the music, effects and voices (`snd`)
- `gen/data.txt`: the frame boxes and stage sizes from `js/data.js`, written by `tools/export_assets.py`

Font: Press Start 2P, as in the browser version.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music and a QUIT entry.
- The help screen describes keyboard and gamepads instead of touch controls.
- Bug fix: in the browser version, a K.O. by a projectile (fireball, shard, kiss …) gives the win to nobody. The round is played again, and the score shows NaN. In the native version the owner of the projectile wins the round.

![kumitecrown_ko.png](documentation/kumitecrown_ko.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 343 | window, main loop with fixed steps, scaling, scanlines, fullscreen, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 736 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, text |
| `src/core.h` | 73 | helpers: random numbers, interpolation, colour type |
| `src/game.h` | 276 | settings, moves, fighters, stages, fight, effects and projectiles |
| `src/data.cpp` | 188 | settings, normal moves, the eight fighters with their specials, stages, picture loading |
| `src/draw.cpp` | 150 | text, panels, stars, medals, parallax stages with their particles |
| `src/fighter.cpp` | 550 | fighter: states, moves, special moves, throws, blocking, dizzy, hit flash, voices |
| `src/fight.cpp` | 522 | fight: rounds, timer, hits, projectiles, effects, camera, screen shake, health bars, banners, bonus |
| `src/cpu.cpp` | 140 | computer opponent with three difficulty levels |
| `src/ui.cpp` | 631 | title, character select, ladder, VS screen, fight with pause menu and move list, continue, ending, options, help |
| `src/audio.h` `.cpp` | 212 | music, effect pools, voices and announcer |
| `src/input.h` `.cpp` | 235 | two players on keyboard and gamepads, mouse, menu repeat |
| `src/store.h` `.cpp` | 72 | settings and highscore |
| `src/states.h`, `src/prof.h` | 50 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 36 | exports pictures, sounds and frame data from the browser version |

Folders in `sources`:
- `data`: game data
- `third_party/miniaudio`
- `packaging/icons`: icon drawn as SVG and framed with `frame.py`
- `packaging/windows`: installer script, resources
- `packaging/flatpak`: manifest, desktop entry, AppStream metadata, build script
- `packaging/macos`: Info.plist
- `packaging/ci`: build scripts for the packages

# Building
## Program
You need [CMake](https://cmake.org/) 3.16 or newer, a C++17 compiler and git. SDL3 and Blend2D are used if CMake finds them; otherwise they are downloaded from GitHub and built along. miniaudio is included.

**Linux** (Debian/Ubuntu; other distributions have packages with similar names):
```
sudo apt install build-essential cmake ninja-build git pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev
cd sources
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kumitecrown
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
| `packaging/ci/linux.sh` | `dist/KumiteCrown-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/KumiteCrown-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\KumiteCrown-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/KumiteCrown-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_KumiteCrown`.

## Test Mode
`kumitecrown --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start from any screen, a single fight or a whole arcade run.

Examples:
```
kumitecrown --test --state fight --p1 tora --p2 valka --stage 1 --cmd s1 --seconds 3 --shot frame.png
kumitecrown --test --arcade batu --auto --seconds 2400 --every 600 --shot frame.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (`title`, `select`, `ladder`, `vs`, `fight`, `continue`, `ending`, `options`, `help`) |
| `--p1 --p2 --stage --shadow` | fighters and stage of the fight |
| `--arcade ID` | starts an arcade run with this fighter |
| `--auto` | the computer also plays for player 1 and answers the continue screen |
| `--cmd s1` | player 1 does this move once at the start of the fight |
| `--hp2 N` | energy of player 2 |
| `--press KEY@sec` | presses a key at that time (for example `Escape@3`), can be given several times |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

With the environment variable `KC_AUDIO_WAV=file.wav` the test run records its sound into a file.

`--window` starts the normal game in a window instead of fullscreen.

![kumitecrown_vs.png](documentation/kumitecrown_vs.png)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Font: Press Start 2P, SIL Open Font License 1.1 (`data/fonts/OFL-PressStart2P.txt`).
