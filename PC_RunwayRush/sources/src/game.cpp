// RUNWAY RUSH (native): a comic airport time-management game. Planes circle above the airport; click a plane,
// then where it should go: the runway to land, a gate for the passengers, the fuel station, the repair hangar and
// finally the runway again to take off. Twelve days at three airports. (counterpart of js/game.js)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace I = Input;

namespace RR {
const char* OUT = "#1e1430";
using U::TAU;

/* ---------- airports, days, planes ---------- */
struct Airport { const char* name; const char* sub; int bg; const char* song; };
static const Airport AIRPORTS[3] = {
  {"Meadow Field", "Every great controller starts here", 0, "meadow"},
  {"Sunny Sands", "Hot runways, cool passengers", 1, "desert"},
  {"Snowpeak Airport", "Busy skies above the mountains", 2, "snow"},
};
// gates, fuel station, repair hangar, runways, seconds between arrivals, plane mix, chance of fuel / repair
struct Day { int ap, gates, fuel, repair, rw; float every[2]; std::vector<std::pair<std::string, float>> types; float fuelP, repP; long long goal = 0, expert = 0; };
static std::vector<Day> DAYS = {
  {0, 2, 0, 0, 1, {8.5f, 11}, {{"prop", 3}, {"jet", 1}}, 0, 0},
  {0, 2, 1, 0, 1, {8, 10.5f}, {{"prop", 2}, {"jet", 2}}, 0.4f, 0},
  {0, 3, 1, 0, 1, {7.2f, 9.5f}, {{"prop", 2}, {"jet", 2}, {"cargo", 1}}, 0.45f, 0},
  {0, 3, 1, 0, 1, {6.6f, 9}, {{"prop", 2}, {"jet", 2}, {"cargo", 1}}, 0.5f, 0},
  {1, 3, 1, 1, 1, {6.8f, 9}, {{"prop", 1}, {"jet", 2}, {"cargo", 1}, {"jumbo", 1}}, 0.45f, 0.3f},
  {1, 3, 1, 1, 1, {6.3f, 8.5f}, {{"prop", 1}, {"jet", 2}, {"cargo", 1}, {"jumbo", 1}}, 0.5f, 0.35f},
  {1, 4, 1, 1, 1, {5.8f, 8}, {{"prop", 1}, {"jet", 2}, {"cargo", 2}, {"jumbo", 1}}, 0.5f, 0.35f},
  {1, 4, 1, 1, 2, {5.2f, 7.4f}, {{"prop", 1}, {"jet", 2}, {"cargo", 2}, {"jumbo", 2}}, 0.55f, 0.4f},
  {2, 4, 1, 1, 2, {5, 7}, {{"prop", 1}, {"jet", 2}, {"cargo", 2}, {"jumbo", 2}}, 0.55f, 0.4f},
  {2, 4, 1, 1, 2, {4.7f, 6.6f}, {{"prop", 1}, {"jet", 2}, {"cargo", 2}, {"jumbo", 2}}, 0.6f, 0.45f},
  {2, 4, 1, 1, 2, {4.4f, 6.2f}, {{"prop", 1}, {"jet", 2}, {"cargo", 2}, {"jumbo", 3}}, 0.6f, 0.45f},
  {2, 4, 1, 1, 2, {4.1f, 5.8f}, {{"prop", 1}, {"jet", 2}, {"cargo", 2}, {"jumbo", 3}}, 0.65f, 0.5f},
};
static const float DAY_LEN = 150;
struct Type { const char* name; float pax; int pts; };
static const Type& TYPE(const std::string& k) {
  static const Type prop{"Hopper", 3.5f, 20}, jet{"Jetty", 5, 40}, cargo{"Chunky", 6.5f, 50}, jumbo{"Jumbo", 8, 70};
  return k == "prop" ? prop : k == "cargo" ? cargo : k == "jumbo" ? jumbo : jet;
}
static const char* COLORS[4] = {"#ff4a4a", "#3a8cff", "#3ad050", "#ffcf2a"};
struct Upgrade { const char* id; const char* name; const char* desc; };
static const Upgrade UPGRADES[5] = {
  {"gate", "SPEEDY BOARDING", "Passengers get on and off faster at the gates."},
  {"fuel", "TURBO PUMPS", "The fuel station fills the tanks faster."},
  {"repair", "PRO MECHANICS", "Repairs in the hangar are done sooner."},
  {"taxi", "TOW TRACTORS", "Planes roll faster on the taxiways."},
  {"lounge", "COMFY LOUNGE", "Waiting planes stay happy longer."},
};
static const int COST[3] = {150, 300, 500};
int& Upgrades::at(const std::string& id) { return id == "gate" ? gate : id == "fuel" ? fuel : id == "repair" ? repair : id == "taxi" ? taxi : lounge; }

bool cheat = false;
std::unique_ptr<Run> run;

// JS Math.round
static long long jround(double v) { return (long long)std::floor(v + 0.5); }
static std::string upper(std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }

/* ---------- layout ---------- */
static const float TAXI_Y = 500, STAND_Y = 432, BUILD_Y = 394, ENTRY_X = 96, EXIT_X = 1060, TOUCH_X = 380;
static const float SLOTS[5][2] = {{250, 196}, {450, 226}, {650, 196}, {850, 226}, {1050, 196}};
struct Plane;
using PlaneP = std::shared_ptr<Plane>;
// a station (gate, fuel, repair) or a runway
struct Target {
  bool rw = false; std::string kind; int col = 0; float x = 0; int num = 0;
  PlaneP plane, res;
  int i = 0; float cy = 0, h = 0, gy = 0;
  std::vector<PlaneP> q;
};
struct Layout { const Day* D; const Airport* AP; std::vector<Target> stations, runways; };
static const Day* D = nullptr;
static const Airport* AP = nullptr;
static std::vector<Target> stations, runways;
// positions of the stations and runways of a day (fresh objects, no side effects)
static Layout layoutOf(int day) {
  Layout L;
  L.D = &DAYS[day]; L.AP = &AIRPORTS[L.D->ap];
  std::vector<Target> kinds;
  auto mk = [](const char* k, int col = 0) { Target t; t.kind = k; t.col = col; return t; };
  if (L.D->repair) kinds.push_back(mk("repair"));
  for (int g = 0; g < L.D->gates; g++) kinds.push_back(mk("gate", g));
  if (L.D->fuel) kinds.push_back(mk("fuel"));
  int n = (int)kinds.size();
  float span = std::min(180.f * (n - 1), 900.f), x0 = 640 - span / 2;
  for (int i = 0; i < n; i++) { Target& k = kinds[i]; k.x = n > 1 ? x0 + (span * i) / (n - 1) : 640; k.num = k.kind == "gate" ? k.col + 1 : 0; }
  L.stations = kinds;
  if (L.D->rw == 1) { Target r; r.cy = 630; r.h = 64; L.runways.push_back(r); }
  else { Target a, b; a.cy = 598; a.h = 54; b.cy = 672; b.h = 54; L.runways = {a, b}; }
  for (int i = 0; i < (int)L.runways.size(); i++) { Target& r = L.runways[i]; r.rw = true; r.kind = "runway"; r.i = i; r.gy = r.cy + 10; }
  return L;
}
// the live layout of the day being played (only set when a day starts)
static void layout(int day) { Layout L = layoutOf(day); D = L.D; AP = L.AP; stations = std::move(L.stations); runways = std::move(L.runways); }

/* ---------- sprites ---------- */
static bool spr(Canvas& c, const std::string& key, float x, float y, float s = 1, bool flip = false) {
  if (!Gfx::hasFrame(key)) return false;
  c.save(); c.translate(x, y); c.scale(flip ? -s : s, s);
  Gfx::spr(c, key);
  c.restore();
  return true;
}
static void icon(Canvas& c, const std::string& key, float x, float y, float size) { spr(c, key, x, y, size / 48); }
static const float* F(const std::string& key) { static const float zero[4] = {0, 0, 1, 1}; const float* r = Gfx::rect(key); return r ? r : zero; }

/* ---------- scenery (static layer per day) ---------- */
// one picture per day at the resolution of the screen (sceneK: pixels per logical pixel); only the two used last are kept
static Img scenes[12];
static double sceneK[12];
static int sceneUse[12], sceneClock = 0;
static void rr(Canvas& g, float x, float y, float w, float h, float r) { g.beginPath(); g.roundRect(x, y, w, h, r); }
static void buildScene(int day, double k) {
  Layout L = layoutOf(day);
  Img& im = scenes[day];
  im.img.create((int)std::lround(W * k), (int)std::lround(H * k), BL_FORMAT_PRGB32);
  im.w = W; im.h = H; im.dropScaled();
  sceneK[day] = k;
  Canvas g;
  g.begin(im.img, k);
  g.smoothing(true);
  const Img& bg = Gfx::bg(L.AP->bg);
  if (bg.ok()) g.drawImage(bg, 0, 0, W, H); else { static const char* C[3] = {"#7cc850", "#e0a060", "#e8f0f8"}; g.fillStyle(C[L.AP->bg]); g.fillRect(0, 0, W, H); }
  // asphalt: all outlines first, then all fills, so the joints merge
  struct Sh { float x, y, w, h, r; };
  std::vector<Sh> shapes;
  shapes.push_back({40, TAXI_Y - 17, W - 80, 34, 17});
  const Target &rb = L.runways.back();
  shapes.push_back({ENTRY_X - 17, TAXI_Y, 34, rb.cy - TAXI_Y, 6});
  shapes.push_back({EXIT_X - 17, TAXI_Y, 34, rb.cy - TAXI_Y, 6});
  for (auto& s : L.stations) { shapes.push_back({s.x - 82, STAND_Y - 46, 164, 70, 14}); shapes.push_back({s.x - 15, STAND_Y + 10, 30, TAXI_Y - STAND_Y - 10, 4}); }
  for (auto& r : L.runways) shapes.push_back({-30, r.cy - r.h / 2, W + 60, r.h, 10});
  g.fillStyle(OUT); for (auto& s : shapes) { rr(g, s.x - 4, s.y - 4, s.w + 8, s.h + 8, s.r + 4); g.fill(); }
  for (auto& s : shapes) {
    bool isRw = s.h == L.runways[0].h && s.w > W;
    g.fillStyle(isRw ? "#474c57" : s.w == 164 ? "#8d939e" : "#5c626e"); rr(g, s.x, s.y, s.w, s.h, s.r); g.fill();
  }
  // markings
  g.strokeStyle("#ffd23a"); g.lineWidth(3);
  g.beginPath(); g.moveTo(56, TAXI_Y); g.lineTo(W - 56, TAXI_Y); g.stroke();
  for (float x : {ENTRY_X, EXIT_X}) { g.beginPath(); g.moveTo(x, TAXI_Y); g.lineTo(x, rb.cy); g.stroke(); }
  for (auto& s : L.stations) { g.beginPath(); g.moveTo(s.x, STAND_Y); g.lineTo(s.x, TAXI_Y); g.stroke(); }
  for (auto& r : L.runways) {
    float top = r.cy - r.h / 2, bot = r.cy + r.h / 2;
    g.fillStyle("rgba(255,255,255,0.9)"); g.fillRect(0, top + 5, W, 3); g.fillRect(0, bot - 8, W, 3);
    for (float x = 230; x < W - 120; x += 70) g.fillRect(x, r.cy - 2, 36, 4);
    for (int k = 0; k < 6; k++) { float y = top + 12 + k * ((r.h - 24) / 5.5f); g.fillRect(140, y, 46, 4); g.fillRect(W - 186, y, 46, 4); }
    g.fillStyle("rgba(255,255,255,0.12)"); g.fillRect(0, top + 9, W, 2);
  }
  // a little shading on the stands
  for (auto& s : L.stations) { g.fillStyle("rgba(0,0,0,0.1)"); g.beginPath(); g.ellipse(s.x, STAND_Y + 2, 62, 10, 0, 0, TAU); g.fill(); }
  // buildings
  spr(g, "deco", 76, BUILD_Y + 18, 0.85f, true);  // mirrored: the windsock points left, planes land and take off to the right, into the wind
  spr(g, "tower", 1222, BUILD_Y + 10);
  for (auto& s : L.stations) spr(g, s.kind == "gate" ? "gate" : s.kind == "fuel" ? "fuel" : "hangar", s.x, BUILD_Y, s.kind == "gate" ? 0.95f : 0.88f);
  g.end();
}
static const Img& scene(double k) {
  int d = run ? run->day : 0;
  if (!scenes[d].ok() || sceneK[d] != k) {
    buildScene(d, k);
    int other = -1;
    for (int i = 0; i < 12; i++) if (i != d && scenes[i].ok() && (other < 0 || sceneUse[i] > sceneUse[other])) other = i;
    for (int i = 0; i < 12; i++) if (i != d && i != other) scenes[i] = Img();
  }
  sceneUse[d] = ++sceneClock;
  return scenes[d];
}
// menus and title: an airport with a few planes flying by
struct Flyer { std::string type; int col; float x, y, sp, dir; };
static std::vector<Flyer> flyers;
static void drawBackdrop(Canvas& ctx, int ap, float t, const std::string& kind) {
  const Img& bg = Gfx::bg(ap);
  if (bg.ok()) ctx.drawImage(bg, 0, 0, W, H); else { ctx.fillStyle("#6ab0e8"); ctx.fillRect(0, 0, W, H); }
  for (auto& f : flyers) {
    f.x += f.sp * f.dir / 60; if (f.x > W + 150) f.x = -150; if (f.x < -150) f.x = W + 150;
    spr(ctx, "plane_" + f.type + "_" + std::to_string(f.col), f.x, f.y + std::sin(t * 2 + f.sp) * 6, 0.8f, f.dir < 0);
  }
  ctx.fillStyle(kind == "menu" ? "rgba(10,30,70,0.45)" : "rgba(10,30,70,0.2)"); ctx.fillRect(0, 0, W, H);
}
void logo(Canvas& ctx, float t, float y) {
  float s = 1 + std::sin(t * 2) * 0.02f;
  ctx.save(); ctx.translate(W / 2, y); ctx.scale(s, s); ctx.rotate(std::sin(t * 1.3f) * 0.015f);
  UI::txt(ctx, "RUNWAY RUSH", 0, 0, 110, "#ffd23a");
  ctx.restore();
  UI::txt(ctx, "LAND · BOARD · TAKE OFF!", W / 2, y + 80, 30, "#ffffff");
}
void back(Canvas& ctx, float t, const std::string& kind) { drawBackdrop(ctx, kind == "menu" ? 1 : 0, t, kind); }

/* ---------- game state ---------- */
struct Pt { float x, y, a = NAN, v = 0; bool touch = false; };
struct Plane {
  int id = 0; std::string type; int col = 0;
  float x = 0, y = 0, alt = 0, face = -1; int slot = 0;
  std::string state; std::vector<std::string> needs; int ni = 0; float mood = 5;
  std::deque<Pt> path; float spd = 0, t = 0, ph = 0, bump = 0;
  Target *order = nullptr, *landReq = nullptr, *toRw = nullptr, *landRw = nullptr, *station = nullptr, *dest = nullptr;
  bool atStand = false, scored = false, gone = false; float st = 0, sdur = 0;
};
struct Part { int k; float x, y, vx, vy, t, life; bool dark = false; };  // k: 0 spark, 1 smoke
struct Pop { float x, y; std::string text; std::string col; float t = 0, size = 24; };
static std::vector<PlaneP> planes;
static std::vector<Pop> pops;
static std::vector<Part> parts;
static PlaneP sel;
static float cursorX = W / 2, cursorY = H / 2, lastCmd = -9, nextArrival = 0;
static int combo = 0, nextId = 1;
static bool warned = false;
struct PlayState;
static PlayState* play = nullptr;
static void startDay(int n);

void newGame() {
  run = std::make_unique<Run>();
  run->cheated = cheat;
  startDay(0);
}
static void startDay(int n) {
  run->day = n; layout(n);
  planes.clear(); pops.clear(); parts.clear(); sel = nullptr; combo = 0; lastCmd = -9; nextArrival = 1.2f; warned = false;
  run->t = 0; run->dayScore = 0; run->dServed = 0; run->dMatches = 0; run->dLost = 0; run->dCombo = 0;
  Main::setState("intro");
}
static void addPoints(long long n, float x, float y, const char* col = "#ffffff", float size = 24) {
  if (cheat) run->cheated = true;
  run->dayScore += n;
  pops.push_back({x, y, n >= 0 ? "+" + std::to_string(n) : std::to_string(n), col, 0, size});
}
static void speak(const std::string& s, A::SayOpt o = {1.05f}) { A::say(s, o); }
static A::SayOpt forced() { A::SayOpt o; o.pitch = 1.05f; o.force = true; return o; }
static std::string pickType() {
  float tot = 0;
  for (auto& [k, w] : D->types) tot += w;
  float r = U::random() * tot;
  for (auto& [k, w] : D->types) { r -= w; if (r <= 0) return k; }
  return "jet";
}
static bool spawnPlane() {
  std::vector<int> fr;
  for (int i = 0; i < 5; i++) {
    bool used = false;
    for (auto& p : planes) if (p->slot == i && (p->state == "hold" || p->state == "arrive")) used = true;
    if (!used) fr.push_back(i);
  }
  if (fr.empty()) return false;
  int slot = U::pick(fr);
  std::string type = pickType();
  int col = U::randi(0, D->gates - 1);
  std::vector<std::string> needs{"land"};
  if (D->repair && U::random() < D->repP) needs.push_back("repair");
  needs.push_back("gate");
  if (D->fuel && U::random() < D->fuelP) needs.push_back("fuel");
  needs.push_back("takeoff");
  float sx = SLOTS[slot][0], sy = SLOTS[slot][1];
  auto p = std::make_shared<Plane>();
  p->id = nextId++; p->type = type; p->col = col; p->x = W + 140; p->y = sy - 30; p->alt = 300; p->face = -1; p->slot = slot;
  p->state = "arrive"; p->needs = needs; p->ni = 0; p->mood = 5; p->path = {Pt{sx, sy, 300, 260}}; p->spd = 260; p->t = 0; p->ph = U::random() * 6;
  planes.push_back(p);
  return true;
}
static std::string need(const Plane& p) { return p.ni < (int)p.needs.size() ? p.needs[p.ni] : ""; }
static std::string needKind(const std::string& nd) { return nd == "land" || nd == "takeoff" ? "runway" : nd == "gate" || nd == "fuel" || nd == "repair" ? nd : ""; }
// waiting for the player (hearts go down) – also while queuing for a runway or a busy station
static bool waiting(const Plane& p) { return p.state == "hold" || p.state == "onrunway" || p.state == "ready" || p.state == "queue" || p.state == "holdshort"; }
static bool busy(const Plane& p) { return p.state == "landing" || p.state == "taxi" || p.state == "service"; }
static float taxiSpeed() { return 165 * (1 + 0.15f * run->up.taxi); }

/* ---------- commands ----------
   Runways take any number of orders: planes land or take off one after the other (landing planes keep circling,
   departing planes wait at the holding point). Stations take one more plane, which waits on the taxiway in front
   until the stand is free. */
// the current need, or the next one while busy
static std::string cmdNeed(const Plane& p) { int i = busy(p) ? p.ni + 1 : p.ni; return i < (int)p.needs.size() ? p.needs[i] : ""; }
static bool validTarget(const PlaneP& pp, const Target* tg) {
  if (!pp || !tg) return false;
  const Plane& p = *pp;
  if (p.order || p.landReq || p.state == "takeoff" || p.state == "divert" || p.state == "arrive" || p.state == "holdshort" || p.state == "queue") return false;
  if (p.state == "taxi" && p.dest && (p.dest->rw || (p.dest->plane && p.dest->plane != pp))) return false;  // no pre-orders while the stand ahead is still taken (that could lock two planes)
  std::string nd = cmdNeed(p), kind = needKind(nd);
  if (kind.empty()) return false;
  if (tg->rw) return kind == "runway" && (nd == "land" ? p.state == "hold" : p.state != "landing");
  if (tg->kind != kind || p.state == "hold") return false;
  return !tg->res || tg->res == pp;
}
static void go(const PlaneP& p, Target* tg);
static bool command(const PlaneP& p, Target* tg) {
  if (!validTarget(p, tg)) { A::sfx("deny"); return false; }
  float now = run->t;
  combo = now - lastCmd < 1.6f ? std::min(5, combo + 1) : 1; lastCmd = now;
  run->dCombo = std::max(run->dCombo, combo);
  int hearts = (int)std::ceil(p->mood);
  long long pts = 10 * hearts + 15 * (combo - 1);
  addPoints(pts, p->x, p->y - 70, combo > 1 ? "#ffd23a" : "#ffffff");
  if (combo >= 2) {
    pops.push_back({p->x, p->y - 100, "COMBO ×" + std::to_string(combo), "#ff9a3a", 0, 30}); A::sfx("combo");
    if (combo == 4) speak("Super combo!");
  }
  if (!tg->rw) tg->res = p;
  if (busy(*p)) { p->order = tg; A::sfx("queue"); return true; }  // carried out as soon as the plane is free
  go(p, tg);
  A::sfx("order");
  return true;
}
// along the apron line to the taxiway, along it, then up or down to the target
static std::deque<Pt> route(const Plane& p, float tx, float ty = NAN) {
  std::deque<Pt> pts;
  float v = taxiSpeed();
  if (std::fabs(p.y - TAXI_Y) > 2) pts.push_back({p.x, TAXI_Y, NAN, v});
  pts.push_back({tx, TAXI_Y, NAN, v});
  if (!std::isnan(ty)) pts.push_back({tx, ty, NAN, v});
  return pts;
}
static void go(const PlaneP& p, Target* tg) {
  std::string nd = need(*p);
  if (nd == "land") {
    p->landReq = tg; tg->q.push_back(p);
    if (U::random() < 0.3f) speak(U::pick(std::vector<std::string>{"Cleared to land.", "Runway is yours.", "Welcome in!"}));
    return;
  }
  if (p->station) { p->station->plane = nullptr; p->station = nullptr; }
  p->state = "taxi"; p->dest = tg;
  if (nd == "takeoff") {
    // to the holding point before the runway (a queue along the taxiway)
    int k = 0;
    for (auto& o : planes) if (o != p && o->toRw && (o->state == "holdshort" || (o->state == "taxi" && o->dest && o->dest->rw))) k++;
    p->toRw = tg; tg->q.push_back(p); p->path = route(*p, ENTRY_X + 125.f * k);
  } else p->path = route(*p, tg->x);  // to the taxiway in front of the station
  A::sfx("taxi");
}
// the runway is free: let the next plane in its queue land or take off
static void runwayTick(Target& r) {
  if (r.plane) return;
  int i = -1;
  for (int k = 0; k < (int)r.q.size(); k++) { auto& p = r.q[k]; if ((p->state == "hold" && p->landReq == &r) || (p->state == "holdshort" && p->toRw == &r)) { i = k; break; } }
  if (i < 0) return;
  PlaneP p = r.q[i];
  r.q.erase(r.q.begin() + i);
  r.plane = p;
  if (p->state == "hold") {
    p->landReq = nullptr; p->state = "landing"; p->landRw = &r; p->spd = 420;
    p->path = {Pt{200, r.gy - 140, 140, 520}, Pt{TOUCH_X, r.gy, 0, 420, true}, Pt{820, r.gy, 0, 300}, Pt{EXIT_X, r.gy, 0, 130}};
    A::sfx("approach");
  } else {
    p->state = "takeoff"; p->spd = 60;
    p->path = {Pt{ENTRY_X, TAXI_Y, NAN, 200}, Pt{ENTRY_X, r.gy, NAN, 180}, Pt{640, r.gy, 0, 560}, Pt{1000, r.gy - 130, 130, 600}, Pt{W + 220, 110, 400, 640}};
    A::sfx("engine");
  }
}
static void claim(const PlaneP& p, Target* tg) { tg->res = nullptr; tg->plane = p; p->atStand = true; p->state = "taxi"; p->path = {Pt{tg->x, STAND_Y, NAN, taxiSpeed()}}; }
static void arrive(const PlaneP& p) {
  Target* tg = p->dest;
  if (tg->rw) { p->state = "holdshort"; return; }
  if (!p->atStand) {
    // in front of the station: move in if the stand is free, otherwise wait here
    if (tg->plane && tg->plane != p) {
      if (p->order) { if (!p->order->rw) p->order->res = nullptr; p->order = nullptr; }
      p->state = "queue"; return;
    }
    claim(p, tg); return;
  }
  p->atStand = false; p->dest = nullptr; p->station = tg; p->state = "service"; p->st = 0;
  const Upgrades& up = run->up;
  std::string nd = need(*p);
  p->sdur = nd == "gate" ? TYPE(p->type).pax * std::pow(0.86f, (float)up.gate) : nd == "fuel" ? 3.6f * std::pow(0.85f, (float)up.fuel) : 5 * std::pow(0.85f, (float)up.repair);
  if (nd == "gate" && tg->col == p->col) {
    addPoints(50, p->x, p->y - 120, "#80ff90", 28); pops.push_back({p->x, p->y - 150, "COLOUR MATCH!", COLORS[p->col], 0, 30});
    A::sfx("match"); run->dMatches++; if (U::random() < 0.4f) speak("Colour match!");
  }
}
static void finishService(Plane& p) {
  p.ni++; p.state = "ready"; p.mood = std::min(5.f, p.mood + 0.5f);
  A::sfx("done");
  for (int i = 0; i < 8; i++) parts.push_back({0, p.x, p.y - 60, U::rand(-90, 90), U::rand(-120, -20), 0, 0.6f});
}

/* ---------- update ---------- */
static bool moveAlong(Plane& p, float dt) {
  if (p.path.empty()) return true;
  Pt pt = p.path.front();
  p.spd += ((pt.v ? pt.v : p.spd) - p.spd) * std::min(1.f, dt * (p.state == "takeoff" ? 1.2f : 2.2f));
  float dx = pt.x - p.x, dy = pt.y - p.y, d = std::hypot(dx, dy), step = std::max(20.f, p.spd) * dt;
  if (!std::isnan(pt.a)) p.alt += (pt.a - p.alt) * std::min(1.f, step / std::max(1.f, d));
  if (std::fabs(dx) > 2) p.face = dx > 0 ? 1.f : -1.f;
  if (d <= step) {
    p.x = pt.x; p.y = pt.y; if (!std::isnan(pt.a)) p.alt = pt.a;
    p.path.pop_front();
    if (pt.touch) {
      A::sfx("touchdown"); p.bump = 0.25f;
      for (int i = 0; i < 8; i++) parts.push_back({1, p.x - p.face * 30, p.y, U::rand(-40, 0) * p.face, U::rand(-30, -5), 0, 0.8f});
    }
    return p.path.empty();
  }
  p.x += (dx / d) * step; p.y += (dy / d) * step;
  return false;
}
static void endDay();
static void update(float dt) {
  run->t += dt;
  // arrivals
  nextArrival -= dt;
  if (nextArrival <= 0 && run->t < DAY_LEN - 8) { if (spawnPlane()) nextArrival = U::rand(D->every[0], D->every[1]); else nextArrival = 1; }
  for (auto& r : runways) runwayTick(r);
  float decay = cheat ? 0 : 1 / (8.5f * (1 + 0.25f * run->up.lounge));
  for (size_t idx = 0; idx < planes.size(); idx++) {
    PlaneP pp = planes[idx];
    Plane& p = *pp;
    p.t += dt; p.bump = std::max(0.f, p.bump - dt);
    if (waiting(p)) {
      float before = p.mood;
      p.mood = std::max(0.f, p.mood - dt * decay * (p.landReq || p.state == "holdshort" || p.state == "queue" ? 0.6f : 1.f));
      if (before > 1.5f && p.mood <= 1.5f) A::sfx("grumpy");
    }
    if (p.state == "arrive") { if (moveAlong(p, dt)) p.state = "hold"; }
    else if (p.state == "hold") {
      float sx = SLOTS[p.slot][0], sy = SLOTS[p.slot][1];
      p.x = sx + std::sin(p.t * 0.7f + p.ph) * 26; p.y = sy + std::sin(p.t * 1.4f + p.ph) * 6; p.face = std::cos(p.t * 0.7f + p.ph) >= 0 ? 1.f : -1.f;
      if (p.mood <= 0) {
        if (p.landReq) { auto& q = p.landReq->q; q.erase(std::find(q.begin(), q.end(), pp)); p.landReq = nullptr; }
        p.state = "divert"; p.path = {Pt{p.x < W / 2 ? -220.f : W + 220, p.y - 60, 300, 300}}; p.spd = 120;
        addPoints(-150, p.x, p.y + 40, "#ff6a6a", 28); run->dLost++; A::sfx("divert");
        speak(U::pick(std::vector<std::string>{"We're flying somewhere else!", "That plane gave up waiting!", "Oh no, a plane diverted!"}), forced());
        if (sel == pp) sel = nullptr;
      }
    } else if (p.state == "landing") {
      if (moveAlong(p, dt)) { p.ni++; p.state = "onrunway"; if (p.order) { Target* o = p.order; p.order = nullptr; go(pp, o); } }
    } else if (p.state == "taxi") {
      bool done = moveAlong(p, dt);
      Target* lr = p.landRw;
      if (lr && p.y < lr->cy - lr->h / 2 - 8) { if (lr->plane == pp) lr->plane = nullptr; p.landRw = nullptr; }  // left the runway after landing
      if (done) arrive(pp);
    } else if (p.state == "queue") { if (!p.dest->plane) claim(pp, p.dest); }
    else if (p.state == "service") { p.st += dt; if (p.st >= p.sdur) finishService(p); }
    else if (p.state == "ready") { if (p.order) { Target* o = p.order; p.order = nullptr; go(pp, o); } }
    else if (p.state == "takeoff") {
      bool done = moveAlong(p, dt);
      if (p.toRw && p.alt > 25) { if (p.toRw->plane == pp) p.toRw->plane = nullptr; p.toRw = nullptr; }
      if (!p.scored && p.alt > 20) {
        p.scored = true;
        long long pts = 30 * (long long)std::ceil(p.mood) + TYPE(p.type).pts;
        addPoints(pts, p.x, p.y - 80, "#80ff90", 30); run->dServed++;
        if (U::random() < 0.25f) speak(U::pick(std::vector<std::string>{"Have a nice flight!", "Bye bye!", "Up, up and away!"}));
      }
      if (done) p.gone = true;
    } else if (p.state == "divert") { if (moveAlong(p, dt)) p.gone = true; }
    if (need(p) == "repair" && p.state != "service" && U::random() < dt * 6 && p.alt < 400)
      parts.push_back({1, p.x - p.face * 20, p.y - 40, U::rand(-15, 15), U::rand(-50, -25), 0, 1.1f, true});
  }
  if (sel && (sel->gone || sel->state == "takeoff" || sel->state == "divert")) sel = nullptr;
  planes.erase(std::remove_if(planes.begin(), planes.end(), [](const PlaneP& p) { return p->gone; }), planes.end());
  for (auto& p : parts) { p.t += dt; p.x += p.vx * dt; p.y += p.vy * dt; }
  parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.t >= p.life; }), parts.end());
  for (auto& p : pops) p.t += dt;
  pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Pop& p) { return p.t >= 1.3f; }), pops.end());
  // countdown and end of the day
  float left = DAY_LEN - run->t;
  if (left < 10 && std::floor(left + dt) != std::floor(left)) { A::sfx("tick"); if (!warned) { warned = true; speak("Ten seconds left!", forced()); } }
  if (left <= 0) endDay();
}

/* ---------- input: pointer (mouse, or keys / stick moving a pointer) ---------- */
static float planeScale(const Plane& p) { return 1 - 0.2f * std::min(1.f, p.alt / 300); }  // a little smaller high up in the sky
static PlaneP planeAt(float x, float y) {
  PlaneP best;
  for (auto& p : planes) {
    if (p->state == "takeoff" || p->state == "divert") continue;
    const float* f = F("plane_" + p->type + "_0");
    float s = planeScale(*p), hw = (f[2] * s) / 2, hh = f[3] * s;
    if (x > p->x - hw && x < p->x + hw && y > p->y - hh - 30 && y < p->y + 8) if (!best || p->y > best->y) best = p;
  }
  return best;
}
static Target* targetAt(float x, float y) {
  for (auto& s : stations) if (std::fabs(x - s.x) < 85 && y > 290 && y < STAND_Y + 30) return &s;
  for (auto& r : runways) if (y > r.cy - r.h / 2 - 6 && y < r.cy + r.h / 2 + 6) return &r;
  return nullptr;
}
static void click(float x, float y) {
  Target* tg = targetAt(x, y);
  if (sel && tg && validTarget(sel, tg)) { command(sel, tg); sel = nullptr; return; }
  PlaneP p = planeAt(x, y);
  if (!p && tg && !tg->rw && tg->plane) p = tg->plane;
  if (!p && tg && tg->rw && tg->plane && tg->plane->state == "onrunway") p = tg->plane;
  if (p && p != sel) { sel = p; A::sfx("select"); return; }
  if (sel && tg) { A::sfx("deny"); return; }
  sel = nullptr;
}
static void cycle(int dir) {
  std::vector<PlaneP> list;
  for (auto& p : planes) if (waiting(*p)) list.push_back(p);
  std::stable_sort(list.begin(), list.end(), [](const PlaneP& a, const PlaneP& b) { return a->mood < b->mood; });
  if (list.empty()) return;
  int n = (int)list.size(), i = -1;
  for (int k = 0; k < n; k++) if (list[k] == sel) i = k;
  PlaneP p = list[((i + dir) % n + n) % n];
  sel = p; cursorX = p->x; cursorY = p->y - 40; A::sfx("select");
}
static void input(float dt) {
  auto& m = I::mouse;
  if (I::lastDevice == "mouse") { cursorX = m.x; cursorY = m.y; if (m.clicked) click(m.x, m.y); if (m.rclicked) sel = nullptr; return; }
  float ax = 0, ay = 0;
  if (I::held("left")) ax -= 1;
  if (I::held("right")) ax += 1;
  if (I::held("up")) ay -= 1;
  if (I::held("down")) ay += 1;
  if (I::pad.connected) { ax += I::pad.axes[0]; ay += I::pad.axes[1]; }
  cursorX = U::clamp(cursorX + ax * 720 * dt, 0, W); cursorY = U::clamp(cursorY + ay * 720 * dt, 0, H);
  if (I::hit("confirm") || (I::pad.connected && I::pad.pressed.count(0))) click(cursorX, cursorY);
  if (I::pressed.count("Tab") || I::pad.pressed.count(5)) cycle(1);
  if (I::pad.pressed.count(4)) cycle(-1);
  if (I::pad.pressed.count(1)) sel = nullptr;
}

/* ---------- drawing ---------- */
static std::string rgbaS(int r, int g, int b, float a) { char s[48]; std::snprintf(s, sizeof s, "rgba(%d,%d,%d,%.4f)", r, g, b, a); return s; }
static void drawPlane(Canvas& ctx, const Plane& p, float t) {
  float s = planeScale(p);
  std::string key = "plane_" + p.type + "_" + std::to_string(p.col);
  const float* f = Gfx::rect(key);
  if (!f) return;
  bool air = p.alt > 1;
  // shadow on the ground while low
  if (p.alt < 200) {
    float k = 1 - p.alt / 200;
    ctx.fillStyle(rgbaS(0, 0, 0, 0.22f * k)); ctx.beginPath(); ctx.ellipse(p.x, p.y + p.alt * 0.35f + 2, f[2] * s * 0.42f * (0.6f + 0.4f * k), 8 * k + 2, 0, 0, TAU); ctx.fill();
  }
  ctx.save(); ctx.translate(p.x, p.y);
  if (p.state == "landing" || p.state == "takeoff" || p.state == "arrive" || p.state == "divert") {
    if (!p.path.empty()) { const Pt& pt = p.path.front(); ctx.rotate(U::clamp(std::atan2(pt.y - p.y, std::fabs(pt.x - p.x) + 1) * p.face, -0.3f, 0.3f) * (air ? 1 : 0)); }
  }
  if (p.state == "hold") ctx.rotate(std::sin(p.t * 1.4f + p.ph) * 0.05f);
  if (p.bump > 0) ctx.scale(1 + p.bump * 0.2f, 1 - p.bump * 0.25f);
  if (p.state == "service" && need(p) == "gate") ctx.translate(0, std::sin(t * 9) * 0.6f);
  if (sel.get() == &p) {
    ctx.strokeStyle(rgbaS(255, 220, 60, 0.7f + 0.3f * std::sin(t * 8))); ctx.lineWidth(5);
    ctx.beginPath(); ctx.ellipse(0, -f[3] * s * 0.45f, f[2] * s * 0.6f, f[3] * s * 0.66f, 0, 0, TAU); ctx.stroke();
  }
  spr(ctx, key, 0, 0, s, p.face < 0);
  if (p.type == "prop") {
    ctx.fillStyle("rgba(255,255,255,0.35)"); ctx.beginPath();
    ctx.ellipse(p.face * f[2] * s * 0.47f, -f[3] * s * 0.6f, 4, 26 * s * (0.7f + 0.3f * std::sin(t * 40)), 0, 0, TAU); ctx.fill();
  }
  ctx.restore();
}
static void drawBadge(Canvas& ctx, const Plane& p, float t) {
  if (p.state == "takeoff" || p.state == "divert") return;
  const float* f = F("plane_" + p.type + "_0");
  float s = planeScale(p), top = p.y - f[3] * s - 8;
  std::string nd = need(p);
  float bx = p.x, by = top - 22;
  // hearts
  float hs = 14, hx = bx - 2 * hs - 2;
  for (int i = 0; i < 5; i++) { ctx.globalAlpha(p.mood > i + 0.5f ? 1 : p.mood > i ? 0.6 : 0.2); icon(ctx, "heart", hx + i * (hs + 1), by - 30, hs); }
  ctx.globalAlpha(1);
  // what the plane needs next, in a bubble
  bool angry = p.mood < 1.5f && waiting(p);
  float r = 20, shake = angry ? std::sin(t * 30) * 2 : 0;
  ctx.fillStyle("#ffffff"); ctx.strokeStyle(OUT); ctx.lineWidth(3);
  ctx.beginPath(); ctx.arc(bx + shake, by, r, 0, TAU); ctx.fill(); ctx.stroke();
  if (nd == "gate") { ctx.strokeStyle(COLORS[p.col]); ctx.lineWidth(5); ctx.beginPath(); ctx.arc(bx + shake, by, r - 4, 0, TAU); ctx.stroke(); }
  if (p.state == "service") {
    ctx.strokeStyle("#3ad050"); ctx.lineWidth(5); ctx.beginPath(); ctx.arc(bx, by, r + 4, -U::PI / 2, -U::PI / 2 + TAU * std::min(1.f, p.st / p.sdur)); ctx.stroke();
  }
  std::string ik = nd == "land" ? "landing" : nd == "takeoff" ? "takeoff" : nd == "gate" ? "gatedoor" : nd == "fuel" ? "fuelcan" : nd == "repair" ? "wrench" : "";
  icon(ctx, ik, bx + shake, by, 28);
  if (p.order || p.landReq || p.state == "holdshort" || p.state == "queue") icon(ctx, "check", bx + r, by - r + 2, 18);
  if (angry) icon(ctx, "angry", bx - r - 8, by - 4, 22);
}
static void drawTargets(Canvas& ctx, float t) {
  // stations of the gate colours, and green outlines where the selected plane may go
  for (auto& s : stations) {
    if (s.kind != "gate") continue;
    ctx.fillStyle(COLORS[s.col]); ctx.strokeStyle(OUT); ctx.lineWidth(3); ctx.beginPath(); ctx.arc(s.x - 54, 300, 15, 0, TAU); ctx.fill(); ctx.stroke();
    UI::txt(ctx, std::to_string(s.num), s.x - 54, 302, 18, "#ffffff");
    ctx.fillStyle(COLORS[s.col]); ctx.globalAlpha(0.6); ctx.fillRect(s.x - 60, STAND_Y + 14, 120, 5); ctx.globalAlpha(1);
  }
  if (!sel) return;
  float a = 0.55f + 0.35f * std::sin(t * 7);
  ctx.strokeStyle(rgbaS(90, 255, 120, a)); ctx.lineWidth(5);
  for (auto& s : stations) if (validTarget(sel, &s)) { ctx.beginPath(); ctx.roundRect(s.x - 84, STAND_Y - 48, 168, 74, 16); ctx.stroke(); }
  for (auto& r : runways) if (validTarget(sel, &r)) { ctx.beginPath(); ctx.roundRect(4, r.cy - r.h / 2 - 3, W - 8, r.h + 6, 12); ctx.stroke(); }
}
static void drawHUD(Canvas& ctx, float t);
static void drawGame(Canvas& ctx, float t) {
  ctx.drawImage(scene(ctx.scale()), 0, 0);
  drawTargets(ctx, t);
  std::vector<PlaneP> ground, air;
  for (auto& p : planes) (p->alt <= 1 ? ground : air).push_back(p);
  std::stable_sort(ground.begin(), ground.end(), [](const PlaneP& a, const PlaneP& b) { return a->y < b->y; });
  std::stable_sort(air.begin(), air.end(), [](const PlaneP& a, const PlaneP& b) { return a->alt != b->alt ? a->alt > b->alt : a->y < b->y; });
  for (auto& p : ground) drawPlane(ctx, *p, t);
  for (auto& pt : parts) {
    float k = pt.t / pt.life;
    if (pt.k == 1) { ctx.fillStyle(pt.dark ? rgbaS(70, 70, 80, 0.5f * (1 - k)) : rgbaS(240, 240, 240, 0.6f * (1 - k))); ctx.beginPath(); ctx.arc(pt.x, pt.y, 6 + k * 14, 0, TAU); ctx.fill(); }
    else { ctx.fillStyle(rgbaS(255, 240, 120, 1 - k)); ctx.beginPath(); ctx.arc(pt.x, pt.y, 4 * (1 - k) + 1, 0, TAU); ctx.fill(); }
  }
  for (auto& p : air) drawPlane(ctx, *p, t);
  for (auto& p : planes) drawBadge(ctx, *p, t);
  for (auto& p : pops) {
    float k = p.t / 1.3f;
    ctx.save(); ctx.translate(p.x, p.y - k * 50); ctx.globalAlpha(k > 0.7f ? (1 - k) / 0.3f : 1); float s = k < 0.12f ? 0.5f + k * 4 : 1; ctx.scale(s, s);
    UI::txt(ctx, p.text, 0, 0, p.size, p.col.c_str()); ctx.restore();
  }
  drawHUD(ctx, t);
  if (I::lastDevice != "mouse") {
    Ptr::pointer(ctx, cursorX, cursorY);
  }
}
static void drawHUD(Canvas& ctx, float t) {
  float left = std::max(0.f, DAY_LEN - run->t);
  ctx.fillStyle("rgba(15,35,80,0.72)"); ctx.beginPath(); ctx.roundRect(8, 8, W - 16, 52, 16); ctx.fill();
  ctx.strokeStyle("rgba(170,220,255,0.7)"); ctx.lineWidth(2); ctx.stroke();
  UI::txt(ctx, "DAY " + std::to_string(run->day + 1), 24, 35, 28, "#ffd23a", Align::Left);
  UI::bodyText(ctx, AP->name, 124, 35, 18, "#e4f2ff", Align::Left);
  icon(ctx, "clock", 330, 33, 34);
  int mm = (int)std::floor(left / 60), ss = (int)std::floor(std::fmod(left, 60.f));
  char tb[16]; std::snprintf(tb, sizeof tb, "%d:%02d", mm, ss);
  UI::txt(ctx, tb, 354, 35, 28, left < 10 && (int)std::floor(t * 4) % 2 ? "#ff6a6a" : "#ffffff", Align::Left);
  // score towards the goal of the day
  float bx = 470, bw = 420, max = D->expert * 1.1f;
  long long sc = run->dayScore;
  auto fx = [&](double v) { return bx + bw * U::clamp((float)(v / max), 0, 1); };
  ctx.fillStyle("rgba(0,0,0,0.45)"); ctx.beginPath(); ctx.roundRect(bx, 22, bw, 26, 13); ctx.fill();
  if (sc >= D->goal) ctx.fillStyle(linear(bx, 0, bx + bw, 0).stop(0, "#3ad0ff").stop(1, "#80ff90")); else ctx.fillStyle("#3a9cff");
  ctx.beginPath(); ctx.roundRect(bx, 22, std::max(14.f, fx((double)sc) - bx), 26, 13); ctx.fill();
  ctx.strokeStyle(OUT); ctx.lineWidth(2); ctx.beginPath(); ctx.roundRect(bx, 22, bw, 26, 13); ctx.stroke();
  const std::pair<long long, int> marks[2] = {{D->goal, 1}, {D->expert, 2}};
  for (auto& [v, n] : marks) { float x = fx((double)v); ctx.fillStyle("#ffffff"); ctx.fillRect(x - 1.5f, 18, 3, 34); for (int k = 0; k < n; k++) icon(ctx, "star", x - (n - 1) * 8 + k * 16, 16, 18); }
  UI::txt(ctx, U::fmt((double)std::max(0LL, sc)), bx + 12, 36, 20, "#ffffff", Align::Left);
  // coins and tries
  icon(ctx, "coin", 930, 34, 30); UI::txt(ctx, U::fmt((double)run->coins), 950, 36, 24, "#ffd23a", Align::Left);
  for (int i = 0; i < run->tries; i++) spr(ctx, "plane_prop_0", 1210 - i * 52.f, 50, 0.4f);
  if (cheat) { ctx.fillStyle("#ffd040"); ctx.beginPath(); ctx.arc(W - 12, H - 12, 4, 0, TAU); ctx.fill(); UI::bodyText(ctx, "N: skip day", W - 26, H - 12, 15, "rgba(255,208,64,0.9)", Align::Right); }
}
static int stars(long long sc) { return sc >= D->expert ? 2 : sc >= D->goal ? 1 : 0; }

/* ---------- states ---------- */
static bool tapped() { return I::hit("confirm") || I::mouse.clicked || I::pad.pressed.count(0); }
struct Intro : State {
  float t = 0;
  void enter(const Arg&) override {
    t = 0; A::playSong(AP->song); Main::setCursor(false);
    int d = run->day;
    std::string n = std::to_string(d + 1);
    std::string line = d == 0 ? "Welcome to the tower! Let's land some planes."
                       : d % 4 == 0 ? "Day " + n + ". Welcome to " + AP->name + "!"
                                    : U::pick(std::vector<std::string>{"Day " + n + ". The skies are busy!", "Day " + n + ". Ready for take off?", "Day " + n + ". Let's go!"});
    Main::later(0.3f, [line] { speak(line, forced()); });
  }
  void input(float) override { if (t > 0.6f && tapped()) t = 99; }
  void update(float dt) override { t += dt; if (t > 3.2f) Main::setState("play"); }
  void draw(Canvas& ctx) override {
    ctx.drawImage(scene(ctx.scale()), 0, 0);
    float k = std::min(1.f, t * 3);
    const Day& d = DAYS[run->day];
    ctx.save(); ctx.translate(W / 2, H / 2 - 40); ctx.scale(k, k);
    UI::panel(ctx, -380, -150, 760, 300);
    UI::txt(ctx, "DAY " + std::to_string(run->day + 1), 0, -95, 70, "#ffd23a");
    UI::txt(ctx, upper(AP->name), 0, -22, 44, "#ffffff");
    UI::bodyText(ctx, AP->sub, 0, 30, 22, "#e4f2ff");
    icon(ctx, "star", -150, 90, 30); UI::bodyText(ctx, "Goal " + U::fmt((double)d.goal), -128, 90, 24, "#ffffff", Align::Left);
    icon(ctx, "star", 60, 90, 30); icon(ctx, "star", 82, 90, 30); UI::bodyText(ctx, "Expert " + U::fmt((double)d.expert), 104, 90, 24, "#ffffff", Align::Left);
    ctx.restore();
    const char* news = run->day == 1 ? "New: the fuel station! Some planes need fuel before they take off."
                       : run->day == 2 ? "A third gate opens today."
                       : run->day == 4 ? "New: the repair hangar! Smoking planes go there after landing."
                       : run->day == 6 ? "Four gates now – match the colours for a bonus!"
                       : run->day == 7 ? "A second runway opens!" : nullptr;
    if (news && t > 0.4f) UI::bodyText(ctx, news, W / 2, H - 120, 24, "#ffe070");
  }
};
struct PlayState : State {
  float t = 0, doneT = 0;
  bool paused = false, done = false, over = false;
  UI::Menu pauseMenu;
  PlayState();
  void enter(const Arg& a) override { if (a.resume) { paused = true; return; } paused = false; done = false; over = false; Main::setCursor(true); }
  void pause() { if (!paused && !done) { paused = true; pauseMenu.sel = 0; A::sfx("menuBack"); Main::setCursor(true); } }
  void input(float dt) override;
  void update(float dt) override;
  void draw(Canvas& ctx) override;
};
static void skipDay();
PlayState::PlayState() {
  auto fixed = [](const char* s) { return std::function<std::string()>([s] { return std::string(s); }); };
  pauseMenu.items = {
    // the browser version hides the pointer here; it stays visible, the mouse plays this game
    {fixed("RESUME"), [this] { paused = false; Main::setCursor(true); }, nullptr, nullptr},
    {fixed("SKIP DAY"), [this] { paused = false; skipDay(); }, nullptr, [] { return !cheat; }},
    {fixed("HOW TO PLAY"), [] { Arg a; a.back = "play"; Main::setState("controls", a); }, nullptr, nullptr},
    {fixed("OPTIONS"), [] { Arg a; a.back = "play"; Main::setState("options", a); }, nullptr, nullptr},
    {fixed("QUIT TO TITLE"), [this] { paused = false; Main::setState("title"); }, nullptr, nullptr}};
  pauseMenu.y = 300;
}
void PlayState::input(float dt) {
  if (paused) { if (I::hit("pause") && t > 0) { paused = false; return; } UI::menuInput(pauseMenu); return; }
  if (I::hit("pause")) { pause(); return; }
  if (cheat && I::pressed.count("KeyN")) skipDay();
  if (!done) RR::input(dt);
}
static bool frozen = false;  // test scenes: the picture stands still
void PlayState::update(float dt) {
  if (paused || frozen) return;
  t += dt;
  if (!done) RR::update(dt);
  else if ((doneT -= dt) <= 0 && Main::state == "play") Main::setState("dayover");
}
void PlayState::draw(Canvas& ctx) {
  drawGame(ctx, t);
  if (done) UI::txt(ctx, "TIME'S UP!", W / 2, H / 2 - 40, 90, "#ffd23a");
  if (paused) { ctx.fillStyle("rgba(10,25,60,0.65)"); ctx.fillRect(0, 0, W, H); UI::txt(ctx, "PAUSED", W / 2, 210, 80, "#ffd23a"); UI::menuDraw(ctx, pauseMenu, (float)Main::clock()); }
}
static void endDay() { if (play->done) return; play->done = true; play->doneT = 1.2f; A::stopMusic(); }
static void skipDay() { if (play->done) return; run->dayScore = std::max(run->dayScore, D->goal); run->t = DAY_LEN; endDay(); }

struct DayOver : State {
  float t = 0; int st = 0; bool pass = false; long long coins = 0;
  void enter(const Arg&) override {
    t = 0; long long sc = std::max(0LL, run->dayScore);
    st = stars(sc); pass = st > 0;
    coins = pass ? jround(sc / 10.0) + st * 50 : jround(sc / 20.0);
    run->coins += coins; run->served += run->dServed; run->matches += run->dMatches;
    if (!run->cheated) run->score += sc + (st == 2 ? 1000 : 0);
    if (!pass) run->tries--;
    A::playSong(pass ? "clear" : "shop"); Main::setCursor(true);
    if (pass) { A::sfx("star"); speak(st == 2 ? "Expert controller! Amazing day!" : U::pick(std::vector<std::string>{"Great day at the airport!", "Day complete! Well done!"}), forced()); }
    else { A::sfx("fail"); speak(run->tries > 0 ? "We missed the goal. Let's try that day again!" : "Oh no. The airport is closed.", forced()); }
  }
  void input(float) override { if (t > 1.2f && tapped()) next(); }
  void next() {
    if (!pass && run->tries <= 0) { Main::setState("gameover"); return; }
    if (!pass) { startDay(run->day); return; }
    if (run->day + 1 >= (int)DAYS.size()) { run->won = true; Main::setState("ending"); return; }
    Main::setState("shop");
  }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    ctx.drawImage(scene(ctx.scale()), 0, 0); ctx.fillStyle("rgba(10,25,60,0.45)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, pass ? "DAY COMPLETE!" : "GOAL MISSED!", W / 2, 96, 76, pass ? "#ffd23a" : "#ff7a6a");
    for (int i = 0; i < 2; i++) {
      bool on = i < st; float k = U::clamp((t - 0.4f - i * 0.35f) * 4, 0, 1);
      ctx.globalAlpha(on ? 1 : 0.25); icon(ctx, "star", W / 2 - 40 + i * 80, 176, 60 * (on ? 0.6f + 0.4f * k : 1));
    }
    ctx.globalAlpha(1);
    UI::panel(ctx, W / 2 - 340, 220, 680, 360);
    const std::pair<std::string, std::string> rows[6] = {
      {"Planes served", std::to_string(run->dServed)}, {"Colour matches", std::to_string(run->dMatches)}, {"Best combo", "×" + std::to_string(run->dCombo)},
      {"Planes diverted", std::to_string(run->dLost)}, {"Day score", cheat || run->cheated ? "no points" : U::fmt((double)std::max(0LL, run->dayScore))}, {"Coins earned", U::fmt((double)coins)}};
    for (int i = 0; i < 6; i++)
      if (t > 0.3f + i * 0.25f) {
        UI::bodyText(ctx, rows[i].first, W / 2 - 290, 262 + i * 52.f, 28, "#e4f2ff", Align::Left);
        UI::txt(ctx, rows[i].second, W / 2 + 290, 262 + i * 52.f, 32, i >= 4 ? "#ffd23a" : "#ffffff", Align::Right);
      }
    if (!pass) UI::bodyText(ctx, run->tries > 0 ? "Goal: " + U::fmt((double)D->goal) + " · " + std::to_string(run->tries) + (run->tries == 1 ? " try" : " tries") + " left" : "No tries left", W / 2, 612, 24, "#ffe070");
    if (t > 1.2f) UI::bodyText(ctx, "Click or press a button", W / 2, 680, 22, "#e4f2ff");
  }
};
static std::string stars3(int lv) { std::string s; for (int i = 0; i < 3; i++) s += i < lv ? "★" : "☆"; return s; }
struct Shop : State {
  float t = 0;
  UI::Menu menu;
  Shop() {
    for (int i = 0; i < 5; i++) {
      const Upgrade* u = &UPGRADES[i];
      menu.items.push_back({[u] { int lv = run->up.at(u->id); return std::string(u->name) + "  " + stars3(lv) + "  " + (lv < 3 ? std::to_string(COST[lv]) : "MAX"); },
                            [this, u] { buy(*u); }, nullptr, nullptr});
    }
    menu.items.push_back({[] { return std::string("NEXT DAY"); }, [] { startDay(run->day + 1); }, nullptr, nullptr});
    menu.y = 220; menu.w = 640; menu.h = 50; menu.gap = 10;
  }
  int nextAp() const { return AIRPORTS[DAYS[std::min((int)DAYS.size() - 1, run->day + 1)].ap].bg; }
  void enter(const Arg&) override { t = 0; menu.sel = 5; A::playSong("shop"); Main::setCursor(true); }
  void buy(const Upgrade& u) {
    int& lv = run->up.at(u.id);
    if (lv >= 3 || run->coins < COST[lv]) { A::sfx("deny"); return; }
    run->coins -= COST[lv]; lv++; A::sfx("buy");
    speak(U::pick(std::vector<std::string>{"Upgrade installed!", "Nice purchase!", "That will help!"}));
  }
  void input(float) override { if (I::hit("back")) { A::sfx("menuBack"); startDay(run->day + 1); return; } UI::menuInput(menu); }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    drawBackdrop(ctx, nextAp(), t, "menu");
    UI::txt(ctx, "AIRPORT SHOP", W / 2, 90, 64, "#ffd23a");
    icon(ctx, "coin", W / 2 - 60, 160, 40); UI::txt(ctx, U::fmt((double)run->coins), W / 2 - 34, 162, 36, "#ffd23a", Align::Left);
    UI::menuDraw(ctx, menu, t);
    const Upgrade* it = menu.sel < 5 ? &UPGRADES[menu.sel] : nullptr;
    const Airport& na = AIRPORTS[DAYS[std::min((int)DAYS.size() - 1, run->day + 1)].ap];
    UI::bodyText(ctx, it ? it->desc : "Up next: day " + std::to_string(run->day + 2) + " at " + na.name + ".", W / 2, 600, 24, "#e4f2ff");
    UI::bodyText(ctx, "Enter buys · Esc starts the next day", W / 2, 680, 20, "#e4f2ff");
  }
};
struct GameOver : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); A::playSong("shop"); }
  void input(float) override { if (t > 1.5f && tapped()) UI::finishRun(); }
  void update(float dt) override { t += dt; if (t > 9) UI::finishRun(); }
  void draw(Canvas& ctx) override {
    ctx.drawImage(scene(ctx.scale()), 0, 0); ctx.fillStyle("rgba(10,20,50,0.55)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, "AIRPORT CLOSED", W / 2, 220, 90, "#ff7a6a");
    UI::txt(ctx, "SCORE " + U::fmt((double)run->score), W / 2, 330, 48, "#ffffff");
    UI::bodyText(ctx, std::to_string(run->served) + " planes served · " + std::to_string(run->matches) + " colour matches · reached day " + std::to_string(run->day + 1), W / 2, 392, 26, "#e4f2ff");
    spr(ctx, "plane_jet_0", W / 2, 560 + std::sin(t * 2) * 8, 1.4f);
    icon(ctx, "angry", W / 2 + 90, 440, 50);
  }
};
struct Ending : State {
  float t = 0;
  void enter(const Arg&) override {
    t = 0; A::playSong("title"); speak("Congratulations! You are the best air traffic controller in the world!", forced());
    if (!run->cheated) run->score += 25000;
    Main::setCursor(true);
  }
  void input(float) override { if (t > 2 && tapped()) UI::finishRun(); }
  void update(float dt) override { t += dt; if (t > 25) UI::finishRun(); }
  void draw(Canvas& ctx) override {
    drawBackdrop(ctx, 0, t, "title");
    UI::txt(ctx, "SUPER CONTROLLER!", W / 2, 140, 84, "#ffd23a");
    static const char* T[4] = {"prop", "jet", "cargo", "jumbo"};
    for (int i = 0; i < 4; i++) spr(ctx, std::string("plane_") + T[i] + "_" + std::to_string(i), 250 + i * 260.f, 380 - std::fabs(std::sin(t * 3 + i)) * 40, 1.1f);
    UI::txt(ctx, "FINAL SCORE " + U::fmt((double)run->score), W / 2, 540, 48, "#ffffff");
    UI::bodyText(ctx, "All twelve days at three airports done. +25,000 bonus", W / 2, 596, 26, "#e4f2ff");
    if (t > 2) UI::bodyText(ctx, "Click or press a button", W / 2, 670, 22, "#e4f2ff");
  }
};

std::string stageLabel() { return run->won ? "ALL" : std::to_string(run->day + 1); }
void onCheat(bool on) { if (on && run) run->cheated = true; }
void pausePlay() { if (play && Main::state == "play") play->pause(); }
bool paused() {
  if (Main::state == "play") return play && play->paused;
  return (Main::state == "options" || Main::state == "controls") && UI::fromPlay();
}
bool playing() { return play && Main::state == "play" && !play->paused; }

void initGame() {
  for (auto& d : DAYS) { static int i = 0; static const long long G[12] = {3000, 3500, 4000, 4500, 5000, 5500, 6000, 7000, 7500, 8000, 8500, 9000}; d.goal = G[i++]; d.expert = jround(d.goal * 1.4 / 100) * 100; }
  static const char* FT[5] = {"prop", "jet", "jumbo", "cargo", "jet"};
  for (int i = 0; i < 5; i++) flyers.push_back({FT[i], i % 4, U::random() * W, 90.f + i * 70, 60.f + i * 18, i % 2 ? -1.f : 1.f});
  play = new PlayState();
  registerState("intro", new Intro());
  registerState("play", play);
  registerState("dayover", new DayOver());
  registerState("shop", new Shop());
  registerState("gameover", new GameOver());
  registerState("ending", new Ending());
}

/* ---------- test hooks ---------- */
namespace Test {
bool god = false;
void day(int n) { if (!run) newGame(); startDay(n); }
void money(long long c) { if (run) run->coins = c; }
void upgrades(const int lv[5]) { if (run) for (int k = 0; k < 5; k++) run->up.at(UPGRADES[k].id) = lv[k]; }
void stats(long long score, int served, int matches) { if (run) { run->score = score; run->served = served; run->matches = matches; } }
// the same still scene as /tmp/rr/scene.js builds in the browser: day 8 with planes in every state
void scene() {
  newGame(); startDay(7); Main::setState("play"); frozen = true; play->t = 0;
  run->t = 63; run->dayScore = 4321; run->coins = 250; run->tries = 2;
  planes.clear();
  auto mk = [](const char* type, int col, float x, float y, float alt, const char* state, std::vector<std::string> needs, int ni, float mood, float face) {
    auto p = std::make_shared<Plane>();
    p->id = (int)planes.size() + 1; p->type = type; p->col = col; p->x = x; p->y = y; p->alt = alt; p->state = state; p->needs = needs; p->ni = ni; p->mood = mood; p->face = face;
    planes.push_back(p);
    return p;
  };
  auto& st = stations; auto& rw = runways;
  mk("prop", 0, 250, 196, 300, "hold", {"land", "gate", "takeoff"}, 0, 5, 1);
  auto j = mk("jumbo", 2, 850, 226, 300, "hold", {"land", "repair", "gate", "takeoff"}, 0, 1.2f, -1); j->slot = 3;
  auto b = mk("jet", 1, st[2].x, 432, 0, "service", {"land", "gate", "fuel", "takeoff"}, 1, 3.2f, 1); b->st = 2; b->sdur = 5; st[2].plane = b; b->station = &st[2];
  auto h = mk("jet", 2, st[5].x, 432, 0, "service", {"land", "gate", "fuel", "takeoff"}, 2, 4.6f, -1); h->st = 1; h->sdur = 3.6f; st[5].plane = h; h->station = &st[5];
  auto i = mk("prop", 3, st[4].x, 432, 0, "ready", {"land", "gate", "takeoff"}, 2, 4.4f, 1); i->order = &rw[1]; st[4].plane = i; i->station = &st[4];
  auto c = mk("cargo", 2, 700, 500, 0, "taxi", {"land", "repair", "gate", "takeoff"}, 1, 4, -1); c->dest = &st[0]; c->path = {Pt{st[0].x, 500, NAN, 165}};
  auto d = mk("jumbo", 3, 600, rw[0].gy, 0, "onrunway", {"land", "gate", "takeoff"}, 1, 1.2f, 1); rw[0].plane = d;
  auto e = mk("jet", 0, 300, rw[1].gy - 30, 60, "landing", {"land", "gate", "takeoff"}, 0, 5, 1); e->landRw = &rw[1]; e->path = {Pt{380, rw[1].gy, 0, 420}};
  auto g = mk("cargo", 1, 900, rw[0].gy - 70, 70, "takeoff", {"land", "gate", "takeoff"}, 2, 5, 1); g->path = {Pt{1000, rw[0].gy - 130, 130, 600}};
}
void dump() {
  auto tn = [](const Target* t) -> std::string { if (!t) return "-"; return t->rw ? "rw" + std::to_string(t->i) : t->kind + std::to_string(t->col); };
  auto pid = [](const PlaneP& p) { return p ? std::to_string(p->id) : std::string("-"); };
  for (auto& p : planes)
    std::printf("  plane %d %s col%d %s need %s mood %.1f at %.0f,%.0f alt %.0f dest %s station %s order %s landReq %s toRw %s landRw %s path %d\n", p->id, p->type.c_str(), p->col, p->state.c_str(), need(*p).c_str(), p->mood, p->x, p->y, p->alt,
                tn(p->dest).c_str(), tn(p->station).c_str(), tn(p->order).c_str(), tn(p->landReq).c_str(), tn(p->toRw).c_str(), tn(p->landRw).c_str(), (int)p->path.size());
  for (auto& s : stations) std::printf("  station %s plane %s res %s\n", tn(&s).c_str(), pid(s.plane).c_str(), pid(s.res).c_str());
  for (auto& r : runways) { std::printf("  runway %d plane %s q", r.i, pid(r.plane).c_str()); for (auto& p : r.q) std::printf(" %d", p->id); std::printf("\n"); }
}
std::string info() {
  if (!run) return "";
  char b[300];
  std::snprintf(b, sizeof b, "day %d, t %.0f, day score %lld, score %lld, tries %d, coins %lld, planes %d, served %d, lost %d, sel %s %s", run->day + 1, run->t, run->dayScore, run->score, run->tries, run->coins,
                (int)planes.size(), run->dServed, run->dLost, sel ? sel->state.c_str() : "-", planes.empty() ? "" : planes[0]->state.c_str());
  return b;
}
// a simple autopilot for test runs: give every plane the next command it can take, the least happy first,
// a colour-matching gate when there is one; it clicks like a player (select, then target)
static float autoT = 0;
static float waitT = 0;
void autopilot(float dt) {
  // between the days: continue after a moment, buy what the coins allow in the shop
  if (Main::state == "dayover" || Main::state == "shop") {
    if ((waitT += dt) < 2) return;
    waitT = 0;
    if (Main::state == "dayover") { I::mouse.clicked = true; return; }
    for (int k = 0; k < 5; k++) { int lv = run->up.at(UPGRADES[k].id); if (lv < 3 && run->coins >= COST[lv]) { static_cast<Shop*>(Main::get("shop"))->buy(UPGRADES[k]); return; } }
    I::pressed.insert("Escape");
    return;
  }
  waitT = 0;
  if (!run || Main::state != "play" || play->paused || play->done) return;
  if ((autoT -= dt) > 0) return;
  autoT = 0.35f;
  std::vector<PlaneP> list = planes;
  std::stable_sort(list.begin(), list.end(), [](const PlaneP& a, const PlaneP& b) { return a->mood < b->mood; });
  for (auto& p : list) {
    std::vector<Target*> cand;
    for (auto& s : stations) if (validTarget(p, &s)) cand.push_back(&s);
    for (auto& r : runways) if (validTarget(p, &r)) cand.push_back(&r);
    if (cand.empty()) continue;
    // prefer a gate of the plane's colour, then a free station, then the runway with the shortest queue
    Target* best = nullptr; float bs = -1e9f;
    for (Target* tg : cand) {
      float s = 0;
      if (tg->rw) s = -(float)tg->q.size() - (tg->plane ? 1 : 0);
      else { s = 10 - (tg->plane ? 5 : 0); if (tg->kind == "gate" && tg->col == p->col) s += 3; }
      if (s > bs) { bs = s; best = tg; }
    }
    // a click on the plane, then on the target (as the player does: in two frames)
    float px = p->x, py = p->y - 20, tx = best->rw ? 640 : best->x, ty = best->rw ? best->cy : STAND_Y - 10;
    if (sel != p) {
      // a click on the plane; where another plane covers that spot, the player would click a visible part of it
      if (planeAt(px, py) == p) { I::mouse.x = px; I::mouse.y = py; I::lastDevice = "mouse"; I::mouse.clicked = true; }
      else sel = p;
      autoT = 0.05f;
      return;
    }
    I::mouse.x = tx; I::mouse.y = ty; I::lastDevice = "mouse"; I::mouse.clicked = true;
    return;
  }
}
}  // namespace Test
/* ---------- the pointer: white with the airport's signal-yellow stripe and a soft shadow ---------- */
namespace Ptr {
void pointer(Canvas& c, double x, double y) {
  c.save(); c.translate(x, y);
  auto shape = [&] { c.beginPath(); c.moveTo(0, 0); c.lineTo(0, 27); c.lineTo(7, 21); c.lineTo(12.5, 32); c.lineTo(18.5, 29.5); c.lineTo(13, 18.5); c.lineTo(22, 18.5); c.closePath(); };
  c.save(); c.translate(2.5, 3); shape(); c.fillStyle("rgba(0,0,0,0.35)"); c.fill(); c.restore();
  shape(); c.fillStyle("#ffffff"); c.fill();
  c.beginPath(); c.moveTo(4.6, 9); c.lineTo(4.6, 19.5); c.lineCap(BL_STROKE_CAP_ROUND); c.lineWidth(3); c.strokeStyle("#ffd23a"); c.stroke();
  shape(); c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(3.2); c.strokeStyle(OUT); c.stroke();
  c.restore();
}
}  // namespace Ptr
}  // namespace RR
