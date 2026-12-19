// NEST DUEL: the data and objects shared by the modules
#pragma once
#include <array>
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace ND {
constexpr float W = 1280, H = 720;
extern std::string dataDir;

/* ---------- the nest field: 10 columns, 20 visible rows and 2 hidden rows above ---------- */
constexpr int COLS = 10, ROWS = 22, VISIBLE = 20;
// pieces: I O T S Z J L; each is a bundle of one nesting material
enum Kind { I = 0, O, T, S, Z, J, L, KINDS };
constexpr int MUD = 8;  // the soggy rows the rain leaves (cell value 8); pieces are 1..7
extern const char* MATERIAL[9];  // tile picture names, index = cell value
extern const Rgb MATERIAL_COL[9];

struct Piece { int kind = 0, rot = 0, x = 3, y = 0; };
// the four cells of a piece (x, y offsets in a 4x4 box)
void cellsOf(int kind, int rot, int out[4][2]);

// what a player wants to do this step (from keys, a gamepad or the computer)
struct Pad { bool left = false, right = false, down = false, hard = false, cw = false, ccw = false, hold = false; };

// the shared order of pieces: both players get the same pieces (7-bag), each at their own pace
struct Bag {
  uint32_t seed = 1;
  std::vector<int> seq;
  int at(size_t i);
};

struct Field {
  int g[ROWS][COLS] = {};
  Piece cur;
  bool has = false;
  int hold = -1;
  bool holdUsed = false;
  size_t next = 0;  // index of the next piece in the bag
  Bag* bag = nullptr;
  int level = 1, startLevel = 1, lines = 0, combo = -1;
  long long score = 0;
  float gravityT = 0, lockT = 0, spawnT = 0, clearT = 0;
  int lockMoves = 0, lowest = 0;
  int dasDir = 0;
  float dasT = 0, arrT = 0;
  bool dead = false, speedUp = true;
  float slow = 1;  // gravity factor (tailwind > 1)
  std::vector<int> clearing;  // rows being woven in (animation)
  // rain: lines waiting to fall on this field, with the time they still need to arrive
  struct Rain { int lines, hole; float t; };
  std::vector<Rain> rain;
  // what happened this step, for sound and pictures
  struct Events { int cleared = 0, sent = 0, mudIn = 0; bool locked = false, moved = false, rotated = false, held = false, hard = false, spotless = false, levelUp = false; int hardRows = 0; std::vector<int> rows; } ev;
  int pieces = 0, sentTotal = 0, gotTotal = 0, maxCombo = 0;

  void reset(Bag* b, int startLvl, bool speeds);
  void spawn(int kind);
  bool fits(const Piece& p) const;
  bool tryMove(int dx, int dy);
  bool tryRotate(int dir);
  int dropDistance() const;
  void lock();
  int height() const;  // filled rows from the bottom (to the highest block)
  float interval() const;  // seconds per row of fall
  void addMud(int n, int hole);
  // a step of 1/60 s; returns the lines of rain to send to the other player
  int step(const Pad& pad, float dt);
};

/* ---------- the magpie: the computer player ---------- */
struct Magpie {
  int level = 1;  // 0 calm, 1 brisk, 2 swift
  bool planned = false;
  int tRot = 0, tX = 0;
  bool useHold = false;
  float wait = 0;
  int pieceId = -1;
  Pad think(Field& f, float dt);
};

/* ---------- gfx.cpp ---------- */
namespace Gfx {
void init(const std::string& dataDir);
const Img& painting(const std::string& name);
void scenery(Canvas& ctx, const std::string& name, float t);
// a cell of material m (1..8) at logical position x, y with size s (whole device pixels)
void tile(Canvas& ctx, int m, float x, float y, float s, float alpha = 1);
void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a);
// sprites with an anchor (feet / bottom middle); scale: logical pixels per picture pixel
struct Sprite { Img img; float ax = 0, ay = 0; };
const Sprite& sprite(const std::string& name);
void sprite(Canvas& ctx, const std::string& name, float x, float y, float scale, bool mirror, float alpha = 1);
// effects
void bits(float x, float y, int material, int n, float tx, float ty);  // nest material flying to the nest
void burst(float x, float y, Rgb c, int n, float speed = 160);
void drops(float x0, float x1, float y0, float y1, float dur);
void fxUpdate(float dt);
void fxDraw(Canvas& ctx);
void fxClear();
}  // namespace Gfx

// a stork on its nest: poses with short cross-fades
struct Stork {
  float x = 120, y = 600, h = 230;
  bool mirror = false;
  std::string pose = "idle", prev = "idle";
  float fade = 1, holdT = 0, idleT = 3, t = 0, bob = 0;
  void reset();
  void show(const char* p, float hold);
  void update(float dt);
  void draw(Canvas& ctx, float alpha = 1);
};

/* ---------- the choices for the next game ---------- */
enum Mode { DUEL = 0, SOLO = 1 };
enum Goal { KNOCKOUT = 0, RACE = 1 };
struct Setup { int mode = DUEL, players = 2, pace = 0, goal = KNOCKOUT, rounds = 3; bool speedUp = true; };
extern Setup setup;
extern const char* PACE_NAME[3];
int raceTarget(int pace);
struct Result {
  int mode = DUEL, players = 2, pace = 0, goal = KNOCKOUT, rounds = 3;
  int wins[2] = {0, 0}, winner = -1;
  long long score[2] = {0, 0};
  int lines[2] = {0, 0}, sent[2] = {0, 0}, pieces[2] = {0, 0}, level[2] = {1, 1}, maxCombo[2] = {0, 0};
  float seconds = 0;
  bool newBest = false;
};
extern Result result;

/* ---------- screens.cpp ---------- */
namespace UI {
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fffaf0", Align align = Align::Center);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#ffffff", Align align = Align::Center, int weight = 700);
void panel(Canvas& ctx, float x, float y, float w, float h, float a = 0.55f);
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col);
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
void init();
}  // namespace UI

/* ---------- play.cpp ---------- */
void initPlay();
bool paused();
void pauseGame();
}  // namespace ND
