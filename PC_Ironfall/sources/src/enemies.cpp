// IRONFALL (native): enemy types - behaviour and pictures (enemies.js)
#include "foes.h"
#include <unordered_map>

namespace IR {
namespace Foes {
using Gfx::glowAt;
static inline BLRgba32 col(uint32_t rgb) { return BLRgba32(0xFF000000u | rgb); }

/* ---------- colours per world: the bitmaps are shifted in hue so that every world has its own breed ---------- */
static const Tint OT[4] = {{0x6a40ff, 1, "o1", false}, {0x50d020, 1, "o2", false}, {0xffb020, 1, "o3", false}, {0x2090ff, 1, "o4", false}};
static const Tint MT[5] = {{0x8060ff, 0.4, "m1", true}, {0xa05070, 0.4, "m2", true}, {0xd08030, 0.3, "m3", true}, {0x2080ff, 0.55, "m4", true}, {0x40a0a0, 0.35, "m5", true}};
static const Pal ORG[6] = {{0x7a2010, 0xff783c, nullptr}, {0x2a1060, 0x78ffff, &OT[0]}, {0x2c5a10, 0xdcff50, &OT[1]}, {0x3e2008, 0xffbe3c, &OT[2]}, {0x0c2040, 0xff3cd2, &OT[3]}, {0x103848, 0xffdc5a, nullptr}};
static const Pal MECH[6] = {{0x4a4a3a, 0xff6e3c, nullptr}, {0x22263a, 0xaa78ff, &MT[0]}, {0x30202a, 0xc8ff50, &MT[1]}, {0x3a3e46, 0xffa032, &MT[2]}, {0x0e1626, 0x3ce6ff, &MT[3]}, {0x2a3a3e, 0x78f0ff, &MT[4]}};
const Pal& org() { return ORG[G::lv->stage->world]; }
const Pal& mech() { return MECH[G::lv->stage->world]; }

/* ---------- helpers ---------- */
static Body bodyOf(const Enemy& e) { Body b; b.x = e.x; b.y = e.y; b.w = e.w; b.h = e.h; b.vx = e.vx; b.vy = e.vy; return b; }
MoveRes walk(Enemy& e, double dt, double speed, bool edges) {
  e.vy = std::min(1100.0, e.vy + 2200 * dt);
  if (e.onGround && edges) { const double ahead = e.x + e.face * (e.w / 2 + 6); if (!G::onSolidGround(ahead, e.y, 2)) e.face = -e.face; }
  if (speed != FREE) e.vx = e.face * speed;
  Body b = bodyOf(e);
  const MoveRes r = G::moveBody(b, dt, G::hasArena);
  e.x = b.x; e.y = b.y; e.vx = b.vx; e.vy = b.vy;
  if (r.wall) e.face = -r.wall;
  e.onGround = r.ground;
  return r;
}
// flyers bump softly into walls instead of passing through them
void fly(Enemy& e, double dt) {
  if (e.ghost < 0) e.ghost = G::boxSolid(e.x - e.w / 2, e.y - e.h, e.x + e.w / 2, e.y) || G::lv->jet;
  if (e.ghost) { e.x += e.vx * dt; e.y += e.vy * dt; return; }
  const double vx = e.vx, vy = e.vy;
  Body b = bodyOf(e);
  const MoveRes r = G::moveBody(b, dt, false, false);
  e.x = b.x; e.y = b.y;
  if (r.wall) e.vx = -vx * 0.6;
  if (r.ground || r.ceil) e.vy = -vy * 0.6;
}
// bitmap of an enemy with its world colour and the white flash of a hit
void put(Canvas& g, const Enemy& e, const std::string& name, double x, double y, const Pal* pal, Op o) {
  o.white = e.flash > 0 ? (e.r > 28 ? (even(e.t * 24) ? 0 : 0.5) : 1) : 0;
  o.tint = pal ? pal->tint : nullptr;
  Gfx::spr(g, name, x, y, o);
}
static std::unordered_map<std::string, Def>& types() { static std::unordered_map<std::string, Def> t; return t; }
void add(const Def& d) { types()[d.name] = d; }

static void enemies() {
  Def d;
  auto start = [&](const char* n) { d = Def(); d.name = n; };

  /* ---------- walker: bipedal robot ---------- */
  start("walker");
  d.init = [](Enemy& e) { body(e, 8, 40, 62, 29, 200, 15); toPlayer(e); e.debris = mech().b; };
  d.update = [](Enemy& e, double dt) {
    walk(e, dt, 75);
    e.cd -= dt;
    if (e.cd <= 0 && onScreen(e, -20) && std::fabs(dy(e)) < 120 && sees(e)) { facePlayer(e); e.cd = rand(1.6, 2.6) - wi() * 0.15; G::eshoot(e.x + e.face * 34, e.y - 40, e.face * 420, 0, Sh(EK::bolt).C(mech().eye).R(7)); A::sfx("eshot2"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("walker", fr(8, e.t * 1.1)), e.x, e.y + 1, &mech(), Op().F(e.face < 0)); };
  add(d);

  /* ---------- hopper: jumping alien ---------- */
  start("hopper");
  d.init = [](Enemy& e) { body(e, 5, 38, 44, 23, 150, 12); e.cd = rand(0.6, 1.6); e.debris = org().b; e.boomRGB = 0xc8ffa0; };
  d.update = [](Enemy& e, double dt) {
    const MoveRes r = walk(e, dt, FREE, false);
    if (e.onGround) {
      e.vx *= 0.8;
      e.cd -= dt;
      if (e.cd <= 0 && dist(e) < 650) { facePlayer(e); e.vx = e.face * rand(160.0, 260.0); e.vy = -rand(620.0, 820.0); e.onGround = false; e.cd = rand(0.9, 1.8); }
    }
    if (r.wall) e.vx = -e.vx * 0.5;
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, e.onGround ? nm("hopper", fr(6, e.t * 1.1)) : "hopperJ", e.x, e.y + (e.onGround ? 1 : -2), &org(), Op().F(e.face < 0)); };
  add(d);

  /* ---------- wasp: hovering insect ---------- */
  start("wasp");
  d.init = [](Enemy& e) { body(e, 3, 34, 48, 24, 150, 12); e.hx = e.x; e.hy = e.y; e.ph = rand(TAU); e.debris = org().b; };
  d.update = [](Enemy& e, double dt) {
    const double q = sees(e) ? dist(e) : 999;
    const double tx = q < 520 ? G::player.x - sign(dx(e)) * 110 : e.hx, ty = q < 520 ? G::player.y - 150 + std::sin(e.t * 2 + e.ph) * 60 : e.hy + std::sin(e.t * 2 + e.ph) * 30;
    e.vx += clamp(tx - e.x, -1, 1) * 600 * dt; e.vy += clamp(ty - e.y, -1, 1) * 600 * dt;
    e.vx *= 0.96; e.vy *= 0.96;
    fly(e, dt);
    e.face = e.vx > 0 ? 1 : -1;
    e.cd -= dt;
    if (e.cd <= 0 && q < 420 && onScreen(e) && sees(e)) {
      e.cd = rand(1.5, 3.0);
      if (wi() >= 1 || U::random() < 0.5) { double vx, vy; G::aimAt(e.x, e.y - 14, 300, 0, vx, vy); G::eshoot(e.x, e.y - 14, vx, vy, Sh().C(org().eye).R(5)); A::sfx("eshot"); }
      else { e.vx = sign(dx(e)) * 420; e.vy = 380; }
    }
  };
  d.draw = [](Canvas& g, Enemy& e) { static const int F[6] = {0, 1, 2, 3, 2, 1}; put(g, e, nm("wasp", F[fr(6, e.t * 5.5 + e.ph)]), e.x, e.y - 24, &org(), Op().F(e.face < 0)); };
  add(d);

  /* ---------- swarm: wave flyer ---------- */
  start("swarm");
  d.init = [](Enemy& e) { body(e, 2, 32, 34, 19, 100, 10); e.y0 = e.y; e.ph = e.idx * 0.8; if (!e.dir) e.dir = -1; };
  d.update = [](Enemy& e, double dt) {
    e.x += e.dir * 280 * dt;
    e.y = e.y0 + std::sin(e.t * 3 + e.ph) * 70 + (G::player.y - 160 - e.y0) * std::min(1.0, e.t * 0.25) * 0.6;
    if ((e.dir < 0 && e.x < G::cam.x - 120) || (e.dir > 0 && e.x > G::cam.x + G::vw + 120)) e.dead = true;
    e.cd -= dt;
    if (e.cd <= 0 && wi() >= 2 && onScreen(e, -40)) { e.cd = rand(2.0, 4.0); double vx, vy; G::aimAt(e.x, e.y - 13, 260, 0, vx, vy); G::eshoot(e.x, e.y - 13, vx, vy, Sh().C(mech().eye).R(5)); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("swarm", fr(6, e.t * 5)), e.x, e.y - 17, &mech()); glowAt(g, mech().eye, e.x, e.y - 17, 26, 0.3); };
  add(d);

  /* ---------- turret ---------- */
  start("turret");
  d.init = [](Enemy& e) { body(e, 14, 52, 36, 27, 400, 15); e.aim = -U::PI / 2; e.burst = 0; e.debris = mech().b; };
  d.update = [](Enemy& e, double dt) {
    const double ta = std::atan2(dy(e) + 10, dx(e));
    e.aim += clamp(U::angDiff(std::min(-0.05, std::max(-U::PI + 0.05, ta)), e.aim), -2.5 * dt, 2.5 * dt);
    e.cd -= dt;
    if (e.cd <= 0 && dist(e) < 720 && onScreen(e, 40) && sees(e)) {
      if (e.burst <= 0) e.burst = 2 + std::min(2.0, wi());
      e.burst--; e.cd = e.burst > 0 ? 0.16 : rand(1.8, 2.6) - wi() * 0.15;
      const double bx = e.x + std::cos(e.aim) * 44, by = e.y - 24 + std::sin(e.aim) * 44;
      G::eshoot(bx, by, std::cos(e.aim) * 360, std::sin(e.aim) * 360, Sh().C(mech().eye).R(6));
      Fx::glow(bx, by, 6, 20, mech().eye, 0.12, true);
      A::sfx("eshot");
    }
  };
  d.draw = [](Canvas& g, Enemy& e) { const Pal& P = mech(); const bool l = std::fabs(e.aim) > U::PI / 2; Gfx::spr(g, "barrel", e.x, e.y - 24, Op().R(l ? e.aim + U::PI : e.aim).F(l).Wh(e.flash > 0 ? 1 : 0).Ti(P.tint)); put(g, e, "turretB", e.x, e.y + 1, &P); glowAt(g, P.eye, e.x, e.y - 27, 13, 0.8, true); };
  add(d);

  /* ---------- spawner: hive pod or drone factory ---------- */
  start("spawner");
  d.init = [](Enemy& e) { body(e, 30, 70, 74, 38, 1000, 20); e.cd = 1.5; e.debris = metal() ? mech().b : org().b; e.boomRGB = metal() ? mech().eye : org().eye; };
  d.update = [](Enemy& e, double dt) {
    auto& k = e.kids;
    k.erase(std::remove_if(k.begin(), k.end(), [](const EP& q) { return q->dead || std::find(G::enemies.begin(), G::enemies.end(), q) == G::enemies.end(); }), k.end());
    e.cd -= dt;
    if (e.cd <= 0 && k.size() < 3 && dist(e) < 640 && onScreen(e, 60) && sees(e)) {
      e.cd = rand(2.4, 3.6) - wi() * 0.2;
      SpawnOpt o; o.vy = -200; o.vx = rand(-120.0, 120.0);
      if (EP q = G::spawnEnemy("drone", e.x, e.y - 50, o)) k.push_back(q);
      Fx::glow(e.x, e.y - 50, 10, 40, (uint32_t)e.boomRGB, 0.3);
    }
  };
  d.draw = [](Canvas& g, Enemy& e) { if (metal()) { put(g, e, nm("factory", fr(8, e.t * 0.7)), e.x, e.y + 1, &mech()); glowAt(g, mech().eye, e.x, e.y - 40, 40 + 8 * std::sin(e.t * 6), 0.6, true); } else put(g, e, nm("pod", fr(8, e.t * 0.8)), e.x, e.y + 1, &org()); };
  add(d);
  start("drone");
  d.init = [](Enemy& e) { body(e, 1.5, 26, 26, 16, 50, 10); };
  d.update = [](Enemy& e, double dt) {
    const double a = std::atan2(dy(e), dx(e));
    e.vx += std::cos(a) * 520 * dt; e.vy += std::sin(a) * 520 * dt;
    const double sp = U::hypot(e.vx, e.vy), mx = 170 + wi() * 20;
    if (sp > mx) { e.vx *= mx / sp; e.vy *= mx / sp; }
    fly(e, dt);
    if (e.t > 14) e.dead = true;
  };
  d.draw = [](Canvas& g, Enemy& e) { if (metal()) put(g, e, nm("swarm", fr(6, e.t * 6)), e.x, e.y - 13, &mech(), Op().S(0.7)); else put(g, e, nm("drone", fr(6, e.t * 2.4)), e.x, e.y - 13, &org(), Op().F(dx(e) < 0)); };
  add(d);

  /* ---------- dropper: hangs from the ceiling ---------- */
  start("dropper");
  d.init = [](Enemy& e) { body(e, 4, 38, 32, 21, 200, 12); e.mode = "hang"; e.face = -1; e.debris = org().b; e.y += e.h; };
  d.update = [](Enemy& e, double dt) {
    if (e.mode == "hang") { if (std::fabs(dx(e)) < 80 && G::player.y > e.y) { e.mode = "fall"; A::sfx("eshot"); } return; }
    if (e.mode == "fall") { walk(e, dt, 0, false); if (e.onGround) { e.mode = "crawl"; facePlayer(e); Fx::dustAt(e.x, e.y, 4); } return; }
    walk(e, dt, 95);
    if (U::random() < dt * 0.5) facePlayer(e);
  };
  d.draw = [](Canvas& g, Enemy& e) {
    if (e.mode == "hang") { g.fillStyle(rgba(230, 230, 255, 0.45f)); g.fillRect(e.x - 0.8, e.y - e.h - 6, 1.6, 12); put(g, e, nm("bug", fr(8, e.t)), e.x, e.y - e.h + 2, &org(), Op().R(U::PI)); }
    else put(g, e, nm("bug", fr(8, e.t * 2.4)), e.x, e.y + 1, &org(), Op().F(e.face < 0));
  };
  add(d);

  /* ---------- roller: spiked ball ---------- */
  start("roller");
  d.init = [](Enemy& e) { body(e, 6, 38, 44, 24, 250, 20); toPlayer(e); e.debris = mech().b; };
  d.update = [](Enemy& e, double dt) {
    if (std::fabs(dx(e)) < 700) e.spd = std::min(250 + wi() * 20, e.spd + 300 * dt);
    walk(e, dt, e.spd, false);
    if (e.onGround && e.spd > 100 && U::random() < dt * 14) { Fx::P p; p.k = Fx::spark; p.x = e.x; p.y = e.y - 2; p.vx = -e.face * rand(60.0, 160.0); p.vy = rand(-160.0, -60.0); p.life = 0.25; p.drag = 3; p.g = 600; p.rgb = 0xffdca0; p.w = 1.5; Fx::add(p); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("roller", fr(4, e.t * 2)), e.x, e.y - 23, &mech(), Op().R(e.x / 24)); };
  add(d);

  /* ---------- crawler: slow bug ---------- */
  start("crawler");
  d.init = [](Enemy& e) { body(e, 6, 62, 30, 22, 120, 12); toPlayer(e); e.debris = org().b; };
  d.update = [](Enemy& e, double dt) {
    walk(e, dt, 45 + wi() * 6);
    e.cd -= dt;
    if (wi() >= 2 && e.cd <= 0 && onScreen(e, -20) && dist(e) < 500) { e.cd = rand(2.5, 4.0); G::eshoot(e.x, e.y - 20, e.face * 200, -380, Sh(EK::spore).G(700).R(6)); A::sfx("eshot"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("crawler", fr(8, e.t * 1.9)), e.x, e.y + 1, &org(), Op().F(e.face < 0)); };
  add(d);

  /* ---------- bug: quick cave spider that turns towards the player ---------- */
  start("bug");
  d.init = [](Enemy& e) { body(e, 5, 44, 32, 21, 180, 12); toPlayer(e); e.debris = org().b; };
  d.update = [](Enemy& e, double dt) {
    const bool near_ = std::fabs(dx(e)) < 420 && std::fabs(dy(e)) < 90;
    walk(e, dt, near_ ? 150 : 60);
    if (near_ && U::random() < dt * 2) facePlayer(e);
    if (near_ && e.onGround && std::fabs(dx(e)) < 170 && U::random() < dt * 1.4) { e.vy = -560; e.onGround = false; }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("bug", fr(8, e.t * 3)), e.x, e.y + 1, &org(), Op().F(e.face < 0)); };
  add(d);

  /* ---------- jumper: leaps out of the liquid ---------- */
  start("jumper");
  d.init = [](Enemy& e) { body(e, 4, 36, 36, 22, 300, 15); e.base = e.y + 30; e.mode = "wait"; e.cd = rand(1.0, 3.0); e.invuln = true; e.debris = org().b; e.noHome = true; e.y = e.base + 20; };
  d.update = [](Enemy& e, double dt) {
    const uint32_t liq = Theme::THEMES[G::lv->theme].liquid.rgb;
    if (e.mode == "wait") {
      e.invuln = true; e.noHome = true; e.harmless = true;
      e.cd -= dt;
      if (e.cd <= 0 && std::fabs(dx(e)) < 500) { e.mode = "jump"; e.vy = -rand(950.0, 1150.0); e.vx = sign(dx(e)) * rand(30.0, 90.0); A::sfx("splash"); Fx::splash(e.x, e.base - 30, liq, 10); }
      return;
    }
    e.invuln = false; e.noHome = false; e.harmless = false;
    e.vy += 1700 * dt; e.x += e.vx * dt; e.y += e.vy * dt;
    if (e.vy > 0 && e.y > e.base + 20) { e.mode = "wait"; e.cd = rand(1.6, 3.0); A::sfx("splash"); Fx::splash(e.x, e.base - 30, liq, 8); }
    if (e.vy > -100 && e.vy < 0 && !e.shotUp && onScreen(e) && wi() >= 1) { e.shotUp = true; for (int k = -1; k <= 1; k++) G::eshoot(e.x, e.y - 15, k * 160, -120, Sh(EK::spore).G(600).R(5)); }
    if (e.vy > 0) e.shotUp = false;
  };
  d.draw = [](Canvas& g, Enemy& e) { if (e.mode == "wait") return; const bool l = e.vx < 0; const double a = std::atan2(e.vy, std::fabs(e.vx) + 60); put(g, e, nm("fish", fr(6, e.t * 3)), e.x, e.y - 18, &org(), Op().F(l).R(l ? -a : a)); };
  add(d);

  /* ---------- worm: rises out of the ground; its hit circle is at the head ---------- */
  start("worm");
  d.init = [](Enemy& e) { body(e, 10, 34, 30, 20, 400, 16); e.face = 1; e.turn = 1; e.mode = "hidden"; e.cd = rand(0.5, 2.0); e.gy = e.y; e.invuln = e.harmless = e.noHome = true; e.debris = org().b; };
  d.update = [](Enemy& e, double dt) {
    if (!e.hasBase) { e.hasBase = true; e.baseX = e.x; }
    e.x = e.baseX;
    if (e.mode == "hidden") {
      e.cd -= dt;
      if (e.cd <= 0 && std::fabs(dx(e)) < 420) { e.mode = "up"; e.face = e.turn = dx(e) < 0 ? -1 : 1; Fx::dustAt(e.x, e.gy, 10, 0xa07864); A::sfx("crumble"); }
    } else if (e.mode == "up") { e.rise = std::min(1.0, e.rise + dt * 1.6); if (e.rise >= 1) { e.mode = "attack"; e.cd = rand(1.6, 2.4); } }
    else if (e.mode == "attack") {
      e.cd -= dt;
      // the jaws open first, then it spits
      if (e.cd > 0.8 && !e.spit && U::random() < dt * 1.2 && onScreen(e)) e.spit = 0.5;
      if (e.spit > 0) {
        const double b = e.spit; e.spit = std::max(0.0, b - dt);
        if (b >= 0.22 && e.spit < 0.22) { const double mx = e.headX + sign(e.turn) * 32, my = e.headY; double vx, vy; G::aimAt(mx, my, 320, 0, vx, vy); G::eshoot(mx, my, vx, vy, Sh(EK::spore).R(6)); A::sfx("eshot"); }
      }
      if (e.cd <= 0) e.mode = "down";
    } else if (e.mode == "down") { e.rise = std::max(0.0, e.rise - dt * 1.4); if (e.rise <= 0) { e.mode = "hidden"; e.cd = rand(1.2, 2.2); } }
    if (e.mode != "attack") e.spit = 0;
    if (e.mode != "hidden") { if (std::fabs(e.x - G::player.x) > 24) e.face = dx(e) < 0 ? -1 : 1; e.turn = clamp(e.turn + e.face * dt * 7, -1, 1); }
    if ((e.mode == "up" || e.mode == "down") && U::random() < dt * 24) Fx::dustAt(e.x + rand(-24.0, 24.0), e.gy, 1, 0xa07864);
    const double hgt = e.rise * 120;
    e.sway = std::sin(e.t * 3) * 26 * e.rise;
    e.headX = e.x + e.sway; e.headY = e.gy - hgt;
    e.h = 30; e.y = e.headY + 15;
    e.invuln = e.rise < 0.4; e.harmless = e.rise < 0.3; e.noHome = e.rise < 0.4;
    e.x = e.rise > 0.01 ? e.headX : e.baseX;
  };
  d.draw = [](Canvas& g, Enemy& e) {
    // rings stacked from the neck down into the ground, along a curve that sways with the head
    if (e.rise <= 0.01) return;
    const Pal& P = org();
    const ThemeDef& th = Theme::THEMES[G::lv->theme];
    const double nx = e.headX - e.turn * 22, ny = e.headY + 34, L = std::max(1.0, e.gy - ny);
    auto X = [&](double y) { const double f = clamp((e.gy - y) / L, 0, 1); return e.baseX + (nx - e.baseX) * f * f * (3 - 2 * f) + std::sin(e.t * 4.2 - f * 5) * 3.4 * f * (1 - f) * 4; };
    g.save(); g.clipRect(e.baseX - 160, e.gy - 260, 320, 260);
    const int n = (int)std::ceil((L + 14) / 20);
    for (int i = n; i >= 0; i--) { const double y = ny + 9 + i * 20; put(g, e, "wormring", X(y), y, &P, Op().R(std::atan2(X(y - 10) - X(y + 10), 20))); }
    put(g, e, nm("wormhead", e.spit > 0 ? (e.spit < 0.34 ? 2 : 1) : std::sin(e.t * 3) > 0.4 ? 1 : 0), nx, ny + 1, &P, Op().F(e.turn < 0));
    g.restore();
    if (e.spit > 0) glowAt(g, 0xbeff50, e.headX + sign(e.turn) * 26, e.headY, 22, 0.7, true);
    // the earth it has thrown up
    const double k = std::min(1.0, e.rise * 3);
    static const int M[10][2] = {{-34, 1}, {-29, 3}, {-22, 5}, {-14, 4}, {-6, 3}, {2, 4}, {10, 5}, {18, 6}, {26, 3}, {32, 1}};
    for (auto& q : M) { const double H = U::round(q[1] * k) * 1.6, x = e.baseX + q[0]; g.fillStyle(col(th.edge)); g.fillRect(x - 1.6, e.gy - H - 1.6, 9.6, H + 3.2); g.fillStyle(col(th.rock)); g.fillRect(x, e.gy - H, 6.4, H + 1.6); g.fillStyle(rgba(255, 255, 255, 0.22f)); g.fillRect(x, e.gy - H, 4.8, 1.6); }
  };
  add(d);

  /* ---------- orb mine ---------- */
  start("orb");
  d.init = [](Enemy& e) { body(e, 3, 34, 40, 22, 150, 20); e.fuse = -1; e.hy = e.y; };
  d.update = [](Enemy& e, double dt) {
    const double q = dist(e);
    if (e.fuse < 0) {
      if (q < 520 && sees(e)) { const double a = std::atan2(dy(e), dx(e)); e.vx += std::cos(a) * 220 * dt; e.vy += std::sin(a) * 220 * dt; }
      else e.vy += (e.hy - e.y) * dt;
      const double sp = U::hypot(e.vx, e.vy), mx = 110 + wi() * 12;
      if (sp > mx) { e.vx *= mx / sp; e.vy *= mx / sp; }
      fly(e, dt);
      if (q < 85) { e.fuse = 0.7; A::sfx("timeWarn"); }
    } else {
      e.fuse -= dt;
      if (e.fuse <= 0) {
        e.dead = true; if (e.spawn) e.spawn->state = 2;
        Fx::Ex x; x.rgb = 0xff7850; Fx::explode(e.x, e.y - 15, 26, x); A::sfx("boomBig");
        if (dist(e) < 100) G::hurtPlayer(e.dmg, e.x);
      }
    }
  };
  d.draw = [](Canvas& g, Enemy& e) { const bool bl = e.fuse >= 0 && !even(e.t * 18); put(g, e, nm("orb", fr(6, e.t * 0.8)), e.x, e.y - 20, &mech()); glowAt(g, bl ? 0xffffff : 0xff3c28, e.x, e.y - 38, bl ? 44 : 18, 0.9, true); };
  add(d);

  /* ---------- bomber ---------- */
  start("bomber");
  d.init = [](Enemy& e) { body(e, 12, 96, 52, 38, 500, 20); e.debris = mech().b; e.boomRGB = 0xffaa50; if (!e.dir) e.dir = dx(e) > 0 ? 1 : -1; e.y0 = e.y; e.face = e.dir; };
  d.update = [](Enemy& e, double dt) {
    e.x += e.dir * 170 * dt;
    e.y += (std::min(e.y0, G::player.y - 230) - e.y) * std::min(1.0, dt);
    e.cd -= dt;
    if (e.cd <= 0 && std::fabs(dx(e)) < 180 && dy(e) > 0) { e.cd = 0.55; G::eshoot(e.x, e.y - 6, e.dir * 60, 60, Sh(EK::bomb).G(900).R(8).D(18)); A::sfx("eshot2"); }
    if ((e.dir < 0 && e.x < G::cam.x - 300) || (e.dir > 0 && e.x > G::cam.x + G::vw + 300)) { e.dead = true; if (e.spawn) e.spawn->state = 2; }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("bomber", fr(6, e.t * 2.6)), e.x, e.y - 26, &mech(), Op().F(e.dir < 0)); };
  add(d);

  /* ---------- soldier: armoured trooper with shield ---------- */
  start("soldier");
  d.init = [](Enemy& e) { body(e, 14, 38, 70, 30, 500, 16); e.armor = true; toPlayer(e); e.debris = mech().b; };
  d.armorHit = [](Enemy& e, double x, double y) { return sign(x - e.x) == e.face && y > e.y - 64 && y < e.y - 6; };
  d.update = [](Enemy& e, double dt) {
    e.stop -= dt;
    walk(e, dt, e.stop > 0 ? 0 : 60);
    e.cd -= dt;
    if (e.cd <= 0 && onScreen(e, -20) && dist(e) < 650 && sees(e)) {
      facePlayer(e); e.cd = rand(1.8, 2.8) - wi() * 0.15; e.stop = 0.6;
      for (int k = -1; k <= 1; k++) { const double a = (e.face > 0 ? 0 : U::PI) + k * 0.2; G::eshoot(e.x + e.face * 34, e.y - 44, std::cos(a) * 380, std::sin(a) * 380, Sh(EK::bolt).C(mech().eye).R(6)); }
      A::sfx("eshot2");
    }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("soldier", e.stop > 0 ? 0 : fr(8, e.t * 1.1)), e.x, e.y + 1, &mech(), Op().F(e.face < 0)); };
  add(d);

  /* ---------- jetpack trooper ---------- */
  start("jetpack");
  d.init = [](Enemy& e) { body(e, 8, 36, 64, 27, 400, 14); e.ph = rand(TAU); e.ox = rand(180.0, 380.0); e.oy = rand(-90.0, 60.0); e.debris = mech().b; };
  d.update = [](Enemy& e, double dt) {
    const Player& p = G::player;
    const double tx = p.x + (e.x > p.x ? e.ox : -e.ox), ty = p.y - 200 + e.oy + std::sin(e.t * 1.7 + e.ph) * 50;
    for (auto& o : G::enemies) if (o.get() != &e && o->def == e.def && std::fabs(o->x - e.x) < 50 && std::fabs(o->y - e.y) < 60) { double a = sign(e.x - o->x), b = sign(e.y - o->y); e.vx += (a ? a : 1) * 300 * dt; e.vy += (b ? b : 1) * 300 * dt; }
    e.vx += clamp((tx - e.x) / 100, -1, 1) * 500 * dt; e.vy += clamp((ty - e.y) / 100, -1, 1) * 500 * dt;
    e.vx *= 0.97; e.vy *= 0.97;
    fly(e, dt);
    facePlayer(e);
    e.cd -= dt;
    if (e.cd <= 0 && onScreen(e, -30) && sees(e)) { e.cd = rand(1.2, 2.2) - wi() * 0.1; double vx, vy; G::aimAt(e.x, e.y - 34, 400, 0, vx, vy); G::eshoot(e.x + e.face * 16, e.y - 34, vx, vy, Sh(EK::bolt).C(mech().eye).R(6)); A::sfx("eshot2"); }
    if (U::random() < dt * 30) { Fx::P q; q.k = Fx::glowK; q.x = e.x - e.face * 10; q.y = e.y - 8; q.vy = 160; q.size = 6; q.size2 = 2; q.rgb = 0xffaa50; q.life = 0.2; q.hot = true; Fx::add(q); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("jetpack", fr(6, e.t * 1.6)), e.x, e.y - 32, &mech(), Op().F(e.face < 0)); glowAt(g, 0x6ebeff, e.x - e.face * 16, e.y - 14, 18 + U::wild() * 5, 0.8, true); };
  add(d);

  /* ---------- missile pod ---------- */
  start("missiler");
  d.init = [](Enemy& e) { body(e, 16, 58, 56, 31, 600, 15); e.debris = mech().b; };
  d.update = [](Enemy& e, double dt) {
    e.cd -= dt;
    e.open = std::max(0.0, e.open - dt * 2);
    if (e.cd <= 0 && onScreen(e, 20) && dist(e) < 700 && sees(e)) {
      e.cd = rand(3.0, 4.0) - wi() * 0.2; e.open = 1;
      for (int k = 0; k < 2; k++) G::eshoot(e.x - 10 + k * 20, e.y - 38, (k - 0.5) * 200, -420, Sh(EK::missile).H(2.2).R(8).D(18).L(5));
      A::sfx("missile");
    }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, "missiler", e.x, e.y + 1, &mech(), Op().F(dx(e) < 0)); if (e.open > 0) glowAt(g, 0xffaa3c, e.x, e.y - 54, 34 * e.open, 0.8, true); };
  add(d);

  /* ---------- spider mech ---------- */
  start("spider");
  d.init = [](Enemy& e) { body(e, 22, 70, 54, 33, 800, 20); toPlayer(e); e.debris = mech().b; e.jumpT = rand(2.0, 4.0); };
  d.update = [](Enemy& e, double dt) {
    walk(e, dt, e.onGround ? 90 : FREE);
    e.jumpT -= dt;
    if (e.onGround && e.jumpT <= 0 && dist(e) < 600) { e.jumpT = rand(2.5, 4.0); facePlayer(e); e.vy = -760; e.vx = e.face * 220; e.onGround = false; }
    e.cd -= dt;
    if (e.cd <= 0 && onScreen(e, -20) && sees(e)) {
      e.cd = rand(1.4, 2.2) - wi() * 0.1;
      for (int k = -1; k <= 1; k++) { double vx, vy; G::aimAt(e.x, e.y - 26, 330, 0, vx, vy); const double a = std::atan2(vy, vx) + k * 0.25; G::eshoot(e.x + e.face * 26, e.y - 26, std::cos(a) * 330, std::sin(a) * 330, Sh().C(mech().eye).R(6)); }
      A::sfx("eshot");
    }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("spider", fr(8, e.t * 1.8)), e.x, e.y + 1, &mech(), Op().F(e.face < 0)); };
  add(d);
  start("spiderling");
  d.init = [](Enemy& e) { body(e, 2, 40, 28, 17, 60, 10); toPlayer(e); };
  d.update = [](Enemy& e, double dt) { walk(e, dt, 170, false); if (U::random() < dt) facePlayer(e); if (e.t > 15) e.dead = true; };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("bug", fr(8, e.t * 4)), e.x, e.y + 1, &org(), Op().F(e.face < 0).S(0.72)); };
  add(d);

  /* ---------- spitter: organic turret, lobs acid ---------- */
  start("spitter");
  d.init = [](Enemy& e) { body(e, 10, 52, 52, 27, 300, 14); e.debris = org().b; e.boomRGB = 0xb4ff50; };
  d.update = [](Enemy& e, double dt) {
    e.cd -= dt; e.open = std::max(0.0, e.open - dt * 2);
    if (e.cd <= 0 && onScreen(e, -10) && dist(e) < 600 && sees(e)) {
      e.cd = rand(1.8, 2.8); e.open = 1;
      const double q = dx(e), tt = 0.9;
      for (int k = 0; k < 3; k++) G::eshoot(e.x, e.y - 34, q / tt + (k - 1) * 60, -480 - k * 40, Sh(EK::spore).G(900).R(7));
      A::sfx("eshot");
    }
  };
  d.draw = [](Canvas& g, Enemy& e) {
    static const int F[6] = {3, 3, 4, 5, 6, 7};
    put(g, e, nm("spitter", e.open > 0 ? F[(int)std::floor((1 - e.open) * 5.9)] : fr(2, e.t * 0.8) ? 7 : 0), e.x, e.y + 1, &org());
    if (e.open > 0) glowAt(g, 0xb4ff50, e.x, e.y - 52, 24 * e.open, 0.8, true);
  };
  add(d);
}
}  // namespace Foes

namespace Enemies {
void init() { Foes::enemies(); Foes::bestiary(); }
const Def* find(const std::string& type) { auto& t = Foes::types(); auto it = t.find(type); return it == t.end() ? nullptr : &it->second; }
}
}  // namespace IR
