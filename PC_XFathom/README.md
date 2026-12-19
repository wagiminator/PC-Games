# X-FATHOM - Beyond the Abyss
X-FATHOM is a horizontally scrolling deep-sea shoot'em-up for Linux, Windows and macOS. 2149: far beneath the Pacific, the deep-sea mining colonies have gone silent one after another. Millions of years ago an alien war machine sank into the deepest trench on Earth, and its core - the Omega Heart - is beating again: whatever its pulse touches, it rebuilds into armoured machines. As the last pilot of TIDEWATCH, the deep-sea defence fleet, you dive from the coral shelf to the bottom of the abyss to stop it. Ozzo, a many-eyed trader, sells you ships and weapons between the stages. The game is a homage to the Amiga classic X-Out; this native version is a rewrite of the [browser game](https://wagiminator.github.io/games/x-fathom/) in C++ and uses its original graphics, music, sounds and voices.

- Eight stages from the coral shelf through wreck graveyards, magma vents and an alien hive into the deep zone - trench gate, crystal caverns, frozen rift and the abyss core - each with its own enemies, rock walls and end boss, plus story, ending sequence and credits
- The deep zone brings enemies from every side and from behind with warning arrows, saw discs that roll along the walls and fixed obstacles: girders, crystal pillars, ice and pylons
- Ozzo's trading post between the stages with four ship classes, four main weapons and twelve add-ons; a satellite bay to place the satellites freely around the ship, six formations in flight
- Amiga-style pixel art with parallax layers, light rays from the surface, smoking vents and glowing particles
- Sampled soundtrack with cross-fading loops, sampled effects, a spoken announcer, the trader's voice and the admiral's radio messages
- Keyboard, mouse and gamepad, highscore table with name entry, hidden cheat
- Sharp on large screens: texts, glows and effects are drawn at the resolution of the screen, up to 2560×1440, and the pixel art stays crisp.
- Lean native program: about 35 MB of memory at 1280×720 (90 MB at 2560×1440), a few milliseconds of CPU time per frame, no browser engine

![xfathom_title.png](documentation/xfathom_title.png)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [XFathom-1.0.0-x64-setup.exe](binaries/XFathom-1.0.0-x64-setup.exe) | run the installer; it installs for the current user without admin rights and adds "X-Fathom" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [XFathom-1.0.0-x64-portable.zip](binaries/XFathom-1.0.0-x64-portable.zip) | unpack anywhere and start `xfathom.exe`. Settings and highscores are kept in `XFathom-Data` next to it as long as `portable.txt` is there. |
| Linux | [XFathom-1.0.0-linux-x86_64.tar.gz](binaries/XFathom-1.0.0-linux-x86_64.tar.gz) | `tar xzf XFathom-1.0.0-linux-x86_64.tar.gz` and start `XFathom-1.0.0-linux-x86_64/xfathom`. Needs glibc 2.38 or newer. |
| Linux | `XFathom-1.0.0-x86_64.flatpak` | `flatpak install --user XFathom-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.XFathom`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `XFathom-1.0.0-macos-arm64.zip` | unpack and move "X-Fathom" into Applications. The app is not notarized: open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Move | arrow keys or `W` `A` `S` `D` | the ship follows the pointer | left stick or D-pad |
| Fire (hold) | `Space`, `J` or `Y` | left button | `A` or right trigger |
| Satellite formation | `X`, `K` or `Shift` | right button or wheel | `X`, `Y` or shoulder buttons |
| Nova bomb | `C`, `L` or `B` | middle button | `B` or left trigger |
| Pause menu | `P` or `Esc` | | `Start` |
| Fullscreen / window | `F` | | |
| Sound on/off | `M` | | |

In the menus: up/down to choose, left/right to change a value, `Enter`/`Space`/fire to confirm, `Esc`/`Backspace` to go back, or simply point and click. The game starts in fullscreen; the choice of fullscreen or window is remembered. The main menu has a QUIT entry.

## The Game
Destroyed enemies give points and credits, and some leave crystals (250 points and credits each) or capsules. Enemy shots, collisions and the rock walls cost energy; the ship is lost when the energy bar is empty, and with it one level of weapon power. Every 50,000 points give an extra ship. At the end of every stage its boss appears; after it the boss bonus and a hunter bonus for the share of enemies destroyed are paid, and Ozzo opens his trading post.

| Stage | Location | Boss |
|:-:|:-|:-|
| 1 | Coral Shelf | CARCINUS - a giant crab walking along the floor: aimed fans from both claws, mines, a claw that shoots out, rings of fire from its eye |
| 2 | Wreck Graveyard | ABYSSAL ANGLER - its lure is the weak spot: homing orbs, a fan from the open jaws and a dash across the screen |
| 3 | Magma Vents | MAGMA SERPENT - a long body that winds through the screen; only the head can be hurt, the segments fire one after another |
| 4 | The Hive | HIVE MOTHER - shielded by a ring of guards, spiral fire, drones and a sweeping beam |
| 5 | Trench Gate | IRON LEVIATHAN - a war submarine; its reactor shows only when the jaw opens: plasma fans, seekers and triple laser lines |
| 6 | Crystal Caverns | PRISM COLOSSUS - shielded by orbiting prisms: shard spirals, laser fans and rings of shards |
| 7 | Frozen Rift | CRYO KRAKEN - ice shards rain from the ceiling and tentacles slam in from the top and bottom edge |
| 8 | Abyss Core | OMEGA HEART - behind shield generators: spirals, laser fans, rings with a gap, homing plasma and reinforcements from every side |

From stage 5 on, raptors attack from behind, divers drop in from above and below, swarms come from every edge and red arrows at the edge warn of them; girders, crystal pillars, ice blocks and pylons narrow the way.

![xfathom_trench.png](documentation/xfathom_trench.png)

## Capsules
| Capsule | Effect |
|:-:|:-|
| Crystal | 250 points and credits |
| Energy | repairs 35 energy |
| Power | one more level of weapon power (4 levels), afterwards 2,000 points |
| Nova | one more nova bomb (max. 5), afterwards 1,000 points |
| Satellite | one more satellite if the hull has room, afterwards 2,000 points |

## Ozzo's Trading Post
Choose an item with the arrow keys or the mouse and buy it with fire, `Enter` or a click. SATELLITE BAY opens the bay, LAUNCH starts the next stage.

| Item | Price | Effect |
|:-|-:|:-|
| Sprat | - | small, nimble scout: 90 energy, 1 satellite |
| Marlin | 8,000 | balanced fighter: 115 energy, 2 satellites, +8 % damage |
| Manta | 16,000 | heavy gunship: 145 energy, 2 satellites, +20 % damage, slower |
| Orca | 28,000 | the premium cruiser: 180 energy, 3 satellites, +32 % damage, big and slow |
| Pulse Cannon | 2,000 | rapid twin-barrel cannon, more barrels with every power level (the starting weapon) |
| Spread Cannon | 6,000 | a fan of shots that covers a wide area |
| Pulse Laser | 9,000 | fast beams that pierce several enemies in a row |
| Wave Gun | 7,500 | big energy orbs travelling on a sine wave |
| Weapon Power | 5,000 / 9,000 / 15,000 | raises the level of the main weapon (max. 4) |
| Satellite | 5,000 / 8,000 / 12,000 | armoured drone that fires along and blocks enemy shots; the hull decides how many fit |
| Missiles | 8,000 | two homing missiles, fired automatically |
| Depth Charges | 6,000 | sinking charges that explode with a large blast radius |
| Rear Gun | 3,000 | covers your back |
| Side Guns | 3,500 | fire straight up and down |
| Shield | 9,000 | absorbs 60 points of damage and recharges |
| Armour | 4,000 / 7,000 | +25 maximum energy per level |
| Turbo | 3,000 / 5,000 / 8,000 | more speed |
| Nova Bomb | 2,500 | destroys all shots on screen and damages every enemy (max. 5) |
| Repair | 1,500 | restores the energy of the current ship |
| Extra Ship | 12,000 | one more reserve ship (max. 9) |

In the satellite bay you drag the satellites with the mouse wherever you like around the ship, or pick one with fire/`Tab` and move it with the directions; satellites behind the ship fire backwards. In flight the formation key cycles through Escort, Front, Orbit, Trail, Rear guard and your own Custom formation.

![xfathom_shop.png](documentation/xfathom_shop.png)

## Options and Files
The options menu sets the music and sound effect volume, switches the voices, scanlines (off by default), screen shake and fullscreen. Settings and the top 10 highscores are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/xfathom/` (Flatpak: `~/.var/app/io.github.wagiminator.XFathom/data/wagiminator/xfathom/`) |
| Windows | `%APPDATA%\wagiminator\xfathom\` (portable version: `XFathom-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/xfathom/` |

`maxFps=60` in this file limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

The screen saver is held off everywhere except in the pause (gamepad input does not reset it).

## Hidden Cheat
Type `POSEIDON` (or press up, up, down, down, left, right, left, right, B, A on a gamepad). A jingle confirms it; the same input switches it off again. Your ship is invulnerable and the trading post is free, but the run counts as cheated: no boss and hunter bonus and no highscore. During the game `G` (or Select on a gamepad) ends the current stage.

![xfathom_leviathan.png](documentation/xfathom_leviathan.png)

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music | `<audio>` elements that cross-fade at the loop point | [miniaudio](https://miniaud.io/), two streams per track that cross-fade the same way |
| Effects and voices | Web Audio | miniaudio |
| Settings, highscores | localStorage | `settings.txt` in the user's data folder |

The canvas layer offers the current path, `save`/`restore`, transformations, global alpha, the composite operations the game uses (`lighter`, `source-atop`, `destination-in`), linear and radial gradients, repeating patterns for the rock walls, images with source rectangles and pixel-art scaling, text with alignment and baselines and `shadowBlur` glows behind text and pictures. Shapes that the browser clips to a path (the facets of the crystal pillars, the cracks in the ice) are painted into a layer and cut to the shape.

## Rendering
The game draws every frame on the CPU in its 1280×720 coordinates, but at the resolution of the screen or window, up to 2560×1440 (the browser version's limit); if drawing a frame takes most of the frame's time, the resolution goes down in steps. The pixel art stays crisp: it is scaled without smoothing, as in the browser. SDL uploads the picture as a texture, the graphics card scales it to the window or screen and lays the optional scanlines over it. The sprites are pixel art at half resolution (one sprite pixel = two screen pixels) and are drawn without smoothing. The main loop runs the game in fixed steps of one display frame (60, 120 or 144 Hz, measured at runtime as in the browser) and waits for vsync; if vsync is not available, a frame limiter takes over.

To keep the CPU time low, everything that does not change is prepared once:
- The far and middle parallax layers of a stage are loaded with their haze baked in; only the layers of the two stages used last are kept in memory.
- The rock walls are filled as repeating patterns, darkened towards the screen edge once.
- Every obstacle of the deep zone is drawn once into its own picture; only its lights move.
- Large pictures drawn at a fixed size (title, trading post, ending scenes) are scaled once and then copied 1:1.
- Texts are rendered once into small pictures and reused while they stay the same; glowing texts and pictures keep their blurred shadow.
- Glows are radial gradients per colour, created on first use.

Measured on one core of a small cloud machine: 3 to 5 ms per frame in normal play, up to 11 ms in the heaviest boss fights with all weapons, satellites and extras; on a desktop PC it is about half of that.

## Sound
The soundtrack is streamed from the MP3 files of the browser version; every track is opened twice and the two copies cross-fade at the loop point, as the browser does with two audio elements. Effects and voices are decoded once and kept in their original compact format. They pass a compressor that follows the measured curve of the browser's compressor with the game's settings, the music bypasses it. The menu sounds, pickups and a few others exist only as synthesizer code in the browser version; they were rendered once with that code into WAV files. The browser version's alternative synthesizer soundtrack is not part of the native version.

## Game Data
The `data` folder holds the original bitmaps (`spr`, `bg`), the music (`music`) and the effects and voices (`sfx`, taken out of `js/sfx.js`). Everything the browser version creates at runtime is exported once from it with `tools/export_assets.py` (headless Chromium): the shots drawn by code, smoke, the light ray, the vignette and the synthesizer effects. The fonts Orbitron and Rajdhani and the fallback font DejaVu Sans are cut down to the characters the game uses.

![xfathom_omega_heart.png](documentation/xfathom_omega_heart.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 419 | window, main loop with fixed steps, adaptive resolution, scaling, scanlines, fullscreen, frame limiter, cheat input, test mode |
| `src/canvas.h` `.cpp` | 730 | canvas-like 2D layer on Blend2D: paths, gradients, patterns, images, text with fallback font, glow shadows, picture and text caches |
| `src/core.h` | 73 | helpers: random numbers, interpolation, hash and noise functions, colour type |
| `src/gfx.h` `.cpp` | 772 | sprites, glows, the eight underwater themes, parallax layers, light rays, rock walls with decorations and smoking vents, particles and explosions |
| `src/world.h` `.cpp` | 1204 | stages, terrain, ship classes, player, weapons, satellites and formations, pickups, obstacles, warning arrows, the enemy and boss framework, drawing of the playfield |
| `src/sea.cpp` | 662 | stages 1-4: their enemies and attack patterns, Carcinus, the Abyssal Angler, the Magma Serpent and the Hive Mother |
| `src/deep.cpp` | 911 | stages 5-8: enemies from every side, obstacles, laser lines, the Iron Leviathan, the Prism Colossus, the Cryo Kraken and the Omega Heart |
| `src/ui.cpp` | 1093 | title, story, options, controls, highscores, trading post, satellite bay, HUD, pause, game over, victory, name entry |
| `src/ending.cpp` | 207 | the ending: scenes, the race to the surface, voices and credits |
| `src/audio.h` `.cpp` | 317 | music with cross-fading loops and jingles, effects, voices, compressor, volume levels |
| `src/input.h` `.cpp` | 209 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 72 | settings and highscores |
| `src/states.h`, `src/prof.h` | 52 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 101 | exports graphics, sounds and music from the browser version |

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
./build/xfathom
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
| `packaging/ci/linux.sh` | `dist/XFathom-<version>-linux-x86_64.tar.gz` and the Flatpak (skip it with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/XFathom-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\XFathom-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/XFathom-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all three on GitHub's machines and commits the packages into `binaries` (Actions → build → Run workflow → `PC_XFathom`).

## Test Mode
`xfathom --test --state play --level 0..7 --seconds 20 --fire --god --max --boss --every 4 --prof --shot frame.png` runs the game without a window in fixed 60 Hz steps (from the title, any menu, a stage, its boss, the trading post or the ending), holds fire, makes the ship invulnerable, gives the best ship, full power, satellites and all extras, draws only every n-th frame, saves the last frame and prints the time per frame. `--window` starts the normal game in a window instead of fullscreen.

![xfathom_ending.png](documentation/xfathom_ending.png)

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

SDL3 and Blend2D: zlib license. miniaudio: public domain / MIT No Attribution. Fonts: Orbitron and Rajdhani under the SIL Open Font License 1.1 (`data/fonts/OFL-*.txt`), DejaVu Sans under the Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
