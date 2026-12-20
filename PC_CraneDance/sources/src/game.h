// CRANE DANCE: the data and objects shared by the modules
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace CD {
constexpr float W = 1280, H = 720;
extern std::string dataDir;  // the folder with fonts, pictures, songs and sounds

// the four steps of the dance; the keys and pad buttons point the same way (up, down, left, right)
enum Move { LEAP = 0, BOW = 1, WINGS = 2, CALL = 3 };
extern const char* MOVE_NAME[4];
extern const Rgb MOVE_COL[4];
extern const Rgb PLAYER_COL[2];

/* ---------- the stages: a painting, a song and its beats ---------- */
struct Stage { const char* name; const char* place; const char* song; const char* bg; };
extern const Stage STAGES[5];
constexpr int STAGE_COUNT = 5;
struct Beat { double t; float acc, half; };
struct Beats { double bpm = 80, length = 120; int bar = 0; std::vector<Beat> b; };
const Beats& beatsOf(const std::string& song);

/* ---------- gfx.cpp: pictures, the scenery and the cranes ---------- */
namespace Gfx {
struct Sprite { Img img; float ax = 0, ay = 0; };  // anchor in picture pixels (between the feet; the middle for flying)
void init(const std::string& dataDir);
const Sprite& sprite(const std::string& name);
const Img& painting(const std::string& name);  // bg/<name>.jpg, loaded on first use
// the stage painting with a slow drift, mist and the weather of the stage (index 0-4, 5 = title)
void scenery(Canvas& ctx, int stage, float t);
void sceneryUpdate(int stage, float dt);
// a soft round glow of the given colour
void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a);
// the symbol of a step: an arrow in a coloured disc
void stepIcon(Canvas& ctx, float x, float y, float r, int move, float alpha = 1, bool ghost = false);
// sparkles and feathers
void burst(float x, float y, Rgb c, int n, float speed = 160);
void feathers(float x, float y, int n);
void hearts(float x, float y, int n);
void fxUpdate(float dt);
void fxDraw(Canvas& ctx);
void fxClear();
// a crane in flight (the size of a standing crane h), wings beating with phase (0..1 per beat)
void flyingCrane(Canvas& ctx, float x, float y, float h, float phase, bool left, float alpha = 1);
}  // namespace Gfx

// a dancing crane: poses with short cross-fades, jumps, breathing
struct Crane {
  float x = 400, y = 640, h = 300;  // feet position and height of the standing bird
  bool left = false;                // faces left (the second player's crane)
  int player = 0;
  float t = 0, lift = 0, glowA = 0, wobble = 0;
  std::string pose = "idle", prev = "idle";
  float fade = 1, holdT = 0, idleT = 0;
  struct Key { const char* pose; float dur, lift0, lift1; };
  std::vector<Key> seq;
  size_t ki = 0;
  void reset();
  void dance(int move);   // perform a step
  void stumble();          // a missed step
  void update(float dt);
  void draw(Canvas& ctx, float alpha = 1);
  void setPose(const char* p);
  float headX() const;     // roughly where the head is (for effects)
  float headY() const;
};

/* ---------- chart.cpp: the dance steps of a song ---------- */
struct Note {
  double t = 0;
  int move = 0;
  int who = 3;          // bit 0: first player, bit 1: second player
  int res[2] = {0, 0};  // 0 open, 1 perfect, 2 good, 3 miss
  double off[2] = {0, 0};
};
enum Mode { DUET = 0, DUEL = 1, ECHO = 2 };
enum Level { GENTLE = 0, GRACEFUL = 1, LIVELY = 2 };
extern const char* LEVEL_NAME[3];
std::vector<Note> makeChart(int stage, int level, int mode);

/* ---------- the choices for the next dance ---------- */
struct Setup { int mode = DUET, players = 2, stage = 0, level = GENTLE; bool easyEcho = false; };
extern Setup setup;
// the result of a dance, shown by the results screen
struct Result {
  int mode = DUET, stage = 0, level = 0, players = 2;
  int perfect[2] = {0, 0}, good[2] = {0, 0}, miss[2] = {0, 0}, notes[2] = {0, 0};
  long long score[2] = {0, 0}, total = 0;
  int unisons = 0, bestStreak = 0, feathers = 0;  // duet: feathers 0-3
  int winner = -1;                                 // duel / echo: 0 or 1, -1 = draw
  int echoPoints[2] = {0, 0}, echoChain = 0;
  bool newBest = false, quit = false;
};
extern Result result;

/* ---------- screens.cpp ---------- */
namespace UI {
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fff8e8", Align align = Align::Center);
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
bool paused();      // the pause menu is open (the screen saver may run)
void pauseGame();   // the window lost the focus
float noteLead();   // seconds a step needs from the edge to the ring (option NOTE SPEED)
double timingOffset();  // option TIMING (seconds)
}  // namespace CD
