// FEATHER FRENZY (native): the game – drawing helpers, sprites, the eight hunting grounds, the round and the screens.
// One header for the modules that port js/draw.js, birds.js, scenes.js, game.js and ui.js.
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace FF {
using U::H;
using U::W;
using Str = std::string;
using Strs = std::vector<std::string>;

// randomness inside drawing code (the screen shake, the menu backdrop): a generator of its own, so that how often the
// screen is drawn does not change the course of the game
extern U::Rng drawRng;
inline float drand(float a, float b) { return a + drawRng() * (b - a); }
// U.pick([-1, 1])
inline float pm1() { return U::random() < 0.5f ? -1.f : 1.f; }

/* ================= drawing helpers (draw.js) ================= */
// a colour that may be absent (null in the browser version)
struct Col {
  bool on = false;
  BLRgba32 v{0};
  Col() = default;
  Col(std::nullptr_t) {}
  Col(const char* s) : on(s != nullptr), v(s ? css(s) : BLRgba32(0)) {}
  Col(const Str& s) : on(!s.empty()), v(s.empty() ? BLRgba32(0) : css(s)) {}
  Col(BLRgba32 c) : on(true), v(c) {}
};
struct Btn;
namespace D {
extern const char* OUT;
void circle(Canvas& c, float x, float y, float r, Col fill, Col stroke = OUT, float lw = 3);
void ellipse(Canvas& c, float x, float y, float rx, float ry, Col fill, Col stroke = OUT, float lw = 3, float rot = 0);
void rr(Canvas& c, float x, float y, float w, float h, float r, Col fill, Col stroke = OUT, float lw = 3);
void poly(Canvas& c, std::initializer_list<float> pts, Col fill, Col stroke = OUT, float lw = 3);
void poly(Canvas& c, const std::vector<float>& pts, Col fill, Col stroke = OUT, float lw = 3);
void line(Canvas& c, float x0, float y0, float x1, float y1, Col col = OUT, float lw = 3);
struct TextOpt { bool outline = true; float lw = 0; const char* oc = "#24170c"; Family font = Family::Comic; int weight = 400; Baseline base = Baseline::Middle; };
void text(Canvas& c, const Str& s, float x, float y, float size, Col col = "#fff", Align align = Align::Center, TextOpt opt = {});
TextOpt body(int weight = 900);  // { outline: false, font: D.FONT2, weight }
TextOpt plain();                // { outline: false }
TextOpt outlined(float lw, const char* oc = "#24170c");
float para(Canvas& c, const Str& s, float x, float y, float w, float size, Col col = "#2a2a1a", float lh = 1.28f);
void button(Canvas& c, const Btn& b, bool hover, Col color = nullptr, bool disabled = false, float size = 0);
void panel(Canvas& c, float x, float y, float w, float h, const char* col = "#f6ecd2");
// landscape painting
using YAt = std::function<float(float)>;
YAt ridge(Canvas& c, float x0, float x1, float base, float amp, uint32_t seed, Col fill, Col edge = nullptr, float edgeW = 3);
void vgrad(Canvas& c, float x, float y, float w, float h, const std::vector<const char*>& stops);
void pine(Canvas& c, float x, float y, float h, const char* col = "#2f5a34", const char* snow = nullptr);
void tree(Canvas& c, float x, float y, float r, const char* col = "#4f8a3a", const char* trunk = "#5b3b22", uint32_t seed = 1);
void cloud(Canvas& c, float x, float y, float s, const char* col = "rgba(255,255,255,0.9)");
void tufts(Canvas& c, float x0, float x1, float y0, float y1, const char* col, uint32_t seed, int n = 60, float h = 14);
void dots(Canvas& c, float x0, float x1, float y0, float y1, const std::vector<const char*>& cols, uint32_t seed, int n, float r0 = 2, float r1 = 4);
void rock(Canvas& c, float x, float y, float w, float h, const char* col = "#8a8a84");
void bush(Canvas& c, float x, float y, float r, const char* col = "#4a7d34");
struct HouseOpt { bool windows = true, lit = false, door = false; float pitch = 0.45f; };
void house(Canvas& c, float x, float y, float w, float h, const char* wall, const char* roof, HouseOpt o = {});
void fence(Canvas& c, float x0, float x1, float y, float h = 40, const char* col = "#8a6440");
void crosshair(Canvas& c, float x, float y, float s, float t, const char* col = "#fff");
void hand(Canvas& c, float x, float y);
void shell(Canvas& c, float x, float y, float s = 1, bool spent = false);
}  // namespace D

/* ================= sprites (birds.js) ================= */
namespace S {
struct Skin { const char *body, *dark, *belly, *head, *comb; };
const Skin& skin(const Str& name);
struct GrouseOpt { float t = 0; Str pose = "fly"; Str skin = "brown"; Str look; };
void grouse(Canvas& c, const GrouseOpt& o);
void parachute(Canvas& c, float t);
void critter(Canvas& c, const Str& kind, float t, float hit = 0);
void plane(Canvas& c, float t, bool smoke);
void balloon(Canvas& c, float t, bool popped);
void boat(Canvas& c, float t);
void gondola(Canvas& c, float t);
void star(Canvas& c, float t);
void feather(Canvas& c, float x, float y, float a, float s, BLRgba32 col);
}  // namespace S

/* ================= the hunting grounds (scenes.js) ================= */
constexpr float RANGE = 2560;  // scroll range of the near layer (three screens wide)
extern const float PAR[3], SCALE[3];
int layerWidth(int i);

enum class PK { Peek, Bonus, Flush, Critter };
struct Prop {
  PK kind = PK::Peek;
  int layer = 0;
  float x = 0, y = 0;
  Str cover, type, animal;  // peek: cover, bonus and flush: type, critter: animal
  float rise = 46, s = 1, w = 70;
  bool hasClip = false;
  float clip[4] = {0, 0, 0, 0};
  const char* frame = nullptr;
  const char* col = nullptr;
  const char* snow = nullptr;
  int points = 0;
  bool hasHB = false;
  float hb[4] = {0, 0, 0, 0};
  bool spinny = false, lamp = false, perch = false;
  float repeat = 0, ps = 0;  // ps 0: not scaled
  float x0 = 0, x1 = 0, speed = 22;
  // state during a round
  float timer = 0, cool = 0, hitT = 0, ang = 0, spin = 0, doneT = 0, lit = 0, wob = 0, hit = 0, rot = 0;
  bool done = false, peeker = false;
  int used = 0, dir = 1;
};
struct Level {
  Str id, name, sub, song;
  int target = 0;
  Str skin = "brown";
  float speed = 1;
  int active = 7;
  float mix[3] = {0.3f, 0.4f, 0.3f};
  float golden = 0.02f;
  int walkers = 2;
  float ground[3] = {0, 0, 0};
  float water = 0;
  Str weather;
  bool night = false;
  std::function<void(Canvas&, float t, float cam)> sky;
  std::function<void(Canvas&, float w)> paint[3];
  std::vector<Prop> props;
  // movers
  Str plane;  // banner text
  bool balloon = false, stars = false;
  bool boat = false; int boatLayer = 1; float boatY = 0, boatX0 = 0, boatX1 = 0;
  bool gondolas = false; int gondLayer = 1; float gondY = 0; int gondN = 0;
};
extern std::vector<Level> LEVELS;
void initLevels();
void drawCover(Canvas& c, const Prop& p);
void drawBonus(Canvas& c, const Prop& p, float t);
void drawFlush(Canvas& c, const Prop& p, float t);
// points per target
namespace PTS {
constexpr int far = 25, mid = 10, near_ = 5, peek = 25, walkMid = 10, walkNear = 5, golden = 75, flyby = 15, chute = 25, balloon = 10, plane = 50,
              boat = 25, gondola = 25, star = 50, critter = -25;
}

/* ================= one round (game.js) ================= */
struct Stats { int far = 0, mid = 0, near_ = 0, peek = 0, special = 0, bonus = 0, penalty = 0; };
namespace G {
extern int idx;
extern float t, time, countdown, endT, score_, shake, flash, cam, camV;
extern bool over, done;
extern int shots, hits, ammo;
extern bool reloading;
extern Stats stats;
// the painted layers of a level (cached; only the level being played and the menu backdrop stay)
// k: pixels per logical pixel; only the rows from..to of a layer can be seen: above it is empty, below a nearer one covers it
struct Pics { std::unique_ptr<Img> l[3]; double k = 1; int from[3] = {0, 0, 0}, to[3] = {0, 0, 0}; };
// the painted layers of a level at k pixels per logical pixel (rebuilt when k changes)
const Pics& layers(int level, double k = 1);
// draw the window of a layer that starts at sx (logical pixels)
void drawLayer(Canvas& c, const Pics& p, int l, float sx);
void dropLayers(int keep);
void start(int idx);
void update(float dt);
void input(float dt);
void reload();
void shoot(float sx, float sy);
void drawWorld(Canvas& c);
void drawHud(Canvas& c);
const Level& L();
}  // namespace G

/* ================= screens (ui.js) ================= */
struct Btn {
  float x = 0, y = 0, w = 0, h = 0;
  Str label;
  bool back = false, disabled = false, custom = false, focusable = false;
  Col color;
  float size = 0;
  int i = -1;  // level of a custom button
  std::function<void()> act;
};
namespace UI {
void init();
void pausePlay();
bool paused();
void startLevel(int i);
// the menu backdrop moves with the simulation, not with the screen
void decoUpdate(float dt);
}  // namespace UI

namespace Test {
extern bool god, autoAim;
void autopilot(float dt);
Str info();
void scene(int level, const Str& name);
}  // namespace Test
}  // namespace FF
