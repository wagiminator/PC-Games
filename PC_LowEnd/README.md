# LOW END
LOW END is a collection of seven mini-games for bass players, for Linux, Windows and macOS, in English and German (switch at any time on the title screen or in the options). It is made for someone who plays the electric bass in a band – mostly rock – and wants to practise what the bass does there: lock in with the drummer, know the roots of the chords, walk from one chord to the next, find every note on the neck, hear intervals and chords, build a sound with pedals, and hear what is wrong at the soundcheck. Stars from every game open gigs on bigger and bigger stages – from the rehearsal room to the big festival – and new colours and body shapes for your own bass.

Every game can be played with the mouse, the keyboard or a gamepad. Even better: **plug in your real bass** with a USB guitar cable or an audio interface. Then the games hear what you play (when and which note), there is a tuner with reference tones, and you hear your bass through the pedals and the amp of the game.

- **Lock In** (groove): the band plays a song, the bass part runs towards you on four strings with fret numbers. Play every note on the beat; the kick and snare are shown above, and a groove meter tells whether you push ahead, sit in the pocket or lay back. Six styles: rock in quarters, rock eighths, punk, a classic riff, funk rock and a blues shuffle.
- **Root Notes** (groove): the band plays chord changes – E and A, I-IV-V, G, C and D, pop with a minor chord, all keys. Play the root of each chord on beat one (in one level also the fifth on beat three).
- **Walk the Line** (groove): build a walking bass line, one note per beat, from root, third, fifth, sixth, seventh, octave and the approach note. CHECK it against the rules of a good walking line, PLAY it with the band – from two bars of A to the twelve-bar blues.
- **Fretboard Rush** (neck): a note name appears – find every place it lives on the neck before the clock runs out. Natural notes in the first frets, the whole neck, sharps and flats, quick fire, high up the neck.
- **Ear Trainer** (ear): higher or lower, intervals, major or minor, which open string, play three notes back, find the root of a chord.
- **Pedalboard** (sound): a sound is described and can be heard. Rebuild it with up to four stompboxes – compressor, overdrive, fuzz, octaver, chorus – and the amp, switch between TARGET and YOURS, CHECK how close you are.
- **Soundcheck** (band): the band plays and something is wrong: the guitar or the bass out of tune, a rushing drummer, a hum, too much boom, a wrong note – or nothing at all. Use the faders, MUTE and SOLO of the mixer to find it.
- **Gigs:** stars from all games open six stages. A gig is three Lock In songs in a row in front of a crowd.
- **My bass:** choose the body (classic, offset, bird, short scale), the colour (twelve, most of them won with stars), the pickguard, the fretboard and four or five strings – your bass appears in the games, and with five strings the games use the low B too.
- **The band:** drums, guitar and bass are synthesized while you play (plucked strings, power chords and strummed chords, a drum kit), so every song is new, can change its tempo and can play exactly what you built.
- **Music:** songs for the title, the gigs screen, the workshop and Fretboard Rush.
- **Graphics:** drawn at the resolution of the screen, up to 2560×1440.

![lowend_title.jpg](documentation/lowend_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [LowEnd-1.0.0-x64-setup.exe](binaries/LowEnd-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Low End" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [LowEnd-1.0.0-x64-portable.zip](binaries/LowEnd-1.0.0-x64-portable.zip) | Unpack anywhere and start `lowend.exe`. Settings, stars and your bass are kept in `LowEnd-Data` next to it as long as `portable.txt` is there. |
| Linux | [LowEnd-1.0.0-linux-x86_64.tar.gz](binaries/LowEnd-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf LowEnd-1.0.0-linux-x86_64.tar.gz` and start `LowEnd-1.0.0-linux-x86_64/lowend`. Needs glibc 2.38 or newer. |
| Linux | `LowEnd-1.0.0-x86_64.flatpak` | Run `flatpak install --user LowEnd-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.LowEnd`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `LowEnd-1.0.0-macos-arm64.zip` | Unpack and move "Low End" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. On the first use of the bass input macOS asks for permission to use the microphone. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# Your Bass
Any input the system knows works: a USB guitar cable (a cable with a small sound card in the plug), an audio interface with an instrument input (Hi-Z), or a microphone in front of the amp (that also works, a little less exactly).

1. Plug the cable into the bass and into the computer. On Linux the cable appears as a normal sound input (ALSA, PulseAudio or PipeWire, no driver needed); on Windows and macOS too. Turn the volume knob of the bass up.
2. In LOW END press CONNECT YOUR BASS · TUNER on the title and choose the input. The level meter should move when you pluck a string. If the cable is missing, plug it in and press LOOK AGAIN.
3. Tune with the tuner (the needle, the note name and the deviation in cents; the reference tones E, A, D and G – and B with five strings – play the open strings).
4. HEAR YOURSELF sets how loud your bass comes out of the speakers, through the pedals and the amp of the game. With headphones on the computer you play along with the band like in the rehearsal room.
5. CALIBRATE once: the game plays twelve clicks, you play a note on each one. The game measures how late your notes arrive (the sound card's delay) and takes it into account from then on.

With the bass connected, Lock In, Root Notes, Walk the Line, Fretboard Rush and the Ear Trainer listen to it: the note you play counts, in Lock In and Root Notes also its timing; in Lock In the band's own bass falls silent. In Pedalboard and Soundcheck you hear your bass through the board. The input, the volume and the calibration are kept.

# How to Play
## Controls
LOW END can be played with the mouse. Everything with a button can also be reached with the keyboard (arrow keys move between the buttons, `Enter` presses) or a gamepad (the left stick moves a pointer, A clicks, B goes back). On a fretboard the arrow keys (or `W A S D`, or the D-pad) move a ring and `Space` plays the note under it.

| Action | Keyboard / mouse | Gamepad |
|:-|:-|:-|
| Pause (go on, how to play, main menu) | `Esc` or `P` | Start |
| Full screen / window | `F` or `F11` | |
| Sound off / on | `M` | |
| Language | the button at the top right of the title, or OPTIONS → LANGUAGE | |

## The Games
| Game | How |
|:-|:-|
| Lock In | Press `Space` (or `Enter`, `J`, `F`, the left mouse button, A on the gamepad) when a note reaches the line – or play it on your bass. The first levels forgive more: exact is within 60, 50 or 40 ms, good within 120, 100 or 80 ms and early/late within 180, 150 or 130 ms (styles 1–2, 3–4, 5–6; gigs likewise by stage). With the bass a wrong note counts as wrong, and if all your notes arrive equally late because the input was never calibrated, the game adjusts the timing after a few notes and rates the song again from its start. Three stars from 88 % accuracy. |
| Root Notes | Click the root of the shown chord on the fretboard (or move the ring and press `Space`, or play it on your bass) on beat one. `H` shows or hides where the notes lie on the neck. |
| Walk the Line | Click a beat, then a note of the chord (or keys `1`–`7`); `Backspace` clears a beat, `Tab` goes to the next one. CHECK (`C`) marks what breaks a rule: beat one is the root (R or the octave 8), the note changes on every beat, no big jumps, beat four leads into the next chord (a step away, or its fifth), the approach note (→, a half step next to the next root) belongs on beat four. PLAY (`Space`) lets the band play your line. The fewer checks you need, the more stars. |
| Fretboard Rush | Click every place of the note (or move the ring and press `Space`). A wrong place costs two seconds; a completed note gives a bonus point. With your bass: play the note anywhere. |
| Ear Trainer | Listen, then click the answer (or press `1`–`5`); in the last two levels answer on the fretboard or your bass. `R` plays the question again. Ten questions a round. |
| Pedalboard | Click the name of a slot to choose its pedal (empty → compressor → overdrive → fuzz → octaver → chorus), set the knobs and the amp with – and +, switch pedals on and off. YOURS / TARGET (`T`) switch what you hear; CHECK (`C`) gives the match in percent and tips. Three checks per sound; 90 % ends it at once. |
| Soundcheck | Listen to the band, use the faders (– and +), MUTE and SOLO, then click what is wrong (or `1`–`7`). After the answer the fault is fixed, so you hear the difference. Five rounds. |
| Gigs | Choose a stage you have reached; three songs in a row, the crowd meter follows how well you play. |

## Options and Files
| Option | Effect |
|:-|:-|
| LANGUAGE | English or German (on the first start the language of the system) |
| MUSIC, SOUNDS, BAND | volume of the music, the sounds and the band (in steps of 10 %) |
| NOTE NAMES | sharps (C#, Cis) or flats (Db, Des); German note names use H for B and B for B flat, as taught at school |
| SHARPNESS | auto, 720p or 1440p: the resolution the game is drawn in |
| FULL SCREEN | switches between full screen and window (also `F`) |

Settings, stars and your bass are kept in `settings.txt`:
- Windows: `%APPDATA%\wagiminator\lowend\` (portable version: `LowEnd-Data` next to the program),
- Linux: `~/.local/share/wagiminator/lowend/` (Flatpak: `~/.var/app/io.github.wagiminator.LowEnd/data/wagiminator/lowend/`),
- macOS: `~/Library/Application Support/wagiminator/lowend/`.

Other entries in `settings.txt`: `german=1` (the language), `flats=true`, `stars<game>_<level>=N`, `gig<stage>=N`, `bassShape`, `bassColor`, `bassGuard`, `bassBoard`, `bassFive` (your bass), `inDevice` (the name of the input), `monitor` (hear yourself), `inOffset` (the calibration in frames at 48 kHz), `renderScale=0` (automatic, up to 2560×1440; 1 to 2 fixed), `maxFps=N` (frame limit), `fullscreen=false`.

![lowend_lockin.jpg](documentation/lowend_lockin.jpg)
![lowend_gig.jpg](documentation/lowend_gig.jpg)
![lowend_roots.jpg](documentation/lowend_roots.jpg)
![lowend_walk.jpg](documentation/lowend_walk.jpg)
![lowend_rush.jpg](documentation/lowend_rush.jpg)
![lowend_ear.jpg](documentation/lowend_ear.jpg)
![lowend_pedals.jpg](documentation/lowend_pedals.jpg)
![lowend_soundcheck.jpg](documentation/lowend_soundcheck.jpg)
![lowend_gigs.jpg](documentation/lowend_gigs.jpg)
![lowend_workshop.jpg](documentation/lowend_workshop.jpg)
![lowend_setup.jpg](documentation/lowend_setup.jpg)

# How it Works
## Architecture
LOW END uses the framework of GEOSCOPE: SDL3 for the window, the input and the gamepads, Blend2D for drawing, miniaudio for the sound. `canvas.cpp` is a small layer with the semantics of the HTML canvas on top of Blend2D. The screens are states of a small state machine (`title`, `gigs`, `workshop`, `setup`, `options`, `game0` … `game6`); every game is built on a common frame (`gamestate.cpp`, `kit.cpp`) with the level picker, the pause, the help page and the result. The game runs in fixed steps of 1/60 s. Every text exists in English and German (`L(english, german)`).

## The Sound Engine
LOW END opens its own playback device (48 kHz, 256 frames a period). Its callback mixes miniaudio's engine (songs and sounds), the test input and the band, so everything shares one sample clock: the band knows at which output frame every beat sounds, and with the device latency subtracted the games know which beat the player hears *now*.

The band (`band.cpp`) renders its instruments once at the start: bass notes from MIDI 23 to 72 (fingered and picked) and guitar strings with the Karplus-Strong algorithm (a fractional allpass in the loop keeps them in tune), power chords through a distortion and a cabinet filter, strummed major, minor and seventh chords, and a drum kit from oscillators and noise (kick, snare, ghost notes, hi-hat, ride, crash, toms, sticks). A sequencer plays tracks of events in beats, sample-exact, with swing; up to 96 voices go into five buses (drums, guitar, bass, live bass, clicks) with volume, mute, a small reverb and a soft limiter. The bass bus – the band's bass and the live bass – runs through the effects chain: four pedal slots (compressor, overdrive, fuzz, an octave divider with a sub oscillator, chorus) and an amp with gain and a three-band EQ. For the soundcheck the band can detune the guitar or the bass, let the drummer rush, add a 50 Hz hum or extra boom, or play a wrong note.

`songs.cpp` makes the songs: a chord progression for the style, drums with fills and crashes, the guitar part and the bass part, whose notes get tab positions near the hand.

## Hearing the Bass
`bassin.cpp` opens the capture device (mono, 48 kHz, 256 frames) and writes into a ring buffer. The playback callback reads it back for "hear yourself" (through the effects chain); the main thread analyses it every frame:
- **Onsets:** a new note starts where the signal jumps above everything of the 27 to 63 ms before – longer than one period of the lowest string (B0, 31 Hz), so the slow wave of a low note never looks like a new note – or where the click of the pluck (above 500 Hz) jumps above its own past.
- **Repeated notes:** a note plucked again while the string still rings is hardly louder. But a ringing string repeats itself period by period, and a new pluck breaks that. `lookAgain()` compares the last 5 ms with the signal one period earlier; when they stop matching, the new note starts there, or – if the finger silenced the string first – where the sound comes back.
- **Gate:** three times the quietest moment of the last twenty seconds, between 0.0015 and 0.008, so a quiet cable is heard as well.
- **Pitch:** 12 ms after an onset, the YIN algorithm (cumulative mean normalized difference, threshold 0.15, parabolic interpolation) runs on a copy filtered and decimated to 12 kHz, over 35 ms, for 30 to 420 Hz. The tuner runs YIN on the newest 58 ms.
- **Time:** every capture callback compares how many frames were captured with the output frame of that moment. Callbacks come late or in bursts but never early, so the smallest difference of the last one to two seconds counts. With it a captured sample maps to the heard timeline, minus the calibration – so a note played exactly with the drums lands exactly on the beat.
- **Missed notes:** a note is known 80 ms after it was plucked at the earliest, later with a slow cable. `decidedFrame()` tells up to which moment everything played has been reported; only then does a game call a note missed.

The test mode feeds synthesized plucked notes into the same input (`--bass`), so the whole path from the "string" to the judged note can be tested without a bass; the autoplay of Lock In hits every note exact this way, in all six styles. `LE_FAKE_DELAY=100` lets the notes arrive 100 ms late like a slow cable, `LE_FAKE_JITTER=30` scatters them by up to 30 ms like a human, and `--calibration MS` sets the calibration.

## The Games
- **Lock In** judges every note by the distance between the played beat and the note's beat in seconds; accuracy weighs exact 1, good 0.75, early/late 0.45, wrong 0.25, miss 0. The groove meter averages the last eight offsets.
- **Root Notes** builds a backing track without bass from the chords; a note counts for the chord whose beat one is nearest (0.6 beats before to 1.2 beats after), wrong notes before the right one cost.
- **Walk the Line** works out the note of every beat from the chord (the third is minor in a minor chord; the approach note is a half step below or above the next bar's first note, from the side it comes from) and checks the rules on the whole loop, including from the last bar back to the first.
- **Fretboard Rush** lists every place of the note in the frets of the level.
- **Ear Trainer** plays its questions with the band's instruments.
- **Pedalboard** compares your chain with the target: every pedal of the target that you have (switched on) scores by its knobs, every extra pedal costs, and the amp counts 40 %. The tips name the biggest differences.
- **Soundcheck** sets one fault of the level, mutes it with the channel it belongs to (a hum goes away with the bass), and fixes it after the answer.

## Pictures, Music and Sounds
The fourteen paintings (the rehearsal room, the stage of Lock In, the practice room, the workbench, the blues bar, the floor with the pedals, the front-of-house desk, the bedroom with the bass, the workshop and the five venues of the gigs) were made with [Higgsfield](https://higgsfield.ai/) (image model Nano Banana 3) and are stored as 2560×1440 JPEGs. The four songs (title, gigs, workshop and Fretboard Rush) were generated with ElevenLabs Music (through Higgsfield). The band is synthesized live; the menu sounds, the crowd and the cheering are made by `tools/make_sfx.py`. The bass on the screens is drawn: four body shapes, twelve colours (one of them a sunburst), pickguards, fretboards, four or five strings.

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `main.cpp` | 420 | window, main loop, resolution, full screen, test mode |
| `band.cpp/.h` | 540 | the band: synthesized instruments, sequencer, mixer, effects chain, faults |
| `bassin.cpp/.h` | 444 | the real bass: capture, monitoring, onsets, YIN pitch, tuner, test input |
| `songs.cpp/.h` | 234 | songs from styles, backing tracks, tab positions |
| `lockin.cpp` | 348 | Lock In and the gigs |
| `roots.cpp` | 243 | Root Notes |
| `walk.cpp` | 272 | Walk the Line |
| `rush.cpp` | 167 | Fretboard Rush |
| `ear.cpp` | 243 | Ear Trainer |
| `pedals.cpp` | 246 | Pedalboard |
| `soundcheck.cpp` | 198 | Soundcheck |
| `menus.cpp` | 429 | title, gigs, workshop, bass input with tuner and calibration, options, help pages |
| `draw.cpp` | 220 | the drawn bass, the fretboard, meters |
| `gamestate.cpp`, `kit.cpp` | 209 | the frame of every game: level picker, pause, result, fretboard cursor |
| `common.cpp` | 255 | languages, note names, stars, stages, buttons, gamepad pointer |
| `screens.cpp`, `gfx.cpp` | 250 | text helpers, menus, paintings, effects |
| `audio.cpp/.h` | 369 | the playback device, songs and sounds with miniaudio, clocks |
| `canvas.cpp/.h` | 783 | the canvas layer over Blend2D |
| `input.cpp/.h` | 261 | keyboard, mouse, gamepads |
| `game.h`, `core.h`, `states.h`, `store.*`, `prof.h` | 380 | shared data, helpers, states, settings |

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
./build/lowend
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
| `packaging/ci/linux.sh` | `dist/LowEnd-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/LowEnd-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\LowEnd-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/LowEnd-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_LowEnd`.

## Test Mode
`lowend --test` runs the game without a window and without a sound card in fixed 60 Hz steps (the sound is rendered all the same), saves the last frame and prints the time per frame and what the game reports.

Examples:
```
lowend --test --lang de --state title --shot title.png
lowend --test --state game0 --level 2 --auto --seconds 14
lowend --test --state game0 --level 3 --auto --bass --seconds 30
lowend --test --gig 4 --auto --seconds 150 --shot gig.png
lowend --test --state game2 --level 4 --press Digit1@0.3 --press KeyC@0.8 --seconds 1.5 --shot walk.png
```

| Option | Effect |
|:-|:-|
| `--state S` | screen to start from (`title`, `gigs`, `workshop`, `setup`, `options`, `game0` … `game6`: Lock In, Root Notes, Walk the Line, Fretboard Rush, Ear Trainer, Pedalboard, Soundcheck) |
| `--lang en\|de` | the language (stored in the settings) |
| `--level N` | start the game at level N (otherwise the level picker) |
| `--gig N` | play the gig on stage N |
| `--stars N` | adds N stars (stored in the settings) |
| `--auto` | the game plays itself |
| `--bass` | the autoplay plays through the bass input: synthesized plucks go through onset and pitch detection |
| `--press KEY@sec` | presses a key at that time (`--hold-keys S`: how long it stays down) |
| `--click X,Y@sec`, `--move X,Y@sec` | clicks or moves the mouse at that time |
| `--drag X0,Y0,X1,Y1@sec,dur` | presses the left mouse button at X0,Y0, moves to X1,Y1 in `dur` seconds and lets go |
| `--seed N`, `--scale K`, `--every N` | fixed random numbers, draw at K times 1280×720, draw only every n-th frame |
| `--series S PREFIX`, `--shot frame.png` | save a picture every S seconds, where to save the last frame |
| `--prof` | time per frame of the marked drawing sections |

Environment variables: `LE_AUDIO_WAV=file.wav` records the sound of a test run into a file, `LE_FPS=1` (normal run) prints the drawing time and resolution, `LE_CHECK_TEXT=1` reports every text that had to be shrunk to fit its box, `LE_DEBUG_IN=1` prints every detected onset with its pitch. `--window` starts the normal game in a window instead of full screen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

The libraries keep their own licenses: SDL3 and Blend2D (zlib), miniaudio (public domain / MIT No Attribution), stb_vorbis (public domain / MIT), the fonts Nunito and Cormorant Garamond (SIL Open Font License 1.1) and DejaVu Sans (Bitstream Vera license). The paintings were made with Higgsfield, the songs with ElevenLabs Music.
