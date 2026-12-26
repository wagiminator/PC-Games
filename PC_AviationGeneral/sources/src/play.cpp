// AVIATION GENERAL (native): the battle screen – camera, selection, orders, overlays, the side panel, playing back
// what happened (moves, fire, explosions) and running the computer's turn (counterpart of js/play.js)
#include <cmath>
#include <cstdio>
#include "ai.h"
#include "audio.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace AG {
namespace I = Input;
using D::Button;
static const double W = U::W, H = U::H, TOP = 40, PW = 300;
struct Rect { double x, y, w, h; };
static const Rect MAP = {0, TOP, W - PW, H - TOP};
static bool hitB(const Button& b) { return I::mouse.x >= b.x && I::mouse.x <= b.x + b.w && I::mouse.y >= b.y && I::mouse.y <= b.y + b.h; }
static double lerp(double a, double b, double t) { return a + (b - a) * t; }
static double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static std::string fmt1(double v) { char b[32]; std::snprintf(b, sizeof b, "%.1f", v); return b; }
static std::string num(double v) { char b[32]; std::snprintf(b, sizeof b, "%g", v); return b; }

struct Mode { std::string kind, id; int unit = 0; std::vector<int> hexes, units; bool hasHexes = false; };
struct Float { int i; std::string txt; double t0; bool air = false; std::string col; bool chute = false; };
struct Plane {
  std::string kind, side; std::vector<int> path; double dur = 0, drop = 0, t0 = 0; int n = 0;
  bool curveDone = false; std::vector<std::array<double, 2>> pts; std::vector<double> len; double total = 1;
};
struct Sound { double t; int type; std::string n; std::string kind; double a = 0, b = 0, c = 0, d = 0; int e = 0; };  // type 0 sfx, 1 move, 2 flight
struct Coach { int step = 0; };

struct Play : ::State {
  int sel = 0;
  std::optional<G::Reach> reach;
  std::optional<Mode> mode;
  int hover = -1;
  struct Cam { double x = 0, y = 0, z = 1.15; bool hasT = false; double tx = 0, ty = 0; } cam;
  struct Ov { bool plates = true, mob = false, sight = false, threat = false; } ov;
  std::vector<D::Fx> fx;
  std::vector<D::Boom> booms;
  std::vector<Float> floats;
  std::vector<Plane> planes;
  std::vector<Sound> sounds;
  double busyUntil = 0, now = 0, aiPause = 0;
  bool aiOn = false, menu = false, reported = false, unlocked = false;
  std::vector<Button> buttons;
  std::optional<Coach> coach;

  AG::State* S() { return G::S; }
  const std::string& player() { return G::S->scen->player; }
  bool myTurn() { return !S()->over && S()->side == player() && !aiOn; }
  bool paused() const override { return menu; }

  /* ---------------- camera ---------------- */
  double sx(double wx) { return MAP.x + (wx - cam.x) * cam.z; }
  double sy(double wy) { return MAP.y + (wy - cam.y) * cam.z; }
  double wx(double x) { return (x - MAP.x) / cam.z + cam.x; }
  double wy(double y) { return (y - MAP.y) / cam.z + cam.y; }
  void clampCam() {
    double vw = MAP.w / cam.z, vh = MAP.h / cam.z, ww = D::worldW(), wh = D::worldH();
    cam.x = ww < vw ? (ww - vw) / 2 : clampd(cam.x, 0, ww - vw);
    cam.y = wh < vh ? (wh - vh) / 2 : clampd(cam.y, 0, wh - vh);
  }
  void centerOn(int i, bool smooth = false) {
    double tx = D::cx(i) - MAP.w / 2 / cam.z, ty = D::cy(i) - MAP.h / 2 / cam.z;
    if (smooth) { cam.tx = tx; cam.ty = ty; cam.hasT = true; } else { cam.x = tx; cam.y = ty; clampCam(); }
  }
  bool onScreen(int i, double margin = 40) { double x = sx(D::cx(i)), y = sy(D::cy(i)); return x > MAP.x + margin && x < MAP.x + MAP.w - margin && y > MAP.y + margin && y < MAP.y + MAP.h - margin; }
  void zoomAt(double f, double px, double py) {
    double ox = wx(px), oy = wy(py);
    cam.z = clampd(cam.z * f, 0.5, 2.4);
    cam.x = ox - (px - MAP.x) / cam.z; cam.y = oy - (py - MAP.y) / cam.z;
    clampCam();
  }

  /* ---------------- starting a battle ---------------- */
  void enter(const Arg& a) override {
    if (!a.load.empty()) { if (!G::load(a.load)) G::setup(*SCENARIOS[0]); }
    else if (!a.keep) G::setup(a.scen ? *a.scen : *SCENARIOS[0]);
    AI::reset();
    if (!a.ready && !(a.keep && D::mapReady())) D::renderMap();
    reported = false;
    if (!a.keep || a.ready) { if (S()->scen->tutorial && !Store::getBool("tutorialOff", false)) coach = Coach(); else coach.reset(); }
    sel = 0; reach.reset(); mode.reset(); fx.clear(); booms.clear(); floats.clear(); planes.clear(); sounds.clear();
    busyUntil = 0; aiOn = false; menu = false;
    if (a.keep && !a.ready) {  // back from the help or the database: the battle goes on where it was
      return;
    }
    int first = -1;
    for (auto& u : G::unitsOf(player())) if (!u->type->isAir) { first = u->idx; break; }
    centerOn(first >= 0 ? first : 0);
    if (S()->side != player()) startAI();
  }

  /* ---------------- playing back events ---------------- */
  bool seenByPlayer(Unit* u, const std::set<int>& before) { return u && (u->side == player() || before.count(u->id) || S()->spot[player()].count(u->id)); }
  double play(const std::vector<Ev>& evs, const std::set<int>& before = {}) {
    double end = now;
    int focus = -1;
    // the sound of each army's transport aircraft: the A400M has turboprops, the others jet engines
    auto transportSound = [](const std::string& s) { return s == "DE" ? "turboprop" : "jet"; };
    for (auto& e : evs) {
      double t0 = now + e.at;
      if (e.type == "move") {
        Unit* u = G::byId(e.u);
        if (!u || !seenByPlayer(u, before)) continue;
        u->anim = true; u->animPath = e.path; u->animT0 = t0; u->animDur = std::max(0.01, e.dur);
        end = std::max(end, t0 + e.dur);
        if (e.path.size() > 1 && e.dur > 0.05) {
          const Type& T = *u->type;
          std::string kind = T.heli ? "heli" : T.uav ? "uav" : T.mob == "foot" ? "foot" : T.mob == "track" ? "tracks" : "wheels";
          double heavy = T.icon == "tank" ? 1 : T.mob == "track" ? 0.6 : 0.3;
          double px = (D::cx(e.path[0]) - cam.x) * cam.z, pan = (px - MAP.w / 2) / (MAP.w / 2);
          Sound s; s.t = t0; s.type = 1; s.kind = kind; s.a = e.dur; s.b = heavy; s.c = pan; sounds.push_back(s);
        }
        if (focus < 0 && u->side != player()) focus = e.path.back();
      } else if (e.type == "fire") {
        double dur = e.dur ? e.dur : (e.kind == "shell" ? 0.55 : e.kind == "aa" ? 0.3 : e.kind == "shot" ? 0.15 : 0.35);
        D::Fx f; f.from = e.from; f.to = e.to; f.fromAir = e.fromAir; f.toAir = e.toAir; f.kind = e.kind; f.dur = e.dur; f.t0 = t0; fx.push_back(f);
        Sound s; s.t = t0; s.type = 0; s.n = e.kind == "shell" ? "artillery" : e.kind == "aa" ? "missile" : e.kind == "shot" ? "cannon" : e.kind == "drone" ? "drone" : "missile"; sounds.push_back(s);
        end = std::max(end, t0 + dur + 0.2);
        if (focus < 0) focus = e.to;
      } else if (e.type == "boom") { D::Boom b; b.i = e.i; b.air = e.air; b.size = e.size; b.t0 = t0; booms.push_back(b); Sound s; s.t = t0; s.type = 0; s.n = "explode"; sounds.push_back(s); end = std::max(end, t0 + 0.6); }
      else if (e.type == "hit") { floats.push_back({e.i, e.txt, t0, e.air, "#ff5040", false}); end = std::max(end, t0 + 0.5); }
      else if (e.type == "dead") { if (Unit* u = G::byId(e.u)) u->deadT = t0 + 0.2; }
      else if (e.type == "str") {
        if (Unit* u = G::byId(e.u)) {
          auto& h = u->strHold;
          h.erase(std::remove_if(h.begin(), h.end(), [&](auto& x) { return !(x.second > now); }), h.end());
          h.push_back({e.v, t0});
        }
      }
      else if (e.type == "flag") { Sound s; s.t = t0; s.type = 0; s.n = "flag"; sounds.push_back(s); }
      else if (e.type == "plane") {
        Plane p; p.kind = e.kind; p.side = e.side; p.path = e.path; p.dur = e.dur; p.drop = e.drop; p.n = e.n; p.t0 = t0;
        planes.push_back(p); end = std::max(end, t0 + e.dur);
        auto px = [&](int i) { return ((D::cx(i) - cam.x) * cam.z - MAP.w / 2) / (MAP.w / 2); };
        Sound s; s.t = t0; s.type = 2; s.kind = e.kind == "uav" ? "swarm" : transportSound(e.side); s.a = e.dur; s.b = e.drop ? e.drop : 0.5; s.c = px(e.path.front()); s.d = px(e.path.back()); s.e = 6;
        sounds.push_back(s);
      }
      else if (e.type == "appear") { if (Unit* u = G::byId(e.u)) u->showAt = t0 + 0.7; }
      else if (e.type == "chute") { floats.push_back({e.i, "⛉", t0, false, "#ffffff", true}); end = std::max(end, t0 + 0.8); }
      else if (e.type == "sfx") { Unit* u = e.u ? G::byId(e.u) : nullptr; if (!u || seenByPlayer(u, before)) { Sound s; s.t = t0; s.type = 0; s.n = e.name; sounds.push_back(s); } }
    }
    busyUntil = std::max(busyUntil, end);
    if (focus >= 0 && !onScreen(focus, 80)) centerOn(focus, true);
    return end - now;
  }
  bool busy() { return now < busyUntil; }

  /* ---------------- orders ---------------- */
  Unit* selU() { return sel ? G::byId(sel) : nullptr; }
  void select(Unit* u) {
    sel = u ? u->id : 0; mode.reset();
    if (u && u->side == player() && G::canMove(*u) && myTurn()) reach = G::reach(*u); else reach.reset();
    if (u) A::sfx("select");
  }
  void refresh() {
    Unit* u = selU();
    if (u && !G::alive(*u)) select(nullptr);
    else if (u) { if (u->side == player() && G::canMove(*u) && myTurn()) reach = G::reach(*u); else reach.reset(); }
  }
  bool doIt(const std::function<bool()>& f) { G::beginAction(); bool ok = f(); if (ok) play(G::S->ev); else A::sfx("deny"); refresh(); return ok; }

  Unit* enemyAt(int i, Unit* u = nullptr) {
    auto& sp = S()->spot[player()];
    std::vector<Unit*> list;
    for (auto& e : S()->units) if (G::alive(*e) && e->idx == i && e->side != player() && sp.count(e->id)) list.push_back(e.get());
    if (u) {
      std::vector<Unit*> ok;
      for (auto e : list) if (G::canAttack(*u, *e)) ok.push_back(e);
      if (!ok.empty()) { for (auto e : ok) if (!G::isFlying(*e)) return e; return ok[0]; }
    }
    return list.empty() ? nullptr : list[0];
  }
  std::vector<Unit*> ownAt(int i) { std::vector<Unit*> v; for (auto& o : S()->units) if (G::alive(*o) && o->idx == i && o->side == player()) v.push_back(o.get()); return v; }

  void clickHex(int i) {
    if (i < 0) return;
    Unit* u = selU();
    if (mode) {
      Mode m = *mode;
      auto has = [&](int x) { return std::find(m.hexes.begin(), m.hexes.end(), x) != m.hexes.end(); };
      if (m.kind == "strike") { if (has(i)) doIt([&] { return G::uavStrike(*G::byId(m.unit), i); }); mode.reset(); return; }
      if (m.kind == "drop") { if (has(i)) { doIt([&] { return G::paradrop(*G::byId(m.unit), i); }); mode.reset(); } else mode.reset(); return; }
      if (m.hasHexes && has(i)) {
        int target = i;
        if (m.id == "embark") {
          Unit* g = nullptr;
          for (auto o : ownAt(i)) if (!o->type->isAir && std::find(m.units.begin(), m.units.end(), o->id) != m.units.end()) { g = o; break; }
          if (!g) return;
          target = g->id;
        }
        doIt([&] { return G::doAction(*G::byId(m.unit), m.id, target); });
      }
      mode.reset(); return;
    }
    if (u && u->side == player() && myTurn()) {
      Unit* e = enemyAt(i, u);
      if (e && G::canAttack(*u, *e)) { doIt([&] { return G::attack(*u, *e); }); return; }
      if (reach && reach->has(i) && i != u->idx && !reach->get(i)->pass) { doIt([&] { return G::move(*u, i); }); return; }
    }
    auto mine = ownAt(i);
    if (!mine.empty()) {
      // clicking the same hex again switches between the unit on the ground and the one in the air
      int cur = -1;
      for (size_t k = 0; k < mine.size(); k++) if (mine[k]->id == sel) cur = (int)k;
      select(mine[(cur + 1) % mine.size()]);
      return;
    }
    select(enemyAt(i));
  }

  void nextUnit() {
    std::vector<UP> own;
    for (auto& u : G::unitsOf(player())) if (!u->type->farp && (G::canMove(*u) || (!u->attacked && !G::targets(*u).empty()) || !G::actions(*u).empty())) own.push_back(u);
    if (own.empty()) { A::sfx("deny"); return; }
    int k = -1;
    for (size_t j = 0; j < own.size(); j++) if (own[j]->id == sel) k = (int)j;
    Unit* u = own[(k + 1) % own.size()].get();
    select(u); centerOn(u->idx, true);
  }
  void endTurn() {
    if (!myTurn() || busy()) return;
    mode.reset(); select(nullptr);
    G::endTurn();
    play(G::S->ev);
    if (S()->over) { A::sfx(S()->over->winner == player() ? "win" : "lose"); return; }
    startAI();
  }
  void startAI() { aiOn = true; AI::start(S()->side); A::sfx("turn"); aiPause = now + 0.4; }
  void aiTick() {
    if (busy() || now < aiPause) return;
    std::set<int> before = S()->spot[player()];
    bool more = AI::step();
    if (more) {
      double d = play(G::S->ev, before);
      aiPause = now + (d > 0.02 ? 0.25 : 0);
    } else {
      aiOn = false;
      if (!S()->over) {
        G::endTurn(); play(G::S->ev);
        if (!S()->over) { A::sfx("turn"); writeSave(G::save()); }
      }
      if (S()->over) A::sfx(S()->over->winner == player() ? "win" : "lose");
      refresh();
    }
  }

  /* ---------------- per frame ---------------- */
  // has the map been moved or zoomed since the last call?
  double seen[3] = {0, 0, 0};
  bool viewMoved() override {
    bool m = cam.x != seen[0] || cam.y != seen[1] || cam.z != seen[2];
    seen[0] = cam.x; seen[1] = cam.y; seen[2] = cam.z;
    return m;
  }
  void input(float dt) override {
    auto& m = I::mouse;
    if (menu) { menuInput(); return; }
    // camera: keys, wheel, drag, right stick
    double sp = 600 * dt / cam.z;
    if (I::held("left")) cam.x -= sp;
    if (I::held("right")) cam.x += sp;
    if (I::held("up")) cam.y -= sp;
    if (I::held("down")) cam.y += sp;
    if (I::pad.rx || I::pad.ry) { cam.x += I::pad.rx * sp; cam.y += I::pad.ry * sp; }
    if (I::hit("zoomin")) zoomAt(1.15, MAP.x + MAP.w / 2, MAP.y + MAP.h / 2);
    if (I::hit("zoomout")) zoomAt(1 / 1.15, MAP.x + MAP.w / 2, MAP.y + MAP.h / 2);
    bool inMap = m.x < MAP.x + MAP.w && m.y > MAP.y;
    if (m.wheel && inMap) zoomAt(m.wheel < 0 ? 1.12 : 1 / 1.12, m.x, m.y);
    if (m.down && inMap && (m.dragX || m.dragY)) {
      m.dragDist += std::fabs(m.dragX) + std::fabs(m.dragY);
      if (m.dragDist > 8) { cam.x -= m.dragX / cam.z; cam.y -= m.dragY / cam.z; cam.hasT = false; }
    }
    if (cam.hasT) {
      cam.x = lerp(cam.x, cam.tx, std::min(1.0, dt * 6.0)); cam.y = lerp(cam.y, cam.ty, std::min(1.0, dt * 6.0));
      if (std::fabs(cam.x - cam.tx) < 1 && std::fabs(cam.y - cam.ty) < 1) cam.hasT = false;
    }
    clampCam();
    hover = inMap ? D::pick(wx(m.x), wy(m.y)) : -1;
    // keys
    if (I::pressed.count("KeyP")) ov.plates = !ov.plates;
    if (I::pressed.count("KeyG")) ov.mob = !ov.mob;
    if (I::pressed.count("KeyV")) ov.sight = !ov.sight;
    if (I::pressed.count("KeyT")) ov.threat = !ov.threat;
    if (I::hit("menu")) { if (mode) mode.reset(); else menu = true; return; }
    if (S()->over) {
      if (m.released) for (auto& b : std::vector<Button>(buttons)) if (hitB(b)) { auto on = b.on; on(); break; }
      return;
    }
    if (I::hit("next") && myTurn()) nextUnit();
    if (I::hit("endturn")) endTurn();
    if (m.rclicked || (I::hit("back") && !I::pressed.count("Escape"))) { if (mode) mode.reset(); else select(nullptr); }
    if (m.released && !busy()) {
      bool used = false;
      for (auto& b : std::vector<Button>(buttons)) if (hitB(b) && !b.disabled) { auto on = b.on; on(); used = true; A::sfx("click"); break; }
      if (!used && inMap && m.dragDist <= 8 && myTurn()) clickHex(hover);
      else if (!used && inMap && m.dragDist <= 8) { auto own = ownAt(hover); Unit* o = !own.empty() ? own[0] : enemyAt(hover); select(o); }
    }
  }

  void update(float dt) override {
    now += dt; D::clock = now;
    while (!sounds.empty() && sounds[0].t <= now) {
      Sound s = sounds.front(); sounds.erase(sounds.begin());
      if (s.type == 1) A::move(s.kind, s.a, s.b, s.c); else if (s.type == 2) A::flight(s.kind, s.a, s.b, s.c, s.d, s.e); else A::sfx(s.n);
    }
    std::stable_sort(sounds.begin(), sounds.end(), [](const Sound& a, const Sound& b) { return a.t < b.t; });
    if (aiOn && !menu) aiTick();
    fx.erase(std::remove_if(fx.begin(), fx.end(), [&](auto& f) { return !(now - f.t0 < (f.dur ? f.dur : 0.6) + 0.4); }), fx.end());
    booms.erase(std::remove_if(booms.begin(), booms.end(), [&](auto& b) { return !(now - b.t0 < 1.2); }), booms.end());
    floats.erase(std::remove_if(floats.begin(), floats.end(), [&](auto& f) { return !(now - f.t0 < 1.4); }), floats.end());
    planes.erase(std::remove_if(planes.begin(), planes.end(), [&](auto& p) { return !(now - p.t0 < p.dur + 0.3); }), planes.end());
  }

  /* ---------------- drawing ---------------- */
  struct Pos { double x, y; bool moving; };
  Pos unitPos(Unit& u) {
    int i = u.idx;
    if (u.anim) {
      double p = (now - u.animT0) / u.animDur;
      if (p < 0) i = u.animPath[0];
      else if (p < 1) {
        double f = p * (u.animPath.size() - 1); int k = (int)std::floor(f); double r = f - k;
        int i0 = u.animPath[k], i1 = u.animPath[std::min(u.animPath.size() - 1, (size_t)k + 1)];
        return {lerp(D::cx(i0), D::cx(i1), r), lerp(D::cy(i0), D::cy(i1), r), true};
      } else u.anim = false;
    }
    return {D::cx(i), D::cy(i), false};
  }
  void tintHex(Canvas& c, int i, BLRgba32 col) { D::hexPath(c, D::cx(i), D::cy(i), D::R); c.fillStyle(col); c.fill(); }
  bool animating(const Unit& o) { return o.anim && now < o.animT0 + o.animDur; }

  void draw(Canvas& c) override {
    AG::State* s = S();
    bool gpuMap = D::gpu;
    if (!gpuMap) { c.fillStyle("#1b2026"); c.fillRect(0, 0, W, H); }
    c.save();
    c.clipRect(MAP.x, MAP.y, MAP.w, MAP.h);
    c.translate(MAP.x, MAP.y); c.scale(cam.z, cam.z); c.translate(-cam.x, -cam.y);
    if (gpuMap) D::gpuRequest(MAP.x, MAP.y, MAP.w, MAP.h, cam.x, cam.y, cam.z);
    if (!D::gpuActive()) { if (gpuMap) { c.fillStyle("#1b2026"); c.fillRect(cam.x, cam.y, MAP.w / cam.z, MAP.h / cam.z); } D::drawMap(c, cam.x, cam.y, cam.x + MAP.w / cam.z, cam.y + MAP.h / cam.z, cam.z * c.scale()); }
    Unit* u = selU();
    const std::string me = player();
    auto& vis = s->vis[me];
    // overlays
    if (ov.mob && u && !u->type->isAir) for (int i = 0; i < G::N; i++) { std::string k = G::baseClass(*u->type, i, u->side); tintHex(c, i, k == "go" ? BLRgba32(60, 170, 60, 56) : k == "slow" || k == "swim" ? BLRgba32(230, 190, 40, 77) : BLRgba32(210, 50, 40, 82)); }
    if (ov.threat) for (int i = 0; i < G::N; i++) { double t = G::threat(me, i, 1.4); if (t > 0) tintHex(c, i, BLRgba32(220, 40, 40, (uint32_t)std::lround(std::min(0.45, 0.14 + t * 0.15) * 255))); }
    for (int i = 0; i < G::N; i++) if (!vis[i]) tintHex(c, i, BLRgba32(40, 46, 56, 77));
    if (ov.sight && u && G::alive(*u)) {
      int r = (int)u->type->sight + (!G::isFlying(*u) && G::elev(u->idx) >= 2 ? 1 : 0);
      for (int j : G::within(u->idx, r)) if (G::los(u->idx, j, G::eyeH(*u), 0.6)) tintHex(c, j, BLRgba32(255, 255, 255, 56));
    }
    // reachable hexes and the path under the cursor
    if (reach && u && !mode) {
      // everything out of reach is darkened, the reachable area gets a bright rim
      for (int i = 0; i < G::N; i++) if (!reach->has(i)) tintHex(c, i, BLRgba32(10, 16, 24, 97));
      for (int i : reach->order) { const G::Node* n = reach->get(i); if (i != u->idx && !n->pass) { D::hexPath(c, D::cx(i), D::cy(i), D::R * 0.9); c.fillStyle(n->slow ? BLRgba32(255, 226, 120, 77) : BLRgba32(255, 255, 255, 51)); c.fill(); } }
      c.lineWidth(3.5); c.strokeStyle(u->type->isAir ? "#7fd4ff" : "#ffe36a"); c.lineCap(BL_STROKE_CAP_ROUND);
      for (int i : reach->order) {
        for (int k = 0; k < 6; k++) {
          double a0 = (M_PI / 3) * k, a1 = (M_PI / 3) * (k + 1), am = (a0 + a1) / 2;
          int j = D::pick(D::cx(i) + std::cos(am) * D::R * 1.6, D::cy(i) + std::sin(am) * D::R * 1.6);
          if (j >= 0 && reach->has(j)) continue;
          c.beginPath(); c.moveTo(D::cx(i) + D::R * std::cos(a0), D::cy(i) + D::R * std::sin(a0)); c.lineTo(D::cx(i) + D::R * std::cos(a1), D::cy(i) + D::R * std::sin(a1)); c.stroke();
        }
      }
      if (hover >= 0 && reach->has(hover) && !reach->get(hover)->pass && hover != u->idx) {
        auto path = G::pathTo(*reach, hover);
        c.lineWidth(4); c.lineCap(BL_STROKE_CAP_ROUND);
        for (size_t k = 1; k < path.size(); k++) {
          double t = u->type->isAir ? G::threat(me, path[k], G::airH(*u)) : 0;
          c.strokeStyle(t > 0.6 ? "#e74c3c" : t > 0 ? "#f39c12" : "#ffffff");
          c.beginPath(); c.moveTo(D::cx(path[k - 1]), D::cy(path[k - 1])); c.lineTo(D::cx(path[k]), D::cy(path[k])); c.stroke();
        }
      }
      c.lineCap(BL_STROKE_CAP_BUTT);
    }
    if (mode && mode->hasHexes) for (int i : mode->hexes) { D::hexPath(c, D::cx(i), D::cy(i), D::R * 0.9); c.fillStyle(mode->kind == "drop" ? BLRgba32(120, 200, 255, 46) : mode->kind == "strike" ? BLRgba32(255, 80, 60, 89) : BLRgba32(255, 211, 106, 82)); c.fill(); }
    // bridges, mines, objectives
    for (int i = 0; i < G::N; i++) {
      const Hex& h = s->hex[i];
      if (!h.bridge.empty()) D::bridge(c, i, h.bridge);
      else if (h.bridge0) D::blown(c, i);
      if (h.mine && (h.mine->side == me || h.mine->known.count(me))) D::mine(c, i, *h.mine, h.mine->side == me);
      if (h.obj) D::objective(c, i, h);
    }
    // units: ground first, then air, then those moving
    std::vector<Unit*> shown;
    for (auto& op : s->units) {
      Unit& o = *op;
      bool dying = o.deadT && now < o.deadT;
      if (!(G::alive(o) || dying) || o.idx < 0 || o.reserve) continue;
      if (o.showAt && now < o.showAt) continue;
      if (o.cargoOf && !animating(o)) continue;
      if (!(o.side == me || s->spot[me].count(o.id) || dying || animating(o))) continue;
      shown.push_back(&o);
    }
    std::set<int> groundAt;
    for (auto o : shown) if (!o->type->isAir) groundAt.insert(o->idx);
    auto dimmed = [&](Unit& o) {
      if (!(o.side == me && myTurn() && !G::canMove(o) && (o.attacked || o.noAttack || G::targets(o).empty()))) return false;
      for (auto& a : G::actions(o)) if (!a.disabled) return false;
      return true;
    };
    for (int pass = 0; pass < 2; pass++) for (auto o : shown) {
      if ((pass == 1) != o->type->isAir) continue;
      Pos p = unitPos(*o);
      double x = p.x, y = p.y, sc = 1;
      if (o->type->isAir && groundAt.count(o->idx) && !p.moving) { x += D::R * 0.32; y -= D::R * 0.42; sc = 0.78; }
      else if (o->type->isAir) y -= D::R * 0.12;
      D::UnitOpt uo; uo.plates = ov.plates; uo.own = o->side == me; uo.dim = dimmed(*o); uo.time = now;
      D::unit(c, *o, x, y, sc, uo);
      if (o->id == sel) {
        if (o->type->isAir && sc < 1) { c.beginPath(); c.arc(x, y, D::R * 0.55, 0, U::TAU); } else D::hexPath(c, D::cx(o->idx), D::cy(o->idx), D::R * 0.97);
        c.lineWidth(3); c.strokeStyle("#ffd36a"); c.stroke();
      }
    }
    // picking up infantry: grey out everything but the helicopter's hex and its neighbours
    if (mode && mode->kind == "act" && mode->id == "embark") {
      if (Unit* h = G::byId(mode->unit)) {
        std::set<int> keep{h->idx};
        for (int j : G::nb(h->idx)) keep.insert(j);
        c.beginPath();
        for (int i = 0; i < G::N; i++) {
          if (keep.count(i)) continue;
          double x = D::cx(i), y = D::cy(i);
          for (int k = 0; k < 6; k++) { double a = (M_PI / 3) * k; if (k) c.lineTo(x + D::R * std::cos(a), y + D::R * std::sin(a)); else c.moveTo(x + D::R * std::cos(a), y + D::R * std::sin(a)); }
          c.closePath();
        }
        c.fillStyle("rgba(24,28,32,0.62)"); c.fill();
      }
    }
    // targets of the selected unit
    if (u && u->side == me && myTurn() && !mode) for (auto& t : G::targets(*u)) {
      double x = D::cx(t->idx), y = D::cy(t->idx) - (G::isFlying(*t) ? 14 : 0);
      c.strokeStyle("#ff4b3a"); c.lineWidth(2.5); c.beginPath(); c.arc(x, y, D::R * 0.5, 0, U::TAU); c.stroke();
      for (int k = 0; k < 4; k++) { double a = (M_PI / 2) * k; c.beginPath(); c.moveTo(x + std::cos(a) * D::R * 0.35, y + std::sin(a) * D::R * 0.35); c.lineTo(x + std::cos(a) * D::R * 0.62, y + std::sin(a) * D::R * 0.62); c.stroke(); }
    }
    // effects
    for (auto& f : fx) D::fx(c, f, now);
    for (auto& b : booms) D::boom(c, b, now);
    for (auto& p : planes) drawAircraft(c, p);
    for (auto& f : floats) {
      double age = now - f.t0; if (age < 0) continue;
      double x = D::cx(f.i), y = D::cy(f.i) - (f.air ? 20 : 8) - age * 26;
      if (f.chute) { c.strokeStyle("#fff"); c.lineWidth(2); c.beginPath(); c.arc(x, y - 6, 12, M_PI, 0); c.stroke(); c.beginPath(); c.moveTo(x - 12, y - 6); c.lineTo(x, y + 8); c.lineTo(x + 12, y - 6); c.stroke(); continue; }
      c.font(700, 22, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Middle); c.lineWidth(4); c.lineJoin(BL_STROKE_JOIN_MITER_CLIP);
      c.strokeStyle("rgba(0,0,0,0.6)"); c.strokeText(f.txt, x, y); c.fillStyle(f.col); c.fillText(f.txt, x, y);
    }
    if (hover >= 0) { D::hexPath(c, D::cx(hover), D::cy(hover), D::R); c.lineWidth(2); c.strokeStyle("rgba(255,255,255,0.8)"); c.stroke(); }
    if (hover >= 0 && mode && (mode->kind == "drop" || mode->kind == "strike")) specialCursor(c, hover, *mode);
    c.restore();
    drawTop(c); drawPanel(c); drawMenuButton(c); drawCoach(c); drawTooltip(c);
    if (s->over) drawResult(c);
    if (menu) drawMenu(c);
    if (aiOn && !s->over) { c.fillStyle("rgba(20,26,32,0.85)"); c.fillRect(MAP.x + MAP.w / 2 - 150, MAP.y + 10, 300, 30); D::text(c, NATIONS.at(s->side).name + " is moving …", MAP.x + MAP.w / 2, MAP.y + 26, 18, "#ffb0a0", Align::Center, 700); }
  }

  // hex paths zigzag from centre to centre: smooth them into a flowing curve once,
  // then move along it by distance, so position and heading change without jitter
  void flightCurve(Plane& p) {
    if (p.curveDone) return;
    std::vector<std::array<double, 2>> pts;
    for (int i : p.path) pts.push_back({D::cx(i), D::cy(i)});
    if (pts.size() == 1) pts.push_back({pts[0][0] + 1, pts[0][1]});
    for (int pass = 0; pass < 4; pass++) {
      std::vector<std::array<double, 2>> out{pts[0]};
      for (int k = 1; k < (int)pts.size() - 1; k++) {
        double x = 0, y = 0, w = 0;
        for (int d = -2; d <= 2; d++) { auto& q = pts[std::max(0, std::min((int)pts.size() - 1, k + d))]; double f = 3 - std::abs(d); x += q[0] * f; y += q[1] * f; w += f; }
        out.push_back({x / w, y / w});
      }
      out.push_back(pts.back()); pts = out;
    }
    p.len = {0};
    for (size_t k = 1; k < pts.size(); k++) p.len.push_back(p.len[k - 1] + std::hypot(pts[k][0] - pts[k - 1][0], pts[k][1] - pts[k - 1][1]));
    p.pts = pts; p.total = p.len.back() ? p.len.back() : 1; p.curveDone = true;
  }
  std::array<double, 2> curveAt(const Plane& p, double d) {
    d = clampd(d, 0, p.total);
    size_t k = 1; while (k < p.len.size() - 1 && p.len[k] < d) k++;
    auto& a = p.pts[k - 1]; auto& b = p.pts[k];
    double den = p.len[k] - p.len[k - 1]; double r = (d - p.len[k - 1]) / (den ? den : 1);
    return {lerp(a[0], b[0], r), lerp(a[1], b[1], r)};
  }
  struct PP { double x, y, ang; };
  PP pathPos(Plane& p, double q) {
    flightCurve(p);
    double d = clampd(q, 0, 1) * p.total, L = D::R * 1.2;
    auto xy = curveAt(p, d), a = curveAt(p, d - L), b = curveAt(p, d + L);
    double ang = std::atan2(b[1] - a[1], b[0] - a[0]);
    return {xy[0], xy[1], std::isfinite(ang) ? ang : 0};
  }
  void crosshair(Canvas& c, double x, double y, double r) {
    c.beginPath(); c.arc(x, y, r, 0, U::TAU); c.stroke();
    for (int k = 0; k < 4; k++) { double a = (M_PI / 2) * k; c.beginPath(); c.moveTo(x + std::cos(a) * r * 0.65, y + std::sin(a) * r * 0.65); c.lineTo(x + std::cos(a) * r * 1.25, y + std::sin(a) * r * 1.25); c.stroke(); }
  }
  // round canopy with gores, rigging lines and a jumper
  void parachuteIcon(Canvas& c, double x, double y, double s) {
    double cy = y - s * 0.3, w = s * 0.5;
    c.lineWidth(s * 0.06); c.strokeStyle("#10202c");
    c.beginPath(); c.moveTo(x - w, cy); c.lineTo(x, y + s * 0.28); c.lineTo(x + w, cy); c.moveTo(x - w * 0.35, cy + s * 0.02); c.lineTo(x, y + s * 0.28); c.lineTo(x + w * 0.35, cy + s * 0.02); c.stroke();
    c.beginPath(); c.arc(x, cy, w, M_PI, 0); c.quadraticCurveTo(x + w * 0.5, cy + s * 0.1, x, cy + s * 0.02); c.quadraticCurveTo(x - w * 0.5, cy + s * 0.1, x - w, cy); c.closePath();
    c.fillStyle("#e9eef2"); c.fill(); c.lineWidth(s * 0.07); c.stroke();
    c.lineWidth(s * 0.04); c.beginPath(); c.moveTo(x, cy - w); c.lineTo(x, cy + s * 0.02); c.moveTo(x - w * 0.55, cy - w * 0.82); c.lineTo(x - w * 0.35, cy + s * 0.02); c.moveTo(x + w * 0.55, cy - w * 0.82); c.lineTo(x + w * 0.35, cy + s * 0.02); c.stroke();
    c.fillStyle("#4e6b34"); c.beginPath(); c.arc(x, y + s * 0.33, s * 0.075, 0, U::TAU); c.fill(); c.stroke();
    c.beginPath(); c.moveTo(x - s * 0.08, y + s * 0.4); c.lineTo(x + s * 0.08, y + s * 0.4); c.lineTo(x + s * 0.06, y + s * 0.56); c.lineTo(x - s * 0.06, y + s * 0.56); c.closePath(); c.fill(); c.stroke();
  }
  // delta-wing one-way attack drone seen from above, nose up
  void droneIcon(Canvas& c, double x, double y, double s) {
    c.beginPath();
    c.moveTo(x, y - s * 0.5); c.lineTo(x + s * 0.08, y - s * 0.2); c.lineTo(x + s * 0.5, y + s * 0.32); c.lineTo(x + s * 0.5, y + s * 0.42);
    c.lineTo(x + s * 0.1, y + s * 0.34); c.lineTo(x + s * 0.06, y + s * 0.5); c.lineTo(x - s * 0.06, y + s * 0.5); c.lineTo(x - s * 0.1, y + s * 0.34);
    c.lineTo(x - s * 0.5, y + s * 0.42); c.lineTo(x - s * 0.5, y + s * 0.32); c.lineTo(x - s * 0.08, y - s * 0.2); c.closePath();
    c.fillStyle("#d9dde0"); c.fill(); c.lineWidth(s * 0.08); c.strokeStyle("#10202c"); c.stroke();
    c.lineWidth(s * 0.06); c.beginPath(); c.moveTo(x + s * 0.42, y + s * 0.2); c.lineTo(x + s * 0.42, y + s * 0.42); c.moveTo(x - s * 0.42, y + s * 0.2); c.lineTo(x - s * 0.42, y + s * 0.42); c.stroke();
    c.fillStyle("#c0392b"); c.beginPath(); c.arc(x, y + s * 0.52, s * 0.07, 0, U::TAU); c.fill();
  }
  // a special is armed: parachute or attack drone in the hex under the cursor, the drone with a crosshair over a target
  void specialCursor(Canvas& c, int i, const Mode& m) {
    bool ok = std::find(m.hexes.begin(), m.hexes.end(), i) != m.hexes.end();
    double x = D::cx(i), y = D::cy(i), t = now;
    c.save();
    c.globalAlpha(ok ? 1 : 0.45);
    c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineCap(BL_STROKE_CAP_ROUND);
    if (m.kind == "strike" && ok) {
      double r = D::R * (0.5 + 0.04 * std::sin(t * 6));
      c.strokeStyle("rgba(0,0,0,0.55)"); c.lineWidth(5); crosshair(c, x, y, r);
      c.strokeStyle("#ff4b3a"); c.lineWidth(2.5); crosshair(c, x, y, r);
    }
    double bob = std::sin(t * 3) * 2;
    if (m.kind == "drop") parachuteIcon(c, x, y - D::R * 0.08 + bob, D::R * 0.62);
    else droneIcon(c, x + D::R * 0.5, y - D::R * 0.52 + bob, D::R * 0.5);
    c.restore();
  }
  void drawAircraft(Canvas& c, Plane& p) {
    static const std::map<std::string, std::string> TRANSPORT = {{"DE", "a400m"}, {"RU", "il76"}, {"US", "c17"}, {"CN", "y20"}};
    double age = now - p.t0; if (age < 0) return;
    double q = age / p.dur; bool uav = p.kind == "uav";
    auto tr = TRANSPORT.find(p.side);
    const Img* im = D::sprite(uav ? "lrauv" : tr != TRANSPORT.end() ? tr->second : "a400m");
    double size = uav ? D::R * 0.95 : D::R * 3.2, alt = uav ? 16 : 46;
    double fade = clampd((1 - q) * 8, 0, 1) * clampd(q * 12, 0, 1);
    int flock = uav ? std::min(4, p.n ? p.n : 3) : 1;
    static const double OFF[4][2] = {{0, 0}, {-10, -14}, {-10, 14}, {-20, 0}};
    for (int f = 0; f < flock; f++) {
      double lag = f * 0.035;
      PP pos = pathPos(p, q - lag);
      double ox = uav ? OFF[f][0] : 0, oy = uav ? OFF[f][1] : 0;
      c.save(); c.globalAlpha(uav ? 1 : fade);
      c.translate(pos.x, pos.y); c.rotate(pos.ang);
      // shadow on the ground, then the aircraft above it
      if (im) {
        c.save(); c.translate(ox + alt * 0.35, oy + alt * 0.8); c.globalAlpha(c.globalAlpha() * 0.28); c.drawImageBlack(*im, -size / 2, -size / 2, size, size); c.restore();
        c.translate(ox, oy - alt * 0.2); c.drawImage(*im, -size / 2, -size / 2, size, size);
      }
      c.restore();
    }
  }
  // a menu button in the top bar (Esc does the same)
  void drawMenuButton(Canvas& c) {
    if (menu) return;
    Button b; b.x = W - PW + 8; b.y = 6; b.w = 104; b.h = 28; b.size = 15; b.label = "☰ Menu (Esc)"; b.on = [this] { menu = true; };
    buttons.insert(buttons.begin(), b);
    D::button(c, b, hitB(b));
  }
  void drawTop(Canvas& c) {
    AG::State* s = S();
    c.fillStyle("#11161b"); c.fillRect(0, 0, W, TOP);
    c.fillStyle("#2c3640"); c.fillRect(0, TOP - 1, W, 1);
    D::text(c, "AVIATION GENERAL", 14, 21, 17, "#ffd36a", Align::Left, 700, Family::Logo);
    D::text(c, "Turn " + std::to_string(s->turn) + " / " + std::to_string(s->maxTurn), 250, 21, 19, D::C::text, Align::Left, 700);
    double x = 375;
    auto objs = G::objectives();
    c.font(600, 16, Family::Body);
    double tot = 0;
    for (int i : objs) tot += 30 + c.measureText(s->hex[i].obj->name);
    bool full = tot < W - PW - 385;
    for (int i : objs) {
      const Hex& h = s->hex[i];
      std::string name = full ? h.obj->name : cut3(h.obj->name) + ".";
      c.fillStyle(D::side(h.obj->owner)); c.fillRect(x, 13, 14, 14); c.strokeStyle("#fff"); c.strokeRect(x + 0.5, 13.5, 13, 13);
      D::text(c, name, x + 20, 21, 16, D::C::text, Align::Left, 600);
      c.font(600, 16, Family::Body); x += 30 + c.measureText(name);
    }
    D::text(c, "Prestige " + std::to_string(s->sides[player()].prestige), W - 14, 21, 17, "#ffd36a", Align::Right, 700);
  }
  // the first three characters (not bytes: the names have umlauts)
  static std::string cut3(const std::string& s) {
    size_t i = 0; int n = 0;
    while (i < s.size() && n < 3) { unsigned char ch = (unsigned char)s[i]; i += ch < 0x80 ? 1 : ch >= 0xF0 ? 4 : ch >= 0xE0 ? 3 : 2; n++; }
    return s.substr(0, i);
  }

  void statLine(Canvas& c, const std::string& label, const std::string& val, double x, double y, const char* col = nullptr) { D::text(c, label, x, y, 15, D::C::dim); D::text(c, val, x + 112, y, 15, col ? col : D::C::text, Align::Left, 700); }

  void drawPanel(Canvas& c) {
    AG::State* s = S();
    double x0 = W - PW;
    const std::string me = player();
    c.fillStyle(D::C::panel); c.fillRect(x0, TOP, PW, H - TOP);
    c.fillStyle("#2c3640"); c.fillRect(x0, TOP, 1, H - TOP);
    buttons.clear();
    auto btn = [&](const Button& b) { buttons.push_back(b); D::button(c, b, hitB(b) && !b.disabled); };
    double px = x0 + 12, pw = PW - 24, y = TOP + 12;
    Unit* u = selU();
    if (u && G::alive(*u)) {
      const Type& T = *u->type;
      const std::string& col = D::side(u->side);
      c.fillStyle(D::rgba(col, 0.25)); c.fillRect(px, y, pw, 54);
      D::text(c, T.name, px + 8, y + 17, 21, D::C::text, Align::Left, 700);
      D::text(c, T.cls, px + 8, y + 40, 14, D::C::dim, Align::Left, 600);
      y += 62;
      for (int k = 0; k < 10; k++) { c.fillStyle(k < D::shownStr(*u) ? col.c_str() : "#38424c"); c.fillRect(px + k * (pw / 10) + 1, y, pw / 10 - 3, 9); }
      y += 22;
      bool own = u->side == me;
      static const std::map<std::string, std::string> MOBN = {{"track", "tracked"}, {"wheel", "wheeled"}, {"foot", "on foot"}};
      if (T.isAir) statLine(c, "Move left", num(G::mpLeft(*u)) + " / " + num(T.move), px, y);
      else statLine(c, G::stepwise(T) ? "Move left" : "Move", num(G::canMove(*u) ? std::floor(G::mpLeft(*u) * 2 + 0.5) / 2 : 0) + " / " + num(T.move) + " · " + MOBN.at(T.mob) + (T.amph ? ", amphibious" : ""), px, y);
      y += 19;
      if (T.fuel) { statLine(c, "Fuel", num(u->fuel) + " / " + num(T.fuel), px, y, u->fuel <= T.move ? "#ff9a5a" : nullptr); y += 19; }
      if (T.ammo) { statLine(c, T.aaRange && !T.range ? "Missiles" : "Ammunition", num(std::floor(u->ammo)) + " / " + num(T.ammo), px, y, u->ammo <= 0 ? "#ff6a5a" : nullptr); y += 19; }
      if (T.aam) { statLine(c, "Stinger", std::to_string(u->aam) + " / " + num(T.aam), px, y, u->aam <= 0 ? "#ff6a5a" : nullptr); y += 19; }
      if (T.mines) { statLine(c, "Mines", std::to_string(u->mines) + " / " + std::to_string(T.mines), px, y); y += 19; }
      statLine(c, "Sight", num(T.sight) + (T.airSight > T.sight ? " (radar " + num(T.airSight) + ")" : ""), px, y); y += 19;
      auto join = [](const std::vector<std::string>& v) { std::string o; for (auto& s : v) o += (o.empty() ? "" : " · ") + s; return o.empty() ? std::string("–") : o; };
      std::vector<std::string> atk;
      if (T.soft) atk.push_back("soft " + num(T.soft));
      if (T.hard) atk.push_back("hard " + num(T.hard));
      if (T.air) atk.push_back("air " + num(T.air));
      statLine(c, "Attack", join(atk), px, y); y += 19;
      std::vector<std::string> rng;
      if (T.range) rng.push_back("direct " + num(T.range));
      if (T.ind) rng.push_back("indirect " + num(T.ind));
      if (T.aaRange) rng.push_back("air " + num(T.aaRange));
      if (T.drone) rng.push_back("drone " + std::to_string(T.drone));
      if (T.mineRemote) rng.push_back("mines " + std::to_string(T.mineRemote));
      statLine(c, "Range", join(rng), px, y); y += 19;
      statLine(c, "Defence", num(T.isAir ? T.airDef : T.def) + (u->entrench ? "  +" + std::to_string(u->entrench) + " dug in" : ""), px, y); y += 19;
      std::vector<std::string> notes;
      if (G::stars(*u)) { std::string st; for (int k = 0; k < G::stars(*u); k++) st += "★"; notes.push_back(st + " veteran"); }
      if (T.aps) notes.push_back("active protection");
      if (T.nlos) notes.push_back("fires beyond line of sight");
      if (u->landed) notes.push_back(u->grounded ? "out of fuel – on the ground" : "landed at FARP");
      if (T.farp && !G::farpReady(*u)) notes.push_back("setting up – no service until the next turn");
      if (u->cargo) notes.push_back("carrying " + G::byId(u->cargo)->type->name);
      if (T.bridge) notes.push_back(u->carry ? "bridge on board" : "bridge laid");
      if (own && u->noAttack && !u->attacked) notes.push_back("cannot fire this turn");
      if (u->dug && !T.isAir) notes.push_back("dug in – moving gives it up");
      if (own && T.isAir && !T.cap && u->attacked) notes.push_back("has fired this turn – no more shots, may still fly on");
      if (!notes.empty()) {
        std::string n; for (auto& x : notes) n += (n.empty() ? "" : " · ") + x;
        D::para(c, n, px, y - 6, 14, pw, "#c7d3df");
        y += 20 * std::ceil(utf16len(n) / 40.0);
      }
      y += 6;
      if (own && myTurn()) {
        for (auto& a : G::actions(*u)) {
          Button b; b.x = px; b.y = y; b.w = pw; b.h = 30; b.label = a.label; b.disabled = a.disabled;
          int uid = u->id; G::Action act = a;
          b.on = [this, uid, act] {
            Unit* uu = G::byId(uid);
            if (!uu) return;
            if (act.hasHexes && act.id != "disembark") { Mode m; m.kind = "act"; m.id = act.id; m.unit = uid; m.hexes = act.hexes; m.units = act.units; m.hasHexes = true; mode = m; }
            else doIt([&] { return G::doAction(*uu, act.id, -1); });
          };
          btn(b);
          y += 34;
        }
        if (mode) { D::text(c, "Pick a highlighted hex (right-click cancels).", px, y + 8, 14, "#ffd36a"); y += 24; }
      }
    } else {
      D::text(c, "No unit selected", px, y + 12, 18, D::C::dim, Align::Left, 700);
      y += 34;
      D::para(c, "Click a unit to select it. Click a lit hex to move, a red ring to attack. Drag or use the arrow keys to scroll, the wheel to zoom.", px, y, 14, pw, "#b5c1cd");
      y += 86;
    }
    // specials: paratroopers waiting for a jump, long range attack drones
    std::vector<Unit*> res;
    for (auto& r : s->units) if (r->side == me && r->reserve && r->alive) res.push_back(r.get());
    if (!res.empty() && myTurn()) {
      y = std::max(y, 400.0 - (res.size() - 1) * 34.0);
      D::text(c, "SPECIALS", px, y + 8, 14, "#9fc6e8", Align::Left, 700); y += 20;
      for (Unit* r : res) {
        int rid = r->id;
        if (r->type->strike) {
          bool ok = G::canStrike(*r);
          std::vector<int> tg = ok ? G::strikeTargets(*r) : std::vector<int>();
          Button b; b.x = px; b.y = y; b.w = pw; b.h = 30; b.size = 15; b.label = "Strike: " + r->type->name + " (" + std::to_string(r->str) + ")"; b.col = "#4a2a2a"; b.disabled = !ok || tg.empty();
          b.on = [this, rid, tg] { select(nullptr); Mode m; m.kind = "strike"; m.unit = rid; m.hexes = tg; m.hasHexes = true; mode = m; };
          btn(b);
          if (!ok) D::text(c, "used this turn – ready again next turn", px + pw / 2, y + 40, 12, D::C::dim, Align::Center, 600);
          else if (tg.empty()) D::text(c, "no reconnoitred target", px + pw / 2, y + 40, 12, D::C::dim, Align::Center, 600);
          y += (!ok || tg.empty()) ? 50 : 34;
        } else {
          Button b; b.x = px; b.y = y; b.w = pw; b.h = 30; b.size = 15; b.label = "Jump: " + r->type->name + " (" + std::to_string(r->str) + ")"; b.col = "#25405a";
          b.on = [this, rid] { select(nullptr); Unit* rr = G::byId(rid); Mode m; m.kind = "drop"; m.unit = rid; m.hexes = G::dropTargets(*rr); m.hasHexes = true; mode = m; };
          btn(b);
          y += 34;
        }
      }
    }
    // overlays, next unit, end turn
    double by = H - 214;
    auto tg = [&](bool& flag, const std::string& label, int k) {
      Button b; b.x = px + k * ((pw + 4) / 4); b.y = by; b.w = (pw + 4) / 4 - 4; b.h = 26; b.size = 14; b.label = label; b.col = flag ? "#3d5a3a" : D::C::btn;
      bool* f = &flag; b.on = [f] { *f = !*f; }; return b;
    };
    btn(tg(ov.plates, "Plates P", 0)); btn(tg(ov.mob, "Go G", 1)); btn(tg(ov.sight, "Sight V", 2)); btn(tg(ov.threat, "AD T", 3));
    { Button b; b.x = px; b.y = by + 32; b.w = pw / 2 - 3; b.h = 32; b.label = "Next unit (N)"; b.disabled = !myTurn(); b.on = [this] { nextUnit(); }; btn(b); }
    { Button b; b.x = px + pw / 2 + 3; b.y = by + 32; b.w = pw / 2 - 3; b.h = 32; b.label = "End turn (E)"; b.col = "#4a3a22"; b.disabled = !myTurn() || busy(); b.on = [this] { endTurn(); }; btn(b); }
    // log
    std::vector<const LogLine*> L;
    for (auto& l : s->log) if (!l.hidden) L.push_back(&l);
    if (L.size() > 7) L.erase(L.begin(), L.end() - 7);
    double ly = H - 136;
    c.fillStyle("rgba(0,0,0,0.25)"); c.fillRect(px - 4, ly - 6, pw + 8, 136);
    for (auto l : L) {
      auto lines = D::wrap(c, l->s, 13, pw - 4);
      for (size_t k = 0; k < lines.size() && k < 2; k++) { if (ly > H - 10) break; D::text(c, lines[k], px, ly + 6, 13, l->col); ly += 16; }
    }
  }
  // String.length counts UTF-16 units: one per character of the notes
  static size_t utf16len(const std::string& s) { size_t n = 0; for (size_t i = 0; i < s.size(); i++) if (((unsigned char)s[i] & 0xC0) != 0x80) n++; return n; }

  void drawTooltip(Canvas& c) {
    AG::State* s = S();
    Unit* u = selU();
    int i = hover;
    const std::string me = player();
    if (i < 0 || menu) return;
    std::vector<std::pair<std::string, std::string>> lines;
    const Hex& h = s->hex[i];
    lines.push_back({G::terName(i) + (h.e ? " · height " + std::to_string(h.e) : "") + (h.obj ? " · ★ " + h.obj->name : ""), "#ffffff"});
    if (u && u->side == me && !u->type->isAir) {
      std::string k = G::baseClass(*u->type, i, me);
      std::string lab = k == "go" ? "GO" : k == "slow" ? "SLOW GO" : k == "swim" ? "SLOW GO (swimming, whole move)" : "NO GO";
      lines.push_back({lab + " for " + u->type->name, k == "go" ? "#9fe08a" : k == "nogo" ? "#ff7a6a" : "#ffd36a"});
    }
    Unit* e = enemyAt(i, u && u->side == me ? u : nullptr);
    if (e) {
      lines.push_back({NATIONS.at(e->side).name + " " + e->type->name + " (" + std::to_string(e->str) + ")" + (e->type->farp && !G::farpReady(*e) ? " – setting up" : ""), "#ffb0a0"});
      if (u && u->side == me && G::canAttack(*u, *e)) {
        auto p = G::predict(*u, *e);
        lines.push_back({"Expected: enemy −" + fmt1(p.kill) + ", own −" + fmt1(p.loss) + (p.mode == "ind" ? " (indirect)" : ""), "#ffd36a"});
        if (G::isFlying(*u)) { double t = G::threat(me, u->idx, G::airH(*u)); if (t > 0) lines.push_back({"Known air defence covers this position!", "#ff7a6a"}); }
      } else if (u && u->side == me && myTurn() && (u->type->range || u->type->ind || u->type->air || u->type->drone)) {
        lines.push_back({u->type->name + " cannot fire: " + G::whyNot(*u, *e), "#ff9a7a"});
      }
    }
    for (auto o : ownAt(i)) if (o->id != sel) lines.push_back({o->type->name + " (" + std::to_string(o->str) + ")" + (o->type->farp && !G::farpReady(*o) ? " – setting up" : ""), "#cfe3ff"});
    if (u && u->type->isAir && reach && reach->has(i) && i != u->idx) {
      const G::Node* n = reach->get(i);
      int oi = u->idx; u->idx = i;
      Unit* f = G::farpNear(*u); Unit* fs = f ? nullptr : G::farpSettingUp(*u);
      u->idx = oi;
      lines.push_back({"Fuel after flight: " + num(u->fuel - n->cost) + (f ? " · FARP here" : fs ? " · FARP setting up (ready next turn)" : ""), u->fuel - n->cost <= 3 ? "#ff7a6a" : "#cfe3ff"});
    }
    if (h.mine && (h.mine->side == me || h.mine->known.count(me))) lines.push_back({std::string(h.mine->side == me ? "Own" : "Enemy") + (h.mine->remote ? " scattered" : "") + " minefield" + (h.mine->lane ? " (lane)" : ""), "#ffd36a"});
    // a compact box: small type, as wide as the longest line
    double fs = 12, lh = 15;
    c.font(600, fs, Family::Body);
    double mw = 0;
    for (auto& l : lines) mw = std::max(mw, c.measureText(l.first));
    double tw = std::ceil(mw) + 12;
    double x = std::min(I::mouse.x + 16.0, W - PW - tw - 4), y = std::min(I::mouse.y + 16.0, H - 8 - lines.size() * lh - 6);
    c.fillStyle("rgba(15,20,25,0.82)"); c.fillRect(x, y, tw, lines.size() * lh + 6);
    for (size_t k = 0; k < lines.size(); k++) D::text(c, lines[k].first, x + 6, y + 3 + lh / 2 + k * lh, fs, lines[k].second, Align::Left, 600);
  }

  // the tutorial: a coach that waits for the player to try each thing
  struct Step { const char* t; const char* s; std::function<bool(Play&)> done; };
  std::vector<Step> COACH = {
      {"Welcome to the tutorial", "This battle teaches the basics. Each tip waits until you have tried it – or press Next. Win the battle to unlock the four campaigns.", nullptr},
      {"Select a unit", "Click one of your tanks or infantry (blue plates). The panel on the right shows what it can do.", [](Play& p) { Unit* u = p.selU(); return u && u->side == p.player() && !u->type->isAir; }},
      {"Move", "The lit area shows how far the unit can go this turn. Click a hex inside it to move there.", [](Play& p) { for (auto& u : G::unitsOf(p.player())) if (!u->type->isAir && u->mpUsed > 0) return true; return false; }},
      {"Go · Slow Go · No Go", "Press G (or the Go button) to colour the map for the selected unit: green Go, yellow Slow Go, red No Go. Tanks cannot enter forests except on roads.", [](Play& p) { return p.ov.mob; }},
      {"Fly a helicopter", "Select a Tiger or an LKH and fly it. Helicopters cross rivers and forests, but every hex costs fuel. Stay behind hills and woods.", [](Play& p) { for (auto& u : G::unitsOf(p.player())) if (u->type->heli && !u->type->cap && u->mpUsed > 0) return true; return false; }},
      {"Enemy air defence", "Press T (or AD) to see the reach of the enemy air defence you know about. Never end a flight inside it.", [](Play& p) { return p.ov.threat; }},
      {"Attack", "Red rings mark targets in range. Click one to fire; the tooltip shows the expected result first. The LKH's Spike ER2 hits anything a friendly unit spots.", [](Play& p) { for (auto& u : G::unitsOf(p.player())) if (u->attacked) return true; return false; }},
      {"End the turn", "When everybody has moved, press E or End turn. The enemy moves, then it is your turn again.", [](Play& p) { return p.S()->turn >= 2; }},
      {"FARP", "Low on fuel or missiles? Fly next to a FARP and choose Rearm: the helicopter lands until your next turn and comes back full.", [](Play& p) { for (auto& u : G::unitsOf(p.player())) if (u->type->heli && u->landed) return true; return false; }},
      {"Air assault", "Select an NH90 next to infantry and choose Embark. Fly them over the river and choose Disembark on open ground.", [](Play& p) { for (auto& u : p.S()->units) if (u->side == p.player() && u->cargo) return true; return false; }},
      {"Paratroopers", "The Fallschirmjäger wait under SPECIALS in the panel. Choose Jump and pick a drop zone – away from enemy air defence.", [](Play& p) { for (auto& u : p.S()->units) if (u->side == p.player() && u->type->para && u->reserve && u->alive) return false; return true; }},
      {"Long range attack UAV", "Under SPECIALS choose Strike and click any enemy you have reconnoitred (red hexes). The drones fly around known air defence where they can; air defence on the way shoots some down, at most 5 per system. A fresh flight of 10 drones is ready every turn.", [](Play& p) { for (auto& u : p.S()->units) if (u->side == p.player() && u->type->strike && u->strikeTurn > 0) return true; return false; }},
      {"Take the objectives", "Capture all flags before time runs out. Scout ahead and keep the helicopters fed. Esc opens the menu with How to play. Good luck!", nullptr},
  };
  void drawCoach(Canvas& c) {
    if (!coach || S()->over) return;
    Coach& k = *coach;
    if (k.step >= (int)COACH.size()) { coach.reset(); return; }
    const Step& st = COACH[k.step];
    if (st.done && st.done(*this)) { k.step++; A::sfx("click"); return; }
    double w = 430, x = MAP.x + 12, y = H - 150;
    c.fillStyle("rgba(16,24,32,0.92)"); c.fillRect(x, y, w, 138);
    c.strokeStyle("#ffd36a"); c.lineWidth(1.5); c.strokeRect(x + 0.5, y + 0.5, w - 1, 137);
    D::text(c, "TUTORIAL " + std::to_string(k.step + 1) + "/" + std::to_string(COACH.size()) + " · " + upper(st.t), x + 12, y + 16, 15, "#ffd36a", Align::Left, 700);
    D::para(c, st.s, x + 12, y + 30, 15, w - 24, "#e8edf2", 1.25);
    bool lastStep = k.step == (int)COACH.size() - 1;
    Button bN; bN.x = x + w - 112; bN.y = y + 104; bN.w = 100; bN.h = 26; bN.size = 14; bN.label = lastStep ? "Close" : "Next"; bN.on = [this] { if (coach) coach->step++; };
    Button bO; bO.x = x + w - 262; bO.y = y + 104; bO.w = 140; bO.h = 26; bO.size = 14; bO.label = "Hide tutorial"; bO.col = "#3a2a2a"; bO.on = [this] { coach.reset(); };
    Button area; area.x = x; area.y = y; area.w = w; area.h = 138; area.area = true; area.on = [] {};
    buttons.insert(buttons.begin(), {bN, bO, area});
    D::button(c, bN, hitB(bN)); D::button(c, bO, hitB(bO));
  }

  void report() {
    if (reported) return;
    reported = true;
    AG::State* s = S();
    bool win = s->over->winner == player();
    bool tutBefore = Campaign::tutDone();
    Campaign::finished(*s->scen, win, s->sides[player()].prestige);
    unlocked = s->scen->tutorial && win && !tutBefore;
    clearSave();
  }
  void drawResult(Canvas& c) {
    report();
    AG::State* s = S();
    bool win = s->over->winner == player();
    c.fillStyle("rgba(10,14,18,0.7)"); c.fillRect(MAP.x, MAP.y, MAP.w, MAP.h);
    double bx = MAP.x + MAP.w / 2 - 240, by = MAP.y + MAP.h / 2 - 120;
    c.fillStyle(D::C::panel); c.fillRect(bx, by, 480, 240); c.strokeStyle(win ? "#9fe08a" : "#ff6a5a"); c.lineWidth(2); c.strokeRect(bx, by, 480, 240);
    D::text(c, win ? "VICTORY" : "DEFEAT", bx + 240, by + 50, 40, win ? "#9fe08a" : "#ff6a5a", Align::Center, 900, Family::Logo);
    D::text(c, s->over->why, bx + 240, by + 100, 19, D::C::text, Align::Center, 700);
    D::text(c, "Turn " + std::to_string(std::min(s->turn, s->maxTurn)) + " · prestige " + std::to_string(s->sides[player()].prestige), bx + 240, by + 130, 16, D::C::dim, Align::Center);
    const Scenario* sc = s->scen;
    bool camp = sc->campIndex >= 0;
    if (sc->tutorial) D::text(c, win ? (unlocked ? "The campaigns are now unlocked!" : "Campaigns unlocked – choose your army.") : "Win the tutorial battle to unlock the campaigns.", bx + 240, by + 152, 16, "#ffd36a", Align::Center, 700);
    else if (camp) D::text(c, NATIONS.at(sc->campArmy).name + " campaign · battle " + std::to_string(sc->campIndex + 1) + " of " + std::to_string(Campaign::COUNT) + (win && sc->campIndex == Campaign::COUNT - 1 ? " · CAMPAIGN WON!" : ""), bx + 240, by + 152, 16, "#ffd36a", Align::Center, 700);
    std::string army = sc->campArmy; int idx = sc->campIndex;
    auto again = [sc, camp, army, idx] { Arg a; a.scen = camp ? Campaign::scenario(army, idx) : sc; Main::setState("briefing", a); };
    Button b1, b2;
    b1.x = bx + 40; b1.y = by + 180; b1.w = 180; b1.h = 40;
    if (camp && win && idx < Campaign::COUNT - 1) { b1.label = "Next battle"; b1.on = [army, idx] { Arg a; a.scen = Campaign::scenario(army, idx + 1); Main::setState("briefing", a); }; }
    else if (sc->tutorial && win) { b1.label = "Campaigns"; b1.on = [] { Main::setState("armies"); }; }
    else { b1.label = win ? "Play again" : "Try again"; b1.on = again; }
    b2.x = bx + 260; b2.y = by + 180; b2.w = 180; b2.h = 40;
    if (camp) { b2.label = "Campaign"; b2.on = [army] { Arg a; a.army = army; Main::setState("campaign", a); }; }
    else { b2.label = "Title screen"; b2.on = [] { Main::setState("title"); }; }
    buttons.push_back(b1); buttons.push_back(b2);
    D::button(c, b1, hitB(b1)); D::button(c, b2, hitB(b2));
  }

  /* ---------------- pause menu ---------------- */
  // the battle is saved at the start of each of your turns, so leaving it can be continued from the title screen
  std::vector<Button> menuItems() {
    const Scenario* sc = S()->scen;
    std::vector<Button> M;
    auto add = [&](const std::string& label, std::function<void()> on) { Button b; b.label = label; b.on = on; M.push_back(b); };
    add("Resume", [this] { menu = false; });
    add("How to play", [this] { menu = false; Arg a; a.back = "play"; Main::setState("help", a); });
    add("Database", [this] { menu = false; Arg a; a.back = "play"; a.nat = player(); Main::setState("database", a); });
    add("Restart battle", [this, sc] { clearSave(); menu = false; Arg a; a.scen = sc->campIndex >= 0 ? Campaign::scenario(sc->campArmy, sc->campIndex) : sc; Main::setState("play", a); });
    if (sc->campIndex >= 0) add("Campaign", [this, sc] { menu = false; Arg a; a.army = sc->campArmy; Main::setState("campaign", a); });
    add("Main menu", [this] { menu = false; Main::setState("title"); });
    double n = (double)M.size();
    for (size_t k = 0; k < M.size(); k++) { M[k].x = W / 2 - 150; M[k].y = H / 2 - 26 * n + 20 + k * 52.0; M[k].w = 300; M[k].h = 42; }
    return M;
  }
  void menuInput() {
    if (I::hit("menu") || I::mouse.rclicked) { menu = false; return; }
    if (I::mouse.released) for (auto& b : menuItems()) if (hitB(b)) { A::sfx("click"); auto on = b.on; on(); return; }
  }
  void drawMenu(Canvas& c) {
    auto M = menuItems();
    c.fillStyle("rgba(8,10,14,0.7)"); c.fillRect(0, 0, W, H);
    D::text(c, "PAUSED", W / 2, H / 2 - 26 * M.size() - 20, 30, "#ffd36a", Align::Center, 900, Family::Logo);
    D::text(c, "The battle is saved at the start of each of your turns.", W / 2, H / 2 + 26 * M.size() + 30, 15, "#c7d3df", Align::Center, 600);
    for (auto& b : M) D::button(c, b, hitB(b));
  }
};

static Play* play = nullptr;
void initPlay() { play = new Play(); registerState("play", play); }
bool battlePaused() { return play && Main::state == "play" && play->menu; }

/* ---------------- test mode helpers (main.cpp) ---------------- */
namespace Test {
void startBattle(const std::string& scenId, bool briefing) {
  const Scenario* sc = findScenario(scenId);
  if (!sc) { std::fprintf(stderr, "unknown scenario %s\n", scenId.c_str()); return; }
  Arg a; a.scen = sc;
  Main::setState(briefing ? "briefing" : "play", a);
}
void selectUnit(const std::string& tid, int nth) {
  if (!play || !G::S) return;
  int k = 0;
  for (auto& u : G::S->units) if (G::alive(*u) && u->tid == tid && k++ == nth) { play->select(u.get()); return; }
}
void camera(double c, double r, double z) {
  if (!play || !G::S) return;
  play->cam.z = z;
  int i = G::idx((int)c, (int)r);
  if (i >= 0) play->centerOn(i);
}
void overlay(const std::string& k) {
  if (!play) return;
  if (k == "mob") play->ov.mob = true; else if (k == "threat") play->ov.threat = true; else if (k == "sight") play->ov.sight = true; else if (k == "noplates") play->ov.plates = false;
  else if (k == "menu") play->menu = true; else if (k == "nocoach") play->coach.reset();
  else if (k == "win" && G::S) G::finish(G::S->scen->player, "All objectives taken.");
}
void hover(int c, int r) {
  if (!play) return;
  int i = G::idx(c, r);
  if (i < 0) return;
  I::mouse.x = (float)play->sx(D::cx(i)); I::mouse.y = (float)play->sy(D::cy(i)); I::mouse.moved = true;
}
void clickHex(int c, int r) { if (play && G::S) { int i = G::idx(c, r); play->hover = i; play->clickHex(i); } }
void endTurn() { if (play) play->endTurn(); }
void special(const std::string& kind, int c, int r) {
  if (!play || !G::S) return;
  for (auto& u : G::S->units) if (u->side == G::S->scen->player && u->reserve && u->alive && (kind == "strike") == (bool)u->type->strike) {
    play->select(nullptr);
    Mode m; m.kind = kind == "strike" ? "strike" : "drop"; m.unit = u->id; m.hexes = kind == "strike" ? G::strikeTargets(*u) : G::dropTargets(*u); m.hasHexes = true; play->mode = m;
    if (c >= 0) play->clickHex(G::idx(c, r));
    return;
  }
}
void aiTurns(int halves) {
  // both sides played by the computer for the given number of half-turns (no animation)
  for (int h = 0; h < halves && G::S && !G::S->over; h++) {
    AI::start(G::S->side);
    while (AI::step()) {}
    G::endTurn();
  }
  if (play) { play->busyUntil = 0; play->aiOn = false; play->refresh(); }
}
std::string info() {
  if (!G::S) return "no battle";
  char b[160];
  std::snprintf(b, sizeof b, "%s turn %d side %s units %zu", G::S->scen->id.c_str(), G::S->turn, G::S->side.c_str(), G::S->units.size());
  return b;
}
}  // namespace Test
}  // namespace AG
