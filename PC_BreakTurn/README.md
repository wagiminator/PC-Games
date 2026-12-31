# BREAK TURN
BREAK TURN is an arcade dogfight game with aircraft of the Second World War for Linux, Windows and macOS. No story, no missions, no take-off: choose your nation, aircraft, enemies, wingmen, landscape and time of day, and the fight begins. Shot down? You carry on in the aircraft of your nearest wingman.

- **25 aircraft from five nations:** Germany, the United Kingdom, the USA, Japan and the Soviet Union, from the stubby Polikarpov I-16 to the Me 262 jet. They differ in speed, thrust, turning, roll, firepower and toughness.
- **Any nation against any other:** choose the enemy nation and one aircraft type, or a mixed group.
- **Two views, both fully playable:** a cockpit for every aircraft with its own instrument board and moving needles, and a chase view with a large gun sight.
- **One to twelve enemies and up to eleven wingmen**, four levels from Easy to Ace. Order your wingmen to cover you or to attack.
- **Three landscapes** (Channel Coast, Norwegian Fjords, Ardennes in Winter) at four times of day.
- **Easy to fly:** point with the mouse or the stick, the aircraft banks and pulls by itself.
- **Radio calls** in the language of each nation, with English subtitles.
- Mouse and keyboard, or gamepad.

[▶ Play BREAK TURN in the browser](https://wagiminator.github.io/games/break-turn/) (nothing to install)

![breakturn_title.jpg](documentation/breakturn_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [BreakTurn-1.0.0-x64-setup.exe](binaries/BreakTurn-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Break Turn" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [BreakTurn-1.0.0-x64-portable.zip](binaries/BreakTurn-1.0.0-x64-portable.zip) | Unpack anywhere and start `BreakTurn.exe`. Settings are kept in `BreakTurn-Data` next to it as long as `portable.txt` is there. |
| Linux | [BreakTurn-1.0.0-linux-x86_64.tar.gz](binaries/BreakTurn-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf BreakTurn-1.0.0-linux-x86_64.tar.gz` and start `BreakTurn-1.0.0-linux-x86_64/BreakTurn`. `install-menu-entry.sh` adds it to the games menu. Needs glibc 2.38 or newer. |
| Linux | `BreakTurn-1.0.0-x86_64.flatpak` | Run `flatpak install --user BreakTurn-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.BreakTurn`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `BreakTurn-1.0.0-macos-arm64.zip` | Unpack and move "Break Turn" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

On Linux the game uses OpenGL 3.3, on Windows Vulkan and on macOS Metal. Without a Vulkan driver it starts with OpenGL by itself. The settings switch between both ("Graphics interface"). On weak or older Windows computers OpenGL can be faster; `start-weak-pc.bat` starts with it right away.

# How to Play
## Controls
| Action | Keyboard and mouse | Gamepad |
|:-|:-|:-|
| Steer | mouse or arrow keys | left stick |
| Guns | left button, `Space` | `RT` |
| Rockets (some aircraft) | right button, `F` | `LT` |
| Boost, brake | `W`, `S` | `A`, `B` |
| Evasive roll | `A`, `D` | `LB`, `RB` |
| Cockpit, chase view | `V` | press right stick |
| Next target | `T` | `Y` |
| Keep eyes on the target (hold) | `E` | `X` |
| Look around, behind | `-`, `R` | right stick, press left stick |
| Wingmen: cover me, attack | `1`, `2` | D-pad down, up |
| Pause | `Esc` | `Start` |

`F11` switches between fullscreen and window, `F3` shows the frame rate.

![breakturn_setup.jpg](documentation/breakturn_setup.jpg)

![breakturn_chase.jpg](documentation/breakturn_chase.jpg)

![breakturn_cockpit_spitfire.jpg](documentation/breakturn_cockpit_spitfire.jpg)

![breakturn_cockpit_yak3.jpg](documentation/breakturn_cockpit_yak3.jpg)

![breakturn_cockpit_f4u.jpg](documentation/breakturn_cockpit_f4u.jpg)

![breakturn_fjords.jpg](documentation/breakturn_fjords.jpg)

## Aircraft
| Nation | Aircraft | Top speed | Rockets | Character |
|:-|:-|-:|-:|:-|
| Germany | Messerschmitt Bf 109 G-6 | 640 km/h |  | The Luftwaffe's standard fighter. Climbs very well, turns well, but cannot take much. |
| Germany | Focke-Wulf Fw 190 A-8 | 655 km/h | 2 | Rolls faster than anything else and fires four 20 mm cannon. Loses out in tight turns. |
| Germany | Messerschmitt Bf 110 G-2 | 560 km/h | 4 | Heavy fighter-bomber. Sluggish but tough, with rockets and a rear gunner. |
| Germany | Messerschmitt Me 262 A-1a | 870 km/h | 12 | The first operational jet fighter. Blisteringly fast, four 30 mm cannon, but wide turns. |
| Germany | Messerschmitt Me 163 B Komet | 950 km/h |  | Rocket fighter. Nothing climbs or accelerates like it. Fragile, and its cannon overheat quickly. |
| United Kingdom | Supermarine Spitfire Mk IX | 655 km/h |  | The legend of the Royal Air Force. Agile, fast and forgiving: ideal to start with. |
| United Kingdom | Hawker Hurricane Mk IIC | 545 km/h |  | Slow, but nothing turns tighter. Four 20 mm cannon and a sturdy airframe. |
| United Kingdom | Hawker Typhoon Mk IB | 663 km/h | 8 | Brawny fighter-bomber with 2200 hp, four cannon and eight rockets. Better in a dive than in a turn. |
| United Kingdom | de Havilland Mosquito FB Mk VI | 610 km/h | 8 | The wooden wonder: two engines, concentrated firepower in the nose and eight rockets. |
| United Kingdom | Gloster Meteor F Mk III | 790 km/h |  | The only Allied jet in service. Very fast and stable, but ponderous on the controls. |
| USA | North American P-51 D Mustang | 700 km/h |  | Fast, well balanced and with the best view all around. Keeps its speed in a turn. |
| USA | Republic P-47 D Thunderbolt | 685 km/h | 10 | Seven tons with eight machine guns and ten rockets. Takes more punishment than any other single-engined fighter. |
| USA | Lockheed P-38 J Lightning | 665 km/h |  | Two engines, twin booms, all guns in the nose. Climbs strongly, rolls slowly. |
| USA | Vought F4U-1D Corsair | 670 km/h | 8 | Carrier fighter with bent wings. Fast, quick to roll and armed with eight rockets. |
| USA | Curtiss P-40 E Warhawk | 560 km/h |  | Shark mouth and a rugged airframe. A slow climber, but good in a turning fight. |
| Japan | Mitsubishi A6M5 Zero | 565 km/h |  | Light as a feather: nothing turns tighter. But a few hits are enough to bring it down. |
| Japan | Kawasaki Ki-61-I Hien | 590 km/h |  | Slender fighter with an inline engine. Good in a dive and agile as well. |
| Japan | Nakajima Ki-84 Hayate | 660 km/h |  | The best fighter of the army: fast, a strong climber and agile. |
| Japan | Kawanishi N1K2-J Shiden-Kai | 630 km/h |  | Four 20 mm cannon and combat flaps for tight turns. Tougher than its predecessors. |
| Japan | Kawasaki Ki-45 Toryu | 548 km/h |  | Heavy twin-engined fighter with a 37 mm cannon and a rear gunner. More agile than it looks. |
| Soviet Union | Yakovlev Yak-3 | 650 km/h |  | Small, light and lively. Hard to beat in a turning fight, but thin-skinned. |
| Soviet Union | Lavochkin La-7 | 665 km/h |  | Brute of a radial engine, two cannon above the cowling. Fast and aggressive. |
| Soviet Union | Polikarpov I-16 Type 24 | 525 km/h | 4 | A flying barrel with an open cockpit. Slow, but it rolls and turns like mad. |
| Soviet Union | Mikoyan-Gurevich MiG-3 | 675 km/h | 6 | Long nose, high speed, light guns. Made for quick passes. |
| Soviet Union | Ilyushin Il-2 M Sturmovik | 485 km/h | 8 | A flying tank with eight rockets and a rear gunner. Slow, but almost indestructible. |

The speeds and characters are tuned for a balanced game. They follow the real aircraft only roughly.

![breakturn_p51.jpg](documentation/breakturn_p51.jpg)

![breakturn_p40.jpg](documentation/breakturn_p40.jpg)

![breakturn_p38.jpg](documentation/breakturn_p38.jpg)

![breakturn_f4u.jpg](documentation/breakturn_f4u.jpg)

![breakturn_zero.jpg](documentation/breakturn_zero.jpg)

![breakturn_ki61.jpg](documentation/breakturn_ki61.jpg)

![breakturn_i16.jpg](documentation/breakturn_i16.jpg)

![breakturn_la7.jpg](documentation/breakturn_la7.jpg)

![breakturn_il2.jpg](documentation/breakturn_il2.jpg)

![breakturn_mig3.jpg](documentation/breakturn_mig3.jpg)

![breakturn_spitfire.jpg](documentation/breakturn_spitfire.jpg)

![breakturn_me262.jpg](documentation/breakturn_me262.jpg)

## Tips
- Fire when the small circle in front of the enemy lies inside your gun sight.
- Short bursts keep the guns cool. When they overheat, they fall silent for a while.
- The red frame and the call "Break!" mean that somebody is shooting at you: roll away with `A` or `D`.
- Do not follow a better turner into the circle. Fly on, gain distance and come back.
- Boost is limited and recovers. Keep some of it for the escape.
- Your wingmen follow the last order. "Cover me" helps against a pursuer, "attack" finishes the fight sooner.

![breakturn_victory.jpg](documentation/breakturn_victory.jpg)

## Files
| System | Settings |
|:-|:-|
| Linux | `~/.local/share/wagiminator/breakturn/` (Flatpak: `~/.var/app/io.github.wagiminator.BreakTurn/data/wagiminator/breakturn/`) |
| Windows | `%APPDATA%\wagiminator\breakturn\` (portable version: `BreakTurn-Data` next to the program; the shader cache of the graphics driver stays in `%APPDATA%`) |
| macOS | `~/Library/Application Support/wagiminator/breakturn/` |

![breakturn_settings.jpg](documentation/breakturn_settings.jpg)

![breakturn_controls.jpg](documentation/breakturn_controls.jpg)

# How it Works
The game is made with [Godot](https://godotengine.org/) 4.6 and written in GDScript.

- **Steering by direction:** mouse, stick and keys move a point in the sky. The aircraft banks towards it and pulls, and the guns follow without lagging behind.
- **Flight model:** thrust, drag, climbing and turning cost or gain speed. Everything is calculated in fixed steps without a physics engine, 0.3 ms for ten aircraft.
- **Enemy pilots** choose targets, lead their shots and break off when a turning fight leads nowhere. Only a few of them may shoot at you at the same time, more on the higher levels.
- **Aircraft** are built by a program from four-view sheets: a lofted body, wings from the outline, and paint projected from the views. Each has 3500 to 4700 triangles.
- **Cockpits** come from the same measurements as the outer skin, so frames, walls and board fit the aircraft. The needles show the real values of the flight, with km/h or miles per hour and labels in the language of the nation.
- **Landscape:** heights and one small map per place; the shader adds fields, forest, roads, snow and rock. Trees are planted by rule while you fly. A place needs less than 2 MB.

## Lean Engine
The packages contain a Godot runtime built for games like this one. Physics, navigation, XR, video, network and the import of models at run time are left out, which halves its size. It is packed as `sources/packaging/godot/runtime-*.zip`; `build-runtime.sh` in the same folder builds it from the Godot sources. The macOS version uses the official runtime.

![breakturn_icon.png](documentation/breakturn_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `game/scripts/main.gd` | 122 | start, stage of the menu, graphics options |
| `game/scripts/global.gd` | 211 | settings, input, sound, renderer |
| `game/scripts/battle.gd` | 266 | the fight: teams, guns, rockets, damage, radio |
| `game/scripts/plane.gd` | 219 | an aircraft: flight model, engine, wings, damage |
| `game/scripts/pilot.gd` | 109 | the computer pilots |
| `game/scripts/data.gd` | 83 | all aircraft and nations |
| `game/scripts/cam.gd` | 141 | chase and cockpit camera |
| `game/scripts/cockpit.gd` | 43 | inside of the canopy, instruments |
| `game/scripts/world.gd` | 216 | landscape, sky, clouds, trees, villages |
| `game/scripts/fx.gd` | 150 | tracers, smoke, explosions, sounds in space |
| `game/scripts/hud.gd` | 117 | display in the fight |
| `game/scripts/menu.gd` | 183 | all menus |
| `game/shaders` | 178 | terrain, water, sky, clouds, paint, propeller, tracers |
| `game/dev/bot.gd` | 150 | tests and pictures (not in the packages) |

Folders in `sources`:
- `game`: the Godot project with models, textures, landscapes, sounds, music and fonts
- `packaging/godot`: slim runtime, scripts that build it and fetch the editor
- `packaging/icons`: the icon
- `packaging/windows`, `linux`, `macos`, `flatpak`: installer script, start scripts, Info.plist, Flatpak manifest
- `packaging/files`: licences that go into every package
- `packaging/ci`: build scripts for the packages

# Building
## Play and Change
Download the [Godot 4.6.2](https://godotengine.org/download/archive/4.6.2-stable/) editor (standard version), import `sources/game/project.godot` and press F5. No compiler is needed.

## Packages
| Script | Result |
|:-|:-|
| `packaging/ci/linux.sh` | `dist/BreakTurn-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/BreakTurn-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\BreakTurn-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/BreakTurn-<version>-macos-arm64.zip` with the app bundle |

The scripts download the Godot editor into `build`. Set `GODOT_BIN=/path/to/godot` to use your own on Linux and macOS.

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_BreakTurn`.

## Test Mode
With the editor on the command line, everything after `--` goes to the game:
```
godot --headless --fixed-fps 60 --path game -- --test=fight --nation=ru --craft=0 --against=de --level=1 --seed=7
godot --path game -- --shot=picture.png --nation=us --craft=4 --side=-8,2,-10 --nohud --pre=2
```
| Option | Effect |
|:-|:-|
| `--test=fight` | a whole fight without a picture, flown by a test pilot; prints the result |
| `--test=perf` | turning, top speed and climb of all aircraft |
| `--test=texts`, `--test=pad` | every text against its box; the way through the game with a gamepad |
| `--shot=FILE --page=NAME` | picture of a menu page (`title_page`, `setup`, `settings`, `controls`) |
| `--shot=FILE --pre=SEC` | picture of a fight after so many seconds; `--view=1` cockpit, `--side=X,Y,Z` from beside the aircraft |
| `--nation`, `--against` | `de`, `uk`, `us`, `jp`, `ru` |
| `--craft=0-4`, `--enemies=N`, `--wings=N`, `--level=0-3`, `--place=0-2`, `--hour=0-3` | the settings of the fight |

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- Godot Engine: MIT license; the libraries it uses: see `sources/packaging/files/GODOT-COPYRIGHT.txt`.
- Fonts Saira Stencil One and Barlow Semi Condensed: SIL Open Font License 1.1.
- The names of the aircraft belong to their makers and are used only to describe the historical types.
