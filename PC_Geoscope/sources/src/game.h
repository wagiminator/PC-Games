// GEOSCOPE: the data and helpers shared by the seven games and the menus
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "states.h"

namespace GEO {
constexpr float W = 1280, H = 720;
extern std::string dataDir;

/* ---------- two languages: every text is written in English and in German ---------- */
namespace Lang {
bool de();
void set(bool german);
void initFromSystem();
}
inline const char* L(const char* en, const char* de) { return Lang::de() ? de : en; }
inline std::string L(const std::string& en, const std::string& de) { return Lang::de() ? de : en; }
std::string num(double v, int decimals = 0);  // with a decimal comma in German

/* ---------- the specimens: minerals, rocks, volcanic and deep-sea finds ---------- */
enum Kind { MINERAL = 0, ROCK, VOLCANIC, OCEAN, KINDS };
struct MineralData {
  const char* formula;
  float hMin, hMax;           // Mohs hardness (kyanite: along / across)
  const char* streakEn; const char* streakDe; Rgb streak; bool noStreak;  // noStreak: harder than the plate
  const char* lusterEn; const char* lusterDe;
  const char* cleaveEn; const char* cleaveDe;
  float sg;                   // density
  int magnet;                 // 0 none, 1 weak, 2 strong
  int acid;                   // 0 none, 1 only as powder, 2 fizzes
  int uv;                     // 0 none, 1 glows
  Rgb uvCol;
  const char* lensEn; const char* lensDe;   // what the hand lens shows: habit, faces, striations
  int level;                  // the field day from which it can turn up (0..5)
};
struct Spec {
  const char* id; int kind;
  const char* en; const char* de;
  const char* factEn; const char* factDe;
  const MineralData* m;       // minerals only
};
const std::vector<Spec>& specs();
const Spec* spec(const std::string& id);
inline const char* nameOf(const Spec& s) { return L(s.en, s.de); }
inline const char* factOf(const Spec& s) { return L(s.factEn, s.factDe); }
namespace Cabinet {
bool has(const std::string& id);
bool add(const std::string& id);     // true if it is new
int count(int kind = -1);
int total(int kind = -1);
extern std::string fresh;            // the last new find (shown on the title)
}

/* ---------- gfx.cpp ---------- */
namespace Gfx {
void init(const std::string& dataDir);
const Img& painting(const std::string& name);
void scenery(Canvas& ctx, const std::string& name, float dim = 0, float t = 0, bool drift = false);
const Img& specimen(const std::string& id);   // data/spec/<id>.png
// a picture fitted into a box (keeps its shape), at whole device pixels, cached at the screen size
void picture(Canvas& ctx, const Img& im, float cx, float cy, float maxW, float maxH, float alpha = 1);
void forget(const Img* im);   // a picture whose pixels changed: drop its copies at screen size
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
float formula(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align = Align::Left, bool draw = true);
void panel(Canvas& ctx, float x, float y, float w, float h, float a = 0.6f, float r = 16);
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col, Align align = Align::Left, int weight = 600, bool outline = false);
bool inRect(float mx, float my, float x, float y, float w, float h);
// buttons: drawn and registered during draw, answered during the next input (mouse, keyboard focus, gamepad)
void beginFrame();                     // call at the start of every draw
enum Style { NORMAL = 0, PRIMARY, QUIET, TOGGLE_ON, CHOICE };
float fit(Canvas& ctx, const std::string& s, float maxW, float size, int weight = 800, const char* what = "label");
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 20);
void region(int id, float x, float y, float w, float h);   // clickable without drawing
int clicked();                         // in input(): the id pressed this frame, or -1
int hovered();                         // in draw(): the id under the pointer (last frame), or -1
bool keyNav(bool on);                  // arrow keys move a focus between buttons (default on); returns the old value
void focus(int id);
void cursor(Canvas& ctx);              // the pointer of the gamepad
void padPointer(float dt);             // the left stick moves the mouse pointer, A clicks, B is back
// a list of items with the arrow keys and the mouse (menus)
struct Item { std::function<std::string()> label; std::function<void()> action; std::function<void(int)> adjust; };
struct Menu { std::vector<Item> items; int sel = 0; float y = 300, w = 440, h = 52, gap = 8, cx = W / 2; };
void menuInput(Menu& m);
void menuDraw(Canvas& ctx, Menu& m, float t);
// the pause panel of every game: 1 go on, 2 how to play, 3 leave
struct Pause {
  int sel = 0; bool help = false; std::function<void(Canvas&)> helpPage;
  int input();
  void draw(Canvas& ctx, float t);
};
// a found specimen: picture, name and fact on a card
void specCard(Canvas& ctx, const Spec& s, float x, float y, float w, float h, bool isNew = false);
void star(Canvas& ctx, float x, float y, float r, bool filled);
void stars(Canvas& ctx, float cx, float y, float r, int n, int of = 3);
void clearFrame();                     // forget the buttons drawn so far in this frame (under the pause panel)
void howtoPage(Canvas& ctx, int game);
void init();
}  // namespace UI

/* ---------- the games ---------- */
enum Game { FIELDLAB = 0, MICROSCOPE, LAYERS, LAVA, MAGMA, WATCH, OCEANG, GAMES };
const char* gameName(int g);
const char* gameSong(int g);
void initFieldLab();
void initMicroscope();
void initLayers();
void initLava();
void initMagma();
void initWatch();
void initOcean();
bool paused();
void pauseGame();
extern bool pausedFlag, inGame;
// a find goes into the cabinet; shows it on the next title visit
void found(const std::string& id);
// the result of a round: stars 0..3 kept as the best per game and level
void bestStars(int game, int level, int stars);
int stars(int game, int level);

// the frame of every game: the level picker, pause (Esc, P, Start), music, effects and the pad pointer
struct GameState : State {
  int game, levels; float t = 0; int level = -1; bool picking = true;
  UI::Pause pause;
  GameState(int g, int nLevels);
  void enter(const Arg& a) override;
  void input(double dt) override;
  void update(double dt) override;
  void draw(Canvas& ctx) override;
  virtual std::string levelName(int i) = 0;
  virtual std::string levelNote(int) { return ""; }
  virtual void start(int lvl) = 0;          // begin a level
  virtual void play(double dt) = 0;         // input while playing
  virtual void tick(double dt) = 0;         // the game clock while playing
  virtual void scene(Canvas& ctx) = 0;      // the picture (also behind the picker)
  virtual bool onBack() { return false; }   // Esc / pad B: true if the game used it (closing an overlay)
  virtual std::string info() { return ""; }
  void finish(int stars);                   // keep the result; the game shows its own end panel
  void toPicker();                          // back to the level picker
  void leave();                             // back to the title
};

namespace Test {
extern bool autoplay;
extern int level;
extern std::function<std::string()> info;
}
}  // namespace GEO
