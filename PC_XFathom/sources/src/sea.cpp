// X-FATHOM (native): stages 1-4 – the coral shelf, the wreck graveyard, the magma vents and the hive.
// The enemies, attack patterns and bosses of world.js: Carcinus, the Abyssal Angler, the Magma Serpent and the Hive Mother.
#include <optional>
#include "audio.h"
#include "world.h"

namespace A = Audio;

namespace G {
static void defineEnemies() {
  {
    auto& d = def("fish", 12, 22, 13, 100, "fish");
    d.init = [](Enemy& e) {
      e.baseY = e.y; if (std::isnan(e.amp) || e.amp == 0) e.amp = U::rand(30, 60);
      e.freq = U::rand(2.2f, 3.2f); e.vx = -U::rand(170, 220); e.shootT = U::rand(1, 3);
    };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt;
      float ph = e.t * e.freq + e.ph;
      e.y = e.baseY + std::sin(ph) * e.amp;
      e.ang = -std::atan2(std::cos(ph) * e.amp * e.freq, -e.vx) * 0.6f;
      if (run.level >= 1) { e.shootT -= dt; if (e.shootT <= 0) { e.shootT = U::rand(2.5f, 4); if (canShoot(e)) eshot(e.x, e.y, aim(e), 220 * bmul()); } }
    };
  }
  {
    auto& d = def("dart", 8, 24, 8, 150, "dart");
    d.init = [](Enemy& e) { e.vx = -140; e.phase = 0; };
    d.update = [](Enemy& e, float dt) {
      if (e.phase == 0) {
        e.x += e.vx * dt;
        if (!player.dead) e.y += (player.y - e.y) * std::min(1.f, dt * 2.5f);
        if (e.t > 0.8f) { e.phase = 1; e.vx = -760 * bmul(); A::sfx("dart"); }
      } else { e.x += e.vx * dt; if (U::random() < 0.6f) Fx::bubbles(e.x + 26, e.y, 1, 2); }
    };
  }
  {
    auto& d = def("jelly", 30, 24, 20, 300, "jelly");
    d.init = [](Enemy& e) { e.vx = -scroll * 0.9f - 30; e.vy = (U::random() < 0.5f ? -1 : 1) * U::rand(30, 60); e.shootT = U::rand(1, 2); };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y += e.vy * dt + std::sin(e.t * 3) * 30 * dt;
      float top = std::max(60.f, ceilAt(e.x) + 40), bot = std::min(H - 60, floorAt(e.x) - 50);
      if (e.y < top) { e.y = top; e.vy = std::fabs(e.vy); }
      if (e.y > bot) { e.y = bot; e.vy = -std::fabs(e.vy); }
      e.shootT -= dt;
      if (e.shootT <= 0) { e.shootT = 2.4f; if (canShoot(e)) { ring(e.x, e.y, 6 + run.level * 2, 165 * bmul(), e.t, EO().K("e_violet")); A::sfx("eshot"); } }
    };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      float pul = 1 + std::sin(e.t * 5) * 0.06f;
      ctx.save(); ctx.translate(e.x, e.y); ctx.scale(1 / pul, pul);
      Gfx::draw(ctx, "jelly", 0, 0, 0, 1, white);
      ctx.restore();
    };
  }
  {
    auto& d = def("mine", 20, 17, 17, 200, "mine");
    d.init = [](Enemy& e) { e.vx = -scroll - 25; e.baseY = e.y; e.arm = -1; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt;
      e.y = e.baseY + std::sin(e.t * 1.6f + e.x * 0.01f) * 10;
      e.ang += dt * 0.8f;
      Player& p = player;
      if (e.arm < 0 && !p.dead && U::dist2(e.x, e.y, p.x, p.y) < 115 * 115) e.arm = 0.55f;
      if (e.arm >= 0) { e.arm -= dt; if (e.arm <= 0) killEnemy(e, false); }
    };
    d.onDeath = [](Enemy& e) { if (phase != BOSSDEATH) ring(e.x, e.y, 8, 185 * bmul(), e.ang); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      Gfx::draw(ctx, "mine", e.x, e.y, e.ang, 1, white);
      int on = e.arm >= 0 ? (int)std::floor(e.t * 16) % 2 : (int)std::floor(e.t * 2) % 2;
      if (on) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 40, 40), e.x, e.y, e.arm >= 0 ? 26 : 14, 0.9f, true); ctx.comp(Comp::SourceOver); }
    };
  }
  {
    auto& d = def("turret", 35, 22, 15, 400);
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 40; place(e, 12); e.fireT = 1.2f; e.ang = e.flip ? U::PI / 2 : -U::PI / 2; };
    d.update = [](Enemy& e, float dt) {
      e.x -= scroll * dt; place(e, 12);
      float a = aim(e);
      if (!e.flip && a > 0) a = a < U::PI / 2 ? -0.05f : -U::PI + 0.05f;
      if (e.flip && a < 0) a = a > -U::PI / 2 ? 0.05f : U::PI - 0.05f;
      e.ang += U::angDiff(a, e.ang) * std::min(1.f, dt * 4);
      e.fireT -= dt;
      if (e.fireT <= 0) { e.fireT = 1.7f / bmul(); if (canShoot(e)) { eshot(e.x + std::cos(e.ang) * 24, e.y + std::sin(e.ang) * 24, e.ang, 270 * bmul()); A::sfx("eshot"); } }
    };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      ctx.save(); ctx.translate(e.x, e.y); ctx.rotate(e.ang);
      ctx.fillStyle(white ? "#fff" : "#3c4654"); ctx.fillRect(0, -4, 28, 8);
      ctx.fillStyle(white ? "#fff" : "#9aa6b4"); ctx.fillRect(22, -5, 6, 10);
      ctx.restore();
      ctx.save(); ctx.translate(e.x, e.y); if (e.flip) ctx.scale(1, -1);
      Gfx::draw(ctx, "turret", 0, Gfx::has("turret") ? -4 : -2, 0, 1, white);
      ctx.restore();
    };
  }
  {
    auto& d = def("crab", 30, 26, 15, 350, "crab");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 50; e.y = floorAt(e.x) - 16; e.vy = 0; e.air = false; e.fireT = U::rand(1, 2); e.hopT = U::rand(1, 2.5f); };
    d.update = [](Enemy& e, float dt) {
      e.x -= (scroll + 45) * dt;
      float fy = floorAt(e.x) - 16;
      if (e.air) { e.vy += 900 * dt; e.y += e.vy * dt; if (e.y >= fy) { e.y = fy; e.air = false; Fx::bubbles(e.x, fy + 10, 4, 14); } }
      else { e.y = fy + std::fabs(std::sin(e.t * 12)) * -2; e.hopT -= dt; if (e.hopT <= 0) { e.hopT = U::rand(1.5f, 3); e.air = true; e.vy = -U::rand(250, 380); } }
      e.fireT -= dt;
      if (e.fireT <= 0) {
        e.fireT = 2.6f / bmul();
        if (canShoot(e)) { float bias = player.x < e.x ? -0.35f : 0.35f; for (int k = -1; k <= 1; k++) eshot(e.x, e.y - 12, -U::PI / 2 + k * 0.3f + bias, 330, EO().Gr(300)); A::sfx("eshot"); }
      }
    };
  }
  {
    auto& d = def("sub", 150, 62, 22, 1500, "sub");
    d.drop = 1;
    d.init = [](Enemy& e) { e.tx = U::rand(W * 0.68f, W * 0.8f); e.baseY = e.y; e.fireT = 1.6f; e.cool = 2.6f; e.leaveT = 10; };
    d.update = [](Enemy& e, float dt) {
      if (e.t < e.leaveT) e.x += (e.tx - e.x) * std::min(1.f, dt * 1.2f); else e.x -= 100 * dt;
      e.y = safeY(e.baseY + std::sin(e.t * 0.9f) * 40, 40, e.x);
      e.fireT -= dt;
      if (e.fireT <= 0) { e.fireT = 1.8f / bmul(); if (canShoot(e)) { float a = aim(e); for (int k = -2; k <= 2; k++) eshot(e.x - 56, e.y + 4, a + k * 0.13f, 240 * bmul()); A::sfx("eshot2"); } }
      e.cool -= dt;
      if (e.cool <= 0) { e.cool = 3; if (canShoot(e)) spawn("torp", SO(e.x - 40, e.y + 16)); }
      if (U::chance(0.3f)) Fx::bubbles(e.x + 70, e.y, 1, 6);
    };
  }
  {
    auto& d = def("torp", 3, 15, 6, 50, "torp");
    d.noScale = true;
    d.init = [](Enemy& e) { e.vx = -120; e.vy = 0; e.home = 1.6f; };
    d.update = [](Enemy& e, float dt) {
      float cur = std::atan2(e.vy, e.vx);
      if (e.home > 0 && !player.dead) { e.home -= dt; cur += U::clamp(U::angDiff(aim(e), cur), -2.5f * dt, 2.5f * dt); }
      float ns = std::min(380.f, std::hypot(e.vx, e.vy) + 260 * dt);
      e.vx = std::cos(cur) * ns; e.vy = std::sin(cur) * ns;
      e.x += e.vx * dt; e.y += e.vy * dt;
      e.ang = cur - U::PI;
      if (U::chance(0.7f)) Fx::bubbles(e.x - std::cos(cur) * 16, e.y - std::sin(cur) * 16, 1, 2);
      if (e.y > floorAt(e.x) || e.y < ceilAt(e.x)) killEnemy(e, false);
    };
  }
  {
    auto& d = def("squid", 16, 18, 15, 250, "squid");
    d.init = [](Enemy& e) { e.x = -40; e.vx = 380; e.vy = 0; e.turn = false; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y += e.vy * dt;
      if (!e.turn && e.x > W * 0.45f) {
        e.turn = true; e.vy = (e.y < H / 2 ? 1 : -1) * 260.f; e.vx = 120;
        if (canShoot(e)) { eshot(e.x, e.y, aim(e), 280 * bmul()); A::sfx("eshot"); }
      }
      e.ang = std::atan2(e.vy, e.vx);
    };
  }
  {
    auto& d = def("orb", 10, 14, 14, 120, "orb");
    d.init = [](Enemy& e) { e.x0 = W + 40; e.vx = -210; e.baseY = e.y; e.amp = std::min(130.f, (floorAt(W) - std::max(0.f, ceilAt(W))) / 2 - 60); };
    d.update = [](Enemy& e, float) {
      if (e.t < 0) { e.hidden = true; return; }
      e.hidden = false;
      e.x = e.x0 + e.vx * e.t; e.y = e.baseY + std::sin(e.t * 2.4f) * e.amp;
    };
  }
  {
    auto& d = def("eel", 18, 16, 12, 150, "eel");
    d.init = [](Enemy& e) {
      e.x0 = W + 40; e.vx = -260; e.baseY = e.y; e.amp = std::min(100.f, (floorAt(W) - std::max(0.f, ceilAt(W))) / 2 - 60); e.fireT = 1.2f;
      if (e.idx == 0) { e.spr = "eelhead"; e.rx = 22; e.ry = 14; }
    };
    d.update = [](Enemy& e, float dt) {
      if (e.t < 0) { e.hidden = true; return; }
      e.hidden = false;
      float ph = e.t * 3.1f;
      e.x = e.x0 + e.vx * e.t; e.y = e.baseY + std::sin(ph) * e.amp;
      e.ang = -std::atan2(std::cos(ph) * e.amp * 3.1f, -e.vx);
      if (e.idx == 0) { e.fireT -= dt; if (e.fireT <= 0) { e.fireT = 1.5f; if (canShoot(e)) { eshot(e.x - 20, e.y, aim(e), 260 * bmul()); A::sfx("eshot"); } } }
    };
  }
  {
    auto& d = def("carrier", 45, 32, 17, 500, "carrier");
    d.drop = 2;
    d.init = [](Enemy& e) { e.vx = -95; e.baseY = e.y; };
    d.update = [](Enemy& e, float dt) { e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.5f) * 25; e.ang = std::sin(e.t * 1.5f) * 0.08f; };
  }
  {
    auto& d = def("urchin", 45, 20, 20, 450, "urchin");
    d.init = [](Enemy& e) { e.vx = -150; e.vy = (U::random() < 0.5f ? -1 : 1) * 230.f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y += e.vy * dt; e.ang += dt * 3;
      float top = std::max(26.f, ceilAt(e.x)) + 22, bot = std::min(H - 26, floorAt(e.x)) - 22;
      if (e.y < top) { e.y = top; e.vy = std::fabs(e.vy); A::sfx("bounce"); }
      if (e.y > bot) { e.y = bot; e.vy = -std::fabs(e.vy); A::sfx("bounce"); }
    };
    d.onDeath = [](Enemy& e) { if (phase != BOSSDEATH) ring(e.x, e.y, 8, 200 * bmul(), 0.2f); };
  }
  {
    // a vent in the floor that erupts: harmless to shoot at, deadly to fly over while it erupts
    auto& d = def("geyser", 1, 20, 20, 0);
    d.hazard = true; d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 40; e.y = floorAt(e.x); e.cycle = U::rand(0, 1.5f); e.state = 0; };
    d.update = [](Enemy& e, float dt) {
      e.x -= scroll * dt; e.y = floorAt(e.x);
      float c = std::fmod(e.t + e.cycle, 3.4f);
      int prev = e.state;
      e.state = c < 1.2f ? 0 : c < 2.1f ? 1 : 2;
      if (e.state == 1 && U::chance(0.5f)) Fx::glow(e.x + U::rand(-10, 10), e.y - 4, 6, 12, Rgb(255, 120, 40), 0.4f, false, 1, 0, -60);
      if (e.state == 2) {
        if (prev != 2 && e.x < W) A::sfx("erupt");
        static const std::vector<Rgb> C = {Rgb(255, 200, 90), Rgb(255, 130, 40), Rgb(255, 80, 20)};
        for (int i = 0; i < 3; i++) Fx::glow(e.x + U::rand(-12, 12), e.y - 10, U::rand(10, 22), U::rand(26, 40), U::pick(C), U::rand(0.4f, 0.7f), U::random() < 0.3f, 1, U::rand(-40, 40), -U::rand(450, 650), 1.2f);
        Player& p = player;
        if (!p.dead && std::fabs(p.x - e.x) < 30 && p.y > e.y - 300 && p.y < e.y) hurt(30);
      }
    };
    d.draw = [](Canvas& ctx, Enemy& e, bool) {
      Gfx::drawAt(ctx, "vent", e.x, e.y + 8, 0.5f, 1);
      ctx.comp(Comp::Lighter);
      Gfx::glowAt(ctx, Rgb(255, 110, 30), e.x, e.y - 18, e.state == 1 ? 30 + U::random() * 10 : 18, 0.8f);
      ctx.comp(Comp::SourceOver);
    };
  }
  {
    auto& d = def("hivepod", 80, 26, 22, 800, "hivepod");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 50; place(e, 20); e.spawnT = 1; };
    d.update = [](Enemy& e, float dt) {
      e.x -= scroll * dt; place(e, 20);
      e.spawnT -= dt;
      if (e.spawnT <= 0 && e.x < W - 40 && phase == FIGHT) { e.spawnT = 2.2f; spawn("drone", SO(e.x, e.y + (e.flip ? 30 : -30))); }
    };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      ctx.save(); ctx.translate(e.x, e.y); if (e.flip) ctx.scale(1, -1);
      float s = 1 + std::sin(e.t * 4) * 0.05f;
      ctx.scale(s, 1 / s);
      Gfx::draw(ctx, "hivepod", 0, 0, 0, 1, white);
      ctx.restore();
    };
  }
  {
    auto& d = def("drone", 6, 12, 8, 60, "drone");
    d.init = [](Enemy& e) { e.vx = -200; e.vy = 0; };
    d.update = [](Enemy& e, float dt) {
      if (e.t < 6 && !player.dead) { float a = aim(e); e.vx += std::cos(a) * 280 * dt; e.vy += std::sin(a) * 280 * dt; }
      else e.vx -= 300 * dt;
      float sp = std::hypot(e.vx, e.vy), mx = 240;
      if (sp > mx) { e.vx *= mx / sp; e.vy *= mx / sp; }
      e.x += e.vx * dt; e.y += e.vy * dt;
      e.ang = std::atan2(e.vy, e.vx) - U::PI;
    };
  }
  {
    auto& d = def("guard", 70, 17, 17, 600, "guard");
    d.noScale = true;
    d.init = [](Enemy& e) { e.fireT = U::rand(1.5f, 4); };
    d.update = [](Enemy& e, float dt) {
      e.ang += dt * 2;
      e.fireT -= dt;
      if (e.fireT <= 0) { e.fireT = U::rand(2.5f, 4); if (canShoot(e)) { eshot(e.x, e.y, aim(e), 230, EO().K("e_violet")); A::sfx("eshot"); } }
    };
  }
}

/* ---------- attack patterns ---------- */
static void patterns() {
  auto fishRow = [](float y, float ph) { for (int i = 0; i < 6; i++) q(i * 0.28f, [y, ph] { spawn("fish", SO().Y(y).set([ph](Enemy& e) { e.amp = 45; e.ph = ph; })); }); };
  PAT["fishA"] = {4, [fishRow] { fishRow(U::rand(110, 300), 0); }};
  PAT["fishB"] = {4, [fishRow] { fishRow(U::rand(380, 540), U::PI); }};
  PAT["fishAB"] = {4.5f, [] { PAT["fishA"].run(); PAT["fishB"].run(); }};
  PAT["darts"] = {4, [] { for (int i = 0; i < 4 + lvl(); i++) q(i * 0.5f, [] { spawn("dart", SO().Y(U::rand(100, H - 140))); }); }};
  PAT["snake"] = {4.5f, [] { chain("orb", 9, U::rand(240, 460)); }};
  PAT["eels"] = {4.5f, [] { chain("eel", 8, U::rand(240, 460)); }};
  PAT["jellies"] = {4.5f, [] { for (int i = 0; i < 2 + (lvl() > 0 ? 1 : 0); i++) q(i * 0.9f, [] { spawn("jelly", SO().Y(U::rand(150, H - 200))); }); }};
  PAT["turrets"] = {5, [] {
    for (int i = 0; i < 3; i++) q(i * 1.3f, [i] { Side s = i % 2 && terr.ceil ? CEIL : FLOOR; spawn("turret", SO().set([s](Enemy& e) { e.side = s; })); });
  }};
  PAT["mines"] = {4, [] { for (int i = 0; i < 7; i++) q(i * 0.38f, [] { spawn("mine", SO().Y(U::rand(110, H - 170))); }); }};
  PAT["carrier"] = {4, [] {
    float y = U::rand(200, 450);
    spawn("carrier", SO().Y(y));
    for (int i = 0; i < 3; i++) q(0.4f + i * 0.3f, [y, i] { spawn("fish", SO().Y(y + (i - 1) * 70).set([](Enemy& e) { e.amp = 25; })); });
  }};
  PAT["crabs"] = {4.5f, [] { for (int i = 0; i < 3; i++) q(i * 1.0f, [] { spawn("crab"); }); }};
  PAT["sub"] = {7, [] {
    spawn("sub", SO().Y(U::rand(220, 440)));
    q(2, [] { for (int i = 0; i < 3; i++) q(i * 0.5f, [] { spawn("dart", SO().Y(U::rand(100, H - 140))); }); });
  }};
  PAT["squids"] = {4, [] { for (int i = 0; i < 4; i++) q(i * 0.6f, [i] { spawn("squid", SO().Y(i % 2 ? safeY(170, 30, 0) : safeY(H - 220, 30, 0))); }); }};
  PAT["urchins"] = {4.5f, [] { for (int i = 0; i < 3; i++) q(i * 1.0f, [] { spawn("urchin", SO().Y(U::rand(200, 450))); }); }};
  PAT["geysers"] = {5, [] { for (int i = 0; i < 3; i++) q(i * 1.4f, [] { spawn("geyser"); }); q(1, [] { PAT["fishA"].run(); }); }};
  PAT["hivepods"] = {6, [] {
    q(0, [] { spawn("hivepod", SO().set([](Enemy& e) { e.side = FLOOR; })); });
    q(1.6f, [] { spawn("hivepod", SO().set([](Enemy& e) { e.side = CEIL; })); });
  }};
  PAT["drones"] = {4, [] { for (int i = 0; i < 8; i++) q(i * 0.25f, [] { spawn("drone", SO(W + 30, U::rand(150, H - 150))); }); }};
}

/* ---------- boss 1: Carcinus, a giant crab that walks along the floor ---------- */
struct Crab : Boss {
  struct Claw { float ext = 0, ty = H / 2, glow = 0; } claw;
  struct Parts { Circ eye; Bounds body; Circ clawA, clawB; };
  Crab() { name = "CARCINUS"; hp = maxHp = 2200; x = W + 280; cx = W - 270; bonus = 20000; }
  Parts parts() {
    return {{x - 116, y - 35, 24}, {x + 10, y - 20, 165, 82}, {x - 215 - claw.ext * 500, U::lerp(y + 22, claw.ty, claw.ext), 36}, {x - 190, y + 76, 28}};
  }
  Bounds bounds() override { return {x, y, 160, 80}; }
  Circ core() override { return parts().eye; }
  Hit test(float px, float py, float r) override {
    Parts P = parts();
    if (circHit(P.eye, px, py, r)) return weak();
    if (ellHit(P.body, px, py, r) || circHit(P.clawA, px, py, r) || circHit(P.clawB, px, py, r)) return armor();
    return Hit();
  }
  bool touch(const Player& p) override { Parts P = parts(); return ellHit(P.body, p.x, p.y, 8) || circHit(P.clawA, p.x, p.y, 8) || circHit(P.clawB, p.x, p.y, 8); }
  void update(float dt) override {
    t += dt;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 1.1f); if (x < cx + 8) entered = true; }
    else x = sway(*this, 0.45f, 70);
    y = std::max(250.f, floorAt(x) - 128 - std::fabs(std::sin(t * 3)) * 6);
    if (dying || !entered) return;
    bool P2 = hp < maxHp * 0.5f;
    if (atk < 0) { cool -= dt; if (cool <= 0) { atk = step++ % (P2 ? 4 : 3); atkT = 0; n = 0; nt = 0; } return; }
    atkT += dt; nt -= dt;
    Parts P = parts();
    if (atk == 0) {
      if (nt <= 0) {
        nt = P2 ? 0.32f : 0.45f; n++;
        for (const Circ& c : {P.clawA, P.clawB}) { float a = std::atan2(player.y - c.y, player.x - c.x); for (int k = -1; k <= 1; k++) eshot(c.x - 20, c.y, a + k * 0.17f, 290); }
        A::sfx("eshot2");
        if (n >= 5) endAtk(*this, 1.2f);
      }
    } else if (atk == 1) {
      if (nt <= 0 && atkT > 0.3f) {
        nt = 0.35f; n++;
        spawn("mine", SO(x - 60, U::rand(110, H - 230)).ns());
        Fx::bubbles(x - 40, y - 40, 10, 30); A::sfx("torpedo");
        if (n >= 4) endAtk(*this, 1.4f);
      }
    } else if (atk == 2) {
      Claw& c = claw;
      if (atkT < 0.8f) { if (n == 0) { n = 1; A::sfx("charge"); } c.ty += (player.y - c.ty) * std::min(1.f, dt * 5); c.glow = atkT / 0.8f; }
      else if (atkT < 1.1f) { float k = 1 - (atkT - 0.8f) / 0.3f; c.ext = 1 - k * k; c.glow = 1; if (n == 1) { n = 2; A::sfx("dart"); } }
      else if (atkT < 1.45f) c.ext = 1;
      else if (atkT < 2.15f) { c.ext = 1 - (atkT - 1.45f) / 0.7f; c.glow = c.ext; }
      else { c.ext = 0; c.glow = 0; endAtk(*this, 1.1f); }
    } else if (atk == 3) {
      if (nt <= 0) {
        nt = 0.5f; n++;
        ring(P.eye.x, P.eye.y, 16, 200, n * 0.2f, EO().K("e_fire"));
        A::sfx("eshot2");
        if (n >= 3) endAtk(*this, 1.2f);
      }
    }
  }
  void legs(Canvas& ctx) {
    for (int side : {1, 0}) {
      for (int i = 0; i < 4; i++) {
        float sp = i - 1.5f, ax = x - 60 + i * 60 + side * 24, ay = y + 36;
        float ph = t * 3 + i * 1.3f + side * U::PI, lift = std::max(0.f, std::cos(ph));
        float fx = ax + sp * 46 + 18 + std::sin(ph) * 22, fly = std::min(H, floorAt(fx)) - lift * 12;
        float kx = ax + sp * 30 + 22 + std::sin(ph) * 8, ky = std::min(y + 72, fly - 46) - lift * 8;
        Gfx::segment(ctx, "crabLegA", ax, ay, kx, ky, 30, 0.1f, 0.9f, flash, side == 1);
        Gfx::segment(ctx, "crabLegB", kx, ky, fx, fly + 6, 26, 0.08f, 1, flash, side == 1);
      }
    }
  }
  // arm from the body to a claw as a chain of arm sprites, so that it does not stretch when the claw shoots out
  void arm(Canvas& ctx, float x1, float y1, float x2, float y2, float thick) {
    float len = std::hypot(x2 - x1, y2 - y1);
    int nn = std::max(1, (int)std::lround(len / 92));
    for (int k = nn - 1; k >= 0; k--) {
      float t0 = (float)k / nn, t1 = (float)(k + 1) / nn;
      Gfx::segment(ctx, "crabArm", x1 + (x2 - x1) * t0, y1 + (y2 - y1) * t0, x1 + (x2 - x1) * t1, y1 + (y2 - y1) * t1, thick, 0.1f, 0.9f, flash);
    }
  }
  void pincer(Canvas& ctx, float px, float py, float s, float open, float glow) {
    Gfx::boss(ctx, "pincer", px, py, 0.55f, 0.5f, s, flash, (open - 0.35f) * 0.4f);
    if (glow > 0) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 90, 40), px - 34 * s, py, 50 * s, glow * 0.8f, true); ctx.comp(Comp::SourceOver); }
  }
  void draw(Canvas& ctx) override {
    Parts P = parts();
    legs(ctx);
    arm(ctx, x - 100, y + 40, P.clawB.x + 34, P.clawB.y, 24);
    arm(ctx, x - 100, y + 10, P.clawA.x + 40, P.clawA.y, 28);
    Gfx::boss(ctx, "bossCrab", x + 10, y - 20, 0.5f, 0.5f, 1, flash);
    pincer(ctx, P.clawA.x, P.clawA.y, 1.0f, 0.25f + 0.35f * std::fabs(std::sin(t * 3)), claw.glow);
    pincer(ctx, P.clawB.x, P.clawB.y, 0.82f, 0.2f + 0.25f * std::fabs(std::sin(t * 2.4f)), 0);
    const Circ& E = P.eye;
    float pa = std::atan2(player.y - E.y, player.x - E.x);
    ctx.fillStyle("#120000"); ctx.beginPath(); ctx.ellipse(E.x + std::cos(pa) * 8, E.y + std::sin(pa) * 8, 5, 10, 0, 0, U::TAU); ctx.fill();
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(255, 120, 40), E.x, E.y, 56, 0.35f + (flash > 0 ? 0.5f : 0));
    for (int i = 0; i < 3; i++) Gfx::glowAt(ctx, Rgb(120, 255, 160), x + 98 + i * 13, y + 42, 10, 0.4f + 0.3f * std::sin(t * 4 + i));
    ctx.comp(Comp::SourceOver);
  }
};

/* ---------- boss 2: the Abyssal Angler – its lure is the weak spot; it opens its jaws and dashes ---------- */
struct Angler : Boss {
  float mouth = 0, mouthT = 0;
  int mode = 0;  // 0 idle, 1 dash, 2 back
  Angler() { name = "ABYSSAL ANGLER"; hp = maxHp = 2700; x = W + 340; cx = W - 250; bonus = 30000; }
  Circ lure() { return {x - 175 + std::sin(t * 1.7f) * 20, y - 150 + std::cos(t * 1.3f) * 14, 24}; }
  Circ core() override { return lure(); }
  Bounds bounds() override { return {x, y, 160, 90}; }
  Hit test(float px, float py, float r) override {
    if (circHit(lure(), px, py, r)) return weak();
    if (ellHit({x + 10, y, 180, 76}, px, py, r)) return armor();
    return Hit();
  }
  bool touch(const Player& p) override { return ellHit({x + 10, y, 172, 70}, p.x, p.y, 8); }
  void update(float dt) override {
    t += dt;
    float top = std::max(60.f, ceilAt(x - 150)) + 200, bot = std::min(H, floorAt(x)) - 110;
    float ty = U::clamp(player.y + 40, top, std::max(top, bot));
    if (mode != 1) y += (ty - y) * std::min(1.f, dt * 0.8f);
    mouth = U::lerp(mouth, mouthT, std::min(1.f, dt * 8));
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 1.0f); if (x < cx + 8) { entered = true; A::sfx("roar"); } return; }
    if (dying) return;
    if (mode == 1) { x -= 950 * dt; if (x < 330) mode = 2; return; }
    if (mode == 2) { x += 330 * dt; mouthT = 0; if (x >= cx) { x = cx; mode = 0; endAtk(*this, 1.0f); } return; }
    bool P2 = hp < maxHp * 0.5f;
    if (atk < 0) { cool -= dt; if (cool <= 0) { atk = step++ % (P2 ? 4 : 3); atkT = 0; n = 0; nt = 0; } return; }
    atkT += dt; nt -= dt;
    if (atk == 0) {
      if (nt <= 0) {
        nt = 0.4f; n++;
        Circ Lr = lure();
        eshot(Lr.x, Lr.y, std::atan2(player.y - Lr.y, player.x - Lr.x) + U::rand(-0.5f, 0.5f), 170, EO().K("e_green").R(8).Home(1.8f));
        A::sfx("eshot");
        if (n >= 5 + (P2 ? 2 : 0)) endAtk(*this, 1.3f);
      }
    } else if (atk == 1) {
      mouthT = 1;
      if (atkT > 0.5f && nt <= 0) {
        nt = 0.55f; n++;
        float mx = x - 150, my = y + 18, a0 = std::atan2(player.y - my, player.x - mx);
        for (int k = 0; k < 13; k++) eshot(mx, my, a0 - 0.75f + (k * 1.5f) / 12, 230);
        A::sfx("eshot2");
        if (n >= 2) { mouthT = 0; endAtk(*this, 1.2f); }
      }
    } else if (atk == 2) {
      mouthT = 1;
      if (n == 0) { n = 1; A::sfx("roar"); }
      Fx::shake = std::max(Fx::shake, 4.f);
      if (atkT > 0.9f) mode = 1;
    } else if (atk == 3) {
      if (nt <= 0) { nt = 0.3f; n++; spawn("dart", SO(W + 40, U::rand(120, H - 160)).ns()); if (n >= 4) endAtk(*this, 1.0f); }
    }
  }
  void draw(Canvas& ctx) override {
    Circ Lr = lure();
    // stalk and lure behind the head
    ctx.strokeStyle("#0c1620"); ctx.lineWidth(9);
    ctx.beginPath(); ctx.moveTo(x - 74, y - 50); ctx.quadraticCurveTo(x - 115, y - 200, Lr.x, Lr.y); ctx.stroke();
    ctx.strokeStyle("#3a5466"); ctx.lineWidth(5); ctx.stroke();
    Gfx::boss(ctx, mouth > 0.45f ? "anglerOpen" : "angler", x + 20, y + 4, 0.5f, 0.5f, 1, flash);
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(255, 240, 140), x - 127, y - 9, 22, mode == 0 ? 0.5f : 1, true);
    Gfx::glowAt(ctx, Rgb(120, 255, 200), Lr.x, Lr.y, 130, 0.35f);
    Gfx::glowAt(ctx, flash > 0 ? Rgb(255, 255, 255) : Rgb(150, 255, 210), Lr.x, Lr.y, 34, 1, true);
    ctx.comp(Comp::SourceOver);
  }
};

/* ---------- boss 3: the Magma Serpent – a long body that winds through the screen, the head is the weak spot ---------- */
struct Serpent : Boss {
  float head = U::PI;
  int segN = 14, sp = 6;
  std::vector<Pt> hist;
  Serpent() { name = "MAGMA SERPENT"; hp = maxHp = 3000; x = W + 120; y = H / 2; bonus = 40000; }
  std::vector<Pt> segs() {
    std::vector<Pt> out;
    for (int i = 0; i < segN; i++) { int k = std::min((int)hist.size() - 1, (i + 1) * sp); out.push_back(k >= 0 ? hist[k] : Pt{x, y}); }
    return out;
  }
  Bounds bounds() override { Pt s = U::pick(segs()); return {s.x, s.y, 30, 30}; }
  Circ core() override { return {x, y, 34}; }
  Hit test(float px, float py, float r) override {
    if (circHit({x, y, 34}, px, py, r)) return weak();
    auto S = segs();
    for (size_t i = 0; i < S.size(); i++) if (circHit({S[i].x, S[i].y, 26 - i * 0.6f}, px, py, r)) return armor();
    return Hit();
  }
  bool touch(const Player& p) override { return test(p.x, p.y, 6).k != 0; }
  void update(float dt) override {
    t += dt;
    bool P2 = hp < maxHp * 0.5f;
    float tx = W * 0.6f + std::cos(t * 0.55f) * W * 0.3f, ty = H * 0.5f + std::sin(t * 1.1f) * H * 0.27f;
    if (t < 3) { tx = W * 0.72f; ty = H / 2; }
    float want = std::atan2(ty - y, tx - x);
    head += U::clamp(U::angDiff(want, head), -2.4f * dt, 2.4f * dt);
    float spd = dying ? 60 : P2 ? 330 : 270;
    x += std::cos(head) * spd * dt; y += std::sin(head) * spd * dt;
    hist.insert(hist.begin(), Pt{x, y});
    if ((int)hist.size() > segN * sp + 4) hist.resize(segN * sp + 4);
    if (U::chance(0.5f)) { Pt s = U::pick(segs()); Fx::glow(s.x + U::rand(-10, 10), s.y + U::rand(-10, 10), 4, 10, Rgb(255, 140, 40), 0.6f, false, 1, 0, -40); }
    if (t > 3) entered = true;
    if (dying || !entered) return;
    if (atk < 0) { cool -= dt; if (cool <= 0) { atk = step++ % (P2 ? 3 : 2); atkT = 0; n = 0; nt = 0; } return; }
    atkT += dt; nt -= dt;
    if (atk == 0) {
      if (nt <= 0) {
        nt = 0.5f; n++;
        float a = std::atan2(player.y - y, player.x - x);
        for (int k = -1; k <= 1; k++) eshot(x, y, a + k * 0.2f, 300, EO().K("e_fire").R(8));
        A::sfx("eshot2");
        if (n >= 3) endAtk(*this, 1.0f);
      }
    } else if (atk == 1) {
      if (nt <= 0) {
        nt = 0.08f;
        Pt s = segs()[n % segN];
        eshot(s.x, s.y, std::atan2(player.y - s.y, player.x - s.x), 210, EO().K("e_fire"));
        A::sfx("eshot");
        if (++n >= segN) endAtk(*this, 1.2f);
      }
    } else if (atk == 2) {
      if (nt <= 0) {
        nt = 0.45f; n++;
        ring(x, y, 18, 190, n * 0.17f, EO().K("e_fire"));
        A::sfx("eshot2");
        if (n >= 3) endAtk(*this, 1.0f);
      }
    }
  }
  void draw(Canvas& ctx) override {
    auto S = segs();
    for (int i = (int)S.size() - 1; i >= 0; i--) {
      Pt s = S[i];
      float r = 28 - i * 0.7f;
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 100, 20), s.x, s.y, r * 1.5f, 0.3f); ctx.comp(Comp::SourceOver);
      Gfx::boss(ctx, "serpSeg", s.x, s.y, 0.5f, 0.55f, (r * 2.3f) / 60, 0);
    }
    bool flip = std::cos(head) < 0;
    ctx.save(); ctx.translate(x, y); ctx.rotate(head); if (flip) ctx.scale(1, -1);
    Gfx::boss(ctx, "serpHead", 0, 0, 0.42f, 0.55f, 1, flash);
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, flash > 0 ? Rgb(255, 255, 255) : Rgb(255, 200, 60), 46, -14, 14, 1, true);
    Gfx::glowAt(ctx, Rgb(255, 120, 30), 56, 6, 50, 0.4f);
    ctx.comp(Comp::SourceOver);
    ctx.restore();
  }
};

/* ---------- boss 4: the Hive Mother – shielded by a ring of guards, a sweeping beam ---------- */
struct Hive : Boss {
  std::vector<EP> guards;
  bool respawned = false;
  struct Beam { float a; bool on; };
  std::optional<Beam> beam;
  Hive() { name = "HIVE MOTHER"; hp = maxHp = 4400; x = W + 280; cx = W - 230; bonus = 60000; }
  Circ core() override { return {x - 46, y, 36}; }
  Bounds bounds() override { return {x + 40, y + 20, 110, 140}; }
  Hit test(float px, float py, float r) override {
    if (circHit(core(), px, py, r)) return weak();
    if (ellHit({x + 45, y + 20, 100, 160}, px, py, r)) return armor();
    return Hit();
  }
  bool touch(const Player& p) override { return ellHit({x + 40, y + 20, 108, 155}, p.x, p.y, 8); }
  void addGuards(int nn) {
    for (int i = 0; i < nn; i++) guards.push_back(spawn("guard", SO(x, y).ns().set([i, nn](Enemy& e) { e.gi = i; e.gn = nn; })));
  }
  void update(float dt) override {
    t += dt;
    y = H / 2 + std::sin(t * 0.7f) * 70;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 1.0f); if (x < cx + 8) { entered = true; addGuards(8); A::sfx("roar"); } }
    guards.erase(std::remove_if(guards.begin(), guards.end(), [](const EP& e) { return !e || e->dead; }), guards.end());
    for (auto& e : guards) {
      float a = t * 0.7f + (e->gi * U::TAU) / e->gn;
      e->x = x - 30 + std::cos(a) * 185; e->y = y + std::sin(a) * 160;
    }
    vulnMul = guards.size() >= 4 ? 0.2f : 1;
    if (dying || !entered) return;
    bool P2 = hp < maxHp * 0.5f;
    if (P2 && !respawned) { respawned = true; addGuards(5); A::sfx("roar"); }
    if (atk < 0) { cool -= dt; if (cool <= 0) { atk = step++ % 4; atkT = 0; n = 0; nt = 0; } return; }
    atkT += dt; nt -= dt;
    Circ c = core();
    if (atk == 0) {
      if (nt <= 0) {
        nt = P2 ? 0.06f : 0.08f;
        float a = atkT * 3.2f;
        eshot(c.x, c.y, a, 210, EO().K("e_violet")); eshot(c.x, c.y, a + U::PI, 210, EO().K("e_violet"));
        if (P2) eshot(c.x, c.y, a + U::PI / 2, 210, EO().K("e_violet"));
        A::sfx("eshot");
      }
      if (atkT > 3) endAtk(*this, 1.2f);
    } else if (atk == 1) {
      if (nt <= 0) { nt = 0.3f; n++; spawn("drone", SO(c.x - 30, c.y + U::rand(-30, 30)).ns()); if (n >= 5) endAtk(*this, 1.0f); }
    } else if (atk == 2) {
      if (!beam) { beam = Beam{std::atan2(player.y - c.y, player.x - c.x), false}; A::sfx("charge"); }
      Beam& bm = *beam;
      if (atkT > 1.0f && !bm.on) { bm.on = true; A::sfx("beam"); Fx::shake = 10; }
      if (bm.on) {
        bm.a += U::clamp(U::angDiff(std::atan2(player.y - c.y, player.x - c.x), bm.a), -0.5f * dt, 0.5f * dt);
        Player& p = player;
        float dx = p.x - c.x, dy = p.y - c.y, along = dx * std::cos(bm.a) + dy * std::sin(bm.a), perp = std::fabs(-dx * std::sin(bm.a) + dy * std::cos(bm.a));
        if (along > 0 && perp < 20) hurt(30);
        if (U::chance(0.6f)) { float d = U::rand(60, 1200); Fx::glow(c.x + std::cos(bm.a) * d, c.y + std::sin(bm.a) * d, 8, 20, Rgb(255, 120, 255), 0.3f); }
      }
      if (atkT > (P2 ? 3.0f : 2.4f)) { beam.reset(); endAtk(*this, 1.2f); }
    } else if (atk == 3) {
      if (nt <= 0) { nt = 0.45f; n++; ring(c.x, c.y, 18, 200, n * 0.17f, EO().K("e_violet")); A::sfx("eshot2"); if (n >= 3) endAtk(*this, 1.0f); }
    }
  }
  void draw(Canvas& ctx) override {
    Circ c = core();
    ctx.lineCap(BL_STROKE_CAP_ROUND);
    for (int i = 0; i < 5; i++) {
      float a0 = -0.9f + i * 0.45f;
      ctx.beginPath(); ctx.moveTo(x + 120, y + 20 + std::sin(a0) * 100);
      for (int k = 1; k <= 6; k++) ctx.lineTo(x + 120 + k * 30, y + 20 + std::sin(a0) * (100 + k * 30) + std::sin(t * 2 + i + k * 0.8f) * k * 7);
      ctx.strokeStyle("#2a0830"); ctx.lineWidth(18 - i); ctx.stroke();
      ctx.strokeStyle("#b0408a"); ctx.lineWidth(10 - i); ctx.stroke();
    }
    ctx.lineCap(BL_STROKE_CAP_BUTT);
    Gfx::boss(ctx, "bossHive", c.x, c.y, 0.1f, 0.43f, 1, flash);
    drawEye(ctx, *this, c, "#fff0c0", "#ff60c0", "#40002a", Rgb(255, 90, 220), Rgb(150, 220, 255));
    if (beam) {
      Beam& bm = *beam;
      float ex = c.x + std::cos(bm.a) * 1600, ey = c.y + std::sin(bm.a) * 1600;
      ctx.comp(Comp::Lighter);
      if (bm.on) {
        const std::pair<float, const char*> L3[3] = {{44, "rgba(255,60,200,0.25)"}, {20, "rgba(255,150,240,0.6)"}, {7, "rgba(255,255,255,0.95)"}};
        for (auto& [w, col] : L3) {
          ctx.strokeStyle(col); ctx.lineWidth(w * (0.9f + U::random() * 0.2f));
          ctx.beginPath(); ctx.moveTo(c.x, c.y); ctx.lineTo(ex, ey); ctx.stroke();
        }
        Gfx::glowAt(ctx, Rgb(255, 180, 255), c.x, c.y, 80, 0.9f, true);
      } else {
        ctx.strokeStyle(rgba(255, 120, 220, 0.3f + 0.3f * std::sin(t * 30))); ctx.lineWidth(2);
        ctx.lineDash({12, 10}); ctx.beginPath(); ctx.moveTo(c.x, c.y); ctx.lineTo(ex, ey); ctx.stroke(); ctx.lineDash({});
        Gfx::glowAt(ctx, Rgb(255, 120, 220), c.x, c.y, 30 + atkT * 50, 0.7f, true);
      }
      ctx.comp(Comp::SourceOver);
    }
  }
};

void initSea() {
  defineEnemies();
  patterns();
  BOSSES["crab"] = [] { return std::make_unique<Crab>(); };
  BOSSES["angler"] = [] { return std::make_unique<Angler>(); };
  BOSSES["serpent"] = [] { return std::make_unique<Serpent>(); };
  BOSSES["hive"] = [] { return std::make_unique<Hive>(); };
  auto lv = [](const char* name, const char* song, const char* theme, float scroll, int seed, const char* boss, Shape fl, Shape ce, bool hasCeil, std::vector<std::string> seq) {
    Level L;
    L.name = name; L.song = song; L.theme = theme; L.scroll = scroll; L.seed = seed; L.boss = boss; L.floor = fl; L.ceil = ce; L.hasCeil = hasCeil; L.seq = std::move(seq);
    LEVELS.push_back(L);
  };
  lv("Coral Shelf", "level1", "coral", 70, 11, "crab", {640, 90, 420}, {}, false,
     {"fishA", "fishB", "darts", "snake", "jellies", "fishAB", "turrets", "carrier", "mines", "snake", "crabs", "sub", "squids",
      "fishA", "darts", "urchins", "snake", "jellies", "turrets", "carrier", "mines", "fishAB", "sub", "crabs", "darts", "snake"});
  lv("Wreck Graveyard", "level2", "wreck", 75, 23, "angler", {625, 110, 380}, {75, 90, 300}, true,
     {"fishAB", "eels", "darts", "mines", "turrets", "jellies", "sub", "squids", "carrier", "urchins", "eels", "crabs", "mines",
      "fishAB", "turrets", "sub", "darts", "snake", "jellies", "carrier", "squids", "eels", "sub", "mines", "urchins", "fishAB"});
  lv("Magma Vents", "level3", "lava", 80, 37, "serpent", {615, 120, 300}, {105, 110, 260}, true,
     {"darts", "geysers", "fishAB", "eels", "turrets", "urchins", "geysers", "sub", "squids", "carrier", "mines", "geysers", "eels",
      "crabs", "turrets", "sub", "darts", "geysers", "urchins", "snake", "carrier", "sub", "squids", "geysers", "eels", "fishAB"});
  lv("The Hive", "level4", "hive", 85, 53, "hive", {615, 110, 280}, {100, 110, 280}, true,
     {"drones", "hivepods", "fishAB", "eels", "darts", "jellies", "hivepods", "sub", "drones", "carrier", "urchins", "squids", "hivepods",
      "eels", "mines", "sub", "drones", "turrets", "snake", "carrier", "hivepods", "squids", "sub", "eels", "drones", "urchins"});
}
}  // namespace G
