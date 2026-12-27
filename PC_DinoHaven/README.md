# DINO HAVEN
DINO HAVEN is an isometric dinosaur park builder for Linux, Windows and macOS. Lay paths from the ferry gate, close rings of fences, dig water, set up feeders and hatch dinosaurs in the hatchery. Your guests arrive by ferry, and they want shops, restrooms and things to see, while your rangers, cleaners, vets and security keep the park running. Eight islands lead from little Isla Primera to the great Dino Haven, and a sandbox lets you build with your own rules. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/dino-haven/) in C++. It uses the original painted graphics; the synthesizer that makes its music and sounds was ported to C++ as well.

- A campaign of eight islands, each with its own goals and twelve months to reach them; every island brings new animals and buildings.
- A sandbox on a large island (80, 112 or 144 tiles a side), with a choice of money and rules.
- 24 species, from Gallimimus to Giganotosaurus, including five animals of the Permian. Each species has its own needs:
  - space;
  - water;
  - forest;
  - a herd or a life alone.
  Dinosaurs get hungry, sick, angry or bored, test the fences and break out.
- Research: fossil expeditions raise the DNA of a species. A species can be hatched from 50 % DNA.
- Guests with hunger, thirst, the need for a restroom, joy and litter. They stroll through the whole park and prefer places with few other guests and animals they have not seen yet. They pay entry, eat and drink, climb viewing platforms, visit the hatchery and the museum, and leave a rating of up to five stars.
- Staff: rangers, cleaners, security and vets.
- Weather and time:
  - a short evening and night every game day;
  - storms with rain and lightning that weaken the steel fences.
- Saves:
  - one save for the campaign and one for the sandbox;
  - CONTINUE in the main menu;
  - a highscore list of the best parks.
- Sound:
  - film music played live by a built-in orchestra: a theme for the title, thirteen minutes of quiet music for the park, and dramatic music for storms and escapes;
  - many sound effects;
  - a spoken announcer ("A storm is coming!", "Your first Triceratops has hatched!").
- Mouse and keyboard; the menus also work with a gamepad.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440. The sea and the ground are drawn by the graphics card.
- Lean native program:
  - memory: about 270 MB on the first island and up to 350 MB on the huge sandbox island;
  - CPU time per frame: about 5 ms at 1280×720 and 13 ms at 2560×1440;
  - no browser engine.

![dinohaven_title.jpg](documentation/dinohaven_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [DinoHaven-1.0.0-x64-setup.exe](binaries/DinoHaven-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Dino Haven" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [DinoHaven-1.0.0-x64-portable.zip](binaries/DinoHaven-1.0.0-x64-portable.zip) | Unpack anywhere and start `dinohaven.exe`. Settings, saves and highscores are kept in `DinoHaven-Data` next to it as long as `portable.txt` is there. |
| Linux | [DinoHaven-1.0.0-linux-x86_64.tar.gz](binaries/DinoHaven-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf DinoHaven-1.0.0-linux-x86_64.tar.gz` and start `DinoHaven-1.0.0-linux-x86_64/dinohaven`. Needs glibc 2.38 or newer. |
| Linux | `DinoHaven-1.0.0-x86_64.flatpak` | Run `flatpak install --user DinoHaven-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.DinoHaven`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `DinoHaven-1.0.0-macos-arm64.zip` | Unpack and move "Dino Haven" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Mouse | Keyboard |
|:-|:-|:-|
| Build, select | left click | |
| Paths, fences, rows of plants, water | drag with the left button | |
| Move the view | drag with the right button | `W` `A` `S` `D` or arrows |
| Zoom | wheel | `Q` / `E` |
| Cancel the tool, deselect | right click | |
| Pause the time, speed 1×/2×/4× | the buttons at the top right | `Space`, `1` `2` `3` |
| Turn a building | | `R` |
| Tranquilizer / demolish | | `T` / `X` (`Delete`) |
| Overlays (fences, comfort of the enclosures, guests) | VIEW button | `V` |
| Save | pause menu | `F5` |
| Pause menu | | `Esc` or `P` (gamepad: `Start`) |
| Fullscreen / window | | `F` or `F11` |
| Sound on/off | | `M` |

In the menus:
- Up/down (arrows, D-pad or left stick) chooses an entry and left/right changes a value.
- `Enter`, `Space` or `A` confirms; `Esc`, `Backspace` or `B` goes back.
- You can also point and click, and the mouse wheel changes values.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

![dinohaven_controls.jpg](documentation/dinohaven_controls.jpg)

## Building the Park
The toolbar at the bottom holds the categories: Select, Enclosures (paths, fences, feeders, digging water, raising land), Herbivores, Carnivores, Guests (shops, restrooms, attractions, benches, fountains), Services (hatchery, research lab, ranger station, vet clinic), Nature (plants, rocks) and Tools (demolish, tranquilizer). The bar at the top shows the money, the guests, the rating, the date and the entry fee, and opens the panels PARK, STAFF and DNA LAB.

1. Guests only walk on paths. Lay a path from the ferry gate into the island.
2. Close a ring of fences: that is an enclosure. Wooden fences are enough for herbivores; carnivores need steel.
3. Every enclosure needs water and a feeder of the right kind (plants or meat). Trees give the animals cover.
4. Build a hatchery. Animals of a species with at least 50 % DNA can then be placed in an enclosure. The research lab sends fossil expeditions for more DNA.
5. Shops, restrooms and attractions must touch a path. Benches with bins, fountains and plants make the guests happier.
6. A ranger station lets you hire rangers (feeders and fences), cleaners (litter) and security (escaped dinosaurs); a vet clinic lets you hire vets.

![dinohaven_preview.jpg](documentation/dinohaven_preview.jpg)

Click a dinosaur, a building or a fence to see how it is doing in the panel on the right: the needs of a dinosaur, the stock of a feeder (REFILL), the state of a fence (REPAIR), TRANQUILIZE, SELL and ALMANAC for animals, DEMOLISH for buildings.

![dinohaven_panel.jpg](documentation/dinohaven_panel.jpg)

## Dinosaurs
| Species | Island | Diet | Price | Likes |
|:-|-:|:-|-:|:-|
| Gallimimus | 1 | plants | $2,500 | big flocks (4–8), runs fast |
| Triceratops | 1 | plants | $4,000 | open meadows, a herd |
| Stegosaurus | 1 | plants | $3,500 | woodland |
| Iguanodon | 1 | plants | $3,800 | herds of 3 to 6, a third cover |
| Parasaurolophus | 2 | plants | $3,800 | company (3–7) |
| Ankylosaurus | 2 | plants | $5,200 | – its tail club smashes wooden fences |
| Pachycephalosaurus | 2 | plants | $3,200 | herds of 3 to 6, half cover |
| Dilophosaurus | 3 | meat | $5,500 | dense forest |
| Velociraptor | 3 | meat | $6,500 | a pack (3–5); tests every fence |
| Carnotaurus | 3 | meat | $7,500 | open land, one or two |
| Moschops | 4 | plants | $3,000 | a herd |
| Dimetrodon | 4 | meat | $6,200 | – |
| Scutosaurus | 4 | plants | $3,600 | open land, herds of 2 to 5 |
| Estemmenosuchus | 4 | plants | $4,200 | herds of 2 to 4, a third cover |
| Gorgonopsid | 4 | meat | $7,000 | up to three, a third cover |
| Brachiosaurus | 5 | plants | $20,000 | – guests see its head above the trees |
| Diplodocus | 5 | plants | $17,000 | herds of 2 to 5, a lot of space |
| Amargasaurus | 5 | plants | $9,500 | herds of 2 to 5, some cover |
| Spinosaurus | 6 | meat | $18,000 | a lot of water |
| Deinocheirus | 6 | plants | $9,800 | a lot of water, some cover |
| Allosaurus | 6 | meat | $11,500 | packs of up to 3, a third cover |
| Tyrannosaurus | 7 | meat | $16,000 | to live alone |
| Therizinosaurus | 7 | plants | $13,500 | one or two, a lot of cover |
| Giganotosaurus | 8 | meat | $21,000 | open land, a lot of space, one or two |

![dinohaven_guests.jpg](documentation/dinohaven_guests.jpg)

![dinohaven_species.jpg](documentation/dinohaven_species.jpg)

## Almanac
The almanac has a page for every species: a painting of the animal in its world, when and where it lived, its length, weight and food, who named it, a description with what is known today, a "did you know?" and its size next to a grown-up. It opens from the main menu, the pause menu, the DNA lab and the panel of every animal; from a panel the park goes on afterwards where it was.

![dinohaven_almanac.jpg](documentation/dinohaven_almanac.jpg)

Lengths and weights of extinct animals are estimates, and new finds change them. The pages give the range that recent studies name.

## Islands and Goals
Every island must reach all its goals within twelve months (a month is ten game days, a day 20 seconds at normal speed). A park that is still in debt at the end of a month closes.

| Island | Name | Start money | Goals |
|-:|:-|-:|:-|
| 1 | Isla Primera | $32,000 | 2 stars, 3 species, 60 guests at once, monthly income $4,000 |
| 2 | Fern Cove | $34,000 | 2 stars, 3 species, 80 guests |
| 3 | Raptor Ridge | $38,000 | 2.5 stars, a Velociraptor, park value $70,000 |
| 4 | Permian Point | $40,000 | 3 stars, a Dimetrodon and a Moschops, $40,000 in the bank |
| 5 | Long Neck Lagoon | $45,000 | 3.5 stars, a Brachiosaurus, 150 guests |
| 6 | Sail Fin Delta | $50,000 | 4 stars, a Spinosaurus, monthly income $12,000 |
| 7 | Tyrant Peak | $55,000 | 4.5 stars, a Tyrannosaurus, 8 species |
| 8 | Dino Haven | $60,000 | 5 stars, 12 species, 250 guests |

The rating comes from the dinosaurs (more for happy animals and for many species), the mood of the guests and the incidents (escapes, attacks). The score of an island is the money, half the park value, 10,000 per star, 10 per guest and 5,000 for every month left.

![dinohaven_islands.jpg](documentation/dinohaven_islands.jpg)

![dinohaven_park.jpg](documentation/dinohaven_park.jpg)

![dinohaven_storm.jpg](documentation/dinohaven_storm.jpg)

![dinohaven_complete.jpg](documentation/dinohaven_complete.jpg)

## Sandbox
The sandbox starts on a big island with these settings:
- size: normal (80), large (112) or huge (144 tiles a side);
- money: $30,000 to $1,000,000, or unlimited;
- dinosaurs break out (on/off);
- carnivores hunt (on/off);
- full DNA for all species (on/off);
- monthly costs (on/off).

It has no goals and no score.

![dinohaven_sandbox.jpg](documentation/dinohaven_sandbox.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voice on or off
- fullscreen

Settings, the top 10 parks and the last name entered are stored in `settings.txt`, the two saves in `save_campaign.txt` and `save_sandbox.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/dinohaven/` (Flatpak: `~/.var/app/io.github.wagiminator.DinoHaven/data/wagiminator/dinohaven/`) |
| Windows | `%APPDATA%\wagiminator\dinohaven\` (portable version: `DinoHaven-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/dinohaven/` |

`maxFps=60` in `settings.txt` limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![dinohaven_options.jpg](documentation/dinohaven_options.jpg)

![dinohaven_highscores.jpg](documentation/dinohaven_highscores.jpg)

![dinohaven_pause.jpg](documentation/dinohaven_pause.jpg)

## Hidden Cheat
To switch it on:
- keyboard: type `TREX`
- gamepad: press up, up, down, down, left, right, left, right, B, A

A jingle confirms it, and the same input switches it off again. With the cheat on, the park gets $100,000 (when the cheat is switched on and at the start of every island). The game then counts as cheated: no score and no highscore.

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`); sea and ground as textures of the graphics card through SDL |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music | an orchestra in WebAssembly that plays scores with recorded notes of real instruments | the same orchestra in C++ (`music/orchestra.cpp`) |
| Sound effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings, highscores | localStorage | `settings.txt` in the user's data folder |
| Saves | localStorage | `save_campaign.txt`, `save_sandbox.txt` in the same folder |

## Simulation
`sim.cpp` is the game logic of `sim.js`: the island with its tiles, fences and water, the buildings, the dinosaurs with their needs, herds, hunting and escapes, the guests with their needs and the paths they choose, the staff, the research, the weather, the money, the rating and the goals. It runs in fixed steps of 1/60 second, as in the browser, 1, 2 or 4 times per step for the three speeds. The results match the browser: a park built by the same script for three months ends with almost the same money, guests and rating in both versions.

## Rendering
The browser version draws everything into a canvas, and Chrome does the heavy part (big blurred and scaled pictures) on the graphics card. The native version splits the picture in two:
- **Graphics card.** The sea is made of:
  - its depth colours;
  - the glow and the shimmer that moves over it;
  - the foam bands and the wet sand along the coast.

  It and the cached ground of the island are kept as textures and drawn by the graphics card through SDL.
- **CPU.** Blend2D draws everything on top with two worker threads, into a transparent picture that the graphics card lays over the background:
  - the buildings, plants, dinosaurs and guests, sorted by depth;
  - the fences, the weather and the light of the time of day;
  - the interface.

The ground cache is built exactly as in the browser:
- **Masks.** Every ground type gets a tile mask with rounded outlines, drawn small, blurred and re-sharpened.
- **Textures.** The masks are filled with the four painted ground textures.
- **Smaller copies.** Two copies of the cache at half and quarter size keep the textures calm when the view is zoomed out.

After building, only the neighbourhood of the changed tiles is made again, and only that part goes to the graphics card.

The blur of the canvas filter (`blur(r)`, a Gaussian with sigma r) is reproduced as Chrome does it: three box blurs from sigma 2 on, an exact Gaussian below.

The picture is drawn at the resolution of the screen or window, up to 2560×1440 (the browser version's limit). If drawing a frame takes most of the frame's time, the resolution goes down in steps.

The sprites come from the painted atlases of the browser version. Every frame is cut out once and halved step by step (a mipmap chain); a sprite is drawn from the level just above its size on the screen.

Measured on a small cloud machine with two cores and no graphics card:
- the CPU part of a frame takes about 5 ms at 1280×720 and 13 ms at 2560×1440;
- the busy islands take a little more.

Without a usable graphics card (SDL's software renderer) the CPU draws the background too, and the resolution goes down.

## Music
The music is not a set of recordings. The game contains the scores of seven pieces as text (`data/music/*.orc`, about 140 KB) and two banks with single notes of real instruments (`data/banks`, 2.5 MB). An orchestra with dynamics, crescendos and the reverberation of a concert hall plays the scores while the game runs. The browser version does the same with the same code, compiled to WebAssembly.

| Piece | Length | Where |
|:-|:-|:-|
| `title` | 2:41, repeats | the theme in full, in the menus |
| `park` | 13:01, repeats | thirteen quiet parts for the running park; the theme returns in other keys, as a waltz, on tiptoe and under the stars |
| `storm` | 1:19, repeats | while a storm passes over the island |
| `escape` | 1:19, repeats | while a dinosaur is on the loose |
| `relief` | 0:17 | leads from a storm or an escape back to the park |
| `won`, `lost` | once | the end of an island |

`music.cpp` decides what is heard:
- An escape breaks in at once and takes precedence over a storm.
- A storm or an escape is heard for at least seven seconds, even if it is over quickly.
- After it the relief follows, and then the park goes on with its next part. The game remembers the part, so a new game does not begin with the music of the last one.

Each piece runs on a deck of its own, is read by a thread of its own and rendered by the sound thread. `tools/haven.py` writes the scores.

## Sound Effects and Speech
The browser version has no sound files for its effects: they are built from oscillators, noise, filters and envelopes in Web Audio. `synth.cpp` reproduces this engine:
- **Voices:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's);
  - noise;
  - biquad filters with the formulas of the Web Audio specification.
- **Automation:** gain, frequency and filter curves with the Web Audio rules for set, linear, exponential and target events.
- **Reverb:** the generated noise reverb as an FFT convolution, with the normalization of the ConvolverNode.
- **Compressor:** Chrome's DynamicsCompressor algorithm with the game's settings, for effects and music together.

Compared with Chrome, the effects match within 0.2 dB, and the title music matches within 0.1 dB.

The spoken lines were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`. As in the browser, a new line interrupts the old one, and the voice can be switched off in the options.

## Game Data
The `data` folder holds:
- the painted sprites (two atlases), the four ground textures and the painted title picture (`img`), converted from WebP to PNG by `tools/export_assets.py`, which also writes the frame table of `js/sprites.js` to `gen/frames.txt`;
- the almanac: 24 paintings (`img/almanac`, JPEG) and the texts (`gen/almanac.txt`), from the same tool;
- the scores (`music`) and the samples of the orchestra (`banks`);
- the spoken lines (`voice`, 61 short MP3 files with `index.txt`);
- the fonts.

Fonts:
- Oswald (weight 600, made from the variable font) and Nunito, as in the browser version;
- a few symbols (␣ ▸ ◂ ✔ ✕ ✘ ★ ☆) from DejaVu Sans Bold.

## Changes to the Browser Version
- **Start view on larger islands (bug fix).** From island 2 on, and in the sandbox, the browser limits the start view with the size of the previous island, so the view starts inland instead of at the ferry gate. The native version uses the size of the current island.
- **Start screen and QUIT.** The game starts straight in the main menu, with the title music; the painted start screen is left out. The main menu has a QUIT entry.
- **Files and voice.** Saves are files instead of localStorage. The announcer is a recording instead of the voice of the operating system.
- **Screen saver.** It is held off everywhere except in the pause, not only while playing.
- **Pause.** The `Start` button of a gamepad opens the pause menu.
- **Mouse pointer.** It is larger than the system's and drawn in the game's style (cream with a golden stripe).

![dinohaven_icon.png](documentation/dinohaven_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 552 | window, main loop with fixed steps, adaptive resolution, the background on the graphics card, scaling, fullscreen, the mouse pointer, the cheat, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 742 | canvas-like 2D layer on Blend2D: paths, gradients, patterns, composite operations, images, filled and outlined text with fallback symbols |
| `src/core.h` | 73 | helpers: random numbers, interpolation, hash, colour type |
| `src/sim.h` `.cpp` | 1852 | the simulation: data of species, buildings, staff and islands, map, dinosaurs, guests, staff, research, events, money, rating, goals, saves |
| `src/render.h` `.cpp` | 1095 | isometric drawing: ground cache with blurred masks and textures, live water and coast, objects and figures sorted by depth, weather, time of day, effects, picking, the textures of the graphics card |
| `src/game.h` | 75 | the run, interfaces of the modules |
| `src/game.cpp` | 1182 | interface and theme, toolbar, panels, building and tools, camera, saves, campaign, island over, sandbox, the title menu and the play state with the pause menu |
| `src/almanac.cpp` | 147 | the almanac: pages with paintings, facts and the size comparison |
| `src/gfx.cpp` | 116 | painted sprites with mipmaps, ground textures, title picture |
| `src/screens.cpp` | 359 | options, controls, highscores, name entry, menus and text helpers |
| `src/test.cpp` | 172 | test scenes, a script that builds a park and an autopilot for the test mode |
| `src/music.h` `.cpp` | 174 | what is heard and when: decks, fades, the parts of the park |
| `src/music/` | 400 | the orchestra: scores, instruments, concert hall, conversion of the sample rate |
| `src/synth.h` `.cpp`, `sfx.inc` | 485 | the Web Audio synthesizer: parameters, oscillators, filters, voices, reverb, compressor, effects |
| `src/audio.h` `.cpp` | 204 | miniaudio setup, the synthesizer as a node, spoken lines, volumes |
| `src/input.h` `.cpp` | 217 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 76 | settings, highscores, data folder |
| `src/states.h`, `src/prof.h` | 54 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 46 | converts the pictures of the browser version and writes the frame table |
| `tools/haven.py`, `score.py` | 283 | the score: writes the pieces of the orchestra |
| `tools/make_voice.py` | 91 | records the spoken lines with the Kokoro speech model |

Folders in `sources`:
- `data`: game data
- `third_party`: miniaudio, stb_vorbis
- `packaging/icons`: icon drawn as SVG and framed with `frame.py`
- `packaging/windows`: installer script, resources
- `packaging/flatpak`: manifest, desktop entry, AppStream metadata, build script
- `packaging/macos`: Info.plist
- `packaging/ci`: build scripts for the packages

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
./build/dinohaven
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
| `packaging/ci/linux.sh` | `dist/DinoHaven-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/DinoHaven-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\DinoHaven-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/DinoHaven-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_DinoHaven`.

## Test Mode
`dinohaven --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. The test mode draws everything on the CPU. It can start from any screen or island; a script can build a park, and an autopilot can play.

Examples:
```
dinohaven --test --scene 1 --speed 2 --seconds 60 --every 30 --shot park.png
dinohaven --test --level 3 --auto --speed 4 --seconds 600 --every 600 --shot frame.png
dinohaven --test --sandbox --seconds 3 --shot sandbox.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (`title`, `options`, `controls`, `highscores`, `islands`, `sandbox`, …) |
| `--species KEY` | with `--state almanac`: the page to open |
| `--level N`, `--sandbox` | starts island N or a sandbox (size from `DH_SANDBOX_SIZE`) |
| `--scene N` | a prepared park, built by the script of `test.cpp` (2: every species side by side) |
| `--auto` | an autopilot builds and runs the park |
| `--speed N` | 0 (pause), 1, 2 or 4 |
| `--cam I,J,Z` | the view: tile and zoom |
| `--select`, `--tool`, `--view N`, `--daytime T`, `--storm`, `--over won\|failed`, `--center WHAT@Z` | set before the last half second: a selection (also a species, or `panel:lab`, `panel:park`, `panel:staff`), a tool, an overlay, the time of day, a storm, the end of the island, the view on a kind of object |
| `--cheat` | the cheat is on |
| `--seed N` | fixed random numbers, so that a run can be repeated |
| `--press KEY@sec` | presses a key at that time (for example `Escape@3`); `--hold SEC` keeps the keys down that long |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--song NAME`, `--sfx NAME@sec,...` | plays a piece or effects (to record them) |
| `--at EVENT@sec,...` | events at that time: `storm`, `loose` (a dinosaur breaks out), `caught`, `won`, `failed`, `title` |
| `--scale S` | resolution 1280×720 times S |
| `--prof` | prints the time of the parts of a frame |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

With the environment variable `DH_AUDIO_WAV=file.wav` the test run records its sound into a file. `DH_MUSIC_LOG=1` prints every second what the music does, `DH_SAY_LOG=1` every spoken line. `DH_NOGPU=1` keeps the normal game from using the graphics card for the background.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT.
- Samples of the orchestra: [Versilian Studios Chamber Orchestra 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) and [Versilian Community Sample Library](https://github.com/sgossner/VCSL), CC0; choir and celesta were made for this orchestra.
- Fonts:
  - Oswald and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-Oswald.txt`, `data/fonts/OFL-Nunito.txt`).
  - DejaVu Sans Bold (symbols only): Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken lines: recorded with the Kokoro speech model (Apache License 2.0).
