// NOT TIRED: the hundred rooms. Seven floors with fourteen each (the seventh is a game between, the last one belongs to the big one), and two on the roof.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "play.h"

namespace GM {
/* picture of the room, board, the boards in five rows from top to bottom (columns of 40 pixels, 0 to 31; m: mirrored as well), the children (small letters only for two players), what else is in the room:
   T thirsty, S scared, D defiant, W twins, H hero, P potty, M mummy, V hide and seek, N sleepwalker, G noise
   t/k col.row trampoline, drum; l row: a train; x/y row: boards that come and go with the music; c row: boards that break; h row:a-b:columns:seconds, v row:a-b:rows:seconds: boards that travel;
   w> w< w~ wind, s soap on the floor, f big bubbles to ride on, g little weight, d dark */
const Level LEVEL[LEVELS] = {
  {11, 1, "10-21/m3-11/10-21/m4-11/0-31", "TTTt", "", "Just one yawn. Well, maybe three.", "Nur ein Gähner. Na gut, drei."},
  {12, 4, "m6-13/13-18/m2-10/m9-14/m0-8 12-19", "TTSt", "", "Who put the spoons to bed?", "Wer hat die Löffel ins Bett gebracht?"},
  {13, 3, "m0-6/m8-14/m0-6/m8-14/m0-13", "WWSTt", "", "Forty shoes, and nobody tired.", "Vierzig Schuhe, und keiner müde."},
  {14, 2, "3-24/7-28/3-24/7-28/3-28", "DTSd", "", "The jam jar was full at bedtime.", "Das Marmeladenglas war vorhin noch voll."},
  {15, 5, "12-19/m0-8/11-20/m3-10/m0-11", "DWWSTd", "", "Five more minutes, says the book.", "Noch fünf Minuten, sagt das Buch."},
  {11, 5, "12-19/m6-11/m2-8 13-18/m0-5 10-21/0-31", "TTDSt", "", "The armchair is asleep already.", "Der Sessel schläft schon."},
  {14, 4, "", "", "R", "Dream rain", "Traumregen"},
  {12, 1, "m1-6 13-18/m7-12/m1-6 13-18/m7-12/0-31", "TSDWWs", "", "Something is rattling in the cutlery.", "Da klappert was im Besteckkasten."},
  {13, 4, "m1-9/m5-13/9-22/m3-10/m0-12", "DDTWWt", "", "Somebody is wearing my slippers.", "Jemand hat meine Puschen an."},
  {14, 3, "m2-12/14-17/m3-10/12-19/0-31", "SSSDTt", "", "There is a human behind the flour!", "Hinterm Mehl sitzt ein Mensch!"},
  {15, 2, "2-29/2-7 12-29/2-17 22-29/2-7 12-29/0-31", "WWDTTs", "", "Chapter seven: nobody sleeps.", "Kapitel sieben: Keiner schläft."},
  {11, 4, "m0-9/11-20/m0-9/11-20/m0-9 12-19", "DDTWWt", "", "The clock says: late.", "Die Uhr sagt: spät."},
  {13, 5, "4-27/m0-5/6-25/m1-7/0-31", "DDSSWWTd", "", "Coats can see everything.", "Mäntel sehen alles."},
  {15, 6, "-/m4-11/-/m0-7/0-31", "", "B0", "“One more story!”", "„Noch eine Geschichte!“"},

  {21, 21, "m2-10/12-19/m2-10/-/0-31", "HTTt", "t8.4 t23.4", "Who left the trampoline here?", "Wer hat das Trampolin hier stehen lassen?"},
  {22, 24, "m1-9/11-20/m1-9/12-19/0-31", "HTTSt", "l4", "All aboard for bed!", "Alles einsteigen, Richtung Bett!"},
  {23, 23, "12-19/m4-10/12-19/m1-8/0-31", "HHSTs", "t15.4", "The curtain falls. The children do not.", "Der Vorhang fällt. Die Kinder nicht."},
  {24, 24, "m1-5 14-17/m1-9/13-18/m1-9/0-31", "HDTTd", "t15.4", "This castle has no bedroom.", "Dieses Schloss hat kein Schlafzimmer."},
  {25, 25, "m3-12/14-17/m3-12/14-17/m0-12", "HHWWDt", "", "Even the armour has pyjamas.", "Sogar die Rüstung hat einen Schlafanzug."},
  {21, 26, "m0-7/m9-14/m0-7/m9-14/0-31", "HTDSSt", "l4", "The rocking horse needs a rest.", "Das Schaukelpferd braucht eine Pause."},
  {22, 22, "", "", "K", "Pillow fight!", "Kissenschlacht!"},
  {23, 26, "10-21/12-19/m2-9 13-18/-/0-31", "HHTWWs", "t5.4 t26.4", "Applause! No, please, not now.", "Applaus! Nein, bitte nicht jetzt."},
  {24, 22, "m2-8/10-21/m2-8/10-21/m0-6 9-22", "HDDSTt", "h2:13-18:3:6", "Somebody has to tidy this up. Tomorrow.", "Das muss noch wer aufräumen. Morgen."},
  {25, 23, "m0-4 9-22/m6-11/m0-4 14-17/m6-11/0-31", "HHDWWs", "l4", "The mirror is yawning back.", "Der Spiegel gähnt zurück."},
  {21, 24, "13-18/m7-11/m1-6/m7-11/0-31", "HHHSTd", "t3.4 t28.4", "Three heroes, and no one to save.", "Drei Helden, und keiner zu retten."},
  {22, 25, "m3-11/-/7-24/-/0-31", "HHDDWWt", "t4.4 t27.4 t15.2", "Next stop: dreamland.", "Nächster Halt: Traumland."},
  {23, 22, "m1-10/13-18/m1-10/13-18/0-31", "HHHDTSs", "l4", "The puppets are tired of the strings.", "Die Puppen haben die Fäden satt."},
  {24, 21, "-/m2-8/13-18/m2-8/0-31", "", "B1", "“I still have to save the world!”", "„Ich muss noch die Welt retten!“"},

  {31, 31, "12-19/m2-9/11-20/m3-10/0-31", "PTTt", "s", "Mind the soap!", "Vorsicht, Seife!"},
  {32, 32, "m1-8/10-21/m1-8/10-21/0-31", "PPSTt", "f", "Where do the other socks go?", "Wohin verschwinden die zweiten Socken?"},
  {33, 33, "m4-13/-/m2-12/-/0-31", "PTDSt", "f v2:14-17:1:6", "Somebody sings under the shower.", "Jemand singt unter der Dusche."},
  {34, 34, "m0-7/10-21/m0-7/9-22/m0-9", "PPWWTt", "s", "No running at the pool. No yawning either.", "Am Becken nicht rennen. Und nicht gähnen."},
  {35, 35, "13-18/m6-12/m0-5 13-18/m6-12/0-31", "PDDTTs", "s", "One wash, one cut, one goodnight kiss.", "Waschen, schneiden, Gutenachtkuss."},
  {31, 36, "m0-9/11-20/m0-9/11-20/m0-9 12-19", "PPHSTt", "f", "The duck is not tired either.", "Die Ente ist auch nicht müde."},
  {34, 33, "", "", "R", "Dream rain", "Traumregen"},
  {32, 33, "m2-7 12-19/-/m2-7 12-19/-/0-31", "PHDSSt", "f v1:9-10:1:5 v1:21-22:1:5", "At forty degrees, spin slowly.", "Bei vierzig Grad, sanft schleudern."},
  {33, 31, "3-28/-/3-12 19-28/-/0-31", "PPDWWt", "f v2:14-17:1:7", "The water is asleep. Nearly.", "Das Wasser schläft. Fast."},
  {34, 35, "m1-6 14-17/m8-12/m1-6 14-17/m8-12/m0-12", "PPPTTHs", "s", "The sea monster has a swim ring.", "Das Seeungeheuer hat einen Schwimmreifen."},
  {35, 32, "m3-9/12-19/m3-9/12-19/0-31", "PHHDSTt", "s f", "Curlers on, lights off.", "Lockenwickler rein, Licht aus."},
  {31, 34, "10-21/m1-8/10-21/m1-8/m0-6 10-21", "PPDWWSt", "s f", "Who pulled the plug?", "Wer hat den Stöpsel gezogen?"},
  {33, 36, "m0-5 9-22/-/m0-5 9-22/-/0-31", "PPPHDTd", "f v1:6-8:1:4 v1:23-25:1:4", "Last one out turns off the tap.", "Wer zuletzt geht, dreht den Hahn zu."},
  {34, 31, "-/m3-10/-/m0-6/0-31", "", "B2 s", "“Just one more dive!”", "„Nur noch einmal tauchen!“"},

  {41, 41, "12-19/m2-9/12-19/m2-9/0-31", "MTTt", "k15.4", "On the beat, please. And then to bed.", "Im Takt, bitte. Und dann ins Bett."},
  {42, 42, "m1-9/11-20/m1-9/11-20/0-31", "MSTTs", "x1 y3", "May I have this yawn?", "Darf ich um diesen Gähner bitten?"},
  {43, 43, "m4-11/m0-5 13-18/m7-12/m0-5 13-18/0-31", "MMPTt", "k10.4 k21.4", "The organ is holding its breath.", "Die Orgel hält die Luft an."},
  {44, 44, "2-14 19-29/6-24/2-11 16-29/8-22/0-31", "MDDSTt", "", "The double bass is snoring already.", "Der Kontrabass schnarcht schon."},
  {45, 45, "m6-13/-/m2-9 13-18/-/0-31", "MMHWWt", "k5.4 k26.4 k15.2", "Encore! No. No encore.", "Zugabe! Nein. Keine Zugabe."},
  {41, 46, "m0-7/10-21/m0-7/10-21/m0-7 10-21", "MPPDTs", "x1 y3", "Scales up, eyelids down.", "Tonleiter rauf, Augenlider runter."},
  {42, 43, "", "", "K", "Pillow fight!", "Kissenschlacht!"},
  {42, 46, "m2-12/14-17/m2-12/14-17/0-31", "MMHDSt", "x1 y3 k8.4 k23.4", "Half the house. Half asleep.", "Das halbe Haus. Halb im Schlaf."},
  {43, 41, "9-22/m2-7/9-22/m2-7/0-31", "MMWWDt", "y2 k15.4", "Who is pumping the bellows?", "Wer tritt da die Bälge?"},
  {44, 45, "m1-5 13-18/m7-11/m1-5 13-18/m7-11/0-31", "MHHPDSt", "k15.4", "That was not me, that was the tuba.", "Das war nicht ich, das war die Tuba."},
  {45, 42, "4-27/-/4-27/-/0-31", "MMDDHTs", "k2.4 k29.4 k5.2 k26.2", "Four drums, no lullaby.", "Vier Trommeln, kein Schlaflied."},
  {41, 44, "m3-10/12-19/m3-10/12-19/m0-11", "MMPPSSt", "x1 y3", "The metronome says tick. Only tick.", "Das Metronom sagt tick. Nur tick."},
  {43, 46, "m0-6 12-19/m7-11/m0-6 12-19/m7-11/0-31", "MMDWWHPt", "x1 y3", "Forty pipes, and one of them whistles.", "Vierzig Pfeifen, und eine davon pfeift."},
  {45, 45, "-/m2-9/12-19/m2-9/0-31", "", "B3", "“But I have to practise!”", "„Ich muss doch noch üben!“"},

  {51, 51, "11-20/m2-9/11-20/m2-9/0-31", "VTTt", "", "That plant just giggled.", "Die Pflanze da hat gekichert."},
  {52, 52, "m2-10/12-19/m2-10/12-19/0-31", "VSTTs", "w~", "Somebody left the window open.", "Da hat wer das Fenster offen gelassen."},
  {53, 53, "m0-8/10-21/m3-9/11-20/0-31", "VVDTt", "", "Five pots, and two of them blink.", "Fünf Töpfe, und zwei davon blinzeln."},
  {54, 54, "m3-8 13-18/-/m3-8 13-18/-/0-31", "VHHSTt", "v1:10-11:1:5 v1:20-21:1:5", "The birds went to bed hours ago.", "Die Vögel sind längst im Bett."},
  {55, 55, "12-19/m6-10/m1-5/m6-10 13-18/0-31", "VVMTTt", "", "Do not eat the night light.", "Das Nachtlicht bitte nicht essen."},
  {51, 56, "m1-12/-/m1-12/-/0-31", "VPDWWt", "w~ v1:14-17:1:6 h3:13-16:5:7", "The palm tree is fanning itself.", "Die Palme fächelt sich Luft zu."},
  {55, 53, "", "", "R", "Dream rain", "Traumregen"},
  {52, 55, "10-21/m3-8/12-19/m3-8/m0-10", "VVMDSt", "w>", "The roses have closed for today.", "Die Rosen haben schon geschlossen."},
  {53, 51, "m1-7 12-19/m8-11/m1-7 12-19/m8-11/0-31", "VVHPTTs", "", "Water twice, yawn once.", "Zweimal gießen, einmal gähnen."},
  {54, 52, "5-26/m0-4/6-25/m0-5/0-31", "VVMMDDt", "w~", "All the cages are empty. Good.", "Alle Käfige sind leer. Gut so."},
  {55, 53, "m2-7 14-17/m9-12/m2-7 14-17/m9-12/0-31", "VVHHWWt", "t3.4 t28.4", "It is raining spores. Achoo.", "Es regnet Sporen. Hatschi."},
  {51, 54, "m4-12/14-17/m4-12/14-17/m0-12", "VVPPMSd", "w<", "Something in the jungle needs the loo.", "Im Dschungel muss jemand mal."},
  {53, 56, "m0-9/-/9-22/-/0-31", "VVVDDHMt", "h1:11-14:5:5 v3:4-7:1:5 v3:24-27:1:6", "Everybody hides, nobody seeks.", "Alle verstecken sich, keiner sucht."},
  {52, 52, "-/m3-9/-/m0-6/0-31", "", "B4", "“I still have to water the flowers!”", "„Ich muss noch die Blumen gießen!“"},

  {61, 61, "11-20/-/m2-10/-/0-31", "NTTt", "g", "Shhh. Do not wake the sleepwalker.", "Psst. Den Schlafwandler nicht wecken."},
  {62, 62, "m1-8/12-19/-/m5-12/0-31", "NSTTs", "g", "Saturn has lost a ring.", "Der Saturn vermisst einen Ring."},
  {63, 63, "9-22/-/m0-8/12-19/m0-12", "NNDTt", "g h1:3-6:2:6 h1:25-28:2:6", "You are here. Somewhere.", "Sie sind hier. Irgendwo."},
  {64, 64, "m2-9/-/11-20/m1-6/0-31", "NVVTTt", "g w~", "Tonight: light yawns from the west.", "Heute Nacht: leichtes Gähnen aus West."},
  {65, 65, "m4-9/13-18/-/m3-10/0-31", "NHHDSt", "g t15.4", "Countdown: three, two, zzz.", "Countdown: drei, zwei, zzz."},
  {61, 66, "m0-6/10-21/m0-6/-/0-31", "NMPTTs", "g h3:13-18:5:7", "The moon is looking back.", "Der Mond guckt zurück."},
  {62, 61, "", "", "K g", "Pillows in space!", "Kissen im All!"},
  {62, 64, "12-19/-/m3-8 14-17/-/m0-11", "NNDWWt", "g v1:10-11:1:5 v1:20-21:1:5", "Count the planets. Slowly.", "Zähl die Planeten. Ganz langsam."},
  {63, 65, "m1-9/11-20/-/m1-9/0-31", "NVMHSt", "g", "Here be dragons. In pyjamas.", "Hier wohnen Drachen. Im Schlafanzug."},
  {64, 62, "m3-12/-/m3-12/-/0-31", "NNPPDDt", "g w~", "The barometer is falling asleep.", "Das Barometer fällt. In den Schlaf."},
  {65, 64, "m0-5 13-18/-/m7-12/-/0-31", "NHHMWWs", "g f", "To the moon and straight back to bed.", "Zum Mond und gleich wieder ins Bett."},
  {61, 63, "7-24/-/m0-6 13-18/-/m0-13", "NNVVDSt", "g", "A wish for every shooting star: quiet.", "Ein Wunsch je Sternschnuppe: Ruhe."},
  {65, 61, "m2-6 13-18/m8-11/-/m4-11/0-31", "NNMDHHt", "g h2:14-17:5:6", "The cardboard rocket leaks dreams.", "Die Papprakete verliert Träume."},
  {61, 62, "-/m2-8/-/12-19/0-31", "", "B5 g", "“Just once more to the moon!”", "„Nur noch einmal zum Mond!“"},

  {71, 71, "10-21/m2-9/10-21/m2-9/0-31", "GTTt", "d", "Nobody has been up here for years.", "Hier oben war jahrelang keiner."},
  {72, 72, "m1-7/-/m1-7/-/0-31", "GSTDt", "h1:12-17:3:6 h3:12-17:3:7", "So this is where the time goes.", "Hier also vergeht die Zeit."},
  {73, 73, "m4-12/14-17/m4-12/14-17/0-31", "GGTWWt", "d c1 c3", "Nine mirrors, eighteen dormice.", "Neun Spiegel, achtzehn Bilche."},
  {74, 74, "m0-6 12-19/m8-11/m0-6 12-19/m8-11/0-31", "GHHDSt", "d", "The bats have gone out to work.", "Die Fledermäuse sind zur Arbeit."},
  {75, 75, "m2-9/11-20/m2-9/11-20/0-31", "GMMPTTs", "t6.4 t25.4", "So many pillows, and no one lies down.", "So viele Kissen, und keiner liegt."},
  {71, 76, "m3-12/14-17/3-28/-/0-31", "GGDDNTt", "d v1:0-2:1:7 v1:29-31:1:7 v3:0-2:1:6 v3:29-31:1:6", "Grandma’s trunk just coughed.", "Omas Koffer hat gehustet."},
  {75, 71, "", "", "R", "Dream rain", "Traumregen"},
  {72, 74, "9-22/m3-7/9-22/m3-7/m0-9 12-19", "GVVHMt", "c0 c2", "Tick. Tock. Crack.", "Tick. Tack. Knack."},
  {73, 72, "m1-5 12-19/m7-10/m1-5 12-19/m7-10/0-31", "GGPPWWs", "d x1 y3", "The one in the mirror yawned first.", "Der im Spiegel hat zuerst gegähnt."},
  {74, 73, "m3-9 14-17/-/m3-9 14-17/-/0-31", "GGHHMSt", "d v1:11-12:1:4 v1:19-20:1:5", "Hanging upside down is not sleeping.", "Kopfüber hängen ist nicht schlafen."},
  {75, 71, "m0-10/13-18/m0-10/13-18/m0-10 13-18", "GDDVVMt", "c1 c3", "Quilts up to the ceiling.", "Steppdecken bis unters Dach."},
  {72, 75, "10-21/m1-8/10-21/m1-8/0-31", "GGNHHDPt", "d k5.4 k26.4", "It is always a quarter to bed here.", "Hier ist es immer kurz vor Bett."},
  {74, 76, "6-25/m1-5/6-25/m1-5/0-31", "GGGDWWMSt", "d w~", "There was a noise. There really was.", "Da war ein Geräusch. Wirklich."},
  {71, 72, "-/m2-9/12-19/m2-9/0-31", "", "B6 d", "“Booo! Are you scared?”", "„Buuuh! Hast du Angst?“"},

  {81, 76, "m1-8/11-20/m1-8/11-20/m0-12", "HPMVNGDTst", "w~", "Everybody who climbed out of the window.", "Alle, die aus dem Fenster geklettert sind."},
  {82, 6, "12-19/m2-9/11-20/m3-10/0-31", "", "B7", "“I’m awake already!”", "„Ich bin schon wach!“"}};

static const char* const ROOMNAME[8][5][2] = {
  {{"The Parlour", "Die Stube"}, {"The Kitchen", "Die Küche"}, {"The Hall", "Der Flur"}, {"The Pantry", "Die Speisekammer"}, {"The Library", "Das Bücherzimmer"}},
  {{"The Playroom", "Das Spielzimmer"}, {"The Train Room", "Das Eisenbahnzimmer"}, {"The Puppet Theatre", "Das Puppentheater"}, {"The Building Blocks", "Die Bauklotzecke"}, {"The Dressing-up Room", "Die Kostümkammer"}},
  {{"The Bathroom", "Das Badezimmer"}, {"The Laundry", "Die Waschküche"}, {"The Showers", "Der Duschraum"}, {"The Swimming Bath", "Das Schwimmbad"}, {"The Hair Salon", "Der Frisiersalon"}},
  {{"The Piano Room", "Das Klavierzimmer"}, {"The Ballroom", "Der Ballsaal"}, {"The Organ Room", "Das Orgelzimmer"}, {"The Workshop", "Die Werkstatt"}, {"The Little Stage", "Die kleine Bühne"}},
  {{"The Palm House", "Das Palmenhaus"}, {"The Flower Room", "Das Blumenzimmer"}, {"The Potting Shed", "Der Topfschuppen"}, {"The Aviary", "Die Vogelstube"}, {"The Mushroom Garden", "Der Pilzgarten"}},
  {{"The Telescope", "Das Fernrohr"}, {"The Planetarium", "Das Planetarium"}, {"The Map Room", "Das Kartenzimmer"}, {"The Weather Station", "Die Wetterstation"}, {"The Rocket Workshop", "Die Raketenwerkstatt"}},
  {{"The Junk Attic", "Die Rumpelkammer"}, {"The Clockwork", "Das Uhrwerk"}, {"The Mirrors", "Die Spiegelkammer"}, {"The Bat Loft", "Der Fledermausboden"}, {"The Pillow Store", "Das Kissenlager"}},
  {{"On the Roof", "Auf dem Dach"}, {"Above the Clouds", "Über den Wolken"}, {"", ""}, {"", ""}, {"", ""}}};
static const char* const FLOORNAME[FLOORS][2] = {{"Ground Floor", "Erdgeschoss"}, {"Nursery Floor", "Spieletage"}, {"Bathroom Floor", "Badetage"}, {"Music Floor", "Musiketage"}, {"Conservatory", "Wintergarten"}, {"Observatory", "Sternwarte"}, {"The Attic", "Dachboden"}, {"The Roof", "Das Dach"}};
const char* const BOSSNAME[FLOORS][2] = {{"Bommel", "Bommel"}, {"Whump", "Wumms"}, {"Blubb", "Blubb"}, {"Toot", "Tröte"}, {"Sprout", "Wurzel"}, {"Comet", "Schnuppe"}, {"Dot", "Pünktchen"}, {"Sunny", "Sonnenkind"}};
const char* const KIDTEXT[KINDS][2] = {
  {"Thirsty. Runs from glass to glass.", "Durstig. Läuft von Glas zu Glas."}, {"Scared. Clings to you; a yawn helps.", "Ängstlich. Klammert; ein Gähner hilft."}, {"Defiant. Covers her ears, so come from behind.", "Trotzig. Hält sich die Ohren zu, also von hinten!"},
  {"Twins. They only sleep together.", "Zwillinge. Schlafen nur zusammen ein."}, {"Hero. Flies until he is out of breath.", "Superheld. Fliegt, bis ihm die Puste ausgeht."}, {"Needs the potty first. Yawn twice.", "Muss noch mal aufs Töpfchen. Zweimal gähnen."},
  {"Wants mummy. Cries every small yawn away.", "Will zu Mama. Heult jeden kleinen Gähner weg."}, {"Hides in flower pots. Jump on them!", "Versteckt sich in Töpfen. Spring drauf!"}, {"Asleep already. Keep out of the way!", "Schläft schon. Bloß nicht anrempeln!"}, {"Heard a noise. The torch wakes the others.", "Hat was gehört. Die Lampe weckt die anderen."}};

int floorOf(int level) { return std::min(level / 14, FLOORS - 1); }
int numberIn(int level) { return level - floorOf(level) * 14; }
int levelsOn(int floor) { return floor < 7 ? 14 : 2; }
const char* floorName(int f) { return FLOORNAME[f][!english]; }
const char* roomName(int level) { const int a = LEVEL[level].art; return ROOMNAME[a / 10 - 1][a % 10 - 1][!english]; }
std::string roomPic(int level) { const int a = LEVEL[level].art; return a < 20 ? "room" + std::to_string(a - 10) : "r" + std::to_string(a); }
std::string roomMusic(int level) {
  static const char* const G[5] = {"parlour", "kitchen", "hall", "pantry", "library"}; static const char* const F[8] = {"", "nursery", "bath", "music", "garden", "stars", "attic", "roof"}; const int f = floorOf(level), n = numberIn(level); const char w = LEVEL[level].gear[0];
  if (w == 'R' || w == 'K') return "bonus"; if (w == 'B') return f == 0 ? "bommel" : f == 7 ? "sun" : std::string(F[f]) + "b"; return f == 0 ? G[LEVEL[level].art - 11] : f == 7 ? "roof" : std::string(F[f]) + (n % 2 ? "2" : "1");
}
bool firstTime(int level, int kind) { static const char* const C = "TSDWHPMVNG"; for (int l = 0; l < level; l++) if (std::strchr(LEVEL[l].kids, C[kind])) return false; return std::strchr(LEVEL[level].kids, C[kind]) != nullptr; }

/* ---------- puts a room together ---------- */
namespace Sim {
static const float ROWY[5] = {210, 330, 450, 570, 690};
static Plat board(int a, int b, int row, int kind = FIXED) { Plat p; p.x0 = a ? a * 40.f : 20.f; p.x1 = b < 31 ? b * 40.f + 40 : 1260.f; p.y = ROWY[row]; p.kind = kind; p.row = row; p.bx = p.x0; p.by = p.y; return p; }
static float mid(const Plat& p, float u) { return U::clamp(p.x0 + (p.x1 - p.x0) * u, p.x0 + 34, p.x1 - 34); }
void build(int level) {
  const Level& L = LEVEL[level]; g.plats.clear(); g.tramps.clear(); g.pots.clear(); g.beds.clear(); g.lanterns.clear(); g.glasses.clear(); int kinds[5] = {0, 0, 0, 0, 0}, phase[5] = {0, 0, 0, 0, 0}; U::Rng rng(977 + level * 131); auto rnd = [&] { return (float)rng(); };
  for (const char* s = L.gear; *s;) {
    while (*s == ' ') s++; if (!*s) break; int a = 0, b = 0, c = 0, d = 0, per = 5; const char k = *s;
    if (k == 'R') g.bonus = 1; if (k == 'K') g.bonus = 2; if (k == 'B') { g.boss.on = true; g.boss.type = s[1] - '0'; } if (k == 's') g.soapy = true; if (k == 'f') g.foam = true; if (k == 'g') g.grav = 0.60f; if (k == 'd') g.night = true; if (k == 'w') g.blow = s[1] == '>' ? 1 : s[1] == '<' ? -1 : 2;
    if ((k == 't' || k == 'k') && std::sscanf(s + 1, "%d.%d", &a, &b) == 2) g.tramps.push_back({a * 40.f + 40, ROWY[b], 9, k == 'k'}); if (k == 'l') { g.train.row = s[1] - '0'; g.train.y = ROWY[g.train.row]; g.train.wait = 4; }
    if (k == 'x' || k == 'y') { kinds[s[1] - '0'] = BEAT; phase[s[1] - '0'] = k == 'y'; } if (k == 'c') kinds[s[1] - '0'] = CRUMBLE;
    if ((k == 'h' || k == 'v') && std::sscanf(s + 1, "%d:%d-%d:%d:%d", &a, &b, &c, &d, &per) == 5) { Plat p = board(b, c, a, k == 'h' ? MOVEX : MOVEY); p.amp = d * (k == 'h' ? 40.f : 120.f); p.per = (float)per; p.phase = (int)(rnd() * 4); g.plats.push_back(p); }
    while (*s && *s != ' ') s++;
  }
  const char* rows = *L.rows ? L.rows : "10-21/m2-9/10-21/m2-9/0-31"; int row = 0;
  for (const char* s = rows; *s && row < 5;) {
    if (*s == '/') { row++; s++; continue; } if (*s == ' ' || (*s == '-' && (s[1] == '/' || !s[1]))) { s++; continue; } const bool m = *s == 'm'; if (m) s++; char* e; const int a = (int)std::strtol(s, &e, 10), b = (int)std::strtol(e + 1, &e, 10); s = e;
    for (int q = 0; q < (m ? 2 : 1); q++) { Plat p = q ? board(31 - b, 31 - a, row, kinds[row]) : board(a, b, row, kinds[row]); p.phase = phase[row]; g.plats.push_back(p); }
  }
  std::stable_sort(g.plats.begin(), g.plats.end(), [](const Plat& a, const Plat& b) { return a.y < b.y; }); std::vector<int> firm, high; for (int i = 0; i < (int)g.plats.size(); i++) if (g.plats[i].kind == FIXED) { firm.push_back(i); if (g.plats[i].row < 4) high.push_back(i); }
  auto taken = [&](float x, float y) { for (auto& t : g.tramps) if (std::fabs(t.x - x) < 76 && std::fabs(t.y - y) < 5) return true; for (auto& t : g.pots) if (std::fabs(t.x - x) < 66 && std::fabs(t.y - y) < 5) return true; for (auto& t : g.glasses) if (std::fabs(t.x - x) < 50 && std::fabs(t.y - y) < 5) return true; for (auto& t : g.beds) if (std::fabs(t.x - x) < 80 && std::fabs(t.y - y) < 5) return true; return std::fabs(g.potty.x - x) < 70 && std::fabs(g.potty.y - y) < 5; };
  auto somewhere = [&](const std::vector<int>& on, int turn) { Spot s{640, 690}; for (int n = 0; n < 40; n++) { const Plat& p = g.plats[on[(size_t)(turn * 3 + n) % on.size()]]; s = {mid(p, 0.12f + 0.76f * rnd()), p.y}; if (!taken(s.x, s.y)) break; } return s; };
  const bool P = std::strchr(L.kids, 'P') != nullptr; if (P) { for (float x : {640.f, 400.f, 880.f, 240.f, 1040.f}) { bool ok = false; for (int i : firm) if (g.plats[i].row == 4 && x > g.plats[i].x0 + 30 && x < g.plats[i].x1 - 30) ok = true; if (ok && !taken(x, 690)) { g.potty = {x, 690}; break; } } }
  int nw = 0; for (const char* k = L.kids; *k; k++) nw += *k == 'N'; for (int i = 0; i < nw; i++) { const float w = nw == 1 ? 0.5f : i ? 0.78f : 0.22f; float x = w * 1280; const Plat* f = nullptr; for (int q : firm) if (g.plats[q].row == 4 && (!f || std::fabs((g.plats[q].x0 + g.plats[q].x1) / 2 - x) < std::fabs((f->x0 + f->x1) / 2 - x))) f = &g.plats[q]; x = U::clamp(x, f->x0 + 60, f->x1 - 60); while (taken(x, 690)) x += 30; g.beds.push_back({x, 690}); }
  if (std::strchr(L.kids, 'V')) for (int i = 0; i < 5; i++) g.pots.push_back(somewhere(firm, i));
  if (std::strchr(L.kids, 'T')) for (int i = 0; i < 3; i++) g.glasses.push_back(somewhere(firm, i + 1));
  if (g.night) for (int i = 0; i < 4; i++) { const int r = i < 2 ? 0 : 2; g.lanterns.push_back({i % 2 ? 1280 - (170.f + 210 * rnd()) : 170.f + 210 * rnd(), 96.f + r * 120 + 30 * rnd()}); }
  /* the children start on the upper boards, far from the corners where the dormice come in */
  std::vector<int> order = high.empty() ? firm : high; int i = 0, left = 0; for (const char* k = L.kids; *k; k++) { const bool two = *k >= 'a'; if (two && eve.players < 2) continue; const char c = two ? (char)(*k - 32) : *k; const Plat& p = g.plats[order[(size_t)(c == 'N' ? left++ % std::min(2, (int)order.size()) : i) % order.size()]]; const int again = i / (int)order.size(); static const float U3[4] = {0.5f, 0.22f, 0.8f, 0.36f}; newKid(c, mid(p, U3[again % 4] + 0.10f * (rnd() - 0.5f)), p.y); i++; }
}
}  // namespace Sim
}  // namespace GM
