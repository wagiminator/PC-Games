# GEOSCOPE
GEOSCOPE is a collection of seven mini-games about the Earth for Linux, Windows and macOS, in English and German (switch at any time on the title screen or in the options). Identify minerals with the classic hand tests, look at thin sections under the polarizing microscope, put the history of a geological cross-section in order, steer a lava flow away from a town, cook magma and watch the eruption you made, keep watch over a restless volcano, and map the sea floor from a research ship. Every find goes into a cabinet of 59 specimens – 32 minerals, 14 rocks, 8 volcanic and 5 deep-sea finds – each with its picture, its properties and a short fact. Like PAPER CRANES and CRANE JOURNEY, GEOSCOPE was made for the PC from the start, in C++, with painted pictures and generated music.

- **Field Lab** (geology): an unknown mineral lies on the mat. Test it with fingernail, copper coin, glass plate, steel file, streak plate, magnet, acid, UV lamp, hand lens and by weighing it in the hand, then pick it in the field guide. Six field days, from the common minerals to gems, ores and a day without the hand lens.
- **Under the Microscope** (geology): procedural thin sections of granite, gabbro, peridotite, basalt, andesite, rhyolite, marble, quartzite, schist, gneiss and sandstone in plane-polarized and cross-polarized light. Turn the stage and watch the grains go dark, the twins of plagioclase and the tartan of microcline appear and the interference colours change. Name the marked minerals, then the rock.
- **Layer Cake** (geology): a cross-section with layers, tilting or folding, an unconformity, dikes, faults and lava. Sort the event cards into the right order, oldest at the bottom.
- **Lava Barrier** (volcanology): lava pours from a vent above a town. Build earth walls and cool the front with water before and during the eruption; five eruptions from a runny pāhoehoe flow to blocky lava, a harbour town and a fissure.
- **Magma Kitchen** (volcanology): set silica, dissolved water and temperature (and sea water) and let the volcano erupt – Hawaiian fountains, Strombolian bursts, lava flows and domes, Vulcanian explosions, obsidian, Plinian columns, column collapse with pyroclastic flows, Surtseyan steam blasts – and fill the orders.
- **Volcano Watch** (volcanology): 45 days at the observatory. Read earthquakes and their depth, tremor, uplift, SO₂ and the CO₂/SO₂ ratio, set the alert level and decide when to evacuate. The unrest can be magma on its way up, an eruption that stalls, a steam blast or nothing at all.
- **Ocean Survey** (oceanography): steer a research vessel with a multibeam echo sounder over a hidden sea floor – a continental margin with a canyon, a seamount and a gas seep, or a mid-ocean ridge with black smokers, pillow lava and a nodule field – and bring up samples with dredge, grab and corer.
- **Stars and the cabinet:** every level gives up to three stars; every specimen found once stays in the cabinet.
- **Music:** a different song for the title and for every game.
- **Graphics:** drawn at the resolution of the screen, up to 2560×1440.

![geoscope_title.jpg](documentation/geoscope_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [Geoscope-1.0.0-x64-setup.exe](binaries/Geoscope-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Geoscope" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [Geoscope-1.0.0-x64-portable.zip](binaries/Geoscope-1.0.0-x64-portable.zip) | Unpack anywhere and start `geoscope.exe`. Settings, stars and the cabinet are kept in `Geoscope-Data` next to it as long as `portable.txt` is there. |
| Linux | [Geoscope-1.0.0-linux-x86_64.tar.gz](binaries/Geoscope-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf Geoscope-1.0.0-linux-x86_64.tar.gz` and start `Geoscope-1.0.0-linux-x86_64/geoscope`. Needs glibc 2.38 or newer. |
| Linux | `Geoscope-1.0.0-x86_64.flatpak` | Run `flatpak install --user Geoscope-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.Geoscope`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `Geoscope-1.0.0-macos-arm64.zip` | Unpack and move "Geoscope" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
GEOSCOPE is played with the mouse. Everything with a button can also be reached with the keyboard (arrow keys move between the buttons, `Enter` presses) or a gamepad (the left stick moves a pointer, A clicks, B goes back).

| Action | Keyboard / mouse | Gamepad |
|:-|:-|:-|
| Pause (go on, how to play, main menu) | `Esc` or `P` | Start |
| Full screen / window | `F` or `F11` | |
| Sound off / on | `M` | |
| Language | the button at the top right of the title, or OPTIONS → LANGUAGE | |

## The Games
| Game | How |
|:-|:-|
| Field Lab | Click a tool (or press `1`–`0`) to test the mineral; the result goes into the notebook. Hardness: fingernail 2.5, copper coin 3.5, glass 5.5, steel file 6.5. Then IDENTIFY opens the field guide (`G`): pick the mineral and press THIS ONE. HINTS dims the minerals that do not fit your tests. Up to three tests: three stars, up to five: two. |
| Under the Microscope | Drag in the field of view, turn the mouse wheel or hold `A`/`D` to turn the stage; `X` switches between PPL and XPL. Click a marked grain (A, B, C) and name its mineral, then name the rock. Every wrong answer costs a little. |
| Layer Cake | Hover over a card to see its event in the section. Drag the cards into order – the youngest at the top – or click one card and then the place where it belongs. CHECK THE ORDER marks the wrong cards. |
| Lava Barrier | Left button: build earth walls (the earth bar runs down). Right button: water on the lava (the water refills). `Space`: faster. The eruption starts after a few seconds of calm – or at once with START NOW. |
| Magma Kitchen | Drag the sliders (or point at one and hold `A`/`D`), switch sea water on or off, press ERUPT! (`E`). The panel tells what came out, the VEI and the height of the column. |
| Volcano Watch | Days pass by themselves (PAUSE, NEXT DAY or `N`, `Space` faster). Set the alert level and order or lift the evacuation. In the end you see what was hidden: the depth of the magma, day by day. |
| Ocean Survey | Click on the map to set a course, or steer with `W A S D`; `Space` faster. Stop over a mapped feature and lower the DREDGE (rocks), the GRAB (things lying on the floor) or the CORER (mud). TO PORT ends the voyage. |

## Options and Files
| Option | Effect |
|:-|:-|
| LANGUAGE | English or German (on the first start the language of the system) |
| MUSIC, SOUNDS | volume of the music and of the sounds (in steps of 10 %) |
| SHARPNESS | auto, 720p or 1440p: the resolution the game is drawn in |
| FULL SCREEN | switches between full screen and window (also `F`) |

Settings, stars and the cabinet are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\geoscope\` (portable version: `Geoscope-Data` next to the program),
- Linux: `~/.local/share/wagiminator/geoscope/` (Flatpak: `~/.var/app/io.github.wagiminator.Geoscope/data/wagiminator/geoscope/`),
- macOS: `~/Library/Application Support/wagiminator/geoscope/`.

Other entries in `settings.txt`: `german=1` (the language), `spec_<id>=true` (the cabinet), `stars<game>_<level>=N`, `renderScale=0` (automatic, up to 2560×1440; 1 to 2 fixed), `maxFps=N` (frame limit), `fullscreen=false`.

![geoscope_cabinet.jpg](documentation/geoscope_cabinet.jpg)
![geoscope_fieldlab.jpg](documentation/geoscope_fieldlab.jpg)
![geoscope_guide.jpg](documentation/geoscope_guide.jpg)
![geoscope_microscope.jpg](documentation/geoscope_microscope.jpg)
![geoscope_basalt.jpg](documentation/geoscope_basalt.jpg)
![geoscope_layers.jpg](documentation/geoscope_layers.jpg)
![geoscope_lava.jpg](documentation/geoscope_lava.jpg)
![geoscope_magma.jpg](documentation/geoscope_magma.jpg)
![geoscope_watch.jpg](documentation/geoscope_watch.jpg)
![geoscope_ocean.jpg](documentation/geoscope_ocean.jpg)

# How it Works
## Architecture
GEOSCOPE uses the framework of PAPER CRANES: SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D; it also draws subscript digits (SO₂), vowels with a macron (pāhoehoe) and the ʻokina, which the fonts lack. The screens are states of a small state machine (`title`, `cabinet`, `options`, `game0` … `game6`); every game is built on a common frame (`gamestate.cpp`) with the level picker, the pause and the help page. The game runs in fixed steps of 1/60 s. Every text exists in English and German (`L(english, german)`).

## Field Lab
Every mineral has its hardness (a range: kyanite is 4.5 along the crystal and 7 across), streak colour, luster, cleavage, density, magnetism, reaction with acid (calcite fizzes, dolomite only as a powder, malachite and azurite as carbonates too) and fluorescence (calcite red, fluorite blue). A test turns these into a sentence for the notebook and into a key; the hints of the field guide dim every mineral whose key differs from the specimen's in any test done (the hand lens only describes).

## Under the Microscope
A section is a 1024×1024 map, built once from a recipe for each rock: cells of a Voronoi pattern (stretched along the foliation in schist and gneiss, in light and dark bands in gneiss, wavy at the edges by noise), phenocrysts as laths, prisms and ellipses (basalt, andesite, rhyolite) in a fine groundmass of plagioclase microlites, glass and pyroxene, garnet porphyroblasts, or rounded sand grains with calcite cement or blue resin in the pores. Every texel stores its mineral, the angle of its optical directions (with polysynthetic twins, the tartan of microcline, Carlsbad twins, calcite lamellae and the wavy extinction of quartz), its retardation (birefringence × 30 µm × a random cut) and a brightness for relief, grain edges, cleavage traces and cracks.

Turning the stage only recolours the map: plane light mixes the two pleochroic colours by cos²; between crossed polars the light is sin²(2θ) times the interference colour of the retardation, darkened by the own colour of biotite and hornblende; isotropic garnet and glass stay black. The interference colours come from integrating sin²(πΓ/λ) over the visible spectrum with the CIE 1931 colour matching functions (the fit of Wyman, Sloan and Shirley 2013) and converting to sRGB – Michel-Lévy's chart from first principles.

## Layer Cake
The section is a list of events: layers laid down, a tilt or fold, erosion, more layers, a dike, a fault, a lava flow. Every pixel is evaluated backwards: starting from today, faults move the point back along their plane, folds shift it, tilts turn it, until a layer, dike or lava flow claims it – and the rock's pattern is drawn in that rock's own coordinates, so it bends and breaks with the rock. The order of events follows a grammar that keeps every section unambiguous (the fault crosses the dike, the lava lies on the dike).

## Lava Barrier
A cellular automaton on 200×112 cells: terrain, walls, liquid lava (thickness and temperature) and solid lava. Lava moves to lower neighbours like a viscous sheet (the flux grows with the square of the thickness above the yield thickness and with the slope) and carries its heat; it cools fastest where it is thin and much faster in the sea, and below a temperature it freezes into new ground. Walls add to the terrain, water cools the front. The flow is drawn with a crust whose plates grow as the lava cools.

## Magma Kitchen
The viscosity follows silica, dissolved water and temperature (a simple fit in the spirit of Giordano et al. 2008: basalt about 10² Pa·s, andesite 10⁴–10⁵, rhyolite 10⁸–10¹¹), the rock name follows silica (basalt, basaltic andesite, andesite, dacite, rhyolite), too cold below the liquidus the magma freezes. The eruption style follows from silica, water and sea water; the column height from the eruption rate (Mastin et al. 2009: H ≈ 2 km · V̇^0.241). The eruptions are drawn as particles on the painting: fountains and lava rivers, bombs, ash puffs that rise, spread as an umbrella or collapse into pyroclastic flows along the flanks, black cock's-tail jets and steam.

## Volcano Watch
A hidden story, made at the start: magma rising with growing speed (an eruption), magma that stalls a few kilometres down, a hydrothermal system building up steam pressure (a phreatic blast), or a quiet volcano with deep recharge. From it follow the daily earthquakes (more and shallower while magma rises), tremor (in the last days before an eruption), uplift, SO₂ (once magma is shallow) and the CO₂/SO₂ ratio (high while the magma is deep, falling as it rises; high in a hydrothermal system), with noise and cloudy days without gas data. The score weighs lives against long and needless evacuations.

## Ocean Survey
A hidden sea floor of 256×130 km with its features. The multibeam swath is 3.5 times as wide as the water is deep; every square kilometre under it gets its colour from the depth with hill shading. A feature counts as found when enough of it is mapped; then a sample with the right tool brings up its specimen.

## Pictures, Music and Sounds
The nine paintings (title, field lab, microscope, notebook, lava, volcano, observatory, ship, cabinet) and the 69 pictures of the specimens and tools were made with [Higgsfield](https://higgsfield.ai/) (image model Nano Banana 3); the paintings are stored as 2560×1440 JPEGs, the specimens as transparent PNGs. The eight songs were generated with ElevenLabs Music (through Higgsfield), one for the title and one for every game. All sounds are synthesized by `tools/make_sfx.py`: marimba notes for the menus, scratches, clinks, fizz and the hum of the UV lamp in the lab, rumbles, booms, hiss and alarms at the volcano, sonar pings, the winch and the ship's horn at sea.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `main.cpp` | 412 | window, main loop, resolution, full screen, test mode |
| `fieldlab.cpp` | 464 | Field Lab: tests, notebook, field guide, field days |
| `microscope.cpp` | 602 | Under the Microscope: building sections, optics, interference colours, stage |
| `layers.cpp` | 450 | Layer Cake: events, backward evaluation, cards, highlights |
| `lava.cpp` | 423 | Lava Barrier: terrain, lava flow, walls, water, houses |
| `magma.cpp` | 358 | Magma Kitchen: viscosity, eruption styles, particles, orders |
| `watch.cpp` | 320 | Volcano Watch: hidden unrest, instruments, alert, debrief |
| `ocean.cpp` | 384 | Ocean Survey: sea floor, multibeam, ship, samples |
| `specimens.cpp` | 204 | the 59 specimens with properties and facts in two languages |
| `gamestate.cpp` | 110 | the frame of every game: level picker, pause, stars |
| `screens.cpp` | 433 | title, cabinet, options, pause, help pages, text helpers |
| `gfx.cpp` | 136 | paintings, pictures, effects |
| `common.cpp` | 199 | languages, cabinet, stars, buttons, gamepad pointer |
| `audio.cpp/.h` | 322 | songs, effects and looping sounds with miniaudio |
| `canvas.cpp/.h` | 783 | the canvas layer over Blend2D |
| `input.cpp/.h` | 261 | keyboard, mouse, gamepads |
| `game.h`, `core.h`, `states.h`, `store.*`, `prof.h` | 359 | shared data, helpers, states, settings |

Tools: `make_sfx.py` (sound effects), `check_glyphs.py` (characters the fonts cannot draw), `tour.sh` (screenshots of every screen in both languages; texts that had to be shrunk to fit their box are reported).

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
./build/geoscope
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
| `packaging/ci/linux.sh` | `dist/Geoscope-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/Geoscope-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\Geoscope-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/Geoscope-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_Geoscope`.

## Test Mode
`geoscope --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

Examples:
```
geoscope --test --lang de --state title --shot title.png
geoscope --test --state game0 --level 3 --auto --seconds 8 --shot fieldlab.png
geoscope --test --state game1 --level 4 --press KeyX@0.2 --seconds 1 --shot xpl.png
geoscope --test --state game3 --level 2 --auto --seconds 20 --every 60
geoscope --test --state cabinet --found 40 --click 160,200@0.5 --seconds 1
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `cabinet`, `options`, `game0` … `game6`: Field Lab, Microscope, Layer Cake, Lava Barrier, Magma Kitchen, Volcano Watch, Ocean Survey) |
| `--lang en\|de` | the language (stored in the settings) |
| `--level N` | start the game at level N (otherwise the level picker) |
| `--found N` | puts the first N specimens into the cabinet (stored in the settings) |
| `--auto` | the game plays itself |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--drag X0,Y0,X1,Y1@sec,dur` | presses the left mouse button at X0,Y0, moves to X1,Y1 in `dur` seconds and lets go |
| `--seed N`, `--scale K`, `--every N` | fixed random numbers, draw at K times 1280×720, draw only every n-th frame |
| `--series S PREFIX`, `--shot frame.png` | save a picture every S seconds, where to save the last frame |
| `--prof` | time per frame of the marked drawing sections |

Environment variables: `GEO_AUDIO_WAV=file.wav` records the sound of a test run into a file, `GEO_FPS=1` (normal run) prints the drawing time and resolution, `GEO_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box, `GEO_ROCK=N` starts the microscope with rock N (0 granite … 10 sandstone). `--window` starts the normal game in a window instead of full screen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Cormorant Garamond and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-CormorantGaramond.txt`, `data/fonts/OFL-Nunito.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Pictures generated with Higgsfield (Nano Banana 3), music generated with ElevenLabs Music through Higgsfield.
