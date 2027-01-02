// SHOULD BE GOING: the household remedies, the guests, the six parties and their hours
#include <algorithm>
#include <cstdio>
#include "game.h"
#include "store.h"

namespace WG {
const ThingDef THING[ITEMS + 2] = {
  {"coffee_a", 50, 5, 300, "Coffee pot", "Kaffeekanne", "Keeps the hosts going: now and then it pours a cup of nerves. But do not let a guest get at it. Coffee wakes them up!", "Hält die Gastgeber wach: Ab und zu gibt es eine Tasse Nerven. Aber lass keinen Gast heran, Kaffee macht munter!"},
  {"slide_a", 100, 5, 300, "Slide projector", "Diaprojektor", "Shows holiday slides along its lane. Mountain. Mountain. Mountain from the left. Nobody can stand that for long.", "Zeigt Urlaubsdias in seiner Reihe. Berg. Berg. Berg von links. Das hält niemand lange durch."},
  {"table_a", 50, 15, 2400, "Buffet", "Buffet", "Nobody walks past potato salad. Holds guests up for a long time, until only crumbs are left.", "An Kartoffelsalat geht keiner vorbei. Hält Gäste lange auf, bis nur noch Krümel da sind."},
  {"blower_a", 125, 9, 300, "Leaf blower", "Laubbläser", "Every few seconds it blows everybody in front of it back towards the door.", "Bläst alle paar Sekunden jeden, der vor ihm steht, zurück Richtung Ausgang."},
  {"opa_a", 150, 9, 420, "Grandpa", "Opa", "Yawns. And yawning is catching: guests around him get tired and slow, and pass it on.", "Gähnt. Und Gähnen steckt an: Gäste um ihn herum werden müde und langsam und geben es weiter."},
  {"clock_a", 125, 24, 9999, "Cuckoo clock", "Kuckucksuhr", "Works only once, but how! Everybody nearby hears how late it is.", "Wirkt nur einmal, aber wie! Alle ringsum hören, wie spät es schon ist."},
  {"water_a", 175, 9, 300, "Lawn sprinkler", "Rasensprenger", "Wets three lanes at once, but not very far. Wet shoes make slow guests. Works indoors too, unfortunately.", "Macht drei Reihen auf einmal nass, aber nicht weit. Nasse Schuhe machen langsam. Geht leider auch drinnen."},
  {"kid_a", 125, 9, 300, "Niece with recorder", "Nichte mit Blockflöte", "Plays for three lanes. Terribly. Works at once, but every concert costs the hosts 5 nerves too.", "Spielt für drei Reihen vor. Furchtbar. Wirkt sofort, kostet aber auch die Gastgeber jedes Mal 5 Nerven."},
  {"vac_a", 150, 8, 480, "Vacuum cleaner", "Staubsauger", "Hoovers round the guests’ feet. Reaches only a square and a half, but nobody stands that for long. Ghosts hate it.", "Saugt den Gästen um die Füße. Reicht nur anderthalb Felder weit, aber das hält keiner aus. Geister schon gar nicht."},
  {"pack_a", 75, 14, 300, "Leftovers parcel", "Restepaket", "Needs a moment to be wrapped. The first guest who reaches it takes it home, beaming, at once.", "Muss erst eingepackt werden. Der erste Gast, der es erreicht, geht strahlend damit nach Hause. Sofort."},
  {"fire_a", 200, 10, 300, "Box of fireworks", "Feuerwerksbatterie", "Sends rockets after the nearest guest in its lane. The bang reaches the neighbours too, and it wakes sleepers.", "Schickt dem nächsten Gast in der Reihe Raketen entgegen. Der Knall reicht bis zu den Nachbarn und weckt Schlafende."},
  {"cock_a", 200, 20, 300, "Rooster", "Hahn", "Crows, and the whole party thinks that it is morning. Those who cannot bear the sun believe it most.", "Kräht, und die ganze Party glaubt, es wäre Morgen. Wer die Sonne nicht verträgt, glaubt es am meisten."},
  {"hour_a", 75, 30, 300, "Hourglass", "Sanduhr", "Works only once: for eight seconds all guests stand still. The hosts do not.", "Wirkt nur einmal: Acht Sekunden lang stehen alle Gäste still. Die Gastgeber nicht."},
  {"taxi", 0, 0, 0, "Taxi", "Taxi", "Once an evening: picks up everybody in one lane.", "Einmal am Abend: nimmt alle aus einer Reihe mit."},
  {"", 0, 0, 0, "Clear away", "Wegräumen", "Takes something off the floor. Half of its nerves come back.", "Räumt etwas weg. Die Hälfte der Nerven kommt zurück."}};
/* picture, staying power, speed, size, goodbyes (0: one is enough), height of the head */
const GuestDef GUEST[KINDS + 1] = {
  {"ka", 200, 17, 0.42f, 0, 122, "Kalle", "Kalle", "One more apple juice. And one for the road. And one for the road after that.", "Ein Apfelsaft geht noch. Und einer für den Weg. Und einer für den Weg danach."},
  {"ge", 340, 16, 0.42f, 0, 122, "Aunt Gerda", "Tante Gerda", "Has brought her plastic boxes. She clears a buffet four times as fast as anybody else.", "Hat ihre Dosen dabei. Sie räumt ein Buffet viermal so schnell ab wie alle anderen."},
  {"ju", 260, 17, 0.425f, 0, 126, "Jürgen from next door", "Nachbar Jürgen", "Has a drone and forty minutes of film. Whatever he shows it to stops working for a while.", "Hat eine Drohne und vierzig Minuten Film. Wem er ihn zeigt, der vergisst kurz die Arbeit."},
  {"fi", 120, 36, 0.37f, 0, 98, "Finn", "Finn", "Four pieces of cake, no bedtime. Runs, and dodges into the next lane.", "Vier Stück Kuchen und keine Bettzeit. Rennt und weicht in die Nachbarreihe aus."},
  {"sb", 400, 17, 0.43f, 0, 122, "Sabine and Bernd", "Sabine und Bernd", "Have been arguing since ten. At some point she storms home, and then he really gets going.", "Streiten seit zehn. Irgendwann rauscht sie nach Hause, und dann dreht er erst richtig auf."},
  {"ku", 430, 14, 0.42f, 0, 124, "Kurt", "Kurt", "Has brought the guitar. Every song cheers up everybody around him.", "Hat die Gitarre mit. Jedes Lied macht alle um ihn herum wieder munter."},
  {"he", 380, 13, 0.40f, 7, 156, "Uncle Herbert", "Onkel Herbert", "Says goodbye seven times. Only the last one counts.", "Verabschiedet sich siebenmal. Erst das letzte Mal zählt."},
  {"wa", 160, 19, 0.287f, 0, 116, "Waltraut Moldenauer", "Waltraut Moldenauer", "Turns up two hours before every party, and nobody has ever been able to stop her. Always the first, never without cake.", "Steht zu jeder Party zwei Stunden zu früh vor der Tür, und noch nie hat sie jemand davon abgebracht. Immer die Erste, nie ohne Kuchen."},
  {"ma", 260, 16, 0.43f, 0, 126, "Manfredo", "Manfredo", "Party magician. When it gets uncomfortable, he vanishes, and turns up a little nearer to the sofa.", "Partyzauberer. Wird es ungemütlich, verschwindet er und taucht ein Stück näher am Sofa wieder auf."},
  {"mi", 190, 27, 0.37f, 0, 108, "Mia", "Mia", "Came on her space hopper. Jumps right over the first thing that stands in her way.", "Ist auf dem Hüpfball gekommen. Springt über das Erste, was ihr im Weg steht, einfach hinweg."},
  {"cl", 420, 14, 0.46f, 4, 130, "Pepe the clown", "Clown Pepe", "Every time he says goodbye, two of his brothers come in. They all fit into one car.", "Jedes Mal, wenn er sich verabschiedet, kommen zwei seiner Brüder herein. Die passen alle in ein Auto."},
  {"bi", 300, 18, 0.43f, 0, 126, "Birgit", "Birgit", "Cannot have anything. Not even water. Walks straight past buffet and leftovers.", "Verträgt nichts. Auch kein Wasser. Geht an Buffet und Restepaket einfach vorbei."},
  {"th", 260, 15, 0.43f, 0, 122, "Uncle Theo", "Onkel Theo", "Walks in his sleep. Slides and yawning do not reach him. But if anything noisy or wet wakes him, he goes home, embarrassed.", "Schlafwandelt. Dias und Gähnen erreichen ihn nicht. Weckt ihn aber etwas Lautes oder Nasses, geht er beschämt heim."},
  {"sa", 480, 13, 0.50f, 5, 142, "Father Christmas", "Der Weihnachtsmann", "Has finished work, and for once somebody has asked him in. Every time he turns round, he brings more parcels.", "Hat Feierabend, und endlich bittet ihn mal einer herein. Jedes Mal, wenn er umkehrt, bringt er neue Pakete mit."},
  {"gi", 520, 20, 0.43f, 0, 126, "Gisela", "Gisela", "Leads the conga. Whoever is behind her joins in, keeps her pace and does not get tired.", "Führt die Polonäse an. Wer hinter ihr geht, hängt sich dran, läuft ihr Tempo und wird nicht müde."},
  {"oy", 480, 12, 0.45f, 5, 130, "The Old Year", "Das alte Jahr", "Should have gone at midnight. Turns back the clock: what you put out last is back in the cupboard.", "Hätte um Mitternacht gehen müssen. Dreht die Uhr zurück: Was du zuletzt hingestellt hast, steht wieder im Schrank."},
  {"kn", 230, 15, 0.44f, 0, 128, "Sir Kunibert", "Ritter Kunibert", "His armour keeps almost everything off. Except water.", "Seine Rüstung hält fast alles ab. Nur kein Wasser."},
  {"la", 210, 11, 0.43f, 0, 122, "The White Lady", "Die Weiße Dame", "Walks through everything, and slides, water and wind go right through her. Noise and yawning do not.", "Geht durch alles hindurch. Und Dias, Wasser und Wind gehen durch sie hindurch. Lärm und Gähnen nicht."},
  {"co", 520, 13, 0.46f, 5, 134, "The Count", "Der Graf", "Has been staying since 1723. Instead of leaving, he turns into a bat and lands in another lane.", "Bleibt seit 1723. Statt zu gehen, wird er zur Fledermaus und landet in einer anderen Reihe."},
  {"do", 240, 32, 0.34f, 0, 92, "A dog with three heads", "Ein Hund mit drei Köpfen", "Fetches. Takes the first thing that he finds and carries it home. Make him tired on the way, and he drops it.", "Apportiert. Schnappt sich das Erste, was er findet, und trägt es heim. Wird er unterwegs müde, lässt er es fallen."},
  {"fe", 560, 11, 0.50f, 0, 138, "The ferryman", "Der Fährmann", "Goes home on foot. But two passengers get out of his boat.", "Geht zu Fuß nach Hause. Aus seinem Boot steigen aber noch zwei Fahrgäste aus."},
  {"de", 560, 12, 0.47f, 6, 146, "Death", "Der Tod", "Only came to pick somebody up, and nobody has ever offered him cake before. What he touches is over. Except a buffet.", "Wollte nur jemanden abholen, und noch nie hat ihm jemand Kuchen angeboten. Was er anfasst, ist hin. Nur das Buffet nicht."},
  {"bb", 200, 31, 0.43f, 0, 106, "Bernd", "Bernd", "", ""}};
const char* const LETTERS = "KGJFPUHWMICBTSLORDVZYX";
/* the parties: picture, where the floor begins, the three seats, what is special, and which guests like to come */
const WorldDef WORLD[WORLDS] = {
  {"garden", 178, {{92, 414}, {134, 400}, {178, 386}}, "Garden Party", "Gartenparty", "", "", "", "", "ka", "KKKGJFPU", "going_late"},
  {"birthday", 178, {{122, 458}, {178, 430}, {236, 404}}, "The Eightieth Birthday", "Der achtzigste Geburtstag", "Musical chairs", "Reise nach Jerusalem", "Every now and then the music stops. Everybody freezes. And when it goes on, they all change places.", "Ab und zu geht die Musik aus. Alle bleiben stehen. Und wenn sie weiterspielt, wechseln alle den Platz.", "cl", "KKGJFPUMMII", "going_birthday"},
  {"xmas", 184, {{88, 432}, {134, 412}, {186, 392}}, "Christmas Eve", "Heiligabend", "Presents", "Bescherung", "Presents lie in the way. Click them open: nerves, help for the evening, or socks.", "Überall liegen Geschenke im Weg. Klick sie auf: Nerven, Hilfe für den Abend oder Socken.", "sa", "KKGFPUMBBTT", "going_xmas"},
  {"newyear", 242, {{104, 412}, {146, 400}, {186, 388}}, "New Year’s Eve", "Silvester", "Countdown", "Countdown", "Five, four, three, two, one: everybody stops and looks up at the fireworks. Afterwards they are wide awake.", "Fünf, vier, drei, zwei, eins: Alle bleiben stehen und schauen ins Feuerwerk. Danach sind sie hellwach.", "oy", "KGJFPUIBTLL", "going_newyear"},
  {"castle", 190, {{84, 432}, {130, 412}, {178, 392}}, "In the Castle since 1723", "Auf dem Schloss seit 1723", "Secret passages", "Geheimgänge", "Trapdoors lead from lane to lane. Who steps on an open one comes out at the other, perhaps nearer, perhaps not.", "Falltüren führen von Reihe zu Reihe. Wer auf eine offene tritt, kommt bei der anderen heraus, vielleicht näher, vielleicht nicht.", "co", "KGUMBTRRRDD", "going_castle"},
  {"parlour", 240, {{116, 446}, {172, 424}, {230, 402}}, "Death Stays for Cake", "Der Tod bleibt zum Kuchen", "Time", "Die Zeit", "Here time does what it likes. Sometimes it crawls for the guests, and sometimes it runs.", "Hier macht die Zeit, was sie will. Mal schleicht sie für die Gäste, mal rennt sie.", "de", "GFPUMTLRDZZY", "going_parlour"}};
/* K Kalle, G Gerda, J Jürgen, F Finn, P the couple, U Kurt, H Herbert, W Waltraut, always the first one, M Manfredo, I Mia, C Pepe, B Birgit, T Theo, S Father Christmas, L Gisela (those who follow without a dot walk behind her),
   O the Old Year, R Kunibert, D the White Lady, V the Count, Z the dog, Y the ferryman, X Death; a dot is three seconds, | sends the next ones all at once. Items: letters from a */
const Level LEVEL[STAGES] = {
  {0, 1350, 1365, 0x0E, false, 125, "The First Signs", "Die ersten Anzeichen", ".W.......K......K.....K...K....K...K....|KKK", "ab", "WK", "going_party"},
  {0, 1365, 1380, 0x1F, false, 100, "One for the Road", "Einer geht noch", ".W.......K....K....G...K..K...K.G..K...KK...G....|KKGKK", "c", "G", "going_party"},
  {0, 1380, 1400, 0x1F, false, 125, "You Have to See This", "Das müsst ihr sehen", ".W.......K...K....J...K.G...K.K..J.K...G.K....|KGKJKK....K.G..J.K.K...G....|KKJGKKGJ", "de", "J", "going_party"},
  {0, 1400, 1420, 0x1F, false, 125, "Sugar Rush", "Zuckerschock", ".W.......K...F....K.G...F.F...J.K..G.F..K.K....|KFKGFKF....J.K..F.G..K.F.J..G....|KKFGJFKFGK", "f", "F", "going_late"},
  {0, 1420, 1440, 0x1F, false, 175, "Who Brought the Guitar?", "Wer hat die Gitarre mitgebracht?", ".W.......K....P.....K.G....U....F.K..J...P.K..G.....|KPKUFG....J.G..F.P..K..U...G.F..P.....|KPUGJFKP", "gh", "PU", "going_late"},
  {0, 1440, 1470, 0x1F, false, 175, "Uncle Herbert Says Goodbye", "Onkel Herbert verabschiedet sich", ".W.......K...G...F.K...H...K.P...K.J..G.F..U..K.K..P.G..F.K..J.U..K.F.G..K.K.P..G.J..U.F.K.K.G..P....|KFGKPUJK", "", "H", "going_herbert"},

  {1, 1020, 1060, 0x1F, false, 150, "Coffee and Cake", "Kaffee und Kuchen", ".W.......K....I....G...K..I...K.G..F...I.K...J....|KIGKIF....G.K..I.P..K.I...G....|KIIGKFKI", "i", "I", "going_birthday"},
  {1, 1060, 1100, 0x1F, false, 150, "Nothing up My Sleeve", "Nichts im Ärmel", ".W.......K....M....G...I..K...M.K..F...P.M...G....|MKIGKF....U.K..M.I..G.P...M....|KMIGMKFP", "", "M", "going_birthday"},
  {1, 1100, 1140, 0x1F, true, 175, "Musical Chairs", "Reise nach Jerusalem", ".W.......K...G....I...K.M...J.K..F.I..P.K..U...G.K....|KMIGKJF....M.K..P.I..G.F..K.M...U....|KIMGPFKIG", "", "!", "going_birthday"},
  {1, 1140, 1200, 0x1F, true, 225, "Now for the Speech", "Jetzt kommt die Rede", ".W.......G...K.M...P...I.K..J..U.F..G.M..K.P..I...G.K.....|KGMPIFJK....U.M..G.P..I.K..M.F...G.U....|MKGPIUFKMIG", "", "", "going_birthday"},
  {1, 1200, 1260, 0x1F, true, 225, "Pepe Has Brothers", "Pepe hat Brüder", ".W.......K...I...G.M...C...K.P...I.K..G.F..M..K.J..P.U..I.K..G.M..F.K.P..I.G..K.U..M.F....|KIGMPUFK", "", "C", "going_pepe"},

  {2, 1080, 1110, 0x1F, false, 175, "Just Popping in for the Goose", "Nur kurz zur Gans", ".W.......K....B....G...K..B...M.K..G...B.F...K....|KBGKMB....P.K..B.I..G.K...B....|KBGMBKFG", "j", "B", "going_xmas"},
  {2, 1110, 1140, 0x1F, true, 175, "Opening the Presents", "Bescherung", ".W.......K...B....F.G...K.M...B.K..F...P.I..K..G...B....|FFKBGFF....U.K..M.B..F.I..G.K...P....|KFBGFMKBI", "", "!", "going_xmas"},
  {2, 1140, 1180, 0x1F, true, 200, "Uncle Theo Is Already Asleep", "Onkel Theo schläft schon", ".W.......K....T....G...B.K..T...M.K..F.T..P..G..B...K....|KTGBTFK....U.T..M.K..B.G..T.F...P....|TKBGTMFTK", "", "T", "going_xmas"},
  {2, 1180, 1230, 0x1F, true, 200, "Silent Night", "Stille Nacht", ".W.......T...G.B...K...M.T..P..F.K..U.B..G.T..I..M..K.P.....|TTBGKMF....P.T..U.B..F.K..M.T...G.I....|KTBGPUTMFBT", "", "", "going_xmas"},
  {2, 1230, 1290, 0x1F, true, 225, "Father Christmas Has Finished Work", "Der Weihnachtsmann hat Feierabend", ".W.......K...B...G.T...S...K.M...F.B..P.G..T..K.U..B.I..M.K..T.F..G.P.K..B.M..T.U..F.K....|KBGTMPFU", "", "S", "going_santa"},

  {3, 1260, 1300, 0x1F, false, 200, "Lead Pouring", "Bleigießen", ".W.......K....G...I.K...J..B..K.F...P.T...G.M....|KGIBJFK....U.T..K.P..I.M...G....|KBIGTPJFM", "k", "", "going_newyear"},
  {3, 1300, 1340, 0x1F, false, 200, "Conga!", "Polonäse!", ".W.......K...G....LKK.....B.F...I.K...T.P....LGK.....J.M...K.U....|KFGBIK....LKGK.....T.M..P.F....|LKKGIFBK", "", "L", "going_newyear"},
  {3, 1340, 1380, 0x1F, true, 200, "Ten, Nine, Eight …", "Zehn, neun, acht …", ".W.......K...I....G.J...B.K...LKF.....M.T..P.K..U...F.I....|KGIBMFK....T.K..LPK.....J.F..G.M....|KITGPMFJB", "", "!", "going_newyear"},
  {3, 1380, 1425, 0x1F, true, 225, "Mustard in the Doughnut", "Berliner mit Senf", ".W.......G...K.P...I...LKGK......U.T..M.B..F.K..J...LPK.....|GKIPUMF....LTKG.....B.J..M.I..F.K...U....|LKGKPIMTUFB", "", "", "going_newyear"},
  {3, 1430, 1500, 0x1F, true, 250, "The Old Year Won’t Go", "Das alte Jahr will nicht gehen", ".W.......K...G...I.B...O...K.P...LKK....M.T..F.K..U.J..G.I..LGK....B.P..K.M..T.F..I.U..K.G....|KGIPMUFK", "", "O", "going_oldyear"},

  {4, 1440, 1480, 0x1F, false, 250, "Guests since 1723", "Gäste seit 1723", ".W.......K....R....G...K..R...M.K..B...R.T...G....|KRGKMB....U.R..K.F..P.G...R....|KRGBRKMF", "l", "R", "going_castle"},
  {4, 1480, 1530, 0x1F, false, 250, "Only Passing Through", "Nur auf der Durchreise", ".W.......K....D....G...R..D...K.M..F...D.T...B.P....|KDGRDK....U.D..M.R..F.K..D....|KDGRDMTDK", "", "D", "going_castle"},
  {4, 1530, 1580, 0x1F, true, 275, "The Secret Passage", "Der Geheimgang", ".W.......R...G....K.D...M.B...R.T..F.K..P.D..U...R.I....|KRDGMFK....T.R..D.P..B.K..LKR....I.U....|RDKGMRPDF", "", "!", "going_castle"},
  {4, 1580, 1640, 0x1F, true, 310, "The Hour of the Bats", "Die Stunde der Fledermäuse", ".W.......D...R.K...G...M.T..D..P.F..R.U..B.D..I..K..R.M.....|RDRGDKM....T.P..R.D..F.U..G.B...D.K....|DRGDPMUTRDK", "", "", "going_castle"},
  {4, 1640, 1710, 0x1F, true, 335, "The Count Yawns", "Der Graf gähnt", ".W.......K...R...G.D...V...K.M...R.F..P.D..T..K.B..R.U..D.G..M.K..I.R.P..D.F..T.U..R.K....|KRGDMPUF", "", "V", "going_count"},

  {5, -1, -1, 0x1F, false, 300, "Somebody Rang", "Es hat geklingelt", ".W.......K....Z....G...R..Z...K.M..D...Z.P...T.F....|KZGRZK....U.Z..M.D..F.K..Z....|KZGZRMFDZ", "m", "Z", "going_parlour"},
  {5, -1, -1, 0x1F, false, 300, "The Ferryman’s Night Out", "Der Fährmann geht aus", ".W.......K...G....Y....Z.K...M.B...D.Y..F.P..R...T.K....|KGYZFK....U.M..Y.D..P.I..Z.K....|YKGZDYFRM", "", "Y", "going_parlour"},
  {5, -1, -1, 0x1F, true, 300, "Time Does What It Likes", "Die Zeit macht, was sie will", ".W.......R...D....Z.G...K.T...LKP.....Y.M..F.B..U...Z.D....|RDZGKMF....Y.P..T.Z..LGKF....D.U....|ZRDYGPMFTZ", "", "!", "going_parlour"},
  {5, -1, -1, 0x1F, true, 325, "All of Them at Once", "Alle auf einmal", ".W.......G...K.J...F.P..U..M.I..B.T..LKG.....R.D..Z.Y..K.P....|GJFPUMIB....T.R..D.Z..Y.L..K.G..U.M....|KGJFPUMIBTRDZY", "", "", "going_parlour"},
  {5, -1, -1, 0x1F, true, 350, "Death Stays for Cake", "Der Tod bleibt zum Kuchen", ".W.......K...G...Z.R...X...K.D...F.P..M.Y..T..K.U..Z.R..D.G..LKF....P.M..B.Z..I.K..D.U..R.F....|KGRDMPZF", "", "X", "going_death"},
  /* open end: the guests are made up while you play */
  {0, 1350, -2, 0x1F, false, 200, "Open End", "Open End", "", "", "", "going_late"}, {1, 1020, -2, 0x1F, true, 200, "Open End", "Open End", "", "", "", "going_birthday"}, {2, 1080, -2, 0x1F, true, 225, "Open End", "Open End", "", "", "", "going_xmas"},
  {3, 1260, -2, 0x1F, true, 225, "Open End", "Open End", "", "", "", "going_newyear"}, {4, 1440, -2, 0x1F, true, 275, "Open End", "Open End", "", "", "", "going_castle"}, {5, -1, -2, 0x1F, true, 300, "Open End", "Open End", "", "", "", "going_parlour"}};
std::string clockText(int m) { if (m < 0) return "? : ? ?"; char b[16]; const int h = (m / 60) % 24; std::snprintf(b, sizeof b, "%d:%02d", english ? (h % 12 == 0 ? 12 : h % 12) : h, m % 60); return b; }
int firstOf(int world) { int i = 0; while (i < LEVELS && LEVEL[i].world < world) i++; return i; }
int lastOf(int world) { return world >= WORLDS - 1 ? LEVELS - 1 : firstOf(world + 1) - 1; }
int openTo() { return (int)U::clamp((float)Store::getNum("open", 0), 0, LEVELS); }              // LEVELS: everything has been played
bool isOpen(int level) { return level < LEVELS ? level <= openTo() : openTo() > lastOf(level - LEVELS); }
void reached(int level) { if (level > openTo() && level <= LEVELS) Store::set("open", (double)level); }
int starsOf(int level) { return (int)U::clamp((float)Store::getNum("stars" + std::to_string(level), 0), 0, 3); }
void earn(int level, int stars) { if (stars > starsOf(level)) Store::set("stars" + std::to_string(level), (double)stars); }
int bestOf(int world) { return (int)Store::getNum("best" + std::to_string(world), 0); }
}  // namespace WG
