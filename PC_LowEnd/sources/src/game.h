// LOW END: the data and helpers shared by the seven games and the menus
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "states.h"

namespace LE {
constexpr float W = 1280, H = 720;
extern std::string dataDir;

/* ---------- two languages ---------- */
namespace Lang {
bool de();
void set(bool german);
void initFromSystem();
}
inline const char* L(const char* en, const char* de) { return Lang::de() ? de : en; }
inline std::string L(const std::string& en, const std::string& de) { return Lang::de() ? de : en; }
std::string num(double v, int decimals = 0);

/* ---------- music ---------- */
namespace Music {
// pitch classes: 0 = C. German names use H for B and B for B flat, as taught at school.
std::string pcName(int pc, bool flat = false);
std::string noteName(int midi, bool octave = false);
const char* intervalName(int semis);
// the strings of the bass (low to high) as MIDI notes: B0 E1 A1 D2 G2
int stringCount();
int openString(int s);          // s = 0 is the lowest string
int midiAt(int s, int fret);
}

/* ---------- the player's bass ---------- */
struct BassLook {
  int shape = 0;       // 0 classic, 1 offset, 2 bird, 3 short-scale
  int color = 0;       // see bassColor
  int guard = 0;       // pickguard: 0 white, 1 black, 2 tortoise, 3 none
  int board = 0;       // fretboard: 0 rosewood, 1 maple, 2 ebony
  bool five = false;   // five strings
};
BassLook& look();
void saveLook();
Rgb bassColor(int i);
const char* colorName(int i);
int colorCount();
int colorNeeds(int i);       // stars needed
int shapeNeeds(int i);
namespace Draw {
// the bass, lying, neck to the left: x, y the middle of the body, scale 1 = about 600 px long
void bass(Canvas& ctx, float x, float y, float scale, float angle, const BassLook& b);
}

/* ---------- a fretboard on screen ---------- */
struct Neck {
  float x = 80, y = 470, w = 1120, h = 170;
  int frets = 12;
  int strings() const;
  float fretX(int fret) const;        // the middle of a fret (0: the nut)
  float stringY(int s) const;         // s = 0 lowest string (at the bottom)
  bool hit(float mx, float my, int& s, int& fret) const;
  void draw(Canvas& ctx, bool names = false) const;
  void dot(Canvas& ctx, int s, int fret, Rgb c, const std::string& label = "", float r = 15) const;
};

/* ---------- stars, the career ---------- */
enum Game { LOCKIN = 0, ROOTS, WALK, RUSH, EAR, PEDALS, SOUNDCHECK, GAMES };
const char* gameName(int g);
const char* gameSong(int g);
void bestStars(int game, int level, int stars);
int stars(int game, int level);
int totalStars();
struct Venue { const char* en; const char* de; const char* bg; int needs; };
const std::vector<Venue>& venues();
int venueReached();          // the highest venue unlocked
bool gigPlayed(int v);
void setGigPlayed(int v, int stars);
int gigStars(int v);

/* ---------- gfx.cpp ---------- */
namespace Gfx {
void init(const std::string& dataDir);
const Img& painting(const std::string& name);
void scenery(Canvas& ctx, const std::string& name, float dim = 0, float t = 0, bool drift = false);
void picture(Canvas& ctx, const Img& im, float cx, float cy, float maxW, float maxH, float alpha = 1);
void forget(const Img* im);
void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a);
void burst(float x, float y, Rgb c, int n, float speed = 120);
void floatText(float x, float y, const std::string& s, Rgb c, float size = 20);
void fxUpdate(float dt);
void fxDraw(Canvas& ctx);
void fxClear();
std::string hex(Rgb c);
}  // namespace Gfx

/* ---------- screens.cpp: drawing helpers, buttons, menus ---------- */
namespace UI {
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fffaf0", Align align = Align::Center);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#ffffff", Align align = Align::Center, int weight = 700);
void plain(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align = Align::Left, int weight = 700, float maxW = 0);
void panel(Canvas& ctx, float x, float y, float w, float h, float a = 0.6f, float r = 16);
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col, Align align = Align::Left, int weight = 600, bool outline = false);
bool inRect(float mx, float my, float x, float y, float w, float h);
float fit(Canvas& ctx, const std::string& s, float maxW, float size, int weight = 800, const char* what = "label");
void beginFrame();
enum Style { NORMAL = 0, PRIMARY, QUIET, TOGGLE_ON, CHOICE };
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 20);
void region(int id, float x, float y, float w, float h);
int clicked();
int hovered();
bool keyNav(bool on);
void focus(int id);
void cursor(Canvas& ctx);
void padPointer(float dt);
void clearFrame();
struct Item { std::function<std::string()> label; std::function<void()> action; std::function<void(int)> adjust; };
struct Menu { std::vector<Item> items; int sel = 0; float y = 300, w = 440, h = 52, gap = 8, cx = W / 2; };
void menuInput(Menu& m);
void menuDraw(Canvas& ctx, Menu& m, float t);
struct Pause {
  int sel = 0; bool help = false; std::function<void(Canvas&)> helpPage;
  int input();
  void draw(Canvas& ctx, float t);
};
void star(Canvas& ctx, float x, float y, float r, bool filled);
void stars(Canvas& ctx, float cx, float y, float r, int n, int of = 3);
void howtoPage(Canvas& ctx, int game);
void meter(Canvas& ctx, float x, float y, float w, float h, float v, Rgb c);
// the input box shown in every game when a real bass is connected: level and the last note heard
void bassBadge(Canvas& ctx, float x, float y);
// the bar at the top of a game: name, a second line, two lines on the right
void topBar(Canvas& ctx, const std::string& head, const std::string& sub, const std::string& r1, const std::string& r2);
// the result: dims the screen, title, stars, lines, buttons 30 again, 31 choose, 32 main menu
void resultPanel(Canvas& ctx, const std::string& head, int stars, const std::vector<std::string>& lines);
void init();
}  // namespace UI

/* ---------- the frame of every game ---------- */
bool paused();
void pauseGame();   // the window lost the focus
extern bool pausedFlag, inGame;
struct GameState : State {
  int game, levels; float t = 0; int level = -1; bool picking = true; int gig = -1;
  UI::Pause pause;
  GameState(int g, int nLevels);
  void enter(const Arg& a) override;
  void input(double dt) override;
  void update(double dt) override;
  void draw(Canvas& ctx) override;
  virtual std::string levelName(int i) = 0;
  virtual std::string levelNote(int) { return ""; }
  virtual std::string bgName() = 0;
  virtual void start(int lvl) = 0;
  virtual void play(double dt) = 0;
  virtual void tick(double dt) = 0;
  virtual void scene(Canvas& ctx) = 0;
  virtual bool onBack() { return false; }
  virtual std::string info() { return ""; }
  virtual void leaving() {}
  void finish(int stars);
  // the end of a round: the result panel (buttons 30 again, 31 choose, 32 main menu)
  bool done = false; int doneStars = 0;
  void endWith(int stars);
  bool doneInput();             // true while the result is shown (handles its buttons)
  void toPicker();
  void leave();
};

/* ---------- the bass played (from the input or a test) ---------- */
struct Played { double beat; float midi; };
// notes heard from the real bass since the last call, as beats of the running track
std::vector<Played> playedNotes();

// pitches (MIDI) heard from the real bass since the last call, without timing (BassIn::update() runs first)
std::vector<float> playedPitches();

// a cursor on a fretboard: mouse click, arrows/WASD + Space/Enter, D-pad + A (the pointer follows the cursor)
struct NeckPick {
  int s = 0, f = 0; bool show = false; int fmin = 0, fmax = 12;
  bool pick(const Neck& n, int& ps, int& pf);
  void draw(Canvas& ctx, const Neck& n) const;
};

void initLockIn();
void initRoots();
void initWalk();
void initRush();
void initEar();
void initPedals();
void initSoundcheck();

namespace Test {
extern bool autoplay;
extern int level;
extern bool fakeBass;    // --bass: the autoplay plays through the (test) bass input
extern std::function<std::string()> info;
}
}  // namespace LE
