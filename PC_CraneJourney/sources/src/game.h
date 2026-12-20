// CRANE JOURNEY: the data and objects shared by the modules
#pragma once
#include <array>
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace CJ {
constexpr float W = 1280, H = 720;
extern std::string dataDir;

/* ---------- the journey: six legs from the Baltic Sea to Extremadura ---------- */
struct LegDef {
  const char* name;        // shown big
  const char* place;       // where the flock rests at the end
  const char* fact;        // a few words about the real migration
  const char* painting;    // far background (panorama)
  const char* song;
  float length;            // world pixels
  float ground;            // mean height of the ground on the screen (y)
  float hills;             // how much the ground rises and falls
  float mountains;         // big ridges (the Pyrenees)
  float windLow, windHigh; // headwind (-) or tailwind (+) near the ground and high up, in pixels per second
  float thermals;          // rising warm air: columns per 1000 px
  float turbines, lines, storms;  // per 1000 px
  float water;             // share of the ground that is lake or lagoon
  float cold;              // extra tiredness (cold mountain air)
  int props;               // set of trees and houses
  Rgb tint;                // light on the near ground and the props
  Rgb fog;                 // colour of the far hills
};
constexpr int LEGS = 6;
extern const LegDef LEG[LEGS];

enum Pace { GENTLE = 0, STEADY, HARDY };
extern const char* PACE_NAME[3];

/* ---------- things along the way ---------- */
enum ThingKind { T_THERMAL = 0, T_TURBINE, T_LINE, T_STORM, T_STRAGGLER, T_PROP, T_RIDGE };
struct Thing {
  int kind = T_PROP;
  float x = 0, y = 0;       // world x; y on the screen (for the straggler and the storm the middle)
  float w = 0, h = 0;       // size (thermal width, storm radius, line span ...)
  int var = 0;              // prop picture, straggler on the ground or in the air
  float t = 0;              // turbine angle, animation
  bool done = false;        // straggler has joined, obstacle has been hit
};

struct Crane {
  float x = 0, y = 0;       // screen position (the camera scrolls the world)
  float vx = 0, vy = 0;
  float energy = 1;
  float stun = 0;           // tumbling after a bump
  float phase = 0;          // wing beat
  float callT = 0, callCool = 0;
  float glide = 0;          // 0 flapping .. 1 gliding (for the pictures)
  bool lead = false, draft = false, thermal = false, storm = false;
  int bumps = 0;
  float aiT = 0;
};

struct Member {             // a crane of the flock
  float x = 0, y = 0, vx = 0, vy = 0;
  float phase = 0, depth = 1;
  float join = 0;           // 0..1 while flying in to its place
  int slot = 0;
  bool leaving = false;
};

struct Ctrl { float ax = 0, ay = 0; bool call = false; };  // -1..1: back/forward, up/down
struct Flight {
  int leg = 0;
  float cam = 0;            // world x of the left edge of the screen
  float speed = 0;          // of the flock (pixels per second)
  float time = 0;
  Crane c[2];
  std::vector<Member> flock;
  std::vector<Thing> things;
  int joined = 0, lost = 0;
  bool done = false;
  uint32_t seed = 1;
  float groundAt(float wx) const;    // ground height (screen y) at world x
  bool waterAt(float wx) const;
  float windAt(float y, float wx) const;
  void make(int legIndex, int flockSize, int pace);
  float progress() const { return U::clamp((cam + 420) / LEG[leg].length, 0, 1); }
  int leader() const { return c[1].x > c[0].x + 2 ? 1 : 0; }
  void step(float dt, const Ctrl in[2], int pace, bool steer = true);  // steer false: take-off and landing
  Ctrl autopilot(int who) const;                                      // the partner of one player, and the test mode
  void callOut(int who);
  // what happened, for sounds and messages
  struct Note { int kind; int who; float x, y; };
  std::vector<Note> notes;
  std::vector<float> waterSpans;    // x0, x1, x0, x1, ...
  std::vector<float> ridgeX;        // mountain ridges
};
enum NoteKind { N_JOIN = 0, N_BUMP, N_LOST, N_UNISON, N_CALL, N_STORM, N_THERMAL, N_TIRED, N_SWAP };
extern Flight flight;

/* ---------- the choices ---------- */
struct Setup { int players = 2, pace = GENTLE, leg = 0; bool journey = true; };
extern Setup setup;
struct Journey {              // progress of the journey (saved after each leg)
  int leg = 0, flock = 6, joined = 0, lost = 0;
  float time = 0;
  bool active = false;
  std::string save() const;
  bool load(const std::string& s);
};
extern Journey journey;

/* ---------- gfx.cpp ---------- */
namespace Gfx {
void init(const std::string& dataDir);
const Img& painting(const std::string& name);
void scenery(Canvas& ctx, const std::string& name, float t, float dim = 0);
void panorama(Canvas& ctx, const std::string& name, float k);   // k 0..1: how far along
void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a);
struct Sprite { Img img; float ax = 0, ay = 0; };
const Sprite& sprite(const std::string& name);
void sprite(Canvas& ctx, const std::string& name, float x, float y, float h, bool mirror = false, float alpha = 1, Rgb tint = Rgb(255, 255, 255));
void spriteRot(Canvas& ctx, const std::string& name, float x, float y, float h, float rot, float alpha = 1);
// a flying crane: wing phase 0..1, glide 0..1, h: length of the body picture
void crane(Canvas& ctx, float x, float y, float h, float phase, float glide, float alpha = 1, float tilt = 0, Rgb tint = Rgb(255, 255, 255));
void burst(float x, float y, Rgb c, int n, float speed = 120);
void feathers(float x, float y, int n);
void floatText(float x, float y, const std::string& s, Rgb c);
void fxUpdate(float dt, float scroll);
void fxDraw(Canvas& ctx);
void fxClear();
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
void init();
}  // namespace UI

/* ---------- play.cpp ---------- */
void initPlay();
bool paused();
void pauseGame();
bool hasJourney();
}  // namespace CJ
