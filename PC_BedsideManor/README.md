# BEDSIDE MANOR
BEDSIDE MANOR is an isometric hospital management game for Linux, Windows and macOS, in the spirit of Theme Hospital. Turn empty old buildings into hospitals and cure seven towns of their very strange ailments:
- Personal Raincloud;
- Bulb Nose;
- Disco Fever;
- Teaspoon Syndrome;
- Permafrost;
- the Swallowed Alarm Clock;
- and 25 more.

Put a reception desk in the hall, draw rooms and furnish them, hire doctors, surgeons, nurses, cooks, receptionists and handymen, and keep the patients happy while they wait. This native version is a rewrite of the [browser game](https://wagiminator.github.io/games/bedside-manor/) in C++. It uses the original painted graphics and loudspeaker announcements; the synthesizer that makes its music and sounds was ported to C++ as well.

- Seven hospitals, each one bigger and harder than the last, from Little Mumbling (24 × 18 tiles) to Grand Mumbling (62 × 43).
- A sandbox: no goals, no time limit, every setting up to you, and buildings up to 68 × 47 tiles.
- Easy, normal and hard.
- 21 kinds of rooms, drawn with the mouse, with a door on the wall you choose and furniture you place yourself (or let *Auto* place it):
  - the GP's Office and four diagnosis rooms;
  - nine treatment rooms, from the pharmacy to a giant toaster, a washing machine and a magnet;
  - a ward and an operating theatre;
  - a cafeteria, a training room, toilets, a staff room and a research lab.
- Eleven machines, each with its own animation while it works.
- 31 ailments, each with its own visible signs: a rain cloud over the head, a glowing nose, icicles, a crown, a ringing stomach, or walking upside down …
- Sixteen different patients, among them a pop idol, a girl in black, a champion wrestler, a knight and a sleepwalker.
- Staff with skill, energy, morale and wages:
  - courses, or lessons in your own training room, make them better;
  - doctors can train as psychiatrists and surgeons;
  - tired staff rest in the staff room.
- Patients with health, mood, thirst, hunger and a bladder. They sit on benches, buy drinks, eat in the cafeteria, drop cans, feel sick on the floor, give up and go home – or collapse.
- Faxes that need an answer:
  - emergencies;
  - visits of very important people;
  - epidemics to declare or cover up;
  - pay demands;
  - and from Muddlecombe on, earthquakes.
- The HOSPITAL window:
  - goals and the money of the month;
  - a bank loan;
  - the prices, and a casebook with a price for every ailment;
  - the policy for guessing a cure and for breaks;
  - the research.
- Sound:
  - four synthesized ward songs, played live by the ported synthesizer, one after another;
  - many sound effects;
  - recorded loudspeaker announcements ("Is there a doctor in the house?").
- Mouse and keyboard; the menus also work with a gamepad.
- Sharp on large screens: the game is drawn at the resolution of the screen, up to 2560×1440. The floor is drawn by the graphics card.
- Lean native program:
  - memory: about 130 MB for a busy cottage hospital and up to 190 MB for the biggest hospital at 2560×1440;
  - CPU time per frame: about 2 to 5 ms at 1280×720 and 4 to 9 ms at 2560×1440;
  - no browser engine.

![bedsidemanor_title.jpg](documentation/bedsidemanor_title.jpg)

# Installation
| System | Package | How |
|:-|:-|:-|
| Windows 10/11 | [BedsideManor-1.0.0-x64-setup.exe](binaries/BedsideManor-1.0.0-x64-setup.exe) | Run the installer. It installs for the current user without admin rights and adds "Bedside Manor" to the start menu folder "Games" ("Spiele" on German Windows). Remove it in Settings → Apps. |
| Windows 10/11 | [BedsideManor-1.0.0-x64-portable.zip](binaries/BedsideManor-1.0.0-x64-portable.zip) | Unpack anywhere and start `bedsidemanor.exe`. Settings, the save and highscores are kept in `BedsideManor-Data` next to it as long as `portable.txt` is there. |
| Linux | [BedsideManor-1.0.0-linux-x86_64.tar.gz](binaries/BedsideManor-1.0.0-linux-x86_64.tar.gz) | Run `tar xzf BedsideManor-1.0.0-linux-x86_64.tar.gz` and start `BedsideManor-1.0.0-linux-x86_64/bedsidemanor`. Needs glibc 2.38 or newer. |
| Linux | `BedsideManor-1.0.0-x86_64.flatpak` | Run `flatpak install --user BedsideManor-1.0.0-x86_64.flatpak`, then start it from the menu (Games) or with `flatpak run io.github.wagiminator.BedsideManor`. Built by the GitHub Actions workflow, or locally with `sources/packaging/flatpak/build-flatpak.sh`. |
| macOS 11+ | `BedsideManor-1.0.0-macos-arm64.zip` | Unpack and move "Bedside Manor" into Applications. The app is not notarized, so open it the first time with right click → Open. Built by the GitHub Actions workflow. |

Windows SmartScreen warns about the unsigned installer ("More info" → "Run anyway").

# How to Play
## Controls
| Action | Mouse | Keyboard |
|:-|:-|:-|
| Build, select people, rooms and objects | left click | |
| Draw a room | drag with the left button | |
| Move the view | drag with the right button | `W` `A` `S` `D` or arrows |
| Zoom | wheel | `Q` / `E` |
| Cancel the tool, deselect | right click | `Esc` |
| Turn an object | | `R` |
| Pause the time, speed 1×/2×/3× | the buttons at the top right | `Space`, `1` `2` `3` |
| Save | MENU → Save the game | `F5` |
| Pause window | MENU | `Esc` once the tool, the selection and the tool bar are closed (gamepad: `Start`) |
| Fullscreen / window | | `F` or `F11` |
| Sound on/off | | `M` |

In the menus:
- Up/down (arrows, D-pad or left stick) chooses an entry and left/right changes a value.
- `Enter`, `Space` or `A` confirms; `Esc`, `Backspace` or `B` goes back.
- You can also point and click, and the mouse wheel changes values.

The windows of the game itself (hire staff, the hospital, faxes) are used with the mouse; `Esc` or `B` closes them.

The game starts in fullscreen and remembers whether you chose fullscreen or a window. The main menu has a QUIT entry.

![bedsidemanor_controls.jpg](documentation/bedsidemanor_controls.jpg)

## Getting Started
NEW GAME opens the choice of the hospital and the difficulty. Each hospital is opened by winning the one before; the *Sandbox* card sets up a hospital of your own. The FIRST STEPS list on the left shows the way to a working hospital:

1. Put a Reception Desk in the hall (FURNISH) and hire a receptionist (HIRE STAFF).
2. Build a GP's Office (ROOMS) and hire a doctor.
3. Put benches in the hall for the waiting patients.
4. Build a Pharmacy and hire a nurse.
5. An Examination Room helps the diagnosis.
6. Toilets, a drinks machine or water cooler, and a handyman.

**Building a room.** Pick it, drag a rectangle inside the building, then click one of its walls for the door. Then put in the room's furniture: the pieces it needs are included in the price and marked in the bar. *Auto* places the rest, *Done* opens the room, *Cancel* gives it up with all money back. R turns a piece; a click on a placed piece picks it up again.

![bedsidemanor_furnish.jpg](documentation/bedsidemanor_furnish.jpg)

**The way of a patient.**
1. The patient registers at the reception.
2. A doctor in the GP's Office finds out what is wrong. If the diagnosis is not certain yet, the patient visits a diagnosis room first and comes back.
3. Then the patient needs the right treatment room: no room, no cure, and the patient goes home unhappy.
4. Before an operation the patient rests in a bed on the Ward; then two surgeons at once work in the Operating Theatre. They come when a patient is waiting and go back to other rooms afterwards.
5. While waiting, patients want benches, drinks, plants, magazines, warmth and toilets. Hungry patients walk to the Cafeteria, where a cook serves at the counter, or buy a snack from the machine. Long queues, litter and a missing room make them grumpy; very ill patients can collapse.

Click a patient to see health, mood, thirst, hunger and the need for a toilet; *Treat first* moves the patient to the front of the queue.

![bedsidemanor_preview.jpg](documentation/bedsidemanor_preview.jpg)

![bedsidemanor_theatre.jpg](documentation/bedsidemanor_theatre.jpg)

![bedsidemanor_patient.jpg](documentation/bedsidemanor_patient.jpg)

## Hospitals
| Hospital | Start | Goals | Months | Size and news |
|:-|:-|:-|-:|:-|
| Little Mumbling | $50,000 · reputation 300 | 130 cured · reputation 600 · $110,000 | 12 | 24 × 18 tiles; emergencies, a visitor, the Cafeteria |
| Upper Wobbling | $45,000 · reputation 300 | 180 cured · reputation 650 · $120,000 | 12 | 34 × 22; Research Lab, Heart-o-Meter, Thaw-o-Matic, epidemics, pay demands |
| Muddlecombe | $40,000 · reputation 250 | 260 cured · reputation 700 · $150,000 | 15 | 40 × 28; Bone-o-Rama, Bubble Spa, Ward and Operating Theatre, earthquakes that blow up worn machines |
| Swaying Willows | $45,000 · reputation 300 | 340 cured · reputation 700 · $160,000 | 15 | 46 × 31; Training Room, Spin Doctor |
| Upsidedown Bay | $42,000 · reputation 250 | 370 cured · reputation 720 · $170,000 | 16 | 48 × 33; Gravity Lab |
| Greywash-on-Sea | $40,000 · reputation 250 | 400 cured · reputation 740 · $180,000 | 17 | 50 × 35; Repaint Shop, six rooms to research |
| Grand Mumbling | $60,000 · reputation 250 | 500 cured · reputation 750 · $220,000 | 24 | 62 × 43; every room and every ailment |

The start money changes with the difficulty (×1.3 easy, ×0.8 hard), and so do the patience of the patients, the stream of patients and the praise for a cure.

You lose if one of these happens:
- the bank balance drops below –$10,000;
- the reputation falls under 100 after the first month;
- too many patients collapse: 30 in the first hospital, 16 in the last;
- the time runs out.

The score is the money, 60 per point of reputation and 800 per cured patient, less 2,000 per month played.

![bedsidemanor_newgame.jpg](documentation/bedsidemanor_newgame.jpg)

## Rooms
| Room | Cost | Min. size | Staff | Purpose |
|:-|-:|:-|:-|:-|
| GP's Office | $2,500 | 4 × 4 | doctor | first visit, diagnosis |
| Examination Room | $2,000 | 4 × 4 | doctor | better diagnosis |
| Brain-o-Scope | $6,000 | 5 × 5 | doctor | much better diagnosis |
| Heart-o-Meter | $3,200 | 5 × 5 | doctor | diagnosis on the treadmill, under a big beating heart |
| Bone-o-Rama | $4,500 | 5 × 5 | doctor | diagnosis: the skeleton dances on the screen |
| Pharmacy | $3,500 | 4 × 4 | nurse | Polka Pox, Echo Ears, Jelly Knees, Static Hair, Grumble Tummy, Sniffle Storm, Hiccups de Luxe, Yodelitis |
| Psychiatry | $4,000 | 5 × 4 | doctor (psychiatrist) | Disco Fever, Mirror Mania, Teaspoon Syndrome, Monday-itis, Royal Delusion, Chicken-itis |
| Sunlamp Studio | $5,000 | 5 × 5 | doctor | Personal Raincloud, Foggy Noggin |
| Snoot Shrinker | $6,500 | 5 × 5 | doctor | Bulb Nose, Honking Hooter |
| Thaw-o-Matic | $5,200 | 5 × 5 | nurse | Permafrost, Cold Feet – patients pop out like toast |
| Bubble Spa | $4,200 | 5 × 5 | nurse | Cabbage Aura, Rusty Joints |
| Spin Doctor | $5,600 | 5 × 5 | doctor | Dizzy Spells, Glitter Rash – once round the drum |
| Gravity Lab | $7,000 | 5 × 5 | doctor | Floating Fever, Topsy-Turvy |
| Repaint Shop | $6,200 | 5 × 5 | nurse | Monochrome, Zebra Crossing |
| Ward | $3,800 | 6 × 5 | nurse | beds for patients before an operation |
| Operating Theatre | $9,500 | 5 × 6 | two surgeons | Broken Heart, Swallowed Alarm Clock, Butterflies in the Stomach |
| Toilets | $1,500 | 3 × 4 | – | for everybody |
| Staff Room | $2,000 | 4 × 4 | – | tired staff rest here |
| Cafeteria | $3,600 | 6 × 6 | cook | hot meals for patients, a table for staff on their break |
| Training Room | $3,000 | 5 × 5 | consultant | doctors and nurses learn for free |
| Research Lab | $5,000 | 4 × 4 | doctor | invents rooms, better treatments (not in the first hospital) |

A bigger room costs $60 more for every extra tile. Machines wear out with every treatment and smoke when they are worn; a handyman repairs them. The room window can call the handyman to a machine or replace it: the more often a machine was used, the faster it wears out.

![bedsidemanor_machines.jpg](documentation/bedsidemanor_machines.jpg)

### Equipment
| Item | Cost | For | Effect (counts up to twice per room) |
|:-|-:|:-|:-|
| Filing Cabinet | $150 | GP, examination, brain-o-scope, psychiatry | treatments a little faster |
| Bookshelf | $120 | GP, examination, brain-o-scope, psychiatry, staff room | diagnoses a little more certain |
| Privacy Screen | $90 | GP, examination, brain-o-scope, pharmacy, toilets | patients feel more at ease |
| Wash Basin | $200 | treatment and diagnosis rooms | treatments succeed a little more often |
| Medicine Cabinet | $250 | pharmacy, GP | treatments succeed a little more often |
| Armchair | $200 | staff room, psychiatry | one more seat for tired staff |
| Sofa | $350 | staff room | two more seats for tired staff |
| Table & Chairs | $180 | staff room | staff recover a little faster |
| Coffee Bar | $300 | staff room | staff recover faster |
| Toilet Cubicle | $300 | toilets | one more cubicle, shorter queues |
| Hand Basin | $150 | toilets | patients leave a little happier |
| Arcade Machine | $600 | staff room | staff recover faster |
| Television | $280 | ward, staff room | patients and staff feel more at ease |
| Bed | $500 | ward | one more patient at a time |
| Drip Stand | $120 | ward, theatre | patients are ready a little sooner |
| Sleepy-Gas Machine | $900 | theatre | operations go a little quicker |
| Surgeon's Basin, Instrument Trolley | $600, $350 | theatre | operations succeed a little more often |
| Dining Corner | $400 | cafeteria | three more seats |
| Cake Cabinet | $550 | cafeteria | every meal brings in a bit more |
| School Chair | $60 | training room | one more student |
| Party Skeleton | $250 | training, examination, bone-o-rama, staff room | better lessons and diagnoses |

In the corridors: benches, drinks and snack machines, water coolers, plants, bins, magazine racks, radiators, fire extinguishers, an aquarium and a jukebox (better mood), hand gel (catching ailments spread less) and the founder's statue (reputation and visitors).

## Ailments
| Ailment | Symptom | Cure |
|:-|:-|:-|
| Personal Raincloud | a small, very personal rain cloud follows the patient | Sunlamp Studio |
| Bulb Nose | a glowing nose the size of a pear | Snoot Shrinker |
| Polka Pox | bright green polka dots – usually just loud | Pharmacy |
| Echo Ears | everything is heard twice | Pharmacy |
| Jelly Knees | knees wobble like a pudding on a train | Pharmacy |
| Static Hair | hair on end, crackling | Pharmacy |
| Disco Fever | cannot stop dancing | Psychiatry |
| Mirror Mania | cannot stop looking at the mirror | Psychiatry |
| Grumble Tummy | a stomach that growls back | Pharmacy |
| Teaspoon Syndrome | believes they are a teaspoon | Psychiatry |
| Foggy Noggin | grey fog round the head | Sunlamp Studio |
| Honking Hooter | a nose that honks like a goose | Snoot Shrinker |
| Permafrost | frozen blue, with icicles | Thaw-o-Matic |
| Cold Feet | ice under the slippers | Thaw-o-Matic |
| Floating Fever | hovers above the floor | Gravity Lab |
| Topsy-Turvy | walks on the head | Gravity Lab |
| Dizzy Spells | stars round the head, sways | Spin Doctor |
| Glitter Rash | sparkles everywhere | Spin Doctor |
| Monochrome | all colour has drained away | Repaint Shop |
| Zebra Crossing | black and white stripes | Repaint Shop |
| Cabbage Aura | a warm green smell, two flies | Bubble Spa |
| Rusty Joints | rust all over, squeaks | Bubble Spa |
| Broken Heart | the heart is in two halves | Ward + Operating Theatre |
| Swallowed Alarm Clock | rings at six sharp | Ward + Operating Theatre |
| Butterflies in the Stomach | eleven, and one moth | Ward + Operating Theatre |
| Monday-itis | it is always Monday | Psychiatry |
| Royal Delusion | wears a crown and waves | Psychiatry |
| Chicken-itis | comb, beak and an egg | Psychiatry |
| Sniffle Storm | gale-force sneezing | Pharmacy |
| Hiccups de Luxe | a foot off the ground every time | Pharmacy |
| Yodelitis | answers from the top of a mountain | Pharmacy |

Polka Pox, Echo Ears, Static Hair, Grumble Tummy, Sniffle Storm, Hiccups de Luxe, Glitter Rash and Yodelitis are catching during an epidemic. The stranger ailments only turn up later in the year.

## Running the Hospital
The HOSPITAL window has five pages:
- **Overview:** the goals, the patients and the money of the month.
- **Bank & prices:** a loan of up to $30,000–$100,000 at 1.2 % a month. Prices go from 50 % to 200 %: more money, but fewer patients and less praise.
- **Policy:** how sure the doctors must be before they guess a cure, and when staff take their break.
- **Casebook:** every ailment met so far, what it needs, how many patients were cured or lost, and its own price from 50 % to 200 %. Far above the usual price some patients refuse to pay.
- **Research:** the Research Lab invents the locked rooms first, then makes treatments and diagnosis better, five steps each.

Faxes need an answer:
- **Emergency:** a group of patients with one ailment, a time limit and a bonus.
- **Epidemic:** declare it and pay a fine, or cover it up and cure every infected patient before the health inspector arrives.
- **Pay rise:** refuse, and the member of staff may leave.

A very important visitor looks round now and then. A good mark brings a donation, a bad one a scandal. The marks count:
- clean floors;
- watered plants;
- working machines;
- short queues;
- happy patients.

Awards are handed out once a year for many cures, few failures, clean floors, green corridors and a happy team. Mice move in where the litter stays on the floor; click one to catch it.

![bedsidemanor_hospital.jpg](documentation/bedsidemanor_hospital.jpg)

![bedsidemanor_bank.jpg](documentation/bedsidemanor_bank.jpg)

![bedsidemanor_casebook.jpg](documentation/bedsidemanor_casebook.jpg)

![bedsidemanor_research.jpg](documentation/bedsidemanor_research.jpg)

![bedsidemanor_emergency.jpg](documentation/bedsidemanor_emergency.jpg)

## Staff
| Role | Wage a month | Work |
|:-|-:|:-|
| Doctor | $900–2,300 | GP's Office, diagnosis and treatment rooms, Research Lab; with training also Psychiatry and the Operating Theatre |
| Nurse | $600–1,100 | Pharmacy, Thaw-o-Matic, Bubble Spa, Repaint Shop, Ward |
| Cook | $450–700 | Cafeteria |
| Handyman | $450–600 | repairs machines, waters plants, cleans up cans and puddles; can be told what to do first |
| Receptionist | $400–550 | the reception desk |

New applicants arrive every ten days; wages are paid daily. Doctors are juniors, doctors or consultants by their skill. A course costs $600 per skill star and takes 8 days; the psychiatry course costs $2,500 and the surgery course $3,000, 12 days each. In a Training Room the same lessons are free: students take a school chair, and a consultant (five stars) teaches at the blackboard.

![bedsidemanor_hire.jpg](documentation/bedsidemanor_hire.jpg)

![bedsidemanor_staff.jpg](documentation/bedsidemanor_staff.jpg)

## Sandbox
These can be set:
- the size of the building (small to colossal);
- the start money ($25,000 to $1,000,000) and the reputation;
- how many patients come;
- whether the ailments turn up one by one or all at once;
- whether rooms have to be researched;
- how often emergencies, visitors, epidemics and earthquakes happen;
- pay demands, winter and bankruptcy;
- the difficulty.

The last settings are remembered.

![bedsidemanor_sandbox.jpg](documentation/bedsidemanor_sandbox.jpg)

## Options and Files
The options menu covers:
- music volume
- effect volume
- voice (the announcements) on or off
- fullscreen

Settings, the top 10 hospitals, the last name entered, the hospitals reached and the sandbox settings are stored in `settings.txt`, the saved game in `save.txt`:

| System | Folder |
|:-|:-|
| Linux | `~/.local/share/wagiminator/bedsidemanor/` (Flatpak: `~/.var/app/io.github.wagiminator.BedsideManor/data/wagiminator/bedsidemanor/`) |
| Windows | `%APPDATA%\wagiminator\bedsidemanor\` (portable version: `BedsideManor-Data` next to the program) |
| macOS | `~/Library/Application Support/wagiminator/bedsidemanor/` |

`maxFps=60` in `settings.txt` limits the frame rate on fast displays to save CPU time.

`renderScale=1` (to `2`) sets the resolution of the picture to a fixed 1280×720 times that number. The default, `0`, follows the screen.

![bedsidemanor_options.jpg](documentation/bedsidemanor_options.jpg)

![bedsidemanor_highscores.jpg](documentation/bedsidemanor_highscores.jpg)

![bedsidemanor_pause.jpg](documentation/bedsidemanor_pause.jpg)

## Hidden Cheat
To switch it on:
- keyboard: type `SCALPEL`
- gamepad: press up, up, down, down, left, right, left, right, B, A

A jingle confirms it, and the same input switches it off again. When it is switched on during a game, the hospital gets $100,000; with the cheat on, rooms and furniture can be bought even without the money. The game then counts as cheated: no highscore.

# How it Works
## Architecture
The browser version is written for the HTML canvas and Web Audio. The native version keeps that model, so that the code could be translated almost line by line, and replaces the browser underneath:

| Part | Browser version | Native version |
|:-|:-|:-|
| 2D graphics | HTML canvas | [Blend2D](https://blend2d.com/) behind a small canvas-like layer (`canvas.cpp`); the floor as a texture of the graphics card through SDL |
| Window, keyboard, mouse, gamepads | DOM, Gamepad API | [SDL3](https://libsdl.org/) |
| Music and effects | Web Audio synthesizer | the same synthesizer in C++ (`synth.cpp`) as a node of [miniaudio](https://miniaud.io/) |
| Announcements | MP3 files through audio elements | the same MP3 files, played with miniaudio |
| Speech | Web Speech API (a voice of the operating system) | recorded lines, played with miniaudio |
| Settings, highscores, save | localStorage | `settings.txt` and `save.txt` in the user's data folder |

## Simulation
`sim.cpp` is the game logic of `sim.js`. The numbers and texts of rooms, objects, ailments, staff and hospitals come from `data.js` of the browser version; `tools/export_data.mjs` turns them into `data.inc`. The simulation covers:
- the building with its rooms, walls and doors, and the furniture;
- the paths: one distance field per target tile, made again only when something is built;
- patients, staff and visitors with their needs;
- queues, diagnosis and treatment;
- money, reputation, research, events and goals.

It runs in fixed steps of 1/60 second, as in the browser, once, twice or three times per step for the three speeds.

The results match the browser: a cottage hospital built by the same script and run for 60 days ends with about the same money, reputation and cured patients in both versions:

| Version | Cured | Arrived | Gave up | Money |
|:-|-:|-:|-:|-:|
| browser | 14–30 | 54–60 | 0–18 | $37,389–48,595 |
| native | 14–35 | 54–63 | 0–17 | $39,694–51,194 |

## Rendering
The browser version draws everything into a canvas. The native version draws the same pictures, split in two:
- **The floor.** It is made once and again after building, as in the browser: the floor textures of the corridor, the rooms, the grass and the path, filled in tile space, with a soft shade along the walls. It is kept at 1.5 times the game's scale (a little less for the biggest buildings), with a half and a quarter size copy for zoomed-out views. With a graphics card it is a texture that the graphics card draws under the CPU picture.
- **Everything that stands up.** Blend2D draws it on the CPU with two worker threads, sorted back to front:
  - the walls, cut down in front of the rooms;
  - the doors, the windows and the main entrance;
  - the furniture, the chairs, the cans and the puddles;
  - the people and the signs of their ailments;
  - the interface.

The picture is drawn at the resolution of the screen or window, up to 2560×1440 (the browser version's limit). If drawing a frame takes most of the frame's time, the resolution goes down in steps.

The sprites come from the six painted atlas pages of the browser version. Every frame is cut out once and halved step by step (a mipmap chain); a sprite is drawn from the level just above its size on the screen. People sit exactly on the painted seats and lie flat on couches, with the seat and hip points of the browser version. The eleven machines are drawn in layers (body, patient, front), so that the patient sits behind the glass, in the drum or in the foam, and gears, gloves, heart and skeleton can move while the machine works. Patients who have lost their colours, turned blue, rusty or striped are recoloured copies of their pictures, made when they are first needed.

Measured on a small cloud machine with two cores and no graphics card, the CPU part of a frame takes:
- about 2 ms at 1280×720 and 4 ms at 2560×1440 for a busy cottage hospital;
- about 5 ms and 9 ms for a hospital of 32 rooms and a hundred people, zoomed out;
- more without a usable graphics card (SDL's software renderer), when the CPU draws the floor too.

## Sound
The browser version makes its music and effects with oscillators, noise, filters and envelopes in Web Audio. `synth.cpp` reproduces this engine:
- **Voices:**
  - band-limited oscillators (sine, triangle, and sawtooth and square scaled like Chrome's);
  - noise;
  - biquad filters with the formulas of the Web Audio specification.
- **Automation:** gain, frequency and filter curves with the Web Audio rules for set, linear, exponential and target events.
- **Effects:**
  - the generated noise reverb as an FFT convolution;
  - the echo of the lead voice;
  - Chrome's DynamicsCompressor algorithm with the game's settings.
- **Songs:** the sequencer plays the songs of `sound.js` with their parts, breaks, solos and key changes; the four ward songs play one after another in a shuffled order.

Compared with Chrome, recorded offline with the original code, the title and ward songs and the effects match within 0.1 dB in level, and their loudness envelopes correlate at 0.99.

The loudspeaker announcements are the MP3 recordings of the browser version. As there, they never talk over each other, and the music steps back while they play. The two lines the browser version speaks with the voice of the operating system ("Welcome to Bedside Manor." in the options and the line for a new record) were recorded once with the open [Kokoro](https://github.com/hexgrad/kokoro) speech model (voice `af_heart`) with `tools/make_voice.py`.

## Game Data
The `data` folder holds:
- the six painted sprite atlas pages, the floor textures and the title picture (`img`), converted from WebP to PNG by `tools/export_assets.py`, which also writes the frame, hip, nose and seat tables of `js/sprites.js` to `gen/frames.txt`;
- the loudspeaker announcements (`pa`, 14 MP3 files);
- the two spoken lines (`voice`, with `index.txt`);
- the fonts.

Fonts:
- Fredoka (weight 500, the one the browser picks for the titles) and Nunito, as in the browser version;
- a few symbols (★ ☆ ◂ ▸ ✔ ☺ ☹ → ␣) from DejaVu Sans Bold.

## Changes to the Browser Version
- **Start screen and QUIT.** The game starts straight in the main menu, with the title music; the painted start screen is left out. The main menu has a QUIT entry, so it starts a little higher.
- **Files and voice.** The save is a file instead of localStorage. The two spoken lines are recordings instead of the voice of the operating system.
- **Screen saver.** It is held off everywhere except in the pause window and while the time is paused (the browser version keeps the screen awake all the time while playing).
- **Pause.** The `Start` button of a gamepad opens and closes the pause window.
- **Mouse pointer.** It is larger than the system's and drawn in the game's style (white with a teal stripe).
- **Ticker.** The loudspeaker messages in the ticker show a small drawn loudspeaker instead of the 📢 emoji.

![bedsidemanor_icon.png](documentation/bedsidemanor_icon.png)

# Source Code
| File | Lines | Content |
|:-|-:|:-|
| `src/main.cpp` | 554 | window, main loop with fixed steps, adaptive resolution, the floor on the graphics card, scaling, fullscreen, the mouse pointer, the cheat, frame limiter, timers, test mode |
| `src/canvas.h` `.cpp` | 743 | canvas-like 2D layer on Blend2D: paths, gradients, patterns, composite operations, images, filled and outlined text with fallback symbols |
| `src/core.h` | 73 | helpers: random numbers, interpolation, hash, colour type |
| `src/data.inc` | 128 | the data of objects, rooms, ailments, staff and hospitals, generated from the browser version |
| `src/sim.h` `.cpp` | 2422 | map, walls and rooms, paths, patients, staff, queues, money, reputation, research, events, goals, saving |
| `src/render.h` `.cpp` | 1159 | isometric drawing: the cached floor, walls and doors, furniture, people and their ailments sorted back to front, floating texts, picking, the floor texture of the graphics card |
| `src/game.h` | 74 | the run, interfaces of the modules |
| `src/game.cpp` | 1195 | theme, saving, top bar, tool bar, first steps, goals, info window, hire, staff and hospital windows, casebook, faxes, choice of the hospital, sandbox, building rooms, input, play state, title menu |
| `src/gfx.cpp` | 138 | painted sprites of six atlas pages with mipmaps, recoloured people, floor textures, title picture, seat tables |
| `src/screens.cpp` | 359 | options, controls, highscores, name entry, menus and text helpers |
| `src/test.cpp` | 189 | test scenes and the building script for the test mode |
| `src/synth.h` `.cpp`, `songs.inc`, `sfx.inc` | 952 | the Web Audio synthesizer: parameters, oscillators, filters, voices, reverb, echo, compressor, songs and effects |
| `src/audio.h` `.cpp` | 240 | miniaudio setup, the synthesizer as a node, announcements, spoken lines, volumes |
| `src/input.h` `.cpp` | 217 | keyboard, mouse and gamepad with the browser's key names and the standard button layout |
| `src/store.h` `.cpp` | 76 | settings, highscores, data folder |
| `src/states.h`, `src/prof.h` | 53 | state machine interface, section timer for the test mode |
| `tools/export_assets.py` | 35 | converts the pictures of the browser version and writes the frame tables |
| `tools/export_data.mjs` | 41 | turns `js/data.js` of the browser version into `src/data.inc` |
| `tools/make_voice.py` | 52 | records the two spoken lines with the Kokoro speech model |

Folders in `sources`:
- `data`: game data
- `third_party/miniaudio`
- `packaging/icons`: icon drawn as SVG and framed with `frame.py`
- `packaging/windows`: installer script, resources
- `packaging/flatpak`: manifest, desktop entry, AppStream metadata, build script
- `packaging/macos`: Info.plist
- `packaging/ci`: build scripts for the packages

# Building
## Program
You need [CMake](https://cmake.org/) 3.16 or newer, a C++17 compiler and git. SDL3 and Blend2D are used if CMake finds them; otherwise they are downloaded from GitHub and built along. miniaudio is included.

**Linux** (Debian/Ubuntu; other distributions have packages with similar names):
```
sudo apt install build-essential cmake ninja-build git pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
  libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev
cd sources
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/bedsidemanor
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
| `packaging/ci/linux.sh` | `dist/BedsideManor-<version>-linux-x86_64.tar.gz` and the Flatpak (skip the Flatpak with `NO_FLATPAK=1`) |
| `packaging/flatpak/build-flatpak.sh` | builds the Flatpak (freedesktop runtime 25.08), installs it for the current user and writes `dist/BedsideManor-<version>-x86_64.flatpak`; needs `flatpak` and `flatpak-builder` |
| `packaging/ci/windows.ps1` | `dist\BedsideManor-<version>-x64-setup.exe` (NSIS) and `-x64-portable.zip` |
| `packaging/ci/macos.sh` | `dist/BedsideManor-<version>-macos-arm64.zip` with the app bundle |

The GitHub Actions workflow [build](../.github/workflows/build.yml) runs all of them on GitHub's machines and commits the packages into `binaries`: Actions → build → Run workflow → `PC_BedsideManor`.

## Test Mode
`bedsidemanor --test` runs the game without a window in fixed 60 Hz steps, saves the last frame and prints the time per frame. The test mode draws everything on the CPU. It can start from any screen or hospital, and a script can build a hospital.

Examples:
```
bedsidemanor --test --scene 1 --days 25 --cam 14,13,1.6 --seconds 1 --shot hospital.png
bedsidemanor --test --scene 1 --days 60 --seed 3 --seconds 0.1 --shot frame.png
bedsidemanor --test --level 1 --click 74,657@0.5 --click 63,580@0.8 --drag 704,216,704,312@1.2 --seconds 2 --shot room.png
```

| Option | Effect |
|:-|:-|
| `--state` | screen to start from (`title`, `options`, `controls`, `highscores`, `intro`, `play`) |
| `--level N`, `--sandbox` | starts hospital N (1–7) or a sandbox (size 0–5 from `BM_SANDBOX_SIZE`) |
| `--scene N` | 1: the cottage hospital of `test.cpp` at Little Mumbling, 2: and a room under construction, 3 and 4: the machines at work, 5 and 6: people with all ailments, 7: a big hospital with every kind of room (`BM_EVENTS=1` for emergencies and other events), 8: the same with a class in the training room, 9: rows of full benches, to check who is drawn in front of whom |
| `--days D` | runs the hospital for D game days first, without drawing; every fax is answered with yes (`BM_KEEPFAX=1` stops at the first fax) |
| `--speed N` | 0 (pause), 1, 2 or 3 |
| `--cam I,J,Z` | the view: tile and zoom |
| `--select WHAT`, `--cat C`, `--tool KIND:TYPE`, `--modal KIND[:TAB]`, `--quake` | set before the last half second: a selection (`patient`, `doctor`, `room:gp`, `obj:plant` …), a category of the tool bar, a tool, a window, the shaking of an earthquake |
| `--cheat` | the cheat is on |
| `--seed N` | fixed random numbers, so that a run can be repeated |
| `--press KEY@sec` | presses a key at that time (for example `Escape@3`); `--hold SEC` keeps the keys down that long |
| `--click X,Y@sec`, `--move X,Y@sec`, `--drag X0,Y0,X1,Y1@sec` | clicks, moves or drags the mouse at that time |
| `--song NAME`, `--sfx NAME@sec,...` | plays a song or effects (to record them) |
| `--scale S` | resolution 1280×720 times S |
| `--prof` | prints the time of the parts of a frame |
| `--every N` | draw only every n-th frame |
| `--shot frame.png` | where to save the last frame |

Environment variables:
- `BM_AUDIO_WAV=file.wav` records the sound of the test run into a file.
- `BM_SAY_LOG=1` prints every spoken line and announcement.
- `BM_TESTGPU=1` leaves the floor out as with a graphics card, to time the CPU part of a frame.
- `BM_NOGPU=1` keeps the normal game from using the graphics card for the floor.

`--window` starts the normal game in a window instead of fullscreen.

# License
![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under Creative Commons Attribution-ShareAlike 3.0 Unported License.
(http://creativecommons.org/licenses/by-sa/3.0/)

- SDL3 and Blend2D: zlib license.
- miniaudio: public domain / MIT No Attribution.
- Fonts:
  - Fredoka and Nunito: SIL Open Font License 1.1 (`data/fonts/OFL-Fredoka.txt`, `data/fonts/OFL-Nunito.txt`).
  - DejaVu Sans Bold (symbols only): Bitstream Vera license (`data/fonts/LICENSE-DejaVu.txt`).
- Spoken lines: recorded with the Kokoro speech model (Apache License 2.0).
