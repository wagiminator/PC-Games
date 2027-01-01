# TRAPS & MANNERS
TRAPS & MANNERS is a 3D comedy of thieves and traps for one or two players on Linux, Windows and macOS, in English and German. Lord Barnaby Sett, a badger, and Madame Odette Vair, a stoat, plunder the same party on the same evening. Search the furniture, hide the loot in the laundry hampers and leave surprises for your rival: boxing gloves in drawers, pudding above doors, marbles on the parquet. But mind your manners, the guests are watching. The game is an homage to the 8-bit classic *Spy vs. Spy* (1984).

- **One trap leads to the next:** a boxing glove throws the victim onto the marbles, the marbles send him to the flypaper. Long chains pay best.
- **Eleven traps** for furniture, doors and floors. Four kinds go into your bag of tricks and refill after a while.
- **Manners:** guests see what happens in front of them. Bow to calm them down, slap your rival when nobody is around, and trade poisonous compliments when somebody is. Too much suspicion, and the butler shows you the door.
- **Four places:** Plumley Manor with its secret passage, the rolling S.S. Marmalade, the Museum of Dubious Antiquities and the narrow Truffle Express.
- **Five events:** a power cut, the Charleston, a long speech, a mouse, a game of hide and seek. At eleven the treasure of the house is unveiled, at midnight only hidden loot counts.
- **Four items** to find, from the false moustache to the forged letter.
- **Two players on one screen:** two views while you are in different rooms, one when you meet. Or alone against a rival with three levels of cunning.
- **A season** of four evenings, and a rehearsal that teaches the trade in a minute.
- **The morning paper** prints the photos of the night.
- **English and German**, texts and voices. The game starts in English; change it in the settings.
- Keyboard, mouse or gamepads.

[▶ Play TRAPS & MANNERS in the browser](https://wagiminator.github.io/games/traps-and-manners/) (in English, nothing to install)

![trapsandmanners_title.jpg](documentation/trapsandmanners_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [TrapsAndManners-1.0.0-x64-setup.exe](binaries/TrapsAndManners-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Traps & Manners" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [TrapsAndManners-1.0.0-x64-portable.zip](binaries/TrapsAndManners-1.0.0-x64-portable.zip) | Unpack anywhere and start `TrapsAndManners.exe`. Settings and the season are kept in `TrapsAndManners-Data` next to it as long as `portable.txt` is there. |
| Linux | [TrapsAndManners-1.0.0-linux-x86_64.tar.gz](binaries/TrapsAndManners-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf TrapsAndManners-1.0.0-linux-x86_64.tar.gz` and start `TrapsAndManners-1.0.0-linux-x86_64/TrapsAndManners`. `install-menu-entry.sh` adds it to the games menu. Needs glibc 2.38 or newer. |
| Linux | `TrapsAndManners-1.0.0-x86_64.flatpak` | Run `flatpak install --user TrapsAndManners-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.TrapsAndManners`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `TrapsAndManners-1.0.0-macos-arm64.zip` | Unpack and move "Traps & Manners" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

On Linux the game uses OpenGL 3.3, on Windows Vulkan and on macOS Metal. Without a Vulkan driver it starts with OpenGL by itself. The settings switch between both ("Graphics interface"). On weak or older Windows computers OpenGL can be faster; `start-weak-pc.bat` starts with it right away.

# How to Play
## The Evening
1. **Search** the furniture for loot and useful items. You can carry three pieces.
2. **Hide** the loot in a laundry hamper. Only hidden loot counts at midnight.
3. **Set traps** where your rival will search, walk or open a door.
4. **Keep your countenance.** Searching or setting traps inside the yellow cone of a guest makes you suspicious. A bow calms things down. When the bar is full, you are thrown out for a while, without your loot.
5. **At eleven** the treasure of the house is unveiled in the main room: 1000 pounds for whoever hides it. It is heavy, and everybody sees who has it.

![trapsandmanners_party.jpg](documentation/trapsandmanners_party.jpg)

![trapsandmanners_stars.jpg](documentation/trapsandmanners_stars.jpg)

![trapsandmanners_dark.jpg](documentation/trapsandmanners_dark.jpg)

![trapsandmanners_gala.jpg](documentation/trapsandmanners_gala.jpg)

![trapsandmanners_split.jpg](documentation/trapsandmanners_split.jpg)

## Controls
| Action | Keyboard left | Keyboard right | Gamepad |
|:-|:-|:-|:-|
| Walk, pass doors | `W` `A` `S` `D` | arrow keys | left stick |
| Use: search, hide loot, take, disarm (hold) | `E` | `Enter` | `A` |
| Set the chosen trap | `F` | `.` | `X` |
| Choose a trap | `Q`, `R` | `M`, `,` | `LB`, `RB` |
| Manners: bow, compliment, slap | `Space` | `-` | `B` |
| Sneak and see traps nearby (hold) | left `Shift` | right `Shift` | `LT`, `RT` |
| Use your item | `C` | `L` | `Y` |
| Pause | `Esc` | `Esc` | `Start` |

Alone you can use either side of the keyboard, and the mouse as well: the left button uses, the right button sets a trap, the wheel chooses it. With two gamepads each player gets one; with one gamepad the other player takes the keyboard. `F11` switches between fullscreen and window, `F3` shows the frame rate.

## Traps
| Trap | Place | Effect |
|:-|:-|:-|
| Boxing glove | furniture | sends the searcher flying |
| Soot bomb | furniture | goes off in the face, and being filthy looks suspicious |
| Sneezing powder | furniture | ten seconds of sneezing interrupt everything |
| Whoopee cushion | furniture | harmless, loud and socially fatal |
| Bucket of pudding | door | custard on the head and in the eyes |
| Electric doorknob | door | a shocking welcome |
| Marbles | floor | the victim slides on into whatever comes next |
| Flypaper | floor | holds the feet, hammer the use button to get free |
| Spring board | floor | launches the victim through the ceiling into another room |
| Stink perfume | floor | the guests flee, and everyone knows who it is |
| Croquet mallet | floor | bonk: for a while left is right |

![trapsandmanners_bag.jpg](documentation/trapsandmanners_bag.jpg)

![trapsandmanners_setup.jpg](documentation/trapsandmanners_setup.jpg)

![trapsandmanners_season.jpg](documentation/trapsandmanners_season.jpg)

![trapsandmanners_hideandseek.jpg](documentation/trapsandmanners_hideandseek.jpg)

![trapsandmanners_train.jpg](documentation/trapsandmanners_train.jpg)

## Tips
- New here? Start with "Rehearsal".
- Sneaking is slow, but it shows the traps in the room before you step into them.
- Guests walk into traps too. That is loud, and it can be useful.
- Three slaps, and your rival drops the best piece. That works only without witnesses.
- Answer a poisonous compliment quickly with the same button, and it hits the other one.
- On the ship, wait for the roll before you lay out the marbles.

![trapsandmanners_newspaper.jpg](documentation/trapsandmanners_newspaper.jpg)

![trapsandmanners_german.jpg](documentation/trapsandmanners_german.jpg)

## Files
| System | Settings and season |
|:-|:-|
| Linux | `~/.local/share/wagiminator/trapsandmanners/` (Flatpak: `~/.var/app/io.github.wagiminator.TrapsAndManners/data/wagiminator/trapsandmanners/`) |
| Windows | `%APPDATA%\wagiminator\trapsandmanners\` (portable version: `TrapsAndManners-Data` next to the program; the shader cache of the graphics driver stays in `%APPDATA%`) |
| macOS | `~/Library/Application Support/wagiminator/trapsandmanners/` |

![trapsandmanners_settings.jpg](documentation/trapsandmanners_settings.jpg)

![trapsandmanners_controls.jpg](documentation/trapsandmanners_controls.jpg)

# How it Works
The game is made with [Godot](https://godotengine.org/) 4.6 and written in GDScript.

- **Rules and picture are separate.** `party.gd` simulates the evening in small steps: thieves, guests, traps, suspicion and events. It runs without a picture, so hundreds of evenings can be played for testing.
- **Rooms are built from lists.** `data.gd` describes every room with its size, wallpaper, furniture and doors, `house.gd` builds it. Guests, thieves and the rival's plans use the same lists.
- **The rival** knows only what it could have seen. It remembers furniture it has searched and traps it has walked into, and the higher the level, the better its memory. The spring board and the marbles are set where they fit into a chain.
- **Chains:** every push has a direction and a force. Whoever slides or flies touches everything on the way.
- **Photos:** a small second camera takes a picture shortly after something funny has happened. The four best appear in the newspaper, whose articles are put together from what really happened.
- **Two languages:** the English text is the key, `de.gd` holds the German one. The German voices are recordings of their own.

## Lean Engine
The packages contain a Godot runtime built for games like this one. Physics, navigation, XR, video, network and the import of models at run time are left out, which halves its size. It is packed as `sources/packaging/godot/runtime-*.zip`; `build-runtime.sh` in the same folder builds it from the Godot sources. The macOS version uses the official runtime.

![trapsandmanners_icon.png](documentation/trapsandmanners_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `game/scripts/main.gd` | 218 | start, camera, split screen, photos |
| `game/scripts/global.gd` | 274 | settings, languages, input, sound, graphics options |
| `game/scripts/party.gd` | 510 | the rules of the evening: search, loot, traps, suspicion, events |
| `game/scripts/data.gd` | 116 | traps, loot, items, events, guests and the four places |
| `game/scripts/house.gd` | 297 | builds rooms and furniture, doors, ways between the rooms |
| `game/scripts/thief.gd` | 136 | the two thieves |
| `game/scripts/guest.gd` | 122 | guests and the butler |
| `game/scripts/body.gd` | 100 | common to all figures: walking, falling, sliding, animation |
| `game/scripts/actor.gd` | 44 | loads the figures |
| `game/scripts/eye.gd` | 20 | who sees whom |
| `game/scripts/brain.gd` | 167 | the rival |
| `game/scripts/lesson.gd` | 56 | the rehearsal |
| `game/scripts/hud.gd` | 209 | display in the game, plan of the house |
| `game/scripts/menu.gd` | 186 | all menus |
| `game/scripts/paper.gd` | 87 | the morning paper |
| `game/scripts/fx.gd` | 88 | feathers, stars, custard and smoke |
| `game/scripts/de.gd` | 84 | German texts |
| `game/dev/bot.gd` | 185 | tests and pictures (not in the packages) |

Folders in `sources`:
- `game`: the Godot project with models, textures, sounds, music and fonts
- `packaging/godot`: slim runtime, scripts that build it and fetch the editor
- `packaging/icons`: icon as SVG, framed with `frame.py`
- `packaging/windows`, `linux`, `macos`, `flatpak`: installer script, start scripts, Info.plist, Flatpak manifest
- `packaging/files`: licences that go into every package
- `packaging/ci`: build scripts for the packages

# Building
## Play and Change
Download the [Godot 4.6.2](https://godotengine.org/download/archive/4.6.2-stable/) editor (standard version), import `sources/game/project.godot` and press F5. No compiler is needed.

## Packages
| Script | Result |
|:-|:-|
| `packaging/ci/linux.sh` | `dist/TrapsAndManners-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/TrapsAndManners-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\TrapsAndManners-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/TrapsAndManners-<version>-macos-arm64.zip` with the app bundle |

The scripts download the Godot editor into `build`. Set `GODOT_BIN=/path/to/godot` to use your own on Linux and macOS.

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_TrapsAndManners`.

## Test Mode
With the editor on the command line, everything after `--` goes to the game:
```
godot --headless --fixed-fps 60 --path game -- --test=eve --place=1 --seed=7
godot --path game -- --shot=picture.png --place=0 --at=25 --two
```
| Option | Effect |
|:-|:-|
| `--test=eve` | plays a whole evening without a picture and prints the result (`--place=0-3`, `--seed=N`, `--level=0-2`) |
| `--test=texts`, `--test=pad`, `--test=teach`, `--test=check` | every text against its box; the way through the game with a gamepad; the rehearsal; the four places |
| `--shot=FILE --page=NAME` | picture of a menu page (`title`, `setup`, `kit`, `season`, `rules`, `settings`, `controls`, `pause`) |
| `--shot=FILE --at=SEC` | picture of an evening after so many seconds, `--two` with two players, `--paper` the newspaper |
| `--lang=de` | German |

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- Godot Engine: MIT license; the libraries it uses: see `sources/packaging/files/GODOT-COPYRIGHT.txt`.
- Fonts Limelight, Josefin Sans, Old Standard TT and UnifrakturCook: SIL Open Font License 1.1.
- The figures, places, music and all names are original.
