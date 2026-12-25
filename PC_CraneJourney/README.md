# CRANE JOURNEY
CRANE JOURNEY is a calm cooperative flying game for Linux, Windows and macOS. Every autumn the common cranes of northern Europe fly south for the winter, and here two players lead the flock: from the lagoons of Rügen over the heath, Lac du Der, the Pyrenees and the lagoon of Gallocanta to the dehesa of Extremadura. Each player steers one of the two cranes at the head of the flock. Whoever leads gets tired, whoever follows rests in the leader's slipstream, so the two take turns at the front, as real cranes do. Rising warm air lifts them for free, rain clouds push them down, and wind turbines and power lines must be passed above or below. Lonely cranes waiting along the way join the flock when the two fly close or call them, best both at once. How many cranes will arrive in Spain? Like CRANE DANCE, NEST DUEL and MOOR MEADOW, CRANE JOURNEY was made for the PC from the start, in C++, with painted pictures and generated music.

- **The whole journey:** six legs of two to three minutes each. The flock flies on from leg to leg, and the journey is saved at every resting place.
- **One leg:** any of the six legs on its own, with a flock of eight.
- **Players:** two players on one keyboard or with two gamepads. One player flies with a partner crane that takes the lead when you tire, falls back when it tires itself, and joins your calls.
- **Taking turns at the front:** the green arc under each crane shows its strength. Leading tires a crane, flying close behind the leader rests it.
- **Rising warm air:** a golden shimmer over the land that lifts and rests a crane. The wind changes with the height, and high up it often blows from behind.
- **The six legs:** wind turbines on the heath, rain showers over Lac du Der, mountain slopes that lift (and sink) the air in the Pyrenees, a sunset over Gallocanta, holm oaks in Extremadura.
- **Calls:** lonely cranes join when you fly close or call them. A call in unison (both within half a second) carries twice as far.
- **Paces:** gentle (slow to tire, nobody turns back), steady (a bump frightens one crane away) and hardy (more turbines, power lines and storms). There is no way to fail: tired cranes fly on slowly.
- **Records:** the biggest flock that arrived in Extremadura, and the most cranes gathered on each leg, with the players' names.
- **Graphics:** drawn at the resolution of the screen, up to 2560×1440.

![cranejourney_title.jpg](documentation/cranejourney_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [CraneJourney-1.0.0-x64-setup.exe](binaries/CraneJourney-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Crane Journey" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [CraneJourney-1.0.0-x64-portable.zip](binaries/CraneJourney-1.0.0-x64-portable.zip) | Unpack anywhere and start `cranejourney.exe`. Settings, records and the saved journey are kept in `CraneJourney-Data` next to it as long as `portable.txt` is there. |
| Linux | [CraneJourney-1.0.0-linux-x86_64.tar.gz](binaries/CraneJourney-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf CraneJourney-1.0.0-linux-x86_64.tar.gz` and start `CraneJourney-1.0.0-linux-x86_64/cranejourney`. Needs glibc 2.38 or newer. |
| Linux | `CraneJourney-1.0.0-x86_64.flatpak` | Run `flatpak install --user CraneJourney-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.CraneJourney`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `CraneJourney-1.0.0-macos-arm64.zip` | Unpack and move "Crane Journey" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Crane 1 | Crane 2 | Gamepad |
|:-|:-|:-|:-|
| Climb / glide down | `W` / `S` | `↑` / `↓` | stick or D-pad up / down |
| Forward / back in the flock | `D` / `A` | `→` / `←` | stick or D-pad right / left |
| Call | `Space` (or `E`, `Q`) | `Enter` (or `Right Ctrl`, `Right Shift`, `0` on the number pad) | A, B, X, Y, LB or RB |
| Take off | `Space`, `Enter` or a click | | A |

With one player both sets of keys fly your crane. Two gamepads: one each; one gamepad with two players: the gamepad flies crane 2.

| Action | Keyboard | Gamepad |
|:-|:-|:-|
| Pause (fly on, how to fly, main menu) | `Esc` or `P` | Start |
| Menus | arrow keys or `W A S D`, `Enter` / `Space`, `Esc` back; the mouse works too | D-pad or stick, A, B back |
| Full screen / window | `F` or `F11` | |
| Sound off / on | `M` | |

## Flying
| | |
|:-|:-|
| Strength | Shown as the green arc under each crane and the bars in the corners. Leading costs strength, climbing and pressing forward cost a little more. Flying right behind the leader (up to about two crane lengths, not far above or below) is resting in the slipstream and brings it back. A crane without strength can only climb slowly; if the leader is tired, the whole flock slows down. |
| Taking turns | The crane further forward leads. To change, the resting one flies forward and the tired one falls back. The bottom bar says who is leading, who is resting and when to change. |
| Rising warm air | A golden shimmer with rising motes over sunny land (never over water). Inside it a crane rises without flapping and gets its strength back. |
| Wind | Shown at the top right for the leader's height: headwind slows the flock, tailwind speeds it up. On most legs the wind is better high up. |
| Rain clouds | They push a crane down, shake it and tire it, both in the cloud and in the rain beneath it. Fly over them. |
| Mountains | In the Pyrenees the slopes facing the flock lift the air close to them, behind a ridge it sinks. |
| Wind turbines, power lines | Pass above or below the blades and the wires. A bump costs strength; at the paces steady and hardy one crane of the flock turns back. |
| Lonely cranes | Standing on the ground or circling in the air, with a soft glow. They join when a crane flies within about a crane's length, or when one is called within reach: one crane's call carries about 280 pixels, a call in unison about 560. |
| Resting places | At the end of a leg the flock glides down and lands. The card shows the flock, who joined and how long the flight took. |

## The Legs
| Leg | Landscape | Special |
|:-|:-|:-|
| 1. Off from Rügen | lagoons, reeds, chalk cliffs at sunrise | a light tailwind, few obstacles: the place to learn taking turns |
| 2. Over the Heath | heath, pine woods, brick villages | much rising warm air, rows of wind turbines, power lines |
| 3. Lac du Der | the big lake in Champagne, poplars | rain showers, headwind low down |
| 4. The Pyrenees | snowy ridges | high mountains, cold air (tires a little more), strong headwind low, tailwind high |
| 5. Gallocanta | the lagoon on the high plateau at sunset | turbines and power lines on the plateau |
| 6. Extremadura | dehesa with holm oaks | much warm air, gentle; the flock lands in its winter quarters |

## Options and Files
| Option | Effect |
|:-|:-|
| MUSIC, SOUNDS | volume of the music and of the sounds (in steps of 10 %) |
| NAMES | the names of the two players (used in the records) |
| SHARPNESS | auto, 720p or 1440p: the resolution the game is drawn in |
| FULL SCREEN | switches between full screen and window (also `F`) |

Settings, records and the saved journey are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\cranejourney\` (portable version: `CraneJourney-Data` next to the program),
- Linux: `~/.local/share/wagiminator/cranejourney/` (Flatpak: `~/.var/app/io.github.wagiminator.CraneJourney/data/wagiminator/cranejourney/`),
- macOS: `~/Library/Application Support/wagiminator/cranejourney/`.

Other entries in `settings.txt`: `renderScale=0` (automatic, up to 2560×1440; 1 to 2 fixed), `maxFps=N` (frame limit), `fullscreen=false`.

![cranejourney_intro.jpg](documentation/cranejourney_intro.jpg)
![cranejourney_heath.jpg](documentation/cranejourney_heath.jpg)
![cranejourney_pyrenees.jpg](documentation/cranejourney_pyrenees.jpg)
![cranejourney_gallocanta.jpg](documentation/cranejourney_gallocanta.jpg)
![cranejourney_rest.jpg](documentation/cranejourney_rest.jpg)
![cranejourney_arrival.jpg](documentation/cranejourney_arrival.jpg)

# How it Works
## Architecture
CRANE JOURNEY uses the framework of CRANE DANCE, NEST DUEL and MOOR MEADOW: SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `setup`, `play`, `arrival`, `options`, `howto`, `records`, `names`); the game runs in fixed steps of 1/60 s.

`flight.cpp` holds the way and the flight. Each leg is made from a seed: the profile of the ground (gentle noise, lakes and lagoons, the ridges of the Pyrenees), then rising warm air, wind turbines in small rows, power lines, rain clouds, lonely cranes and the trees and houses along the way. The two lead cranes move on the screen while the camera follows the flock at the speed of its leader (135 pixels per second plus the wind at the leader's height). The flock flies in the places of a V behind the leader: one arm a little higher and smaller (further away), the other lower and larger, each crane pulled to its place by a spring, its wing beat slightly after the one in front. The same file has the partner crane of the one-player game (it chooses a height above obstacles and in rising air, takes turns at the front and joins calls), which also flies both cranes in the test mode.

## Pictures
The crane, the six panoramas, the title and arrival paintings, the clouds, the trees and houses and the ground texture were made with [Higgsfield](https://higgsfield.ai/) (image model Nano Banana 3). The crane was first painted gliding, and with that picture as reference it was painted again with the wings up, a little down, half down and fully down, landing and standing. The bushy tuft of feathers that real cranes carry over the tail was painted away in all flying pictures, because the image model drew it in some wing positions and not in others, so it came and went with the wing beat. `tools/prepare_art.py` crops and scales the sprites, stores the panoramas as 5760×1440 JPEGs (4:1) and the paintings as 2560×1440. `tools/align_fly.py` lays the five flying pictures on top of each other by the red crown and the tip of the beak, so that the head stays still while the wings beat.

## Rendering
Layers from back to front: the panorama of the leg (screen-high, moving across its whole width during the leg), far clouds, two layers of hills in the haze colour of the leg, the shimmer of rising warm air, the ground (the painted grass texture as a repeating pattern under the profile, with snow and rock high on the mountains and lakes that mirror the colour of the sky), trees and houses, power lines and turbines, the lonely cranes, the flock, rain clouds and their rain, then markers, the bars and messages. Trees, houses, clouds and cranes take on the light of the leg (golden at sunrise, red at sunset). A flying crane is drawn from five pictures (wings up, level, a little down, half down, down) shown one after the other along the wing beat, down and back up again; only around each change of picture the next one is blended in briefly (a longer blend would show two pairs of wings at once). Gliding holds the level picture. The crane is turned slightly when climbing or diving; all pictures are prepared at the resolution of the screen.

Measured in the test mode on a two-core cloud machine: about 1.5–2.5 ms per frame at 1280×720 and about 9 ms at 2560×1440. If drawing takes more than 70 % of the frame time, the resolution goes down in quarter steps.

## Music and Sounds
The eight songs were generated with ElevenLabs Music (through Higgsfield): a title song, one song for each leg (from a Nordic morning over a French lake and the Pyrenees to Spanish guitar on the last legs) and a short piece for the arrival. The wind high up was generated with the same model as a "field recording", the rain and the birds of the dehesa come from MOOR MEADOW, the crane calls (single calls, the unison call, the duet and the whole flock) from CRANE DANCE. `tools/prepare_audio.py` cuts the songs before their fade-out and evens out the loudness, and blends the end of the wind into its start so that it loops without a seam. All other sounds are synthesized by `tools/make_sfx.py`: bells when a crane joins, a thump and fluttering for a bump, an airy rising chime in warm air, a soft whoosh when the lead changes, distant thunder under rain clouds, fluttering wings at landing.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `main.cpp` | 400 | window, main loop, resolution, full screen, test mode |
| `flight.cpp` | 409 | the legs, making the way, flying, the flock, obstacles, calls, the partner crane, saving the journey |
| `play.cpp` | 861 | the picture of the way, steering, take-off and landing, bars, leg card, pause, the arrival |
| `screens.cpp` | 452 | title, setting off, options, how to fly, records, names; menus and text helpers |
| `gfx.cpp` | 284 | paintings, panoramas, sprites (tinted, turned), the flying crane, effects |
| `audio.cpp/.h` | 322 | songs, effects and looping wind and rain with miniaudio |
| `canvas.cpp/.h` | 767 | the canvas layer over Blend2D |
| `input.cpp/.h` | 261 | keyboard, mouse, gamepads |
| `game.h`, `core.h`, `states.h`, `store.*`, `prof.h` | 356 | shared data, helpers, states, settings |

Tools: `prepare_art.py` (pictures), `align_fly.py` (the flying crane), `prepare_audio.py` (songs and wind), `make_sfx.py` (sound effects).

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
./build/cranejourney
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
| `packaging/ci/linux.sh` | `dist/CraneJourney-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/CraneJourney-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\CraneJourney-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/CraneJourney-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_CraneJourney`.

## Test Mode
`cranejourney --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
cranejourney --test --state play --leg 4 --auto --skip 60 --seconds 3 --shot pyrenees.png
cranejourney --test --state play --journey --auto --seconds 1150 --every 120
cranejourney --test --state play --leg 2 --press Space@0.8 --press KeyW@5 --hold-keys 2 --seconds 8
cranejourney --test --state arrival --seconds 3 --scale 2 --prof
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `setup`, `play`, `arrival`, `options`, `howto`, `records`, `names`) |
| `--leg N` | one leg (1 to 6); with `--journey` the whole journey from that leg on |
| `--players N`, `--pace N` | one or two players; pace 0 gentle, 1 steady, 2 hardy |
| `--auto` | both cranes fly by themselves (take off, fly, land, go on) |
| `--skip S` | fly S seconds before the pictures start |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--seed N`, `--scale K`, `--every N` | fixed random numbers, draw at K times 1280×720, draw only every n-th frame |
| `--series S PREFIX`, `--shot frame.png` | save a picture every S seconds, where to save the last frame |
| `--prof` | time per frame of the marked drawing sections |

With the environment variable `CJ_AUDIO_WAV=file.wav` the test run records its sound into a file; `CJ_FPS=1` (normal run) prints the drawing time and resolution. `--window` starts the normal game in a window instead of full screen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Cormorant Garamond and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-CormorantGaramond.txt`, `data/fonts/OFL-Nunito.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Pictures generated with Higgsfield (Nano Banana 3), music and the wind generated with ElevenLabs Music through Higgsfield.
