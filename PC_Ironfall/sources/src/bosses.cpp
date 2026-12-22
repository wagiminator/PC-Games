// IRONFALL (native): the six bosses - Iron Fist, Crystal Widow, Hive Mind, Titan Walker, Dreadnought and the Overmind (bosses.js)
#include <array>
#include "game.h"

namespace IR {
using Gfx::glowAt;
using Gfx::Op;
using U::clamp;
using U::rand;
using U::TAU;
static inline BLRgba32 col(uint32_t rgb) { return BLRgba32(0xFF000000u | rgb); }
static inline const Player& P_() { return G::player; }

/* ---------- pictures ---------- */
static void spr(Canvas& g, const Boss& b, const std::string& name, double x, double y, Op o = Op(), const Part* part = nullptr) {
  o.white = (b.flash > 0 || (part && part->flash > 0)) && (long)std::floor(G::t * 24) % 2 ? 0.5 : 0;
  Gfx::spr(g, name, x, y, o);
}
// limb between two joints; len is the length of the bitmap, up = it is drawn standing
static void limb(Canvas& g, const Boss& b, const std::string& name, double x0, double y0, double x1, double y1, double len, bool up, Op o = Op(), const Part* part = nullptr) {
  const double d = U::hypot(x1 - x0, y1 - y0);
  spr(g, b, name, x0, y0, o.R(std::atan2(y1 - y0, x1 - x0) - (up ? U::PI / 2 : 0)).S(d / len), part);
}
// draws into a square of its own, keeps what lies between the circles r0 and r1 and puts it at cx, cy
static void ringClip(Canvas& g, double cx, double cy, double r0, double r1, const std::function<void(Canvas&)>& fn) {
  const Gfx::Snap sn = Gfx::snap;
  const double k = sn.k, R = r1 + 4, ox = sn.x + std::floor((cx - R - sn.x) * k) / k, oy = sn.y + std::floor((cy - R - sn.y) * k) / k;
  const int n = (int)std::ceil((2 * R + 2) * k);
  BLImage im(n, n, BL_FORMAT_PRGB32);
  Canvas o;
  o.begin(im, k);
  o.c.clear_all();
  o.translate(-ox, -oy);
  Gfx::snap = {k, ox, oy};
  fn(o);
  Gfx::snap = sn;
  o.comp(Comp::DestinationOut); o.fillStyle(col(0));
  o.beginPath(); o.rect(ox - 2, oy - 2, 2 * R + 8, 2 * R + 8); o.arc(cx, cy, r1, 0, TAU); o.fillEvenOdd();
  if (r0 > 0) { o.beginPath(); o.arc(cx, cy, r0, 0, TAU); o.fill(); }
  o.end();
  g.c.set_pattern_quality(BL_PATTERN_QUALITY_NEAREST);
  g.c.blit_image(BLRect(ox, oy, n / k, n / k), im);
}

/* ---------- base ---------- */
int Boss::hitTest(double hx, double hy, double r) {
  if (!entered || dying) return 0;
  int res = 0;
  for (const Part* p : parts) if (U::dist2(hx, hy, p->x, p->y) < (p->r + r) * (p->r + r)) { if (p->weak && !p->closed) return 2; res = 1; }
  return res;
}
void Boss::damage(double dmg, double hx, double hy) {
  if (!entered || dying) return;
  for (Part* p : parts) if (p->weak && !p->closed && U::dist2(hx, hy, p->x, p->y) < (p->r + 20) * (p->r + 20)) {
    if (!p->hasHp) break;
    p->hp -= dmg; p->flash = 0.08;
    if (p->hp <= 0) onPartDestroyed(*p);
    return;
  }
  hp -= dmg * vulnMul;
  flash = 0.08;
  if (hp <= 0) { hp = 0; die(); }
}
void Boss::damageSeg(double x0, double y0, double x1, double y1, double dmg) {
  for (const Part* p : parts) if (p->weak && !p->closed && G::segCircle(x0, y0, x1, y1, p->x, p->y, p->r)) {
    damage(dmg, p->x, p->y);
    const double a = p->x + rand(-p->r, p->r) * 0.5, b = p->y + rand(-p->r, p->r) * 0.5;
    Fx::hitSpark(a, b, 0xa0dcff, 2);
    return;
  }
}
void Boss::lineHit(double dmg) {
  if (!entered || dying) return;
  hp -= dmg * vulnMul; flash = 0.2; Fx::hitSpark(x, y, 0xa0ffff, 12);
  if (hp <= 0) { hp = 0; die(); }
}
bool Boss::target(double& tx, double& ty) {
  for (const Part* p : parts) if (p->weak && !p->closed) { tx = p->x; ty = p->y; return true; }
  return false;
}
void Boss::die() {
  if (dying) return;
  dying = 0.001;
  G::eb.clear();
  A::sfx("boomHuge");
  A::say("v_d_" + type, 700, true);
  const auto all = G::enemies;
  for (auto& e : all) if (!e->dead) G::killEnemy(*e);
}
bool Boss::baseUpdate(double dt) {
  t += dt; st += dt; flash = std::max(0.0, flash - dt);
  for (Part* p : parts) if (p->flash) p->flash = std::max(0.0, p->flash - dt);
  if (dying) {
    dying += dt;
    if (U::random() < dt * 14) {
      const Part* p = U::pick(parts);
      const double ex = p->x + rand(-60.0, 60.0), ey = p->y + rand(-60.0, 60.0), s = rand(30.0, 60.0);
      Fx::explode(ex, ey, s);
      if (U::random() < 0.4) A::sfx("boomBig");
    }
    if (dying > 3.2 && !dead) {
      dead = true;
      Fx::Ex o; o.rgb = 0xffdca0; Fx::explode(x, y, 140, o);
      Fx::chain(x, y, 300, 220, 22, 1.4, 60);
      Fx::flash = 1; Fx::flashRGB = 0xfffae6;
      A::sfx("boomHuge");
    }
    return true;
  }
  for (int i = (int)timers.size() - 1; i >= 0; i--) { timers[(size_t)i].d -= dt; if (timers[(size_t)i].d <= 0) { auto fn = timers[(size_t)i].fn; timers.erase(timers.begin() + i); fn(); } }
  // ground shock waves and horizontal laser beams
  const Player& p = P_();
  const double floor = a.floor;
  for (int i = (int)waves.size() - 1; i >= 0; i--) {
    Wave& w = waves[(size_t)i];
    w.x += w.dir * w.speed * dt; w.life -= dt;
    if (U::random() < dt * 40) { Fx::P q; q.k = Fx::dust; q.x = w.x; q.y = floor - 4; q.vx = rand(-40.0, 40.0); q.vy = rand(-120.0, -40.0); q.r = rand(4.0, 9.0); q.life = 0.5; q.drag = 2; q.rgb = 0xdcc8aa; Fx::add(q); }
    if (w.life <= 0 || w.x < a.x0 - 40 || w.x > a.x1 + 40) { waves.erase(waves.begin() + i); continue; }
    if (p.dead <= 0 && std::fabs(p.x - w.x) < 26 && p.y > floor - 34) G::hurtPlayer(18, w.x);
  }
  for (int i = (int)beams.size() - 1; i >= 0; i--) {
    Beam& bm = beams[(size_t)i];
    bm.t += dt;
    if (bm.t > bm.warn && !bm.fired) { bm.fired = true; A::sfx("zap"); Fx::addShake(8); }
    if (bm.t > bm.warn + bm.dur) { beams.erase(beams.begin() + i); continue; }
    if (bm.fired && p.dead <= 0) { const G::Box pb = G::playerBox(); if (pb.y1 > bm.y - bm.h / 2 && pb.y0 < bm.y + bm.h / 2) G::hurtPlayer(22); }
  }
  return false;
}
void Boss::beam(double by, double warn, double dur, double h) { beams.push_back({by, warn, dur, h, 0, false}); A::sfx("charge"); }
void Boss::drawHazards(Canvas& g) {
  const double floor = a.floor;
  for (auto& w : waves) {
    const double f = std::min(1.0, w.life); const int k = (int)((long)std::floor(G::t * 20) % 3);
    glowAt(g, 0xffaa5a, w.x, floor - 14, 44, 0.8 * f);
    for (int q = -4; q <= 4; q++) {
      const double h = (46 - std::abs(q) * 9 + (q * 7 + k * 5) % 9) * f;
      if (h > 0) { const double X = w.x + q * 6.4 - 3.2; g.fillStyle(col(0xff7a20)); g.fillRect(X, floor - h, 6.4, h); g.fillStyle(col(0xffe080)); g.fillRect(X, floor - h * 0.6, 6.4, h * 0.6); g.fillStyle(col(0xffffff)); g.fillRect(X, floor - h * 0.25, 6.4, h * 0.25); }
    }
  }
  for (auto& bm : beams) {
    if (!bm.fired) { g.fillStyle(rgba(255, 60, 40, (float)(0.3 + 0.3 * std::sin(bm.t * 30)))); g.fillRect(a.x0, bm.y - 1.5, a.x1 - a.x0, 3); }
    else {
      const double f = clamp(1 - (bm.t - bm.warn) / bm.dur, 0, 1), W = a.x1 - a.x0;
      g.save(); g.comp(Comp::Lighter);
      // the gradient in strips: light must not carry an alpha of its own
      for (double q = -bm.h; q < bm.h; q += 1) { const double u = 1 - std::fabs(q + 0.5) / bm.h; g.lightFill(0xff0000u | (uint32_t)(60 + 140 * u) << 8 | (uint32_t)(40 + 120 * u)); g.globalAlpha(0.95 * f * u); g.fillRect(a.x0, bm.y + q, W, std::min(1.0, bm.h - q)); }
      g.lightFill(0xffffff); g.globalAlpha(f); g.fillRect(a.x0, bm.y - 3, W, 6);
      g.restore();
    }
  }
}
static void shoot(double x, double y, double a, double sp, const Sh& o) { G::eshoot(x, y, std::cos(a) * sp, std::sin(a) * sp, o); }
static double aimA(double x, double y) { return std::atan2(P_().y - 38 - y, P_().x - x); }
static void fan(double x, double y, double a0, int n, double spread, double sp, const Sh& o) { for (int i = 0; i < n; i++) shoot(x, y, a0 + (i - (n - 1) / 2.0) * spread, sp, o); }
static void ring(double x, double y, int n, double sp, const Sh& o, double off = 0) { for (int i = 0; i < n; i++) shoot(x, y, off + ((double)i / n) * TAU, sp, o); }
static bool ticks(double st, double dt, double p) { return std::floor((st - dt) / p) != std::floor(st / p); }
static Tag pick(std::initializer_list<const char*> l) { return Tag(l.begin()[(size_t)std::floor(U::random() * l.size())]); }
static double pickN(std::initializer_list<double> l) { return l.begin()[(size_t)std::floor(U::random() * l.size())]; }

/* ======================= 1. IRON FIST ======================= */
struct Fist : Boss {
  double fx, fy, open = 0, rot = 0, tx, ty, spd = 4;
  bool slammed = false, whoosh = false;
  Part core, armA, armB;
  explicit Fist(const Arena& ar) {
    a = ar; name = "IRON FIST"; hp = maxHp = 520; score = 20000; fx = a.x1 + 260; fy = a.floor - 260; tx = fx; ty = fy; x = a.x1 - 300; y = a.floor - 200;
    core.r = 46; core.weak = true; armA.r = armB.r = 40; parts = {&core, &armA, &armB};
  }
  void update(double dt) override {
    if (baseUpdate(dt)) return;
    const bool hard = hp < maxHp * 0.5; const Player& p = P_(); const double floor = a.floor;
    if (state == "enter") { tx = a.x1 - 260; ty = floor - 280; spd = 2.2; if (st > 2.2) { entered = true; state = "idle"; st = 0; A::sfx("roar"); } }
    else if (state == "idle") {
      tx = a.x1 - 260 + std::sin(t * 1.3) * 60; ty = floor - 300 + std::sin(t * 2.1) * 40; spd = 3;
      if (st > (hard ? 0.7 : 1.2)) { st = 0; state = hard ? pick({"slam", "slam", "punch", "laser", "punch"}) : pick({"slam", "punch", "laser"}); }
    } else if (state == "slam") {
      if (st < 0.9) { tx = p.x; ty = floor - 380; spd = 5; } else if (st < 1.2) { ty = floor - 95; spd = 14; }
      if (st >= 1.2 && !slammed) {
        slammed = true; A::sfx("stomp"); Fx::shake = 22; Fx::dustAt(fx, floor, 20);
        wave(fx - 90, -1); wave(fx + 90, 1);
        if (hard) for (int i = 0; i < 5; i++) { const double bx = fx + rand(-60.0, 60.0), vx = rand(-260.0, 260.0), vy = rand(-700.0, -500.0); G::eshoot(bx, floor - 60, vx, vy, Sh(EK::bomb).G(1000).R(8).D(14)); }
      }
      if (st > 1.9) { slammed = false; state = "idle"; st = 0; }
    } else if (state == "punch") {
      if (st < 0.8) { tx = a.x1 - 120; ty = floor - 140; spd = 5; open = 0; }
      else if (st < 1.6) { tx = a.x0 + 200; spd = 6.5; if (!whoosh) { whoosh = true; A::sfx("missile"); } }
      else { tx = a.x1 - 240; spd = 3; }
      if (st > 2.6) { whoosh = false; state = "idle"; st = 0; }
    } else if (state == "laser") {
      tx = a.x1 - 300; ty = floor - 330; spd = 3;
      open = std::min(1.0, open + dt * 3);
      if (st > 0.6 && ticks(st, dt, 0.35) && st < 2.4) { fan(fx - 70, fy + 20, aimA(fx - 70, fy + 20), hard ? 7 : 5, 0.16, 380, Sh(EK::bolt).C(0xff5a3c).R(7)); A::sfx("eshot2"); }
      if (st > 2.7) { open = 0; state = "idle"; st = 0; }
    }
    fx += (tx - fx) * std::min(1.0, dt * spd);
    fy += (ty - fy) * std::min(1.0, dt * spd);
    rot = clamp((tx - fx) * 0.0008, -0.3, 0.3);
    x = fx; y = fy;
    const double sx = a.x1 + 120, sy = floor - 420;
    armA.x = U::lerp(fx, sx, 0.4); armA.y = U::lerp(fy, sy, 0.4) - 20;
    armB.x = U::lerp(fx, sx, 0.75); armB.y = U::lerp(fy, sy, 0.75) - 30;
    // contact damage (box around the fist, so that crouching under a punch works)
    if (p.dead <= 0) { const G::Box pb = G::playerBox(); if (pb.x1 > fx - 100 && pb.x0 < fx + 110 && pb.y1 > fy - 80 && pb.y0 < fy + 94) G::hurtPlayer(25, fx); }
    // the glowing core sits at the wrist (the browser version moves it there while drawing)
    core.x = fx + std::cos(rot) * 46; core.y = fy + std::sin(rot) * 46;
  }
  void draw(Canvas& g) override {
    const double pts[4][2] = {{fx + 96, fy - 6}, {armA.x, armA.y}, {armB.x, armB.y}, {a.x1 + 160, a.floor - 470}};
    for (int i = 2; i >= 0; i--) { const double x0 = pts[i][0], y0 = pts[i][1], x1 = pts[i + 1][0], y1 = pts[i + 1][1], d = U::hypot(x1 - x0, y1 - y0); spr(g, *this, "fistArm", (x0 + x1) / 2, (y0 + y1) / 2, Op().R(std::atan2(y1 - y0, x1 - x0)).S(clamp(d / 190, 0.55, 1.15))); }
    for (const Part* q : {&armB, &armA}) spr(g, *this, "fistJoint", q->x, q->y, Op().S(0.72));
    g.save(); g.translate(fx, fy); g.rotate(rot);
    const Gfx::Snap sn = Gfx::snap; Gfx::snap.x = Gfx::snap.y = 0;
    spr(g, *this, open > 0.35 ? "fistO" : "fistC", 0, 0);
    glowAt(g, 0xff6e32, 46, 4, 74 * (0.7 + 0.3 * std::sin(t * 8)), 0.9, true);
    if (open > 0.5) for (int i = 0; i < 4; i++) glowAt(g, 0xff5a3c, -142 + (i == 1 ? -6 : i * 5), -38 + i * 26, 22, open, true);
    g.restore(); Gfx::snap = sn;
    drawHazards(g);
  }
};

/* ======================= 2. CRYSTAL WIDOW ======================= */
struct Widow : Boss {
  double top, bx, by, legPh = 0, tx, ty;
  bool landed = false, laid = false;
  Part body, head;
  explicit Widow(const Arena& ar) {
    a = ar; name = "CRYSTAL WIDOW"; hp = maxHp = 700; score = 25000; top = a.floor - 600; bx = tx = (a.x0 + a.x1) / 2 + 200; by = ty = top - 200; x = a.x1 - 300; y = a.floor - 200;
    body.r = 82; body.weak = true; head.r = 44; head.weak = true; parts = {&body, &head};
  }
  void update(double dt) override {
    if (baseUpdate(dt)) return;
    const bool hard = hp < maxHp * 0.5; const Player& p = P_(); const double floor = a.floor;
    if (state == "enter") { tx = bx; ty = top + 240; if (st > 2.4) { entered = true; state = "hang"; st = 0; A::sfx("roar"); } }
    else if (state == "hang") {
      tx = (a.x0 + a.x1) / 2 + std::sin(t * 0.9) * 420; ty = top + 250 + std::sin(t * 1.7) * 40;
      if (ticks(st, dt, hard ? 0.9 : 1.3)) { fan(bx, by + 110, aimA(bx, by + 110), hard ? 5 : 3, 0.22, 340, Sh(EK::shard).R(7)); A::sfx("eshot"); }
      if (st > 4.2) { st = 0; state = pick({"drop", "rain", "brood", hard ? "drop" : "rain"}); }
    } else if (state == "drop") {
      if (st < 1) { tx = clamp(p.x, a.x0 + 150, a.x1 - 150); ty = top + 150; } else if (st < 1.4) ty = floor - 178;
      if (st > 1.4 && !landed) { landed = true; A::sfx("stomp"); Fx::shake = 18; wave(bx - 80, -1, 460); wave(bx + 80, 1, 460); }
      if (st > 1.6 && st < 3.6) { const double d = p.x - bx; tx = bx + U::sign(d ? d : 1) * 380 * dt * 6; ty = floor - 178; }
      if (st > 3.6) ty = top + 250;
      if (st > 4.6) { landed = false; state = "hang"; st = 0; }
    } else if (state == "rain") {
      tx = (a.x0 + a.x1) / 2; ty = top + 200;
      if (st > 0.5 && U::random() < dt * (hard ? 9 : 6)) G::eshoot(rand(a.x0 + 30, a.x1 - 30), top + 40, 0, 120, Sh(EK::shard).G(900).R(7));
      if (st > 3.5) { state = "hang"; st = 0; }
    } else if (state == "brood") {
      ty = top + 320;
      if (st > 0.8 && !laid) { laid = true; for (int i = 0; i < (hard ? 4 : 3); i++) { SpawnOpt o; o.vy = -200; G::spawnEnemy("spiderling", bx + rand(-60.0, 60.0), by + 120, o); } A::sfx("roar"); }
      if (st > 2) { laid = false; state = "hang"; st = 0; }
    }
    tx = clamp(tx, a.x0 + 120, a.x1 - 120);
    const double k = state == "drop" && st > 1 && st < 1.4 ? 10 : 2.5;
    bx += (tx - bx) * std::min(1.0, dt * k); by += (ty - by) * std::min(1.0, dt * k);
    legPh += dt * (state == "drop" ? 8 : 2);
    x = bx; y = by;
    body.x = bx; body.y = by - 24; head.x = bx; head.y = by + 92;
    if (p.dead <= 0 && U::dist2(p.x, p.y - 38, bx, by + 20) < 128 * 128) G::hurtPlayer(22, bx);
  }
  void draw(Canvas& g) override {
    const double X = bx, Y = by;
    if (Y - 130 - top + 500 > 0) { g.fillStyle(rgba(210, 220, 255, 0.75f)); g.fillRect(X - 1.6, top - 500, 3.2, Y - 130 - top + 500); }
    // eight jointed legs
    for (int i = 0; i < 4; i++) for (int s : {-1, 1}) {
      const double ph = legPh + i * 1.3 + (s > 0 ? 0.6 : 0), hx = X + s * 48, hy = Y + 6 + i * 16;
      const double kx = X + s * (138 + i * 14), ky = Y - 96 + i * 34 + std::sin(ph) * 16, lx = X + s * (196 + i * 24), ly = std::min(a.floor + 2, Y + 128 + i * 16 + std::cos(ph) * 14);
      limb(g, *this, "widowL2", kx, ky, lx, ly, 160, false); limb(g, *this, "widowL1", hx, hy, kx, ky, 118, false); spr(g, *this, "widowK", kx, ky);
    }
    spr(g, *this, "widow", X, Y);
    glowAt(g, 0x9678ff, X, Y - 40, 150, 0.28 + 0.1 * std::sin(t * 4)); glowAt(g, 0x78ffff, X, Y + 92, 60, 0.5);
    drawHazards(g);
  }
};

/* ======================= 3. HIVE MIND ======================= */
struct Hive : Boss {
  struct Tent { double x, h, st, ph; int state; };  // 0 down, 1 warn, 2 up, 3 retract
  double cx, cy, eyeO = 0, look = 0;
  bool spawned = false;
  Part eye, mass;
  std::vector<Tent> tent;
  explicit Hive(const Arena& ar) {
    a = ar; name = "HIVE MIND"; hp = maxHp = 660; score = 30000; cx = a.x1 - 230; cy = a.floor - 284; x = cx; y = cy;
    eye.x = a.x1 - 116; eye.y = cy - 10; eye.r = 66; eye.weak = eye.closed = true; mass.x = a.x1 - 90; mass.y = cy; mass.r = 176; parts = {&eye, &mass};
    for (int i = 0; i < 4; i++) { const double s = rand(1.0, 4.0), ph = rand(TAU); tent.push_back({a.x0 + 140 + i * 240, 0, s, ph, 0}); }
  }
  void update(double dt) override {
    if (baseUpdate(dt)) return;
    const bool hard = hp < maxHp * 0.5; const Player& p = P_(); const double floor = a.floor;
    if (state == "enter") { if (st > 2.4) { entered = true; state = "closed"; st = 0; A::sfx("roar"); } }
    else if (state == "closed") {
      eyeO = std::max(0.0, eyeO - dt * 3);
      if (ticks(st, dt, 1.1)) { ring(cx - 90, cy, hard ? 12 : 9, 220, Sh(EK::spore).R(7), t); A::sfx("eshot"); }
      if (st > 2.6) { state = "open"; st = 0; A::sfx("roar"); }
    } else if (state == "open") {
      eyeO = std::min(1.0, eyeO + dt * 3);
      if (st > 0.5 && ticks(st, dt, 0.45)) { fan(eye.x, eye.y, aimA(eye.x, eye.y), hard ? 5 : 3, 0.2, 380, Sh(EK::orb).C(0xffe650).R(8)); A::sfx("eshot2"); }
      if (st > 0.8 && !spawned && hard) { spawned = true; for (int i = 0; i < 2; i++) G::spawnEnemy("drone", cx - 150, cy + rand(-80.0, 80.0)); }
      if (st > 3.8) { spawned = false; state = "closed"; st = 0; }
    }
    eye.closed = eyeO < 0.4; mass.r = eye.closed ? 176 : 0;  // the open eye lies free
    look = std::atan2(p.y - 38 - cy, p.x - cx);
    // tentacles burst out of the floor
    for (auto& tn : tent) {
      tn.st -= dt;
      if (tn.state == 0 && tn.st <= 0 && entered) { tn.state = 1; tn.st = 0.8; tn.x = clamp(p.x + rand(-40.0, 40.0), a.x0 + 40, a.x1 - 420); }
      else if (tn.state == 1 && tn.st <= 0) { tn.state = 2; tn.st = 1.1; A::sfx("crumble"); Fx::dustAt(tn.x, floor, 14, 0xc87882); }
      else if (tn.state == 2) { tn.h = std::min(1.0, tn.h + dt * 6); if (tn.st <= 0) tn.state = 3; }
      else if (tn.state == 3) { tn.h = std::max(0.0, tn.h - dt * 2.5); if (tn.h <= 0) { tn.state = 0; tn.st = rand(hard ? 1.2 : 2, hard ? 2.5 : 4.5); } }
      if (tn.h > 0.3 && p.dead <= 0 && std::fabs(p.x - tn.x) < 30 && p.y > floor - tn.h * 270) G::hurtPlayer(20, tn.x);
    }
    if (p.dead <= 0 && p.x > cx - 120) G::hurtPlayer(25, cx - 200);
  }
  void smokeStep() override { for (auto& tn : tent) if (tn.state == 1 && U::random() < 0.3) Fx::dustAt(tn.x, a.floor, 1, 0xdc7882); }
  void drawBack(Canvas& g) override {
    g.save(); g.clipRect(a.x0, a.floor - 700, a.x1 - a.x0, 700);
    const double br = 1 + 0.012 * std::sin(t * 2.4); spr(g, *this, "hive", a.x1 - 380 * br + 6, cy + 4, Op().S(br));
    g.restore();
  }
  void draw(Canvas& g) override {
    const double ex = eye.x, ey = eye.y, op = eyeO, floor = a.floor;
    ringClip(g, ex, ey, 0, 74, [&](Canvas& o) {
      o.fillStyle(col(0x1a0208)); o.fillRect(ex - 80, ey - 80, 160, 160);
      if (op > 0.02) spr(o, *this, "hiveEye", ex + std::cos(look) * 10, ey + std::sin(look) * 10, Op().S(0.86));
      // the lid: one half slides up, the other one down
      if (op < 1) for (int s : {-1, 1}) { o.save(); o.clipRect(ex - 90, s < 0 ? ey - 100 - op * 90 : ey + op * 90, 180, 100); spr(o, *this, "hiveLid", ex, ey + s * op * 90); o.restore(); }
    });
    if (op > 0.4) glowAt(g, 0xffe678, ex, ey, 120, 0.35);
    for (auto& tn : tent) {
      if (tn.state == 1) { g.fillStyle(col((long)std::floor(G::t * 16) % 2 ? 0xff3a5a : 0xffd0a0)); g.fillRect(tn.x - 28, floor - 5, 56, 5); }
      if (tn.h <= 0) continue;
      g.save(); g.clipRect(tn.x - 120, floor - 340, 240, 340); spr(g, *this, "tentacle", tn.x, floor + (1 - tn.h) * 300 + 20, Op().R(std::sin(G::t * 5 + tn.ph) * 0.07)); g.restore();
    }
    drawHazards(g);
  }
};

/* ======================= 4. TITAN WALKER ======================= */
struct Titan : Boss {
  double bx, step = 0, face = -1, dir = -1, gun = 0;
  bool charged = false, stomped = false;
  Part cock, hull, legL, legR;
  explicit Titan(const Arena& ar) {
    a = ar; name = "TITAN WALKER"; hp = maxHp = 850; score = 35000; bx = a.x1 + 200; x = a.x1 - 300; y = a.floor - 200;
    cock.r = 52; cock.weak = true; hull.r = 92; legL.r = legR.r = 40; parts = {&cock, &hull, &legL, &legR};
  }
  void update(double dt) override {
    if (baseUpdate(dt)) return;
    const bool hard = hp < maxHp * 0.5; const Player& p = P_(); const double floor = a.floor;
    double sp = 0;
    if (state == "enter") { sp = -120; if (bx < a.x1 - 260) { entered = true; state = "walk"; st = 0; A::sfx("roar"); } }
    else if (state == "walk") {
      sp = dir * (hard ? 150 : 110);
      if (bx < a.x0 + 240) dir = 1;
      if (bx > a.x1 - 240) dir = -1;
      if (st > 2.6) { st = 0; state = pick({"missiles", "beam", "stomp", hard ? "beam" : "missiles"}); }
    } else if (state == "missiles") {
      if (ticks(st, dt, 0.3) && st < 1.8) { G::eshoot(bx + face * 10, y - 188, rand(-150.0, 150.0), -420, Sh(EK::missile).H(2.4).R(8).D(16).L(5)); A::sfx("missile"); }
      if (st > 2.2) { state = "walk"; st = 0; }
    } else if (state == "beam") {
      if (!charged) { charged = true; const double by = pickN({floor - 22, floor - 22, floor - 80}), h = pickN({20, 26}); beam(by, 1.0, 0.7, h); if (hard) timers.push_back({1.3, [this, floor] { beam(floor - 22, 0.8, 0.6); }}); }
      gun = std::min(1.0, st);
      if (st > (hard ? 2.6 : 2)) { charged = false; gun = 0; state = "walk"; st = 0; }
    } else if (state == "stomp") {
      if (st > 0.6 && !stomped) { stomped = true; A::sfx("stomp"); Fx::shake = 20; wave(bx - 120, -1, 560); wave(bx + 120, 1, 560); if (hard) timers.push_back({0.7, [this] { wave(bx - 120, -1, 420); wave(bx + 120, 1, 420); A::sfx("stomp"); }}); }
      if (st > 1.6) { stomped = false; state = "walk"; st = 0; }
    }
    bx += sp * dt;
    if (sp) step += std::fabs(sp) * dt / 140;
    face = p.x < bx ? -1 : 1;
    // chest gun bursts while walking
    if (entered && state == "walk" && ticks(t, dt, 1.4)) { fan(bx + face * 200, y - 6, aimA(bx + face * 200, y - 6), hard ? 5 : 3, 0.14, 400, Sh(EK::bolt).C(0xff9628).R(7)); A::sfx("eshot2"); }
    const double bob = std::fabs(std::sin(step * U::PI)) * 10;
    x = bx; y = floor - 250 - 60 - bob;
    cock.x = bx + face * 104; cock.y = y - 76; hull.x = bx; hull.y = y + 25;
    const double s = std::sin(step * U::PI);
    legL.x = bx - 60 + s * 40; legL.y = floor - 120; legR.x = bx + 60 - s * 40; legR.y = floor - 120;
    if (p.dead <= 0 && (std::fabs(p.x - legL.x) < 40 || std::fabs(p.x - legR.x) < 40) && p.y > floor - 200) G::hurtPlayer(25, bx);
    if (p.dead <= 0 && U::dist2(p.x, p.y - 38, hull.x, hull.y) < 120 * 120) G::hurtPlayer(25, bx);
  }
  void draw(Canvas& g) override {
    const double X = bx, Y = y, f = face, s = std::sin(step * U::PI), floor = a.floor;
    const Op o = Op().F(f < 0);
    auto leg = [&](double lx, int k) {
      const double hx = X + k * 34, hy = Y + 74, ax = lx, ay = floor - 62, kx = (hx + ax) / 2 + f * 34, ky = (hy + ay) / 2 - 8;
      limb(g, *this, "titanL2", kx, ky, ax, ay, 128, true, o); limb(g, *this, "titanL1", hx, hy, kx, ky, 104, true, o); spr(g, *this, "titanK", kx, ky, o); spr(g, *this, "titanF", ax + f * 10, floor + 3, Op(o).S(0.74));
    };
    leg(X - 60 + s * 40, -1);
    leg(X + 60 - s * 40, 1);
    spr(g, *this, "titan", X, Y, o);
    if (gun > 0) glowAt(g, 0xff5028, X + f * 206, Y - 6, 60 * gun, 0.9, true);
    glowAt(g, 0xff963c, X + f * 110, Y - 75, 74, 0.45 + 0.2 * std::sin(t * 6));
    drawHazards(g);
  }
};

/* ======================= 5. THE OVERMIND ======================= */
struct Overmind : Boss {
  struct Hand : Part { double s = 0, hx = 0, hy = 0, tx = 0, ty = 0, st = 0, t2 = 0; bool alive = true, hit = false; int state = 0; };  // 0 idle, 1 slam, 2 shoot
  double fx, fy, jaw = 0, eyeA = 0;
  int phase = 1;
  Hand hands[2];
  Part face, core;
  explicit Overmind(const Arena& ar) {
    a = ar; name = "THE OVERMIND"; hp = maxHp = 1150; score = 60000; vulnMul = 0; fx = a.x1 - 300; fy = a.floor - 380; x = fx; y = fy;
    for (int i = 0; i < 2; i++) { Hand& h = hands[i]; h.s = i ? 1 : -1; h.x = fx + h.s * 200; h.y = a.floor - 200; h.hy = a.floor - 200; h.r = 72; h.weak = h.hasHp = true; h.hp = 260; h.st = rand(0.5, 2.0); }
    hands[0].hx = fx - 420; hands[1].hx = fx - 120;
    face.x = fx; face.y = fy; face.r = 130; core.x = fx; core.y = fy - 72; core.r = 58; core.weak = core.closed = true;
    parts = {&hands[0], &hands[1], &face, &core};
  }
  void onPartDestroyed(Part& q) override {
    Hand* h = &q == &hands[0] ? &hands[0] : &q == &hands[1] ? &hands[1] : nullptr;
    if (!h || !h->alive) return;
    h->alive = false; h->weak = false; h->r = 0;
    Fx::chain(h->x, h->y, 120, 100, 10, 0.8, 40); A::sfx("boomBig");
    G::addScore(5000, h->x, h->y - 40);
    if (!hands[0].alive && !hands[1].alive) { phase = 2; vulnMul = 1; core.closed = false; face.r = 0; A::say("v_core", 700, true); A::sfx("roar"); }
  }
  void update(double dt) override {
    if (baseUpdate(dt)) return;
    const Player& p = P_(); const bool hard = phase == 3; const double floor = a.floor;
    if (state == "enter") { if (st > 2.6) { entered = true; state = "fight"; st = 0; A::sfx("roar"); } return; }
    if (phase == 2 && hp < maxHp * 0.45) { phase = 3; A::say("v_crit", 700, true); }
    // hands: slam and sweep (like giant fists)
    for (Hand& h : hands) {
      if (!h.alive) continue;
      h.st -= dt;
      if (h.state == 0) {
        h.tx = h.hx + std::sin(t * 1.4 + h.s) * 40; h.ty = floor - 260 + std::sin(t * 2 + h.s) * 30;
        if (h.st <= 0) { h.state = (int)pickN({1, 1, 2}); h.st = 0; h.t2 = 0; }
      } else if (h.state == 1) {
        h.t2 += dt;
        if (h.t2 < 0.8) { h.tx = clamp(p.x, a.x0 + 80, a.x1 - 380); h.ty = floor - 360; } else if (h.t2 < 1.05) h.ty = floor - 100;
        if (h.t2 >= 1.05 && !h.hit) { h.hit = true; A::sfx("stomp"); Fx::shake = 18; wave(h.x - 70, -1, 480); wave(h.x + 70, 1, 480); }
        if (h.t2 > 1.8) { h.hit = false; h.state = 0; h.st = rand(1.2, 2.4); }
      } else {
        h.t2 += dt; h.ty = floor - 320;
        if (ticks(h.t2, dt, 0.4) && h.t2 < 1.6) { fan(h.x, h.y, aimA(h.x, h.y), 3, 0.25, 360, Sh(EK::bolt).C(0x50e6ff).R(7)); A::sfx("eshot2"); }
        if (h.t2 > 2) { h.state = 0; h.st = rand(1.0, 2.0); }
      }
      const double k = h.state == 1 && h.t2 > 0.8 ? 14 : 4;
      h.x += (h.tx - h.x) * std::min(1.0, dt * k); h.y += (h.ty - h.y) * std::min(1.0, dt * k);
      if (p.dead <= 0 && U::dist2(p.x, p.y - 38, h.x, h.y + 10) < 84 * 84) G::hurtPlayer(25, h.x);
    }
    // attacks of the face
    eyeA = std::atan2(p.y - 38 - fy, p.x - fx);
    const double per = phase == 1 ? 2.6 : hard ? 1.2 : 1.7;
    if (ticks(st, dt, per)) {
      const double r = U::random();
      if (r < 0.4) { for (int s : {-1, 1}) fan(fx + s * 62, fy + 6, aimA(fx + s * 62, fy + 6), phase == 1 ? 1 : 3, 0.15, 420, Sh(EK::bolt).C(0xff3cc8).R(7)); A::sfx("laser"); }
      else if (r < 0.7) { jaw = 1; for (int i = 0; i < (hard ? 7 : 4); i++) { const double vx = -rand(200.0, 520.0), vy = -rand(200.0, 500.0); G::eshoot(fx, fy + 130, vx, vy, Sh(EK::fire).G(700).R(10).D(16)); } A::sfx("roar"); }
      else if (phase >= 2) beam(pickN({floor - 22, floor - 80}), 1, 0.6);
      else ring(fx, fy, 10, 200, Sh().C(0xff3cc8).R(6), t);
    }
    if (hard && ticks(t, dt, 0.25)) { shoot(fx, fy - 72, t * 2.3 + U::PI * 0.5, 240, Sh().C(0x78f0ff).R(6)); shoot(fx, fy - 72, -t * 2.3 + U::PI * 0.8, 240, Sh().C(0x78f0ff).R(6)); }
    if (phase >= 2 && U::random() < dt * 0.25 && G::enemies.size() < 3) { const double ox = a.x0 + rand(60.0, 400.0), oy = floor - rand(300.0, 450.0); G::spawnEnemy("orb", ox, oy); }
    jaw = std::max(0.0, jaw - dt * 1.5);
    if (p.dead <= 0 && p.x > fx - 160 && p.y > fy - 200) G::hurtPlayer(25, fx - 300);
  }
  void draw(Canvas& g) override {
    // arms: ribbed cables between the head and the hands
    for (const Hand& h : hands) if (h.alive) {
      const double sx = fx + h.s * 120, sy = fy + 120, mx = (fx + h.x) / 2, my = fy + 270; double px = sx, py = sy;
      for (int i = 1; i <= 7; i++) { const double q = i / 7.0, X = (1 - q) * (1 - q) * sx + 2 * q * (1 - q) * mx + q * q * h.x, Y = (1 - q) * (1 - q) * sy + 2 * q * (1 - q) * my + q * q * (h.y - 40); limb(g, *this, "overCable", px, py, X, Y, 100, false, Op(), &h); px = X; py = Y; }
    }
    const double jo = jaw * 34;
    g.fillStyle(col(0x08020c)); g.fillRect(fx - 72, fy + 78, 144, 110);
    if (jo > 5) glowAt(g, 0xff8c28, fx, fy + 128, 90, jaw, true);
    spr(g, *this, "overJaw", fx, fy + 88 + jo, Op().S(0.72));
    spr(g, *this, "overHead", fx, fy);
    for (int s : {-1, 1}) glowAt(g, 0xff3cdc, fx + s * 62 + std::cos(eyeA) * 5, fy + 6 + std::sin(eyeA) * 3, 52, 0.8, true);
    if (!core.closed) { const double pu = 0.8 + 0.2 * std::sin(t * (phase == 3 ? 14 : 7)); spr(g, *this, "overCore", core.x, core.y); glowAt(g, 0x78f0ff, core.x, core.y, 120 * pu, 0.9, true); }
    for (const Hand& h : hands) {
      if (!h.alive) continue;
      Gfx::spr(g, "overHand", h.x, h.y, Op().F(h.s < 0).Wh(h.flash > 0 && (long)std::floor(G::t * 24) % 2 ? 0.5 : 0));
      glowAt(g, 0x50e6ff, h.x, h.y - 40, 44, 0.8, true);
      g.fillStyle(rgba(0, 0, 0, 0.7f)); g.fillRect(h.x - 42, h.y - 104, 84, 8); g.fillStyle(col(0x40e8ff)); g.fillRect(h.x - 40, h.y - 102, 80 * std::max(0.0, h.hp / 260), 4);
    }
    drawHazards(g);
  }
  std::string vulnText() override { return phase == 1 ? "DESTROY THE HANDS" : ""; }
};

/* ======================= DREADNOUGHT: the end of the flight ======================= */
// The core lies behind an iris that opens for the big attacks; two ball turrets can be shot off.
struct Dread : Boss {
  struct Gun : Part { int gun = 1; double a = U::PI, dy = 0; bool gone = false; };
  struct Ray { bool active = false, on = false; double t = 0, warn = 1.15, dur = 1.2, sweep = 0.35; } ray;
  double cy, home, bx, by, op = 0, fly = 0, ty = 0;
  bool open = false;
  int k = 0;
  std::string last;
  Part core, eye, bow, barrel;
  Gun guns[2];
  explicit Dread(const Arena& ar) {
    a = ar; name = "DREADNOUGHT"; hp = maxHp = 660; score = 32000; cy = a.floor - 398; home = a.x1 - 285; bx = a.x1 + 460; by = cy;
    core.r = 46; core.weak = core.closed = true; eye.r = 40; eye.weak = eye.closed = true; bow.r = 66; barrel.r = 30;
    for (int i = 0; i < 2; i++) { guns[i].gun = i + 1; guns[i].r = 34; guns[i].weak = guns[i].hasHp = true; guns[i].hp = 90; guns[i].dy = i ? 128 : -104; }
    parts = {&core, &guns[0], &guns[1], &eye, &bow, &barrel};
    place();
  }
  void onPartDestroyed(Part& p) override {
    p.closed = true; for (Gun& q : guns) if (&q == &p) q.gone = true;
    Fx::Ex o; o.sc = 2; Fx::explode(p.x, p.y, 44, o); Fx::chain(p.x, p.y, 70, 60, 5, 0.5, 24); Fx::addShake(8); A::sfx("boomBig");
    G::addScore(3000, p.x, p.y - 40); hp = std::max(1.0, hp - 70);
  }
  void place() {
    x = bx; y = by; core.x = bx; core.y = by; eye.x = bx - 278; eye.y = by - 24; for (Gun& q : guns) { q.x = bx - 49; q.y = by + q.dy; }
    // with the iris open shots pass over the bow and reach the core
    bow.x = open ? -9999 : bx - 262; bow.y = by - 26; barrel.x = open ? -9999 : bx - 300; barrel.y = by + 83;
  }
  void next() {
    const bool alive = !guns[0].gone || !guns[1].gone, hard = hp < maxHp * 0.5;
    std::vector<const char*> L = {"cannon", "missiles", alive ? "guns" : "storm", "swarm"};
    if (hard) { L.push_back("ram"); L.push_back("storm"); }
    const char* n;
    do n = U::pick(L); while (last == n);
    last = n; state = n; st = 0; k = 0;
    if (state == "cannon") { ray = Ray(); ray.active = true; ray.dur = hard ? 1.9 : 1.2; ray.sweep = hard ? 1 : 0.35; A::sfx("charge"); }
    if (state == "ram") { ty = clamp(P_().y - 60, a.floor - 560, a.floor - 230); A::sfx("roar"); }
  }
  bool every(double dt, double s, double from = 0) const { return st > from && std::floor((st - from) / s) != std::floor((st - dt - from) / s); }
  void idle() { state = "idle"; st = 0; }
  void update(double dt) override {
    if (baseUpdate(dt)) { if (!dead) { by += 26 * dt; bx += 10 * dt; open = true; ray.active = false; place(); } return; }
    Player& p = G::player; const bool hard = hp < maxHp * 0.5; fly += dt;
    for (Gun& q : guns) if (!q.gone) q.a += clamp(U::angDiff(aimA(q.x, q.y), q.a), -2.4 * dt, 2.4 * dt);
    const double drift = cy + std::sin(fly * 0.75) * 118; double gx = home, vy = 2.2; bool hasGx = true;
    if (state == "enter") { bx += (home - bx) * std::min(1.0, dt * 1.5); if (std::fabs(bx - home) < 14) { entered = true; idle(); A::sfx("roar"); } }
    else if (state == "idle") { open = false; if (st > (hard ? 0.55 : 0.9)) next(); }
    else if (state == "guns") {
      open = false;
      for (Gun& q : guns) if (!q.gone && every(dt, hard ? 0.42 : 0.6, q.gun == 1 ? 0.1 : 0.35)) { const double c = std::cos(q.a), s = std::sin(q.a); for (int o : {-9, 9}) shoot(q.x + c * 44 - s * o, q.y + s * 44 + c * o, q.a, 430, Sh(EK::bolt).C(0xff5a46).R(7)); A::sfx("eshot"); }
      if (st > 3) idle();
    } else if (state == "missiles") {
      open = true; if (st < 1.9 && every(dt, hard ? 0.3 : 0.42, 0.4)) { const double vx = -260 - rand(0.0, 120.0), v = rand(-300.0, 120.0); G::eshoot(bx + 40, by - 122, vx, v, Sh(EK::missile).H(2.2).R(8).D(15).L(5)); A::sfx("missile"); }
      if (st > 3.6) idle();
    } else if (state == "swarm") {
      open = st > 1.2; if (k < (hard ? 5 : 3) && every(dt, 0.28, 0.3)) { SpawnOpt o; o.dir = -1; o.idx = k; G::spawnEnemy("swarm", bx - 20, by + 60, o); k++; A::sfx("portal"); }
      if (st > 3) idle();
    } else if (state == "storm") {
      open = true; if (st < 2.8 && every(dt, hard ? 0.55 : 0.75, 0.5)) { ring(core.x, core.y, hard ? 16 : 13, 250, Sh(EK::orb).R(7).L(5), k++ * 0.21); A::sfx("eshot2"); }
      if (st > 4) idle();
    } else if (state == "cannon") {
      open = true; vy = 0;
      if (ray.active) {
        Ray& r = ray; r.t += dt; const double mx = bx - 336, my = by + 83;
        if (r.t < r.warn) { vy = 1.5; if (U::random() < dt * 40) { const double q = rand(TAU); Fx::P s; s.k = Fx::spark; s.x = mx + std::cos(q) * 70; s.y = my + std::sin(q) * 70; s.vx = -std::cos(q) * 200; s.vy = -std::sin(q) * 200; s.life = 0.3; s.rgb = 0xff7850; Fx::add(s); } }
        else {
          if (!r.on) { r.on = true; A::sfx("zap"); A::sfx("boomBig"); Fx::addShake(10); }
          by += clamp(p.y - 38 - my, -1, 1) * 120 * r.sweep * dt; Fx::addShake(3);
          const G::Box pb = G::playerBox(); if (p.dead <= 0 && pb.x0 < mx && pb.y1 > my - 19 && pb.y0 < my + 19) G::hurtPlayer(24, mx);
        }
        if (r.t > r.warn + r.dur) r.active = false;
      }
      if (!ray.active && st > 1.15 + 1.2 + 0.8) idle();
    } else if (state == "ram") {
      open = st > 1.75; vy = 5;
      if (st < 0.9) gx = home + 90;
      else if (st < 1.75) { bx -= 760 * dt; bx = std::max(a.x0 + 430, bx); hasGx = false; if (!k) { k = 1; A::sfx("torpedo"); Fx::addShake(8); } }
      if (st > 3.6) idle();
    }
    if (state != "enter") {
      if (hasGx) bx += (gx - bx) * std::min(1.0, dt * (state == "ram" ? 2.4 : 3));
      const double to = state == "ram" ? ty : drift; if (vy) by += (to - by) * std::min(1.0, dt * vy);
      by = clamp(by, a.floor - 580, a.floor - 175);
    }
    op += ((open ? 1 : 0) - op) * std::min(1.0, dt * 9); core.closed = eye.closed = op < 0.6; place();
    if (hard && U::random() < dt * 16) { const double sx = bx + rand(-120.0, 220.0), sy = by + rand(-90.0, 60.0); Fx::smokeAt(sx, sy, 60, -70, 6, 26, 0.9, 1); }
    if (entered && p.dead <= 0) {
      static const int C[6][3] = {{-262, -20, 62}, {-160, 10, 96}, {-20, 10, 104}, {120, 10, 104}, {230, 10, 80}, {-300, 83, 20}};
      for (auto& c : C) if (U::dist2(p.x, p.y - 38, bx + c[0], by + c[1]) < (c[2] + 20.0) * (c[2] + 20.0)) { G::hurtPlayer(25, bx + 300); p.x = std::max(G::jetX + 60, p.x - 200 * dt); break; }
    }
  }
  void smokeStep() override { if (!dead) for (const Gun& q : guns) if (q.gone && U::random() < 0.2) Fx::smokeAt(q.x, q.y, 40, -60, 4, 16, 0.7, 1); }
  void draw(Canvas& g) override {
    if (dead) return;
    const double X = bx, Y = by, boost = state == "ram" && st > 0.9 && st < 1.75 ? 1.7 : state == "ram" && st < 0.9 ? 0.5 : 1;
    if (ray.active) {  // the big cannon
      const Ray& r = ray; const double mx = X - 336, my = Y + 83;
      if (!r.on) { const double f = r.t / r.warn; g.fillStyle(rgba(255, 70, 40, (float)(0.25 + 0.35 * std::fabs(std::sin(r.t * 26))))); g.fillRect(a.x0, my - 1.6, mx - a.x0, 3.2); glowAt(g, 0xff6e46, mx, my, 20 + 50 * f, 0.9, true); }
      else {
        const double f = std::max(0.0, std::min({1.0, (r.warn + r.dur - r.t) / 0.25, (r.t - r.warn) / 0.08})), h = (30 + 4 * std::sin(G::t * 60)) * f;
        const std::pair<BLRgba32, double> L[4] = {{rgba(255, 60, 30, 0.45f), 1.5}, {col(0xff7a3a), 1}, {col(0xffd890), 0.62}, {col(0xffffff), 0.3}};
        for (auto& q : L) { g.fillStyle(q.first); g.fillRect(a.x0, my - (h * q.second) / 2, mx - a.x0, h * q.second); }
        glowAt(g, 0xffa064, mx, my, 90, 1, true);
      }
    }
    static const double E[3][2] = {{-49, 0.9}, {6, 1}, {62, 0.9}};
    for (auto& e : E) Gfx::spr(g, "dreadFlame", X + 250, Y + e[0], Op().S(e[1] * boost * (0.86 + 0.14 * std::sin(G::t * 47 + e[0]))));
    glowAt(g, 0x5aaaff, X + 275, Y + 6, 120 * boost, 0.5, true);
    spr(g, *this, "dread", X, Y);
    spr(g, *this, "dreadCore", X, Y, Op().S(0.94 + 0.05 * std::sin(G::t * 9)));
    if (op < 0.97) ringClip(g, X, Y, std::max(0.1, 43 * op), 60, [&](Canvas& o) { spr(o, *this, "dreadIris", X, Y, Op().R(op * 1.3)); });
    if (op > 0.3) glowAt(g, 0x78f0ff, X, Y, 84 * op, 0.55 + 0.2 * std::sin(G::t * 9), true);
    glowAt(g, 0xff9632, X - 274, Y - 24, 30 + 34 * op, 0.7 + 0.3 * std::sin(G::t * 5), true);
    for (const Gun& q : guns) { if (q.gone) Gfx::spr(g, "dreadStump", q.x, q.y); else spr(g, *this, "dreadGun", q.x, q.y, Op().R(q.a - U::PI), &q); }
    drawHazards(g);
  }
  std::string vulnText() override { return open || dying ? "" : !guns[0].gone || !guns[1].gone ? "SHOOT OFF THE TURRETS" : "WAIT UNTIL THE CORE OPENS"; }
};

std::unique_ptr<Boss> Bosses::create(const std::string& type, const Arena& a) {
  std::unique_ptr<Boss> b;
  if (type == "fist") b.reset(new Fist(a));
  else if (type == "widow") b.reset(new Widow(a));
  else if (type == "hivemind") b.reset(new Hive(a));
  else if (type == "titan") b.reset(new Titan(a));
  else if (type == "dreadnought") b.reset(new Dread(a));
  else b.reset(new Overmind(a));
  b->type = type;
  return b;
}
}  // namespace IR
