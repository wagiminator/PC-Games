// DREAMHOP (native): the five guardians of the clock pieces (counterpart of bosses.js)
#include "rules.h"

namespace DH {
using U::clamp;
namespace Boss {
const BDef DEF[5] = {{"GRUMPY TOADSTOOL", 5, 170, 190}, {"MOLE KING ROCKBERT", 5, 200, 170}, {"BUBBLEGUM BLOB", 5, 180, 170}, {"JOLLY JACK", 5, 120, 120}, {"THE NIGHTMARE", 3, 260, 190}};
static State& S() { return *C::s; }
static double or_(double a, double b) { return undef(a) || a == 0 ? b : a; }

// the arena starts its boss as soon as Lulu is inside
void arenaStep(Ent& e, double, Player& p) {
  State& s = S();
  if (e.on || p.dead || !(p.x > e.x0a + 330 && p.x < e.x1a && p.y > e.fy - 700 && p.y < e.fy + 80)) return;
  e.on = 1;
  s.arena = std::make_unique<Arena>(Arena{e.x0a, e.x1a});
  const BDef& d = DEF[e.n];
  s.boss = std::make_unique<BossS>();
  BossS& b = *s.boss;
  b.n = e.n; b.x = e.x1a - 260; b.y = e.fy; b.fy = e.fy; b.x0 = e.x0a; b.x1 = e.x1a; b.w = d.w; b.h = d.h; b.hp = d.hp; b.max = d.hp;
  if (e.n == 4) { b.x = (e.x0a + e.x1a) / 2; b.y = e.fy - 900; }
  C::snd("bossin"); s.shake = 0.8;
}
static Ent& es(double x, double y, double vx, double vy, const char* sk, double g = NaN, double life = 0, bool thru = false) { Ent o; o.sk = sk; o.vx = vx; o.vy = vy; o.g = g; o.life = life; o.thru = thru; return C::spawn(K_es, x, y, o); }
static void set(BossS& b, const char* st, double t) { b.st = st; b.tt = t; }
static void second(BossS& b);
static void sadNow(BossS& b);

bool hit(BossS& b, double dmg) {
  State& s = S();
  if (b.inv > 0 || b.dead) return false;
  b.hp -= dmg; b.inv = dmg >= 1 ? 1.1 : 0.12; b.fl = 0.25;
  if (dmg >= 1) { C::snd("bosshit"); s.shake = 0.3; C::fx("pow", or_(b.hx, b.x), or_(b.hy, b.y - b.h) + 20, 1); } else C::snd("hit");
  if (b.hp <= 0.001) {
    if (b.n == 4 && !b.ph) { b.hp = 0.01; second(b); return true; }
    b.dead = 0.001; b.hp = 0; C::score(10000, b.x, b.y - b.h); C::snd("bossdie"); s.shake = 1;
    for (size_t i = 0; i < s.ents.size(); i++) { Ent& e = *s.ents[i]; if (C::def(e).foe && !e.dead) C::kill(e, true, 0); else if (e.k == K_es) e.gone = true; }
    if (C::hook) C::hook->bossdead();
  }
  return true;
}
// meets Lulu: from above on the soft spot, or it hurts
static void meet(BossS& b, double x, double y, double w, double h, bool soft, bool bounce = false) {
  State& s = S();
  Player& p = s.p;
  if (p.dead || s.clear || b.dead) return;
  if (std::fabs(p.x - x) > (p.w + w) / 2 || p.y < y - h || p.y - p.h > y - 4) return;
  if (p.vy > 40 && p.y - (y - h) < 60) {
    if (soft && hit(b, 1)) { p.vy = -1300; p.up = true; } else { p.vy = -1100; p.up = true; if (!soft) C::snd(bounce ? "jelly" : "clink"); }
    p.ground = false; p.pound = 0; p.on = -1; p.vx = p.x < x ? -300 : 300; b.sq = 0.3;
    return;
  }
  if (b.inv > 0.3) return;
  C::hurt(x);
}
static bool meetHit(BossS& b, double x, double y, double w, double h) { double hp = b.hp; meet(b, x, y, w, h, true); return b.hp < hp; }
bool shot(BossS& b, Ent& q) {
  if (b.dead || b.st == "under" || b.st == "in" || b.sad) return false;
  const double x = undef(b.hx) ? b.x : b.hx, y = undef(b.hy) ? b.y : b.hy + 90, w = b.ph ? 260 : b.w, h = b.ph ? 230 : b.h;
  if (std::fabs(q.x - x) > w / 2 + 10 || q.y < y - h || q.y > y + 20) return false;
  if (b.ph) { if (b.inv <= 0) { b.hp -= 1; b.inv = 0.05; b.fl = 0.08; C::snd("hit"); if (b.hp <= 0) sadNow(b); } return true; }
  hit(b, 0.25);
  return true;
}

// hops after Lulu; every landing sends waves of spores along the ground
static void toad(BossS& b, double dt, Player& p) {
  if (b.st == "in") { if (b.tt <= 0) set(b, "wait", 0.8); }
  b.face = p.x < b.x ? -1 : 1; b.vy += 2600 * dt; b.y += b.vy * dt; b.x = clamp(b.x + b.vx * dt, b.x0 + 120, b.x1 - 120);
  if (b.y >= b.fy) {
    if (b.vy > 500) {
      S().shake = 0.35; C::snd("thud"); b.sq = 0.3; C::fx("dust", b.x - 70, b.fy, 5); C::fx("dust", b.x + 70, b.fy, 5);
      for (int d : {-1, 1}) es(b.x + d * 90, b.fy, d * (300 + (5 - b.hp) * 25), 0, "spore", 0, 1.7, true).h = 34;
    }
    b.y = b.fy; b.vy = 0; b.vx = 0;
    if (b.st != "in" && b.tt <= 0) {
      b.k++;
      if (b.k % 4 == 0) { b.vy = -1500; b.vx = clamp((p.x - b.x) / 1.15, -520, 520); set(b, "hop", 1.9); C::snd("squeal"); }
      else { b.vy = -900; b.vx = b.face * (190 + (5 - b.hp) * 22); set(b, "hop", b.hp < 3 ? 1.0 : 1.35); }
    }
  }
  meet(b, b.x, b.y, b.w, b.h, true);
}
// digs below the arena, comes up under Lulu and throws rocks
static void mole(BossS& b, double dt, Player& p) {
  const bool up = b.st == "up";
  b.face = p.x < b.x ? -1 : 1;
  if (b.st == "in") { b.rise = clamp(b.rise + dt * 2, 0, 1); if (b.tt <= 0) set(b, "down", 0.35); }
  else if (b.st == "under") {
    b.rise = 0;
    const double v = 330 + (5 - b.hp) * 30;
    if (b.tt > 0.55) b.x = clamp(b.x + clamp(p.x - b.x, -v * dt, v * dt), b.x0 + 150, b.x1 - 150);
    else if (!b.warn) { b.warn = true; C::snd("rumble"); }
    if (C::rnd() < dt * 12) C::fx("dust", b.x, b.fy, 1);
    if (b.tt <= 0) { b.warn = false; set(b, "rise", 0.22); C::snd("laugh"); S().shake = 0.3; }
  }
  else if (b.st == "rise") {
    b.rise = clamp(1 - b.tt / 0.22, 0, 1);
    if (b.tt <= 0) { set(b, "up", 2.2 - (5 - b.hp) * 0.15); b.k++; b.q = 0; if (b.k % 2 == 0) for (int i = 0; i < 3; i++) { Ent o; o.st = 0.001 - i * 0.18; C::spawn(K_stal, clamp(p.x + (i - 1) * 230, b.x0 + 60, b.x1 - 60), b.fy - 640, o); } }
  }
  else if (up) { b.rise = 1; if (!b.q && b.tt < 1.5) { b.q = 1; for (int i = -1; i <= 1; i++) es(b.x, b.y - 150, i * 230 + b.face * 110, -900 - (i ? 0 : 120), "rock"); C::snd("throw"); } if (b.tt <= 0) set(b, "down", 0.3); }
  else if (b.st == "down") { b.rise = clamp(b.tt / 0.3, 0, 1); if (b.tt <= 0) { set(b, "under", 1.5 - (5 - b.hp) * 0.08); C::fx("dust", b.x, b.fy, 8); } }
  if (b.rise > 0.5 && b.st != "in") { if (meetHit(b, b.x, b.y, b.w, b.h * b.rise)) set(b, "down", 0.25); }
}
// bounces about, then floats on a bubble and flops down: only flat on the floor it is sticky enough to be hurt
static void blob(BossS& b, double dt, Player& p) {
  if (b.st == "in") { if (b.tt <= 0) { set(b, "bounce", 4); b.vx = -260; } }
  else if (b.st == "bounce") {
    const double v = 1 + (5 - b.hp) * 0.1;
    b.vy += 2000 * dt; b.x += b.vx * v * dt; b.y += b.vy * dt;
    if (b.x < b.x0 + 110) { b.x = b.x0 + 110; b.vx = std::fabs(b.vx); }
    if (b.x > b.x1 - 110) { b.x = b.x1 - 110; b.vx = -std::fabs(b.vx); }
    if (b.y >= b.fy) { b.y = b.fy; b.sq = 0.25; C::snd("jelly"); if (b.tt <= 0) { set(b, "blow", 1.0); b.vy = 0; } else { b.vy = -900 - C::rnd() * 250; es(b.x, b.fy - 120, sgn(p.x - b.x) * 330, -420, "drop"); } }
  }
  else if (b.st == "blow") { if (b.tt <= 0) { set(b, "float", 2.4 - (5 - b.hp) * 0.2); C::snd("shield"); } }
  else if (b.st == "float") { b.y += (b.fy - 400 - b.y) * std::min(1.0, dt * 3); b.x = clamp(b.x + clamp(p.x - b.x, -300 * dt, 300 * dt), b.x0 + 110, b.x1 - 110); if (b.tt <= 0) { set(b, "drop", 9); b.vy = 0; C::snd("squeal"); } }
  else if (b.st == "drop") { b.vy += 4200 * dt; b.y += b.vy * dt; if (b.y >= b.fy) { b.y = b.fy; set(b, "flat", 2.1); b.vy = 0; S().shake = 0.5; C::snd("thud"); C::snd("bigsplash"); for (int d : {-2, -1, 1, 2}) es(b.x + d * 40, b.fy - 40, d * 190, -700, "drop"); } }
  else if (b.st == "flat") { if (b.tt <= 0) { set(b, "bounce", 3 + C::rnd()); b.vx = p.x < b.x ? 260 : -260; b.vy = -700; } }
  const bool flat = b.st == "flat";
  const double h = flat ? 74 : b.h;
  if (b.st != "in") {
    const double hp = b.hp;
    meet(b, b.x, b.y, flat ? 210 : 160, h, flat, true);
    if (b.hp < hp && !b.dead) { set(b, "bounce", 2.6); b.vy = -1000; b.vx = p.x < b.x ? 300 : -300; if (b.hp < 4) { Ent o; o.awake = true; o.dir = 1; C::spawn(K_gummy, b.x + 60, b.fy, o); } }
  }
}
// Jack's neck is the end of the spring, the middle of his head lies a little further in the same direction
static const double NECK = 96;
static void at(const BossS& b, double l, double& x, double& y) { x = b.x + std::sin(b.a) * l; y = b.y - 96 - std::cos(b.a) * l; }
void head(const BossS& b, double& x, double& y) { at(b, b.L + NECK, x, y); }
void neck(const BossS& b, double& x, double& y) { at(b, b.L, x, y); }
// the box hops, Jack shoots out on his spring, juggles - and bangs his head
static void jack(BossS& b, double dt, Player& p) {
  double h0, h1;
  if (b.st == "in") { if (b.tt <= 0) { set(b, "crank", 1.5); C::snd("jackbox"); } }
  else if (b.st == "crank") { if (b.tt <= 0) { set(b, "out", 2.0); b.q = 0; C::snd("spring"); C::snd("laugh"); } }
  else if (b.st == "out") {
    b.L += (330 - b.L) * std::min(1.0, dt * 9); b.a += (std::sin(b.t * 2.4) * 0.45 - b.a) * std::min(1.0, dt * 4); b.q -= dt;
    if (b.q <= 0 && b.tt > 0.4) { b.q = b.hp < 3 ? 0.42 : 0.58; head(b, h0, h1); double vx = clamp((p.x - h0) * 0.9, -420, 420) + (C::rnd() - 0.5) * 160; es(h0, h1 + 20, vx, -420, "jball", 1300); C::snd("throw"); }
    if (b.tt <= 0) { set(b, "aim", 0.65); b.d = p.x < b.x ? -1 : 1; b.Lm = clamp((b.d < 0 ? b.x - b.x0 : b.x1 - b.x) - NECK - 70, 130, 330); }
  }
  else if (b.st == "aim") { b.a += (-b.d * 0.6 - b.a) * std::min(1.0, dt * 7); if (b.tt <= 0) { set(b, "bang", 0.16); C::snd("whoosh"); } }
  else if (b.st == "bang") {
    const double f = 1 - b.tt / 0.16;
    b.a = b.d * (-0.6 + 2.2 * clamp(f, 0, 1)); b.L += (b.Lm - b.L) * std::min(1.0, dt * 14);
    if (b.tt <= 0) { set(b, "stuck", 2.7 - (5 - b.hp) * 0.12); S().shake = 0.4; C::snd("thud"); head(b, h0, h1); C::fx("dust", h0, b.fy, 8); }
  }
  else if (b.st == "stuck") { b.L = b.Lm; b.a = b.d * (1.6 + std::sin(b.t * 24) * 0.012); if (b.tt <= 0) set(b, "back", 0.5); }
  else if (b.st == "back") { b.L += (0 - b.L) * std::min(1.0, dt * 9); b.a *= 0.9; if (b.tt <= 0) { b.L = 0; set(b, "hop", 1.1); const double mid = (b.x0 + b.x1) / 2, tx = b.x > mid ? b.x0 + 240 : b.x1 - 240; b.vx = (tx - b.x) / 1.0; b.vy = -1300; } }
  else if (b.st == "hop") {
    b.vy += 2600 * dt; b.y += b.vy * dt; b.x += b.vx * dt;
    if (b.y >= b.fy) { b.y = b.fy; b.vx = b.vy = 0; S().shake = 0.3; C::snd("thud"); b.sq = 0.25; C::fx("dust", b.x, b.fy, 6); set(b, "crank", 1.1 - (5 - b.hp) * 0.08); C::snd("jackbox"); }
  }
  b.x = clamp(b.x, b.x0 + 90, b.x1 - 90); head(b, h0, h1); b.hx = h0; b.hy = h1 - 30;
  if (b.L > 120 && !b.dead && !p.dead && !S().clear) {
    if (b.st == "stuck") {  // the head lies on the ground: every jump onto it counts, touching it from the side does no harm
      if (p.vy > 0 && std::fabs(p.x - h0) < p.w / 2 + 112 && p.y > h1 - 104 && p.y < h1 + 46 && hit(b, 1)) { p.vy = -1300; p.up = true; p.ground = false; p.pound = 0; p.on = -1; p.vx = p.x < b.x + b.d * 200 ? -260 : 260; b.sq = 0.3; if (!b.dead) set(b, "back", 0.5); }
    } else if (b.st != "back" && meetHit(b, h0, h1 + 60, 150, 130)) set(b, "back", 0.5);
  }
  if (b.st == "hop" && !b.dead && b.vy > 0 && std::fabs(p.x - b.x) < 80 && p.y > b.y - 30 && p.y - p.h < b.y) C::hurt(b.x);
}

// the last one: two fists, a hard head - and then a flight through the storm
static void storm(BossS& b, double dt, Player& p);
static void mare(BossS& b, double dt, Player& p) {
  State& s = S();
  if (b.ph) { storm(b, dt, p); return; }
  if (b.st == "in") { b.y += (b.fy - 330 - b.y) * std::min(1.0, dt * 2.2); if (b.tt <= -0.6) { set(b, "idle", 0.8); C::snd("mare"); s.shake = 0.6; } }
  if (b.f.empty()) b.f = {Fist{b.x - 330, b.fy - 520, 0, 1.2, -1}, Fist{b.x + 330, b.fy - 520, 0, 2.9, 1}};
  const double ty = b.fy - (b.low ? 230 : 340);
  if (b.st != "in") { b.x += (clamp((b.x0 + b.x1) / 2 + std::sin(b.t * 0.7) * 170, b.x0 + 200, b.x1 - 200) - b.x) * std::min(1.0, dt * 1.5); b.y += (ty + std::sin(b.t * 2) * 12 - b.y) * std::min(1.0, dt * 3); }
  b.low = false;
  for (Fist& f : b.f) {
    f.t -= dt;
    if (f.st == 0) { f.x += (clamp(b.x + f.d * 330, b.x0 + 110, b.x1 - 110) - f.x) * std::min(1.0, dt * 3); f.y += (b.fy - 480 - f.y) * std::min(1.0, dt * 4); if (f.t <= 0 && b.st != "in" && b.st != "zap") { f.st = 1; f.t = 0.95; } }
    else if (f.st == 1) { if (f.t > 0.25) f.x += clamp(p.x - f.x, -420 * dt, 420 * dt); f.x = clamp(f.x, b.x0 + 110, b.x1 - 110); f.y += (b.fy - 520 - f.y) * std::min(1.0, dt * 5); if (f.t <= 0) { f.st = 2; f.v = 300; C::snd("whoosh"); } }
    else if (f.st == 2) {
      f.v += 7000 * dt; f.y += f.v * dt;
      if (std::fabs(p.x - f.x) < 95 && p.y > f.y - 60 && p.y - p.h < f.y) C::hurt(f.x);
      if (f.y >= b.fy) {
        f.y = b.fy; f.st = 3; f.t = 2.5 - (3 - b.hp) * 0.15; s.shake = 0.45; C::snd("thud"); C::fx("dust", f.x - 60, b.fy, 6); C::fx("dust", f.x + 60, b.fy, 6);
        if (b.hp < 3) for (int d : {-1, 1}) es(f.x + d * 100, b.fy, d * 330, 0, "spore", 0, 1.3, true);
      }
    }
    else { b.low = true; if (f.t <= 0) { f.st = 0; f.t = 1.6 + (f.d > 0 ? 0.9 : 0) - (3 - b.hp) * 0.2; } }
  }
  // a resting fist is a step
  for (int i = 0; i < 2; i++) {
    Ent* e = nullptr;
    for (auto& q : s.ents) if (q->k == K_fistp && q->i == i) { e = q.get(); break; }
    if (!e) { Ent o; o.i = i; e = &C::spawn(K_fistp, b.f[i].x, b.f[i].y, o); }
    e->off = b.f[i].st != 3;
  }
  if (b.st == "zap") {
    if (b.tt <= 0) {
      b.q--;
      if (b.q < 0) set(b, "idle", 2.5);
      else { set(b, "zap", 0.75); if (b.q > 0) { double xs[2]; xs[0] = p.x; xs[1] = clamp(p.x + (C::rnd() - 0.5) * 700, b.x0 + 60, b.x1 - 60); for (double x : xs) C::spawn(K_zap, x, b.fy); } }
    }
  }
  if (b.st != "in" && meetHit(b, b.x, b.y + 30, 240, 130) && !b.ph) {
    set(b, "zap", 0.9); b.q = 3;
    if (s.run->hearts < 3) { Ent o; o.it = "heart"; o.up = 0; o.vx = 60; C::spawn(K_item, b.x, b.fy - 300, o); }
    for (Fist& f : b.f) { f.st = 0; f.t = 3.9 + (f.d > 0 ? 1.4 : 0); }
    C::snd("mare");
  }
}
void fistPlat(Ent& e, double) {
  BossS* b = S().boss.get();
  if (!b || b->ph || b->dead || b->f.empty()) { e.off = true; if (undef(e.px)) e.px = 0; if (undef(e.py)) e.py = 0; return; }
  const Fist& f = b->f[e.i];
  e.x = f.x; e.y = f.y; e.px = f.x - 95; e.py = f.y - 118;
}
void fistStep(Ent& e, double, Player&) { BossS* b = S().boss.get(); if (!b || b->ph || b->dead) e.gone = true; }
// lightning: a warning, then the flash
void zapStep(Ent& e, double, Player& p) {
  State& s = S();
  if (e.t < 0.7) return;
  if (!e.on) { e.on = 1; C::snd("thunder"); s.flash = 0.15; s.shake = 0.2; }
  if (e.t < 0.9 && std::fabs(p.x - e.x) < 40 && !p.dead) C::hurt(e.x);
  if (e.t > 1.0) e.gone = true;
}
static void second(BossS& b) {
  State& s = S();
  Player& p = s.p;
  b.ph = true; b.hp = b.max = 60; b.st = "burst"; b.tt = 2.4; b.t = 0; C::snd("mare"); s.shake = 1.6; s.flash = 0.6; b.f.clear();
  if (C::hook) C::hook->storm();
  for (int c = fl(b.x0 / TS); c < (int)std::ceil(b.x1 / TS); c++) for (int r = fl(b.fy / TS); r < C::lv->h; r++) { C::setTile(c, r, T::AIR); if (r == fl(b.fy / TS)) C::fx("smash", c * TS + 32, r * TS + 32, T::STONE); }
  for (auto& e : s.ents) if (e->k == K_es || e->k == K_zap) e->gone = true;
  p.mode = Mode::Fly; p.g = 1; p.vy = -300; p.ground = false; p.on = -1; p.pound = 0; p.inv = 2.5; s.run->hearts = 3;
  s.arena = std::make_unique<Arena>(Arena{b.x0, b.x1});
  s.autoS = std::make_unique<Auto>(); s.autoS->x = b.x0; s.autoS->v = 0; s.autoS->stop = true;
}
static void storm(BossS& b, double dt, Player& p) {
  State& s = S();
  if (b.sad) {
    b.x += (b.x1 - 330 - b.x) * std::min(1.0, dt * 1.2); b.y += (b.fy - 330 + std::sin(b.t * 1.8) * 26 - b.y) * std::min(1.0, dt * 1.6); b.hug = b.sad > 1.4; b.sad += dt;
    if (b.hug && U::hypot(p.x - b.x, p.y - 40 - b.y) < 110) { b.dead = 1; b.over = true; C::score(25000, b.x, b.y - 80); C::snd("heart"); C::fx("star", b.x, b.y, 9); C::clear(); }
    return;
  }
  b.x += (b.x1 - 240 + std::sin(b.t * 0.9) * 60 - b.x) * std::min(1.0, dt * 1.6); b.y += (b.fy - 380 + std::sin(b.t * 1.25) * 190 - b.y) * std::min(1.0, dt * 2); b.hx = b.x; b.hy = b.y;
  if (b.st == "burst") { if (b.tt <= 0) set(b, "shoot", 0.4); return; }
  if (b.tt <= 0) {
    const double f = b.hp / b.max;
    b.k++;
    const int k = b.k % 8;
    if (k < 4) {
      const double a = std::atan2(p.y - 40 - b.y, p.x - b.x);
      for (double q : f < 0.5 ? std::vector<double>{-0.3, 0, 0.3} : std::vector<double>{-0.18, 0.18}) es(b.x - 90, b.y, std::cos(a + q) * 400, std::sin(a + q) * 400, "mare", 0, 5, true);
      C::snd("spit"); set(b, "shoot", 0.75);
    }
    else if (k == 4) { for (int i = 0; i < 3; i++) { Ent o; o.dir = -1; o.awake = true; o.A = 20; C::spawn(K_comet, b.x1 + 60 + i * 90, b.fy - 640 + ((b.k * 97 + i * 211) % 560), o); } set(b, "shoot", 1.3); C::snd("whoosh"); }
    else if (k == 6) { for (double x : {p.x, p.x + 260, p.x - 260}) if (x > b.x0 && x < b.x1 - 380) C::spawn(K_zap, x, b.fy + 100); set(b, "shoot", 1.3); }
    else set(b, "shoot", 0.5);
  }
  if (std::fabs(p.x - b.x) < 130 && std::fabs(p.y - 40 - b.y) < 120) C::hurt(b.x);
}
static void sadNow(BossS& b) {
  State& s = S();
  b.sad = 0.001; b.hp = 0; s.shake = 1.2; s.flash = 0.7; C::snd("bossdie"); C::fx("pow", b.x, b.y, 1);
  for (auto& e : s.ents) if (e->k == K_es || e->k == K_zap || e->k == K_comet) e->gone = true;
  if (C::hook) C::hook->bossdead();
}

void step(BossS& b, double dt) {
  State& s = S();
  Player& p = s.p;
  b.t += dt; b.tt -= dt; b.inv = std::max(0.0, b.inv - dt); b.fl = std::max(0.0, b.fl - dt); b.sq = std::max(0.0, b.sq - dt);
  if (b.over) return;
  if (b.dead) {
    b.dead += dt; b.vx = 0;
    if (b.y < b.fy) b.y = std::min(b.fy, b.y + 500 * dt);
    if (std::floor(b.dead * 5) != std::floor((b.dead - dt) * 5) && b.dead < 2.3) { double x = b.x + (C::rnd() - 0.5) * b.w, y = b.y - C::rnd() * b.h; C::fx("boom", x, y); C::snd("pop"); }
    if (b.dead > 2.6) {
      b.over = true; s.arena.reset(); s.shake = 0.5; C::fx("piece", b.x, b.y - 90, b.n); C::gem(20); C::snd("star");
      Ent* a = nullptr;
      for (auto& e : s.ents) if (e->k == K_arena && e->on) { a = e.get(); break; }
      if (a) for (auto [c, r] : a->wall) { C::setTile(c, r, T::AIR); C::fx("smash", c * TS + 32, r * TS + 32, T::STONE); }
    }
    return;
  }
  if (s.freeze > 0 && b.st != "in") return;
  using F = void (*)(BossS&, double, Player&);
  static const F STEP[5] = {toad, mole, blob, jack, mare};
  STEP[b.n](b, dt, p);
}
}  // namespace Boss
}  // namespace DH
