// IRONFALL (native): enemies that live in one stage only, the inhabitants of the sunken city and some that roam several worlds (bestiary.js)
#include "foes.h"

namespace IR { namespace Foes {
static inline BLRgba32 col(uint32_t rgb) { return BLRgba32(0xFF000000u | rgb); }
static void steer(Enemy& e, double tx, double ty, double acc, double mx, double dt) { const double a = std::atan2(ty - e.y, tx - e.x); e.vx += std::cos(a) * acc * dt; e.vy += std::sin(a) * acc * dt; const double s = U::hypot(e.vx, e.vy); if (s > mx) { e.vx *= mx / s; e.vy *= mx / s; } }
static void lob(double x, double y, double t, const Sh& o) { const double g = 900, X = G::player.x - x, Y = G::player.y - 40 - y; Sh s = o; s.g = g; G::eshoot(x, y, X / t, Y / t - (g * t) / 2, s); }
static void ring(double x, double y, int n, double sp, const Sh& o, double a0 = 0) { for (int k = 0; k < n; k++) { const double a = a0 + ((double)k / n) * TAU; G::eshoot(x, y, std::cos(a) * sp, std::sin(a) * sp, o); } }
static void gone(Enemy& e) { e.dead = true; if (e.spawn) e.spawn->state = 2; }
static void glow(Canvas& g, uint32_t rgb, double x, double y, double r, double a = 0.7) { Gfx::glowAt(g, rgb, x, y, r, a, true); }
static double prismEnd(const Enemy& e) { double L = 0; const double x = e.x, y = e.y - 23; while (L < 760 && !G::solidAt(x + std::cos(e.aim) * L, y + std::sin(e.aim) * L)) L += 10; return L; }
static void tickBurst(Enemy& e) { ring(e.x, e.y - 24, 10, 300, Sh(EK::spore).G(260).R(7).L(2), rand(1.0)); Fx::Ex x; x.rgb = 0xffdc50; Fx::explode(e.x, e.y - 24, 24, x); A::sfx("boomBig"); }

void bestiary() {
  Def d;
  auto start = [&](const char* n) { d = Def(); d.name = n; };

  /* ================= one stage only ================= */
  /* 1 Landing Zone: canyon ray - sails through the sky and swoops */
  start("ray");
  d.init = [](Enemy& e) { body(e, 9, 74, 36, 31, 350, 15); toPlayer(e); e.hy = e.y; e.ph = rand(1.0); e.mode = "sail"; e.debris = 0x5a3a3a; };
  d.update = [](Enemy& e, double dt) {
    if (e.mode == "sail") {
      e.vx += (e.face * 120 - e.vx) * dt * 2; e.vy += (clamp(e.hy - e.y, -60, 60) + std::sin(e.t * 2 + e.ph * 6) * 40 - e.vy) * dt * 2;
      if (std::fabs(dx(e)) > 620) facePlayer(e);
      e.cd -= dt; if (e.cd <= 0 && dy(e) > 40 && std::fabs(dx(e)) < 420 && sees(e)) { e.mode = "dive"; facePlayer(e); e.st = 0; e.vx = dx(e) * 0.9; e.vy = 520; A::sfx("eshot2"); }
    } else { e.st += dt; e.vy -= 720 * dt; if (e.st > 1.35) { e.mode = "sail"; e.hy = std::min(e.hy, e.y); e.cd = rand(1.6, 3.0); } }
    fly(e, dt);
  };
  d.draw = [](Canvas& g, Enemy& e) { const bool v = e.mode == "dive"; put(g, e, nm("ray", v ? 1 : fr(8, e.t * 0.9 + e.ph)), e.x, e.y - 18, nullptr, Op().F(e.face < 0).R(v ? clamp(e.vy / 900, -0.5, 0.5) * e.face : 0)); };
  add(d);
  /* 2 Sunset Ridge: ram - scrapes the ground, then charges */
  start("ram");
  d.init = [](Enemy& e) { body(e, 24, 78, 62, 34, 700, 22); toPlayer(e); e.mode = "graze"; e.armor = true; e.debris = 0x6a3218; };
  d.armorHit = [](Enemy& e, double x, double) { return e.mode == "run" && sign(x - e.x) == e.face; };
  d.update = [](Enemy& e, double dt) {
    e.st -= dt;
    if (e.mode == "graze") { walk(e, dt, 45); if (e.st <= 0 && std::fabs(dx(e)) < 520 && std::fabs(dy(e)) < 90 && sees(e)) { facePlayer(e); e.mode = "scrape"; e.st = 0.6; A::sfx("growl"); } }
    else if (e.mode == "scrape") { walk(e, dt, 0, false); if (U::random() < dt * 25) Fx::dustAt(e.x - e.face * 30, e.y, 2); if (e.st <= 0) { e.mode = "run"; e.st = 1.5; } }
    else if (e.mode == "run") {
      const double f = e.face; const MoveRes r = walk(e, dt, 470);
      if (U::random() < dt * 30) Fx::dustAt(e.x - f * 34, e.y, 1);
      if (r.wall) { e.mode = "daze"; e.st = 1.2; e.face = f; Fx::addShake(7); A::sfx("crusher"); Fx::dustAt(e.x + f * 40, e.y - 20, 8); } else if (e.st <= 0 || e.face != f) { e.mode = "graze"; e.st = 0.8; }
    } else { walk(e, dt, 0, false); if (e.st <= 0) { e.mode = "graze"; e.st = 0.6; } }
  };
  d.draw = [](Canvas& g, Enemy& e) {
    const bool z = e.mode == "daze";
    put(g, e, nm("ram", z ? 0 : fr(8, e.t * (e.mode == "run" ? 3 : e.mode == "scrape" ? 2 : 0.8))), e.x, e.y + 1, nullptr, Op().F(e.face < 0));
    if (z) for (int i = 0; i < 3; i++) { const double q = e.t * 5 + i * 2.1; g.fillStyle(col(0xffe060)); g.fillRect(e.x + e.face * 30 + std::cos(q) * 18, e.y - 74 + std::sin(q) * 5, 4.8, 4.8); }
  };
  add(d);
  /* 3 The Big Fall: crystal bats - sleep under the ceiling, come in flutters */
  start("bat");
  d.init = [](Enemy& e) { body(e, 4, 40, 32, 21, 200, 11); e.ph = rand(1.0); e.wake = false; e.debris = 0x3a2a80; e.y += 20; };
  d.update = [](Enemy& e, double dt) {
    if (!e.wake) { if (dist(e) < 430 && sees(e)) { e.wake = true; e.vy = 160; A::sfx("eshot"); } return; }
    steer(e, G::player.x + std::sin(e.t * 2.3 + e.ph * 9) * 150, G::player.y - 40 + std::sin(e.t * 3.7 + e.ph * 5) * 90, 640, 250, dt); fly(e, dt); e.face = e.vx > 0 ? 1 : -1;
    e.cd -= dt; if (e.cd <= 0 && dist(e) < 380 && sees(e)) { e.cd = rand(2.0, 3.4); double vx, vy; G::aimAt(e.x, e.y - 14, 340, 0, vx, vy); G::eshoot(e.x, e.y - 14, vx, vy, Sh(EK::shard).R(6)); A::sfx("eshot"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { if (!e.wake) put(g, e, "bat0", e.x, e.y - 22, nullptr, Op().R(U::PI)); else put(g, e, nm("bat", fr(8, e.t * 2.6 + e.ph)), e.x, e.y - 16, nullptr, Op().F(e.face < 0)); };
  add(d);
  /* 4 Drowned Temple: idol - looks like a statue until somebody comes close */
  start("idol");
  d.init = [](Enemy& e) { body(e, 34, 60, 80, 38, 1200, 24); toPlayer(e); e.mode = "stone"; e.armor = true; e.debris = 0x6a6258; };
  d.armorHit = [](Enemy& e, double, double) { return e.mode == "stone"; };
  d.onHit = [](Enemy& e, double, double) { if (e.mode == "stone" && e.hp < e.maxHp - 1) { e.mode = "walk"; e.st = 1; A::sfx("roar"); } };
  d.update = [](Enemy& e, double dt) {
    if (e.mode == "stone") { walk(e, dt, 0, false); if (dist(e) < 250 && sees(e)) { e.mode = "walk"; e.st = 1; A::sfx("roar"); Fx::addShake(4); Fx::dustAt(e.x, e.y, 10); } return; }
    if (e.mode == "jump") { const MoveRes r = walk(e, dt, FREE, false); if (r.ground) { e.mode = "walk"; e.st = rand(1.6, 2.6); A::sfx("stomp"); Fx::addShake(9); Fx::dustAt(e.x, e.y, 14); for (int s : {-1, 1}) G::eshoot(e.x + s * 30, e.y - 12, s * 330, 0, Sh(EK::bolt).C(0x5af0ff).R(9).L(1.3)); } return; }
    walk(e, dt, 50); if (U::random() < dt * 1.5) facePlayer(e);
    e.st -= dt; if (e.st <= 0 && e.onGround && dist(e) < 420 && sees(e)) { facePlayer(e); e.mode = "jump"; e.vy = -760; e.vx = clamp(dx(e) * 1.2, -280, 280); e.onGround = false; }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("idol", e.mode == "stone" ? 0 : e.mode == "jump" ? 5 : fr(8, e.t * 0.9)), e.x, e.y + 1, nullptr, Op().F(e.face < 0)); if (e.mode != "stone") glow(g, 0x5af0ff, e.x + e.face * 8, e.y - 70, 26, 0.7); };
  add(d);
  /* 6 Hive Gate: snapper - a rooted plant that bites and spits seeds */
  start("snapper");
  d.init = [](Enemy& e) { body(e, 18, 48, 72, 34, 500, 20); toPlayer(e); e.debris = 0x8a1a48; e.boomRGB = 0xff6eb4; };
  d.update = [](Enemy& e, double dt) {
    facePlayer(e); e.cd -= dt; e.bite = std::max(0.0, e.bite - dt * 2.2);
    const double q = dist(e);
    if (q < 140 && e.bite <= 0) { e.bite = 1; A::sfx("eshot2"); }
    if (e.bite > 0.45 && e.bite < 0.75 && G::player.dead <= 0 && std::fabs(G::player.x - (e.x + e.face * 58)) < 46 && std::fabs(dy(e)) < 66) G::hurtPlayer(e.dmg, e.x);
    if (e.cd <= 0 && q > 150 && q < 620 && onScreen(e, -10) && sees(e)) { e.cd = rand(2.0, 3.0); double vx, vy; const double a = G::aimAt(e.x, e.y - 60, 1, 0, vx, vy); for (int k = -1; k <= 1; k++) G::eshoot(e.x + e.face * 34, e.y - 58, std::cos(a + k * 0.2) * 320, std::sin(a + k * 0.2) * 320, Sh(EK::spore).R(7)); e.spit = 0.4; A::sfx("eshot"); }
    e.spit = std::max(0.0, e.spit - dt);
  };
  d.draw = [](Canvas& g, Enemy& e) { const double b = e.bite; const bool v = b > 0.45 && b < 0.75; const int k = b > 0.7 ? 5 : b > 0.45 ? 6 : b > 0 ? 1 : e.spit > 0 ? 4 : fr(8, e.t * 0.7); put(g, e, nm("snapper", k), e.x + (v ? e.face * 22 : 0), e.y + 1, nullptr, Op().F(e.face < 0).R(v ? e.face * 0.25 : 0)); };
  add(d);
  /* 7 Brood Chamber: tick - runs up and bursts */
  start("tick");
  d.init = [](Enemy& e) { body(e, 9, 46, 46, 27, 350, 16); toPlayer(e); e.fuse = -1; e.debris = 0x8a3a10; e.boomRGB = 0xffc83c; };
  d.onDeath = tickBurst;
  d.update = [](Enemy& e, double dt) {
    const bool near_ = std::fabs(dx(e)) < 380 && std::fabs(dy(e)) < 110;
    if (e.fuse < 0) { if (near_ && U::random() < dt * 4) facePlayer(e); walk(e, dt, near_ ? 165 : 55); if (dist(e) < 85) { e.fuse = 0.65; A::sfx("timeWarn"); } }
    else { walk(e, dt, 0, false); e.fuse -= dt; if (e.fuse <= 0) { gone(e); tickBurst(e); if (dist(e) < 110) G::hurtPlayer(20, e.x); } }
  };
  d.draw = [](Canvas& g, Enemy& e) { const bool bl = e.fuse >= 0; put(g, e, nm("tick", fr(8, e.t * (bl ? 4 : 1.6))), e.x, e.y + 1, nullptr, Op().F(e.face < 0).S(bl ? 1 + 0.12 * std::sin(e.t * 40) : 1)); glow(g, 0xffbe32, e.x - e.face * 10, e.y - 30, bl ? 46 : 26, bl ? 0.9 : 0.4); };
  add(d);
  /* 8 Steel Foundry: slagger - throws molten steel in high arcs */
  start("slagger");
  d.init = [](Enemy& e) { body(e, 30, 56, 82, 38, 1100, 20); toPlayer(e); e.debris = 0x8a929c; e.boomRGB = 0xff9632; };
  d.update = [](Enemy& e, double dt) {
    e.stop -= dt; walk(e, dt, e.stop > 0 ? 0 : 34); e.cd -= dt;
    if (e.cd <= 0 && onScreen(e, 10) && dist(e) < 640 && sees(e)) { facePlayer(e); e.cd = rand(2.0, 3.0); e.stop = 0.7; for (int k = 0; k < 3; k++) lob(e.x + e.face * 38, e.y - 46, 0.85 + k * 0.18, Sh(EK::fire).R(9)); A::sfx("splash"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("slagger", e.stop > 0 ? 4 : fr(8, e.t * 0.7)), e.x, e.y + 1, nullptr, Op().F(e.face < 0)); glow(g, 0xff9628, e.x + e.face * 34, e.y - 44, 26 + 4 * std::sin(e.t * 9), 0.8); };
  add(d);
  /* 9 Assembly Tower: grabber - hangs above its victim and drops */
  start("grabber");
  d.init = [](Enemy& e) { body(e, 14, 46, 80, 34, 600, 20); e.mode = "seek"; e.hy = e.y; e.debris = 0x8a8a5a; };
  d.update = [](Enemy& e, double dt) {
    const Player& p = G::player;
    if (e.mode == "seek") {
      if (dist(e) < 560 && sees(e)) steer(e, p.x, p.y - 190, 520, 210, dt); else steer(e, e.x, e.hy, 100, 60, dt);
      e.vx *= 1 - dt; e.vy *= 1 - dt; e.cd -= dt;
      if (e.cd <= 0 && std::fabs(dx(e)) < 34 && dy(e) > 60 && dy(e) < 330 && sees(e)) { e.mode = "aim"; e.st = 0.35; e.vx = e.vy = 0; A::sfx("clang"); }
    }
    else if (e.mode == "aim") { e.st -= dt; if (e.st <= 0) { e.mode = "drop"; e.vy = 760; e.st = 0.75; } }
    else if (e.mode == "drop") { e.st -= dt; if (e.st <= 0 || std::fabs(e.vy) < 300) { e.mode = "up"; e.st = 0.9; A::sfx("crusher"); Fx::dustAt(e.x, e.y, 6); } }
    else { e.vy = -190; e.vx *= 0.9; e.st -= dt; if (e.st <= 0) { e.mode = "seek"; e.cd = rand(0.8, 1.6); } }
    fly(e, dt);
  };
  d.draw = [](Canvas& g, Enemy& e) { const bool a = e.mode == "aim"; put(g, e, nm("grabber", fr(6, e.t * (a ? 6 : 3))), e.x, e.y - 40, nullptr); if (a) glow(g, 0xff3c28, e.x, e.y - 10, 30, 0.9); };
  add(d);
  /* 10 Reactor Run: lancer - lines up, then rams through at full speed */
  start("lancer");
  d.init = [](Enemy& e) { body(e, 7, 100, 28, 24, 400, 22); e.mode = "aim"; e.st = 1.1; e.debris = 0xc0c8d4; };
  d.update = [](Enemy& e, double dt) {
    if (e.mode == "aim") { const double tx = G::cam.x + G::vw - 90; e.x += (tx - e.x) * std::min(1.0, dt * 5); e.y += clamp(G::player.y - 20 - e.y, -190, 190) * std::min(1.0, dt * 3); e.st -= dt; if (e.st <= 0) { e.mode = "ram"; A::sfx("missile"); } }
    else { e.x -= 820 * dt; if (U::random() < dt * 50) Fx::smokeAt(e.x + 60, e.y - 14, 60, 0, 4, 14, 0.4, 1); if (e.x < G::cam.x - 160) gone(e); }
  };
  d.draw = [](Canvas& g, Enemy& e) { if (e.mode == "aim" && !even(e.t * 14)) { g.fillStyle(rgba(255, 50, 40, 0.55f)); const double w = e.x - G::cam.x - 60; if (w > 0) g.fillRect(G::cam.x, e.y - 15, w, 2); } put(g, e, nm("lancer", fr(6, e.t * 5)), e.x, e.y - 14, nullptr, Op().F(true)); glow(g, 0xff963c, e.x + 60, e.y - 14, 30, 0.8); };
  add(d);
  /* 11 Core Access: prism - a floating eye with a cutting beam */
  start("prism");
  d.init = [](Enemy& e) { body(e, 18, 46, 46, 30, 900, 18); e.mode = "watch"; e.hx = e.x; e.hy = e.y; e.aim = 0; e.debris = 0x7a8296; e.boomRGB = 0xff5af0; };
  d.update = [](Enemy& e, double dt) {
    e.st -= dt; e.cd -= dt;
    if (e.mode == "watch") { e.x = e.hx + std::sin(e.t * 0.9) * 26; e.y = e.hy + std::sin(e.t * 1.7) * 16; if (e.cd <= 0 && dist(e) < 620 && onScreen(e, -10) && sees(e)) { e.mode = "aim"; e.st = 0.75; A::sfx("charge"); } }
    else if (e.mode == "aim") { if (e.st > 0.25) e.aim = std::atan2(dy(e), dx(e)); if (e.st <= 0) { e.mode = "beam"; e.st = 0.4; e.len = prismEnd(e); A::sfx("laser"); } }
    else {
      const Player& p = G::player;
      const double x = e.x, y = e.y - 23, X = p.x - x, Y = p.y - 38 - y, q = X * std::cos(e.aim) + Y * std::sin(e.aim), off = std::fabs(-X * std::sin(e.aim) + Y * std::cos(e.aim));
      if (q > 0 && q < e.len + 10 && off < 28 && p.dead <= 0) G::hurtPlayer(e.dmg, e.x);
      if (e.st <= 0) { e.mode = "watch"; e.cd = rand(1.6, 2.6); }
    }
  };
  d.draw = [](Canvas& g, Enemy& e) {
    const double x = e.x, y = e.y - 23;
    const bool w = e.mode == "watch";
    if (!w) {
      const double L = e.mode == "beam" ? e.len : prismEnd(e);
      g.save(); g.translate(x, y); g.rotate(e.aim);
      if (e.mode == "aim") { if (!even(e.t * 20) && L > 20) { g.fillStyle(rgba(255, 60, 230, 0.6f)); g.fillRect(20, -0.8, L - 20, 1.6); } }
      else if (L > 16) { const double k = 5 + U::wild() * 3; g.fillStyle(col(0xc010a0)); g.fillRect(16, -k, L - 16, k * 2); g.fillStyle(col(0xff80f0)); g.fillRect(16, -k * 0.6, L - 16, k * 1.2); g.fillStyle(col(0xffffff)); g.fillRect(16, -k * 0.25, L - 16, k * 0.5); }
      g.restore();
      if (e.mode == "beam") glow(g, 0xff5af0, x + std::cos(e.aim) * L, y + std::sin(e.aim) * L, 44, 0.9);
    }
    put(g, e, nm("prism", fr(6, e.t * (w ? 1 : 4))), x, y, nullptr, Op().R(e.t * (w ? 0.6 : 3))); glow(g, 0xff50f0, x, y, w ? 26 : 46, 0.7);
  };
  add(d);
  /* 12 The Overmind: reaper - vanishes and slashes from behind */
  start("reaper");
  d.init = [](Enemy& e) { body(e, 20, 46, 76, 34, 1200, 22); e.mode = "float"; e.st = rand(1.0, 2.0); e.alpha = 1; e.face = -1; e.hy = e.y; e.debris = 0x5a5470; e.boomRGB = 0xbe6eff; };
  d.update = [](Enemy& e, double dt) {
    e.st -= dt; const Player& p = G::player;
    e.invuln = e.mode == "fade";
    if (e.mode == "float") { steer(e, p.x - sign(dx(e)) * 170, p.y - 20, 260, 95, dt); fly(e, dt); facePlayer(e); if (e.st <= 0 && dist(e) < 640) { e.mode = "fade"; e.st = 0.5; A::sfx("zap"); } }
    else if (e.mode == "fade") {
      e.alpha = std::max(0.0, e.alpha - dt * 3);
      if (e.st <= 0) {
        for (double s : {-p.face, p.face}) { const double x = p.x + s * 105, y = p.y - 2; if (!G::boxSolid(x - 24, y - 78, x + 24, y) && G::sees(x, y - 40, p.x, p.y - 40)) { e.x = x; e.y = y; e.vx = e.vy = 0; break; } }
        facePlayer(e); e.mode = "slash"; e.st = 0.85; e.hit = false; Fx::glow(e.x, e.y - 38, 20, 80, 0xbe6eff, 0.4, true);
      }
    } else {
      e.alpha = std::min(1.0, e.alpha + dt * 5);
      if (e.st < 0.42 && !e.hit) { e.hit = true; A::sfx("line2"); e.vx = e.face * 260; if (p.dead <= 0 && std::fabs(dx(e)) < 118 && std::fabs(dy(e)) < 70) G::hurtPlayer(e.dmg, e.x); }
      fly(e, dt); e.vx *= 0.93; if (e.st <= 0) { e.mode = "float"; e.st = rand(1.4, 2.4); }
    }
  };
  d.draw = [](Canvas& g, Enemy& e) {
    static const int F[4] = {3, 4, 5, 4};
    const int k = e.mode == "slash" ? (e.st > 0.45 ? 7 : e.st > 0.36 ? 1 : e.st > 0.24 ? 2 : 3) : F[fr(4, e.t * 0.8)];
    if (e.alpha < 0.04) return;
    const double a = g.globalAlpha(); g.globalAlpha(a * e.alpha); put(g, e, nm("reaper", k), e.x, e.y - 38, nullptr, Op().F(e.face < 0)); glow(g, 0xaa5aff, e.x, e.y - 10, 28, 0.6 * e.alpha); g.globalAlpha(a);
  };
  add(d);

  /* ================= 5 Sunken City ================= */
  start("jelly");
  d.init = [](Enemy& e) { body(e, 6, 38, 62, 27, 250, 15); e.ph = rand(1.0); e.hy = e.y; e.debris = 0xa040c0; e.boomRGB = 0xff82f0; };
  d.update = [](Enemy& e, double dt) {
    const double q = std::fmod(e.t * 0.65 + e.ph, 1); if (q < 0.2) e.vy -= 420 * dt; else e.vy += 62 * dt; e.vy *= 1 - dt * 0.9; if (e.y > e.hy + 90) e.vy -= 260 * dt;
    e.vx += clamp(dx(e), -1, 1) * (dist(e) < 460 ? 26 : 0) * dt; e.vx *= 1 - dt * 0.5; fly(e, dt);
    e.cd -= dt; if (e.cd <= 0 && dist(e) < 170) { e.cd = 2.4; e.zap = 0.45; A::sfx("shock"); ring(e.x, e.y - 30, 8, 260, Sh().C(0x78c8ff).R(6).L(0.7), e.ph * 6); }
    e.zap = std::max(0.0, e.zap - dt);
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("jelly", fr(8, e.t * 0.65 + e.ph)), e.x, e.y - 30, nullptr); glow(g, e.zap > 0 ? 0x8cdcff : 0xff78f0, e.x, e.y - 42, e.zap > 0 ? 70 : 34, e.zap > 0 ? 0.9 : 0.45); };
  add(d);
  start("angler");
  d.init = [](Enemy& e) { body(e, 15, 66, 46, 31, 500, 20); e.face = -1; e.hx = e.x; e.hy = e.y; e.mode = "lurk"; e.debris = 0x2a3040; };
  d.update = [](Enemy& e, double dt) {
    e.st -= dt; e.cd -= dt;
    if (e.mode == "lurk") { steer(e, e.hx + std::sin(e.t * 0.6) * 90, e.hy, 90, 60, dt); e.face = e.vx > 0 ? 1 : -1; if (e.cd <= 0 && dist(e) < 360 && sees(e)) { facePlayer(e); e.mode = "gape"; e.st = 0.4; e.vx = e.vy = 0; } }
    else if (e.mode == "gape") { if (e.st <= 0) { const double a = std::atan2(dy(e), dx(e)); e.vx = std::cos(a) * 480; e.vy = std::sin(a) * 480; e.mode = "lunge"; e.st = 0.75; A::sfx("growl"); } }
    else { e.vx *= 1 - dt * 1.1; e.vy *= 1 - dt * 1.1; if (e.st <= 0) { e.mode = "lurk"; e.cd = rand(1.0, 2.0); e.hx = e.x; e.hy = e.y; } }
    fly(e, dt);
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("angler", e.mode == "lurk" ? fr(5, e.t) : 5), e.x, e.y - 23, nullptr, Op().F(e.face < 0).R(e.mode == "lunge" ? std::atan2(e.vy * e.face, std::fabs(e.vx) + 1) * 0.6 : 0)); glow(g, 0xfff06e, e.x + e.face * 42, e.y - 34, 40 + 6 * std::sin(e.t * 5), 0.9); };
  add(d);
  start("eel");
  d.init = [](Enemy& e) { body(e, 12, 64, 50, 30, 450, 17); toPlayer(e); e.hy = e.y; e.debris = 0xc07010; e.boomRGB = 0x78d2ff; };
  d.update = [](Enemy& e, double dt) {
    if (e.charge > 0) { e.charge -= dt; e.vx *= 0.9; e.vy *= 0.9; if (e.charge <= 0) { ring(e.x, e.y - 25, 10, 330, Sh(EK::bolt).C(0x6ec8ff).R(7).L(1.4), rand(1.0)); A::sfx("shock"); Fx::glow(e.x, e.y - 25, 30, 130, 0x78d2ff, 0.4, true); } }
    else { e.vx += (e.face * 130 - e.vx) * dt * 2.5; e.vy += ((e.hy - e.y) * 2 + std::sin(e.t * 2.6) * 70 - e.vy) * dt * 2.5; e.cd -= dt; if (e.cd <= 0 && dist(e) < 330 && sees(e)) { e.charge = 0.8; e.cd = rand(2.6, 3.8); A::sfx("charge"); } if (std::fabs(dx(e)) > 560) facePlayer(e); }
    const double v = e.vx; fly(e, dt); if (e.vx * v < 0) e.face = -e.face;
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("eel", e.charge > 0 ? 2 + fr(4, e.t * 5) : fr(8, e.t * 0.9)), e.x, e.y - 25, nullptr, Op().F(e.face < 0)); if (e.charge > 0) { glow(g, 0x6ec8ff, e.x, e.y - 25, 90 * (1 - e.charge * 0.6), 0.8); Gfx::bolt(g, e.x - 40, e.y - 25, e.x + 40, e.y - 25, 0x8cdcff, 1.6, 16, U::wild()); } };
  add(d);
  start("crab");
  d.init = [](Enemy& e) { body(e, 18, 64, 44, 32, 450, 18); toPlayer(e); e.debris = 0xa02a10; };
  d.update = [](Enemy& e, double dt) {
    walk(e, dt, std::fabs(dx(e)) < 420 && std::fabs(dy(e)) < 90 ? 110 : 45); if (U::random() < dt * 0.6) facePlayer(e);
    e.cd -= dt; if (e.cd <= 0 && dist(e) < 520 && onScreen(e) && sees(e)) { e.cd = rand(2.0, 3.0); for (int k = -2; k <= 2; k++) G::eshoot(e.x, e.y - 44, k * 85, -330 + std::abs(k) * 40, Sh().C(0x96e6ff).R(7).G(130).L(3)); A::sfx("bubble"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("crab", fr(8, e.t * 1.6)), e.x, e.y + 1, nullptr, Op().F(e.face < 0)); };
  add(d);
  start("sub");
  d.init = [](Enemy& e) { body(e, 28, 88, 54, 38, 1200, 22); toPlayer(e); e.hy = e.y; e.debris = 0xc0901a; e.boomRGB = 0xffc85a; };
  d.update = [](Enemy& e, double dt) {
    const bool near_ = dist(e) < 560 && sees(e); if (near_) facePlayer(e);
    const double tx = near_ ? G::player.x - e.face * 270 : e.x + e.face * 60, ty = near_ ? G::player.y - 10 : e.hy + std::sin(e.t) * 20; steer(e, tx, ty, 130, 92, dt); const double v = e.vx; fly(e, dt); if (!near_ && e.vx * v < 0) e.face = -e.face;
    e.cd -= dt; if (e.cd <= 0 && near_) { e.cd = rand(2.2, 3.4); G::eshoot(e.x + e.face * 48, e.y - 12, e.face * 230, 0, Sh(EK::missile).H(1.6).R(8).D(18).L(4)); A::sfx("torpedo"); }
    if (U::random() < dt * 14) Fx::bubble(e.x - e.face * 50, e.y - 26, 1);
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("sub", fr(6, e.t * 6)), e.x, e.y - 30, nullptr, Op().F(e.face < 0)); glow(g, 0xfff0a0, e.x + e.face * 54, e.y - 28, 30, 0.6); };
  add(d);
  start("squid");
  d.init = [](Enemy& e) { body(e, 10, 50, 52, 30, 400, 16); e.stroke = rand(0.4, 1.4); e.rot = 0; e.debris = 0x8a1030; e.boomRGB = 0xff5a78; };
  d.onHit = [](Enemy& e, double, double) { if (!e.ink && e.hp < e.maxHp * 0.6) { e.ink = true; for (int i = 0; i < 26; i++) { const double a = rand(TAU), s = rand(30.0, 190.0); Fx::smokeAt(e.x, e.y - 26, std::cos(a) * s, std::sin(a) * s, 14, 46, rand(1.2, 2.4), 2.4); } e.stroke = 0; } };
  d.update = [](Enemy& e, double dt) {
    e.stroke -= dt; e.vx *= 1 - dt * 1.7; e.vy *= 1 - dt * 1.7;
    if (e.stroke <= 0) {
      e.stroke = rand(1.1, 1.7); e.kick = 0.5;
      const bool near_ = dist(e) < 560 && sees(e);
      const double a = near_ ? std::atan2(dy(e), dx(e)) + (e.ink && e.hp < 5 ? U::PI : rand(-0.35, 0.35)) : rand(TAU);
      e.vx = std::cos(a) * 400; e.vy = std::sin(a) * 400; e.rot = a; Fx::bubble(e.x, e.y - 26, 3);
    }
    e.kick = std::max(0.0, e.kick - dt); fly(e, dt);
  };
  d.draw = [](Canvas& g, Enemy& e) { const bool f = std::cos(e.rot) > 0; put(g, e, nm("squid", e.kick > 0.3 ? 0 : e.stroke < 0.22 ? 7 : e.stroke < 0.4 ? 6 : fr(5, e.t)), e.x, e.y - 26, nullptr, Op().F(f).R(clamp(std::sin(e.rot), -0.7, 0.7) * (f ? 0.6 : -0.6))); };
  add(d);
  start("piranha");
  d.init = [](Enemy& e) { body(e, 3, 40, 26, 19, 120, 10); e.ph = rand(TAU); e.hx = e.x; e.hy = e.y; e.face = -1; e.debris = 0xc04010; };
  d.update = [](Enemy& e, double dt) {
    if (dist(e) < 430 && sees(e)) steer(e, G::player.x + std::cos(e.t * 1.9 + e.ph) * 70, G::player.y - 32 + std::sin(e.t * 2.3 + e.ph) * 60, 560, 235, dt); else steer(e, e.hx + std::cos(e.t * 0.8 + e.ph) * 110, e.hy + std::sin(e.t * 1.3 + e.ph) * 40, 260, 100, dt);
    fly(e, dt); if (std::fabs(e.vx) > 20) e.face = e.vx > 0 ? 1 : -1;
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("fish", fr(6, e.t * 3 + e.ph)), e.x, e.y - 13, nullptr, Op().F(e.face < 0).S(0.86).R(clamp(e.vy / 500, -0.5, 0.5) * e.face)); };
  add(d);

  /* ================= at home in several worlds ================= */
  start("beetle");
  d.init = [](Enemy& e) { body(e, 16, 66, 50, 33, 500, 17); toPlayer(e); e.debris = 0x203040; e.boomRGB = 0xff963c; };
  d.update = [](Enemy& e, double dt) {
    e.stop -= dt; walk(e, dt, e.stop > 0 ? 0 : 42); e.cd -= dt;
    if (e.cd <= 0 && dist(e) < 680 && dist(e) > 120 && onScreen(e, 40) && sees(e)) { facePlayer(e); e.cd = rand(2.2, 3.2); e.stop = 0.5; lob(e.x + e.face * 14, e.y - 66, clamp(dist(e) / 420, 0.7, 1.3), Sh(EK::bomb).R(9).D(18)); Fx::glow(e.x + e.face * 14, e.y - 66, 8, 30, 0xffbe5a, 0.2, true); A::sfx("eshot2"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("beetle", e.stop > 0 ? 0 : fr(8, e.t * 1.6)), e.x - (e.stop > 0.35 ? e.face * 4 : 0), e.y + 1, nullptr, Op().F(e.face < 0)); };
  add(d);
  start("ape");
  d.init = [](Enemy& e) { body(e, 20, 58, 78, 37, 700, 20); toPlayer(e); e.jumpT = rand(0.8, 2.0); e.debris = 0x4a3a5a; };
  d.update = [](Enemy& e, double dt) {
    const bool near_ = dist(e) < 520 && std::fabs(dy(e)) < 200;
    if (e.leap) { walk(e, dt, FREE, false); if (e.onGround) { e.leap = false; A::sfx("stomp"); Fx::addShake(5); Fx::dustAt(e.x, e.y, 9); } return; }
    walk(e, dt, near_ ? 165 : 50); if (near_ && U::random() < dt * 2.5) facePlayer(e);
    e.jumpT -= dt; if (e.jumpT <= 0 && e.onGround && near_) { e.jumpT = rand(1.4, 2.8); facePlayer(e); e.leap = true; e.onGround = false; e.vy = -820; e.vx = clamp(dx(e) * 1.25, -360, 360); A::sfx("growl"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("ape", e.leap ? 2 : fr(8, e.t * 1.7)), e.x, e.y + 1, nullptr, Op().F(e.face < 0)); };
  add(d);
  start("gunship");
  d.init = [](Enemy& e) { body(e, 38, 110, 64, 46, 2000, 24); toPlayer(e); e.burst = 0; e.side = U::random() < 0.5 ? -1 : 1; e.drop = "power"; e.debris = 0x3a3e48; e.boomRGB = 0xffaa50; };
  d.update = [](Enemy& e, double dt) {
    const Player& p = G::player; if (dist(e) < 900) steer(e, p.x + e.side * 320, p.y - 210 + std::sin(e.t * 1.3) * 40, 330, 190, dt); e.vx *= 1 - dt * 0.7; e.vy *= 1 - dt * 0.7; fly(e, dt); facePlayer(e);
    e.cd -= dt; if (e.cd <= 0 && onScreen(e, -20) && sees(e)) { e.cd = rand(2.4, 3.4); e.burst = 5; if (U::random() < 0.5) { G::eshoot(e.x, e.y - 10, e.face * 120, 60, Sh(EK::missile).H(1.8).R(8).D(18).L(4)); A::sfx("missile"); } if (U::random() < 0.4) e.side = -e.side; }
    if (e.burst > 0) { e.bt -= dt; if (e.bt <= 0) { e.bt = 0.1; e.burst--; double vx, vy; G::aimAt(e.x + e.face * 50, e.y - 8, 520, 0.08, vx, vy); G::eshoot(e.x + e.face * 50, e.y - 8, vx, vy, Sh(EK::bolt).C(0xff783c).R(6)); A::sfx("eshot"); } }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("gunship", fr(4, e.t * 9)), e.x, e.y - 34, nullptr, Op().F(e.face < 0).R(clamp(e.vx / 900, -0.2, 0.2))); };
  add(d);
  start("puff");
  d.init = [](Enemy& e) { body(e, 7, 46, 58, 29, 300, 14); e.ph = rand(1.0); e.hy = e.y; e.debris = 0x7a4a90; e.boomRGB = 0xd28cff; };
  d.onDeath = [](Enemy& e) { ring(e.x, e.y - 30, 7, 230, Sh(EK::spore).R(7).L(2.2), rand(1.0)); };
  d.update = [](Enemy& e, double dt) { if (dist(e) < 520 && sees(e)) steer(e, G::player.x, G::player.y - 60, 120, 78, dt); else steer(e, e.x + std::cos(e.t * 0.5 + e.ph * 6) * 60, e.hy + std::sin(e.t + e.ph * 6) * 30, 60, 40, dt); fly(e, dt); };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("puff", fr(8, e.t * 0.9 + e.ph)), e.x, e.y - 30, nullptr); };
  add(d);
  start("snail");
  d.init = [](Enemy& e) { body(e, 22, 76, 52, 33, 500, 18); e.armor = true; toPlayer(e); e.debris = 0x707884; };
  d.armorHit = [](Enemy& e, double x, double) { return sign(x - e.x) != e.face; };  // the shell protects its back
  d.update = [](Enemy& e, double dt) {
    walk(e, dt, 24); e.cd -= dt;
    if (e.cd <= 0 && dist(e) < 480 && onScreen(e) && sees(e)) { e.cd = rand(2.6, 3.8); for (int k = 0; k < 5; k++) { const double a = -U::PI * (0.14 + k * 0.18); G::eshoot(e.x - e.face * 8, e.y - 40, std::cos(a) * 330, std::sin(a) * 330, Sh(EK::shard).R(6)); } A::sfx("eshot"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("snail", fr(8, e.t * 0.6)), e.x, e.y + 1, nullptr, Op().F(e.face < 0)); };
  add(d);
  start("trooper");
  d.init = [](Enemy& e) { body(e, 16, 38, 76, 32, 600, 18); toPlayer(e); e.debris = 0x2a1a1e; e.boomRGB = 0xff463c; };
  d.onHit = [](Enemy& e, double, double) { if (e.onGround && U::random() < 0.18) { e.vy = -640; e.vx = -e.face * 190; e.hop = true; e.onGround = false; } };
  d.update = [](Enemy& e, double dt) {
    if (e.hop) { walk(e, dt, FREE, false); if (e.onGround) e.hop = false; return; }
    e.stop -= dt; const bool near_ = dist(e) < 560 && sees(e); walk(e, dt, e.stop > 0 ? 0 : near_ && std::fabs(dx(e)) > 160 ? 115 : 70); if (near_ && U::random() < dt * 3) facePlayer(e);
    e.cd -= dt; if (e.cd <= 0 && near_ && onScreen(e, -10)) { facePlayer(e); e.cd = rand(1.4, 2.4); e.stop = 0.45; for (int k = 0; k < 2; k++) { double vx, vy; G::aimAt(e.x + e.face * 34, e.y - 48, 430 + k * 90, 0.05, vx, vy); G::eshoot(e.x + e.face * 34, e.y - 48, vx, vy, Sh(EK::bolt).C(0xff3c32).R(6)); } A::sfx("eshot2"); }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("trooper", e.stop > 0 ? 1 : fr(8, e.t * 1.2)), e.x, e.y + 1, nullptr, Op().F(e.face < 0)); if (e.stop > 0.25) glow(g, 0xff3c32, e.x + e.face * 36, e.y - 62, 26, 0.9); };
  add(d);
  start("hound");
  d.init = [](Enemy& e) { body(e, 7, 56, 44, 27, 300, 14); toPlayer(e); e.debris = 0xa0a8b4; };
  d.update = [](Enemy& e, double dt) {
    const bool near_ = dist(e) < 560 && std::fabs(dy(e)) < 150;
    if (e.leap) { walk(e, dt, FREE, false); if (e.onGround) e.leap = false; return; }
    walk(e, dt, near_ ? 285 : 60); if (near_ && std::fabs(dx(e)) > 90 && U::random() < dt * 5) facePlayer(e);
    if (near_ && e.onGround && std::fabs(dx(e)) < 190 && std::fabs(dx(e)) > 60 && sign(dx(e)) == e.face && U::random() < dt * 4) { e.leap = true; e.onGround = false; e.vy = -560; e.vx = e.face * 380; }
  };
  d.draw = [](Canvas& g, Enemy& e) { put(g, e, nm("hound", e.leap ? 7 : fr(8, e.t * (std::fabs(e.vx) > 150 ? 2.6 : 1))), e.x, e.y + 1, nullptr, Op().F(e.face < 0)); glow(g, 0x6ec8ff, e.x + e.face * 30, e.y - 38, 14, 0.8); };
  add(d);
}
} }  // namespace IR::Foes
