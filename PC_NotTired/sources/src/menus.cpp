// NOT TIRED: the house at night, its floors and rooms, how to play, options, the album of dreams, and what comes after an evening
#include <algorithm>
#include <array>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace GM {
using namespace UI;
/* ---------- sixty dreams, eight for every floor and four for the roof ---------- */
static const char* const DREAM[DREAMS][3] = {
  {"whale", "Star Whale", "Sternenwal"}, {"cake", "Cake Castle", "Tortenschloss"}, {"rocket", "Cardboard Rocket", "Papprakete"}, {"snail", "Rainbow Snail", "Regenbogenschnecke"}, {"train", "Cream Train", "Sahnezug"}, {"moon", "Moon Swing", "Mondschaukel"}, {"penguin", "Umbrella Penguin", "Schirmpinguin"}, {"lolly", "Lollipop Tree", "Lutscherbaum"},
  {"boat", "Paper Boat", "Papierboot"}, {"dino", "Birthday Dino", "Geburtstagsdino"}, {"berry", "Berry Balloon", "Erdbeerballon"}, {"piano", "Winged Piano", "Flügelflügel"}, {"knight", "Snail Knight", "Schneckenritter"}, {"pirate", "Ship on Wheels", "Schiff auf Rädern"}, {"wheel", "Cookie Wheel", "Keksriesenrad"}, {"squirrel", "Speedy Squirrel", "Rollhörnchen"},
  {"tub", "Flying Bathtub", "Flugwanne"}, {"frog", "Raincoat Frog", "Regenfrosch"}, {"sock", "Sock Monster", "Sockenmonster"}, {"fish", "Cycling Fish", "Radelfisch"}, {"croc", "Toothbrush Croc", "Putzkrokodil"}, {"cocoa", "Cocoa Pool", "Kakaobad"}, {"bear", "Canoe Bear", "Paddelbär"}, {"igloo", "Cosy Igloo", "Kuscheliglu"},
  {"octopus", "Drumming Octopus", "Trommelkrake"}, {"guitar", "Butterfly Guitar", "Schmetterlingsgitarre"}, {"hippo", "Ballet Hippo", "Ballettnilpferd"}, {"swans", "Swan Carousel", "Schwanenkarussell"}, {"elephant", "Hopping Elephant", "Hüpfelefant"}, {"zebra", "Rainbow Zebra", "Regenbogenzebra"}, {"button", "Happy Button", "Lachknopf"}, {"chest", "Chest of Stars", "Sternentruhe"},
  {"hedgehog", "Pencil Hedgehog", "Buntstiftigel"}, {"cactus", "Party Cactus", "Partykaktus"}, {"giraffe", "Scarf Giraffe", "Schalgiraffe"}, {"tree", "Broccoli Tree House", "Brokkolibaumhaus"}, {"melon", "Melon Slide", "Melonenrutsche"}, {"ladybird", "Ladybird Car", "Käferauto"}, {"bee", "Honey Balloon", "Honigballon"}, {"beetles", "Beetle Express", "Käferexpress"},
  {"cat", "Space Cat", "Weltraumkatze"}, {"cheese", "Cheese Moon", "Käsemond"}, {"robot", "Garden Robot", "Gartenroboter"}, {"jelly", "Jellyfish Lamp", "Quallenlampe"}, {"flower", "Telescope Flower", "Fernrohrblume"}, {"mouse", "Mouse Pilot", "Mauspilot"}, {"turtle", "Island Turtle", "Inselschildkröte"}, {"globe", "Summer in Glass", "Sommer im Glas"},
  {"teapot", "Teapot House", "Teekannenhaus"}, {"fox", "Lantern Fox", "Laternenfuchs"}, {"marsh", "Marshmallow Fire", "Marshmallowfeuer"}, {"kite", "Dragon Kite", "Drachendrachen"}, {"owl", "Professor Owl", "Professor Uhu"}, {"strawb", "Strawberry Knight", "Erdbeerritter"}, {"tiger", "Sleepy Tiger", "Schlaftiger"}, {"sand", "Sand Castle", "Sandburg"},
  {"pancake", "Pancake Tower", "Pfannkuchenturm"}, {"volcano", "Ice Cream Volcano", "Eisvulkan"}, {"sheep", "Cloud Sheep", "Wolkenschaf"}, {"heart", "Key to Everything", "Schlüssel zu allem"}};
std::string dreamPic(int i) { return std::string("d_") + DREAM[i][0]; }
const char* dreamName(int i) { return DREAM[i][english ? 1 : 2]; }
int dreamFloor(int i) { return i / 8; }
static std::string marks(const char* key, int n) { std::string s = Store::getStr(key, ""); s.resize((size_t)n, '0'); return s; }
bool dreamSeen(int i) { return marks("album", DREAMS)[(size_t)i] == '1'; }
void dreamFound(int i) { std::string s = marks("album", DREAMS); if (s[(size_t)i] != '1') { s[(size_t)i] = '1'; Store::set("album", s); } }
int dreamsSeen() { const std::string s = marks("album", DREAMS); return (int)std::count(s.begin(), s.end(), '1'); }
int anyDream(int floor, bool fresh) { const int a = floor * 8, n = floor == 7 ? 4 : 8; if (fresh) { const std::string s = marks("album", DREAMS); std::vector<int> v; for (int i = a; i < a + n; i++) if (s[(size_t)i] != '1') v.push_back(i); if (!v.empty()) return U::pick(v); } return a + U::randi(0, n - 1); }
/* ---------- rooms reached, and up to three stars for each ---------- */
int openTo() { return U::clamp((float)Store::getNum("open", 0), 0, LEVELS - 1); }
void reached(int level) { if (level > openTo()) Store::set("open", (double)level); }
int starsOf(int level) { const int m = marks("stars", LEVELS)[(size_t)level] - '0'; return (m & 1) + (m >> 1 & 1) + (m >> 2 & 1); }
void earn(int level, int mask) { std::string s = marks("stars", LEVELS); const int m = (s[(size_t)level] - '0') | mask; if (m != s[(size_t)level] - '0') { s[(size_t)level] = (char)('0' + m); Store::set("stars", s); } }
int starsOn(int floor) { int n = 0; for (int i = 0; i < levelsOn(floor); i++) n += starsOf(floor * 14 + i); return n; }
int starsAll() { int n = 0; for (int f = 0; f < FLOORS; f++) n += starsOn(f); return n; }

/* the windows of the house, floor by floor; they go dark as the rooms behind them fall asleep */
static const std::vector<std::array<short, 4>> WIN[FLOORS] = {
  {{174, 1196, 32, 78}, {360, 1200, 52, 76}, {447, 1200, 40, 70}, {562, 1198, 36, 72}, {630, 1196, 32, 70}}, {{168, 1052, 32, 56}, {235, 1050, 32, 56}, {300, 1052, 34, 54}, {370, 1046, 34, 56}, {443, 1044, 34, 56}, {577, 1044, 24, 60}, {648, 1046, 22, 62}}, {{160, 918, 28, 54}, {228, 912, 28, 54}, {376, 908, 30, 50}, {450, 904, 30, 52}, {562, 902, 28, 60}, {632, 912, 26, 62}},
  {{153, 780, 34, 60}, {224, 774, 34, 60}, {296, 768, 34, 60}, {372, 762, 34, 60}, {447, 758, 36, 60}, {558, 764, 28, 60}, {626, 786, 26, 56}}, {{159, 644, 32, 52}, {228, 638, 30, 54}, {378, 622, 34, 56}, {456, 614, 32, 50}, {566, 618, 32, 54}, {638, 650, 28, 50}}, {{158, 516, 30, 58}, {230, 506, 34, 58}, {306, 502, 30, 52}, {384, 490, 32, 54}, {464, 482, 32, 52}, {584, 488, 26, 50}, {650, 518, 22, 44}},
  {{134, 380, 34, 58}, {213, 370, 30, 52}, {278, 358, 34, 54}, {350, 350, 34, 50}, {472, 342, 32, 50}, {626, 358, 40, 48}}, {{262, 230, 56, 56}, {638, 238, 22, 54}}};
static const float STOREY[FLOORS + 1] = {690, 576, 506, 438, 372, 302, 236, 160, 96};
void drawHouse(Canvas& c, int done, float going, float t, int floor) {
  c.drawImage(pic("house"), 0, 0, W, H); const bool all = done >= LEVELS;
  for (int f = 0; f < FLOORS; f++) { const int n = (int)WIN[f].size(), lv = levelsOn(f); const int off = U::clamp((done - f * 14) * n / lv, 0, n), was = U::clamp((done - 1 - f * 14) * n / lv, 0, n); for (int i = 0; i < n; i++) { const float a = all || i < was ? 1 : i < off ? going : 0; if (a <= 0) continue; const auto& w = WIN[f][(size_t)i]; const float x = 700 + w[0] / 2.f, y = w[1] / 2.f; c.fillStyle(rgba(18, 22, 58, 0.86f * a)); c.beginPath(); if (f == 7 && i == 0) c.arc(x + 14, y + 14, 15, 0, U::TAU); else c.roundRect(x - 1, y - 1, w[2] / 2.f + 2, w[3] / 2.f + 2, 2); c.fill(); } }
  const float l = all ? 0 : 1, fl = l * (0.75f + 0.15f * std::sin(t * 7.1f) + 0.1f * std::sin(t * 12.7f)); if (fl > 0) { c.comp(Comp::Lighter); c.fillStyle(radial(866, 605, 2, 866, 605, 80).stop(0, rgba(255, 200, 110, 0.5f * fl)).stop(1, rgba(255, 170, 80, 0))); c.fillRect(786, 525, 160, 160); c.comp(Comp::SourceOver); }
  if (floor >= 0 && floor < FLOORS) { const float a = 0.55f + 0.25f * std::sin(t * 4), y = STOREY[floor + 1], h = STOREY[floor] - y; c.beginPath(); c.roundRect(745, y + 3, 322, h - 6, 12); c.fillStyle(rgba(255, 228, 94, 0.10f * a + 0.04f)); c.fill(); c.strokeStyle(rgba(255, 228, 94, a)); c.lineWidth(4); c.stroke(); }
}
namespace {
void theme() { A::layers(""); A::music("title", 0.9f); }
void zzz(Canvas& c, float x, float y, float t, float s) { for (int i = 0; i < 3; i++) { float u = std::fmod(t * 0.33f + i / 3.f, 1); c.globalAlpha(std::sin(u * U::PI)); label(c, "z", x + u * 40 + std::sin(u * 7 + i) * 6, y - u * 70, s * (0.6f + 0.6f * u), CYAN, Align::Center); } c.globalAlpha(1); }
void mouse(Canvas& c, const char* n, float x, float y, float h, float t, float turn = 0) { Img& im = pic(n, "M"); const float k = h / im.h, s = 1 + 0.014f * std::sin(t * 2.6f); c.save(); c.translate(x, y); c.rotate(turn); c.scale(2 - s, s); c.drawImage(im, -im.w * k / 2, -h, im.w * k, h); c.restore(); }
struct Title : State {
  float t = 0; enum { ONE = 1, TWO, HELP, ALBUM, OPT, QUIT };
  void enter(const Arg&) override { tidy(); theme(); focus(ONE); Main::setCursor(true); t = 0; }
  void update(double dt) override { t += (float)dt; }
  void input(double) override {
    int k = clicked(); if (k < 0) return; A::sfx("button", 0.8f); if (k == ONE || k == TWO) { newEvening(k == TWO ? 2 : 1); Main::setState(!Store::getBool("helped", false) ? "help" : openTo() > 0 ? "floors" : "house", {"", "go", 0}); } else if (k == HELP) Main::setState("help", {"", "title", 0}); else if (k == ALBUM) Main::setState("album"); else if (k == OPT) Main::setState("options"); else if (k == QUIT) Main::quit();
  }
  void draw(Canvas& c) override {
    drawHouse(c, openTo(), 1, t); c.fillStyle(linear(0, 0, 620, 0).stop(0, rgba(20, 8, 60, 0.45f)).stop(1, rgba(20, 8, 60, 0))); c.fillRect(0, 0, 620, H);
    const float w = std::sin(t * 1.5f); c.save(); c.translate(330, 146); c.rotate(-0.045f + 0.006f * w); label(c, T("NOT", "GAR NICHT"), english ? -84 : 0, english ? -56 : -78, english ? 92 : 74, CYAN, Align::Center); label(c, T("TIRED!", "MÜDE!"), 0, 40, 124, YELLOW, Align::Center); c.restore(); 
    const int s = (int)(t / 3.2f) % 3; mouse(c, s == 0 ? "nick_yawn" : s == 1 ? "nick_wave" : "nick_stand", 506, 690, 150, t); mouse(c, s == 0 ? "nuck_stand" : s == 1 ? "nuck_yawn" : "nuck_wave", 690, 694, 156, t + 1); if (s == 0) { float u = std::fmod(t, 3.2f); if (u > 0.5f && u < 2.6f) { c.globalAlpha(U::clamp((2.6f - u) * 2, 0, 1)); fit(c, "cloud1", 594 + u * 10, 590 - u * 30, 46 + u * 10, 50, "T"); c.globalAlpha(1); } }
    zzz(c, 520, 96, t, 30); button(c, ONE, 60, 262, 350, 64, T("One player", "Allein"), PRIMARY, true, 32); button(c, TWO, 60, 344, 350, 64, T("Two players", "Zu zweit"), PRIMARY, true, 32); button(c, HELP, 60, 428, 350, 50, T("How to play", "So geht’s"), NORMAL, true, 25); button(c, ALBUM, 60, 494, 350, 50, T("Album of dreams", "Traumalbum"), NORMAL, true, 25); button(c, OPT, 60, 560, 167, 50, T("Options", "Optionen"), QUIET, true, 23); button(c, QUIT, 243, 560, 167, 50, T("Quit", "Beenden"), QUIET, true, 23);
    const double best = Store::getNum("best", 0); if (best > 0) text(c, std::string(T("Best evening: ", "Bester Abend: ")) + U::fmt(best), 60, 640, 20, PINK, Align::Left, 600, 350); if (openTo() > 0) { fit(c, "star1", 1106, 40, 40, 40, "T"); label(c, std::to_string(starsAll()) + " / 300", 1134, 41, 27, YELLOW, Align::Left, 130); } text(c, T("An homage to the arcade classic Bubble Bobble (1986)", "Eine Hommage an den Klassiker Bubble Bobble (1986)"), 30, 678, 16, PINK, Align::Left, 600, 440);
    text(c, "CC-BY-SA 3.0   wagiminator.github.io   Version " GM_VERSION, 30, 702, 14, "#cfc4ea", Align::Left, 600);
  }
};
struct Help : State {
  float t = 0; std::string back; void enter(const Arg& a) override { t = 0; back = a.back; focus(1); Main::setCursor(true); Store::setBool("helped", true); }
  void update(double dt) override { t += (float)dt; }
  void input(double) override { int k = clicked(); if (I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); return; } if (k == 1) { A::sfx("button", 0.8f); Main::setState(back != "go" ? "title" : openTo() > 0 ? "floors" : "house"); } }
  void draw(Canvas& c) override {
    drawHouse(c, openTo(), 1, t); c.fillStyle(rgba(20, 8, 60, 0.55f)); c.fillRect(0, 0, W, H); label(c, T("HOW TO PLAY", "SO GEHT’S"), 640, 46, 50, YELLOW, Align::Center);
    const char* E[6] = {"Yawn at the monster children. Yawning is catching: if they stand close together, they set each other off.", "In the snore bubble they float upwards. Jump against it, and they plop into bed.", "Catch the dream that falls out. Who waits too long gets a wide-awake child.", "Hold the yawn button for a bigger yawn. Hold jump to ride on clouds and bubbles.", "If a child catches you, you fall asleep. Your partner can hug you awake.", "Two yawns that meet become a giant yawn. And you can stand on each other’s heads."};
    const char* D[6] = {"Gähnt die Monsterkinder an. Gähnen steckt an: Wer nah beieinander steht, gähnt sich gegenseitig müde.", "In der Schnarchblase schweben sie nach oben. Spring dagegen, und sie ploppen ins Bett.", "Fang den Traum, der herausfällt. Wer zu lange wartet, hat ein hellwaches Kind.", "Gähnknopf halten: größerer Gähner. Sprung halten: auf Wolken und Blasen reiten.", "Erwischt dich ein Kind, schläfst du ein. Dein Partner kann dich wach umarmen.", "Zwei Gähner, die sich treffen, werden ein Riesengähner. Und ihr könnt euch auf den Kopf steigen."};
    for (int i = 0; i < 6; i++) { const float x = 40 + (i % 3) * 407, y = 84 + (i / 3) * 196; panel(c, x, y, 386, 182); if (i == 0) { mouse(c, "nick_yawn", x + 62, y + 116, 78, t); fit(c, "cloud1", x + 62, y + 148, 54, 34, "h"); } if (i == 1) { fit(c, "th_float", x + 62, y + 92, 72, 78, "h", std::sin(t) * 0.08f); c.beginPath(); c.arc(x + 62, y + 92, 46, 0, U::TAU); c.strokeStyle(WHITE); c.lineWidth(2.5); c.stroke(); } if (i == 2) { fit(c, "d_whale", x + 62, y + 66, 74, 70, "h"); fit(c, "de_awake", x + 62, y + 132, 74, 66, "h"); } if (i == 3) { mouse(c, "nuck_inhale", x + 62, y + 126, 84, t); fit(c, "cloud2", x + 62, y + 142, 60, 46, "h"); } if (i == 4) { mouse(c, "nick_hug", x + 48, y + 130, 74, t); mouse(c, "nuck_asleep", x + 92, y + 134, 52, t); } if (i == 5) { mouse(c, "nick_stand", x + 62, y + 160, 72, t); mouse(c, "nuck_cheer", x + 62, y + 98, 74, t); }
      box(c, english ? E[i] : D[i], x + 128, y + 18, 240, 146, 19, WHITE, Align::Left, true, 600); }
    panel(c, 40, 480, 1200, 150); const char* H1[4] = {"", T("Walk", "Laufen"), T("Jump", "Springen"), T("Yawn", "Gähnen")}; const char* R[3][4] = {{"Nick", "A  D", "W", T("Space", "Leertaste")}, {"Nuck", "←  →", "↑", "Enter"}, {T("Gamepad", "Gamepad"), T("Stick", "Stick"), "A", "X / B"}};
    for (int k = 0; k < 4; k++) { const float x = 90 + k * 168; text(c, H1[k], x, 508, 20, CYAN, Align::Left, 700); for (int r = 0; r < 3; r++) text(c, R[r][k], x, 538 + r * 29, 22, k ? WHITE : r == 0 ? "#9cc4ff" : r == 1 ? "#ffc285" : PINK, Align::Left, 700, 160); }
    box(c, T("Alone you may use all keys. Down and jump: drop through a board. Esc or P: a short nap (pause). F: full screen. M: quiet.", "Allein gelten alle Tasten. Runter und Springen: durch ein Brett fallen. Esc oder P: Nickerchen (Pause). F: Vollbild. M: Ton aus."), 786, 494, 420, 122, 20, PINK, Align::Left, true);
    button(c, 1, 490, 648, 300, 54, back == "go" ? T("Off to work", "An die Arbeit") : T("Back", "Zurück"), PRIMARY, true, 28);
  }
};
struct Options : State {
  float t = 0; void enter(const Arg&) override { focus(1); Main::setCursor(true); } void update(double dt) override { t += (float)dt; }
  void input(double) override {
    int k = clicked(); if (k == 1 || I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); return; } auto step = [](float v, int d) { return U::clamp(std::round(v * 10 + d) / 10, 0, 1); };
    if (k == 2 || k == 3) A::setMusicVol(step(A::musicVol, k == 2 ? -1 : 1)); if (k == 4 || k == 5) { A::setSfxVol(step(A::sfxVol, k == 4 ? -1 : 1)); A::sfx("yawn1", 0.9f); } if (k == 6) { Main::toggleFullscreen(); A::sfx("button", 0.8f); } if (k == 7) { setEnglish(!english); A::voice("de1"); } if (k == 8) { Store::setBool("kids", !Store::getBool("kids", false)); A::sfx("button", 0.8f); }
  }
  void draw(Canvas& c) override {
    drawHouse(c, openTo(), 1, t); c.fillStyle(rgba(20, 8, 60, 0.45f)); c.fillRect(0, 0, W, H); panel(c, 290, 60, 700, 590); label(c, T("OPTIONS", "OPTIONEN"), 640, 116, 52, YELLOW, Align::Center);
    auto bar = [&](int id, float y, const char* n, float v) { text(c, n, 340, y + 24, 25, WHITE, Align::Left, 600, 260); button(c, id, 620, y, 50, 46, "–", QUIET, v > 0.01f, 28); button(c, id + 1, 890, y, 50, 46, "+", QUIET, v < 0.99f, 28); for (int i = 0; i < 10; i++) { c.beginPath(); c.roundRect(688 + i * 18.8f, y + 10, 13, 26, 4); c.fillStyle(i < std::lround(v * 10) ? css(YELLOW) : rgba(255, 255, 255, 0.16f)); c.fill(); } };
    bar(2, 168, T("Music", "Musik"), A::musicVol); bar(4, 232, T("Voices and sounds", "Stimmen, Geräusche"), A::sfxVol); text(c, T("Full screen", "Vollbild"), 340, 320, 25); button(c, 6, 620, 296, 320, 48, Main::isFullscreen() ? T("On", "An") : T("Off", "Aus"), NORMAL, true, 25); text(c, T("Language", "Sprache"), 340, 384, 25); button(c, 7, 620, 360, 320, 48, english ? "English" : "Deutsch", NORMAL, true, 25);
    const bool kids = Store::getBool("kids", false); text(c, T("For little ones", "Für die Kleinen"), 340, 448, 25, WHITE, Align::Left, 600, 260); button(c, 8, 620, 424, 320, 48, kids ? T("On", "An") : T("Off", "Aus"), kids ? PRIMARY : NORMAL, true, 25); box(c, T("No alarm clock, nine lives, slower children who sleep longer.", "Kein Wecker, neun Leben, langsamere Kinder, die länger schlafen."), 340, 486, 600, 60, 21, PINK, Align::Center, true); button(c, 1, 500, 572, 280, 52, T("Back", "Zurück"), PRIMARY, true, 27);
  }
};
/* ---------- the house from top to bottom: a floor, and then a room on it ---------- */
struct Floors : State {
  float t = 0; int sel = 0; enum { BACK = 1, FLOOR = 100, ROOM = 200 };
  void enter(const Arg&) override { t = 0; tidy(); theme(); Main::setCursor(true); const double sum = eve.score[0] + eve.score[1]; if (!Test::autoplay && sum > Store::getNum("best", 0)) Store::set("best", sum); const int at = eve.level > 0 ? std::min(eve.level, openTo()) : openTo(); sel = floorOf(at); focus(ROOM + numberIn(at)); }
  void update(double dt) override { t += (float)dt; }
  void input(double) override {
    const int k = clicked(); if (I::hit("back") || k == BACK) { A::sfx("button", 0.8f); Main::setState("title"); return; } int h = I::lastDevice == "mouse" ? hovered() : focused(); if (k >= FLOOR && k < FLOOR + FLOORS) h = k; if (h >= FLOOR && h < FLOOR + FLOORS && h - FLOOR <= floorOf(openTo())) sel = h - FLOOR; if (k >= FLOOR && k < ROOM) { A::sfx("button", 0.6f); focus(ROOM + (sel == floorOf(openTo()) ? numberIn(openTo()) : 0)); }
    if (k >= ROOM) { A::sfx("button", 0.8f); const int p = eve.players, l = sel * 14 + k - ROOM; newEvening(p, l); Main::setState(l == 0 ? "house" : "play"); }
  }
  void draw(Canvas& c) override {
    drawHouse(c, openTo(), 1, t, sel); panel(c, 24, 20, 690, 680); label(c, T("WHO IS STILL AWAKE?", "WER IST NOCH WACH?"), 369, 62, 40, YELLOW, Align::Center, 640); const int top = floorOf(openTo());
    for (int f = 0; f < FLOORS; f++) { const float y = 532 - f * 62; const bool on = f <= top; button(c, FLOOR + f, 46, y, 264, 50, on ? floorName(f) : "…", f == sel ? PRIMARY : NORMAL, on, 24); }
    label(c, floorName(sel), 510, 118, 34, WHITE, Align::Center, 360); fit(c, "star1", 440, 160, 30, 30, "T"); text(c, std::to_string(starsOn(sel)) + " / " + std::to_string(levelsOn(sel) * 3), 464, 160, 23, YELLOW, Align::Left, 700);
    for (int i = 0; i < levelsOn(sel); i++) {
      const int l = sel * 14 + i; const float x = 330 + (i % 4) * 92.f, y = 190 + (i / 4) * 110.f; const bool on = l <= openTo(), boss = i == 13 || l == 99, fun = LEVEL[l].gear[0] == 'R' || LEVEL[l].gear[0] == 'K'; button(c, ROOM + i, x, y, 80, 62, on ? (boss || fun ? " " : std::to_string(l + 1)) : " ", l == openTo() ? PRIMARY : NORMAL, on, 28);
      if (boss) fit(c, sel == 0 ? "bo_stand" : sel == 1 ? "wu_stand" : sel == 2 ? "bl_stand" : sel == 3 ? "tr_stand" : sel == 4 ? "wz_stand" : sel == 5 ? "sc2_stand" : sel == 6 ? "pu_stand" : "so_stand", x + 40, y + 29, 60, 54, "F"); else if (fun) fit(c, LEVEL[l].gear[0] == 'R' ? "d_moon" : "pillow", x + 40, y + 31, 52, 46, "F"); if (!on) { c.beginPath(); c.roundRect(x, y, 80, 62, 16); c.fillStyle(rgba(44, 32, 76, 0.78f)); c.fill(); if (!boss) label(c, "?", x + 40, y + 32, 28, "#8c7fb8", Align::Center); }
      for (int s = 0; s < 3; s++) fit(c, s < starsOf(l) ? "star1" : "star0", x + 16 + s * 24, y + 82, 24, 24, "F"); }
    const int h = I::lastDevice == "mouse" ? hovered() : focused(); const int l = h >= ROOM && h < ROOM + levelsOn(sel) ? sel * 14 + h - ROOM : -1; if (l >= 0 && l <= openTo()) { text(c, LEVEL[l].gear[0] == 'B' ? BOSSNAME[floorOf(l)][!english] : LEVEL[l].gear[0] == 'R' || LEVEL[l].gear[0] == 'K' ? (english ? LEVEL[l].en : LEVEL[l].de) : roomName(l), 510, 632, 22, CYAN, Align::Center, 700, 370); }
    button(c, BACK, 46, 634, 264, 48, T("Back", "Zurück"), QUIET, true, 24); text(c, eve.players == 2 ? T("Two players", "Zu zweit") : T("One player", "Allein"), 510, 666, 20, PINK, Align::Center, 600, 360);
  }
};
struct Album : State {
  float t = 0; int page = 0; enum { BACK = 1, PREV, NEXT }; void enter(const Arg&) override { t = 0; page = std::min(page, FLOORS - 1); focus(NEXT); Main::setCursor(true); } void update(double dt) override { t += (float)dt; }
  void input(double) override { const int k = clicked(); if (k == BACK || I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); } if (k == PREV || k == NEXT) { A::sfx("page", 0.8f); page = (page + (k == NEXT ? 1 : FLOORS - 1)) % FLOORS; } }
  void draw(Canvas& c) override {
    drawHouse(c, openTo(), 1, t); c.fillStyle(rgba(20, 8, 60, 0.5f)); c.fillRect(0, 0, W, H); panel(c, 90, 24, 1100, 608); label(c, T("ALBUM OF DREAMS", "TRAUMALBUM"), 140, 74, 44, YELLOW, Align::Left, 520); label(c, floorName(page), 800, 76, 30, WHITE, Align::Center, 300); label(c, std::to_string(dreamsSeen()) + T(" of ", " von ") + std::to_string(DREAMS), 1140, 76, 30, CYAN, Align::Right, 180);
    const int n = page == 7 ? 4 : 8; for (int q = 0; q < n; q++) { const int i = page * 8 + q; const float x = 243 + (q % 4) * 264.7f, y = (n == 4 ? 356 : 232) + (q / 4) * 258; const bool on = dreamSeen(i); c.beginPath(); c.roundRect(x - 122, y - 118, 244, 244, 18); c.fillStyle(rgba(255, 255, 255, on ? 0.12f : 0.05f)); c.fill(); if (on) fit(c, dreamPic(i).c_str(), x, y - 18 + std::sin(t * 1.6f + q) * 4, 190, 176, "A"); else label(c, "?", x, y - 14, 110, "#6a5a9a", Align::Center); text(c, on ? dreamName(i) : T("not dreamt yet", "noch nicht geträumt"), x, y + 102, 21, on ? WHITE : "#9a8cc4", Align::Center, 700, 232); }
    button(c, PREV, 200, 650, 230, 52, T("Floor below", "Ein Stock tiefer"), NORMAL, true, 23); button(c, BACK, 525, 650, 230, 52, T("Back", "Zurück"), PRIMARY, true, 27); button(c, NEXT, 850, 650, 230, 52, T("Floor above", "Ein Stock höher"), NORMAL, true, 23);
  }
};
/* ---------- between the floors one looks at the house: behind one of them it is dark now, and above it somebody is still up ---------- */
struct House : State {
  float t = 0, wait = 6, calm = 2.6f; bool first = true; int f = 0;
  void enter(const Arg&) override { t = 0; tidy(); f = eve.level >= 99 ? 8 : floorOf(eve.level); first = eve.level == 0; static const float LONG[9] = {0, 5.2f, 7.2f, 8.6f, 8.6f, 6.7f, 11.2f, 4.4f, 6.3f}; if (first) { A::layers(""); A::music("title", 0.55f); A::voice("intro"); wait = english ? 13.2f : 11.5f; } else { A::layers(""); A::music(""); A::jingle("j_won", 1); wait = calm + LONG[f] + 0.5f; for (int i = 0; i < eve.players; i++) eve.lives[i] = std::max(eve.lives[i], eve.kids ? 9 : 4); } Main::setCursor(false); ahead(roomPic(eve.level)); }
  float second() const { return english ? 7.3f : 6.5f; }
  void update(double dt) override { const float a = t; t += (float)dt; if (first && a < second() && t >= second()) A::voice("tired"); if (!first && a < 1.0f && t >= 1.0f) A::sfx("lamp", 1); if (!first && a < calm && t >= calm) { A::music("title", 0.45f); A::voice("up" + std::to_string(f)); } if (t > wait) Main::setState("play"); }
  void input(double) override { if (t > 0.5f && (I::hit("confirm") || I::hit("back") || I::mouse.clicked)) { A::sfx("button", 0.6f); Main::setState("play"); } }
  void draw(Canvas& c) override {
    const float u = U::clamp(t / wait, 0, 1), up = U::clamp((t - calm) / 1.6f, 0, 1), e = up * up * (3 - 2 * up); const int g0 = std::min(f, FLOORS - 1); const float z = first ? 1 + 0.25f * u : 1.75f + 0.12f * u, cx = U::lerp(640, 800, std::min(1.f, (z - 1) / 0.6f)), yb = first ? 514 : U::lerp((STOREY[std::max(0, g0 - 1)] + STOREY[std::max(1, g0)]) / 2, (STOREY[g0] + STOREY[g0 + 1]) / 2, e), cy = U::lerp(360, yb, std::min(1.f, (z - 1) / 0.6f));
    c.save(); c.translate(640, 360); c.scale(z, z); c.translate(-std::min(cx, 1280 - 640 / z), -U::clamp(cy, 360 / z, 720 - 360 / z)); drawHouse(c, eve.level, first ? 1 : U::clamp((t - 1) * 3, 0, 1), t, !first && up > 0.5f ? g0 : -1); c.restore();
    c.fillStyle(linear(0, 540, 0, 720).stop(0, rgba(20, 8, 60, 0)).stop(1, rgba(20, 8, 60, 0.9f))); c.fillRect(0, 540, W, 180);
    if (first) { box(c, t < second() ? T("Once upon a time there was a house where nobody would sleep.", "Es war einmal ein Haus, in dem niemand schlafen wollte.") : T("Only two were tired. Very tired.", "Nur zwei waren müde. Sehr müde."), 140, 590, 1000, 90, 34, WHITE, Align::Center, true, 700); if (t > second()) { mouse(c, t < second() + 2.3f ? "nick_yawn" : "nick_stand", 250, 560, 190, t); mouse(c, t < second() + 2.3f ? "nuck_stand" : "nuck_yawn", 430, 566, 196, t + 1); } return; }
    if (eve.through && f < 8) { const int b = g0 - 1; panel(c, 50, 70, 500, 250 + eve.players * 38); label(c, T("THIS FLOOR IS ASLEEP", "DIE ETAGE SCHLÄFT"), 300, 122, 38, YELLOW, Align::Center, 450); text(c, floorName(b), 300, 162, 24, CYAN, Align::Center, 700); for (int i = 0; i < eve.players; i++) { text(c, i ? "Nuck" : "Nick", 100, 206 + i * 38, 27, i ? "#ffc285" : "#9cc4ff", Align::Left, 700); text(c, U::fmt(eve.score[i]), 500, 206 + i * 38, 27, WHITE, Align::Right, 700); } const float y = 210 + eve.players * 38; text(c, T("Stars on this floor", "Sterne auf der Etage"), 100, y, 24, PINK, Align::Left, 600); text(c, std::to_string(starsOn(b)) + " / 42", 500, y, 24, PINK, Align::Right, 700); text(c, T("Dreams tonight", "Träume heute"), 100, y + 36, 24, PINK, Align::Left, 600); text(c, std::to_string(eve.dreams), 500, y + 36, 24, PINK, Align::Right, 700); }
    static const char* const E[9] = {"", "On the first floor, somebody was saving the world.", "On the second floor, the bathtub was full. So was the floor.", "On the third floor, they were practising. All of them. At once.", "On the fourth floor, even the flowers were asleep. Only the flowers.", "On the fifth floor, the moon was very close.", "In the attic it was dark. And nobody had made that noise. Really, nobody.", "Now only the roof was left.", "And then the sun woke up. Much too early."};
    static const char* const D[9] = {"", "Im ersten Stock rettete gerade jemand die Welt.", "Im zweiten Stock war die Badewanne voll. Der Fußboden auch.", "Im dritten Stock wurde geübt. Von allen. Gleichzeitig.", "Im vierten Stock schliefen sogar die Blumen. Aber nur die Blumen.", "Im fünften Stock war der Mond schon ganz nah.", "Auf dem Dachboden war es dunkel. Und niemand hatte das Geräusch gemacht. Wirklich niemand.", "Jetzt fehlte nur noch das Dach.", "Und dann wurde die Sonne wach. Viel zu früh."};
    if (t > calm) { c.globalAlpha(U::clamp((t - calm) * 2, 0, 1)); box(c, english ? E[f] : D[f], 120, 596, 1040, 96, 32, WHITE, Align::Center, true, 700); c.globalAlpha(1); }
  }
};
struct Over : State {
  float t = 0; enum { AGAIN = 1, HOME }; void enter(const Arg&) override { t = 0; tidy(); focus(AGAIN); Main::setCursor(true); A::layers(""); A::music("title", 0.6f); const double s = eve.score[0] + eve.score[1]; if (!Test::autoplay && s > Store::getNum("best", 0)) Store::set("best", s); } void update(double dt) override { t += (float)dt; }
  void input(double) override { int k = clicked(); if (I::hit("back")) k = HOME; if (k < 0) return; A::sfx("button", 0.8f); if (k == AGAIN) { const int r = eve.level, d = eve.dreams, l = eve.letters, a = eve.score[0] / 2, b = eve.score[1] / 2; newEvening(eve.players, r); eve.dreams = d; eve.letters = l; eve.score[0] = a; eve.score[1] = b; Main::setState("play"); } else Main::setState("floors"); }
  void draw(Canvas& c) override {
    drawHouse(c, eve.level, 1, t); c.fillStyle(rgba(20, 8, 60, 0.5f)); c.fillRect(0, 0, W, H); panel(c, 290, 110, 700, 490); label(c, eve.players == 2 ? T("SOUND ASLEEP!", "EINGESCHLAFEN!") : T("SOUND ASLEEP!", "EINGESCHLAFEN!"), 640, 176, 60, YELLOW, Align::Center, 640); if (eve.players == 2) { mouse(c, "nick_asleep", 530, 366, 130, t); mouse(c, "nuck_asleep", 750, 366, 130, t + 1); } else mouse(c, "nick_asleep", 640, 372, 150, t); zzz(c, 700, 260, t, 40);
    box(c, T("You only wanted to close your eyes for a second. The children are still bouncing on the sofa.", "Nur mal kurz die Augen zumachen … Die Kinder hüpfen immer noch auf dem Sofa."), 340, 386, 600, 66, 23, PINK, Align::Center, true); text(c, U::fmt(eve.score[0] + eve.score[1]) + T(" points", " Punkte"), 640, 470, 30, WHITE, Align::Center, 700); button(c, AGAIN, 330, 510, 360, 60, T("This room again", "Dieses Zimmer noch mal"), PRIMARY, true, 27); button(c, HOME, 710, 510, 240, 60, T("To the house", "Zum Haus"), QUIET, true, 25);
  }
};
struct End : State {
  float t = 0; bool record = false; enum { BED = 15 }; static float at(int i) { static const float E[5] = {0.6f, 5.8f, 9.6f, 15.4f, 22}, D[5] = {0.6f, 6.0f, 9.9f, 15.6f, 21.6f}; return (english ? E : D)[i]; }
  void enter(const Arg&) override { t = 0; tidy(); focus(1); Main::setCursor(false); A::layers(""); A::music("title", 0.5f); const double s = eve.score[0] + eve.score[1]; record = s > Store::getNum("best", 0); if (record && !Test::autoplay) Store::set("best", s); ahead("ending"); }
  void update(double dt) override { const float a = t; t += (float)dt; for (int i = 0; i < 3; i++) if (a < at(i) && t >= at(i)) A::voice("end" + std::to_string(i + 1)); if (a < at(3) && t >= at(3)) { A::music("finale", 0.95f); A::sfx("yawn_long", 0.8f); } if (a < at(4) && t >= at(4)) { A::voice("end4"); Main::setCursor(true); } }
  void input(double) override { const int k = clicked(); if (t < at(4) + 1) { if (t > 1 && (I::hit("confirm") || I::hit("back") || I::mouse.clicked)) { for (int i = 1; i < 5; i++) if (t < at(i)) { t = at(i) - 0.02f; break; } } return; } if (k == 1 || I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); } }
  void draw(Canvas& c) override {
    if (t < at(3)) {
      drawHouse(c, LEVELS, 1, t); c.fillStyle(linear(0, 540, 0, 720).stop(0, rgba(20, 8, 60, 0)).stop(1, rgba(20, 8, 60, 0.9f))); c.fillRect(0, 540, W, 180); const bool two = t > at(1); if (two) { fit(c, "cloud2", 400, 560, 560, 150, "E"); const int s = (int)((t - at(1)) / 1.7f) % 2; mouse(c, s ? "nick_yawn" : "nick_stand", 300, 566, 220, t, std::sin(t * 1.5f) * 0.04f); mouse(c, s ? "nuck_stand" : "nuck_yawn", 500, 572, 226, t + 1, std::sin(t * 1.3f + 1) * 0.05f); zzz(c, 360, 330, t, 34); }
      box(c, t < at(1) ? T("Now the whole house was asleep.", "Nun schlief das ganze Haus.") : t < at(2) ? T("Almost the whole house.", "Fast das ganze Haus.") : T("But who is going to put the dormice to bed?", "Aber wer bringt eigentlich die Bilche ins Bett?"), 120, 600, 1040, 90, 38, WHITE, Align::Center, true, 700); return; }
    const float u = U::clamp((t - at(3)) / 1.6f, 0, 1), z = 1.10f - 0.10f * U::clamp((t - at(3)) / 14, 0, 1); c.fillStyle("#0c0626"); c.fillRect(0, 0, W, H); c.globalAlpha(u); c.save(); c.translate(640, 360); c.scale(z, z); c.drawImage(pic("ending"), -640, -360, W, H); c.restore(); c.globalAlpha(1); zzz(c, 660, 340, t, 30);
    if (t < at(4)) return; const float v = U::clamp((t - at(4)) / 0.8f, 0, 1); c.globalAlpha(v); c.fillStyle(linear(0, 500, 0, 720).stop(0, rgba(12, 6, 38, 0)).stop(0.55, rgba(12, 6, 38, 0.88f)).stop(1, rgba(12, 6, 38, 0.95f))); c.fillRect(0, 500, W, 220); label(c, T("GOOD NIGHT!", "GUTE NACHT!"), 60, 622, 58, YELLOW, Align::Left, 430);
    std::string s = eve.players == 2 ? "Nick " + U::fmt(eve.score[0]) + "   ·   Nuck " + U::fmt(eve.score[1]) : U::fmt(eve.score[0]) + T(" points", " Punkte"); if (record) s += T("   ·   best evening!", "   ·   bester Abend!"); text(c, s, 60, 682, 24, WHITE, Align::Left, 700, 620); text(c, std::to_string(starsAll()) + T(" of 300 stars", " von 300 Sternen") + "   ·   " + std::to_string(dreamsSeen()) + T(" of 60 dreams", " von 60 Träumen"), 492, 626, 23, PINK, Align::Left, 700, 480); button(c, 1, 980, 640, 260, 54, T("To the house", "Zum Haus"), PRIMARY, true, 26); c.globalAlpha(1);
  }
};
}  // namespace
void initMenus() { registerState("title", new Title); registerState("help", new Help); registerState("options", new Options); registerState("album", new Album); registerState("floors", new Floors); registerState("house", new House); registerState("over", new Over); registerState("end", new End); }
}  // namespace GM
