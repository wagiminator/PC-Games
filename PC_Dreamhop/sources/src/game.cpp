#include "game.h"
#include <future>
#include "audio.h"
#include "input.h"
#include "prof.h"
#include "states.h"

namespace DH { namespace G {
using namespace Gfx;
using U::clamp;
using U::TAU;
namespace I = Input;
static constexpr double W = U::W, H = U::H;
static const double GLIDE = 0.8;  // seconds in which the picture glides to a new aim
static const double RAIL = 66;    // height of the rail below the deck of the wagons

bool cheat = false, over = false, done = false, mouseMode = false;
Run run;
std::shared_ptr<Level> lv;
double t = 0, al = 1;
std::function<void(State&, Inp&)> bot;

static struct Cam { double x = 0, y = 0, gy = NaN, _x = NaN, _y = NaN; } cam;
static std::unique_ptr<Scene> scene;
static std::unique_ptr<Ground> ground;
static struct Cape { bool on = false; double a = 0, t = 0, still = 0; } cape;
struct Eye { double x, y, t, l; const char* c; double s; };
static std::vector<Eye> eyes;
static double bolts = 0, look = 0, pulse = 0, cartT = 0, gobT = 0;
static std::string song, aim;
static struct Glide { bool on = false; double x = 0, t = 0; } glide;
struct Deco { int id; double x, y, k, f; };
static std::vector<Deco> deco;
static bool ayd = false;
// true for the first picture after a step: what the drawing adds to the dream (sparks, smoke) comes with the steps,
// not with the pictures (the browser version added it to every picture, even in the pause)
static bool fresh = false;
static bool chance(double p) { return fresh && U::random() < p; }

/* ---------- starting a level ---------- */
void newGame(int level) { run = C::newRun(); run.level = level; run.cheated = cheat; }
static std::set<int> pagesOf(const Level& l) {
  std::set<int> pages(As::GROUPS[l.def.world + 1].begin(), As::GROUPS[l.def.world + 1].end());
  auto add = [&](const std::string& k) {
    if (k.empty()) return;
    int id = As::find(k);
    if (id >= 0) pages.insert(As::sprite(id).page);
    for (int i = 0; (id = As::find(k + std::to_string(i))) >= 0; i++) pages.insert(As::sprite(id).page);  // the pictures of an animation can lie on several pages
  };
  for (const Ent& e : l.ents) { add(C::def(e).name); if (!e.sk.empty()) { add(e.sk); add("d_" + e.sk); } }
  return pages;
}
static std::vector<std::string> picsOf(const Level& l) {
  std::vector<std::string> v = {"sky" + std::to_string(l.def.sky), "tex" + std::to_string(l.def.world + 1), "cap" + std::to_string(l.def.world + 1)};
  for (int p : pagesOf(l)) v.push_back("atlas" + std::to_string(p));
  return v;
}
static std::shared_ptr<Level> levelOf(int n) {
  static std::map<int, std::shared_ptr<Level>> all;
  auto& l = all[n];
  if (!l) l = Levels::build(n);
  return l;
}
void need(int n) { for (auto& p : picsOf(*levelOf(n))) As::load(p); }
bool have(int n) { for (auto& p : picsOf(*levelOf(n))) if (!As::has(p)) return false; return true; }
std::vector<std::string> songs(int n) {
  auto l = levelOf(n);
  for (const Ent& e : l->ents) if (e.k == K_arena) return {l->def.world == 4 ? "final" : "boss"};
  for (auto& r : l->rooms) if (r.side) return {"bonus"};
  return {};
}
void tidy(int n) { std::set<std::string> k; for (auto& p : picsOf(*levelOf(n))) k.insert(p); As::keep(k); }

static std::future<std::unique_ptr<Scene>> coming;
static int comingN = -1;
static double layerRes() { return std::min(1.5, std::max(1.0, Main::renderScale())); }
void prepareScene(int n) {
  if ((scene && scene->n == n) || comingN == n) return;
  if (coming.valid()) coming.wait();
  comingN = n;
  auto l = levelOf(n);
  coming = std::async(std::launch::async, [l, snap = snapshot(l->def.world), res = layerRes()] { return buildScene(l, snap, res); });
}
bool sceneReady(int n) { return (scene && scene->n == n) || (comingN == n && coming.valid() && coming.wait_for(std::chrono::seconds(0)) == std::future_status::ready); }
static void takeScene(int n) {
  if (scene && scene->n == n) return;
  if (comingN != n) prepareScene(n);
  scene.reset();
  scene = coming.get();
  comingN = -1;
  for (auto& l : scene->layers) Back::upload(l.im, true);
}
void lostGraphics() { Back::reset(); if (scene) { int n = scene->n; scene.reset(); if (lv && lv->n == n && have(n)) takeScene(n); } }

static struct GameHook : Hook {
  void fx(const char* n, double x, double y, double a) override { std::string s = n; Gfx::fx(s, x, y, a); if (s == "star" && a < 3) A::sfx("yippee"); if (s == "flip" || s == "flipg") pulse = 0.25; }
  void text(double x, double y, const std::string& s) override { fxText(x, y, s); }
  void snd(const char* n) override { A::sfx(n); if (std::string(n) == "bossin") A::playSong(lv->def.world == 4 ? "final" : "boss"); }
  void tile(int c, int r) override { if (ground) ground->dirty(c, r); }
  void died() override { A::stopMusic(0.2); A::sfx("uhoh"); over = true; }
  void cleared() override {
    // nobody disturbs her sleep
    if (Ent* b = bedIn()) for (auto& e : C::s->ents) if ((C::def(*e).foe || e->k == K_es) && std::fabs(e->x - b->x) < 1000 && std::fabs(e->y - b->y) < 800) { e->gone = true; Gfx::fx("dust", e->x, e->y - 20, 7); }
    A::stopMusic(0.5); A::sfx("cheer"); A::sfx("star"); done = true;
  }
  void bossdead() override { A::stopMusic(0.8); }
  void storm() override { A::sfx("wheee"); }
} hook;
Ent* bedIn() { for (auto& e : C::s->ents) if (e->in) return e.get(); return nullptr; }

// plants on the ground, always at the same places
static std::vector<Deco> decorate(const Level& l) {
  std::vector<Deco> D;
  const auto& names = SMALL[l.def.world];
  std::set<std::pair<int, int>> busy;
  for (const Ent& e : l.ents) if (e.k != K_gem && e.k != K_trig) { const int m = e.k == K_bed ? 2 : 1; for (int d = -m; d <= m; d++) busy.insert({fl(e.x / TS) + d, (int)jsRound(e.y / TS)}); }
  auto at = [&](int c, int r) { return l.map[(size_t)r * l.w + c]; };
  for (int c = 1; c < l.w - 1; c++) for (int r = 1; r < l.h; r++) {
    const int u = at(c, r - 1);
    if (at(c, r) != T::ROCK || (u != T::AIR && u != T::WATER)) continue;
    const double h = U::hash(c * 31 + r, l.n + 5);
    if (h > 0.3 || busy.count({c, r}) || at(c - 1, r) != T::ROCK || at(c + 1, r) != T::ROCK) continue;
    const std::string& nm = names[(size_t)std::floor(U::hash(c * 7 + r, l.n) * names.size())];
    D.push_back({As::find("d_" + nm), c * TS + 32 + (h - 0.15) * 90, r * TS + 7, 0.8 + U::hash(c, 9) * 0.35, U::hash(c, 11) < 0.5 ? -1.0 : 1.0});
  }
  return D;
}

/* ---------- camera ---------- */
static const Room& room() {
  const Player& p = C::s->p;
  const double c = p.x / TS, r = p.y / TS;
  if (lv->def.tower) return c < 22 && r > lv->topRow - 1 ? lv->rooms[0] : lv->rooms[1];
  for (const Room& q : lv->rooms) if (c >= q.x0 && c < q.x1 && r >= q.y0 - 3 && r <= q.y1 + 1) return q;
  return lv->rooms[0];
}
static void camGoal(double& ox, double& oy) {
  State& s = *C::s;
  const Player& p = s.p;
  const Room& R = room();
  double x = p.x - W / 2 + look, y = undef(cam.gy) ? p.y - 440 : cam.gy;
  y = clamp(y, p.y - 530, p.y - 250);
  const bool sm = p.swim || p.mode != Mode::None;
  if (p.ground || sm) y += (p.y - 430 - y) * (sm ? 0.06 : 0.07);
  cam.gy = y;
  if (s.clear) if (Ent* b = bedIn()) { ox = clamp(b->x - W / 2, R.x0 * TS, std::max(R.x0 * TS, R.x1 * TS - W)); oy = b->y - 622; return; }  // room for the result above the bed
  if (s.autoS) x = s.autoS->x;
  double x0 = R.x0 * TS, x1 = R.x1 * TS - W, y0 = R.y0 * TS, y1 = R.y1 * TS - H - 14;
  if (s.arena) { x0 = s.arena->x0; x1 = s.arena->x1 - W; if (s.boss) { y = s.boss->fy - H + 140; y0 = std::min(y0, y); y1 = std::max(y1, y); } }
  ox = x1 < x0 ? (x0 + x1) / 2 : clamp(x, x0, x1); oy = clamp(y, y0, std::max(y0, y1));
}
void start(int n, const Check* at) {
  C::cheat = cheat; C::hook = &hook;
  const int got = at ? at->got : 0;
  lv = levelOf(n);
  C::start(lv, run, at);
  if (got) C::s->got = got;
  run.level = n;
  takeScene(n);
  ground = std::make_unique<Ground>(lv);
  parts.clear(); parts.reserve(600);  // (never moves: render() keeps addresses)
  dropFlashes(); cape = Cape(); eyes.clear(); t = 0; over = done = false;
  double x, y;
  look = 0;
  camGoal(x, y);
  cam.x = x; cam.y = y; cam._x = NaN; al = 1; glide.on = false; aim = C::s->autoS ? "auto" : C::s->arena ? "arena" : "";
  deco = decorate(*lv);
  song = lv->def.music; A::playSong(song);
}

/* ---------- one step ---------- */
static Inp inp;
void clearHits() { inp.jumpHit = inp.fire = inp.dHit = false; }
void input() {
  const Player& p = C::s->p;
  const double ax = I::pad.axes[0], ay = I::pad.axes[1];
  inp.l = I::held("left") || ax < -0.35; inp.r = I::held("right") || ax > 0.35; inp.u = I::held("up") || ay < -0.5; inp.d = I::held("down") || ay > 0.5;
  inp.jump = I::held("jump"); inp.jumpHit = inp.jumpHit || I::hit("jump"); inp.fire = inp.fire || I::hit("fire"); inp.dHit = inp.dHit || I::hit("down1") || (ay > 0.6 && !ayd); ayd = ay > 0.6;
  // the up keys jump as well, except where up means up
  const bool up = I::held("upjump") && !I::held("jumpkey");
  if (up) {
    bool off = p.swim || p.mode == Mode::Climb || p.mode == Mode::Fly;
    for (auto& e : C::s->ents) if (e->k == K_door && std::fabs(e->x - p.x) < 60 && std::fabs(e->y - p.y) < 40) off = true;
    if (off) inp.jump = inp.jumpHit = false;
  }
  if (I::mouse.moved && I::mouse.inside) mouseMode = true;
  if (!I::keys.empty() || !I::pad.pressed.empty() || std::fabs(ax) > 0.35) mouseMode = false;
  if (mouseMode) {
    const double wx = I::mouse.x + cam.x - p.x, wy = I::mouse.y + cam.y - (p.y - 40);
    if (std::fabs(wx) > 40) { inp.l = wx < 0; inp.r = wx > 0; }
    if (p.swim || p.mode == Mode::Fly || p.mode == Mode::Climb) { inp.u = wy < -40; inp.d = wy > 40; } else { inp.u = wy < -120; inp.d = wy > 120; }
    if (I::mouse.clicked) inp.jumpHit = true;
    if (I::mouse.left) inp.jump = true;
    if (I::mouse.rclicked) inp.fire = true;
  }
}
// The rules run in steps of 1/60 s, pictures come whenever the screen wants one: everything that moves is drawn between its last two places.
template <class F> static void movers(State& s, F f) {
  f(s.p.x, s.p.y, s.p._x, s.p._y); f(cam.x, cam.y, cam._x, cam._y);
  for (auto& e : s.ents) f(e->x, e->y, e->_x, e->_y);
  for (auto& q : parts) f(q.x, q.y, q._x, q._y);
  if (s.boss) { f(s.boss->x, s.boss->y, s.boss->_x, s.boss->_y); for (auto& q : s.boss->f) f(q.x, q.y, q._x, q._y); }
  static double none = 0;
  if (s.rise) f(none, s.rise->y, s.rise->_x, s.rise->_y);
}
static void stepCape(double dt);
void update(double dt) {
  State& s0 = *C::s;
  if (bot) bot(s0, inp);
  C::inp = &inp;
  movers(s0, [](double& x, double& y, double& _x, double& _y) { _x = x; _y = y; });
  const Mode was = s0.p.mode;
  C::step(inp, dt);
  t += dt; updateParts(dt); fresh = true;
  State& s = *C::s;
  Player& p = s.p;
  if (was == Mode::None && p.mode == Mode::Cart) A::sfx("here");
  if (was != Mode::Loop && p.mode == Mode::Loop) A::sfx("wheee");
  if (s.clear && s.phaseT < dt * 1.5) A::sfx("yippee");
  if (s.clear && s.phaseT >= HOP && s.phaseT - dt < HOP) if (Ent* b = bedIn()) {
    A::sfx("land", 1.6); A::sfx("spring", 0.35);
    for (int i = 0; i < 14; i++) { Part q; q.k = i % 2 ? PK::Star : PK::Puff; q.x = b->x - 90 + i * 14; q.y = b->y - 66; q.vx = (i - 6.5) * 34; q.vy = -90 - (i * 37) % 130; q.g = 260; q.l = 0.75; q.r = i; q.vr = 3; q.s = i % 2 ? 0.5 : 0.8; parts.push_back(q); }
  }
  if (p.mode == Mode::Cart && p.ground) {
    cartT -= dt;
    if (cartT <= 0) { cartT = 2.6; A::sfx("cart", 0.5); }
    if (U::random() < 0.3) { Part q; q.k = PK::Spark; q.x = p.x - 24; q.y = p.y - 4; q.vx = -260 - U::random() * 200; q.vy = -U::random() * 200; q.g = 900; q.l = 0.25; q.c = 0xffd070; q.hasC = true; add(q); }
  }
  if (p.slide && p.ground && U::random() < 0.4) Gfx::fx("dust", p.x - p.face * 20, p.y, 1);
  if (lv->def.storm) { if (U::random() < dt * 0.09) { bolts = 0.5; A::sfx("thunder", 0.35); } }
  bolts = std::max(0.0, bolts - dt);
  for (auto& e : s.ents) if (e->k == K_gob && e->on == 1) { gobT -= dt; if (gobT <= 0) { gobT = 2.3; A::sfx("roll", clamp(1.4 - std::fabs(p.x - e->x) / 900, 0.2, 1)); } break; }
  double w = 0;
  for (const Zone& z : lv->zones) if (z.fy && std::fabs(p.x - (z.x0 + z.x1) / 2) < 600) w = std::max(w, 1 - std::fabs(p.x - (z.x0 + z.x1) / 2) / 600);
  A::ambient(p.swim ? "deep" : w > 0 || p.mode == Mode::Fly ? "wind" : nullptr, p.swim ? 0.12 : p.mode == Mode::Fly ? 0.05 : w * 0.16);
  pulse = std::max(0.0, pulse - dt);
  // secret rooms have their own tune
  if (!s.clear && !p.dead && !s.boss) { std::string q = room().side ? "bonus" : lv->def.music; if (q != song && (p.mode != Mode::Warp || p.warped)) { song = q; A::playSong(q); } }
  // enemies that walk lean into slopes
  for (auto& ep : s.ents) {
    Ent& e = *ep;
    if (!C::def(e).foe || C::def(e).air) continue;
    const Slope* q = e.ground && e.k != K_ball ? slopeOf(e.slope) : nullptr;
    e.lean += ((q ? std::atan2(q->a - q->b, 1) : 0) - e.lean) * std::min(1.0, dt * 14);
    if (std::fabs(e.lean) < 0.004) e.lean = 0;
  }
  // camera
  look += (clamp(p.vx * 0.42, -260, 260) - look) * std::min(1.0, dt * 2.6);
  double cx, cy;
  camGoal(cx, cy);
  const double k = s.autoS ? 1 : std::min(1.0, dt * (p.mode == Mode::Warp ? 9 : 10));
  // when the picture gets a new aim (pillow, arena), it glides there instead of jumping
  const std::string am = s.autoS ? "auto" : s.arena ? "arena" : "";
  if (am != aim) { aim = am; if (std::fabs(cx - cam.x) < 2200) glide = {true, cam.x - cx, 0}; }
  if (glide.on) { glide.t += dt; const double f = clamp(glide.t / GLIDE, 0, 1); cx += glide.x * (1 - f * f * (3 - 2 * f)); if (f == 1) glide.on = false; }
  if (std::fabs(cx - cam.x) > 2200 || (p.mode == Mode::Warp && p.warped && p.mt < 0.5)) { cam.x = cx; cam.gy = p.y - 440; double x2; camGoal(x2, cam.y); }
  else { cam.x += (cx - cam.x) * k; cam.y += (cy - cam.y) * std::min(1.0, dt * 8); }
  stepCape(dt);
}

/* ---------- Lulu ---------- */
// The cape is a picture that turns around the collar: it streams behind her, hangs down when she stands and opens like a parachute.
struct Pose { const char* n; double t, fps; bool mid; };
// place of the collar in every pose, measured from the anchor of the figure
static bool neckOf(const std::string& n, double& x, double& y) {
  static const std::map<std::string, std::pair<double, double>> NECK = {{"l_idle", {3, -57}}, {"l_run", {3, -57}}, {"l_jump", {6, -60}}, {"l_fall", {2, -50}}, {"l_slide", {2, -38}}, {"l_cart", {3, -62}}, {"l_fly", {2, -3}}, {"l_swim", {4, -3}}, {"l_climb", {0, -3}}, {"l_cheer", {3, -62}}, {"l_sleep", {-5, -38}}};
  auto it = NECK.find(n);
  if (it == NECK.end()) return false;
  x = it->second.first; y = it->second.second;
  return true;
}
static void stepCape(double dt) {
  const Player& p = C::s->p;
  const bool still = p.ground && p.mode == Mode::None && !p.slide && std::fabs(p.vx) < 30;
  const double v = p.mode == Mode::Loop ? 900 : p.mode == Mode::Cart ? 620 : p.mode == Mode::Fly ? 420 : p.swim ? 200 : std::fabs(p.vx);
  const double goal = p.mode == Mode::Loop || p.mode == Mode::Cart ? 0.06 : p.swim ? -0.1 : p.mode == Mode::Fly ? 0.02 /* above her back in the water, above the pillow in the air */ : clamp(std::atan2(190 - p.vy * p.g * 0.75, v + 60), -1.15, 1.2);
  if (!cape.on) cape = {true, goal, 0, 0};
  cape.a += (goal - cape.a) * std::min(1.0, dt * 11); cape.t += dt * (7 + std::min(11.0, (v + std::fabs(p.vy) * 0.5) / 60)); cape.still = still ? cape.still + dt : 0;
}
// called inside the frame of the figure: right is where she looks
static void drawCape(Canvas& g, const std::string& n) {
  double x, y;
  if (!cape.on || !neckOf(n, x, y)) return;
  if (n == "l_climb") spr(g, fr("capeB", t * 6, 1), x, y);
  else if (cape.still > 0.08) spr(g, fr("capeH", t, 7), x, y);
  else spr(g, fr("capeF", cape.t, 1), x, y, Op().R(-cape.a));
}
static Pose anim(const Player& p, const State& s) {
  if (p.dead) return {"l_ouch", t, 14, true};
  if (s.clear) return {"l_cheer", t, 12, false};
  if (p.mode == Mode::Fly) return {"l_fly", t, 12, true};
  if (p.mode == Mode::Cart) return {"l_cart", t, p.ground ? 14.0 : 8.0, false};
  if (p.mode == Mode::Loop || (p.slide && p.ground)) return {"l_slide", t, 14, false};
  if (p.mode == Mode::Shot || p.pound) return {"l_ball", t, 16, true};
  if (p.mode == Mode::Climb) return {"l_climb", p.run * 6, 1, true};
  if (p.swim) return {"l_swim", t * (std::fabs(p.vx) + std::fabs(p.vy) > 90 ? 1.35 : 0.7), 11, true};
  if (p.inv > 1.45 && s.hits) return {"l_ouch", t, 14, true};
  if (!p.ground) return p.vy * p.g < 40 ? Pose{"l_jump", t, 10, false} : Pose{"l_fall", t, 12, false};
  if (std::fabs(p.vx) > 25) return {"l_run", p.run * 12, 1, false};
  return p.idle > 7 ? Pose{"l_sleep", t, 7, false} : Pose{"l_idle", t, 10, false};
}
// the hop into bed: a high somersault that ends on the mattress
static void hopIn(Canvas& g, const Ent& b, double tt, const Player& p) {
  if (tt >= HOP) return;
  const double k = tt / HOP, x0 = undef(b.fx) ? b.x : b.fx, y0 = undef(b.fyIn) ? b.y : b.fyIn, x = x0 + (b.x - 20 - x0) * k, y = y0 - 44 + (b.y - 74 - y0 + 44) * k - std::sin(k * U::PI) * 120, d = p.face ? p.face : 1;
  spr(g, fr("l_ball", t, 16), x, y, Op().R(k * TAU * d).X(d));
}
static double slopeRot(int id) { const Slope* q = slopeOf(id); return q ? std::atan2(q->a - q->b, 1) : 0; }
static void drawLulu(Canvas& g, State& s) {
  const Player& p = s.p;
  if (p.mode == Mode::Cannon) return;
  if (s.clear) { if (Ent* b = bedIn()) { hopIn(g, *b, s.phaseT, p); return; } if (s.phaseT > 0.9 && !(s.boss && s.boss->sad)) return; }
  if (p.inv > 0 && !p.dead && !s.clear && (int)std::floor(p.inv * 14) % 2 && s.hits && p.inv < 1.5) return;
  const Pose po = anim(p, s);
  const std::string n = po.n;
  double sx = p.face, sy = p.g, rot = 0, y = p.y, k = 1;
  if (po.mid) y = p.y - (p.mode == Mode::Fly ? 34 : 44) * p.g;
  if (p.mode == Mode::Climb) sx = 1;
  if (p.mode == Mode::Loop) rot = -p.la;
  if (p.slide && p.ground && slopeOf(p.slope)) rot = slopeRot(p.slope);
  if (p.mode == Mode::Cart && p.ground && slopeOf(p.slope)) rot = slopeRot(p.slope); else if (p.mode == Mode::Cart) rot = clamp(p.vy * 0.0004, -0.3, 0.3);
  if (p.mode == Mode::Shot) rot = p.mt * 14 * p.face;
  if (p.swim) rot = clamp(p.vy * 0.0016, -0.8, 0.8) * p.face;
  if (p.mode == Mode::Fly) rot = clamp(p.vy * 0.0005, -0.25, 0.25);
  if (p.mode == Mode::Warp) { k = p.mt < 0.45 ? 1 - p.mt / 0.45 : (p.mt - 0.45) / 0.45; rot = (1 - k) * 8; k = std::max(0.01, std::min(1.0, k)); y = p.y - 40 * (1 - k); }
  if (p.dead) rot = p.dead > 0.45 ? (p.dead - 0.45) * 5 : 0;
  if (!p.ground && p.mode == Mode::None && !p.swim && !p.dead) { const double q = clamp(std::fabs(p.vy) / 5200, 0, 0.16); sx *= 1 - q * 0.6; sy *= 1 + q; }
  const double sha = s.shield < 2 ? 0.4 + 0.6 * std::fabs(std::sin(t * 12)) : 1;
  if (s.shield > 0) glow(g, p.x, p.y - 42 * p.g, 86, 0x96dcff, 0.35 * sha);
  const bool caped = s.run->power >= 1 && !p.dead, back = n == "l_climb";
  if (caped && p.glide) spr(g, fr("capeG", t, 12), p.x + std::sin(t * 5) * 1.5, p.y - 84 * p.g, Op().Y(p.g));
  g.save(); g.translate(p.x, y); g.rotate(rot); g.scale(sx * k, sy * k);
  if (caped && !p.glide && !back) drawCape(g, n);
  spr(g, fr(n, po.t, po.fps), 0, 0);
  if (caped && back) drawCape(g, n);
  g.restore();
  if (s.run->power >= 2 && p.mode != Mode::Fly && !p.dead && p.shoot > 0) spr(g, "i_wand", p.x + p.face * 40, p.y - 46 * p.g, Op().S(0.75).R(p.face * (0.5 + p.shoot * 3)).X(p.face));
  if (s.shield > 0) {
    g.save(); g.globalAlpha(sha); g.strokeStyle("#e8fbff"); g.lineWidth(3); g.fillStyle("rgba(190,240,255,0.16)"); g.beginPath(); g.ellipse(p.x, p.y - 42 * p.g, 64 + std::sin(t * 5) * 3, 64 - std::sin(t * 5) * 3, 0, 0, TAU); g.fill(); g.stroke();
    g.fillStyle("rgba(255,255,255,0.8)"); g.beginPath(); g.ellipse(p.x - 26, p.y - 70, 11, 6, -0.7, 0, TAU); g.fill(); g.restore();
  }
  if (p.idle > 7 && p.ground && p.mode == Mode::None) text(g, std::string("z Z z").substr(0, 1 + (int)std::floor(t * 2) % 5), p.x + 44, p.y - 96 + std::sin(t * 2) * 5, 24);
}

/* ---------- tiles that move, blink or can be bumped ---------- */
static const char* blockName(int id) {
  switch (id) {
    case T::BRICK: case T::VBLOCK: return "b_brick"; case T::GEMB: return "b_gem"; case T::POW: return "b_pow"; case T::SURP: return "b_surp"; case T::USED: return "b_used"; case T::RED: return "b_red"; case T::BLUE: return "b_blue";
    case T::BEATA: return "b_beata"; case T::BEATB: return "b_beatb"; case T::GLOW: return "b_glow"; case T::CRUMB: return "b_crumb"; case T::JELLY: return "b_jelly"; default: return nullptr;
  }
}
// the part of a convex shape inside the rounded square of a block (Blend2D only clips to rectangles)
static void gleam(Canvas& g, double x, double y, double X) {
  std::vector<BLPoint> poly = {{X, y - 34}, {X + 16, y - 34}, {X - 14, y + 34}, {X - 30, y + 34}}, clip;
  for (int q = 0; q < 4; q++) for (int i = 0; i <= 3; i++) { const double a = U::PI + q * U::PI / 2 + i * U::PI / 6, cx = q == 0 || q == 3 ? x - 21 : x + 21, cy = q < 2 ? y - 21 : y + 21; clip.push_back(BLPoint(cx + std::cos(a) * 9, cy + std::sin(a) * 9)); }
  for (size_t i = 0; i < clip.size() && !poly.empty(); i++) {
    const BLPoint a = clip[i], b = clip[(i + 1) % clip.size()];
    auto side = [&](const BLPoint& p) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); };
    std::vector<BLPoint> o;
    for (size_t j = 0; j < poly.size(); j++) {
      const BLPoint p = poly[j], q = poly[(j + 1) % poly.size()];
      const double sp = side(p), sq = side(q);
      if (sp >= 0) o.push_back(p);
      if ((sp >= 0) != (sq >= 0)) { const double f = sp / (sp - sq); o.push_back(BLPoint(p.x + (q.x - p.x) * f, p.y + (q.y - p.y) * f)); }
    }
    poly = o;
  }
  if (poly.size() < 3) return;
  g.beginPath();
  for (size_t i = 0; i < poly.size(); i++) if (i) g.lineTo(poly[i].x, poly[i].y); else g.moveTo(poly[i].x, poly[i].y);
  g.globalAlpha(0.45); g.fillStyle("#ffffff"); g.fill(); g.globalAlpha(1);
}
static void tiles(Canvas& g, State& s, double cx, double cy) {
  const int c0 = fl(cx / TS) - 1, c1 = fl((cx + W) / TS) + 1, r0 = std::max(0, fl(cy / TS) - 1), r1 = std::min(lv->h - 1, fl((cy + H) / TS) + 1);
  const double bp = std::fmod(s.t / K::BEAT, 1);
  static const int SPK = As::find("spike"), PUFF = As::find("q_puff"), STAR = As::find("q_star"), VINE[2] = {As::find("vine0"), As::find("vine1")};
  for (int r = r0; r <= r1; r++) for (int c = c0; c <= c1; c++) {
    const int id = C::tile(c, r);
    if (!id || id == T::ROCK || id == T::STONE || (id >= T::UP && id <= T::DB)) continue;
    double x = c * TS + 32, y = r * TS + 32;
    if (const char* bn = blockName(id)) {
      const int b = As::find(bn);
      Op o;
      const Crumb* q = nullptr;
      for (auto& k : s.bumps) if (k.c == c && k.r == r) { q = &k; break; }
      if (q) { const double f = q->t / 0.3; if (id == T::JELLY) o.X(1 + std::sin(f * 9) * 0.22 * (1 - f)).Y(1 - std::sin(f * 9) * 0.3 * (1 - f)); else y -= std::sin(f * U::PI) * 20 * s.p.g; }
      else if (id == T::JELLY) o.X(1 + std::sin(t * 4 + c) * 0.03).Y(1 - std::sin(t * 4 + c) * 0.03);
      if (id == T::CRUMB) for (auto& k : s.crumb) if (k.c == c && k.r == r) { x += std::sin(t * 70) * 3; y += k.t * 8; break; }
      if (id == T::RED || id == T::BLUE || id == T::BEATA || id == T::BEATB || id == T::GLOW) {
        const bool on = C::solid(id), bt = id == T::BEATA || id == T::BEATB;
        double a = on ? 1 : 0.2;
        if (bt && bp > 0.72 && (int)std::floor(bp * 24) % 2) a = on ? 0.55 : 0.5;
        if (id == T::GLOW && on && s.light < 2.2 && (int)std::floor(s.light * 8) % 2) a = 0.5;
        if (!on && id == T::GLOW) a = 0.12;
        if (!on) {
          g.save(); g.globalAlpha(a + 0.25); g.lineDash({9, 8}); g.lineDashOffset(-t * 12); g.lineCap(BL_STROKE_CAP_BUTT); g.strokeStyle(id == T::RED ? "#ff6a6a" : id == T::BLUE ? "#6ab4ff" : id == T::GLOW ? "#8affff" : id == T::BEATA ? "#d08aff" : "#ffb45a"); g.lineWidth(4);
          g.beginPath(); g.roundRect(x - 27, y - 27, 54, 54, 12); g.stroke(); g.restore();
          spr(g, b, x, y, Op().A(a).S(0.94));
        } else { if (id == T::GLOW) glow(g, x, y, 70, 0x6ef0ff, 0.4); spr(g, b, x, y, Op().A(a).S(bt ? 1 + 0.05 * (1 - bp) : 1)); }
        continue;
      }
      if (id == T::VBLOCK) { spr(g, b, x, y); if (std::sin(t * 3 + c) > 0.6) glow(g, x, y - 34, 24, 0x96ff78, 0.7); continue; }
      spr(g, b, x, y, o);
      if (id == T::GEMB || id == T::POW || id == T::SURP) { const double f = std::fmod(t * 0.5 + c * 0.07, 1) * 3; if (f < 1) gleam(g, x, y, x - 60 + f * 120); }
      continue;
    }
    switch (id) {
      case T::ONE: if (C::tile(c - 1, r) != T::ONE) { int n = 1; while (C::tile(c + n, r) == T::ONE) n++; ground->ledge(g, c * TS, r * TS, n); } else if (c == c0) { int a = c, n = 1; while (C::tile(a - 1, r) == T::ONE) a--; while (C::tile(a + n, r) == T::ONE) n++; ground->ledge(g, a * TS, r * TS, n); } break;
      case T::CLOUD: spr(g, PUFF, x + std::sin(t + c) * 2, r * TS + 26, Op().S(1.75).R(std::sin(c * 3) * 0.2)); if ((c * 5 + r) % 3 == 0) spr(g, STAR, x, r * TS + 18, Op().S(0.5 + 0.1 * std::sin(t * 4 + c))); break;
      case T::SPIKE: spr(g, SPK, x, (r + 1) * TS + 6, Op().X(c % 2 ? 1 : -1).S(1.08)); break;
      case T::SPIKED: spr(g, SPK, x, r * TS - 9, Op().X(c % 2 ? 1 : -1).Y(-1).S(1.08)); break;
      case T::CONVR: case T::CONVL: {
        const double y0 = r * TS, d = id == T::CONVR ? 1 : -1, o = std::fmod(std::fmod(t * 210 * d, 32) + 32, 32);
        g.fillStyle("#2a1a30"); g.fillRect(c * TS, y0 - 3, TS + 1, 26);
        g.save(); g.clipRect(c * TS, y0, TS + 1, 20); g.fillStyle("#4a3a58"); g.fillRect(c * TS, y0, TS + 1, 20); g.strokeStyle("#ffcf4a"); g.lineWidth(5);
        for (int k = -1; k < 3; k++) { const double X = c * TS + k * 32 + o; g.beginPath(); g.moveTo(X, y0 + 3); g.lineTo(X + 8 * d, y0 + 10); g.lineTo(X, y0 + 17); g.stroke(); }
        g.restore(); break;
      }
      case T::VINE: { const double y0 = r * TS, a = std::sin(t * 1.5 + r * 0.8) * 5, a2 = std::sin(t * 1.5 + (r + 1) * 0.8) * 5; g.save(); g.transform(1, 0, (a2 - a) / TS, 1, x + a, y0); spr(g, VINE[r & 1], 0, 0, Op().Y(1.012)); g.restore(); break; }
      default: break;
    }
  }
}
// liquids: deadly ones in front of everything, clear water as a veil
static void liquids(Canvas& g, State& s, double cx, double cy) {
  const int c0 = fl(cx / TS) - 1, c1 = fl((cx + W) / TS) + 1, r1 = std::min(lv->h - 1, fl((cy + H) / TS) + 1);
  const char *a = LIQ[lv->def.world][0], *b = LIQ[lv->def.world][1];
  auto wave = [&](double x) { return std::sin(x * 0.02 + t * 2.4) * 4 + std::sin(x * 0.047 - t * 1.7) * 2.5; };
  auto topOf = [&](int c, int& id) { for (int r = 0; r <= r1; r++) { const int q = C::tile(c, r); if (q == T::LIQ || q == T::WATER) { id = q; return r; } } id = 0; return -1; };
  auto line = [&](double x0, double x1, double y) { g.beginPath(); for (double x = x0; x <= x1; x += 16) if (x == x0) g.moveTo(x, y + wave(x)); else g.lineTo(x, y + wave(x)); g.stroke(); };
  int c = c0;
  while (c <= c1) {
    int id;
    const int top = topOf(c, id);
    if (!id) { c++; continue; }
    int e = c;
    while (e <= c1) { int q; if (topOf(e, q) != top || C::tile(e, top) != id) break; e++; }
    const double x0 = c * TS, x1 = e * TS, y = top * TS + (id == T::LIQ ? 14 : 6), bot = lv->h * TS + 20;
    const bool open = C::tile(c, top - 1) != T::ROCK;
    if (id == T::LIQ) {
      g.beginPath(); g.moveTo(x0, bot); for (double x = x0; x <= x1; x += 16) g.lineTo(x, y + wave(x)); g.lineTo(x1, bot); g.closePath();
      g.fillStyle(linear(0, y, 0, y + 190).stop(0, a).stop(1, b)); g.fill();
      g.strokeStyle("rgba(255,255,255,0.5)"); g.lineWidth(5); line(x0, x1, y + 6); g.strokeStyle(b); g.lineWidth(4); line(x0, x1, y);
      g.fillStyle("rgba(255,255,255,0.35)");
      for (int k = 0; k < (x1 - x0) / 110; k++) { const double f = std::fmod(t * 0.6 + U::hash(k + c, 4), 1), X = x0 + 30 + U::hash(k + c, 6) * (x1 - x0 - 60); g.globalAlpha(1 - f); g.beginPath(); g.arc(X, y + 30 - f * 22 + wave(X), 4 + f * 9, 0, TAU); g.fill(); }
      g.globalAlpha(1);
    } else {  // water: only where there is water
      g.fillStyle("rgba(30,150,200,0.24)");
      for (int q = c; q < e; q++) {
        int r = top;
        while (r <= r1) {
          while (r <= r1 && C::tile(q, r) != T::WATER) r++;
          const int s0 = r;
          while (r <= r1 && C::tile(q, r) == T::WATER) r++;
          if (r > s0) {
            // under the surface the veil follows the waves (the browser version drew one step per tile)
            const double xq = q * TS;
            if (s0 == top && open) { g.beginPath(); g.moveTo(xq, r * TS); for (int i = 0; i <= 4; i++) g.lineTo(xq + i * 16, y + wave(xq + i * 16)); g.lineTo(xq + TS, r * TS); g.closePath(); g.fill(); }
            else g.fillRect(xq, s0 * TS, TS, (r - s0) * TS);
          }
        }
      }
      if (open) { g.strokeStyle("rgba(230,255,255,0.85)"); g.lineWidth(5); line(x0, x1, y); }
    }
    c = e;
  }
  if (s.rise && s.rise->on) {
    const double y = s.rise->y;
    if (y < cy + H + 40) {
      g.beginPath(); g.moveTo(cx - 20, cy + H + 40); for (double x = cx - 20; x <= cx + W + 20; x += 16) g.lineTo(x, y + wave(x) * 1.6); g.lineTo(cx + W + 20, cy + H + 40); g.closePath();
      g.fillStyle(linear(0, y, 0, y + 300).stop(0, "rgba(255,170,205,0.96)").stop(1, "rgba(240,90,150,0.98)")); g.fill(); g.strokeStyle("#ffffff"); g.lineWidth(7); g.stroke();
      for (int k = 0; k < 7; k++) { const double X = cx + std::fmod(k * 211 + t * 30, W); if (k % 3 == 0) spr(g, "d_cupcake", X, y + 26 + wave(X) * 1.6, Op().R(std::sin(t + k) * 0.3).S(0.8)); g.fillStyle("rgba(255,255,255,0.5)"); g.beginPath(); g.arc(X, y + 30 + std::sin(t * 2 + k) * 8, 7 + (k % 3) * 4, 0, TAU); g.fill(); }
    }
  }
}

/* ---------- things ---------- */
// a brass rod between two points: a row of pieces, the last one cut off
static void rod(Canvas& g, double x0, double y0, double x1, double y1, double w) {
  static const int ROD = As::find("rod");
  const As::Sprite& f = As::sprite(ROD);
  const Img* p = As::page(f.page);
  if (!p) return;
  const double rw = f.w / As::D, rh = f.h / As::D, k = w / rw, L = U::hypot(x1 - x0, y1 - y0);
  g.save(); g.translate(x0, y0); g.rotate(std::atan2(x1 - x0, y0 - y1));
  for (double q = 0; q < L; q += rh * k - 1) {
    double top = -q - f.ay / As::D * k, bot = top + rh * k, sy0 = 0, sy1 = f.h;
    if (top < -L) { sy0 = std::floor((-L - top) / (rh * k) * f.h); top += sy0 / f.h * rh * k; }
    if (bot > 0) { sy1 = std::ceil(f.h - bot / (rh * k) * f.h); bot = -q - f.ay / As::D * k + sy1 / f.h * rh * k; }
    if (sy1 - sy0 < 1) continue;
    g.c.blit_image(BLRect(-f.ax / As::D * k, top, rw * k, bot - top), p->img, BLRectI(f.x, f.y + (int)sy0, f.w, (int)(sy1 - sy0)));
  }
  g.restore();
}
static void plat(Canvas& g, Ent& e, State& s) {
  if (e.off && e.ty != "fall") return;
  const double x = e.x, y = e.y, w = e.pw;
  auto base = [&](const char* n) { double q, h; const int id = As::find(n); size(id, q, h); spr(g, id, x, y, Op().X((w + 26) / q).Y(std::min(1.1, (w + 26) / q))); };
  const std::string& k = e.sk;
  if (k == "sheep") spr(g, fr("sheep", t + e.ph, 14), x, y + 84, Op().S(1.05));
  else if (k == "sail") base("p_meadow");
  else if (k == "cog") { spr(g, "gear", x, y + 26, Op().R(t * 1.2).S(0.5)); base("p_brass"); }
  else if (k == "pend") { rod(g, x, y + 8, e.cx, e.cy, 20); spr(g, "gear", e.cx, e.cy, Op().S(0.45).R(e.ang)); base("p_brass"); }
  else if (k == "choc") {
    const double y0 = e.y0 + 60;
    if (e.y0 - y > 4) {
      g.fillStyle(linear(x - 40, 0, x + 40, 0).stop(0, "#5a2c0e").stop(0.4, "#a4622c").stop(1, "#4a2208")); g.beginPath(); g.moveTo(x - 34, y + 30);
      for (int i = 0; i <= 10; i++) { const double q = i / 10.0; g.lineTo(x - 34 - q * 14 + std::sin(q * 14 + t * 14) * 5, y + 30 + (y0 - y) * q); }
      for (int i = 10; i >= 0; i--) { const double q = i / 10.0; g.lineTo(x + 34 + q * 14 + std::sin(q * 14 - t * 14) * 5, y + 30 + (y0 - y) * q); }
      g.fill();
    } else if (fresh && std::sin(t * 9) > 0.3) Gfx::fx("spark", x, y);
    spr(g, "p_choc", x, y, Op().S(0.98));
  }
  else if (k == "train") {
    spr(g, "p_wagon", x - 105, y, Op().S(1.1)); spr(g, "p_wagon", x + 65, y, Op().S(1.1)); spr(g, "loco", x + 240, y + 65);
    if (undef(e.rl)) { e.rl = e.x0 - 220; e.rr = e.x1 + 340; while (e.rl < e.x0 && C::solidAt(e.rl, e.y0 + RAIL)) e.rl += 4; while (e.rr > e.x1 && C::solidAt(e.rr, e.y1 + RAIL)) e.rr -= 4; }
    g.beginPath(); g.moveTo(e.rl, e.y0 + RAIL); g.lineTo(e.rr, e.y1 + RAIL); g.strokeStyle("#3a1a20"); g.lineWidth(7); g.stroke(); g.strokeStyle("#c8a070"); g.lineWidth(3); g.stroke();
    if (e.st == 1 && chance(0.3)) { Part q; q.k = PK::Puff; q.x = x + 306; q.y = y - 74; q.vx = -80; q.vy = -90; q.l = 1; q.s = 0.8; q.vr = 1; add(q); }
  }
  else if (k == "rock") base("p_crystal");
  else if (k == "cloud") base("p_cloud");
  else { static const char* PLAT[5] = {"p_meadow", "p_crystal", "p_wafer", "p_ruler", "p_cloud"}; base(PLAT[lv->def.world]); }
}
static void mill(Canvas& g, const Ent& e) {
  const double a = (C::s->t * TAU) / e.per, R = e.R;
  if (e.sk == "gear") { spr(g, "gear", e.x, e.y, Op().S((R * 1.75) / 150).R(a).A(0.95)); return; }
  static const int TOWER = As::find("tower"), BLADE = As::find("blade");
  double w, h, bw, bh;
  size(TOWER, w, h); size(BLADE, bw, bh);
  spr(g, TOWER, e.x, e.y + h * 0.82);
  for (int i = 0; i < e.n; i++) spr(g, BLADE, e.x, e.y, Op().R(a + (i * TAU) / e.n).Y((R - 12) / bh).X(std::min(1.0, R / 260)));
  spr(g, "gear", e.x, e.y, Op().S(0.36).R(a));
}
static void foe(Canvas& g, Ent& e, State& s) {
  struct F { double fps; bool mid; };
  static const std::map<Kind, F> FOE = {{K_bug, {12, false}}, {K_snail, {10, false}}, {K_bee, {22, true}}, {K_hedge, {14, false}}, {K_frog, {9, false}}, {K_bat, {14, true}}, {K_crab, {14, false}}, {K_miner, {10, false}}, {K_nib, {12, true}}, {K_jellyf, {12, true}}, {K_gummy, {13, false}}, {K_muffin, {9, false}},
    {K_donut, {13, true}}, {K_sour, {13, false}}, {K_lolly, {9, false}}, {K_soldier, {12, false}}, {K_mouse, {16, false}}, {K_plane, {12, true}}, {K_ball, {12, false}}, {K_ghost, {10, true}}, {K_clocky, {14, false}}, {K_cloudy, {9, true}}, {K_comet, {14, true}}, {K_blimp, {14, true}}};
  const F f = FOE.at(e.k);
  const std::string kn = C::def(e).name;
  const double tt = e.t + (e.id % 7) * 0.13;
  int n = fr(kn, s.freeze > 0 ? 0 : tt, f.fps);
  double sx = 1, sy = 1, rot = 0, y = f.mid ? e.y - e.h / 2 : e.y, a = 1;
  const double face = e.face ? e.face : e.d ? e.d : e.dir && f.mid ? e.dir : sgn(e.vx ? e.vx : -1);
  sx = face > 0 ? -1 : 1;
  if (e.k == K_comet || e.k == K_blimp) sx = 1;
  if (e.k == K_jellyf) n = As::find("jellyf" + std::to_string((int)std::floor(e.pu * 24) % 12));
  if (e.k == K_ball) n = As::find("ball" + std::to_string(e.ground ? 9 - (int)std::floor(clamp((undef(e.jt) ? 0 : e.jt) / 0.25, 0, 0.99) * 3) : std::fabs(e.vy) > 700 ? 3 : 0));
  if (e.k == K_frog && !e.ground) { n = As::find("frog0"); sy = 1.15; sx *= 0.92; rot = clamp(e.vy * 0.0003, -0.3, 0.3) * -sgn(sx); }
  if (e.k == K_muffin && !e.ground) n = As::find("muffin7");
  if (e.k == K_bat && !e.st && e.hang && !e.dead) { spr(g, "batS", e.x, e.hang - 4, Op().R(std::sin(tt * 1.3) * 0.05).S(1 + 0.015 * std::sin(tt * 2.2))); return; }
  if (e.k == K_plane && e.st) rot = std::atan2(e.vy, std::fabs(e.vx)) * (e.vx < 0 ? -1 : 1);
  if (e.k == K_ghost) a = e.shy ? 0.55 : 0.95;
  if (!undef(e.sh) && e.t - e.sh < 0.25) { sx *= 1.12; sy *= 0.92; }
  if (e.st && (e.k == K_snail || e.k == K_clocky) && !e.dead) {  // only the shell
    const double sh = e.st == 1 && e.wt > 4.6 ? std::sin(t * 50) * 3 : 0;
    if (e.k == K_snail) spr(g, "snail0", e.x + sh, e.y + 4, Op().X(sx).Y(0.62).R(e.st == 2 ? t * 16 : 0)); else spr(g, "clocky0", e.x + sh, e.y - 22, Op().S(0.8).R(e.st == 2 ? t * 18 : U::PI / 2));
    if (e.st == 2 && chance(0.3)) Gfx::fx("dust", e.x, e.y, 1);
    return;
  }
  if (e.dead == 1) { sy = 0.28; sx *= 1.3; a = 1 - std::max(0.0, e.dt - 0.3) * 5; y = f.mid ? e.y - 8 : e.y; }
  else if (e.dead) { rot = e.dt * 9; y = e.y - e.h / 2; sy = -1; }
  if (s.freeze > 0 && !e.dead) { const Op o = Op().X(sx).Y(sy); spr(g, n, e.x, y, o); flash(g, n, e.x, y, o, 0xa8e4ff, 0.5); text(g, "z", e.x + 26, e.y - e.h - 18 + std::sin(t * 3 + e.id) * 5, 24); return; }
  if (e.lean && !e.dead) rot += e.lean;
  spr(g, n, e.x, y, Op().X(sx).Y(sy).R(rot).A(std::max(0.0, a)));
  if (e.flash > 0) flash(g, n, e.x, y, Op().X(sx).Y(sy));
  if (e.k == K_blimp && !e.dead) { g.fillStyle("#3a1450"); g.fillRect(e.x - 42, y - 96, 84, 11); g.fillStyle("#ff5a8a"); g.fillRect(e.x - 40, y - 94, 80 * (e.hp / 5), 7); }
}
static void dot(Canvas& g, double x, double y, double r) { g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill(); }
static void thing(Canvas& g, Ent& e, State& s) {
  const double x = e.x, y = e.y;
  const Player& p = s.p;
  switch (e.k) {
    case K_gem: spr(g, fr("gem", t + x * 0.002, 14), x, y - 24 + std::sin(t * 3 + x * 0.02) * 4); break;
    case K_star: glow(g, x, y - 30, 74, 0xffe278, 0.55 + 0.2 * std::sin(t * 3)); spr(g, fr("star", t, 10), x, y - 30 + std::sin(t * 2.4) * 5); break;
    case K_item:
      if (e.up > 0) { g.save(); g.clipRect(x - 60, y - 200, 120, 204); }
      glow(g, x, y - 22, 50, 0xfff0aa, 0.4); spr(g, "i_" + e.it, x, y - 26 + (e.up > 0 ? 0 : std::sin(t * 5) * 2), Op().R(std::sin(t * 4) * 0.08));
      if (e.up > 0) g.restore();
      break;
    case K_shot: glow(g, x, y - 12, 30, 0xffe66e, 0.6); spr(g, "q_star", x, y - 12, Op().R(t * 14).S(0.9)); if (chance(0.3)) Gfx::fx("spark", x, y - 12); break;
    case K_es:
      if (e.sk == "spore") { spr(g, "q_puff", x, y - 22, Op().S(0.9 + std::sin(t * 20) * 0.1).R(t * 5)); glow(g, x, y - 22, 40, 0xaaff5a, 0.6); }
      else if (e.sk == "jball") spr(g, "ball0", x, y + 6, Op().S(0.5).R(t * 8));
      else if (e.sk == "mare") { glow(g, x, y - 12, 44, 0xbe5aff, 0.9); g.fillStyle("#2a0f50"); dot(g, x, y - 12, 14); g.fillStyle("#ffe45a"); dot(g, x - 4, y - 14, 3); dot(g, x + 5, y - 14, 3); }
      else spr(g, "q_" + e.sk, x, y - 13, Op().R(e.sk == "rain" ? 0 : t * 7).S(e.sk == "rain" ? 0.8 : 1));
      break;
    case K_spring:
      if (e.sk == "sheep") { const double q = e.sq > 0 ? std::sin(e.sq * 24) * 0.25 * (e.sq / 0.3) : std::sin(t * 3 + x) * 0.02; spr(g, e.sq > 0 ? "sheep1" : "sheep0", x, y + 8, Op().X(1 + q).Y(1 - q).S(0.94)); }
      else { const double q = e.sq > 0 ? std::sin(e.sq * 28) * 0.5 * (e.sq / 0.3) : 0; spr(g, "spring", x, y + 3, Op().Y(1 + q)); }
      break;
    case K_check: if (e.on) glow(g, x, y - 60, 90, 0xffe682, 0.4); spr(g, e.on ? "check1" : "check0", x, y + 4, Op().X(1 + std::sin(t * 3) * 0.02).Y(1 - std::sin(t * 3) * 0.02)); if (!e.on) text(g, "z", x + 44, y - 92 + std::sin(t * 2) * 5, 22); break;
    case K_bed: {
      if (e.lock && s.boss && !s.boss->over) break;
      const double T1 = e.in ? s.phaseT - HOP : -1;
      glow(g, x, y - 70, 210, 0xffe696, 0.35 + 0.1 * std::sin(t * 2));
      const double j = T1 > 0 ? std::max(0.0, 1 - T1 * 1.7) * std::cos(T1 * 22) * 0.13 : 0, b = T1 > 0.6 ? std::sin((T1 - 0.6) * 2.6) * 0.011 : 0;  // the bed bounces, then Lulu breathes
      spr(g, T1 > 0 ? "bedlulu" : "bed", x, y + 5, Op().X(1 + j).Y(1 - j + b));
      if (T1 > 0.7) for (int i = 0; i < 3; i++) { const double q = (T1 - 0.7) * 0.45 + i / 3.0, f = std::fmod(q, 1); if (q >= 1 || i == 0) text(g, i % 2 ? "z" : "Z", x - 62 + f * 46 + std::sin(f * 9 + i) * 7, y - 104 - f * 74, 20 + f * 16, "#ffffff", Align::Center, std::sin(f * U::PI)); }
      if (!e.in) { const double f = std::fmod(t * 24, 50); text(g, "z", x - 62 + std::sin(t) * 6, y - 108 - f, 24, "#ffffff", Align::Center, 1 - f / 50); }
      break;
    }
    case K_sign: spr(g, "signpost", x, y + 4); break;
    case K_lamp: if (e.on) glow(g, x, y - 60, 150, 0xffd264, 0.7); spr(g, e.on ? "lamp1" : "lamp0", x, y + 4); break;
    case K_flip: { const bool same = p.g == e.g; spr(g, e.g < 0 ? "flipU" : "flipD", x, y - 58 + std::sin(t * 3) * 4, Op().S(same ? 0.85 : 1).A(same ? 0.55 : 1)); break; }
    case K_burrow: spr(g, "burrow", x, y + 8, Op().S(1.15)); if (std::fabs(p.x - x) < 90 && std::fabs(p.y - y) < 60) text(g, "▼", x, y - 92 + std::sin(t * 6) * 5, 30, "#fff6b0"); break;
    case K_door: spr(g, "door", x, y + 4); if (std::fabs(p.x - x) < 80 && std::fabs(p.y - y) < 60) text(g, "▲", x, y - 164 + std::sin(t * 6) * 5, 30, "#fff6b0"); break;
    case K_cannon: {
      if (!C::solidAt(x, y + 10)) spr(g, "p_cloud", x, y + 2, Op().S(1.1));
      spr(g, "carriage", x, y + 5, Op().S(1.45));
      const double k = e.ft > 0 ? 1 + e.ft * 0.6 : 1;
      const bool inC = p.mode == Mode::Cannon && p.ref == e.id;
      spr(g, "barrel", x, y - 74, Op().R(-e.a).X(k + (inC ? std::sin(t * 14) * 0.03 : 0)).Y(2 - k).S(0.95));
      if (inC) text(g, "JUMP!", x, y - 156, 26, "#fff6b0");
      break;
    }
    case K_loop: spr(g, "ring", x + 20, y - e.R, Op().S((e.R + 1) / (0.75 * 201))); break;
    case K_cart: spr(g, "minecart", x, y); text(g, "!", x, y - 96 + std::sin(t * 6) * 6, 40, "#fff6b0"); break;
    case K_pillow: glow(g, x, y - 40, 90, 0xd2a0ff, 0.5); spr(g, "i_pillow", x, y - 40 + std::sin(t * 3) * 8, Op().S(1.5)); break;
    case K_cstar:
      glow(g, x, y - 32, 70, 0xa0c8ff, e.on ? 0.3 : 0.7); spr(g, fr("star", e.on ? 0 : t, 9), x, y - 32 + std::sin(t * 2) * 5, Op().S(e.on ? 0.8 : 1.15).A(e.on ? 0.6 : 1));
      if (!e.on) { g.fillStyle("#ffffff"); for (int i = 1; i <= std::min(5, (int)e.seg.size()); i++) { auto q = e.seg[std::min((int)e.seg.size() - 1, i * 3)]; g.globalAlpha(0.25 + 0.25 * std::sin(t * 4 - i)); dot(g, q.first * TS + 32, q.second * TS + 20, 4); } }
      g.globalAlpha(1); break;
    case K_deco: { const bool cr = e.sk == "crystal"; const double f = s.wob && cr ? 1 + 0.06 * std::sin(t * 5) : 1; if (cr && s.light > 0) glow(g, x, y - 200, 420, 0xbe78ff, 0.5); spr(g, "d_" + e.sk, x, y + 10, Op().S(e.sc * f * 0.8)); break; }
    case K_stal: spr(g, "icicle", x + (e.st > 0 && e.st < 0.4 ? std::sin(t * 80) * 4 : 0), y - 94, Op().S(1.5)); break;
    case K_stamp: rod(g, x, y - 150, x, e.y0 - 760, 30); spr(g, e.hits ? "stamp1" : "stamp0", x, y + 3); break;
    case K_bertha: {
      const int n = e.st == 2 ? fr("bertha", t, 10) : As::find("bertha0");
      spr(g, n, x + 30, y + 14 + (e.st == 0 || e.st == 3 ? 40 * (300 - e.H) / 130 : 0), Op().S(0.91).Y(0.72 + 0.28 * (e.H - 170) / 130));
      if (e.st == 0) { const double f = std::fmod(t * 30, 70); text(g, "Z", x + 190 + std::sin(t) * 8, y - 230 - f, 40, "#ffffff", Align::Center, 1 - f / 70); }
      break;
    }
    case K_gob: if (!e.on) break; g.fillStyle("rgba(20,0,20,0.25)"); g.beginPath(); g.ellipse(x, y, 150, 16, 0, 0, TAU); g.fill(); spr(g, fr("gob", t, 11), x, y - e.R, Op().R(e.a).S(0.98)); break;
    case K_zap:
      if (e.t < 0.7) { g.globalAlpha(0.25 + 0.3 * std::fabs(std::sin(t * 30))); g.fillStyle("#fff6a0"); g.fillRect(x - 6, y - 900, 12, 900); g.globalAlpha(1); text(g, "!", x, y - 60, 44, "#fff06a"); }
      else if (e.t < 0.92) {
        glow(g, x, y - 300, 380, 0xd2aaff, 0.8); g.strokeStyle("#ffffff"); g.lineWidth(14); g.lineJoin(BL_STROKE_JOIN_BEVEL); g.beginPath(); g.moveTo(x, y - 900);
        for (int q = 1; q <= 9; q++) g.lineTo(x + (q < 9 ? std::sin(q * 77 + t * 60) * 34 : 0), y - 900 + q * 100);
        g.stroke(); g.strokeStyle("#c08aff"); g.lineWidth(5); g.stroke();
      }
      break;
    default: break;
  }
}

/* ---------- bosses ---------- */
static void mareDraw(Canvas& g, BossS& b, State& s, const std::function<void(int, double, double, Op)>& f, double a);
static void bossDraw(Canvas& g, BossS& b, State& s) {
  const double a = b.dead ? std::max(0.0, 1 - std::max(0.0, b.dead - 1.9) / 0.6) : 1, q = b.sq > 0 ? std::sin((b.sq / 0.3) * U::PI) * 0.18 : 0, sh = b.dead ? std::sin(t * 60) * 7 : 0;
  auto f = [&](int n, double x, double y, Op o) { o.a = a; spr(g, n, x + sh, y, o); if (b.fl > 0) flash(g, n, x + sh, y, o, b.hp > 1 ? 0xffffff : 0xffb0b0, b.ph ? 0.3 : 0.8); };
  if (b.over && !b.sad) return;
  if (b.n == 0) f(fr("bToad", t, b.vy ? 5 : 11), b.x, b.y + 6, Op().X((b.face > 0 ? -1 : 1) * (1 + q)).Y(1 - q + (b.vy < -200 ? 0.08 : 0)));
  else if (b.n == 1) {
    if (b.st == "under") {
      spr(g, "q_puff", b.x + std::sin(t * 20) * 6, b.fy - 6, Op().S(1.6)); g.fillStyle("#6a4428"); g.strokeStyle("#2a1410"); g.lineWidth(5); g.beginPath(); g.ellipse(b.x, b.fy + 6, 84 + std::sin(t * 30) * 5, 32, 0, U::PI, TAU); g.fill(); g.stroke();
      if (b.warn) text(g, "!", b.x, b.fy - 70, 54, "#ffe45a");
    } else { g.save(); g.clipRect(b.x - 260, b.fy - 420, 520, 428); f(fr("bMole", t, 12), b.x, b.fy + 14 + (1 - b.rise) * 250, Op().X(b.face > 0 ? -1 : 1)); g.restore(); }
  }
  else if (b.n == 2) {
    const bool flat = b.st == "flat", blow = b.st == "blow";
    const double k = blow ? 1 + (1 - b.tt) * 0.25 : 1;
    if (b.st == "float" || blow) {
      const double r = blow ? 40 + (1 - b.tt) * 70 : 110;
      g.save(); g.globalAlpha(0.75); g.fillStyle("#ffa0d8"); g.strokeStyle("#8a1a60"); g.lineWidth(5); g.beginPath(); g.arc(b.x, b.y - 190 - r, r, 0, TAU); g.fill(); g.stroke(); g.fillStyle("#ffffff"); g.beginPath(); g.ellipse(b.x - r * 0.4, b.y - 210 - r * 1.3, r * 0.22, r * 0.12, -0.6, 0, TAU); g.fill(); g.restore();
    }
    f(fr("bBlob", t, flat ? 5 : 12), b.x, b.y + 6, Op().X((b.vx > 0 ? -1 : 1) * (flat ? 1.35 : 1 + q) * k).Y((flat ? 0.4 + std::sin(t * 10) * 0.02 : 1 - q) * k));
    if (flat) text(g, "NOW!", b.x, b.y - 120 + std::sin(t * 9) * 6, 34, "#fff6b0");
  }
  else if (b.n == 3) {
    double h0, h1, n0, n1;
    Boss::head(b, h0, h1); Boss::neck(b, n0, n1);
    if (b.L > 4) {  // the spring
      const int n = 26;
      struct L { double w; const char* c; };
      g.beginPath();
      for (int i = 0; i <= n; i++) { const double k = i / (double)n, w = (i % 2 ? 1 : -1) * 30, x = b.x + std::sin(b.a) * b.L * k + std::cos(b.a) * w, y = b.y - 96 - std::cos(b.a) * b.L * k + std::sin(b.a) * w; if (i) g.lineTo(x, y); else g.moveTo(x, y); }
      g.lineJoin(BL_STROKE_JOIN_ROUND);
      for (L l : {L{17, "#2a1330"}, L{10, "#d8dce8"}, L{4, "#ffffff"}}) { g.strokeStyle(l.c); g.lineWidth(l.w); g.stroke(); }
      f(fr("bJack", t, b.st == "stuck" ? 4 : 12), n0 - std::sin(b.a) * 12, n1 + std::cos(b.a) * 12, Op().R(b.a).S(0.92));
      if (b.st == "stuck") { for (int i = 0; i < 3; i++) spr(g, "q_star", h0 + std::cos(t * 5 + i * 2.1) * 70, h1 - 70 + std::sin(t * 5 + i * 2.1) * 16, Op().S(0.7).R(t * 4)); text(g, "NOW!", h0, h1 - 120, 34, "#fff6b0"); }
      if (b.st == "aim") text(g, "!", b.x + b.d * 330, b.fy - 60, 54, "#ffe45a");
    }
    f(As::find("toybox"), b.x + (b.st == "crank" ? std::sin(t * 40) * 5 : 0), b.y + 6, Op().X(1 + q).Y(1 - q).S(0.95));
  }
  else mareDraw(g, b, s, f, a);
}
static void mareDraw(Canvas& g, BossS& b, State& s, const std::function<void(int, double, double, Op)>& f, double a) {
  if (b.sad) {
    const double k = clamp(b.sad / 1.2, 0, 1);
    if (k < 1) spr(g, fr("bMare", t, 16), b.x, b.y, Op().S(1 - k * 0.8).A(1 - k));
    if (s.clear) { spr(g, fr("cloudlet", 0, 1), s.p.x + 46, s.p.y - 50, Op().S(0.9)); text(g, "♥", s.p.x + 20, s.p.y - 150 + std::sin(t * 4) * 6, 50, "#ff7ab0"); return; }
    spr(g, fr("cloudlet", t, 10), b.x, b.y, Op().S(k).A(k));
    if (b.hug) text(g, "Give it a hug!", b.x, b.y - 120 + std::sin(t * 3) * 5, 32, "#ffe0f0");
    return;
  }
  glow(g, b.x, b.y, 330, 0x7832dc, 0.35 * a); f(fr("bMare", t, 11), b.x, b.y, Op().S(b.ph ? 1.12 : 1));
  for (auto& q : b.f) {
    if (q.st == 1) { g.fillStyle("rgba(20,0,40,0.35)"); g.beginPath(); g.ellipse(q.x, b.fy - 4, 90, 14, 0, 0, TAU); g.fill(); }
    g.strokeStyle("rgba(60,30,120,0.55)"); g.lineWidth(26); g.lineCap(BL_STROKE_CAP_ROUND); g.beginPath(); g.moveTo(b.x + q.d * 120, b.y + 40); g.quadraticCurveTo(q.x, b.y - 120, q.x, q.y - 150); g.stroke();
    spr(g, fr("fist", t, 9), q.x + (q.st == 1 ? std::sin(t * 50) * 4 : 0), q.y + 8, Op().X(q.d).Y(q.st == 3 ? 0.86 : 1));
  }
}

/* ---------- light and dark ---------- */
static void seaLight(Canvas& g, double cx) {
  // beams of light, brighter at the top; the picture of the light carries no alpha (see glow)
  static BLImage beam;
  if (beam.is_empty()) {
    beam.create(1, (int)H, BL_FORMAT_PRGB32);
    BLImageData d;
    beam.make_mutable(&d);
    for (int y = 0; y < (int)H; y++) { const double a = 0.13 * (1 - (y + 0.5) / H); *(uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride) = (uint32_t)std::lround(150 * a) << 16 | (uint32_t)std::lround(240 * a) << 8 | (uint32_t)std::lround(255 * a); }
  }
  g.save(); g.c.set_comp_op(BL_COMP_OP_PLUS); g.fillStyle(BLPattern(beam, BL_EXTEND_MODE_PAD));
  for (int i = 0; i < 7; i++) { const double x = std::fmod(std::fmod(i * 260 - cx * 0.3, 1820) + 1820, 1820) - 260 + std::sin(t * 0.4 + i) * 40, w = 60 + 30 * std::sin(t * 0.7 + i * 2); g.beginPath(); g.moveTo(x, -10); g.lineTo(x + w, -10); g.lineTo(x + w - 190, H); g.lineTo(x - 260, H); g.fill(); }
  g.restore();
}
// rails lie on everything that carries the cart: the ground, the slopes, the blocks and the planks
static void rails(Canvas& g, double cx, bool planks = false) {
  for (int c = fl(cx / TS) - 1; c <= fl((cx + W) / TS) + 1; c++) {
    if (c < 19) continue;
    for (int r = 5; r < lv->h; r++) {
      const int id = C::tile(c, r), up = C::tile(c, r - 1);
      const Slope* q = slopeOf(id);
      if (planks ? id != T::ONE : !(q || ((id == T::ROCK || id == T::STONE) && !isHard(up) && !slopeOf(up)))) continue;
      const double x = c * TS, y0 = q ? (r + 1) * TS - q->a * TS : r * TS, y1 = q ? (r + 1) * TS - q->b * TS : r * TS;
      g.lineCap(BL_STROKE_CAP_ROUND);
      for (int k = 0; k < 2; k++) { const double f = 0.25 + k * 0.5, X = x + TS * f, Y = y0 + (y1 - y0) * f; g.beginPath(); g.moveTo(X, Y - 2); g.lineTo(X, Y + 10); g.strokeStyle("#3a2018"); g.lineWidth(13); g.stroke(); g.strokeStyle("#a8703c"); g.lineWidth(8); g.stroke(); }
      struct L { double w; const char* c; double d; };
      for (L l : {L{9, "#241c3a", -4}, L{5, "#b8c4e8", -5}}) { g.strokeStyle(l.c); g.lineWidth(l.w); g.beginPath(); g.moveTo(x - 1, y0 + l.d); g.lineTo(x + TS + 1, y1 + l.d); g.stroke(); }
    }
  }
}
// The veil is painted at a quarter of the size and enlarged here: only its density counts, so that this costs a fraction of
// enlarging a picture with colours.
static void veil(Canvas& g, const BLImage& small, BLRgba32 col) {
  static BLImage mask;
  const int sw = small.width(), sh = small.height(), W2 = (int)std::lround(W * g.scale()), H2 = (int)std::lround(H * g.scale());
  // The mask lives in memory of its own: Blend2D's threaded fill_mask never lets go of its reference, so that
  // make_mutable would copy the picture for every frame (and keep them all). The drawing of a frame is finished
  // before the next one starts, so the memory can be written again.
  static std::vector<uint8_t> px;
  if (mask.width() != W2 || mask.height() != H2) { px.assign((size_t)W2 * H2, 0); mask.reset(); mask.create_from_data(W2, H2, BL_FORMAT_A8, px.data(), W2); }
  BLImageData a;
  small.get_data(&a);
  const double f = (double)W2 / sw;
  // first every line of the small picture is stretched, then the lines between are mixed from two of them
  static std::vector<uint16_t> wide;
  wide.resize((size_t)W2 * sh);
  for (int x = 0; x < W2; x++) {
    const double sx = clamp((x + 0.5) / f - 0.5, 0, sw - 1);
    const int x0 = (int)sx, x1 = std::min(sw - 1, x0 + 1), k = (int)((sx - x0) * 128);
    for (int y = 0; y < sh; y++) { const uint32_t* r = (const uint32_t*)((const uint8_t*)a.pixel_data + (intptr_t)y * a.stride); wide[(size_t)y * W2 + x] = (uint16_t)((r[x0] >> 24) * (128 - k) + (r[x1] >> 24) * k); }
  }
  for (int y = 0; y < H2; y++) {
    const double sy = clamp((y + 0.5) / f - 0.5, 0, sh - 1);
    const int y0 = (int)sy, y1 = std::min(sh - 1, y0 + 1), k = (int)((sy - y0) * 256), k1 = 256 - k;
    const uint16_t *p0 = &wide[(size_t)y0 * W2], *p1 = &wide[(size_t)y1 * W2];
    uint8_t* o = &px[(size_t)y * W2];
    for (int x = 0; x < W2; x++) o[x] = (uint8_t)((p0[x] * k1 + p1[x] * k + 16384) >> 15);
  }
  g.save(); g.c.reset_transform(); g.c.fill_mask(BLPointI(0, 0), mask, col); g.restore();
}
static void darkness(Canvas& g, State& s, double cx, double cy) {
  const double lit = clamp(s.light / 1.2, 0, 1), a = s.light > 1000 ? 0.12 : 0.93 - lit * 0.6;
  const bool big = s.light > 1000;
  static Img dk;
  const int w = (int)(W / 4), h = (int)(H / 4);
  dk.w = (float)W; dk.h = (float)H;
  dk.img.create(w, h, BL_FORMAT_PRGB32);
  BLContext q(dk.img);
  q.set_comp_op(BL_COMP_OP_SRC_COPY);
  q.fill_all(rgba(6, 4, 26, (float)a));
  q.set_comp_op(BL_COMP_OP_DST_OUT);
  auto hole = [&](double x, double y, double r, double k = 1) {
    const double X = (x - cx) / 4, Y = (y - cy) / 4;
    if (X < -r || X > w + r) return;
    BLGradient l(BLRadialGradientValues(X, Y, X, Y, r / 4, r * 0.06));
    l.add_stop(0, BLRgba32(0, 0, 0, (uint32_t)std::lround(k * 255))); l.add_stop(0.55, BLRgba32(0, 0, 0, (uint32_t)std::lround(k * 0.75 * 255))); l.add_stop(1, BLRgba32(0, 0, 0, 0));
    q.fill_circle(BLCircle(X, Y, r / 4), l);
  };
  const Player& p = s.p;
  hole(p.x, p.y - 40, 250 + std::sin(t * 3) * 6);
  for (auto& ep : s.ents) {
    const Ent& e = *ep;
    if (std::fabs(e.x - cx - W / 2) > 1000) continue;
    if (e.k == K_lamp) hole(e.x, e.y - 60, e.on ? 480 : 90, e.on ? 1 : 0.7);
    else if (e.k == K_star || e.k == K_check || e.k == K_bed) hole(e.x, e.y - 40, 130, 0.9);
    else if (e.k == K_miner) hole(e.x - 20, e.y - 70, 130, 0.8);
    else if (e.k == K_shot) hole(e.x, e.y, 120, 0.8);
    else if (e.k == K_gem) hole(e.x, e.y - 22, 42, 0.5);
  }
  q.end();
  veil(g, dk.img, BLRgba32(6, 4, 26));
  // somebody is watching...
  if (big) return;
  if (fresh && eyes.size() < 5 && U::random() < 0.02) { Eye e; e.x = cx + U::random() * W; e.y = cy + 80 + U::random() * 420; e.t = 0; e.l = 2 + U::random() * 4; e.c = U::random() < 0.5 ? "#ffe45a" : "#8affc0"; e.s = 0.7 + U::random() * 0.9; eyes.push_back(e); }
  for (int i = (int)eyes.size() - 1; i >= 0; i--) {
    Eye& e = eyes[i];
    if (fresh) e.t += 1.0 / 60;
    const double d = U::hypot(e.x - p.x, e.y - p.y), al2 = clamp(std::min({e.t * 2, (e.l - e.t) * 2, (d - 300) / 60}), 0, 1) * (1 - lit);
    if (e.t > e.l || d < 280) { eyes.erase(eyes.begin() + i); continue; }
    const double bl = std::sin(e.t * 2.7 + i) > 0.96 ? 0.1 : 1, dx = clamp((p.x - e.x) / 200, -3, 3);
    g.save(); g.globalAlpha(al2); g.translate(e.x - cx, e.y - cy); g.scale(e.s, e.s * bl); g.fillStyle(e.c); g.beginPath(); g.ellipse(-13, 0, 10, 13, 0, 0, TAU); g.fill(); g.beginPath(); g.ellipse(13, 0, 10, 13, 0, 0, TAU); g.fill(); g.fillStyle("#0a0420"); dot(g, -13 + dx, 2, 4.5); dot(g, 13 + dx, 2, 4.5); g.restore();
  }
}

/* ---------- the whole picture ---------- */
static void picture(Canvas& g) {
  State& s = *C::s;
  const Player& p = s.p;
  const LevelDef& def = lv->def;
  double cx = cam.x, cy = cam.y;
  if (s.shake > 0) { cx += std::sin(t * 71) * s.shake * 22; cy += std::cos(t * 83) * s.shake * 16; }
  const double px = g.scale() * 4;
  cx = std::round(cx * px) / px; cy = std::round(cy * px) / px;
  { PROF("back"); scene->back(g, cx, cy, t, p.x / (lv->rooms[0].x1 * TS)); }
  g.save(); g.translate(-cx, -cy); g.lineCap(BL_STROKE_CAP_BUTT); g.lineJoin(BL_STROKE_JOIN_MITER_CLIP);
  auto vis = [&](const Ent& e, double m = 260) { return e.x > cx - m && e.x < cx + W + m && e.y > cy - m && e.y < cy + H + 420; };
  // wind columns
  for (const Zone& z : lv->zones) if (z.x1 > cx && z.x0 < cx + W) {
    const bool on = !z.per || std::fmod(s.t + z.ph, z.per) < z.per * (z.duty ? z.duty : 0.5);
    if (!on) continue;
    g.strokeStyle("rgba(255,255,255,0.3)"); g.lineWidth(4); g.lineCap(BL_STROKE_CAP_ROUND);
    const double w = z.x1 - z.x0, h = z.y1 - z.y0, n = std::min(26.0, w * h / 26000);
    for (int i = 0; i < n; i++) {
      const double h1 = U::hash(i, 1), h2 = U::hash(i, 2);
      g.beginPath();
      if (z.fy) { const double y = z.y1 - std::fmod(t * 420 * (0.7 + h2 * 0.6) + h2 * h, h), x = z.x0 + h1 * w + std::sin(t * 3 + i) * 10; g.moveTo(x, y); g.quadraticCurveTo(x + 8, y - 40, x, y - 70 - h1 * 50); }
      else { const double d = sgn(z.fx), o = std::fmod(t * 600 * (0.7 + h1 * 0.6) + h1 * w, w), x = d > 0 ? z.x0 + o : z.x1 - o, y = z.y0 + h2 * h; g.moveTo(x, y); g.quadraticCurveTo(x + d * 50, y + 8, x + d * (90 + h2 * 60), y); }
      g.stroke();
    }
    g.lineCap(BL_STROKE_CAP_BUTT);
  }
  {
    PROF("things behind");
    for (auto& e : s.ents) if (e->k == K_mill && vis(*e, 700)) mill(g, *e);
    for (auto& e : s.ents) if (e->k == K_deco && vis(*e, 500)) thing(g, *e, s);
    for (auto& d : deco) if (d.x > cx - 120 && d.x < cx + W + 120 && d.y > cy - 60 && d.y < cy + H + 260) spr(g, d.id, d.x, d.y, Op().S(d.k * 0.92).X(d.f).R(std::sin(t * 1.4 + d.x) * 0.03));
    for (auto& e : s.ents) if ((e->k == K_loop || e->k == K_bed || e->k == K_door || e->k == K_stamp || e->k == K_bertha) && vis(*e, 420)) thing(g, *e, s);
  }
  { PROF("ground"); ground->draw(g, cx, cy); }
  if (def.rails) rails(g, cx);
  { PROF("tiles"); tiles(g, s, cx, cy); }
  if (def.rails) rails(g, cx, true);
  {
    PROF("things");
    for (auto& e : s.ents) if (e->k == K_plat && vis(*e, 420)) plat(g, *e, s);
    auto late = [](Kind k) { return k == K_gob || k == K_es || k == K_shot || k == K_zap; };
    for (auto& e : s.ents) { const Kind k = e->k; if (!C::def(k).foe && !late(k) && k != K_plat && k != K_mill && k != K_deco && k != K_loop && k != K_bed && k != K_door && k != K_stamp && k != K_bertha && vis(*e)) thing(g, *e, s); }
    if (s.boss) bossDraw(g, *s.boss, s);
    for (size_t i = 0; i < s.ents.size(); i++) if (C::def(*s.ents[i]).foe && vis(*s.ents[i])) foe(g, *s.ents[i], s);
    drawLulu(g, s);
    for (auto& e : s.ents) if (late(e->k) && vis(*e, 900)) thing(g, *e, s);
    static const char* BIT[5] = {"#8a5a34", "#4a4a80", "#e0a050", "#b07a4a", "#4a3a80"};
    drawParts(g, css(BIT[def.world])); liquids(g, s, cx, cy);
  }
  g.restore();
  PROF("light and air");
  const Mood& m = *scene->mood;
  if (m.tint) { g.globalAlpha(m.tintA); g.fillStyle(m.tint); g.fillRect(0, 0, W, H); g.globalAlpha(1); }
  if (def.sea && p.y > 9 * TS) seaLight(g, cx);
  scene->airDraw(g, cx, cy, t); scene->frontDraw(g, cx, cy);
  if (def.dark) darkness(g, s, cx, cy);
  if (def.storm) {
    g.strokeStyle("rgba(210,225,255,0.32)"); g.lineWidth(2); g.beginPath();
    for (int i = 0; i < 90; i++) { const double x = std::fmod(std::fmod(U::hash(i, 8) * 1500 - t * 500 - cx * 0.6, 1500) + 1500, 1500) - 100, y = std::fmod(U::hash(i, 9) * 900 + t * 1300, 900) - 80; g.moveTo(x, y); g.lineTo(x - 14, y + 34); }
    g.stroke();
    if (bolts > 0) { g.fillStyle(rgba(235, 230, 255, (float)(std::fabs(std::sin(bolts * 26)) * bolts * 0.7))); g.fillRect(0, 0, W, H); }
  }
  if (s.flash > 0) { g.fillStyle(rgba(255, 255, 255, (float)std::min(0.85, s.flash * 1.6))); g.fillRect(0, 0, W, H); }
  if (pulse > 0) { const float a = (float)(pulse * 2.4); g.strokeStyle(def.flipJump ? (s.sw ? rgba(90, 170, 255, a) : rgba(255, 100, 100, a)) : rgba(255, 130, 230, a)); g.lineWidth(26); g.strokeRect(0, 0, W, H); }
  if (s.freeze > 0) { g.fillStyle("rgba(120,190,255,0.14)"); g.fillRect(0, 0, W, H); }
}
void render(Canvas& g, double alpha) {
  State& s = *C::s;
  struct Old { double *x, *y, ox, oy; };
  static std::vector<Old> old;
  old.clear();
  const double t0 = t, st0 = s.t;
  if (alpha < 1) {
    movers(s, [&](double& x, double& y, double& _x, double& _y) {
      if (undef(_x)) return;
      const double dx = x - _x, dy = y - _y;
      if ((!dx && !dy) || std::fabs(dx) > 110 || std::fabs(dy) > 110) return;
      old.push_back({&x, &y, x, y}); x = _x + dx * alpha; y = _y + dy * alpha;
    });
    const double back = (1 - alpha) / 60;
    t -= back; s.t -= back;
  }
  picture(g);
  for (auto& o : old) { *o.x = o.ox; *o.y = o.oy; }
  t = t0; s.t = st0; fresh = false;
}
} }  // namespace DH::G
