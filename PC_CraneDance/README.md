# CRANE DANCE
CRANE DANCE is a calm rhythm game for two, for Linux, Windows and macOS. Two cranes dance their courtship dance on a misty moor: they leap, bow, spread their wings and call – in time with quiet, atmospheric music. Dance together and fill the harmony until the cranes call in unison, meet in a dance-off, or play Echo, the memory duel, where every turn adds one more step to the chain. Unlike the other games in this collection, CRANE DANCE is not a port of a browser game: it was made for the PC from the start, in C++, with painted pictures, generated music and recorded crane calls.

- Three ways to play:
  - **Dance together** (one or two players): both cranes dance the same steps; steps danced together fill the harmony, and a full harmony makes the cranes call in unison. With one player, the Old Crane dances along.
  - **Dance-off** (two players): two bars for one crane, then the same two bars for the other. Who dances finer?
  - **Echo** (one or two players): dance the whole chain from memory, one step per beat, and add a step of your own. A wrong or late step gives the other crane a feather; three feathers win. Alone you play against the Old Crane, who gets a little forgetful with long chains.
- Four steps, each on its own key or button: leap, bow, wings and call.
- Five stages, each with its own painting, song and weather: Morning Mist (a moor at dawn), Reed Lake (a lake in the late morning), Autumn Fields (harvested fields in October), Golden Hour (a wet meadow at sunset) and Moonlight (a frosty marsh at night).
- Three levels: Gentle (few steps, generous timing), Graceful (a step on most beats) and Lively (more steps, some between the beats). The steps are the same every time, so a dance can be learned.
- Painted cranes in twelve poses with soft cross-fades and real jumps; the light of each stage falls on the birds.
- Calm music for every stage and the title, the beat of every song measured in advance.
- Crane calls that sound like cranes, wing beats and soft chimes for every step danced in time.
- Made for relaxed evenings: large, clear text, no time pressure in the menus, a pause at any moment (also when the window loses the focus) with a gentle count-in back into the music, adjustable step speed and timing.
- Records: the best duets of every stage, the dance-offs won by each pair of names, the longest echo chain.
- Players' names, typed or picked with the gamepad.
- Keyboard (both players on one keyboard), mouse in the menus, up to two gamepads.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440.

![cranedance_title.jpg](documentation/cranedance_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [CraneDance-1.0.0-x64-setup.exe](binaries/CraneDance-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Crane Dance" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [CraneDance-1.0.0-x64-portable.zip](binaries/CraneDance-1.0.0-x64-portable.zip) | Unpack anywhere and start `cranedance.exe`. Settings and records are kept in `CraneDance-Data` next to it as long as `portable.txt` is there. |
| Linux | [CraneDance-1.0.0-linux-x86_64.tar.gz](binaries/CraneDance-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf CraneDance-1.0.0-linux-x86_64.tar.gz` and start `CraneDance-1.0.0-linux-x86_64/cranedance`. Needs glibc 2.38 or newer. |
| Linux | `CraneDance-1.0.0-x86_64.flatpak` | Run `flatpak install --user CraneDance-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.CraneDance`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `CraneDance-1.0.0-macos-arm64.zip` | Unpack and move "Crane Dance" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Step | Player 1 | Player 2 | Gamepad |
|:-|:-|:-|:-|
| Leap | `W` | `↑` (or `I`, `8` on the number pad) | Y, D-pad up, stick up |
| Bow | `S` | `↓` (or `K`, `2`) | A, D-pad down, stick down |
| Wings | `A` | `←` (or `J`, `4`) | X, D-pad left, stick left |
| Call | `D` | `→` (or `L`, `6`) | B, D-pad right, stick right |

With two gamepads, the first one belongs to player 1 and the second to player 2. A single gamepad belongs to player 2, so that player 1 can dance on the keyboard next to it. In a one-player game every key and gamepad dances for player 1.

| Action | Keyboard | Gamepad |
|:-|:-|:-|
| Menus | arrow keys or `W A S D`, `Enter` / `Space`, `Esc` back; the mouse works too | D-pad or stick, A, B back |
| Pause | `Esc` or `P` | Start |
| Full screen / window | `F` or `F11` | |
| Sound off / on | `M` | |

## Dancing
The steps glide in from the left (player 1) and from the right (player 2) towards the two rings in the middle of the sky. Dance each step when it reaches the ring: the closer to the beat, the better.

| Rating | Gentle | Graceful / Lively | Points |
|:-|:-|:-|:-|
| Perfect | within 85 ms | within 70 ms | 100 + 2 per step in a row (up to 30) |
| Good | within 190 ms | within 150 / 130 ms | 50 + 1 per step in a row (up to 30) |
| Missed or wrong step | | | 0, the row starts again |

A missed step makes the crane stumble for a moment; a wrong step is danced as pressed and counts as missed. Steps pressed between the notes are danced, but not counted, so you can dance freely in the pauses.

The faint lines on the tracks are the beats of the music; the rings pulse with the beat. The dance begins with a bow, the first step comes on the first downbeat after three seconds.

## Dance Together
Both cranes dance the same steps. Each step that both have danced moves the harmony meter under the points: both perfect +6, both in time +4, one in time +1, both missed −4. When the meter is full, the cranes call in unison, hearts rise and the pair earns 250 points each. At the end the pair gets up to three feathers for its accuracy (60, 80 and 93 %), and the best five duets of each stage go into the records, under the names of the two dancers. Alone, you dance with the Old Crane; it dances nearly without mistakes, its points do not count, and the pair score is twice yours.

## Dance-Off
The song is cut into turns of two bars: the first crane dances two bars, then the second crane dances the same two bars. The track of the crane whose turn it is lights up ("your turn"), and a soft chime marks the change. The higher score wins; the records keep the dance-offs won by each pair of names.

## Echo
The first crane begins with one step. The other crane repeats it and adds one, the first crane repeats both and adds a third, and so on – one step on every beat, after a count-in of three beats ("3 2 1"). The slots in the sky show how many steps the chain has; a dashed slot with "+" is the new step. With MEMORY "From memory" the chain stays hidden; "With hints" shows it faintly. Steps danced too early for the next beat are not counted.

A wrong step or a beat without a step ends the chain: the other crane gets a feather, and the one who slipped starts a new chain. Three feathers win. The song repeats as long as the echo lasts; a turn never spans the end of the song. Alone you play against the Old Crane: sure with short chains, then a little forgetful (from five steps on, each step it repeats has a 3 % higher chance to be wrong).

## The Stages
| Stage | Place | Song | Tempo |
|:-|:-|:-|:-|
| Morning Mist | a moor at dawn, mist over the water, birches | harp, kalimba, felt piano | 76 BPM |
| Reed Lake | a lake with reeds and water lilies in the late morning | acoustic guitar, marimba | 84 BPM |
| Autumn Fields | harvested fields in October, falling leaves | Celtic harp, fiddle, bodhrán | 90 BPM |
| Golden Hour | a wet meadow at sunset, fireflies | electric piano, strings, flute | 96 BPM |
| Moonlight | a frosty marsh under the full moon, snow, twinkling stars | music box, celesta, bells | 80 BPM |

| Level | Steps per bar | Song of about two minutes |
|:-|:-|:-|
| Gentle | one to three, mostly on beats 1 and 3, a breath every eight bars | 66–80 steps |
| Graceful | three or four, a breath every eight bars | 95–135 steps |
| Lively | up to five, some on the off-beat where the music has one | 147–190 steps |

## Options and Files
| Option | Effect |
|:-|:-|
| MUSIC, SOUNDS | volume of the music and of the effects and crane calls (in steps of 10 %) |
| STEP SPEED | slow (2.6 s from the edge to the ring), normal (2.0 s), fast (1.55 s) |
| TIMING | −200 to +200 ms: if your steps feel late although you dance on the beat, raise it (a slow sound system or TV); if they feel early, lower it |
| NAMES | the names of the two dancers (used in the game and in the records) |
| SHARPNESS | auto, 720p or 1440p: the resolution the game is drawn in |
| FULL SCREEN | switches between full screen and window (also `F`) |

Settings and records are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\cranedance\` (portable version: `CraneDance-Data` next to the program),
- Linux: `~/.local/share/wagiminator/cranedance/` (Flatpak: `~/.var/app/io.github.wagiminator.CraneDance/data/wagiminator/cranedance/`),
- macOS: `~/Library/Application Support/wagiminator/cranedance/`.

Other entries in `settings.txt`: `renderScale=0` (automatic, up to 2560×1440; 1 to 2 fixed), `maxFps=N` (frame limit), `fullscreen=false`.

![cranedance_morningmist.jpg](documentation/cranedance_morningmist.jpg)
![cranedance_autumnfields.jpg](documentation/cranedance_autumnfields.jpg)
![cranedance_goldenhour.jpg](documentation/cranedance_goldenhour.jpg)
![cranedance_moonlight.jpg](documentation/cranedance_moonlight.jpg)
![cranedance_results.jpg](documentation/cranedance_results.jpg)

# How it Works
## Architecture
The game uses the framework of the other native games in this collection: SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D (paths, gradients, text with fallback fonts, save/restore). The screens are states of a small state machine (`title`, `setup`, `dance`, `echo`, `results`, `options`, `howto`, `records`, `names`); the simulation runs in fixed steps of 1/60 s.

## Pictures
The cranes and the paintings were made with [Higgsfield](https://higgsfield.ai/) (image model Nano Banana 3): first one standing crane on a transparent background, then eleven more poses with that crane as reference picture, so that all poses show the same bird in the same style – idle, listening, half and deep bow, crouch, leap, half and full wing display, the unison call and a stumble. `tools/prepare_art.py` crops them, finds the point between the feet as anchor and writes them at 40 % (about 760 pixels high). The cranes flying over the title meadow come from CRANE JOURNEY: five pictures of one flying crane (wings up, level, a little down, half down, down). `tools/align_fly.py` turns, scales and moves them so that the red crown and the tip of the beak lie on those of the level picture and only the wings beat; all share their anchor at the crown. They are shown one after the other along the wing beat, down and back up again, and only around each change of picture the next one is blended in briefly (a longer blend would show two pairs of wings at once). The six paintings (five stages and the title) were generated at 5440×3060 and stored as 2560×1440 JPEGs.

## Rendering
The game is drawn at the resolution of the screen, up to 2560×1440. Large pictures are scaled once to the size of the screen and then only copied at whole pixels: the paintings (4 % larger than the screen, drifting very slowly), two bands of mist made from value noise, and every crane pose – mirrored for the second crane and tinted with the light of the stage (rosy at dawn, golden at sunset, blue in the moonlight). A pose change fades the new pose in over the old one in 60 ms; a leap lifts the bird along an eased curve and shrinks its shadow. Snow, leaves, fireflies, pollen, sparkles, feathers and hearts are drawn as vector shapes.

Measured in the test mode on a two-core cloud machine: about 1.3 ms per frame and 70 MB of memory at 1280×720, about 4 ms and 135 MB at 2560×1440. If drawing takes more than 70 % of the frame time, the resolution goes down in quarter steps.

## Music and Timing
The six songs were generated with ElevenLabs Music (through Higgsfield), each with a fixed tempo between 72 and 96 BPM and a soft pulse. `tools/analyse_music.py` finds their beats with [librosa](https://librosa.org/) (beat tracking on the percussive part) and writes them to `data/music/<song>.txt` with the strength of each beat and off-beat and the phase of the bar. The game builds the steps from these beats when a dance begins (`chart.cpp`): phrases of four bars that repeat with small changes (A A′ B A …), rhythms by level, a step between the beats only where the music has one, never the same step three times in a row, and a fixed seed per stage, level and mode.

The songs are Ogg Vorbis files, decoded while they play. Every frame the game reads the position of the decoder and follows it smoothly with the game clock; key and button presses carry the time stamp of their event, so the timing does not depend on the frame rate.

## Sounds
The crane calls were also generated with ElevenLabs Music: field recordings of common cranes on a quiet wetland, from which `tools/cut_calls.py` cuts six single calls, a unison call, a long duet and a flock flying over. The call step plays them in turn, the second crane slightly lower. Wing beats, the rustle of a bow, the chimes (on a pentatonic scale) and the menu sounds are synthesized by `tools/make_sfx.py`.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `main.cpp` | 415 | window, main loop, resolution, full screen, test mode |
| `play.cpp` | 955 | the dance (together and dance-off), the echo, the pause, the results and the records |
| `screens.cpp` | 522 | title, choosing a dance, options, how to play, records, names; menus and text helpers |
| `gfx.cpp` | 489 | sprites, paintings, mist and weather, effects, step symbols, the crane and its poses |
| `chart.cpp` | 149 | beats of the songs, steps of the dances |
| `audio.cpp/.h` | 320 | songs, effects and crane calls with miniaudio |
| `canvas.cpp/.h` | 767 | the canvas layer over Blend2D |
| `input.cpp/.h` | 291 | keyboard, mouse, gamepads, time-stamped dance steps |
| `game.h`, `core.h`, `states.h`, `store.*`, `prof.h` | 323 | shared data, helpers, states, settings |

Tools: `make_sfx.py` (synthesized effects), `cut_calls.py` (crane calls), `analyse_music.py` (beats), `prepare_art.py` (pictures), `align_fly.py` (the five flying pictures on top of each other).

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
./build/cranedance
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
| `packaging/ci/linux.sh` | `dist/CraneDance-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/CraneDance-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\CraneDance-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/CraneDance-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_CraneDance`.

## Test Mode
`cranedance --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
cranedance --test --state dance --stage 4 --level 3 --auto --seconds 130 --every 60 --shot frame.png
cranedance --test --state dance --mode duel --stage 2 --auto --sloppy 0.15 --seconds 130 --every 60
cranedance --test --state echo --stage 5 --players 1 --auto --sloppy 0.06 --seconds 200 --every 60
cranedance --test --state records --scale 2 --shot records.png
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `setup`, `dance`, `echo`, `results`, `options`, `howto`, `records`, `names`) |
| `--mode M` | `duet`, `duel` or `echo` |
| `--stage N`, `--level N`, `--players N` | stage 1 to 5, level 1 to 3, one or two players |
| `--easy` | echo with hints |
| `--auto` | an autopilot dances every step on time (in the echo: the chain plus a random step) |
| `--sloppy P` | the autopilot misses or mistakes a step with probability P |
| `--step DEV,MOVE@sec` | a dance step at that time (DEV 0 = W A S D, 1 = arrows, 2/3 = gamepads; MOVE 0 leap, 1 bow, 2 wings, 3 call) |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--seed N` | fixed random numbers |
| `--scale K` | draw at K times 1280×720 |
| `--every N` | draw only every n-th frame |
| `--series S PREFIX` | save a picture every S seconds |
| `--shot frame.png` | where to save the last frame |
| `--prof` | time per frame of the marked drawing sections |

With the environment variable `CD_AUDIO_WAV=file.wav` the test run records its sound into a file; `CD_FPS=1` (normal run) prints the drawing time and resolution. `--window` starts the normal game in a window instead of full screen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Cormorant Garamond and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-CormorantGaramond.txt`, `data/fonts/OFL-Nunito.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Pictures generated with Higgsfield (Nano Banana 3), music and crane calls generated with ElevenLabs Music through Higgsfield.
