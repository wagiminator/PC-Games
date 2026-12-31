# TUDO BEM?
TUDO BEM? is a learning game for Brazilian Portuguese for Linux, Windows, macOS and Android tablets. It is made for people who start from zero, and it explains everything **in English or in German**: choose the language in the main menu. Aunt Hilde has left you her old bus and a recipe notebook with eight missing pages; she gave them to friends all over Brazil. To get them back you have to talk to people – and on the way you learn how the country lives, eats and celebrates.

The journey has eight stations: a village in Santa Catarina, São Paulo, Minas Gerais, Rio de Janeiro, the Pantanal, Salvador, Pernambuco, and Belém with a boat on the Amazon. It starts with greetings and ends with plans for the future, by way of prices, family, directions, comparisons, stories in the past, feelings and invitations.

- **Conversations:** 25 scenes with 17 people and spoken Brazilian Portuguese. Listen, then put your answer together from words, or pick the right thing to say. Several answers are correct, and the friendlier one wins more hearts. Every sentence can be heard again, slowly, and with or without the translation.
- **Every word can be tapped:** in the conversations and in the games a tap on a word shows its meaning and its basic form and lets you hear it. If you want to keep it, put it into your notebook; it is then practised like the others.
- **Nine games**, one or two at every station, with three levels each:
  - *Behind the counter:* understand what the guests order in Seu Ivo's bakery, and on the third day add up the prices.
  - *The radio of the bus:* word pairs that sound alike to beginners: *avô* or *avó*, *pão* or *pau*, *caro* or *carro*?
  - *Chico's telephone:* write down telephone numbers, numbers up to 999 and times of day.
  - *Dona Cida's kitchen:* hand over what she asks for, in the right order.
  - *The way to the shop:* left, right, the second street: follow the directions on a map.
  - *Photo safari:* Marina describes an animal of the Pantanal. Which one is it?
  - *Drumming verbs:* hit the drum that belongs to the form before the card has passed.
  - *The missing rhyme:* complete the verses of a *cordel* poet.
  - *The plan for the week:* put what Tainá says into the calendar.
- **Hilde's notebook:** about 350 words, each to be heard, plus your own; practice with spaced repetition: safe words come back after days, shaky ones soon. And eight recipes that can really be cooked, from *pão de queijo* to *moqueca*.
- **Verb tables:** 140 verbs with all persons for today (*falo*), yesterday (*falei*) and the old days (*falava*), each form to be heard, the changing part in colour. The important irregular ones come first, and every verb you put into your notebook has its table, too.
- **Building verbs:** an exercise that asks for the forms in three ways: choose the right form, add the right ending, or fill the gap in a sentence from the conversations. You choose the verbs – your own, the irregular, the regular or all – and the times; what is shaky comes up more often.
- **The sticker album:** 54 stickers with short true stories about the country and its people, from the half-timbered houses of Pomerode to the 295 languages of Brazil.
- **Pictures** in the style of the woodcuts on Brazilian *cordel* booklets, **music** with guitar, cavaquinho, accordion, flute and percussion, played live by a small band inside the program.

![tudobem_title.jpg](documentation/tudobem_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [TudoBem-1.0.0-x64-setup.exe](binaries/TudoBem-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Tudo bem" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [TudoBem-1.0.0-x64-portable.zip](binaries/TudoBem-1.0.0-x64-portable.zip) | Unpack anywhere and start `tudobem.exe`. Progress and settings are kept in `TudoBem-Data` next to it as long as `portable.txt` is there. |
| Linux | [TudoBem-1.0.0-linux-x86_64.tar.gz](binaries/TudoBem-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf TudoBem-1.0.0-linux-x86_64.tar.gz` and start `TudoBem-1.0.0-linux-x86_64/tudobem`. Needs glibc 2.38 or newer. |
| Linux | `TudoBem-1.0.0-x86_64.flatpak` | Run `flatpak install --user TudoBem-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.TudoBem`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `TudoBem-1.0.0-macos-arm64.zip` | Unpack and move the app into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |
| Android 8.1+ | `TudoBem-1.0.0-android.apk` | For tablets with a 64-bit system (arm64). Not in this repository; how to build it: `sources/packaging/android/build/LIESMICH.md`. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
Everything is done by tapping or clicking, so mouse, finger and gamepad work alike.

| Action | Mouse / finger | Keyboard | Gamepad |
|:-|:-|:-|:-|
| Choose and press | click or tap | arrow keys, `Enter` | left stick and A, or D-pad and A |
| Back | the arrow at the top left | `Esc` | B |
| Say the sentence | SAY IT | `Space` | |
| Take the last word back | tap it | `Delete` | |
| Look a word up, put it into the notebook | tap it in a sentence | | |
| Telephone, drums, verbs | tap | `0`–`9`, `Backspace`; `1`–`4`; `1`–`6` | |
| Full screen / window | in the options | `F` or `F11` | |
| Sound off / on | | `M` | |

The scenes open one after the other; a line at the bottom of every station says what comes next. The last conversation of a station brings one of the lost recipes and opens the next station on the map. Up to three hearts per conversation and three stars per level can be won, and everything can be repeated as often as you like. HINT puts the next word in place and costs a little of the hearts.

The buttons DEUTSCH and ENGLISH in the main menu change the language at any time; hearts, stars, stickers and words stay as they are. At the first start the game takes the language of the system: German where that is German, otherwise English. The story is the same in both: you come from Germany, like Aunt Hilde.

Options: volume of voices, music and sounds, the form you use to say thank you (*obrigado* / *obrigada*, which also decides the voice of your answers), sharpness (automatic, 720p, 1440p) and full screen.

Progress and settings are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\tudobem\` (portable version: `TudoBem-Data` next to the program),
- Linux: `~/.local/share/wagiminator/tudobem/` (Flatpak: `~/.var/app/io.github.wagiminator.TudoBem/data/wagiminator/tudobem/`),
- macOS: `~/Library/Application Support/wagiminator/tudobem/`,
- Android: in the app's own folder.

![tudobem_village.jpg](documentation/tudobem_village.jpg)
![tudobem_talk.jpg](documentation/tudobem_talk.jpg)
![tudobem_word.jpg](documentation/tudobem_word.jpg)
![tudobem_station.jpg](documentation/tudobem_station.jpg)
![tudobem_bakery.jpg](documentation/tudobem_bakery.jpg)
![tudobem_ways.jpg](documentation/tudobem_ways.jpg)
![tudobem_safari.jpg](documentation/tudobem_safari.jpg)
![tudobem_drums.jpg](documentation/tudobem_drums.jpg)
![tudobem_rhyme.jpg](documentation/tudobem_rhyme.jpg)
![tudobem_notebook.jpg](documentation/tudobem_notebook.jpg)
![tudobem_verbs.jpg](documentation/tudobem_verbs.jpg)
![tudobem_building.jpg](documentation/tudobem_building.jpg)
![tudobem_recipe.jpg](documentation/tudobem_recipe.jpg)
![tudobem_album.jpg](documentation/tudobem_album.jpg)
![tudobem_map.jpg](documentation/tudobem_map.jpg)

# How it Works
## Architecture
SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `brief`, `karte`, `vila`, `ort`, `talk`, `heft`, `ueben`, `verben`, `album`, `fest`, `optionen`, and one for every game). The game runs in fixed steps of 1/60 s at a logical size of 1280×720 and is drawn at the resolution of the screen, up to 2560×1440.

## Texts
The lessons are plain text files. `data/text` holds them with German explanations, `data/text/en` the same files with English ones. The Portuguese sentences are identical in both, as the recordings belong to them; the hints on pronunciation and grammar are written for the speakers of each language. The labels of the screens stand in the source in both languages: `tr("deutsch", "english")`.


| File | Content |
|:-|:-|
| `station1.txt` … `station8.txt` | the people of a station and the conversations: what is said, what is asked, all accepted answers with their hearts, and what comes back |
| `padaria.txt` | wares, prices and orders of the bakery |
| `ohr.txt` | the word pairs of the radio with their hints |
| `kueche.txt`, `safari.txt`, `trommeln.txt`, `cordel.txt`, `woche.txt` | the tasks of the other games (the numbers and the ways are made up by the program) |
| `woerter.txt`, `glossar.txt` | the words of the notebook; the meaning and the basic form of every word that is spoken |
| `verben.txt` | the verb tables and the sentences with a gap; written by `tools/make_verbs.py` from its list of verbs and `tools/verb_gaps.txt` |
| `rezepte.txt` | the recipes |
| `sticker.txt` | the stickers and their stories |

`{obrigado|obrigada}` holds the masculine and the feminine form, `_` joins words that share one tile. The tiles of a task are made from all accepted answers plus a few wrong words; an answer that is not listed is compared with the closest one, and the game says where the two part. `tools/check_content.py` checks that every line has its recordings and every spoken word a meaning, and that the English files agree with the German ones in everything but the explanations.

## Voices
`data/voice` has one file for every speaker. It holds each sentence and word twice, at normal speed and slowed down without changing the pitch; `index.txt` says where in the file. While somebody speaks, the music steps back. The numbers on the telephone and the directions are put together from recorded parts. `verb.ogg` holds the forms that only occur in the verb tables, at normal speed only.

## Music
The three pieces in `data/music` are scores in plain text, played live from the samples in `data/banks` (nylon guitar, cavaquinho, accordion, flute, percussion).

## Practice
Every word sits in one of six boxes. A right answer moves it one box up and it comes back after 10 minutes, 1, 3, 10 or 30 days; a wrong one sends it back to the first box. Words are asked in three ways: read, heard, or from your own language to Portuguese. Words that the player has added take part in the same way. The verb exercise keeps its own marks, 0 to 5 for every verb and time; the lowest come first.

# Source Code
| File | Content |
|:-|:-|
| `main.cpp` | window, main loop, resolution, full screen, test mode |
| `menus.cpp` | title, letter, map, stations, album, options, progress |
| `talk.cpp` | the conversations |
| `bakery.cpp`, `radio.cpp` | the two games of the first station |
| `games.cpp` | the seven games of the other stations, on one common base |
| `finale.cpp` | the feast at the end |
| `vocab.cpp` | the words of the player, practice boxes, sentences with words that can be tapped |
| `notebook.cpp` | words, practice, recipes |
| `verbs.cpp` | the verb tables in the notebook and the exercise |
| `content.cpp/.h` | reads the text files |
| `ui.cpp`, `gfx.cpp` | paper, buttons, text boxes, focus; pictures |
| `audio.cpp/.h`, `music/` | voices, effects; the band |
| `canvas.*`, `input.*`, `store.*`, `core.h`, `prof.h` | the canvas layer, input, settings, helpers |

Tools: `check_content.py` (recordings, meanings, English against German), `check_glyphs.py` (characters the fonts cannot draw), `make_verbs.py` (writes the verb tables), `make_sfx.py` (sound effects), `tour.sh` (a robot plays everything, every screen is photographed, shrunken texts are reported; `LNG=en` for English).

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
./build/tudobem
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
| `packaging/ci/linux.sh` | `dist/TudoBem-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/TudoBem-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\TudoBem-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/android/build/apk.sh` | the Android package; see `LIESMICH.md` there |
| `packaging/ci/macos.sh` | `dist/TudoBem-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_TudoBem`.

## Test Mode
`tudobem --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame.

```
tudobem --test --state talk --scene lucia --auto --level 2 --seconds 100 --every 6 --shot talk.png
tudobem --test --state padaria --level 3 --auto --seconds 60 --every 6
tudobem --test --state heft --set hearts_lucia=3 --seconds 1 --shot notebook.png
```

| Option | Effect |
|:-|:-|
| `--state S`, `--scene ID`, `--at N` | the screen to start from; the conversation (its name in the station file, for example `lucia`) and its N-th step |
| `--level N`, `--auto` | the level of a game, the station (`--state ort`), or which of the accepted answers the robot gives; the robot plays |
| `--set KEY=VALUE`, `--fem`, `--lang de\|en` | a stored value; the feminine form; the language |
| `--touch` | as on a tablet |
| `--press KEY@sec`, `--click X,Y@sec`, `--move X,Y@sec`, `--drag X0,Y0,X1,Y1@sec,dur` | input at that time |
| `--seed N`, `--scale K`, `--every N`, `--series S PREFIX`, `--shot frame.png` | random numbers, size, draw every n-th frame, pictures |

Environment variables: `TB_AUDIO_WAV=file.wav` records the sound of a test run, `TB_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box. `--window` starts the normal game in a window.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- stb_vorbis: public domain / MIT license.
- Fonts Alfa Slab One and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-AlfaSlabOne.txt`, `data/fonts/OFL-Nunito.txt`); symbols from DejaVu Sans (`data/fonts/LICENSE-DejaVu.txt`).
- Samples of the band: FreePats nylon guitar, steel strings by Jeff Learman, Versilian Studios Chamber Orchestra 2 Community Edition and Versilian Community Sample Library (all CC0).
- Outlines of the map: Natural Earth (public domain).
