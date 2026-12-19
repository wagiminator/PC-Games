# HELIX DIVER - The War Within
HELIX DIVER is a horizontally scrolling shoot'em-up for Linux, Windows and macOS. 2094: night after night, HELIX nanites repair the DNA of millions of people. Their inventor, Dr. Ada Lindqvist, lies in a coma - her own prototype swarm has mutated. A rogue code called Patch Zero rewrites her cells, and deep in her brain stem the swarm is growing a transmitter that will send Patch Zero to every HELIX nanite on Earth. You fly MERIDIAN, a submarine shrunk to eight micrometres and injected into Ada's femoral artery, through eight stages of her body. The game is a new take on the C64 and Amiga classic D.N.A. Warrior; this native version is a rewrite of the [browser game](https://wagiminator.github.io/games/helix-diver/) in C++ and uses its original graphics, music, sounds and voices.

- Eight stages through the human body - bloodstream, heart, lungs, liver, gut, lymph node, bone marrow and brain - each with its own creatures, walls, music and end boss, plus story, ending sequence and credits
- A living body: the heart beats and widens the vessels, valves slam shut in rhythm, the lungs breathe, the gut squeezes in waves, histamine makes the walls swell, nerve impulses flash across the brain
- Creatures that behave like the body's own: bacilli that divide, phages that cling to the hull, macrophages that swallow the sub, killer T cells, tapeworms, prions, nanite wasps and many more
- Supply capsule between the stages with four sub classes, four main weapons and twelve add-ons; a nanobot bay to place the escort bots freely around the sub, six formations in flight
- Amiga-style pixel art with four parallax layers
- SID-style chiptune soundtrack played by a C64-like synthesizer in real time, sampled effects and a spoken announcer
- Keyboard, mouse and gamepad, highscore table with name entry, hidden cheat
- Sharp on large screens: texts, glows and effects are drawn at the resolution of the screen, up to 2560×1440, and the pixel art stays crisp.
- Lean native program: about 40 MB of memory at 1280×720 (90 MB at 2560×1440), a few milliseconds of CPU time per frame, no browser engine

![helixdiver_title.png](documentation/helixdiver_title.png)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [HelixDiver-1.0.0-x64-setup.exe](binaries/HelixDiver-1.0.0-x64-setup.exe) | run the installer; it installs for the current user without admin rights and adds "Helix Diver" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [HelixDiver-1.0.0-x64-portable.zip](binaries/HelixDiver-1.0.0-x64-portable.zip) | unpack anywhere and start `helixdiver.exe`. Settings and highscores are kept in `HelixDiver-Data` next to it as long as `portable.txt` is there. |
| Linux | [HelixDiver-1.0.0-linux-x86_64.tar.gz](binaries/HelixDiver-1.0.0-linux-x86_64.tar.gz) | `tar xzf HelixDiver-1.0.0-linux-x86_64.tar.gz` and start `HelixDiver-1.0.0-linux-x86_64/helixdiver`. Needs glibc 2.38 or newer. |
| Linux | `HelixDiver-1.0.0-x86_64.flatpak` | `flatpak install --user HelixDiver-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.HelixDiver`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `HelixDiver-1.0.0-macos-arm64.zip` | unpack and move "Helix Diver" into Applications. The app is not notarized: open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Move | arrow keys or `W` `A` `S` `D` | the sub follows the pointer | left stick or D-pad |
| Fire (hold) | `Space`, `J` or `Y` | left button | `A` or right trigger |
| Nanobot formation | `X`, `K` or `Shift` | right button or wheel | `X`, `Y` or shoulder buttons |
| Smart bomb | `C`, `L` or `B` | middle button | `B` or left trigger |
| Pause menu | `P` or `Esc` | | `Start` |
| Fullscreen / window | `F` | | |
| Sound on/off | `M` | | |

In the menus: up/down to choose, left/right to change a value, `Enter`/`Space`/fire to confirm, `Esc`/`Backspace` to go back, or simply point and click. The game starts in fullscreen; the choice of fullscreen or window is remembered. The main menu has a QUIT entry.

## The Game
Destroyed intruders give points and credits, and some leave helix shards (250 points and credits each) or capsules. Enemy shots, collisions, the vessel walls and sticky creatures cost energy; the sub is lost when the energy bar is empty, and with it one level of weapon power. Every 50,000 points give an extra sub. At the end of every stage its boss appears; after it Dr. Okafor pays a boss bonus and a hunter bonus for the share of intruders destroyed and opens the supply capsule.

| Stage | Body | Boss |
|:-:|:-|:-|
| 1 | Bloodstream | THE CLOTMOTHER - a clot from wall to wall; its core hides behind plates that grow back and are mended by platelets |
| 2 | The Heart | THE PACEMAKER - drives the beat faster and faster, opens its core only every few beats, sends rings of current with a gap |
| 3 | The Lungs | THE BELLOWS - sucks the sub in while it breathes in and blows it back while it breathes out; its blowholes are open only then |
| 4 | The Liver | THE SCAR WEAVER - a nanite spider that spins walls of scar across the vessel; cut through to the sac under its body |
| 5 | The Gut | THE BIOFILM - a colony that grows back into every gap; carve a tunnel to its core before it closes |
| 6 | The Lymph Node | THE TRIBUNAL - three judges in a turning ring; only the one in front can be hurt |
| 7 | The Marrow | THE FORGE - the swarm's factory; destroy its tubes and hit the core while it vents its heat |
| 8 | The Brain | PATCH ZERO - the transmitter in Ada's brain stem; destroy its four emitter nodes, then the eye, before the upload completes |

![helixdiver_heart.png](documentation/helixdiver_heart.png)

## Capsules
| Capsule | Effect |
|:-:|:-|
| Helix shard | 250 points and credits |
| Energy | repairs 35 energy |
| Power | one more level of weapon power (4 levels), afterwards 2,000 points |
| Smart bomb | one more smart bomb (max. 5), afterwards 1,000 points |
| Nanobot | one more nanobot if the hull has room, afterwards 2,000 points |

## Supply Capsule
Choose an item with the arrow keys or the mouse and buy it with fire, `Enter` or a click. NANOBOT BAY opens the bay, LAUNCH starts the next stage.

| Item | Price | Effect |
|:-|-:|:-|
| Lancet | - | slim, nimble scout sub: 90 energy, 1 nanobot |
| Probe | 8,000 | balanced research sub: 115 energy, 2 nanobots, +8 % damage |
| Bastion | 16,000 | heavy gunboat: 145 energy, 2 nanobots, +20 % damage, slower |
| Caduceus | 28,000 | the lab's flagship: 180 energy, 3 nanobots, +32 % damage, big and slow |
| Plasma Cannon | 2,000 | rapid twin-barrel cannon, more barrels with every power level (the starting weapon) |
| Spread Cannon | 6,000 | a fan of shots that covers a wide area |
| Pulse Laser | 9,000 | fast beams that pierce several enemies in a row |
| Helix Gun | 7,500 | big energy orbs that wind along like a double helix |
| Weapon Power | 5,000 / 9,000 / 15,000 | raises the level of the main weapon (max. 4) |
| Nanobot | 5,000 / 8,000 / 12,000 | armoured escort bot that fires along and blocks enemy shots; the hull decides how many fit |
| Missiles | 8,000 | two homing missiles, fired automatically |
| Enzyme Charges | 6,000 | heavy charges that sink and burst with a large blast radius |
| Rear Gun | 3,000 | covers your back |
| Side Guns | 3,500 | fire straight up and down |
| Shield | 9,000 | absorbs 60 points of damage and recharges |
| Armour | 4,000 / 7,000 | +25 maximum energy per level |
| Turbo | 3,000 / 5,000 / 8,000 | more speed |
| Smart Bomb | 2,500 | destroys all shots on screen and damages every enemy (max. 5) |
| Repair | 1,500 | restores the energy of the current sub |
| Extra Sub | 12,000 | one more reserve sub (max. 9) |

In the nanobot bay you drag the nanobots with the mouse wherever you like around the sub, or pick one with fire/`Tab` and move it with the directions; nanobots behind the sub fire backwards. In flight the formation key cycles through Escort, Front, Orbit, Trail, Rear guard and your own Custom formation.

![helixdiver_shop.png](documentation/helixdiver_shop.png)

## Options and Files
The options menu sets the music and sound effect volume, switches the voice, scanlines (off by default), screen shake and fullscreen. Settings and the top 10 highscores are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/helixdiver/` (Flatpak: `~/.var/app/io.github.wagiminator.HelixDiver/data/wagiminator/helixdiver/`) |
| Windows | `%APPDATA%\wagiminator\helixdiver\` (portable version: `HelixDiver-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/helixdiver/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

The screen saver is held off everywhere except in the pause (gamepad input does not reset it).

## Hidden Cheat
Type `ANTIDOTE` (or press up, up, down, down, left, right, left, right, B, A on a gamepad). A jingle confirms it; the same input switches it off again. Your sub is invulnerable and the supply capsule is free, but the run counts as cheated: no boss and hunter bonus and no highscore. During the game `G` (or Select on a gamepad) ends the current stage.

![helixdiver_tribunal.png](documentation/helixdiver_tribunal.png)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music | SID-style synthesizer in JavaScript, rendered into Web Audio buffers | the same synthesizer in C++ (`sid.cpp`), played in real time by [miniaudio](https://miniaud.io/) |
| Effects and voices | Web Audio | miniaudio |
| Settings, highscores | localStorage | `settings.txt` in the user's data folder |

The canvas layer offers the current path, `save`/`restore`, transformations, global alpha, the composite operations the game uses (`lighter`, `source-atop`, `destination-in`), linear and radial gradients, repeating patterns for the textured vessel walls, images with source rectangles and pixel-art scaling, text with alignment and baselines and `shadowBlur` glows behind text, pictures and strokes. For the glitch effect of the last stage it can copy a strip of the picture onto itself, as the browser does with `drawImage(canvas, …)`.

## Rendering
The game draws every frame on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); if drawing a frame takes most of the frame's time, the resolution goes down in steps. The pixel art stays crisp: it is scaled without smoothing, as in the browser. SDL uploads the picture as a texture, the graphics card scales it to the window or screen and lays the optional scanlines over it. The sprites are pixel art at half resolution (one sprite pixel = two screen pixels) and are drawn without smoothing. The main loop runs the game in fixed steps of one display frame (60, 120 or 144 Hz, measured at runtime as in the browser) and waits for vsync; if vsync is not available, a frame limiter takes over.

To keep the CPU time low, everything that does not change is prepared once:
- The far and middle parallax layers of a stage are loaded with their haze baked in; only the layers of the two stages used last are kept in memory.
- The wall textures are filled as repeating patterns, the wall edges are drawn as strokes.
- Large pictures drawn at a fixed size (title, supply capsule, ending scenes) are scaled once and then copied 1:1.
- Texts are rendered once into small pictures and reused while they stay the same; glowing texts and pictures keep their blurred shadow.
- Glows are radial gradients per colour, created on first use.

Measured on one core of a small cloud machine: about 3 ms per frame in normal play, up to 15 ms in the heaviest boss fights with all weapons, nanobots and extras; on a desktop PC it is about half of that.

## Sound
The music comes from a three-voice synthesizer in the style of the C64's SID chip: pulse waves with pulse-width modulation, sawtooth, triangle and noise, ADSR envelopes, arpeggios, wave tables, hard restart and a resonant filter. The browser version renders every tune into a sample buffer while it loads; the native version runs the same synthesizer, translated to C++, in the audio thread and creates the samples while they play, so the game starts at once and needs no memory for rendered tunes. Its output is identical to the browser's to the last bit. The tunes themselves are exported once from the browser version into `data/music/tunes.txt`.

Effects and voices are decoded once and kept in their original compact format. They pass a compressor that follows the measured curve of the browser's compressor with the game's settings, the music bypasses it. A few menu and impact sounds exist only as synthesizer code in the browser version; they were rendered once with that code into WAV files.

## Game Data
The `data` folder holds the original bitmaps (`spr`, `bg`), the tunes (`music/tunes.txt`) and the effects and voices (`sfx`, taken out of `js/sfx.js`). Everything the browser version creates at runtime is exported once from it with `tools/export_assets.py` (headless Chromium): the sprites drawn by code (orbs, eels, guards, shots), smoke, the vignettes and the synthesizer effects; `tools/export_tunes.js` exports the tunes. The fonts Orbitron and Rajdhani and the fallback font DejaVu Sans are cut down to the characters the game uses.

![helixdiver_patch_zero.png](documentation/helixdiver_patch_zero.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 419 | window, main loop with fixed steps, adaptive resolution, scaling, scanlines, fullscreen, frame limiter, cheat input, test mode |
| `src/canvas.h` `.cpp` | 728 | canvas-like 2D layer on Blend2D: paths, gradients, patterns, images, text with fallback font, glow shadows, picture and text caches |
| `src/core.h` | 73 | helpers: random numbers, interpolation, hash and noise functions, colour type |
| `src/gfx.h` `.cpp` | 755 | sprites, glows, the eight body themes, heartbeat, parallax layers, textured vessel walls, drifting cells, particles and explosions |
| `src/world.h` `.cpp` | 1214 | stages, terrain, sub classes, player, weapons, nanobots and formations, pickups, the enemy and boss framework, drawing of the playfield |
| `src/body.cpp` | 571 | stage 1: the creatures of the bloodstream, their attack patterns and the Clotmother |
| `src/organs.cpp` | 954 | stages 2-4: valves, heart, lungs and liver creatures, the Pacemaker, the Bellows and the Scar Weaver |
| `src/organs2.cpp` | 1011 | stages 5-8: peristalsis, swelling walls, bone struts, nerve impulses, glitches, their creatures and the last four bosses |
| `src/ui.cpp` | 1089 | title, story, options, controls, highscores, supply capsule, nanobot bay, HUD, pause, game over, victory, name entry |
| `src/ending.cpp` | 191 | the ending: scenes, voices and credits |
| `src/sid.h` `.cpp` | 390 | the SID-style synthesizer and tune player |
| `src/audio.h` `.cpp` | 339 | music with fades and jingles, effects, voices, compressor, volume levels |
| `src/input.h` `.cpp` | 209 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 52 | state machine interface, section timer for the test mode |
| `tools/export_assets.py`, `tools/export_tunes.js` | 172 | export graphics, sounds and tunes from the browser version |

Folders in `sources`: `data` (game data), `third_party/miniaudio`, `packaging/icons` (icon drawn as SVG and framed with `frame.py`), `packaging/windows` (installer script, resources), `packaging/flatpak` (manifest, desktop entry, AppStream metadata, build script), `packaging/macos` (Info.plist) and `packaging/ci` (build scripts for the packages).

# Building
## Program
You need [CMake](https://cmake.org/) 3.16 or newer, a C++17 compiler and git. SDL3 and Blend2D are used if CMake finds them, otherwise they are downloaded from GitHub and built along; miniaudio is included.

**Linux** (Debian/Ubuntu; other distributions have packages with similar names):
```
sudo apt install build-essential cmake ninja-build git pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev
cd sources
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/helixdiver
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
The `data` folder is copied next to the program after the build. `cmake --install build` installs the program, the data, the desktop entry, the icons and the AppStream metadata (Linux).

## Packages
| Script | Result |
|:-|:-|
| `packaging/ci/linux.sh` | `dist/HelixDiver-<version>-linux-x86_64.tar.gz` and the Flatpak (skip it with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/HelixDiver-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\HelixDiver-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/HelixDiver-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all three on GitHub's machines and commits the packages into `binaries` (Actions → build → Run workflow → `PC_HelixDiver`).

## Test Mode
`helixdiver --test --state play --level 0..7 --seconds 20 --fire --god --max --boss --every 4 --prof --shot frame.png` runs the game without a window in fixed 60 Hz steps (from the title, any menu, a stage, its boss, the supply capsule or the ending), holds fire, makes the sub invulnerable, gives the best sub, full power, nanobots and all extras, draws only every n-th frame, saves the last frame and prints the time per frame. `--window` starts the normal game in a window instead of fullscreen.

![helixdiver_ending.png](documentation/helixdiver_ending.png)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

SDL3 and Blend2D: zlib license. miniaudio: public domain / MIT No Attribution. Fonts: Orbitron and Rajdhani under the SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`), DejaVu Sans under the Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
