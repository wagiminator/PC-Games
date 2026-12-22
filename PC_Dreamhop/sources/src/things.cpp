// DREAMHOP (native): everything that lives in the dream - items, contraptions, set pieces and enemies (counterpart of things.js)
#include "rules.h"

namespace DH {
using U::clamp;
using U::TAU;
static State& S() { return *C::s; }

/* ---------- things to collect ---------- */
static void gemStep(Ent& e, double, Player& p) { if (C::hit(e, 6) && !p.dead) { e.gone = true; C::gem(1); C::fx("gem", e.x, e.y - 20); } }
static void starStep(Ent& e, double, Player& p) { if (C::hit(e, 6) && !p.dead) { e.gone = true; S().got |= 1 << e.i; C::score(2000, e.x, e.y - 60); C::fx("star", e.x, e.y - 26, e.i); C::snd("star"); } }
static void itemStep(Ent& e, double dt, Player& p) {
  State& s = S();
  Run& run = *s.run;
  if (e.up > 0) { double d = std::min(e.up, 130 * dt); e.up -= d; e.y -= d; if (e.up <= 0) { if (e.it == "bubble") e.vy = -200; } }
  else if (e.it == "bubble") { e.y += e.vy * dt; e.vy *= 0.985; e.x += std::sin(e.t * 2) * 30 * dt; if (e.t > 12) e.gone = true; }
  else {
    e.vy = std::min(900.0, e.vy + 2600 * dt);
    if (e.ground && !C::solidAt(e.x + sgn(e.vx) * 26, e.y + 8)) {
      bool pit = true;
      for (int r = 1; r < 14 && pit; r++) { int id = C::tile(fl((e.x + sgn(e.vx) * 26) / TS), fl(e.y / TS) + r); if (C::solid(id)) pit = false; if (id == T::LIQ) break; }
      if (pit) e.vx = -e.vx;
    }
    if (C::moveX(e, e.vx * dt)) e.vx = -e.vx;
    C::moveY(e, e.vy * dt);
    if (e.t > 22) e.gone = true;
  }
  if (e.t < 0.25 || !C::hit(e, 4) || p.dead) return;
  e.gone = true; C::score(1000, e.x, e.y - 40); C::fx("power", p.x, p.y - 40);
  if (e.it == "cape") { run.power = std::max(1, run.power); C::snd("power"); C::text(p.x, p.y - 110, "BLANKET CAPE!"); }
  else if (e.it == "wand") { run.power = 2; C::snd("power"); C::text(p.x, p.y - 110, "STAR WAND!"); }
  else if (e.it == "sack") { C::gem(10); C::text(p.x, p.y - 110, "+10 GEMS"); }
  else if (e.it == "heart") { if (run.hearts < 3) run.hearts++; else C::gem(5); C::snd("heart"); }
  else if (e.it == "lolly") C::life();
  else if (e.it == "clock") { s.freeze = 8; C::snd("clock"); C::text(p.x, p.y - 110, "NAP TIME!"); }
  else if (e.it == "bubble") { s.shield = 10; C::snd("shield"); C::text(p.x, p.y - 110, "DREAM BUBBLE!"); }
  else if (e.it == "bolt") {
    s.flash = 0.5; s.shake = 0.4; C::snd("thunder");
    for (size_t i = 0; i < s.ents.size(); i++) { Ent& q = *s.ents[i]; if (C::def(q).foe && std::fabs(q.x - p.x) < 760 && std::fabs(q.y - p.y) < 500) C::kill(q, true, 200); }
  }
}
static void shotStep(Ent& e, double dt, Player&) {
  State& s = S();
  if (!e.fly) e.vy += 2300 * dt;
  e.x += e.vx * dt; e.y += e.vy * dt;
  if (C::solidAt(e.x, e.y + 4)) { if (!e.fly && e.vy > 0 && !C::solidAt(e.x, e.y - 30)) { e.y = fl((e.y + 4) / TS) * TS - 5; e.vy = -640; } else e.gone = true; }
  if (e.t > (e.fly ? 1 : 1.5)) e.gone = true;
  for (size_t i = 0; i < s.ents.size(); i++) {
    Ent& q = *s.ents[i];
    const Def& d = C::def(q);
    if (e.gone) break;
    if (!d.foe || q.dead) continue;
    if (std::fabs(q.x - e.x) < q.w / 2 + 14 && e.y > q.y - q.h - 14 && e.y < q.y + 16) { e.gone = true; if (d.tough) { C::snd("clink"); break; } if (q.hp > 1) { q.hp--; q.flash = 0.12; C::snd("hit"); } else C::kill(q, true, 200); }
  }
  if (!e.gone && s.boss && Boss::shot(*s.boss, e)) e.gone = true;
  if (e.gone) C::fx("spark", e.x, e.y - 10);
}

/* ---------- contraptions ---------- */
static void springStep(Ent& e, double dt, Player& p) {
  e.sq = std::max(0.0, e.sq - dt);
  if (!p.dead && p.mode == Mode::None && p.vy > 0 && std::fabs(p.x - e.x) < 50 && p.y >= e.y - 44 && p.y <= e.y + 6) { p.vy = -(e.v ? e.v : 2050); p.y = e.y - 42; p.up = true; p.ground = false; p.pound = 0; p.on = -1; e.sq = 0.3; C::snd("spring"); C::fx("dust", e.x, e.y - 30, 4); }
}
static void checkStep(Ent& e, double, Player& p) { State& s = S(); if (!e.on && C::hit(e, 10) && !p.dead) { e.on = 1; C::checkpoint(e); if (s.run->hearts < 3) s.run->hearts++; C::snd("check"); C::text(e.x, e.y - 100, "CHECKPOINT"); C::fx("power", e.x, e.y - 40); } }
static void bedStep(Ent& e, double, Player& p) {
  State& s = S();
  if (e.lock) { if (s.boss && !s.boss->over) return; }
  if (!s.clear && !p.dead && C::hit(e, 0)) { e.in = true; e.fx = p.x; e.fyIn = p.y; p.x = e.x; p.y = e.y - 60; C::clear(); }
}
static void signStep(Ent& e, double, Player&) { if (C::hit(e, 60)) { S().tip = e.txt; S().tipT = S().t; } }
static void lampStep(Ent& e, double, Player&) { State& s = S(); double dur = e.dur ? e.dur : 9; e.on = s.light > 0 ? 1 : 0; if (C::hit(e, 4) && s.light < dur - 0.6) { if (!s.light) C::snd("glow"); s.light = dur; C::fx("glow", e.x, e.y - 50); } }
static void flipStep(Ent& e, double, Player& p) { State& s = S(); if (p.g != e.g && C::hit(e, 0) && !p.dead) { p.y -= p.g * p.h; p.g = e.g; p.vy = 0; p.ground = false; p.held = false; p.pound = 0; p.on = -1; C::snd("grav"); C::fx("flipg", p.x, p.y); s.shake = 0.12; } }
static void warp(Player& p, Ent& e) { auto& m = C::lv->marks[e.to]; p.mode = Mode::Warp; p.mt = 0; p.tx = m.first; p.ty = m.second; p.vx = p.vy = 0; C::snd("burrow"); C::fx("warp", p.x, p.y); }
static void burrowStep(Ent& e, double, Player& p) { if (p.mode == Mode::None && p.ground && !p.dead && std::fabs(p.x - e.x) < 34 && std::fabs(p.y - e.y) < 12 && C::inp && C::inp->d) warp(p, e); }
static void doorStep(Ent& e, double, Player& p) { if (p.mode == Mode::None && p.ground && !p.dead && std::fabs(p.x - e.x) < 40 && std::fabs(p.y - e.y) < 20 && C::inp && C::inp->u && p.mt > 0.6) warp(p, e); }
static void cannonInit(Ent& e) { if (!e.v) e.v = 1500; if (undef(e.a)) e.a = 0.9; e.a0 = e.a; }
static void cannonStep(Ent& e, double dt, Player& p) {
  if (e.da) e.a = e.a0 + std::sin(e.t * 1.6) * e.da;
  e.ft = std::max(0.0, e.ft - dt);
  if (!p.dead && (p.mode == Mode::None || p.mode == Mode::Shot) && !(p.mode == Mode::Shot && p.ref == e.id && p.mt < 0.4) && !e.ft && C::hit(e, 2)) { p.mode = Mode::Cannon; p.ref = e.id; p.mt = 0; p.pound = 0; p.slide = false; p.ground = false; p.on = -1; C::snd("load"); }
}
static void loopStep(Ent& e, double, Player& p) { if (p.mode == Mode::None && p.ground && p.vx > 560 && p.x > e.x - 10 && p.x < e.x + 40 && std::fabs(p.y - e.y) < 30) { p.mode = Mode::Loop; p.ref = e.id; p.la = 0; p.lv = std::max(800.0, p.vx); p.x = e.x; C::snd("whoosh"); } }
static void cartStep(Ent& e, double, Player& p) { if (p.mode == Mode::None && !p.dead && C::hit(e, 0)) { p.mode = Mode::Cart; p.y = std::min(p.y, e.y); p.x = e.x; e.gone = true; C::snd("cart"); } }
static void cartendStep(Ent& e, double, Player& p) { if (p.mode == Mode::Cart && p.x > e.x) { p.mode = Mode::None; p.vy = -1000; p.vx = 420; p.ground = false; p.held = true; p.inv = std::max(p.inv, 1.0); C::snd("whoosh"); C::fx("cartoff", p.x, p.y); } }
static void pillowStep(Ent& e, double, Player& p) {
  if (p.mode == Mode::None && !p.dead && C::hit(e, 0)) { p.mode = Mode::Fly; p.g = 1; p.ground = false; p.on = -1; e.gone = true; auto a = std::make_unique<Auto>(); a->x = std::max(0.0, p.x - 320); a->v = e.v ? e.v : 230; a->x1 = e.x1; S().autoS = std::move(a); C::snd("power"); }
}
static void flyendStep(Ent& e, double, Player& p) { if (p.mode == Mode::Fly && p.x > e.x) { p.mode = Mode::None; S().autoS.reset(); p.vx = 300; C::fx("cartoff", p.x, p.y); C::snd("whoosh"); } }
// a level can hang its own surprises on a line in the world
static void trigStep(Ent& e, double, Player& p) {
  State& s = S();
  if (!e.on && !p.dead && p.x > e.x && (undef(e.y1) || (p.y > e.y1 && p.y < e.y2))) {
    e.on = 1;
    if (e.fn == "bright") { s.light = 1e6; s.flash = 0.6; s.shake = 0.8; s.wob = true; C::snd("star"); C::text(p.x, p.y - 160, "LET THERE BE LIGHT!"); }
  }
}
static void growStep(Ent& e, double, Player&) {
  if (e.t < 0.045) return;
  e.t = 0;
  int id = C::tile(e.c, e.r);
  if (e.r < 0 || (id != T::AIR && id != T::CLOUD && id != T::ONE) || e.n == 0) { e.gone = true; return; }
  C::setTile(e.c, e.r, T::VINE);
  if (e.n > 0) e.n--;
  e.r--;
}
// touching this star draws a constellation: a bridge of stars
static void cstarStep(Ent& e, double, Player&) {
  if (!e.on && C::hit(e, 6)) { e.on = 1; e.i = 0; e.t = 0; S().n++; C::snd("constel"); C::fx("star", e.x, e.y - 30, 9); C::score(200, e.x, e.y - 70); }
  if (e.on && e.i < (int)e.seg.size() && e.t > 0.05) { e.t = 0; auto [c, r] = e.seg[e.i++]; C::setTile(c, r, T::CLOUD); C::fx("spark", c * TS + 32, r * TS + 10); }
}
static void nothing(Ent&, double, Player&) {}

/* ---------- moving floors: where they are depends on the time only ---------- */
static double gey(double f) { return f < 0.12 ? 0 : f < 0.24 ? (f - 0.12) / 0.12 : f < 0.74 ? 1 : f < 0.92 ? 1 - (f - 0.74) / 0.18 : 0; }
static double wrap1(double v) { return std::fmod(std::fmod(v, 1) + 1, 1); }
static void platInit(Ent& e) { e.pw = e.w0 ? e.w0 : 150; e.st = 0; e.tt = 0; if (e.R && e.ty != "loop") { e.cx = e.x; e.cy = e.y; } }
static void platPlat(Ent& e, double dt) {
  State& s = S();
  const double t = s.t, a = (t * TAU) / (e.per ? e.per : 4) + e.ph;
  double x = e.x0, y = e.y0;
  const bool on = s.p.on == e.id && s.p.ground;
  const std::string& ty = e.ty;
  if (ty == "h") x += std::sin(a) * e.A;
  else if (ty == "v") y += std::sin(a) * e.A;
  else if (ty == "circ") { x = e.cx + std::sin(a) * e.R; y = e.cy - std::cos(a) * e.R; }
  else if (ty == "pend") { double q = std::sin(a) * (undef(e.A) ? 0.9 : e.A); x = e.cx + std::sin(q) * e.R; y = e.cy + std::cos(q) * e.R; e.ang = q; }
  else if (ty == "loop") { double d = std::fmod(std::fmod(t * e.v + e.ph, e.L) + e.L, e.L); x = e.x0 + d; y = e.y0 - std::fabs(std::sin(t * 4.4 + e.ph)) * (undef(e.A) ? 0 : e.A); }
  else if (ty == "gey") y = e.y0 - e.A * gey(wrap1((t + e.ph) / e.per));
  else if (ty == "lift") {  // starts when stepped on, waits at the end, comes back when Lulu is gone
    const double way = U::hypot(e.x1 - e.x0, e.y1 - e.y0), v = e.v ? e.v : 200;
    if (on && !e.st) { e.st = 1; C::snd("lift"); }
    if (e.st == 1) {
      e.tt = std::min(1.0, e.tt + (dt * v) / way);
      if (e.tt >= 1 && !on) { e.wt += dt; if (e.wt > 1.5) { e.st = 2; e.wt = 0; } }
      else if (!on && e.tt < 1) { e.wt += dt; if (e.wt > 2.5) { e.st = 2; e.wt = 0; } }
      else e.wt = 0;
    } else if (e.st == 2) { e.tt = std::max(0.0, e.tt - (dt * v * 1.6) / way); if (e.tt <= 0) e.st = 0; if (on) e.st = 1; }
    x = e.x0 + (e.x1 - e.x0) * e.tt; y = e.y0 + (e.y1 - e.y0) * e.tt;
  } else if (ty == "fall") {
    if (on && !e.st) { e.st = 0.001; C::snd("crumble"); }
    if (e.st) { e.st += dt; if (e.st > 0.45) { e.tt += 1700 * dt; e.fy += e.tt * dt; } if (e.st > 3.5) { e.st = 0; e.tt = 0; e.fy = 0; } }
    y = e.y0 + e.fy; e.off = e.st > 1.6;
  }
  if (ty == "loop" && !undef(e.px) && std::fabs(x - e.w0 / 2 - e.px) > 300) { if (on) s.p.on = -1; }
  e.x = x; e.y = y; e.px = x - e.pw / 2; e.py = y;
}

/* ---------- set pieces ---------- */
// the hill that turns out to be a sleeping giant sheep
static void berthaInit(Ent& e) { e.st = 0; e.H = 170; e.pw = 430; e.hardtop = true; e.wk = 0; }
static void berthaPlat(Ent& e, double dt) {
  State& s = S();
  const bool on = s.p.on == e.id && s.p.ground;
  if (e.st == 0) { if (on) e.wk += dt; if (e.wk > 0.7) { e.st = 1; e.tt = 0; s.shake = 1.2; C::snd("bertha"); C::text(e.x, e.y - 330, "BAAAAH?!"); } }
  else if (e.st == 1) { e.tt += dt; e.H = 170 + 130 * clamp(e.tt / 1.3, 0, 1); if (e.tt > 1.7) e.st = 2; }
  else if (e.st == 2) { if (on || e.go) { e.go = 1; e.x += 230 * dt; if (e.x >= e.x1) { e.x = e.x1; e.st = 3; e.tt = 0; C::snd("bertha"); } } }
  else if (e.st == 3) { e.tt += dt; e.H = 300 - 130 * clamp(e.tt / 1, 0, 1); }
  e.px = e.x - e.pw / 2; e.py = e.y - e.H;
}
// the giant gobstopper: rolls behind Lulu and flattens everything
static void gobInit(Ent& e) { e.R = 190; e.a = 0; State& s = S(); if (s.check && s.check->x > e.trig) { e.x = s.check->x - 950; e.on = 0; e.trig = s.check->x + 60; } }
static void gobStep(Ent& e, double dt, Player& p) {
  State& s = S();
  if (!e.on) { if (p.x > e.trig && p.x < e.x1) { e.on = 1; s.shake = 0.8; C::snd("gob"); e.x = std::max(e.x, p.x - 900); } return; }
  if (e.on == 2) { e.vy += 1800 * dt; e.y += e.vy * dt; e.x += 260 * dt; e.a += dt * 3; if (e.y > C::lv->h * TS + 500) e.gone = true; if (!e.spl && e.y > e.ly) { e.spl = true; s.shake = 1; C::snd("bigsplash"); C::fx("bigsplash", e.x, e.ly); } return; }
  const double gap = p.x - e.x, v = gap > 1000 ? 640 : gap > 620 ? 440 : 352;
  e.x += v * dt; e.a += (v / e.R) * dt;
  // rolls on the ground
  double gy = NaN;
  for (int r = std::max(0, fl((e.y - 420) / TS)); r < C::lv->h; r++) { int id = C::tile(fl((e.x + 60) / TS), r); if (id == T::ROCK || slopeOf(id)) { gy = r * TS; break; } }
  if (!undef(gy)) e.y += clamp(gy - e.y, -900 * dt, 700 * dt);
  e.rum += dt;
  if (e.rum > 0.3) { e.rum = 0; s.shake = std::max(s.shake, 0.2); C::fx("dust", e.x + 60, e.y, 4); }
  const double cy = e.y - e.R;
  for (int r = fl((cy - 150) / TS); r <= fl((e.y - 6) / TS); r++) for (int c = fl((e.x - 40) / TS); c <= fl((e.x + 150) / TS); c++) { int id = C::tile(c, r); if (id == T::BRICK || id == T::CRUMB || id == T::USED || id == T::GEMB || id == T::ONE) C::smash(c, r, true); }
  for (size_t i = 0; i < s.ents.size(); i++) { Ent& q = *s.ents[i]; if (C::def(q).foe && !q.dead && U::hypot(q.x - e.x, q.y - 30 - cy) < e.R + 20) C::kill(q, true, 0); }
  const double dx = p.x - e.x, dy = clamp(cy, p.y - p.h, p.y) - cy;
  if (!p.dead && U::hypot(dx, dy) < e.R - 6) C::die("gob");
  if (e.x > e.x1) { e.on = 2; e.vy = -200; C::snd("rumble"); }
}
// falls down when Lulu walks below
static void stalStep(Ent& e, double dt, Player& p) {
  if (!e.st) { if (std::fabs(p.x - e.x) < 110 && p.y > e.y && p.y - e.y < 900) { e.st = 0.001; C::snd("crack"); } return; }
  e.st += dt;
  if (e.st < 0.4) return;
  e.vy += 2600 * dt; e.y += e.vy * dt;
  if (C::hit(e, -4)) { C::hurt(e.x); e.vy = 900; }
  if (C::solidAt(e.x, e.y)) { e.gone = true; C::fx("smash", e.x, e.y - 30, T::STONE); C::snd("brick"); }
  if (e.y > C::lv->h * TS + 100) e.gone = true;
}
// comes down hard, goes up slowly
static void stampInit(Ent& e) { if (undef(e.A) || !e.A) e.A = 260; if (!e.per) e.per = 2.6; e.pw = 0; }
static void stampStep(Ent& e, double, Player& p) {
  State& s = S();
  const double f = wrap1((s.t + e.ph) / e.per), k = f < 0.4 ? 0 : f < 0.47 ? (f - 0.4) / 0.07 : f < 0.62 ? 1 : 1 - (f - 0.62) / 0.38, was = e.kk;
  e.kk = k; e.hits = f > 0.42 && f < 0.66; e.y = e.y0 + e.A * k;
  if (k == 1 && was < 1 && std::fabs(p.x - e.x) < 800) { C::snd("thud"); s.shake = std::max(s.shake, 0.15); C::fx("dust", e.x, e.y, 5); }
  if (C::hit(e, -8)) C::hurt(e.x);
}
// shots of enemies
static void esStep(Ent& e, double dt, Player& p) {
  e.vy += (undef(e.g) ? 1500 : e.g) * dt; e.x += e.vx * dt; e.y += e.vy * dt;
  if (C::hit(e, -4) && !p.dead) { C::hurt(e.x); e.gone = true; }
  if (e.t > (e.life ? e.life : 4) || (e.t > 0.1 && !e.thru && C::solidAt(e.x, e.y - 12))) { e.gone = true; C::fx("puff", e.x, e.y - 12); }
}

/* ---------- enemies ---------- */
static bool near(const Ent& e, double d) { return std::fabs(S().p.x - e.x) < d; }
static void fall(Ent& e, double dt) { e.vy = std::min(1200.0, e.vy + 3000 * dt); C::moveY(e, e.vy * dt); }
static void walk(Ent& e, double dt, double v, bool ledge) {
  if (!e.vx) e.vx = e.dir ? e.dir * v : S().p.x < e.x ? -v : v;
  e.vx = sgn(e.vx) * v;
  if (ledge && e.ground && !e.slope) {
    double x = e.x + sgn(e.vx) * (e.w / 2 + 4);
    int id = C::tile(fl(x / TS), fl((e.y + 6) / TS));
    if (!C::solid(id) && id != T::ONE && id != T::CLOUD && !slopeOf(id)) { int lo = C::tile(fl(x / TS), fl((e.y + 70) / TS)); if (!slopeOf(lo)) e.vx = -e.vx; }
  }
  if (C::moveX(e, e.vx * dt)) e.vx = -e.vx;
  fall(e, dt);
}
template <int V, bool LEDGE = true> static void walker(Ent& e, double dt, Player&) { walk(e, dt, V, LEDGE); }
// walks; after a stomp a shell remains that can be kicked
static bool shellStomp(Ent& e) {
  if (e.st == 1) { C::snd("kick"); e.st = 2; e.vx = S().p.x < e.x ? 720 : -720; e.kt = 0.25; return true; }
  e.st = 1; e.vx = 0; e.wt = 0; e.kt = 0.2; C::snd("stomp"); C::score(100, e.x, e.y - 60);
  return true;
}
template <int V> static void sheller(Ent& e, double dt, Player& p) {
  e.kt = std::max(0.0, e.kt - dt);
  if (!e.st) { walk(e, dt, V, true); return; }
  if (e.st == 1) {
    fall(e, dt); e.wt += dt;
    if (e.wt > 6) { e.st = 0; e.vx = 0; }
    if (!e.kt && C::hit(e, 2) && !p.dead && !(p.vy > 60 && p.y - (e.y - e.h) < 40)) { e.st = 2; e.vx = p.x < e.x ? 720 : -720; e.kt = 0.3; C::snd("kick"); C::fx("spark", e.x, e.y - 20); }
    return;
  }
  if (C::moveX(e, e.vx * dt)) { e.vx = -e.vx; C::snd("bump"); int c = fl((e.x + sgn(-e.vx) * 50) / TS), r = fl((e.y - 20) / TS); if (C::tile(c, r) == T::BRICK) C::smash(c, r); }
  fall(e, dt);
  for (size_t i = 0; i < S().ents.size(); i++) { Ent& q = *S().ents[i]; if (&q != &e && C::def(q).foe && !q.dead && std::fabs(q.x - e.x) < 52 && std::fabs(q.y - e.y) < 50) C::kill(q, true, 400); }
  if (std::fabs(e.x - p.x) > 1500) e.gone = true;
}
static void hop(Ent& e, double dt, Player& p, double per, double jv) {
  if (e.ground) { e.jt = (undef(e.jt) ? per * 0.6 : e.jt) - dt; e.vx = 0; if (e.jt <= 0) { e.jt = per; e.vy = -jv; e.vx = p.x < e.x ? -210 : 210; C::moveY(e, -2); } }
  if (e.vx && C::moveX(e, e.vx * dt)) e.vx = -e.vx;
  fall(e, dt);
}
static void frogStep(Ent& e, double dt, Player& p) { hop(e, dt, p, 1.3, 1050); }
static void muffinStep(Ent& e, double dt, Player& p) { hop(e, dt, p, 1.0, 900); }
static void ballStep(Ent& e, double dt, Player& p) { hop(e, dt, p, 0.25, 1150); }
template <int V> static void flier(Ent& e, double dt, Player&) {
  e.x += (e.dir ? e.dir : -1) * V * dt; e.y = e.y0 + std::sin(e.t * 3 + e.x0) * (undef(e.A) ? 50 : e.A);
  if (e.span && std::fabs(e.x - e.x0) > e.span) e.dir = e.x > e.x0 ? -1 : 1;
}
static void mouseStep(Ent& e, double dt, Player& p) {
  bool see = std::fabs(p.y - e.y) < 90 && near(e, 460);
  if (see && e.ground && !e.go) { e.go = 1.6; e.vx = p.x < e.x ? -1 : 1; C::snd("squeak"); }
  e.go = std::max(0.0, e.go - dt); walk(e, dt, e.go ? 380 : 70, true);
}
static void batStep(Ent& e, double dt, Player& p) {
  if (!e.st) {
    if (!e.hang) { e.y = e.y0 + std::sin(e.t * 2.6) * 14; e.x = e.x0 + std::sin(e.t * 1.1) * 26; e.face = p.x < e.x ? -1 : 1; }
    if (near(e, 330) && p.y > e.y - 40) { e.st = 1; e.t = 0; e.d = p.x < e.x ? -1 : 1; e.face = 0; e.y0 = e.y; e.bty = p.y - 30; C::snd("bat"); }
    return;
  }
  e.x += e.d * 250 * dt;
  double k = std::min(1.0, e.t / 0.8);
  e.y = e.t < 0.8 ? e.y0 + (e.bty - e.y0) * std::sin(k * 1.57) : e.y - 120 * dt + std::sin(e.t * 7) * 60 * dt;
  if (e.t > 4) e.gone = true;
}
static void planeStep(Ent& e, double dt, Player& p) {
  if (!e.st) { e.y = e.y0 + std::sin(e.t * 2) * 16; if (near(e, 520)) { e.st = 1; e.d = p.x < e.x ? -1 : 1; e.vx = e.d * 330; e.vy = 330; C::snd("whoosh"); } return; }
  if (e.y > p.y - 40) e.vy -= 900 * dt;
  e.vy = std::max(-240.0, e.vy - 260 * dt); e.x += e.vx * dt; e.y += e.vy * dt;
  if (e.t > 6) e.gone = true;
}
static Ent& es(double x, double y, const char* sk, double vx, double vy, double g = NaN, double life = 0, bool thru = false) { Ent o; o.sk = sk; o.vx = vx; o.vy = vy; o.g = g; o.life = life; o.thru = thru; return C::spawn(K_es, x, y, o); }
static void minerStep(Ent& e, double dt, Player& p) {
  fall(e, dt); e.face = p.x < e.x ? -1 : 1; e.cool = (undef(e.cool) ? 0.9 : e.cool) - dt;
  if (e.cool <= 0 && near(e, 620)) { e.cool = 2.1; es(e.x, e.y - 50, "rock", clamp((p.x - e.x) / 0.95, -520, 520), -760); e.sh = e.t; C::snd("throw"); }
}
static void lollyStep(Ent& e, double dt, Player& p) {
  fall(e, dt); e.face = p.x < e.x ? -1 : 1; e.cool = (undef(e.cool) ? 0.8 : e.cool) - dt;
  if (e.cool <= 0 && near(e, 700)) { e.cool = 1.9; es(e.x + e.face * 26, e.y - 46, "drop", e.face * 330, 0, 0, 2.4); e.sh = e.t; C::snd("spit"); }
}
static void soldierStep(Ent& e, double dt, Player& p) {
  bool see = near(e, 640) && std::fabs(p.y - e.y) < 160;
  if (see) {
    e.face = p.x < e.x ? -1 : 1; e.vx = e.face; fall(e, dt); e.cool = (undef(e.cool) ? 0.7 : e.cool) - dt;
    if (e.cool <= 0) { e.cool = 1.6; e.sh = e.t; es(e.x + e.face * 34, e.y - 38, "cork", e.face * 460, 0, 0, 2.2); C::snd("pop2"); }
  } else { walk(e, dt, 80, true); e.face = sgn(e.vx); }
}
static void nibStep(Ent& e, double dt, Player& p) {
  if (!e.d) e.d = -1;
  bool see = p.swim && U::hypot(p.x - e.x, p.y - e.y) < 420;
  if (see) { double a = std::atan2(p.y - 30 - e.y, p.x - e.x); e.vx += (std::cos(a) * 170 - e.vx) * dt * 2; e.vy += (std::sin(a) * 170 - e.vy) * dt * 2; if (std::fabs(e.vx) > 20) e.d = sgn(e.vx); }
  else { e.vx = e.d * 100; e.vy = std::sin(e.t * 2) * 20; if (std::fabs(e.x - e.x0) > 260) e.d = e.x > e.x0 ? -1 : 1; }
  if (C::moveX(e, e.vx * dt)) e.d = -e.d;
  double ny = e.y + e.vy * dt;
  if (C::tile(fl(e.x / TS), fl((ny - 44) / TS)) == T::WATER && C::tile(fl(e.x / TS), fl(ny / TS)) == T::WATER) e.y = ny;
}
static void jellyfStep(Ent& e, double, Player&) { double f = std::fmod(e.t * 0.55 + e.ph, 1); e.y = e.y0 - (undef(e.A) || !e.A ? 170 : e.A) * (0.5 - 0.5 * std::cos(f * TAU)); e.pu = f; }
static void ghostStep(Ent& e, double dt, Player& p) {
  bool look = (p.x < e.x) == (p.face > 0);
  e.shy = look && near(e, 600);
  if (e.shy) { e.vx *= 0.9; e.vy *= 0.9; }
  else if (near(e, 700)) { double a = std::atan2(p.y - 20 - e.y, p.x - e.x); e.vx += (std::cos(a) * 165 - e.vx) * dt * 2; e.vy += (std::sin(a) * 165 - e.vy) * dt * 2; }
  e.x += e.vx * dt; e.y += e.vy * dt; e.face = p.x < e.x ? -1 : 1;
}
static void cloudyStep(Ent& e, double dt, Player& p) {
  double d = clamp(p.x - e.x, -1, 1);
  e.vx = e.vx + d * 260 * dt; e.vx = clamp(e.vx, -120, 120);
  if (near(e, 760)) { e.x += e.vx * dt; if (e.span && std::fabs(e.x - e.x0) > e.span) { e.x = e.x0 + sgn(e.x - e.x0) * e.span; e.vx = 0; } }
  e.y = e.y0 + std::sin(e.t * 2) * 12; e.cool = (undef(e.cool) ? 1 : e.cool) - dt;
  if (e.cool <= 0 && near(e, 420)) { e.cool = 1.25; es(e.x + (C::rnd() - 0.5) * 40, e.y + 24, "rain", 0, 120, 900); C::snd("drip"); }
}
static void blimpInit(Ent& e) { e.hp = 5; }
static void blimpStep(Ent& e, double dt, Player& p) {
  State& s = S();
  e.flash = std::max(0.0, e.flash - dt);
  e.x = (s.autoS ? s.autoS->x + 1120 : e.x) + std::sin(e.t * 1.3) * 60; e.y = e.y0 + std::sin(e.t * 1.7) * 150; e.cool = (undef(e.cool) || !e.cool ? 1 : e.cool) - dt;
  if (e.cool <= 0) { e.cool = 1.3; double a = std::atan2(p.y - 40 - e.y, p.x - e.x); es(e.x - 50, e.y - 40, "drop", std::cos(a) * 380, std::sin(a) * 380, 0, 4, true); C::snd("spit"); }
  if (e.t > 16) { e.y0 -= 400 * dt; if (e.t > 19) e.gone = true; }
}

/* ---------- the table ---------- */
static std::vector<Def> makeDefs() {
  std::vector<Def> D(K_COUNT);
  using StepF = void (*)(Ent&, double, Player&);
  auto thing = [&](Kind k, const char* n, double w, double h, StepF st, bool always = false) -> Def& { Def& d = D[k]; d.name = n; d.w = w; d.h = h; d.step = st; d.always = always; return d; };
  auto foe = [&](Kind k, const char* n, StepF st, double w = 54, double h = 50) -> Def& { Def& d = thing(k, n, w, h, st); d.foe = true; return d; };
  thing(K_gem, "gem", 30, 36, gemStep); thing(K_star, "star", 46, 50, starStep); thing(K_item, "item", 44, 46, itemStep, true); thing(K_shot, "shot", 26, 26, shotStep, true);
  thing(K_spring, "spring", 60, 40, springStep); thing(K_check, "check", 60, 90, checkStep); thing(K_bed, "bed", 120, 90, bedStep, true); thing(K_sign, "sign", 60, 80, signStep);
  thing(K_lamp, "lamp", 56, 80, lampStep); thing(K_flip, "flip", 60, 110, flipStep); thing(K_burrow, "burrow", 90, 30, burrowStep); thing(K_door, "door", 80, 120, doorStep);
  thing(K_cannon, "cannon", 70, 80, cannonStep, true).init = cannonInit; thing(K_loop, "loop", 40, 200, loopStep, true); thing(K_cart, "cart", 90, 50, cartStep); thing(K_cartend, "cartend", 60, 600, cartendStep, true);
  thing(K_pillow, "pillow", 100, 50, pillowStep, true); thing(K_flyend, "flyend", 60, 2000, flyendStep, true); thing(K_trig, "trig", 40, 4000, trigStep, true); thing(K_grow, "grow", 40, 40, growStep, true);
  thing(K_cstar, "cstar", 60, 64, cstarStep, true); thing(K_mill, "mill", 40, 40, nothing, true); thing(K_deco, "deco", 40, 40, nothing);
  { Def& d = thing(K_plat, "plat", 150, 30, nullptr); d.init = platInit; d.plat = platPlat; }
  { Def& d = thing(K_bertha, "bertha", 560, 180, nothing); d.init = berthaInit; d.plat = berthaPlat; }
  thing(K_gob, "gob", 300, 380, gobStep, true).init = gobInit; thing(K_stal, "stal", 44, 90, stalStep, true); thing(K_stamp, "stamp", 120, 130, stampStep, true).init = stampInit; thing(K_es, "es", 26, 26, esStep, true);

  foe(K_bug, "bug", walker<105>); foe(K_gummy, "gummy", walker<125>, 48, 62);
  foe(K_snail, "snail", sheller<70>, 54, 54).onStomp = shellStomp; foe(K_clocky, "clocky", sheller<130>, 54, 58).onStomp = shellStomp;
  foe(K_hedge, "hedge", walker<85>, 54, 44).stomp = false; foe(K_crab, "crab", walker<140>, 64, 46).stomp = false; foe(K_sour, "sour", walker<150>, 52, 52).stomp = false;
  foe(K_frog, "frog", frogStep); foe(K_muffin, "muffin", muffinStep, 58, 60); foe(K_ball, "ball", ballStep, 58, 58);
  foe(K_bee, "bee", flier<120>, 52, 46).air = true; foe(K_donut, "donut", flier<90>, 60, 56).air = true;
  { Def& d = foe(K_comet, "comet", flier<330>, 56, 44); d.air = true; d.stomp = false; }
  foe(K_mouse, "mouse", mouseStep, 64, 44);
  { Def& d = foe(K_bat, "bat", batStep, 56, 46); d.air = true; d.range = 1000; }
  foe(K_plane, "plane", planeStep, 66, 40).air = true;
  foe(K_miner, "miner", minerStep, 54, 60); foe(K_lolly, "lolly", lollyStep, 46, 74); foe(K_soldier, "soldier", soldierStep, 46, 74);
  { Def& d = foe(K_nib, "nib", nibStep, 60, 44); d.air = true; d.stomp = false; }
  { Def& d = foe(K_jellyf, "jellyf", jellyfStep, 60, 70); d.air = true; d.stomp = false; }
  { Def& d = foe(K_ghost, "ghost", ghostStep, 56, 60); d.air = true; d.stomp = false; }
  foe(K_cloudy, "cloudy", cloudyStep, 80, 54).air = true;
  { Def& d = foe(K_blimp, "blimp", blimpStep, 110, 90); d.air = true; d.init = blimpInit; }

  thing(K_arena, "arena", 40, 40, Boss::arenaStep, true);
  { Def& d = thing(K_fistp, "fistp", 190, 120, Boss::fistStep, true); d.init = [](Ent& e) { e.pw = 190; e.off = true; e.hardtop = true; }; d.plat = Boss::fistPlat; }
  thing(K_zap, "zap", 60, 900, Boss::zapStep, true);
  return D;
}
static const std::vector<Def>& defsTable() { static const std::vector<Def> D = makeDefs(); return D; }
const Def& C::def(Kind k) { return defsTable()[k]; }
Kind C::kindOf(const std::string& n) { for (int i = 0; i < K_COUNT; i++) if (n == defsTable()[i].name) return (Kind)i; return K_COUNT; }
}  // namespace DH
