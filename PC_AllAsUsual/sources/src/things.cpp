// ALL AS USUAL: pictures, the valuables and the rubbish that takes their place
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <SDL3/SDL.h>
#include "game.h"

namespace AU {
struct Kept { Img im; Uint64 used = 0; };
static std::map<std::string, Kept> all; static std::map<int, Kept> dims;
/* Called when a screen opens: pictures that the last two screens did not show make room. */
void tidy() { Uint64 now = SDL_GetTicks(); for (auto it = all.begin(); it != all.end();) it = now - it->second.used > 3000 ? all.erase(it) : std::next(it); for (auto it = dims.begin(); it != dims.end();) it = now - it->second.used > 3000 ? dims.erase(it) : std::next(it); }
Img& pic(const std::string& name, const char* use) {
  std::string key = name + '@' + use; auto it = all.find(key); if (it != all.end()) { it->second.used = SDL_GetTicks(); return it->second.im; }
  all[key].used = SDL_GetTicks(); Img& im = all[key].im;
  if (*use) { const Img& o = pic(name); if (!o.halves) o.halves = std::make_shared<std::vector<BLImage>>(); im.img = o.img; im.halves = o.halves; im.w = o.w; im.h = o.h; return im; }   // shares the pixels, but keeps its own scaled copy
  for (const char* e : {".png", ".jpg"}) { auto d = loadBytes(dataDir + "/img/" + name + e); if (!d.is_empty() && im.img.read_from_data(d) == BL_SUCCESS) { im.img.convert(BL_FORMAT_PRGB32); im.w = (float)im.img.width(); im.h = (float)im.img.height(); return im; } }
  std::fprintf(stderr, "missing picture %s\n", name.c_str()); im.img.create(1, 1, BL_FORMAT_PRGB32); im.w = im.h = 1; return im;
}
void picture(Canvas& c, const char* name) { c.drawImage(pic(name), 0, 0, W, H); }

const Thing THING[HOMES * THINGS] = {
  {"clock", TALL, 352, 900, "the grandfather clock", "die Standuhr", "", ""},
  {"portrait", WALL, 158, 700, "the general", "der General", "", ""},
  {"vase", SMALL, 104, 1200, "the dragon vase", "die Drachenvase", "", ""},
  {"gram", SMALL, 148, 500, "the gramophone", "das Grammofon", "", ""},
  {"candle", SMALL, 134, 400, "the candelabra", "der Kerzenleuchter", "", ""},
  {"egg", SMALL, 92, 2500, "the golden egg", "das goldene Ei", "", ""},
  {"bust", SMALL, 134, 800, "the composer", "der Komponist", "", ""},
  {"lamp", TALL, 338, 1000, "the crystal lamp", "die Kristalllampe", "", ""},
  {"clock1", TALL, 352, 0, "cardboard clock", "Pappuhr", "Clock so quiet that nobody minds it", "Uhr läuft so leise, dass es keinen stört"},
  {"clock2", TALL, 344, 0, "ironing board", "Bügelbrett", "It has been twelve o’clock all day", "Es ist schon den ganzen Tag zwölf"},
  {"portrait1", WALL, 158, 0, "walrus", "Walross", "Humphrey has never looked better, says widow", "Karl-Heinz sah nie besser aus, sagt Witwe"},
  {"portrait2", WALL, 154, 0, "child's drawing", "Kinderbild", "General much slimmer since retirement", "General seit der Pensionierung viel schlanker"},
  {"vase1", SMALL, 92, 0, "teapot", "Teekanne", "Ming vase suddenly pours", "Ming-Vase schenkt plötzlich ein"},
  {"vase2", SMALL, 96, 0, "bucket", "Eimer", "Antique vase now with practical handle", "Antike Vase jetzt mit praktischem Henkel"},
  {"gram1", SMALL, 148, 0, "funnel and shoebox", "Trichter im Schuhkarton", "Gramophone plays only shoe size 9", "Grammofon spielt nur noch Schuhgröße 42"},
  {"gram2", SMALL, 120, 0, "watering can", "Gießkanne", "Record collection flooded, music flows on", "Musik im Fluss: Platte steht unter Wasser"},
  {"candle1", SMALL, 134, 0, "bananas", "Bananen", "Candles smell strangely of banana", "Kerzen riechen seltsam nach Banane"},
  {"candle2", SMALL, 134, 0, "cactus", "Kaktus", "Candelabra has needed watering lately", "Kerzenleuchter muss neuerdings gegossen werden"},
  {"egg1", SMALL, 98, 0, "boiled egg", "Frühstücksei", "Golden egg ready after five minutes", "Goldenes Ei nach fünf Minuten gar"},
  {"egg2", SMALL, 98, 0, "potato", "Kartoffel", "Expert values potato at 2,500", "Experte schätzt Kartoffel auf 2.500 Mark"},
  {"bust1", SMALL, 134, 0, "cauliflower", "Blumenkohl", "Cauliflower hailed as masterpiece", "Blumenkohl als Meisterwerk gefeiert"},
  {"bust2", SMALL, 128, 0, "melon with a wig", "Melone mit Perücke", "Rare bust of a composer turns out to be ripe", "Seltene Komponistenbüste ist reif"},
  {"lamp1", TALL, 338, 0, "broom with a colander", "Besen mit Sieb", "Crystal lamp now also good for noodles", "Kristalllampe jetzt auch für Nudeln"},
  {"lamp2", TALL, 330, 0, "mop in a boot", "Wischmopp im Stiefel", "Floor lamp leaves floor spotless", "Stehlampe hinterlässt blitzblanken Boden"},
  {"cap00", TALL, 330, 1100, "the diving suit", "der Taucheranzug", "", ""},
  {"cap10", WALL, 160, 800, "the mermaid", "die Meerjungfrau", "", ""},
  {"cap20", SMALL, 88, 900, "the ship in the bottle", "das Buddelschiff", "", ""},
  {"cap30", SMALL, 112, 600, "the squeezebox", "das Schifferklavier", "", ""},
  {"cap40", SMALL, 118, 1000, "the telescope", "das Fernrohr", "", ""},
  {"cap50", SMALL, 104, 2200, "the treasure chest", "die Schatztruhe", "", ""},
  {"cap60", SMALL, 96, 1900, "the giant pearl", "die Riesenperle", "", ""},
  {"cap70", TALL, 338, 1000, "the lighthouse", "der Leuchtturm", "", ""},
  {"cap01", TALL, 330, 0, "waders with a goldfish", "Anglerhose mit Goldfisch", "Diver keeps his head above water, inside", "Taucher hat neuerdings Fisch im Kopf"},
  {"cap02", TALL, 326, 0, "vacuum cleaner in oilskins", "Staubsauger im Ostfriesennerz", "Deep-sea diver leaves carpet spotless", "Tiefseetaucher saugt jetzt auch Teppiche"},
  {"cap11", WALL, 160, 0, "manatee with a wig", "Seekuh mit Perücke", "Mermaid has put on weight, captain delighted", "Meerjungfrau hat zugelegt, Kapitän begeistert"},
  {"cap12", WALL, 156, 0, "nailed kipper", "genagelter Bückling", "Portrait of mermaid now with real smell", "Bild der Meerjungfrau riecht jetzt echt"},
  {"cap21", SMALL, 78, 0, "banana boat", "Bananendampfer", "Proud three-master ripens in bottle", "Stolzer Dreimaster reift in der Flasche"},
  {"cap22", SMALL, 90, 0, "hot-water bottle", "Wärmflasche", "Ship in bottle now without ship", "Buddelschiff jetzt ganz ohne Schiff"},
  {"cap31", SMALL, 112, 0, "lampshade between cookbooks", "Lampenschirm zwischen Kochbüchern", "Squeezebox knows eighty recipes", "Schifferklavier kennt achtzig Rezepte"},
  {"cap32", SMALL, 104, 0, "toast rack", "Toastständer", "Shanty evening ends with buttered toast", "Shanty-Abend endet mit Butterbrot"},
  {"cap41", SMALL, 116, 0, "newspaper on forks", "Zeitung auf Gabeln", "Telescope shows yesterday’s news", "Fernrohr zeigt Nachrichten von gestern"},
  {"cap42", SMALL, 122, 0, "leek on clothes pegs", "Lauch auf Wäscheklammern", "Captain sights land: it is green", "Kapitän sichtet Land: Es ist grün"},
  {"cap51", SMALL, 100, 0, "lunch box of crisps", "Brotdose voller Chips", "Pirate gold crunches between the teeth", "Piratengold knuspert zwischen den Zähnen"},
  {"cap52", SMALL, 88, 0, "shoe box of cheese", "Schuhkarton voller Käse", "Treasure of the Caribbean matured 12 months", "Schatz der Karibik zwölf Monate gereift"},
  {"cap61", SMALL, 88, 0, "ice cream in an ashtray", "Eiskugel im Aschenbecher", "Priceless pearl melts in the sun", "Unbezahlbare Perle schmilzt in der Sonne"},
  {"cap62", SMALL, 92, 0, "onion in a soap dish", "Zwiebel in der Seifenschale", "Pearl moves its owner to tears", "Perle rührt Besitzer zu Tränen"},
  {"cap71", TALL, 330, 0, "tower of hat boxes", "Turm aus Hutschachteln", "Lighthouse goes out when battery is flat", "Leuchtturm geht aus, wenn die Batterie leer ist"},
  {"cap72", TALL, 322, 0, "traffic cones", "Verkehrshüte", "Harbour entrance closed for road works", "Hafeneinfahrt wegen Bauarbeiten gesperrt"},
  {"mus00", TALL, 345, 1300, "the suit of armour", "die Ritterrüstung", "", ""},
  {"mus10", WALL, 162, 1100, "King Balderic", "König Balderich", "", ""},
  {"mus20", SMALL, 112, 900, "the amphora", "die Amphore", "", ""},
  {"mus30", SMALL, 118, 700, "the music box", "die Spieluhr", "", ""},
  {"mus40", SMALL, 98, 1800, "the dinosaur skull", "der Saurierschädel", "", ""},
  {"mus50", SMALL, 104, 3000, "the crown jewels", "die Kronjuwelen", "", ""},
  {"mus60", SMALL, 120, 1200, "the sacred cat", "die heilige Katze", "", ""},
  {"mus70", TALL, 338, 2000, "the sarcophagus", "der Sarkophag", "", ""},
  {"mus01", TALL, 335, 0, "stove-pipe knight", "Ofenrohr-Ritter", "Knight once ready to serve hot soup", "Ritter hielt einst auch die Suppe warm"},
  {"mus02", TALL, 330, 0, "dustbin in wellingtons", "Mülltonne in Gummistiefeln", "Suit of armour emptied every Thursday", "Ritterrüstung wird donnerstags geleert"},
  {"mus11", WALL, 162, 0, "llama with a crown", "Lama mit Krone", "King was woollier than previously thought", "König war wolliger als bisher angenommen"},
  {"mus12", WALL, 158, 0, "pizza box", "Pizzakarton", "Royal portrait still warm on arrival", "Königsporträt kam noch warm im Museum an"},
  {"mus21", SMALL, 92, 0, "flower pot with ladles", "Blumentopf mit Suppenkellen", "Greeks invented ladling, scholars claim", "Griechen erfanden die Kelle, sagt Forscher"},
  {"mus22", SMALL, 90, 0, "pickle jar with gloves", "Gurkenglas mit Handschuhen", "Amphora waves at school class", "Amphore winkt Schulklasse zu"},
  {"mus31", SMALL, 118, 0, "cupcake with a peg doll", "Törtchen mit Klammerpuppe", "Music box best eaten within two days", "Spieluhr zum baldigen Verzehr bestimmt"},
  {"mus32", SMALL, 100, 0, "sardine tin with a fork", "Sardinendose mit Gabel", "Ballerina now dances in oil", "Ballerina tanzt jetzt in Öl"},
  {"mus41", SMALL, 86, 0, "croissant with teeth", "Croissant mit Zähnen", "T-rex was crispy outside, soft inside", "T-Rex war außen knusprig, innen weich"},
  {"mus42", SMALL, 104, 0, "old boot with teeth", "alter Stiefel mit Zähnen", "Dinosaur took size 11", "Saurier trug Größe 45"},
  {"mus51", SMALL, 94, 0, "paper crown", "Papierkrone", "Crown jewels found in party cracker", "Kronjuwelen stammen aus dem Knallbonbon"},
  {"mus52", SMALL, 92, 0, "jelly on a sponge", "Götterspeise auf Schwamm", "Crown wobbles, monarchy remains firm", "Krone wackelt, Monarchie bleibt stabil"},
  {"mus61", SMALL, 112, 0, "stuffed toy cat", "Stoffkatze", "Sacred cat has been stuffed twice", "Heilige Katze wurde zweimal ausgestopft"},
  {"mus62", SMALL, 122, 0, "wine bottle with ears", "Weinflasche mit Ohren", "Sacred cat an excellent vintage", "Heilige Katze war ein guter Jahrgang"},
  {"mus71", TALL, 334, 0, "golf bag in toilet paper", "Golftasche in Klopapier", "Mummy is three-ply, extra soft", "Mumie ist dreilagig und extra weich"},
  {"mus72", TALL, 330, 0, "sleeping bag with a plate", "Schlafsack mit Pappteller", "Pharaoh smiles again after 3,000 years", "Pharao lächelt nach 3.000 Jahren wieder"},
  {"art00", TALL, 345, 1500, "the seascape", "das Meeresbild", "", ""},
  {"art10", WALL, 156, 2600, "Untitled No. 7", "Ohne Titel Nr. 7", "", ""},
  {"art20", SMALL, 122, 1200, "the bronze dancer", "die Bronzetänzerin", "", ""},
  {"art30", SMALL, 96, 500, "the radio", "das Radio", "", ""},
  {"art40", SMALL, 122, 1400, "the sunflowers", "die Sonnenblumen", "", ""},
  {"art50", SMALL, 98, 900, "the glass fruit", "das Glasobst", "", ""},
  {"art60", SMALL, 124, 2100, "the marble Venus", "die Marmor-Venus", "", ""},
  {"art70", TALL, 338, 1300, "the stained-glass lamp", "die Buntglaslampe", "", ""},
  {"art01", TALL, 338, 0, "towel on a ladder", "Handtuch auf der Leiter", "Seascape can be used on the beach as well", "Meeresbild ist auch am Strand zu gebrauchen"},
  {"art02", TALL, 332, 0, "deck chair with a lemon", "Liegestuhl mit Zitrone", "Critics lie down in front of seascape", "Kritiker legen sich vor Meeresbild hin"},
  {"art11", WALL, 160, 0, "oven cloth", "Topflappen", "Abstract work withstands 200 degrees", "Abstraktes Werk hält 200 Grad aus"},
  {"art12", WALL, 152, 0, "fruit crate", "Obstkiste", "Modern art contains vitamin C", "Moderne Kunst enthält Vitamin C"},
  {"art21", SMALL, 110, 0, "gingerbread woman", "Lebkuchenfrau", "Bronze dancer crumbles under pressure", "Bronzetänzerin bröselt unter Druck"},
  {"art22", SMALL, 114, 0, "chicken drumstick", "Hähnchenkeule", "Dancer has crispy skin, critics thrilled", "Tänzerin hat knusprige Haut, Kritik begeistert"},
  {"art31", SMALL, 104, 0, "loaf of bread", "Brotlaib", "Radio crumbles when changing stations", "Radio krümelt beim Senderwechsel"},
  {"art32", SMALL, 112, 0, "brick with buttons", "Ziegelstein mit Knöpfen", "Radio reception rock solid", "Radioempfang steinhart"},
  {"art41", SMALL, 120, 0, "fried eggs on forks", "Spiegeleier auf Gabeln", "Sunflowers best served sunny side up", "Sonnenblumen von beiden Seiten gebraten"},
  {"art42", SMALL, 116, 0, "dusters and a duck", "Staubwedel mit Ente", "Still life cleans itself", "Stillleben putzt sich selbst"},
  {"art51", SMALL, 94, 0, "balls of wool", "Wollknäuel", "Glass fruit could become a jumper", "Aus Glasobst wird ein Pullover"},
  {"art52", SMALL, 100, 0, "socks in a helmet", "Socken im Helm", "Still life with helmet, only left socks", "Stillleben mit Helm, nur linke Socken"},
  {"art61", SMALL, 122, 0, "toilet-roll Venus", "Klorollen-Venus", "Venus de Milo now with 200 sheets", "Venus von Milo jetzt mit 200 Blatt"},
  {"art62", SMALL, 108, 0, "mashed-potato Venus", "Kartoffelbrei-Venus", "Venus goes well with gravy", "Venus passt gut zu Bratensoße"},
  {"art71", TALL, 334, 0, "umbrella on a hockey stick", "Regenschirm auf Hockeyschläger", "Lamp gives no light but keeps you dry", "Lampe leuchtet nicht, hält aber trocken"},
  {"art72", TALL, 336, 0, "party cactus", "Partykaktus", "Floor lamp throws a party", "Stehlampe feiert Geburtstag"},
};

// where things stand in each home, who lives there and how well they see
const Home HOME[HOMES + 1] = {
  {"lady", "room", "usual", "Mrs Humble, 81", "Frau Hagebutt, 81", "SHORT-SIGHTED", "KURZSICHTIG", "She sees everything, but only roughly.", "Sie sieht alles, aber nur ungefähr.", FORM | COLOUR, 300, 1053, 409, {0.5f, 0.5f, 0.5f, 0.5f},
    {{118, 600, TALL, "clock"}, {290, 156, WALL, "portrait"}, {266, 401, SMALL, "vase"}, {390, 460, SMALL, "gram"}, {920, 449, SMALL, "candle"}, {1018, 452, SMALL, "egg"}, {1112, 449, SMALL, "bust"}, {1226, 606, TALL, "lamp"}}},
  {"cap", "room_cap", "shanty", "Captain Barnacle", "Kapitän Harms", "HAS A PARROT", "MIT PAPAGEI", "Polly squawks when the arm is fast on the side she is watching.", "Kuddel kreischt, wenn der Arm auf seiner Seite schnell ist.", FORM | COLOUR, 285, 622, 376, {0.60f, 0.46f, 0.50f, 0.5f},
    {{80, 602, TALL, nullptr}, {290, 156, WALL, "a"}, {232, 409, SMALL, "b"}, {393, 467, SMALL, nullptr}, {920, 452, SMALL, nullptr}, {1022, 452, SMALL, nullptr}, {1122, 452, SMALL, "c"}, {1232, 606, TALL, nullptr}}},
  {"mus", "room_mus", "night", "Mr Plod, night watchman", "Herr Nickel, Nachtwächter", "SITS IN THE DARK", "SITZT IM DUNKELN", "At night he only sees outlines. Colours do not matter.", "Im Dunkeln sieht er nur Umrisse. Farben sind egal.", FORM, 290, 658, 372, {0.63f, 0.50f, 0.52f, 0.5f},
    {{112, 604, TALL, "b"}, {290, 156, WALL, "a"}, {264, 404, SMALL, nullptr}, {388, 461, SMALL, nullptr}, {918, 455, SMALL, "c"}, {1024, 455, SMALL, nullptr}, {1124, 455, SMALL, nullptr}, {1232, 608, TALL, "d"}}},
  {"art", "room_art", "musette", "Madame Ophelia, painter", "Madame Ophelia, Malerin", "HAS LOST HER GLASSES", "OHNE BRILLE", "She only sees blots of colour. Shapes do not matter.", "Sie sieht nur Farbkleckse. Formen sind egal.", COLOUR, 285, 644, 384, {0.66f, 0.34f, 0.50f, 0.5f},
    {{100, 604, TALL, nullptr}, {290, 156, WALL, "d"}, {258, 402, SMALL, "b"}, {389, 458, SMALL, "c"}, {916, 450, SMALL, "a"}, {1018, 450, SMALL, nullptr}, {1120, 450, SMALL, nullptr}, {1228, 606, TALL, nullptr}}},
  {"d", "room_den", "home", "Home, sweet home", "Endlich daheim", "ALL YOURS NOW", "ALLES DEINS", "", "", FORM | COLOUR, 300, 696, 400, {0.5f, 0.5f, 0.5f, 0.5f},
    {{54, 604, TALL, nullptr}, {290, 156, WALL, nullptr}, {206, 405, SMALL, nullptr}, {388, 468, SMALL, nullptr}, {912, 458, SMALL, nullptr}, {1016, 458, SMALL, nullptr}, {1122, 458, SMALL, nullptr}, {1232, 606, TALL, nullptr}}}};
int home = 0;

void drawThing(Canvas& c, int i, float x, float y, float k, float tilt, const char* use) {
  if (i < 0) return; const Thing& t = THING[i]; Img& im = pic(t.img, use); float h = t.h * k, w = h * im.w / im.h; bool wall = t.kind == WALL;
  if (std::fabs(tilt) < 0.002f) { if (!wall && !*use) { c.fillStyle(rgba(60, 30, 20, 0.20f)); c.beginPath(); c.ellipse(x + 4 * k, y - 1 * k, w * 0.40f, 5 * k, 0, 0, U::TAU); c.fill(); } c.drawImage(im, x - w / 2, wall ? y - 4 * k : y - h, w, h); return; }
  c.save(); c.translate(x, y); c.rotate(tilt); c.drawImage(im, -w / 2, wall ? -4 * k : -h, w, h); c.restore();
}

/* how much two things look alike, as somebody with thick glasses would see it: outline, colour and height, measured on the pictures themselves */
constexpr int G = 18; struct Look { float a[G * G] = {}, rgb[G * G][3] = {}; };   // so few fields: her glasses are thick, but the lenses are blurred
static const Look& look(int i) {
  static std::map<int, Look> all; auto it = all.find(i); if (it != all.end()) return it->second; Look& l = all[i]; const Thing& t = THING[i]; const Img& im = pic(t.img); float size = t.kind == TALL ? 360 : 160, h = t.h / size * G, w = h * im.w / im.h;
  BLImageData d; im.img.get_data(&d);
  for (int y = 0; y < G; y++) for (int x = 0; x < G; x++) {
    float n = 0, s[4] = {}; for (int b = 0; b < 6; b++) for (int a = 0; a < 6; a++) { float u = (x + (a + 0.5f) / 6 - G / 2.f + w / 2) / w, v = (y + (b + 0.5f) / 6 - (G - h)) / h; n++; if (u < 0 || v < 0 || u >= 1 || v >= 1) continue; uint32_t p = ((const uint32_t*)((const uint8_t*)d.pixel_data + (int)(v * im.ph()) * d.stride))[(int)(u * im.pw())]; s[0] += p >> 24; s[1] += (p >> 16) & 255; s[2] += (p >> 8) & 255; s[3] += p & 255; }
    float al = s[0] / n / 255; l.a[y * G + x] = al; if (al > 0.01f) for (int k = 0; k < 3; k++) l.rgb[y * G + x][k] = s[k + 1] / n / 255 / al;
  }
  return l;
}
static float raw(int a, int b, int eyes) {
  const Look &p = look(a), &q = look(b); float in = 0, un = 0, col = 0, cn = 0, m[2][3] = {}, n[2] = {}, hist[2][64] = {};
  for (int i = 0; i < G * G; i++) {
    in += std::min(p.a[i], q.a[i]); un += std::max(p.a[i], q.a[i]); float w = std::min(p.a[i], q.a[i]);
    if (w > 0.3f) { float d = 0; for (int k = 0; k < 3; k++) d += (p.rgb[i][k] - q.rgb[i][k]) * (p.rgb[i][k] - q.rgb[i][k]); col += w * std::sqrt(d / 3); cn += w; }
    for (int side = 0; side < 2; side++) { const Look& l = side ? q : p; int bin = 0; for (int k = 0; k < 3; k++) { m[side][k] += l.a[i] * l.rgb[i][k]; bin = bin * 4 + std::min(3, (int)(l.rgb[i][k] * 4)); } hist[side][bin] += l.a[i]; n[side] += l.a[i]; }
  }
  float form = 1 - in / un; if (eyes == FORM) return 1.45f * form;
  if (eyes == COLOUR) { float same = 0; for (int k = 0; k < 64; k++) same += std::min(hist[0][k] / n[0], hist[1][k] / n[1]); return 1.1f * (1 - same); }
  float mean = 0; for (int k = 0; k < 3; k++) { float e = m[0][k] / n[0] - m[1][k] / n[1]; mean += e * e; } return 0.62f * form + 0.9f * (cn ? col / cn : 1) + 0.9f * std::sqrt(mean / 3);
}
/* A stand-in and what it stands in for: it still tells the time, or has a horn, and that calms people. How far apart the
   three of a kind are is set per row (first stand-in and original, second and original, second and first), the pictures only
   move it a little. What a picture cannot tell, such as that this one is a cabbage, would otherwise be missing. */
float differs(int a, int b, int eyes) {
  if (a == b) return 0; if (a < 0 || b < 0) return 1; if (THING[a].kind != THING[b].kind) return 1; if (!eyes) eyes = HOME[a / THINGS].eyes;
  if (a / THINGS != b / THINGS || slotOf(a) != slotOf(b)) return U::clamp(raw(a, b, eyes), 0.05f, 1);
  int h = a / THINGS, sl = slotOf(a), lo = std::min(a, b), hi = std::max(a, b), row = isGem(lo) ? (hi % THINGS - SLOTS) % 2 : 2;
  static const float tune[3][SLOTS] = {{1, 1.7f, 1, 1.1f, 0.80f, 1.1f, 1.05f, 1}, {0.92f, 1, 1.38f, 1.10f, 1.16f, 1.35f, 1.8f, 1.6f}, {0.84f, 0.74f, 0.90f, 0.96f, 0.88f, 1.15f, 1.6f, 1.15f}}; if (h == 0) return U::clamp(0.72f * tune[row][sl] * raw(a, b, eyes), 0.03f, 1);
  static std::map<int, float> average; auto pair = [&](int s) { return raw(row == 2 ? fake(h, s, 0) : gem(h, s), fake(h, s, row != 0), eyes); }; auto it = average.find(h * 4 + row); if (it == average.end()) { float t = 0; for (int s = 0; s < SLOTS; s++) t += pair(s); it = average.emplace(h * 4 + row, t / SLOTS).first; }
  static const float base[3] = {0.285f, 0.545f, 0.36f}; return base[row] * U::clamp(raw(a, b, eyes) / it->second, 0.84f, 1.12f);
}
/* The shade is a small picture drawn large. Most of a dark room is evenly dark, and there a plain area costs a fraction. */
void darken(Canvas& c, Img& im, float strength, BLRgba32 tint, const std::function<float(float, float)>& light) {
  constexpr int w = 160, h = 90, CELL = 10; if (!im.ok()) { im.img.create(w, h, BL_FORMAT_PRGB32); im.w = w; im.h = h; } BLImageData d; im.img.make_mutable(&d); int from[h / CELL], to[h / CELL]; for (int b = 0; b < h / CELL; b++) from[b] = w, to[b] = 0;
  auto colour = [&](float al) { return (uint32_t)(al * 255) << 24 | (uint32_t)(al * tint.r()) << 16 | (uint32_t)(al * tint.g()) << 8 | (uint32_t)(al * tint.b()); };
  for (int y = 0; y < h; y++) { uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + y * d.stride); for (int x = 0; x < w; x++) { float l = light((x + 0.5f) * W / w, (y + 0.5f) * H / h); row[x] = colour(strength * (1 - l)); if (l > 0.004f) for (int b = std::max(0, (y - 1) / CELL); b <= std::min(h / CELL - 1, (y + 1) / CELL); b++) from[b] = std::min(from[b], std::max(0, x - 1)), to[b] = std::max(to[b], std::min(w, x + 2)); } }
  const double k = c.scale(); auto snap = [&](double v) { return std::round(v * k) / k; }; c.fillStyle(BLRgba32(tint.r(), tint.g(), tint.b(), (uint32_t)(strength * 255)));
  for (int b = 0; b < h / CELL; b++) { double y0 = snap((double)b * CELL * H / h), y1 = snap((double)(b + 1) * CELL * H / h), x0 = snap((double)std::min(from[b], to[b] ? w : 0) * W / w), x1 = snap((double)to[b] * W / w); if (to[b] <= from[b]) { c.fillRect(0, y0, W, y1 - y0); continue; } if (x0 > 0) c.fillRect(0, y0, x0, y1 - y0); if (x1 < W) c.fillRect(x1, y0, W - x1, y1 - y0); c.save(); c.clipRect(x0, y0, x1 - x0, y1 - y0); c.drawImage(im, 0, 0, w, h, 0, 0, W, H); c.restore(); }
}
Img& blurred(int id, bool black) {
  int key = id * 2 + black; auto it = dims.find(key); if (it != dims.end()) { it->second.used = SDL_GetTicks(); return it->second.im; } dims[key].used = SDL_GetTicks(); Img& im = dims[key].im;
  auto put = [&](int w, int h, auto pixel) { im.img.create(w, h, BL_FORMAT_PRGB32); BLImageData d; im.img.make_mutable(&d); for (int y = 0; y < h; y++) { uint32_t* r = (uint32_t*)((uint8_t*)d.pixel_data + y * d.stride); for (int x = 0; x < w; x++) r[x] = pixel(x, y); } im.w = (float)w; im.h = (float)h; };
  if (black) { const Img& o = pic(THING[id].img); BLImageData d; o.img.get_data(&d); put(o.pw(), o.ph(), [&](int x, int y) { uint32_t al = ((const uint32_t*)((const uint8_t*)d.pixel_data + y * d.stride))[x] >> 24; return al << 24 | (al * 34 / 255) << 16 | (al * 40 / 255) << 8 | (al * 66 / 255); }); return im; }
  const Look& l = look(id); int top = G, left = G, right = 0; for (int y = 0; y < G; y++) for (int x = 0; x < G; x++) if (l.a[y * G + x] > 0.15f) top = std::min(top, y), left = std::min(left, x), right = std::max(right, x);
  put(right - left + 3, G - top + 2, [&](int x, int y) { x += left - 1; y += top - 1; if (x < 0 || y < 0 || x >= G || y >= G) return 0u; float al = l.a[y * G + x]; uint32_t v = (uint32_t)(al * 255) << 24; for (int k = 0; k < 3; k++) v |= (uint32_t)(al * l.rgb[y * G + x][k] * 255) << (16 - 8 * k); return v; }); return im;
}

void Test::likeness() {                                       // --likeness: how different everything looks, for tuning
  for (int h = 0; h < HOMES; h++) for (int s = 0; s < SLOTS; s++) { int g = gem(h, s), a = fake(h, s, 0), b = fake(h, s, 1), close = 0; std::printf("%-9s alike %.2f  cheek %.2f  step %.2f  others under 0.42:", THING[g].img, differs(g, a), differs(g, b), differs(a, b)); for (int i = SLOTS; i < THINGS; i++) if (int o = h * THINGS + i; slotOf(o) != s && differs(g, o) < 0.42f) { std::printf(" %s %.2f", THING[o].img, differs(g, o)); close++; } std::printf("\n"); }
}
void drawRoom(Canvas& c, int h, const int* there, const float* wobble, const char* use) {
  const Home& at = HOME[h]; c.drawImage(pic(at.room, use), 0, 0, W, H);
  // a sampler on the wall: the motto of the house
  static const char* wood[HOMES + 1] = {"#8a5a34", "#5c6f8a", "#a8842c", "#3f8a7c", "#3a3540"};
  c.save(); c.translate(1020, 214); c.rotate(-0.02f); c.fillStyle(rgba(60, 30, 20, 0.18f)); c.beginPath(); c.roundRect(-121, -56, 250, 122, 6); c.fill(); c.fillStyle(wood[h]); c.beginPath(); c.roundRect(-126, -62, 250, 122, 6); c.fill(); c.strokeStyle(INK); c.lineWidth(3); c.stroke(); c.fillStyle("#f7ecd2"); c.beginPath(); c.rect(-113, -49, 224, 96); c.fill(); c.lineWidth(2); c.stroke();
  UI::label(c, T("ALL AS", "ALLES WIE"), 0, -18, 33, "#b8504a", Align::Center, 206); UI::label(c, T("USUAL", "IMMER"), 0, 18, 36, "#2f7f7c", Align::Center, 206); c.strokeStyle(rgba(184, 80, 74, 0.8f)); c.lineWidth(1.6f); c.beginPath(); for (int i = 0; i < 27; i++) for (int k = 0; k < 2; k++) { float x = -104 + i * 8, y = k ? 41 : -43; c.moveTo(x - 2.4f, y - 2.4f); c.lineTo(x + 2.4f, y + 2.4f); c.moveTo(x + 2.4f, y - 2.4f); c.lineTo(x - 2.4f, y + 2.4f); } c.stroke(); c.restore();
  for (int i = 0; i < SLOTS; i++) if (there[i] != NONE) drawThing(c, there[i], at.slot[i].x, at.slot[i].y, 1, wobble ? wobble[i] : 0, use);
}
}  // namespace AU
