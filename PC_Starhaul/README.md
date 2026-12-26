# STARHAUL
STARHAUL is a 3D space trading and combat game for Linux, Windows and macOS in the spirit of the 8-bit classic *Elite*. You start with a used ship, a pulse laser and 100 credits. Buy low, sell high, hunt pirates, avoid the police and make a name for yourself among the stars. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/starhaul/) in C++: the rules were ported line by line, the 3D view has a renderer of its own with the shaders of the original.

- **The universe:** 8 galaxies with 256 star systems each. Every system has its own planet, economy, government, inhabitants and market.
- **3D worlds:** planets with clouds, city lights or glowing lava, rings and moons, a star, a sky with nebulae and a rotating station.
- **Trading:** 17 commodities. Prices and stock depend on the economy and change on every visit. Three of them are illegal.
- **Seven ships to buy**, from the Wren Courier to the Seraph Explorer, with trade-in of your old one.
- **Equipment:** pulse, beam, military and mining lasers for front and rear, homing missiles, E.C.M., a larger cargo bay, fuel scoops, an escape pod, an energy bomb, a docking computer and more.
- **Others out there:** pirates, traders, police, bounty hunters and an alien race. As a beginner you meet pirates one at a time and without missiles; they come more often and in larger groups as your rating grows and your ship gets better.
- **Flight:** docking by hand into the spinning slot or by computer, a jump drive inside the system, hyperspace with the occasional misjump.
- **Career:** a combat rating from *Harmless* to *LEGEND*, a legal status with fines and bounties, automatic saving when you dock and one backup save.
- **Music:** 45 minutes of orchestral music in eleven pieces that follow the flight, played live by a built-in orchestra. The music of the stations and of the open space takes more than 15 minutes each until it repeats.
- Keyboard, mouse or gamepad.
- Lean native program: no browser engine; the rules of a flight take less than 0.1 ms per frame, menus and HUD about 2 ms at 1280×720.

![starhaul_title.jpg](documentation/starhaul_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [Starhaul-1.0.0-x64-setup.exe](binaries/Starhaul-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Starhaul" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [Starhaul-1.0.0-x64-portable.zip](binaries/Starhaul-1.0.0-x64-portable.zip) | Unpack anywhere and start `starhaul.exe`. Settings, the career and highscores are kept in `Starhaul-Data` next to it as long as `portable.txt` is there. |
| Linux | [Starhaul-1.0.0-linux-x86_64.tar.gz](binaries/Starhaul-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf Starhaul-1.0.0-linux-x86_64.tar.gz` and start `Starhaul-1.0.0-linux-x86_64/starhaul`. Needs glibc 2.38 or newer. |
| Linux | `Starhaul-1.0.0-x86_64.flatpak` | Run `flatpak install --user Starhaul-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.Starhaul`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `Starhaul-1.0.0-macos-arm64.zip` | Unpack and move "Starhaul" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

Starhaul needs a graphics card with OpenGL 3.3 (or OpenGL ES 3.0), which nearly every PC since about 2010 has.

# How to Play
## Controls
| Action | Keyboard | Mouse | Gamepad |
|:-|:-|:-|:-|
| Dive, climb | `W` / `↑`, `S` / `↓` | move up or down | left stick |
| Roll | `A` / `←`, `D` / `→` | move left or right | left stick |
| Yaw | `Q`, `E` | | right stick |
| Faster, slower | `Shift`, `X` | wheel | `RT`, `LT` |
| Fire laser | `Space` | left button | `A` |
| Lock a target | `T` | middle button | `X` |
| Launch missile | `M` | right button | `B` |
| E.C.M. (destroys missiles) | `Z` | | `LB` |
| Jump drive (inside the system) | `J` | | `Y` |
| Star map | `Tab` | | `Back` |
| Hyperspace | `H` | | D-pad up |
| Galactic hyperdrive | `G` | | |
| Docking computer | `L` | | D-pad down |
| Energy bomb | `B` | | D-pad left |
| Escape pod | `Delete` | | |
| Front, rear, left, right view | `1` to `4` | | D-pad right: rear |
| Chase camera | `5` or `C` | | `RB` |
| Pause menu (open and close) | `Esc` or `P` | | `Start` |
| Fullscreen / window | `F` or `F11` | | |
| Sound on/off | `N` | | |
| Frame rate display | `V` | | |

At the station:
- `Q` / `E`, `Tab`, `1` to `7`, the shoulder buttons or a click switch the page.
- On the market, right buys and left sells. Hold `Shift` for ten at once.
- On the star map, type a name to find a system. `Z` or the wheel zooms.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

## Tips
- Agricultural worlds sell food and textiles cheaply, industrial worlds sell machinery and computers. Carry the one to the other.
- **Hyperspace:** open the star map, choose a system inside the green circle, close the map and press `H`.
- **Jump drive:** it only works far away from ships, station, planet and star. Fly away from the station first.
- **Docking by hand:** the slot is on the side of the station that faces away from the planet. Line up with it, roll with the station and fly in slowly.
- A docking computer costs 1500 credits and does all that for you.
- Fuel scoops collect canisters, and fuel if you fly close to a star. Watch the cabin temperature (CT).
- A mining laser breaks asteroids into boulders, and boulders into minerals, sometimes gems.
- Shooting at traders or the police makes you a fugitive. Small offences are paid off when you dock.

![starhaul_chase.jpg](documentation/starhaul_chase.jpg)

![starhaul_rings.jpg](documentation/starhaul_rings.jpg)

![starhaul_station.jpg](documentation/starhaul_station.jpg)

![starhaul_fight.jpg](documentation/starhaul_fight.jpg)

![starhaul_boom.jpg](documentation/starhaul_boom.jpg)

![starhaul_alien.jpg](documentation/starhaul_alien.jpg)

![starhaul_seraph.jpg](documentation/starhaul_seraph.jpg)

![starhaul_jump.jpg](documentation/starhaul_jump.jpg)

![starhaul_dock.jpg](documentation/starhaul_dock.jpg)

## Station and Menus
Your career is saved whenever you dock and before you launch. On the COMMANDER page you can keep a backup save as well.

![starhaul_market.jpg](documentation/starhaul_market.jpg)

![starhaul_outfitting.jpg](documentation/starhaul_outfitting.jpg)

![starhaul_shipyard.jpg](documentation/starhaul_shipyard.jpg)

![starhaul_map.jpg](documentation/starhaul_map.jpg)

![starhaul_system.jpg](documentation/starhaul_system.jpg)

The options set the volumes, the direction of the pitch, the graphics and the fullscreen mode. They can be changed in the pause menu, too.

| Graphics | 3D view | For |
|:-|:-|:-|
| FAST | up to 1.1 megapixels, no glow, simpler planets | slow graphics chips |
| NICE | up to 2.6 megapixels, glow, smoothed edges | the default |
| ULTRA | up to 8.3 megapixels (4K), glow, 4× multisampling | fast graphics cards |

With FAST and NICE the 3D view gets coarser by itself when the graphics card cannot keep up, and finer again when it can.

![starhaul_pause.jpg](documentation/starhaul_pause.jpg)

![starhaul_controls.jpg](documentation/starhaul_controls.jpg)

## Files
Settings, the career and highscores are stored in `settings.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/starhaul/` (Flatpak: `~/.var/app/io.github.wagiminator.Starhaul/data/wagiminator/starhaul/`) |
| Windows | `%APPDATA%\wagiminator\starhaul\` (portable version: `Starhaul-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/starhaul/` |

`maxFps=60` in `settings.txt` limits the frame rate on fast displays.

# How it Works
## Architecture
| Part | Browser version | Native version |
|:-|:-|:-|
| 3D view | [three.js](https://threejs.org/) on WebGL | a small renderer on OpenGL 3.3 or OpenGL ES 3.0 (`world.cpp`, `shaders.h`) |
| Menus and HUD | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`) |
| Models and pictures | packed in scripts | the same data as files; WebP is decoded with [simplewebp](https://github.com/MikuAuahDark/simplewebp) |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Sound effects | Web Audio | the same graphs of oscillators, filters and reverb (`webaudio.cpp`), played with [miniaudio](https://miniaud.io/) |
| Music | audio elements with recordings | an orchestra that plays scores with recorded notes of real instruments (`music/orchestra.cpp`) |
| Settings, career, highscores | localStorage | `settings.txt` in the user's data folder |

## Rules
The rules calculate in double precision, like JavaScript, with the vector and quaternion formulas of three.js. They ask for random numbers in the same order as the browser version. Drawing has random numbers of its own.

That makes it possible to compare both games: the original code runs in Node.js with the same random numbers. Compared were
- all 2048 star systems with their descriptions, looks and markets,
- 32 flights of up to seven minutes with fights, police, aliens, misjumps, hyperspace and docking.

In 26 flights every position, energy and bounty was the same to the last printed digit, once per second. In the other six, rounding errors in the last bits showed up after two to five minutes of fighting.

## Rendering
- Distances reach from one metre to the star, so the depth buffer is logarithmic. Everything is placed relative to the camera before it goes to the graphics card.
- One shader draws a planet: ground with relief, sea, clouds and their shadows, city lights, lava, haze and the shadow of the rings. The clouds and city lights of a system are painted by threads in the background when you arrive.
- With NICE and ULTRA the scene is drawn in linear light. What is brighter than white glows, and one last pass maps everything to the screen.
- All lights of a ship are one object, moved by the graphics card. So are the sparks of an explosion and the dust that shows the speed.
- A paused flight is drawn once and kept.
- Menus and HUD are drawn on the processor into a transparent picture of up to 2560×1440. Only the parts that have changed go to the graphics card.

Compared with the browser version in Chrome, planets, ships and menus differ by one to two of 256 brightness steps on average.

## Sound
Every effect is built from the same nodes as in the browser. Measured against Chrome, the loudness agrees within 0.3 dB, except for one short noise burst with 0.9 dB.

The music is not a set of recordings. The game contains the scores of eleven pieces as text (`data/music/*.orc`, about 300 KB, 40 KB compressed) and one bank with 200 seconds of single notes of real instruments (`data/banks`, 1.4 MB). An orchestra of 35 instruments with dynamics, crescendos and the reverberation of a concert hall plays the scores while the game runs. That takes one to two percent of one processor core and 18 MB of memory.

| Piece | When | Length |
|:-|:-|-:|
| The Long Road | title and menus | 1:09 |
| Quiet Harbour | station, ten parts | 17:32 |
| Between the Stars | open space, nine parts | 15:38 |
| Docking Waltz | approach to the station | 3:48 |
| Contact, Shadows on the Scanner | an enemy closes in | 0:53, 0:57 |
| Broadside, Dogfight, Last Shield | battle | 0:54, 0:50, 0:59 |
| Xyrrid | aliens | 0:54 |
| The Road Goes On Without You | game over, played once | 0:43 |

All pieces but the last loop without a gap. The music player follows the flight. A flight that a fight interrupts goes on afterwards where it stopped. Every visit to a station and every new flight begins with the next part of its piece, and the game remembers the place, so that all parts are heard.

## Changes to the Browser Version
- **Start:** no start picture; the game starts in the main menu with its music. The main menu has a QUIT entry.
- **Screen saver:** held off everywhere except in the pause menu and the screens opened from it.
- **Files:** settings, career and highscores are a file instead of localStorage.
- **Music:** newly written scores, played live, instead of 22 recordings with 43 MB.

![starhaul_icon.png](documentation/starhaul_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 589 | window, main loop, sizes and adaptive resolution, pointer, screen saver, station and flight, test mode (`main.js`) |
| `src/world.h` `.cpp` | 865 | star systems, effects and the renderer (`world.js`, `post.js`) |
| `src/shaders.h` | 313 | the shaders |
| `src/glx.h` `.cpp` | 433 | loads OpenGL; shaders, textures, meshes and render targets |
| `src/planet.h` `.cpp` | 250 | WebP, clouds and city lights, the turning planet of the menus (`planet.js`, `planetworker.wjs`) |
| `src/flight.h` `.cpp` | 1075 | the flight: controls, ships and their behaviour, weapons, docking, encounters (`flight.js`) |
| `src/ships.h` `.cpp`, `src/tables_ships.inc` | 287 | ships, equipment and models (`ships.js`) |
| `src/galaxy.h` `.cpp`, `src/tables_galaxy.inc` | 198 | the galaxies and markets (`galaxy.js`) |
| `src/state.h` `.cpp` | 255 | commander, trading, saving, highscores (`state.js`) |
| `src/hud.h` `.cpp` | 198 | the cockpit display (`hud.js`) |
| `src/ui.h` `.cpp`, `src/states.h` | 851 | all screens (`ui.js`) |
| `src/audio.h` `.cpp` | 388 | music player, engine hum, effects (`audio.js`) |
| `src/music/` | 336 | the orchestra: scores, instruments, concert hall |
| `src/webaudio.h` `.cpp` | 543 | audio graph with the behaviour of Web Audio |
| `src/canvas.h` `.cpp` | 863 | canvas-like 2D layer on Blend2D |
| `src/input.h` `.cpp` | 199 | keyboard, mouse and gamepad with the browser's key names |
| `src/math3.h` | 146 | vectors, quaternions and colours with the formulas of three.js |
| `src/store.h` `.cpp`, `src/core.h`, `src/prof.h` | 142 | settings, helpers, section timer |
| `tools/export_assets.mjs` | 32 | takes models and pictures from the browser version |

Folders in `sources`:
- `data`: models, planets, skies, scores, the samples of the orchestra, fonts, licences
- `third_party`: miniaudio, simplewebp, stb_vorbis
- `packaging/icons`: icon as SVG, framed with `frame.py`
- `packaging/windows`: installer script, resources
- `packaging/flatpak`: manifest, desktop entry, AppStream metadata, build script
- `packaging/macos`: Info.plist
- `packaging/ci`: build scripts for the packages

# Building
## Program
You need [CMake](https://cmake.org/) 3.16 or newer, a C++17 compiler and git. SDL3 and Blend2D are used if CMake finds them; otherwise they are downloaded from GitHub and built along. miniaudio, simplewebp and stb_vorbis are included.

**Linux** (Debian/Ubuntu; other distributions have packages with similar names):
```
sudo apt install build-essential cmake ninja-build git pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev
cd sources
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/starhaul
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
| `packaging/ci/linux.sh` | `dist/Starhaul-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/Starhaul-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\Starhaul-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/Starhaul-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_Starhaul`.

## Test Mode
`starhaul --test` runs the game in fixed steps of 1/60 s, saves the last frame and prints the times. It can start any screen or situation.

Examples:
```
starhaul --test --system 0,87 --launch --orbit 3.4,120,0.45 --seconds 2 --shot planet.png
starhaul --test --arrive --fit --ship vanguard --spawn pirates,3,2000@1 --autopilot --seconds 20 --series 1 fight_
starhaul --test --headless --arrive --autopilot --fit --seed 5 --seconds 300 --log
```

| Option | Effect |
|:-|:-|
| `--state S`, `--back flight` | screen to start from (`title`, `options`, `controls`, `highscores`, `newcareer`, `nameentry`, `gameover`) |
| `--career`, `--tab N`, `--row N` | a new commander at the station; the page and the line |
| `--system G,I` | galaxy and star system |
| `--ship ID`, `--fit`, `--missiles N`, `--kills N`, `--legal N`, `--cheat` | the ship, all equipment, and more about the commander |
| `--launch`, `--arrive`, `--misjump` | starts at the station, out of hyperspace, or with the aliens |
| `--view N`, `--orbit D,A,H`, `--near D,A,H` | the view; looks at the planet or at the station from this distance, angle and height |
| `--spawn KIND,N,DISTANCE@sec` | `pirates`, `traders`, `police`, `hunters`, `rocks`, `aliens` or `ship:ID` ahead |
| `--boom SIZE@sec`, `--jump G,I@sec`, `--dock sec` | an explosion, hyperspace, the docking computer |
| `--autopilot` | a simple pilot that hunts hostile ships |
| `--pause`, `--map` | opens the pause menu or the star map |
| `--press KEY@sec`, `--click X,Y@sec`, `--move X,Y@sec` | input at that time |
| `--size WxH`, `--quality 0-2` | window size; FAST, NICE or ULTRA |
| `--seconds N`, `--step S`, `--series SEC PREFIX`, `--shot FILE` | length of the run, step, pictures |
| `--headless`, `--log`, `--seed N`, `--galaxies FILE` | rules only; the state every second; random numbers that can be repeated; all star systems as text |
| `--song MOOD`, `--sfx NAME@sec,...` | plays music or effects |
| `--prof` | the time of the parts of a frame |

Environment variables:
- `SH_AUDIO_WAV=file.wav` records the sound of the test run into a file.
- `SH_FPS=1` logs the frame rate, the times and the resolution in the normal game.
- `SH_GLES=1` uses OpenGL ES.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- simplewebp: BSD 3-Clause license, three.js (formulas and parts of the shaders): MIT license, see `data/LICENSES.txt`.
- Fonts Orbitron and Rajdhani: SIL Open Font License 1.1; symbols from DejaVu Sans: Bitstream Vera license (`data/fonts`).
- Samples of the orchestra: [Versilian Studios Chamber Orchestra 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), CC0; choir and celesta were made for this orchestra.
- The music, the ship designs and all names are original.
