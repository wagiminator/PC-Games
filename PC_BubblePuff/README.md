# BUBBLE PUFF
BUBBLE PUFF is a cute bubble-blowing platform game for one or two players on Linux, Windows and macOS. A little green dragon traps the monsters in bubbles and pops them: sixteen rounds through five worlds and a final battle against King Grumble. The game is inspired by Bubble Bobble. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/bubble-puff/) in C++. It uses the original painted graphics; the C64-style chip that plays its music and the synthesizer of its sound effects were ported to C++ as well.

- 16 rounds in five worlds: Candy Cave, Jungle Ruins, Ice Palace, Volcano and Ghost Castle, then Grumble's Throne.
- Trap the monsters in bubbles and pop them; pop many at once for doubling points.
- Monsters:
  - wind-up toys, frogs, bees, penguins, snowmen that throw snowballs, fire imps, hopping blobs, ghosts and bats;
  - they get angry when a round takes too long, and then Skully comes, who cannot be trapped.
- Bounce on bubbles, collect fruit and power-ups, catch the letters E-X-T-E-N-D for an extra life.
- Two-player co-op on one keyboard or with two gamepads: shared score, own lives.
- Painted comic sprites:
  - the dragon and every monster in two poses for walking, flapping and hopping;
  - angry monsters turn red, player 2 is a blue dragon, the cheat makes the dragon golden;
  - candy, jungle, ice, lava and castle tiles, drifting sprinkles, leaves, snow and embers.
- Sound:
  - the music of a C64-style sound chip (three voices with pulse, sawtooth, triangle and noise, a filtered bass and drums on the bass voice), ported from the browser version;
  - many synthesized sound effects;
  - a spoken announcer ("Round clear!", "Triple pop!", "Hurry up!").
- Mouse, keyboard and gamepad, highscore list with optional name entry, hidden cheat.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 30 MB of memory at 1280×720 (65 MB at 2560×1440), 1 to 3 ms of CPU time per frame, no browser engine.

![bubblepuff_title.jpg](documentation/bubblepuff_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [BubblePuff-1.0.0-x64-setup.exe](binaries/BubblePuff-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Bubble Puff" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [BubblePuff-1.0.0-x64-portable.zip](binaries/BubblePuff-1.0.0-x64-portable.zip) | Unpack anywhere and start `bubblepuff.exe`. Settings and highscores are kept in `BubblePuff-Data` next to it as long as `portable.txt` is there. |
| Linux | [BubblePuff-1.0.0-linux-x86_64.tar.gz](binaries/BubblePuff-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf BubblePuff-1.0.0-linux-x86_64.tar.gz` and start `BubblePuff-1.0.0-linux-x86_64/bubblepuff`. Needs glibc 2.38 or newer. |
| Linux | `BubblePuff-1.0.0-x86_64.flatpak` | Run `flatpak install --user BubblePuff-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.BubblePuff`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `BubblePuff-1.0.0-macos-arm64.zip` | Unpack and move "Bubble Puff" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Walk | `←` `→` or `A` `D` | the dragon walks towards the pointer | left stick or D-pad |
| Jump | `↑`, `W`, `Space`, `Z`, `J` or `Y` | right or middle button | `A` or `Y` |
| Blow a bubble | `X`, `K`, `C` or `Shift` | left button | `B`, `X`, `RB` or `RT` |
| Pause menu | `Esc` or `P` | | `Start` |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `M` | | |

Two players (2 PLAYERS in the main menu):

| | Player 1 (green) | Player 2 (blue) |
|:-|:-|:-|
| Keyboard | `A` `D` walk, `W` jump, `Space`, left `Shift`, `C` or `X` blow | `←` `→` walk, `↑` jump, `Enter`, right `Shift` or `Numpad 0` blow |
| Mouse | as above | |
| Gamepad | the first of two gamepads | the second gamepad, or the only one |

In the menus:
- Up/down chooses an entry and left/right changes a value.
- `Enter`, `Space` or `A` confirms; `Esc` or `Backspace` goes back.
- You can also point and click, and the mouse wheel changes values.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## Trap and Pop
Blow a bubble at a monster to trap it, then touch the bubble to pop it: the monster flies off and lands as fruit. Bubbles float up to the ceiling and drift to the middle. Popping one bubble pops its neighbours too, one after another, and every monster in the same chain doubles the points.

![bubblepuff_preview.jpg](documentation/bubblepuff_preview.jpg)

| Event | Points |
|:-|-:|
| 1st monster of a chain | 1,000 |
| 2nd, 3rd, 4th … | 2,000, 4,000, 8,000 … up to 64,000 |
| Fruit | 100 (cherry) to 3,000 (diamond) |
| A hit on King Grumble | 100 |
| King Grumble bubbled | 100,000 |
| The ending | 50,000 |

- The more monsters in a chain, and the further into the game, the better the fruit.
- A trapped monster breaks free after 8 seconds (6 when it is angry), and it is angry then.
- Hold jump while landing on an empty bubble to bounce on it and reach higher platforms.
- Falling out at the bottom brings you back at the top.

Power-ups (now and then instead of fruit) last until you lose a life:

| Power-up | Effect |
|:-|:-|
| Pink candy | rapid bubbles |
| Blue candy | long range bubbles |
| Red shoe | faster walking |

Extra lives:
- at 50,000 points and then every 80,000 points;
- for the six letters E-X-T-E-N-D, which float up from the bottom in bubbles now and then;
- in the two-player game, every extra life goes to both players.

## Hurry Up
After 40 seconds in a round, "HURRY UP!" appears: all monsters turn angry (red and faster) and the music speeds up. After 55 seconds Skully comes, who chases the nearest dragon and cannot be trapped.

![bubblepuff_volcano.jpg](documentation/bubblepuff_volcano.jpg)

## The Worlds
| Rounds | World | Monsters |
|:-:|:-|:-|
| 1–3 | Candy Cave | wind-up toys |
| 4–6 | Jungle Ruins | frogs that hop, bees that fly |
| 7–9 | Ice Palace | fast penguins, snowmen that throw snowballs |
| 10–12 | Volcano | fire imps that shoot, hopping blobs |
| 13–15 | Ghost Castle | ghosts that float through walls, bats |
| 16 | Grumble's Throne | King Grumble |

King Grumble bounces through the hall and throws bottles. A bubble that hits him takes away one of his 60 hit points; lightning bubbles rise from the floor, and popping one sends a bolt that takes away six.

![bubblepuff_roundintro.jpg](documentation/bubblepuff_roundintro.jpg)

![bubblepuff_candy.jpg](documentation/bubblepuff_candy.jpg)

![bubblepuff_jungle.jpg](documentation/bubblepuff_jungle.jpg)

![bubblepuff_ice.jpg](documentation/bubblepuff_ice.jpg)

![bubblepuff_castle.jpg](documentation/bubblepuff_castle.jpg)

![bubblepuff_boss.jpg](documentation/bubblepuff_boss.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voice on or off
- fullscreen

Settings, the top 10 highscores and the last name entered are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/bubblepuff/` (Flatpak: `~/.var/app/io.github.wagiminator.BubblePuff/data/wagiminator/bubblepuff/`) |
| Windows | `%APPDATA%\wagiminator\bubblepuff\` (portable version: `BubblePuff-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/bubblepuff/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![bubblepuff_options.jpg](documentation/bubblepuff_options.jpg)

![bubblepuff_highscores.jpg](documentation/bubblepuff_highscores.jpg)

## Hidden Cheat
To switch it on:
- keyboard: type `BUBBLEGUM`
- gamepad: press up, up, down, down, left, right, left, right, B, A

A jingle confirms it, and the same input switches it off again. With the cheat on, the dragon turns golden and nothing can hurt it. The run then counts as cheated: no points and no highscore.

![bubblepuff_ending.jpg](documentation/bubblepuff_ending.jpg)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music | a C64-style chip built from Web Audio nodes | the same chip in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Sound effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings, highscores | localStorage | `settings.txt` in the user's data folder |

## Rendering
The game is drawn on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); SDL uploads the picture as a texture and the graphics card scales it to the window or screen. If drawing a frame takes most of the frame's time, the resolution goes down in steps. The blocks of a round and texts that stay the same are made once at that resolution and copied from there.

- The figures come from the painted atlas of the browser version. Every frame is cut out once and halved step by step (a mipmap chain), and a sprite is drawn from the level just above its size on the screen.
- The tinted copies are made once per sprite, pixel by pixel with the formulas the canvas uses:
  - angry monsters: the "color" blend mode with red, then "multiply" with a light pink;
  - the golden dragon of the cheat: "color" with gold;
  - player 2: only the green tones are turned blue (hue + 105°), belly, spikes and eyes stay;
  - King Grumble's flash when he is hit: the "brightness(2.5)" filter.
- The tiles of a round are drawn once into a picture when the round starts. The backgrounds with their drifting sprinkles, leaves, snow, embers and stars, the bubbles with their shimmering rims and the bolts are drawn every frame.

The simulation runs in fixed steps of 1/60 second, as in the browser; the picture is drawn once per display frame, by Blend2D with two worker threads. Measured on a small cloud machine with two cores, a frame takes 1 to 3 ms.

## Sound
The browser version has no sound files. Its music comes from a small emulation of a C64-style sound chip, built from Web Audio nodes (`sid.js`), and its effects from oscillators, noise, filters and envelopes. `synth.cpp` reproduces both:
- **The chip:** three voices that keep running, each with a sawtooth and a triangle oscillator, a looping noise buffer and a pulse made of the sawtooth minus a delayed copy of it; a gain per waveform and an ADSR envelope per voice; a resonant low-pass filter on the bass voice. Everything is set in frames of 1/50 second, as in the browser: arpeggio chords, delayed vibrato, pulse-width modulation, filter sweeps of the bass, kick and snare from wave tables. The main theme plays in every world, the other songs are played through the same three voices.
- **The effects:** band-limited oscillators, noise and biquad filters with the formulas of the Web Audio specification, the generated noise reverb as an FFT convolution, and Chrome's DynamicsCompressor algorithm on the whole mix.

Compared with Chrome, recorded offline with the original code, the songs, the jingle and the effects match within about a third of a decibel in level and in every frequency band.

The spoken lines were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`, with the high, cheerful pitch the game asks the browser for. As in the browser, a new line interrupts the old one, and the voice can be switched off in the options.

## Game Data
The `data` folder holds:
- the painted sprite atlas (`img`), converted from WebP to PNG by `tools/export_assets.py`, which also writes the frame table of `js/sprites.js` to `gen/frames.txt` and the 16 rounds of `js/levels.js` to `gen/maps.txt`;
- the spoken lines (`voice`, 75 short MP3 files with `index.txt`);
- the fonts.

Fonts:
- Fredoka and Nunito, as in the browser version;
- a few symbols (← ↑ → ◂ ▸ ␣) from DejaVu Sans Bold.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The painted start screen is left out.
- The main menu has a QUIT entry, so it starts a little higher.
- The announcer is a recording instead of the voice of the operating system.
- The screen saver is held off everywhere except in the pause, not only while playing.

![bubblepuff_gameover.jpg](documentation/bubblepuff_gameover.jpg)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 446 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the cheat, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 742 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, filled and outlined text with fallback symbols |
| `src/core.h` | 73 | helpers: random numbers, interpolation, hash, colour type |
| `src/game.h` | 65 | the run, the players' lives and power-ups, interfaces of the modules |
| `src/game.cpp` | 1067 | worlds, maps and tiles, backgrounds, the painted figures, bubbles, platform physics, monsters, chains, fruit and power-ups, EXTEND, hurry and Skully, King Grumble, sidebars, round intro, play with pause menu, game over, ending, test scene and autopilot |
| `src/gfx.cpp` | 164 | painted sprites with mipmaps, tinted copies (angry, golden, blue, flash), the rounds |
| `src/screens.cpp` | 367 | title menu, options, controls, highscores, name entry, menus and text helpers |
| `src/synth.h` `.cpp` | 1030 | the Web Audio synthesizer and the C64-style chip: parameters, oscillators, filters, voices, reverb, echo, compressor, songs, effects |
| `src/audio.h` `.cpp` | 203 | miniaudio setup, the synthesizer as a node, spoken lines, volumes |
| `src/input.h` `.cpp` | 253 | keyboard, mouse and up to two gamepads with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 50 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 33 | converts the pictures of the browser version, writes the frame table and the rounds |
| `tools/make_voice.py` | 79 | records the spoken lines with the Kokoro speech model |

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
./build/bubblepuff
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
| `packaging/ci/linux.sh` | `dist/BubblePuff-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/BubblePuff-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\BubblePuff-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/BubblePuff-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_BubblePuff`.

## Test Mode
`bubblepuff --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start from any screen or round; an autopilot can play.

Examples:
```
bubblepuff --test --round 8 --auto --god --seed 9 --seconds 30 --shot frame.png
bubblepuff --test --round 1 --auto --god --skip 25 --seed 4 --seconds 700 --every 3000 --shot frame.png
bubblepuff --test --round 5 --players 2 --seconds 5 --shot coop.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (`title`, `options`, `controls`, `highscores`, `nameentry`, `roundintro`, `play`, `gameover`, `ending`) |
| `--round N` | starts a game at round N (with `--state`: shows that screen of the round) |
| `--players 2` | the two-player game |
| `--scene` | a still scene in round 5 with two players, monsters, bubbles and fruit, the same as in the browser comparison |
| `--auto` | an autopilot plays player 1: it pops trapped monsters, collects fruit and blows bubbles at monsters on its height |
| `--god` | nothing hurts the dragons (unlike the cheat, the points count) |
| `--skip S` | pops all monsters after S seconds of every round |
| `--cheat` | the cheat is on |
| `--seed N` | fixed random numbers, so that a run can be repeated |
| `--press KEY@sec` | presses a key at that time (for example `Escape@3`); `--hold SEC` keeps the keys down that long |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--song NAME`, `--jingle NAME`, `--sfx NAME@sec,...` | plays a song, a jingle or effects (to record them) |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

With the environment variable `BP_AUDIO_WAV=file.wav` the test run records its sound into a file. `BP_SAY_LOG=1` prints every spoken line.

`--window` starts the normal game in a window instead of fullscreen.

![bubblepuff_controls.jpg](documentation/bubblepuff_controls.jpg)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Fonts:
  - Fredoka and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-Fredoka.txt`, `data/fonts/OFL-Nunito.txt`).
  - DejaVu Sans Bold (symbols only): Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken lines: recorded with the Kokoro speech model (Apache License 2.0).
