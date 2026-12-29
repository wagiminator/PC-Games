// DREAMHOP (native): the rules of the dream - tiles, movement, Lulu and the course of a level (counterpart of core.js)
#include "rules.h"
#include <cstring>

namespace DH {
static const Slope SL[6] = {{0, 1}, {1, 0}, {0, 0.5}, {0.5, 1}, {1, 0.5}, {0.5, 0}};
const Slope* slopeOf(int id) { return id >= T::UP && id <= T::DB ? &SL[id - T::UP] : nullptr; }
// 1: always solid, 2: solid at times
static int hardOf(int id) {
  switch (id) {
    case T::ROCK: case T::STONE: case T::BRICK: case T::GEMB: case T::POW: case T::SURP: case T::USED: case T::CRUMB: case T::CONVR: case T::CONVL: case T::ICE: case T::JELLY: case T::VBLOCK: return 1;
    case T::RED: case T::BLUE: case T::BEATA: case T::BEATB: case T::GLOW: return 2;
    default: return 0;
  }
}
bool isHard(int id) { return hardOf(id) != 0; }

namespace C {
std::unique_ptr<State> s;
std::shared_ptr<Level> lv;
bool cheat = false;
Hook* hook = nullptr;
Inp* inp = nullptr;

using U::clamp;
void fx(const char* n, double x, double y, double a) { if (hook) hook->fx(n, x, y, a); }
void text(double x, double y, const std::string& t) { if (hook) hook->text(x, y, t); }
void snd(const char* n) { if (hook) hook->snd(n); }
double rnd() { uint32_t r = s->rng; r ^= r << 13; r ^= r >> 17; r ^= r << 5; s->rng = r ? r : 1; return r / 4294967296.0; }

/* ---------- state ---------- */
Run newRun() { Run r; r.cheated = cheat; return r; }
// starts a level; `at` is the checkpoint to start from
State& start(std::shared_ptr<Level> level, Run& run, const Check* at0) {
  std::unique_ptr<Check> at(at0 ? new Check(*at0) : nullptr);  // (may belong to the state that is replaced here)
  lv = level;
  s = std::make_unique<State>();
  s->rng = 12345 + level->n * 77;
  s->map = level->map;
  s->run = &run;
  s->time = level->def.time;
  Player& p = s->p;
  p.x = level->startX; p.y = level->startY; p.w = K::W; p.h = K::H; p.g = 1; p.on = -1; p.ground = true;
  if (at) s->check = std::make_unique<Check>(*at);
  for (const Ent& e : level->ents) spawn(e.k, e.x, e.y, e);
  if (at) {
    p.x = at->x; p.y = at->y; p.g = at->g; s->sw = at->sw;
    if (at->mode == "fly") p.mode = Mode::Fly; else if (at->mode == "cart") p.mode = Mode::Cart;
    for (auto& e : s->ents) if (e->k == K_check && e->x <= at->x + 5 && std::fabs(e->x - at->x) < 6 && std::fabs(e->y - at->y) < 200) e->on = 1;
  }
  if (level->def.hasRise) { s->rise = std::make_unique<Rise>(level->def.rise); s->rise->on = false; }
  if (at && at->mode == "fly") { s->autoS = std::make_unique<Auto>(); s->autoS->x = std::max(0.0, at->x - 320); s->autoS->v = 230; }
  if (run.hearts <= 0) run.hearts = 3;
  for (auto& e : s->ents) if (def(*e).plat) def(*e).plat(*e, 0);
  return *s;
}
Ent& spawn(Kind k, double x, double y, const Ent& o) {
  const Def& d = def(k);
  auto e = std::make_unique<Ent>(o);
  e->k = k; e->x = x; e->y = y; e->x0 = x; e->y0 = y; e->w = d.w; e->h = d.h; e->id = s->nid++;
  if (d.init) d.init(*e);
  s->ents.push_back(std::move(e));
  return *s->ents.back();
}
Ent* byId(int id) { for (auto& e : s->ents) if (e->id == id) return e.get(); return nullptr; }

/* ---------- tiles ---------- */
int tile(int c, int r) { return c < 0 || c >= lv->w ? T::ROCK : r < 0 || r >= lv->h ? T::AIR : s->map[(size_t)r * lv->w + c]; }
void setTile(int c, int r, int v) { if (c >= 0 && c < lv->w && r >= 0 && r < lv->h) { s->map[(size_t)r * lv->w + c] = (uint8_t)v; if (hook) hook->tile(c, r); } }
int beat() { return (int)std::fmod(std::floor(s->t / K::BEAT), 2); }
bool solid(int id) {
  int h = hardOf(id);
  if (h < 2) return h == 1;
  switch (id) {
    case T::RED: return s->sw == 0;
    case T::BLUE: return s->sw == 1;
    case T::BEATA: return beat() == 0;
    case T::BEATB: return beat() == 1;
    default: return s->light > 0;
  }
}
bool solidAt(double x, double y) { return solid(tile(fl(x / TS), fl(y / TS))); }
// height of the slope at x in the tile column c, row r
double slopeY(int id, int c, int r, double x) {
  const Slope* q = slopeOf(id);
  if (!q) return NaN;
  double f = clamp(x / TS - c, 0, 1);
  return (r + 1) * TS - TS * (q->a + (q->b - q->a) * f);
}

/* ---------- movement of bodies (x: middle, y: feet) ---------- */
bool moveX(Body& b, double dx) {
  if (!dx) return false;
  int d = dx > 0 ? 1 : -1;
  double g = undef(b.g) || b.g == 0 ? 1 : b.g, nx = b.x + dx, ex = nx + d * b.w / 2;
  int c = fl(ex / TS);
  double y0 = g > 0 ? b.y - b.h + 5 : b.y + 5, y1 = g > 0 ? b.y - 5 : b.y + b.h - 5;
  if (b.slope) y1 -= 28;
  for (int r = fl(y0 / TS), re = fl(y1 / TS); r <= re; r++) if (solid(tile(c, r))) {
    // solid tile inside the body already (a block that has just appeared): let it out
    if (solid(tile(fl(b.x / TS), r))) continue;
    b.x = d > 0 ? c * TS - b.w / 2 - 0.01 : (c + 1) * TS + b.w / 2 + 0.01;
    return true;
  }
  b.x = nx;
  return false;
}
bool moveY(Body& b, double dy, bool who) {
  double g = undef(b.g) || b.g == 0 ? 1 : b.g, prev = b.y, ny = b.y + dy;
  bool was = b.ground;
  b.ground = false; b.slope = 0; b.tid = 0;
  if (dy * g >= 0) {
    double flo = NaN;
    int on = -1, id = 0;
    const double PX[3] = {b.x, b.x - b.w / 2 + 3, b.x + b.w / 2 - 3};
    if (g > 0) {
      int c = fl(b.x / TS), r0 = fl((prev - 1) / TS);
      bool slope = false;
      for (int r = r0 - 1; r <= r0 + 1; r++) {
        int t = tile(c, r);
        double sy = slopeY(t, c, r, b.x);
        if (undef(sy) || prev > sy + 34) continue;
        if (ny >= sy || (was && sy - prev < 32)) { if (undef(flo) || sy < flo) { flo = sy; id = t; slope = true; } }
      }
      if (!slope) {
        int r = fl(ny / TS);
        for (double px : PX) {
          int t = tile(fl(px / TS), r);
          if ((solid(t) && prev <= r * TS + 30) || ((t == T::ONE || t == T::CLOUD) && prev <= r * TS + 1.5 && !b.drop)) { flo = r * TS; id = t; break; }
        }
      } else b.slope = id;
      for (auto& ep : s->ents) {
        const Ent& e = *ep;
        if (undef(e.py) || e.off) continue;
        if (b.x + b.w / 2 <= e.px + 2 || b.x - b.w / 2 >= e.px + e.pw - 2) continue;
        if (prev <= e.py - std::min(0.0, e.pdy) + 3 && ny >= e.py - 0.01 && (undef(flo) || e.py < flo) && !(b.drop && !e.hardtop)) { flo = e.py; on = e.id; b.slope = 0; id = 0; }
      }
    } else {
      int r = fl(ny / TS);
      for (double px : PX) { int t = tile(fl(px / TS), r); if (solid(t) && prev >= (r + 1) * TS - 30) { flo = (r + 1) * TS; id = t; break; } }
    }
    if (!undef(flo)) { b.y = flo; b.land = b.vy * g; b.vy = 0; b.ground = true; b.tid = id; b.on = on; return true; }
    b.y = ny; b.on = -1;
    return false;
  }
  b.on = -1;
  double head = g > 0 ? ny - b.h : ny + b.h, m = b.w / 2 - 4;
  int r = fl(head / TS);
  int L = tile(fl((b.x - m) / TS), r), M = tile(fl(b.x / TS), r), R = tile(fl((b.x + m) / TS), r);
  // hidden blocks only stop Lulu, and only from below
  bool hidden = who && g > 0 && prev - b.h >= (r + 1) * TS - 1;
  auto hid = [&](int t) { return solid(t) || (hidden && (t == T::HGEM || t == T::HUP)); };
  if (hid(L) || hid(M) || hid(R)) {
    // slip round a corner that is only just touched
    if (who && !hid(M)) {
      if (hid(L) && !hid(R)) { double e = (std::floor((b.x - m) / TS) + 1) * TS - (b.x - m); if (e < 16) { b.x += e + 0.5; b.y = ny; return false; } }
      else if (hid(R) && !hid(L)) { double e = b.x + m - std::floor((b.x + m) / TS) * TS; if (e < 16) { b.x -= e + 0.5; b.y = ny; return false; } }
    }
    b.y = g > 0 ? (r + 1) * TS + b.h : r * TS - b.h;
    b.vy = 60 * g;
    if (who) bump(hid(M) ? fl(b.x / TS) : hid(L) ? fl((b.x - m) / TS) : fl((b.x + m) / TS), r);
    return true;
  }
  b.y = ny;
  return false;
}

/* ---------- blocks ---------- */
void bump(int c, int r) {
  int id = tile(c, r);
  Run& run = *s->run;
  double x = c * TS + TS / 2, y = r * TS;
  if (id != T::ROCK) s->bumps.push_back({c, r, 0});
  for (size_t i = 0; i < s->ents.size(); i++) { Ent& e = *s->ents[i]; if (def(e).foe && !e.dead && std::fabs(e.x - x) < 46 && std::fabs(e.y - y) < 8) kill(e, true, 200); }
  switch (id) {
    case T::GEMB: case T::HGEM: setTile(c, r, T::USED); fx("popgem", x, y); gem(1); break;
    case T::HUP: setTile(c, r, T::USED); item("lolly", x, y); snd("sprout"); break;
    case T::POW: setTile(c, r, T::USED); item(run.hearts < 3 && run.power > 0 ? "heart" : run.power == 0 ? "cape" : run.power == 1 ? "wand" : "sack", x, y); snd("sprout"); break;
    case T::SURP: { static const char* IT[5] = {"clock", "bubble", "bolt", "heart", "bubble"}; setTile(c, r, T::USED); item(IT[(c * 7 + r * 3 + lv->n) % 5], x, y); snd("sprout"); break; }
    case T::VBLOCK: { setTile(c, r, T::USED); s->n++; snd("vine"); Ent o; o.c = c; o.r = r - 1; o.n = -1; spawn(K_grow, x, y, o); break; }
    case T::BRICK: if (run.power > 0) smash(c, r); else { snd("bump"); fx("dust", x, y + TS, 3); } break;
    case T::ROCK: snd("bonk"); break;
    default: snd("bump");
  }
}
void smash(int c, int r, bool quiet) {
  int id = tile(c, r);  // (the browser version asked for the tile after it was gone: the pieces had the wrong colour)
  setTile(c, r, T::AIR);
  fx("smash", c * TS + TS / 2, r * TS + TS / 2, id);
  score(50);
  if (!quiet) snd("brick");
}
Ent& item(const std::string& k, double x, double y) { Ent o; o.it = k; o.up = 50; o.vx = s->p.x < x ? -150 : 150; return spawn(K_item, x, y, o); }
void score(double n, double x, double y) { if (s->run->cheated) return; s->run->score += n; if (!undef(x) && n >= 100) text(x, y, std::to_string((long long)n)); }
void gem(int n) { Run& r = *s->run; r.gems += n; score(n * 100); snd("gem"); while (r.gems >= 100) { r.gems -= 100; life(); } }
void life() { s->run->lives = std::min(99, s->run->lives + 1); snd("life"); text(s->p.x, s->p.y - 100, "1UP!"); }

/* ---------- hits ---------- */
void kill(Ent& e, bool flip, double pts) {
  if (e.dead) return;
  e.dead = flip ? 2 : 1; e.dt = 0; e.vy = flip ? -650 : 0; e.vx = flip ? (e.x < s->p.x ? -170 : 170) : 0;
  score(pts ? pts : 100, e.x, e.y - e.h);
  fx("pow", e.x, e.y - e.h / 2, flip);
  snd(flip ? "pop" : "stomp");
}
bool hurt(double srcX) {
  Player& p = s->p;
  Run& run = *s->run;
  if (p.inv > 0 || p.dead || s->shield > 0 || s->clear) return false;
  if (cheat) { run.cheated = true; p.inv = 0.5; return false; }
  s->hits++; p.inv = 1.8; s->shake = 0.25; fx("hurt", p.x, p.y - 40);
  if (run.power > 0) { run.power--; snd("hurt"); return true; }
  run.hearts--;
  if (run.hearts <= 0) { die(""); return true; }
  snd("hurt");
  if (p.mode == Mode::None && !p.swim) { p.vy = -620 * p.g; p.vx = srcX > p.x ? -330 : 330; p.ground = false; }
  return true;
}
// cheat: Lulu comes in again from above - over the last firm ground, in the cart over the next one, in flight inside the picture
static void comeback() {
  Player& p = s->p;
  auto firm = [](int c, int r) { return tile(c, r) == T::ROCK || slopeOf(tile(c, r)); };
  int w = lv->w;
  double x = s->hasSafe ? s->safeX : lv->startX, y = s->hasSafe ? s->safeY : lv->startY;
  p.g = 1;
  if (p.mode == Mode::Fly && s->autoS) {
    x = s->autoS->x + 200;
    int c0 = fl(x / TS), c = c0, r = 4;
    for (int q = 0; q < 12; q++) { c = c0 + (q >> 2); r = (s->boss ? fl((s->boss->fy - 580) / TS) : 0) + 3 + (q % 4) * 2; if (!solid(tile(c, r)) && !solid(tile(c, r - 1)) && !solid(tile(c + 1, r))) break; }
    p.x = c * TS + 32; p.y = r * TS + 40;
  } else {
    if (p.mode == Mode::Cart) {
      for (int c = fl(p.x / TS) + 1; c < w - 4; c++) {
        int r = 0;
        while (r < lv->h && !firm(c, r)) r++;
        if (r == 0) { while (r < lv->h && firm(c, r)) r++; while (r < lv->h && !firm(c, r)) r++; }
        if (r < lv->h && firm(c + 1, r) && firm(c + 2, r) && !solid(tile(c, r - 1)) && !solid(tile(c + 1, r - 1)) && !solid(tile(c + 2, r - 1))) { x = (c + 1) * TS + 32; y = r * TS; break; }
      }
    } else if (p.mode != Mode::Fly) p.mode = Mode::None;
    // as high as the ceiling allows
    int c = fl(x / TS), r = fl((y - 4) / TS), k = 0;
    while (k < 6 && r - 1 >= 0 && !solid(tile(c, r - 1))) { r--; k++; }
    p.x = x; p.y = k > 1 ? std::max(r * TS + p.h + 6, y - k * TS) : y;
  }
  p.vx = 0; p.vy = 0; p.on = -1; p.ground = false; p.pound = 0; p.slide = false; p.swim = false; snd("burrow"); fx("warp", p.x, p.y);
}
void die(const std::string& how) {
  Player& p = s->p;
  if (p.dead || s->clear) return;
  if (cheat) { s->run->cheated = true; if (how == "fall" || how == "crash" || how == "crush") comeback(); return; }
  s->run->hearts = 0; p.dead = 0.001; p.vx = 0; p.vy = 0; snd("die"); fx("die", p.x, p.y - 40);
  if (hook) hook->died();
}

/* ---------- Lulu ---------- */
static void pounded() {
  Player& p = s->p;
  s->shake = 0.22; snd("thud"); fx("shock", p.x, p.y);
  for (double px : {p.x - 14, p.x + 14}) {
    int c = fl(px / TS), r = fl((p.y + 4) / TS), id = tile(c, r);
    if (id == T::BRICK) { smash(c, r); p.ground = false; }
    else if (id == T::GEMB || id == T::POW || id == T::SURP) bump(c, r);
  }
  for (size_t i = 0; i < s->ents.size(); i++) { Ent& e = *s->ents[i]; if (def(e).foe && !e.dead && e.ground && std::fabs(e.x - p.x) < 130 && std::fabs(e.y - p.y) < 20) kill(e, true, 200); }
}
static void fire(const Inp& in) {
  Player& p = s->p;
  if (in.fire && s->run->power >= 2 && p.cd <= 0) {
    int n = 0;
    for (auto& e : s->ents) if (e->k == K_shot) n++;
    if (n < 4) { Ent o; o.vx = p.face * 820 + p.vx * 0.3; o.vy = -140 * p.g; spawn(K_shot, p.x + p.face * 30, p.y - 44 * p.g, o); p.cd = 0.22; p.shoot = 0.2; snd("shoot"); }
  }
}
static void wind(double dt) {
  Player& p = s->p;
  for (const Zone& z : lv->zones) if (p.x > z.x0 && p.x < z.x1 && p.y > z.y0 && p.y - p.h < z.y1 && p.y < lv->h * TS + 6) {
    bool on = !z.per || std::fmod(s->t + z.ph, z.per) < z.per * (z.duty ? z.duty : 0.5);
    if (!on) continue;
    if (z.fy) { double mx = z.max ? z.max : -520; p.vy += z.fy * dt; if (p.vy < mx) p.vy = mx; if (!p.swim) { p.ground = false; p.coy = 0; } }
    // an updraught that is stronger than gravity carries Lulu whether the jump button is held or not: without this the
    // stronger gravity of a short hop (see `rising` in step) outweighed it as soon as the button was let go
    if (z.fy < -K::GRAV && !p.swim) p.up = true;
    if (z.fx) { if (p.swim) p.vx += z.fx * dt; else moveX(p, z.fx * dt); }
  }
}
// spikes, liquids and the edges of the world
static void ends() {
  Player& p = s->p;
  double y0 = p.g > 0 ? p.y - p.h + 14 : p.y + 6, y1 = p.g > 0 ? p.y - 6 : p.y + p.h - 14;
  p.x = clamp(p.x, s->arena ? s->arena->x0 + 20 : 20, (s->arena ? s->arena->x1 : lv->w * TS) - 20);
  for (double x : {p.x - 10, p.x + 10}) for (double y : {y0, y1}) {
    int c = fl(x / TS), r = fl(y / TS), id = tile(c, r);
    if (id == T::SPIKE && y > r * TS + 26 && !p.slide) hurt();
    else if (id == T::SPIKED && y < r * TS + 38) hurt();
    else if (id == T::LIQ && y > r * TS + 22) { if (s->shield > 0 && p.vy > 0) p.vy = -1500; else die("liquid"); return; }
  }
  if (cheat && p.ground && p.on < 0 && (p.tid == T::ROCK || slopeOf(p.tid))) { s->hasSafe = true; s->safeX = p.x; s->safeY = p.y; }
  if (s->rise && s->rise->on && p.y - 20 > s->rise->y) die("liquid");
  if (p.g > 0 ? p.y - p.h > lv->h * TS + 20 : p.y + p.h < -20) die("fall");
}

static void control(const Inp& in, double dt) {
  Player& p = s->p;
  p.inv = std::max(0.0, p.inv - dt); p.cd = std::max(0.0, p.cd - dt); p.shoot = std::max(0.0, p.shoot - dt); p.mt += dt; p.skid = std::max(0.0, p.skid - dt);
  if (in.jumpHit) p.buf = 0.13; else p.buf = std::max(0.0, p.buf - dt);
  const int mx = (in.r ? 1 : 0) - (in.l ? 1 : 0), my = (in.d ? 1 : 0) - (in.u ? 1 : 0);
  // after the hug at the end of the storm there is no ground: Lulu and the little cloud stay in the air
  if (s->clear && s->boss && s->boss->sad) { p.vx = p.vy = 0; return; }
  if (s->clear) { p.vy = std::min(K::FALL, p.vy + K::GRAV * dt); moveY(p, p.vy * dt); return; }

  // scripted ways of travelling
  if (p.mode == Mode::Loop) {
    Ent& e = *byId(p.ref);
    p.la += (p.lv / e.R) * dt;
    double a = std::min(p.la, U::PI * 2);
    p.x = e.x + std::sin(a) * e.R + (a / 6.283) * 40; p.y = e.y - e.R + std::cos(a) * e.R;
    if (p.la >= U::PI * 2) { p.mode = Mode::None; p.vx = p.lv; p.vy = 0; p.y = e.y; p.ground = true; p.slide = true; }
    return;
  }
  if (p.mode == Mode::Cannon) {
    Ent& e = *byId(p.ref);
    p.x = e.x; p.y = e.y; p.vx = p.vy = 0;
    if ((p.buf > 0 && p.mt > 0.15) || p.mt > 3) {
      p.buf = 0; p.mode = Mode::Shot; p.mt = 0; p.vx = std::cos(e.a) * e.v; p.vy = -std::sin(e.a) * e.v; p.aT = 0;
      if (e.dx) {  // a cannon with an aim (dx, dy pixels away) hits it from every angle: the angle only decides how high the way is
        const double c = std::cos(e.a), v = std::sqrt(1500 * e.dx * e.dx / (2 * c * c * (e.dx * std::tan(e.a) + e.dy)));
        p.ax = e.x; p.ay = e.y; p.vx = p.avx = v * c; p.vy = p.avy = -v * std::sin(e.a); p.aT = e.dx / (v * c);
      }
      p.face = p.vx < 0 ? -1 : 1; e.ft = 0.4; p.ref = e.id; s->shake = 0.25; snd("cannon");
      fx("boom", e.x + std::cos(e.a) * 60, e.y - 40 - std::sin(e.a) * 60);
    }
    return;
  }
  if (p.mode == Mode::Shot && p.aT > 0) {  // on the way to the next cannon or landing place: nothing can go wrong
    const double t = std::min(p.mt, p.aT);
    p.x = p.ax + p.avx * t; p.y = p.ay + p.avy * t + 750 * t * t; p.vy = p.avy + 1500 * t;
    if (p.mt >= p.aT) { p.aT = 0; p.mode = Mode::None; p.vx = 300; p.vy = 0; }
    ends(); return;
  }
  if (p.mode == Mode::Shot) {
    p.vy += 1500 * dt; p.vx += mx * 500 * dt;
    if (moveX(p, p.vx * dt)) p.vx *= -0.3;
    moveY(p, p.vy * dt, true);
    if (p.ground || p.mt > 1.6 || (p.vy > 300 && p.mt > 0.5)) p.mode = Mode::None;
    ends(); return;
  }
  if (p.mode == Mode::Warp) {
    p.vx = p.vy = 0;
    if (p.mt < 0.45) return;
    if (!p.warped) { p.warped = true; p.x = p.tx; p.y = p.ty; p.g = 1; fx("warp", p.x, p.y); }
    if (p.mt > 0.9) { p.mode = Mode::None; p.warped = false; p.ground = true; }
    return;
  }
  if (p.mode == Mode::Fly) {
    Auto* a = s->autoS.get();
    const double sp = 470;
    p.vx += (mx * sp - p.vx) * std::min(1.0, dt * 9); p.vy += (my * sp * 0.92 - p.vy) * std::min(1.0, dt * 9);
    if (in.jump && !in.d) p.vy = std::min(p.vy, -sp * 0.9);
    double adv = a && !a->stop ? a->v * dt : 0;
    moveX(p, p.vx * dt + adv);
    if (p.y - p.h + p.vy * dt < 6) p.vy = std::max(0.0, p.vy);
    if (p.y + p.vy * dt > lv->h * TS - 8) p.vy = std::min(0.0, p.vy);
    moveY(p, p.vy * dt); p.ground = false; p.on = -1;
    if (s->boss) {  // the picture stands still in an arena
      double y0 = s->boss->fy - 580 + p.h + 46, y1 = s->boss->fy + 104;
      if (p.y < y0) { p.y = std::min(y0, p.y + 900 * dt); p.vy = std::max(0.0, p.vy); }
      if (p.y > y1) { p.y = y1; p.vy = std::min(0.0, p.vy); }
    }
    if (a) { double x0 = a->x + 50, x1 = a->x + 1180; if (p.x < x0) { if (moveX(p, x0 - p.x) || p.x < x0 - 60) die("crush"); } if (p.x > x1) p.x = x1; }
    if (p.cd <= 0) { Ent o; o.vx = 1150; o.vy = 0; o.fly = true; spawn(K_shot, p.x + 50, p.y - 44, o); p.cd = 0.17; p.shoot = 0.15; snd("shoot"); }
    ends(); return;
  }

  // water
  bool cw = tile(fl(p.x / TS), fl((p.y - 40) / TS)) == T::WATER, wasSwim = p.swim;
  p.swim = cw;
  if (cw) {
    if (!wasSwim) { fx("splash", p.x, fl((p.y - 40) / TS) * TS, std::fabs(p.vy)); snd("splash"); p.vy *= 0.35; p.pound = 0; p.ground = false; }
    if (mx) p.face = mx;
    const double sp = 330;
    p.vx += (mx * sp - p.vx) * std::min(1.0, dt * 5); p.vy += (my * sp + (my ? 0 : 45) - p.vy) * std::min(1.0, dt * 5);
    if (p.buf > 0) {
      p.buf = 0;
      bool up = tile(fl(p.x / TS), fl((p.y - 96) / TS)) != T::WATER;
      if (up && !in.d) { p.vy = -1180; p.y -= 34; p.swim = false; snd("jump"); }
      else { double a = mx || my ? std::atan2(my, mx) : -U::PI / 2; p.vx = std::cos(a) * 620; p.vy = std::sin(a) * 620; snd("swim"); fx("bubbles", p.x, p.y - 40); }
    }
    p.held = in.jump; wind(dt); moveX(p, p.vx * dt); moveY(p, p.vy * dt, true); p.run += dt * 2; fire(in); ends(); return;
  }
  if (wasSwim && p.vy < 0 && p.vy > -500) p.vy *= 0.6;

  // climbing
  bool vine = tile(fl(p.x / TS), fl((p.y - 36) / TS)) == T::VINE;
  if (p.mode == Mode::Climb) {
    if (!vine) { p.mode = Mode::None; if (in.u) p.vy = -760; }
    else {
      p.vx = mx * 170; p.vy = my * 300;
      if (my) p.run += dt * 1.6;
      p.ground = false;
      if (mx) p.face = mx;
      if (p.buf > 0) { p.buf = 0; p.mode = Mode::None; p.vy = -1050; p.held = true; snd("jump"); }
      else { moveX(p, p.vx * dt); moveY(p, p.vy * dt, true); if (p.ground && my > 0) p.mode = Mode::None; ends(); return; }
    }
  } else if ((vine && in.u && !p.ground && p.vy > -700) || (vine && in.u && p.ground && !in.jumpHit)) {
    p.mode = Mode::Climb; p.vx = 0; p.vy = 0; p.pound = 0; p.x += (fl(p.x / TS) * TS + TS / 2 - p.x) * 0.5; ends(); return;
  }

  const bool cart = p.mode == Mode::Cart;
  Ent* ride = p.on >= 0 ? byId(p.on) : nullptr;
  // carried along by what Lulu stands on
  if (ride && p.ground) { if (std::fabs(ride->pdx) < 60) { moveX(p, ride->pdx); p.y += ride->pdy; } }
  const double lowg = lv->def.grav ? lv->def.grav : 1;
  const bool wasGround = p.ground, ice = p.ground && p.tid == T::ICE;
  const double conv = p.ground ? (p.tid == T::CONVR ? 210 : p.tid == T::CONVL ? -210 : 0) : 0;
  // slides: down on a slope, or on the sugar slopes by themselves
  const Slope* q = slopeOf(p.slope);
  const bool slip = lv->def.slip;
  bool slid = false;
  if (q && p.ground && (slip || in.d)) {
    int dir = q->a < q->b ? -1 : 1;
    double st = std::fabs(q->b - q->a);
    if (!(mx == -dir && !slip)) { p.vx += dir * (p.vx * dir < -200 ? 300 : 900 + st * 1700) * dt; p.slide = slid = true; }
  }
  if (p.slide && !slid) { if (p.ground && std::fabs(p.vx) <= K::RUN) p.slide = false; }
  const double max = p.slide ? K::SLIDE : K::RUN;
  if (cart) { p.vx += (590 - p.vx) * std::min(1.0, dt * 4); p.face = 1; }
  else if (p.pound) p.vx = 0;
  else if (mx) {
    bool turn = p.vx * mx < 0, over = std::fabs(p.vx) > K::RUN && !turn;
    if (turn && p.ground && std::fabs(p.vx) > 260 && !p.skid) { p.skid = 0.18; fx("dust", p.x, p.y, 2); }
    if (over) { if (!slid && p.ground) p.vx -= sgn(p.vx) * 320 * dt; }
    else p.vx += mx * (p.ground ? (ice ? 900.0 : turn ? 4200.0 : 2500.0) : 2100.0) * dt;
    if (!over && std::fabs(p.vx) > K::RUN && !p.slide) p.vx = mx * K::RUN;
    p.face = mx;
  } else if (p.ground && !slid) { double f = (p.slide ? 700 : ice ? 260 : 3300) * dt; p.vx = std::fabs(p.vx) <= f ? 0 : p.vx - sgn(p.vx) * f; }
  else if (!p.ground && !p.slide) p.vx -= p.vx * std::min(1.0, dt * 1.6);
  p.vx = clamp(p.vx, -max, max);

  // jumping, with a little patience before and after the edge
  p.coy = p.ground ? 0.1 : p.coy - dt; p.drop = false;
  if (p.buf > 0 && p.coy > 0) {
    if (in.d && p.ground && !cart && (p.tid == T::ONE || p.tid == T::CLOUD || (ride && !ride->hardtop))) { p.drop = true; p.y += 3; p.buf = 0; p.coy = 0; p.ground = false; p.dropT = 0.12; }
    else {
      p.vy = K::JUMP * p.g * (lowg < 1 ? 0.86 : 1) + (ride && ride->pdy < 0 ? std::max(-240.0, ride->pdy / dt * 0.5) : 0);
      p.buf = 0; p.coy = 0; p.ground = false; p.on = -1; p.slope = 0; p.held = true; p.jumped = true; snd(cart ? "cartjump" : "jump"); fx("jump", p.x, p.y);
      if (lv->def.flipJump) { s->sw ^= 1; snd("flip"); fx("flip"); }
    }
  }
  // (in the browser version dropT could end just below zero, which counts as "still dropping": no more bombs until the next life)
  if (p.dropT > 0) { p.dropT = std::max(0.0, p.dropT - dt); p.drop = true; }
  if (!in.jump) p.held = false;
  const bool rising = p.vy * p.g < 0;
  double gr = K::GRAV * lowg;
  if (rising && !p.held && !p.up) gr *= 2.3;
  if (!rising) p.up = false;
  p.glide = !p.ground && !cart && s->run->power > 0 && !rising && in.jump && !p.pound;
  if (in.dHit && !p.ground && !cart && !p.pound && p.g > 0 && !p.dropT) { p.pound = 1; p.vy = -260; p.vx = 0; p.mt = 0; snd("pound"); }
  if (p.pound && p.mt > 0.14) p.vy = 1500;
  p.vy += gr * p.g * dt; wind(dt);
  const double cap = p.glide ? K::GLIDE : p.pound ? 1500 : K::FALL * (lowg < 1 ? 0.6 : 1);
  if (p.vy * p.g > cap) p.vy = p.glide ? p.g * std::max(cap, p.vy * p.g - 5200 * dt) : cap * p.g;
  if (conv) moveX(p, conv * dt);
  if (moveX(p, p.vx * dt)) { if (cart) { hurt(); die("crash"); } else { p.vx = 0; p.slide = false; } }
  const double ramp = !p.jumped && wasGround && q && p.slide && (q->b - q->a) * p.vx > 0 ? std::fabs(q->b - q->a) : 0;
  if (p.jumped) { p.ground = false; p.jumped = false; }
  moveY(p, p.vy * dt, true);
  if (ramp && !p.ground) { if (std::fabs(p.vx) > 330) p.vx = sgn(p.vx) * K::SLIDE; p.vy = -1150 * ramp; p.up = true; snd("whoosh"); }  // off the end of a ramp
  if (p.ground) {
    if (!wasGround) { p.chain = 0; if (p.land > 500) { fx("land", p.x, p.y, p.land); snd("land"); } }
    if (p.pound && p.mt > 0.05) pounded();
    if (p.tid == T::JELLY) { p.vy = (in.jump ? -1950 : -1500) * p.g; p.ground = false; p.coy = 0; p.pound = 0; p.up = true; snd("jelly"); s->bumps.push_back({fl(p.x / TS), fl((p.y + 4) / TS), 0}); }
    p.pound = p.ground ? 0 : p.pound;
    for (double px : {p.x - p.w / 2 + 3, p.x + p.w / 2 - 3}) {
      int c = fl(px / TS), r = fl((p.y + 2) / TS);
      if (p.g > 0 && tile(c, r) == T::CRUMB) {
        bool has = false;
        for (auto& k : s->crumb) if (k.c == c && k.r == r) has = true;
        if (!has) { s->crumb.push_back({c, r, 0}); snd("crumble"); }
      }
    }
  }
  p.run += std::fabs(p.vx) * dt * 0.0052;
  if (mx || in.jump || !p.ground) p.idle = 0; else { p.idle += dt; if (p.idle > 7 && p.idle - dt <= 7) snd("yawn"); }
  fire(in); ends();
}

/* ---------- one step of the dream (1/60 s) ---------- */
static void touch(Ent& e, const Def& d) {
  Player& p = s->p;
  if (p.dead || s->clear || p.mode == Mode::Warp) return;
  double py0 = p.g > 0 ? p.y - p.h + 8 : p.y, py1 = p.g > 0 ? p.y : p.y + p.h - 8;
  if (std::fabs(p.x - e.x) > (p.w + e.w) / 2 - 4 || py1 < e.y - e.h || py0 > e.y - 3) return;
  if (s->shield > 0 || p.slide || p.mode == Mode::Shot || p.mode == Mode::Loop) { if (!d.tough) kill(e, true, 200); return; }
  if (p.mode == Mode::Fly || p.swim) { hurt(e.x); return; }
  bool above = p.g > 0 ? p.vy > 60 && p.y - (e.y - e.h) < 40 : p.vy < -60 && e.y - p.y < 40;
  if (above && d.stomp) {
    static const double PTS[6] = {100, 200, 400, 800, 1000, 2000};
    p.chain++;
    if (p.mode == Mode::Cart || !d.onStomp || !d.onStomp(e)) kill(e, false, PTS[std::min(5, p.chain - 1)]);
    if (p.chain == 6) life();
    p.vy = (p.held ? -1330 : -880) * p.g; p.up = true; p.pound = 0; p.ground = false;
  } else hurt(e.x);
}
void step(Inp& in, double dt) {
  State& S = *s;
  S.t += dt; S.phaseT += dt;
  S.freeze = std::max(0.0, S.freeze - dt); S.shield = std::max(0.0, S.shield - dt); S.shake = std::max(0.0, S.shake - dt); S.flash = std::max(0.0, S.flash - dt);
  if (S.light > 0) { S.light = std::max(0.0, S.light - dt); if (!S.light) snd("dark"); }
  Player& p = S.p;
  if (p.dead) { p.dead += dt; if (p.dead > 0.45) { if (!p.up2) { p.up2 = true; p.vy = -1150; } p.vy += 2600 * dt; p.y += p.vy * dt; } return; }
  if (lv->def.beat && std::floor(S.t / K::BEAT) != std::floor((S.t - dt) / K::BEAT)) snd("tick");
  if (S.autoS && !S.autoS->stop && !S.clear) { Auto& a = *S.autoS; a.x += a.v * dt; double mx = a.x1 ? a.x1 : lv->w * TS - 1280; if (a.x > mx) { a.x = mx; a.stop = true; } }
  const double act = S.autoS ? S.autoS->x + 640 : p.x;
  for (size_t i = 0; i < S.ents.size(); i++) {
    Ent& e = *S.ents[i];
    const Def& d = def(e);
    if (d.plat) { double x = e.px, y = e.py; d.plat(e, dt); e.pdx = undef(x) ? 0 : e.px - x; e.pdy = undef(y) ? 0 : e.py - y; }
  }
  control(in, dt);
  if (S.rise && !S.clear) {
    Rise& q = *S.rise;
    if (!q.on) { if (p.y < q.start) { q.on = true; snd("rumble"); S.shake = 0.6; } }
    else q.y = std::max(q.end, q.y - q.v * dt - std::max(0.0, q.y - p.y - q.gap) * dt * q.pull);
  }
  for (int i = (int)S.crumb.size() - 1; i >= 0; i--) {
    Crumb& k = S.crumb[i];
    k.t += dt;
    if (k.t >= 0.5 && k.t - dt < 0.5) { setTile(k.c, k.r, T::AIR); fx("smash", k.c * TS + 32, k.r * TS + 32, T::CRUMB); }
    if (k.t > 3.5) { double x = k.c * TS + 32, y = k.r * TS; if (std::fabs(p.x - x) > 60 || p.y < y - 2 || p.y - p.h > y + 66) { setTile(k.c, k.r, T::CRUMB); S.crumb.erase(S.crumb.begin() + i); } }
  }
  for (int i = (int)S.bumps.size() - 1; i >= 0; i--) { S.bumps[i].t += dt; if (S.bumps[i].t > 0.3) S.bumps.erase(S.bumps.begin() + i); }
  auto& L = S.ents;
  for (size_t i = 0; i < L.size(); i++) {
    Ent& e = *L[i];
    const Def& d = def(e);
    if (e.gone || !d.step) continue;
    if (!e.awake && !d.always) { if (std::fabs(e.x - act) < d.range && std::fabs(e.y - p.y) < 1100) e.awake = true; else continue; }
    if (e.dead) { e.dt += dt; if (e.dead > 1) { e.vy += 2600 * dt; e.y += e.vy * dt; e.x += e.vx * dt; } if (e.dt > (e.dead > 1 ? 1.4 : 0.5)) e.gone = true; continue; }
    e.t += dt;
    if (d.foe && S.freeze > 0) { touch(e, d); continue; }
    d.step(e, dt, p);
    if (d.foe && !e.gone) { if (e.y > lv->h * TS + 120 && !d.air) { e.gone = true; continue; } touch(e, d); }
  }
  size_t n = 0;
  for (size_t i = 0; i < L.size(); i++) if (!L[i]->gone) { if (n != i) L[n] = std::move(L[i]); n++; }
  L.resize(n);
  if (S.boss) Boss::step(*S.boss, dt);
  if (!S.clear) { S.time -= dt; if (S.time <= 0) S.time = 0; }
}
bool hit(const Ent& e, double m) {
  const Player& p = s->p;
  double y0 = p.g > 0 ? p.y - p.h : p.y, y1 = p.g > 0 ? p.y : p.y + p.h;
  return std::fabs(p.x - e.x) < (p.w + e.w) / 2 + m && y1 > e.y - e.h - m && y0 < e.y + m;
}
void clear() { if (s->clear) return; s->clear = true; s->phaseT = 0; s->p.vx = 0; s->p.mode = Mode::None; s->p.inv = 9; if (hook) hook->cleared(); }
void checkpoint(const Ent& e) { s->check = std::make_unique<Check>(Check{e.x, e.y - 2, s->sw, s->p.g, e.mode, s->got}); }
}  // namespace C
}  // namespace DH
