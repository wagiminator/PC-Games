// PAPER CRANES: the data and helpers shared by the three games and the menus
#pragma once
#include <array>
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "fold.h"

namespace PC {
constexpr float W = 1280, H = 720;
extern std::string dataDir;

/* ---------- the thousand cranes: every crane folded, carried home or earned goes onto the string ---------- */
namespace Senbazuru {
int count();                  // cranes so far (all garlands)
int onString();               // cranes on the current garland (0..999), or 1000 when a garland has just been finished
int garlands();               // finished garlands of a thousand
// add n cranes; returns true when this completes a garland (the wish ceremony follows)
bool add(int n);
int patternOf(int i);         // the paper of crane number i on the string
int unlocked();               // papers available: one more every hundred cranes
std::string wish();
}  // namespace Senbazuru

/* ---------- papers: a pattern on the front, a plain colour on the back ---------- */
constexpr int PAPERS = 10;
struct PaperDef { const char* name; Rgb a, b, c; Rgb back; };  // a: ground, b, c: pattern colours
extern const PaperDef PAPER[PAPERS];

/* ---------- players' controls (keyboard, mouse, gamepads) ---------- */
struct Ctrl {
  float ax = 0, ay = 0;              // -1..1
  bool act = false, actHit = false;  // held / pressed this frame (fold, blow, choose)
  bool alt = false, altHit = false;  // second button (draw air in, turn the fold line)
  bool undoHit = false, hintHit = false;
  bool mouse = false;                // follows the mouse this frame
  float mx = 0, my = 0;
};
// p 0 or 1; players 1 or 2. One player: all keys and pads; two: WASD + Space for 1, arrows + Enter for 2,
// two pads one each, one pad: player 2. The mouse belongs to player 1.
Ctrl readCtrl(int p, int players);
bool anyStart();                     // a pad's Start, Escape or P
bool anyGo();                        // confirm, A or a click

/* ---------- the choices ---------- */
enum Game { FOLD = 0, WIND, PUZZLE };
struct Setup {
  int players = 2;
  bool versus = false;   // together or against each other
  int paper = 0, paper2 = 1;
  int season = 0;        // wind: 0 spring .. 3 winter
  int puzzle = 0;
};
extern Setup setup;

/* ---------- gfx.cpp ---------- */
namespace Gfx {
void init(const std::string& dataDir);
const Img& painting(const std::string& name);
void scenery(Canvas& ctx, const std::string& name, float t, float dim = 0, bool drift = true);
void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a);
// a paper's pattern as a fill: tile of `tile` logical pixels; m maps paper coordinates (the original sheet, -0.5..0.5)
// to the screen, so the pattern sticks to the paper
void paperFill(Canvas& ctx, int paper, const Fold::Aff& sheetToScreen, double unitPx);
// a folded sheet: facets in layer order, sheet units to screen via (ox, oy, unit); flap: animated facets drawn on top
void sheet(Canvas& ctx, const Fold::Sheet& s, int paper, float ox, float oy, float unit, float alpha = 1, bool shadow = true);
void facet(Canvas& ctx, const Fold::Facet& f, int paper, float ox, float oy, float unit, float alpha = 1);
void twoSided(bool on);   // both sides of the paper show the pattern (flaps of two layers, the crane)
// a paper crane, side view, head to the right (dir -1: to the left). size: wingspan in pixels; flap 0..1 wing beat
void paperCrane(Canvas& ctx, float x, float y, float size, int paper, float flap, float dir = 1, float tilt = 0, float alpha = 1);
// a small crane on the garland, hanging (solid colours only)
void hangingCrane(Canvas& ctx, float x, float y, float size, int paper, float sway);
// the garlands on the title: 40 strings of 25
void garland(Canvas& ctx, float t, float x0, float x1, int strings, int first, int total);
void burst(float x, float y, Rgb c, int n, float speed = 120);
void petals(float x, float y, Rgb c, int n);
void floatText(float x, float y, const std::string& s, Rgb c, float size = 20);
void fxUpdate(float dt, float windX = 0);
void fxDraw(Canvas& ctx);
void fxClear();
std::string hex(Rgb c);
}  // namespace Gfx

/* ---------- screens.cpp ---------- */
namespace UI {
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fffaf0", Align align = Align::Center);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#ffffff", Align align = Align::Center, int weight = 700);
void panel(Canvas& ctx, float x, float y, float w, float h, float a = 0.55f);
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col, Align align = Align::Left);
bool inRect(float mx, float my, float x, float y, float w, float h);
struct Item {
  std::function<std::string()> label;
  std::function<void()> action;
  std::function<void(int)> adjust;
  std::function<bool()> hidden;
};
struct Menu { std::vector<Item> items; int sel = 0; float y = 300, w = 440, h = 54, gap = 10, cx = W / 2; };
void menuInput(Menu& m);
void menuDraw(Canvas& ctx, Menu& m, float t);
std::string playerName(int p);
std::string pairName();
// a simple choice list in a pause or result panel; returns the chosen index or -1
int choice(int& sel, int n, float x, float y, float w, float h, float gap, bool horizontal = false);
void choiceDraw(Canvas& ctx, int sel, const std::vector<std::string>& items, float x, float y, float w, float h, float gap, float t, bool horizontal = false);
// the pause panel of all three games: returns 1 go on, 2 how to play, 3 main menu (0: nothing yet)
struct Pause {
  int sel = 0; bool help = false; int game = 0;
  int input();
  void draw(Canvas& ctx, float t, const char* goOn, const char* note = "");
};
void howtoPage(Canvas& ctx, int game, float t);   // the page of a game, also shown from the pause
// a cursor hand for player p
void finger(Canvas& ctx, float x, float y, int p, bool pressed, float alpha = 1);
Rgb playerColour(int p);
void openSetup(int game);
void init();
}  // namespace UI

/* ---------- the games ---------- */
void initFolding();   // origami.cpp: fold a crane together
void initWind();      // wind.cpp: carry the cranes home
void initPuzzles();   // puzzle.cpp: folding puzzles
void initWish();      // wish.cpp: the thousandth crane
bool paused();
void pauseGame();
extern bool pausedFlag, inGame;

// after a game: cranes for the string; goes to the wish ceremony if a garland is complete, else to `next`
void reward(int cranes, const std::string& next);

namespace Test {
extern bool autoplay;
extern double skip;
extern std::function<std::string()> info;
}
}  // namespace PC
