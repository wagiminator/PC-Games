# DEEP DINER
DEEP DINER is a comic underwater eat-and-grow game for Linux, Windows and macOS. You are a small blue fish with a big appetite: eat the fish that are smaller than you, keep away from the bigger ones and grow until you wear the crown. Five underwater worlds with two levels each lead from the coral reef through the kelp forest, a sunken ship and the frozen sea down into the dark abyss. The game is inspired by Feeding Frenzy. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/deep-diner/) in C++. It uses the original painted graphics; the synthesizer that makes its music and sounds was ported to C++ as well.

- Five worlds with two levels each: Coral Reef, Kelp Forest, Sunken Ship, Frozen Sea and The Abyss, where only the water around you is lit.
- Eat and grow:
  - smaller fish glow green, bigger ones red;
  - grow through three sizes in every level, then fill the growth bar to finish it.
- Feeding Frenzy and Double Frenzy for fish eaten quickly in a row (double and triple points).
- Creatures:
  - guppies, neon tetras, shrimp, clownfish, angelfish, pufferfish that puff up, groupers, tuna, barracudas, lionfish and glowing anglerfish;
  - sharks and orcas that nobody can eat;
  - rare seahorses for bonus points;
  - a clawed frog that darts up from the sea floor for air or a snack.
- Hazards and treasure: stinging jellyfish, sea mines and oysters with pearls.
- Painted comic sprites:
  - fish with wagging tails and mouths that open when they eat;
  - painted sea floors, plants, the wreck and the icebergs;
  - light rays, caustics, swaying kelp, distant schools of fish, bubbles and plankton.
- Sound:
  - a synthesized song for every world, played live by the ported synthesizer;
  - many sound effects;
  - a spoken announcer ("Feeding frenzy!", "Growth spurt!", "Shark! Swim for your life!").
- Mouse, keyboard and gamepad, highscore list with optional name entry, hidden cheat.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.
- Lean native program: about 75 MB of memory at 1280×720 (110 MB at 2560×1440), 4 to 7 ms of CPU time per frame, no browser engine.

![deepdiner_title.png](documentation/deepdiner_title.png)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [DeepDiner-1.0.0-x64-setup.exe](binaries/DeepDiner-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Deep Diner" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [DeepDiner-1.0.0-x64-portable.zip](binaries/DeepDiner-1.0.0-x64-portable.zip) | Unpack anywhere and start `deepdiner.exe`. Settings and highscores are kept in `DeepDiner-Data` next to it as long as `portable.txt` is there. |
| Linux | [DeepDiner-1.0.0-linux-x86_64.tar.gz](binaries/DeepDiner-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf DeepDiner-1.0.0-linux-x86_64.tar.gz` and start `DeepDiner-1.0.0-linux-x86_64/deepdiner`. Needs glibc 2.38 or newer. |
| Linux | `DeepDiner-1.0.0-x86_64.flatpak` | Run `flatpak install --user DeepDiner-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.DeepDiner`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `DeepDiner-1.0.0-macos-arm64.zip` | Unpack and move "Deep Diner" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Mouse | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Swim | move the mouse (the fish follows the pointer) | arrows or `W` `A` `S` `D` | left stick or D-pad |
| Dash | left or right button | `Space`, `Shift`, `X` or `K` | `B`, `X`, `RB` or `RT` |
| Pause menu | | `Esc` or `P` | `Start` |
| Fullscreen / window | | `F` or `F11` | |
| Sound on/off | | `M` | |

In the menus:
- Up/down chooses an entry and left/right changes a value.
- `Enter`, `Space` or `A` confirms; `Esc` or `Backspace` goes back.
- You can also point and click, and the mouse wheel changes values.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## Eat and Grow
Eat the fish that are smaller than you: their outline glows green. Stay away from the bigger ones with a red outline, because they chase you as soon as they see you. Sharks and orcas have no outline; they are too big for anyone.

Every fish fills the growth bar at the top. At the first two marks you grow to the next size, and bigger fish become food. When the bar is full, the level is complete. A short dash helps to catch fleeing fish or to escape; it needs a little more than a second to recharge.

![deepdiner_preview.png](documentation/deepdiner_preview.png)

| Fish | Points | Notes |
|:-|-:|:-|
| Guppy, neon tetra | 10 | small, often in schools |
| Shrimp | 15 | small |
| Clownfish, angelfish | 25 | medium |
| Pufferfish | 40 | medium; puffs up when you come close and bounces you away |
| Grouper, tuna | 50 | big |
| Barracuda, lionfish | 100 | large |
| Anglerfish | 120 | large; its lure lights up the abyss |
| Seahorse | 300 | rare bonus snack |
| Clawed frog | 2,000 | only for a fully grown diner, and only while it swims |
| Pearl | 500 | eat it from an open oyster |

Frenzies:
- Eat five fish in a row (each within 2.2 seconds of the last) for a **Feeding Frenzy**: the points count double.
- At ten in a row the **Double Frenzy** triples them.
- The frenzy bar at the top shows the chain.

You start with three lives. An extra life comes at 25,000 points and then every 40,000 points.

## Hazards
- **Jellyfish** sting and stun you for a moment.
- **Sea mines** in the sunken ship explode when you touch them, and also when a fish swims into them. They come back a few seconds later.
- **Pufferfish** puff up and bounce you away.
- **Sharks and orcas** arrive from the second level on, with a warning.

![deepdiner_wreck.png](documentation/deepdiner_wreck.png)

## The Clawed Frog
A frog sits on the sea floor. Every now and then it shoots up to gulp air at the surface or to snap a small fish, then sinks back down. Only a fully grown diner (with the crown) can eat it, and only while it swims; its outline glows green then. A new frog comes from the side a while later.

## The Worlds
| Levels | World | Predators | Hazards |
|:-:|:-|:-|:-|
| 1–2 | Coral Reef | shark | 1 jellyfish |
| 3–4 | Kelp Forest | shark | 2 jellyfish |
| 5–6 | Sunken Ship | shark | 3 mines, 1 jellyfish |
| 7–8 | Frozen Sea | orca | 2 jellyfish |
| 9–10 | The Abyss | shark | 3 jellyfish, darkness |

Every level needs a little more growth than the one before. After each level you get a speed bonus (the faster, the more) and 1,000 points for every frenzy. Finishing the tenth level makes you the king of the deep, worth another 25,000 points.

![deepdiner_intro.png](documentation/deepdiner_intro.png)

![deepdiner_reef.png](documentation/deepdiner_reef.png)

![deepdiner_kelp.png](documentation/deepdiner_kelp.png)

![deepdiner_frozen.png](documentation/deepdiner_frozen.png)

![deepdiner_abyss.png](documentation/deepdiner_abyss.png)

![deepdiner_levelclear.png](documentation/deepdiner_levelclear.png)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voice on or off
- fullscreen

Settings, the top 10 highscores and the last name entered are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/deepdiner/` (Flatpak: `~/.var/app/io.github.wagiminator.DeepDiner/data/wagiminator/deepdiner/`) |
| Windows | `%APPDATA%\wagiminator\deepdiner\` (portable version: `DeepDiner-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/deepdiner/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![deepdiner_options.png](documentation/deepdiner_options.png)

![deepdiner_highscores.png](documentation/deepdiner_highscores.png)

## Hidden Cheat
To switch it on:
- keyboard: type `CHOWTIME`
- gamepad: press up, up, down, down, left, right, left, right, B, A

A jingle confirms it, and the same input switches it off again. With the cheat on, nothing can eat you, and `N` (or SKIP LEVEL in the pause menu) skips a level. The run then counts as cheated: no points and no highscore.

![deepdiner_ending.png](documentation/deepdiner_ending.png)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music and effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings, highscores | localStorage | `settings.txt` in the user's data folder |

## Rendering
The game is drawn on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); SDL uploads the picture as a texture and the graphics card scales it to the window or screen. If drawing a frame takes most of the frame's time, the resolution goes down in steps. The background of a world, the sea floor and the swaying plants and texts that stay the same are made once at that resolution and copied from there.

The sprites come from the painted atlas of the browser version:
- Every frame is cut out once and halved step by step (a mipmap chain). A sprite is drawn from the level just above its size on the screen, so that small fish stay smooth.
- Fish are drawn from three parts as in the original: tail, body, and body with open mouth. The tail wags around its joint, and the mouth opens when the fish eats.
- The static background of every world (water, distant hills, sand, rocks, starfish, corals, the painted wreck and icebergs) is baked once at start.
- Light rays, caustics, the surface, bubbles, plankton and the schools of tiny fish are drawn every frame, as are the sea floor and the plants. A plant is pre-rendered once at its size and drawn in eight sheared bands, so that it bends smoothly.

The simulation runs in fixed steps of 1/60 second, as in the browser; the picture is drawn once per display frame, by Blend2D with two worker threads. Measured on a small cloud machine with two cores, a frame takes about 4 ms in most worlds and about 7 ms in the Kelp Forest with its 16 swaying plants.

## Sound
The browser version has no sound files: its music and effects are built from oscillators, noise, filters and envelopes in Web Audio. `synth.cpp` reproduces this engine:
- **Voices:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's);
  - noise;
  - biquad filters with the formulas of the Web Audio specification.
- **Automation:** gain, frequency and filter curves with the Web Audio rules for set, linear, exponential and target events.
- **Effects:**
  - the generated noise reverb as an FFT convolution, with the normalization of the ConvolverNode;
  - the echo of the lead voice;
  - Chrome's DynamicsCompressor algorithm with the game's settings (threshold, knee, ratio, attack, release, 6 ms look-ahead, makeup gain, adaptive release).
- **Songs:** the sequencer plays the songs of `sound.js` step by step: drums, bass, arpeggio, pad and lead.

Compared with Chrome, recorded offline with the original code, every song matches within about half a decibel in level and in every frequency band. The synthesizer takes about 4 % of one CPU core.

The spoken lines were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`. Pitch and speed follow what the game asks the browser for: "Feeding frenzy!" comes low and slow, "Yee-haw!" high. As in the browser, a new line interrupts the old one, and the voice can be switched off in the options.

## Game Data
The `data` folder holds:
- the painted sprite atlas, the five sea floors, the wreck and the icebergs (`img`), converted from WebP to PNG by `tools/export_assets.py`, which also writes the frame table of `js/sprites.js` to `gen/frames.txt`;
- the spoken lines (`voice`, 79 short MP3 files with `index.txt`);
- the fonts.

Fonts:
- Luckiest Guy and Nunito, as in the browser version;
- a few symbols (◂ ▸ ␣) from DejaVu Sans Bold.

## Changes to the Browser Version
- The game starts straight in the main menu, with the title music. The painted start screen is left out.
- The main menu has a QUIT entry, so it starts a little higher.
- The announcer is a recording instead of the voice of the operating system.
- The screen saver is held off everywhere except in the pause, not only while playing.

![deepdiner_gameover.png](documentation/deepdiner_gameover.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 421 | window, main loop with fixed steps, adaptive resolution, scaling, fullscreen, the cheat, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 743 | canvas-like 2D layer on Blend2D: paths, gradients, composite operations, images, filled and outlined text with fallback symbols |
| `src/core.h` | 73 | helpers: random numbers (the seeded generator of the browser version), interpolation, hash, colour type |
| `src/game.h` | 89 | worlds, species, fish, interfaces of the modules |
| `src/game.cpp` | 1026 | worlds and levels, the baked backgrounds and the animated scenery, logo, fish behaviour, eating, frenzies, growth, hazards, oysters, the clawed frog, HUD, intro, play with pause menu, level complete, game over, ending, test autopilot |
| `src/gfx.cpp` | 282 | painted sprites with mipmaps, fish from tail and body, jellyfish, mines, oysters, frog, sea floors, wreck and icebergs, swaying plants |
| `src/screens.cpp` | 355 | title menu, options, controls, highscores, name entry, menus and text helpers |
| `src/synth.h` `.cpp` | 755 | the Web Audio synthesizer: parameters, oscillators, filters, voices, reverb, echo, compressor, songs and effects |
| `src/audio.h` `.cpp` | 202 | miniaudio setup, the synthesizer as a node, spoken lines, volumes |
| `src/input.h` `.cpp` | 217 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 50 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 38 | converts the pictures of the browser version and writes the frame table |
| `tools/make_voice.py` | 77 | records the spoken lines with the Kokoro speech model |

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
./build/deepdiner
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
| `packaging/ci/linux.sh` | `dist/DeepDiner-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/DeepDiner-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\DeepDiner-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/DeepDiner-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_DeepDiner`.

## Test Mode
`deepdiner --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. It can start from any screen or level; an autopilot can play.

Examples:
```
deepdiner --test --level 3 --stage 3 --auto --seconds 20 --shot frame.png
deepdiner --test --level 1 --auto --god --seed 7 --seconds 1500 --every 600 --shot frame.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (`title`, `options`, `controls`, `highscores`, `nameentry`, `intro`, `play`, `levelclear`, `gameover`, `ending`) |
| `--level N` | starts a game at level N (with `--state`: shows that screen of the level) |
| `--stage S` | size of the diner (1 to 3) |
| `--auto` | an autopilot swims after the nearest snack and away from danger |
| `--god` | the diner cannot be eaten (unlike the cheat, the points count) |
| `--cheat` | the cheat is on; `--skip S` then skips every level after S seconds |
| `--seed N` | fixed random numbers, so that a run can be repeated |
| `--press KEY@sec` | presses a key at that time (for example `Escape@3`), can be given several times |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |
| `--prof` | time per frame of the scenery and the creatures |

With the environment variable `DD_AUDIO_WAV=file.wav` the test run records its sound into a file. `DD_LOG=1` prints when the diner is eaten and when a frenzy starts.

`--window` starts the normal game in a window instead of fullscreen.

![deepdiner_controls.png](documentation/deepdiner_controls.png)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Fonts:
  - Luckiest Guy: Apache License 2.0 (`data/fonts/LICENSE-LuckiestGuy.txt`).
  - Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-Nunito.txt`).
  - DejaVu Sans Bold (symbols only): Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken lines: recorded with the Kokoro speech model (Apache License 2.0).
