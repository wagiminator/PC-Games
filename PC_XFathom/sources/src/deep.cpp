// X-FATHOM (native): the deep zone – stages 5 to 8 with enemies from every side, fixed obstacles, warning arrows,
// laser lines and four bosses: the Iron Leviathan, the Prism Colossus, the Cryo Kraken and the Omega Heart
// (deep.js and the obstacle and arrow drawing of deepgfx.js).
#include "audio.h"
#include "world.h"

namespace A = Audio;

namespace G {
/* ---------- helpers ---------- */
static int deep() { return std::max(0, run.level - 4); }
static float spf() { return 1 + 0.06f * deep(); }  // bullet and flight speed
static float DMG() { return 32.f + 3 * deep(); }   // ordinary shots (the first zone does 20)
static float HEAVY() { return 42.f + 3 * deep(); } // plasma
static bool cs(const Enemy& e) { return canShoot(e) && e.y > 12 && e.y < H - 12; }
static EO boltO() { return EO().K("e_bolt").Rot().R(6).D(DMG()); }
static EO plasmaO() { return EO().K("e_plasma").R(9).D(HEAVY()); }
static EO shardO() { return EO().K("e_shard").Rot().R(6).D(DMG()); }
static void bolt(float x, float y, float a, float s, EO o = boltO()) { eshot(x, y, a, s * spf(), o); }
static void plasma(float x, float y, float a, float s, EO o = plasmaO()) { eshot(x, y, a, s * spf(), o); }
static void shard(float x, float y, float a, float s, EO o = shardO()) { eshot(x, y, a, s * spf(), o); }
using ShotFn = void (*)(float, float, float, float, EO);
static void fan(ShotFn fn, float x, float y, float a, int nn, float spread, float s, EO o) {
  for (int i = 0; i < nn; i++) fn(x, y, a - spread / 2 + (nn > 1 ? (spread * i) / (nn - 1) : spread / 2), s, o);
}
static std::string OBST() {
  static const std::map<std::string, std::string> M = {{"foundry", "girder"}, {"crystal", "crystal"}, {"ice", "ice"}, {"core", "pylon"}};
  auto it = M.find(L->theme);
  return it == M.end() ? "girder" : it->second;
}
static void flipDraw(Canvas& ctx, Enemy& e, bool white, const std::string& spr) {
  ctx.save(); ctx.translate(e.x, e.y); if (e.face > 0) ctx.scale(-1, 1); ctx.rotate(e.ang);
  Gfx::draw(ctx, spr, 0, 0, 0, 1, white); ctx.restore();
}
static void engine(Canvas& ctx, float x, float y, Rgb rgb, float r) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, rgb, x, y, r, 0.8f, true); ctx.comp(Comp::SourceOver); }

/* ---------- enemies ---------- */
static void defineEnemies() {
  {
    // fast interceptor that comes from behind, brakes, fires and dashes back out
    auto& d = def("raptor", 22, 28, 11, 450, "raptor");
    d.free = true; d.touch = 40;
    d.init = [](Enemy& e) { e.face = 1; e.vx = 620 * spf(); e.tx = U::rand(W * 0.6f, W * 0.8f); e.state = 0; e.ct = 0; };
    d.update = [](Enemy& e, float dt) {
      e.ct += dt;
      if (e.state == 0) {
        e.x += e.vx * dt;
        if (!player.dead) e.y += (player.y - e.y) * std::min(1.f, dt * 0.8f);
        if (e.x > e.tx) { e.state = 1; e.ct = 0; }
      } else if (e.state == 1) {
        e.vx *= std::pow(0.02f, dt); e.x += e.vx * dt;
        if (e.ct > 0.25f && !e.shot) { e.shot = true; if (cs(e)) { fan(bolt, e.x - 20, e.y, aim(e), 3, 0.24f, 430, boltO()); A::sfx("eshot2"); } }
        if (e.ct > 0.7f) { e.state = 2; e.face = -1; e.vx = 0; }
      } else { e.vx = std::max(-600 * spf(), e.vx - 1400 * dt); e.x += e.vx * dt; }
      if (U::chance(0.5f)) Fx::glow(e.x - e.face * 30, e.y, 3, 9, Rgb(255, 90, 40), 0.5f);
    };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { flipDraw(ctx, e, white, "raptor"); engine(ctx, e.x - e.face * 31, e.y, Rgb(255, 90, 40), 10); };
  }
  {
    // drops in from above or below, fires a fan and banks away to the left
    auto& d = def("diver", 26, 21, 16, 450, "diver");
    d.free = true; d.touch = 40;
    d.init = [](Enemy& e) {
      e.dir = e.y < H / 2 ? 1.f : -1.f; e.vy = e.dir * 540 * spf(); e.vx = 0; e.state = 0;
      e.ty = U::clamp(player.y + U::rand(-50, 50), 90, H - 90); e.fireT = 0; e.ang = e.dir * -U::PI / 2;
    };
    d.update = [](Enemy& e, float dt) {
      if (e.state == 0) {
        e.y += e.vy * dt;
        if ((e.dir > 0 && e.y >= e.ty) || (e.dir < 0 && e.y <= e.ty)) { e.state = 1; if (cs(e)) { fan(bolt, e.x - 16, e.y, aim(e), 5, 0.7f, 380, boltO()); A::sfx("eshot2"); } e.fireT = 0.9f; }
      } else {
        e.vy *= std::pow(0.05f, dt); e.vx = std::max(-440 * spf(), e.vx - 900 * dt);
        e.x += e.vx * dt; e.y += e.vy * dt;
        e.fireT -= dt;
        if (e.fireT <= 0 && !e.shot2) { e.shot2 = true; if (cs(e)) { fan(bolt, e.x - 16, e.y, aim(e), 3, 0.3f, 420, boltO()); A::sfx("eshot"); } }
      }
      float want = std::atan2(e.vy, e.vx) - U::PI;
      e.ang += U::angDiff(want, e.ang) * std::min(1.f, dt * 8);
    };
  }
  {
    // needle ship in a fast weaving chain
    auto& d = def("lancer", 16, 26, 8, 300, "lancer");
    d.init = [](Enemy& e) { e.x0 = W + 40; e.vx = -470 * spf(); e.baseY = e.y; e.amp = std::min(80.f, (floorAt(W) - std::max(0.f, ceilAt(W))) / 2 - 70); e.fireT = 0.5f + e.idx * 0.12f; };
    d.update = [](Enemy& e, float dt) {
      if (e.t < 0) { e.hidden = true; return; }
      e.hidden = false;
      float ph = e.t * 4 + e.idx * 0.5f;
      e.x = e.x0 + e.vx * e.t; e.y = e.baseY + std::sin(ph) * e.amp;
      e.ang = -std::atan2(std::cos(ph) * e.amp * 4, -e.vx) * 0.7f;
      e.fireT -= dt;
      if (e.fireT <= 0) { e.fireT = 1.2f; if (e.idx % 2 == 0 && cs(e)) { bolt(e.x - 24, e.y, aim(e), 440); A::sfx("eshot"); } }
    };
  }
  {
    // heavy gunship: plasma fans, bolt bursts and seeker launches
    auto& d = def("warden", 240, 64, 28, 3000, "warden");
    d.drop = 1; d.touch = 50;
    d.init = [](Enemy& e) { e.tx = U::rand(W * 0.7f, W * 0.78f); e.baseY = e.y; e.fireT = 1.2f; e.mode = 0; e.leaveT = 12; };
    d.update = [](Enemy& e, float dt) {
      if (e.t < e.leaveT) e.x += (e.tx - e.x) * std::min(1.f, dt * 1.4f); else e.x -= 150 * dt;
      e.y = safeY(e.baseY + std::sin(e.t * 0.8f) * 60, 50, e.x);
      e.fireT -= dt;
      if (e.fireT <= 0 && cs(e)) {
        e.fireT = 1.5f;
        int m = e.mode++ % 3;
        if (m == 0) { fan(plasma, e.x - 68, e.y, aim(e), 7, 1.0f, 250, plasmaO()); A::sfx("eshot2"); }
        else if (m == 1) {
          Enemy* ep = &e;
          for (int i = 0; i < 5; i++) {
            EP keep;
            for (auto& x : enemies) if (x.get() == ep) keep = x;
            q(i * 0.08f, [keep] { if (keep && !keep->dead) { bolt(keep->x - 68, keep->y - 11, aim(*keep), 480); bolt(keep->x - 68, keep->y + 11, aim(*keep), 480); A::sfx("eshot"); } });
          }
        } else {
          spawn("seeker", SO(e.x + 40, e.y - 30).ns().set([](Enemy& s) { s.vx = -60; s.vy = -260; }));
          spawn("seeker", SO(e.x + 40, e.y + 30).ns().set([](Enemy& s) { s.vx = -60; s.vy = 260; }));
          A::sfx("torpedo");
        }
      }
      if (U::chance(0.4f)) Fx::glow(e.x + 70, e.y + U::rand(-10, 10), 4, 12, Rgb(255, 140, 60), 0.4f);
    };
  }
  {
    // homing spike mine; bursts into a ring if it is not shot down in time
    auto& d = def("seeker", 12, 13, 13, 250, "seeker");
    d.free = true; d.fragile = true; d.touch = 38;
    d.init = [](Enemy& e) { e.life = 6.5f; };
    d.update = [](Enemy& e, float dt) {
      if (!player.dead) { float a = aim(e); e.vx += std::cos(a) * 420 * dt; e.vy += std::sin(a) * 420 * dt; }
      float s = std::hypot(e.vx, e.vy), mx = 240 * spf();
      if (s > mx) { e.vx *= mx / s; e.vy *= mx / s; }
      e.x += e.vx * dt; e.y += e.vy * dt; e.ang += dt * 5;
      if (e.t > e.life) { e.timeout = true; killEnemy(e, false); }
    };
    d.onDeath = [](Enemy& e) { if (e.timeout && phase != BOSSDEATH) { ring(e.x, e.y, 10, 230 * spf(), e.ang, boltO()); A::sfx("eshot2"); } };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      Gfx::draw(ctx, "seeker", e.x, e.y, e.ang, 1, white);
      if (e.t > e.life - 1.5f && (int)std::floor(e.t * 12) % 2) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 40, 60), e.x, e.y, 28, 0.9f, true); ctx.comp(Comp::SourceOver); }
    };
  }
  {
    // saw disc that rolls along the floor or ceiling, from the right or from behind
    auto& d = def("blade", 50, 20, 20, 400, "blade");
    d.free = true; d.touch = 45;
    d.init = [](Enemy& e) {
      if (e.dir == 0) e.dir = -1;
      e.x = e.dir < 0 ? W + 40 : -40;
      e.side = e.side == CEIL && terr.ceil ? CEIL : FLOOR;
      e.spd = (e.dir < 0 ? 330 : 380) * spf(); e.vy = 0; e.air = false; e.hopT = U::rand(0.8f, 2);
      e.y = e.side == FLOOR ? floorAt(e.x) - 21 : ceilAt(e.x) + 21;
    };
    d.update = [](Enemy& e, float dt) {
      e.x += e.dir * e.spd * dt; e.ang += e.dir * (e.spd / 21) * dt;
      if (e.side == FLOOR) {
        float fy = floorAt(e.x) - 21;
        if (e.air) { e.vy += 1100 * dt; e.y += e.vy * dt; if (e.y >= fy) { e.y = fy; e.air = false; } }
        else { e.y = fy; e.hopT -= dt; if (e.hopT <= 0) { e.hopT = U::rand(1.2f, 2.4f); e.air = true; e.vy = -U::rand(380, 520); } }
      } else e.y = ceilAt(e.x) + 21;
      if (!e.air && U::random() < 0.6f && e.x > 0 && e.x < W) Fx::hitSpark(e.x - e.dir * 6, e.y + (e.side == FLOOR ? 20 : -20), Rgb(255, 210, 120), 1);
    };
  }
  {
    // anchored lance emitter: charges up and fires three fast lances
    auto& d = def("sentinel", 70, 22, 16, 800);
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 40; place(e, 14); e.fireT = 1.6f; e.ang = e.flip ? U::PI / 2 : -U::PI / 2; e.burst = 0; };
    d.update = [](Enemy& e, float dt) {
      e.x -= scroll * dt; place(e, 14);
      float a = aim(e);
      if (!e.flip && a > 0) a = a < U::PI / 2 ? -0.05f : -U::PI + 0.05f;
      if (e.flip && a < 0) a = a > -U::PI / 2 ? 0.05f : U::PI - 0.05f;
      if (e.burst <= 0) e.ang += U::angDiff(a, e.ang) * std::min(1.f, dt * 5);
      e.fireT -= dt;
      if (e.fireT <= 0) {
        if (e.burst <= 0) { e.burst = 3; e.bt = 0; }
        e.bt -= dt;
        if (e.bt <= 0) {
          e.bt = 0.12f; e.burst--;
          if (cs(e)) { bolt(e.x + std::cos(e.ang) * 26, e.y + std::sin(e.ang) * 26, e.ang, 640, boltO().R(7).D(DMG() + 4)); A::sfx("eshot2"); }
          if (e.burst <= 0) e.fireT = 2.3f;
        }
      }
    };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      float charge = e.fireT < 0.7f ? 1 - e.fireT / 0.7f : 0;
      ctx.save(); ctx.translate(e.x, e.y); ctx.rotate(e.ang);
      ctx.fillStyle(white ? "#fff" : "#2a2e36"); ctx.fillRect(0, -6, 32, 12);
      ctx.fillStyle(white ? "#fff" : "#8a929c"); ctx.fillRect(4, -7, 4, 14); ctx.fillRect(24, -7, 8, 14);
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 80, 60), 32, 0, 10 + charge * 24, 0.4f + charge * 0.6f, true); ctx.comp(Comp::SourceOver);
      ctx.restore();
      ctx.save(); ctx.translate(e.x, e.y); if (e.flip) ctx.scale(1, -1);
      ctx.fillStyle(linear(0, -22, 0, 12).stop(0, white ? "#fff" : "#c0c6ce").stop(0.5, white ? "#fff" : "#5a2028").stop(1, "#14060a"));
      ctx.beginPath(); ctx.moveTo(-26, 14); ctx.lineTo(-20, -6); ctx.quadraticCurveTo(0, -24, 20, -6); ctx.lineTo(26, 14); ctx.closePath(); ctx.fill();
      ctx.strokeStyle("rgba(255,80,60,0.6)"); ctx.lineWidth(1.5); ctx.stroke();
      ctx.restore();
    };
  }
  {
    // small fast drones in packs from any edge
    auto& d = def("swarm", 8, 12, 8, 150, "swarm");
    d.free = true; d.touch = 30;
    d.init = [](Enemy& e) { e.fireAt = U::rand(0.6f, 1.2f); };
    d.update = [](Enemy& e, float dt) {
      if (e.t < 1.5f && !player.dead) { float a = aim(e); e.vx += std::cos(a) * 520 * dt; e.vy += std::sin(a) * 520 * dt; }
      float s = std::hypot(e.vx, e.vy), mx = 340 * spf();
      if (s > mx) { e.vx *= mx / s; e.vy *= mx / s; }
      e.x += e.vx * dt; e.y += e.vy * dt;
      e.ang = std::atan2(e.vy, e.vx) - U::PI;
      if (!e.shot && e.t > e.fireAt) { e.shot = true; if (cs(e)) { bolt(e.x, e.y, aim(e), 400); A::sfx("eshot"); } }
    };
  }
  {
    // armoured freighter carrying an item
    auto& d = def("freighter", 90, 44, 20, 1200, "freighter");
    d.drop = 2;
    d.init = [](Enemy& e) { e.vx = -100; e.baseY = e.y; e.fireT = 1.5f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.3f) * 22;
      e.fireT -= dt;
      if (e.fireT <= 0) { e.fireT = 2.2f; if (cs(e)) { ring(e.x, e.y, 10, 170 * spf(), e.t, EO().K("e_plasma").R(8).D(HEAVY())); A::sfx("eshot2"); } }
    };
  }
  {
    // the Prism Colossus' orbiting crystals
    auto& d = def("prism", 160, 18, 26, 1500);
    d.noScale = true; d.free = true;
    d.init = [](Enemy& e) { e.fireT = 99; };
    d.update = [](Enemy& e, float) { e.ang = std::sin(e.t * 2) * 0.3f; };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      ctx.save(); ctx.translate(e.x, e.y); ctx.rotate(e.ang);
      ctx.beginPath(); ctx.moveTo(0, -30); ctx.lineTo(18, -6); ctx.lineTo(10, 28); ctx.lineTo(-10, 28); ctx.lineTo(-18, -6); ctx.closePath();
      ctx.fillStyle(linear(-18, 0, 18, 0).stop(0, white ? "#fff" : "#1a6a90").stop(0.45, "#e8ffff").stop(0.55, white ? "#fff" : "#40b0e0").stop(1, white ? "#fff" : "#103a60"));
      ctx.fill(); ctx.strokeStyle("rgba(220,255,255,0.9)"); ctx.lineWidth(1.5); ctx.stroke();
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(120, 240, 255), 0, 0, 40, 0.4f + 0.2f * std::sin(e.t * 5)); ctx.comp(Comp::SourceOver);
      ctx.restore();
    };
  }
  {
    // the Omega Heart's shield generators
    auto& d = def("gen", 300, 28, 28, 3000);
    d.noScale = true; d.free = true; d.touch = 45;
    d.init = [](Enemy& e) { e.fireT = 1.5f + e.gi * 0.6f; };
    d.update = [](Enemy& e, float dt) {
      e.ang += dt * 1.5f;
      e.fireT -= dt;
      if (e.fireT <= 0) { e.fireT = 2.6f; if (cs(e)) { bolt(e.x, e.y, aim(e), 380); A::sfx("eshot"); } }
    };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      ctx.save(); ctx.translate(e.x, e.y);
      ctx.fillStyle(white ? "#fff" : "#2a1016");
      ctx.beginPath();
      for (int i = 0; i < 8; i++) { float a = e.ang + (i * U::TAU) / 8, r = i % 2 ? 22.f : 30.f; if (i) ctx.lineTo(std::cos(a) * r, std::sin(a) * r); else ctx.moveTo(std::cos(a) * r, std::sin(a) * r); }
      ctx.closePath(); ctx.fill();
      ctx.strokeStyle("rgba(255,80,110,0.7)"); ctx.lineWidth(2); ctx.stroke();
      ctx.fillStyle(radial(-4, -4, 1, 0, 0, 16).stop(0, "#fff").stop(0.4, white ? "#fff" : "#ff3a6a").stop(1, "#3a0010"));
      ctx.beginPath(); ctx.arc(0, 0, 15, 0, U::TAU); ctx.fill();
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 40, 90), 0, 0, 46, 0.45f + 0.25f * std::sin(e.t * 6)); ctx.comp(Comp::SourceOver);
      ctx.restore();
    };
  }
}

/* ---------- attack patterns (with arrows for enemies from the side, top and bottom) ---------- */
using SetFn = std::function<void(Enemy&)>;
static void fromLeft(const std::string& type, float y, float delay, bool ns = false) {
  y = safeY(y, 40, 200);
  q(delay, [y] { edgeWarn(-40, y); });
  q(delay + 0.8f, [type, y, ns] { SO o(-40, y); if (ns) o.ns(); spawn(type, o); });
}
static void fromEdge(const std::string& type, float x, bool top, float delay, SetFn f = nullptr, bool ns = false) {
  float y = top ? -30 : H + 30;
  q(delay, [x, y] { edgeWarn(x, y); });
  q(delay + 0.75f, [type, x, y, f, ns] { SO o(x, y); if (ns) o.ns(); if (f) o.set(f); spawn(type, o); });
}
static void swarmPack(const std::string& edge, float delay) {
  int nn = 5 + std::min(2, deep());
  float x, y, vx, vy;
  if (edge == "left") { x = -30; y = U::rand(150, H - 150); vx = 260; vy = 0; }
  else if (edge == "top") { x = U::rand(W * 0.35f, W * 0.8f); y = -30; vx = -60; vy = 260; }
  else if (edge == "bottom") { x = U::rand(W * 0.35f, W * 0.8f); y = H + 30; vx = -60; vy = -260; }
  else { x = W + 30; y = U::rand(150, H - 150); vx = -300; vy = 0; }
  q(delay, [x, y] { edgeWarn(x, y); });
  for (int i = 0; i < nn; i++)
    q(delay + 0.75f + i * 0.12f, [x, y, vx, vy] { spawn("swarm", SO(x + U::rand(-20, 20), y + U::rand(-20, 20)).set([vx, vy](Enemy& e) { e.vx = vx; e.vy = vy; })); });
}
static std::pair<float, float> passage(float off = 40) {
  float x = camX + W + off, fl = terr.floor(x), cl = terr.ceil ? std::max(0.f, terr.ceil(x)) : 0;
  return {cl, fl};
}
static SetFn vel(float vx, float vy) { return [vx, vy](Enemy& e) { e.vx = vx; e.vy = vy; }; }
static ObstOpt ob(const std::string& from, float w) { ObstOpt o; o.kind = OBST(); o.from = from; o.w = w; return o; }

static void patterns() {
  PAT["raptors"] = {4, [] { int nn = 3 + std::min(2, deep()); for (int i = 0; i < nn; i++) fromLeft("raptor", U::rand(110, H - 130), i * 0.65f); }};
  PAT["divers"] = {4, [] { int nn = 4 + std::min(2, deep()); for (int i = 0; i < nn; i++) fromEdge("diver", U::rand(W * 0.45f, W - 120), i % 2 == 0, i * 0.6f); }};
  PAT["lancers"] = {3.5f, [] { chain("lancer", 6, U::rand(200, H - 200)); }};
  PAT["lancers2"] = {4, [] { chain("lancer", 6, U::rand(160, 300)); q(1.2f, [] { chain("lancer", 6, U::rand(H - 300, H - 160)); }); }};
  PAT["warden"] = {8, [] {
    spawn("warden", SO().Y(U::rand(260, H - 260)));
    q(3, [] { fromLeft("raptor", U::rand(120, H - 140), 0); });
    q(4.5f, [] { fromEdge("diver", U::rand(W * 0.4f, W * 0.6f), U::random() < 0.5f, 0); });
  }};
  PAT["seekers"] = {4.5f, [] {
    for (int i = 0; i < 5 + deep(); i++) { bool top = i % 2 == 0; fromEdge("seeker", U::rand(W * 0.3f, W - 100), top, i * 0.45f, vel(-40, top ? 200 : -200)); }
  }};
  PAT["blades"] = {4.5f, [] {
    for (int i = 0; i < 3; i++) q(i * 0.9f, [i] { spawn("blade", SO().set([i](Enemy& e) { e.side = i == 1 ? CEIL : FLOOR; e.dir = -1; })); });
    if (deep() >= 1) { q(1.5f, [] { edgeWarn(-40, H - 80); }); q(2.3f, [] { spawn("blade", SO().set([](Enemy& e) { e.side = FLOOR; e.dir = 1; })); }); }
  }};
  PAT["sentinels"] = {5, [] {
    for (int i = 0; i < 3; i++) q(i * 1.2f, [i] { spawn("sentinel", SO().set([i](Enemy& e) { e.side = i % 2 ? CEIL : FLOOR; })); });
    q(1.5f, [] { swarmPack("right", 0); });
  }};
  PAT["swarmL"] = {3.5f, [] { swarmPack("left", 0); swarmPack("right", 1.2f); }};
  PAT["swarmAll"] = {5, [] { swarmPack("top", 0); swarmPack("bottom", 0.9f); swarmPack("left", 1.8f); if (deep() >= 2) swarmPack("right", 2.6f); }};
  PAT["freighter"] = {5, [] { spawn("freighter", SO().Y(U::rand(220, H - 220))); q(0.8f, [] { chain("lancer", 5, U::rand(160, H - 160)); }); }};
  // fixed obstacles
  PAT["gate"] = {5, [] {
    auto [cl, fl] = passage(64);
    float gap = 220 - deep() * 6, gy = U::rand(cl + 60 + gap / 2, fl - 60 - gap / 2);
    ObstOpt a = ob("floor", 64); a.ytop = gy + gap / 2; a.gap = 0; addObstacle(a);
    ObstOpt b = ob("ceil", 64); b.ybot = gy - gap / 2; b.gap = 0; addObstacle(b);
    q(1.6f, [gy] { fromLeft("raptor", gy, 0); });
    q(2.6f, [] { chain("lancer", 5, U::rand(180, H - 180)); });
  }};
  PAT["pillars"] = {6, [] {
    for (int i = 0; i < 3; i++) q(i * 2.4f, [i] { auto [cl, fl] = passage(56); ObstOpt o = ob(i % 2 ? "ceil" : "floor", 56); o.len = (fl - cl) * 0.5f; o.gap = 200; addObstacle(o); });
    q(1.2f, [] { fromEdge("diver", U::rand(W * 0.5f, W - 140), true, 0); });
    q(3.6f, [] { fromEdge("diver", U::rand(W * 0.5f, W - 140), false, 0); });
  }};
  PAT["beams"] = {6, [] {
    auto [cl, fl] = passage(260);
    float mid = (cl + fl) / 2;
    ObstOpt o = ob("free", 260); o.h = 30; o.y = mid - 90 + U::rand(-30, 30); o.gap = 160; addObstacle(o);
    q(2.8f, [] { auto [c2, f2] = passage(260); ObstOpt o2 = ob("free", 220); o2.h = 30; o2.y = (c2 + f2) / 2 + 90; o2.gap = 160; addObstacle(o2); });
    q(1, [] { swarmPack(U::random() < 0.5f ? "top" : "bottom", 0); });
    q(3.2f, [mid] { chain("lancer", 5, mid); });
  }};
  PAT["maze"] = {7, [] {
    auto [cl, fl] = passage(56);
    ObstOpt o = ob("floor", 56); o.len = (fl - cl) * 0.48f; o.gap = 200; addObstacle(o);
    q(2.2f, [] { auto [c2, f2] = passage(200); ObstOpt o2 = ob("free", 200); o2.h = 32; o2.y = (c2 + f2) / 2; o2.gap = 170; addObstacle(o2); });
    q(4.6f, [] { auto [c3, f3] = passage(56); ObstOpt o3 = ob("ceil", 56); o3.len = (f3 - c3) * 0.48f; o3.gap = 200; addObstacle(o3); });
    q(1.4f, [] { fromLeft("raptor", U::rand(140, H - 160), 0); });
    q(3.4f, [] { spawn("sentinel", SO().set([](Enemy& e) { e.side = FLOOR; })); });
    q(5, [] { fromEdge("seeker", W * 0.6f, true, 0, vel(-40, 200)); });
  }};
}

/* ---------- laser lines: a warning, then a short deadly beam ---------- */
struct Line { std::function<Pt()> from; float a, t = 0, warn, on; bool fired = false; };
struct DeepBoss : Boss {
  std::vector<Line> lines;
  void laser(std::function<Pt()> from, float a, float warn = 0.9f, float on = 0.5f) { lines.push_back({std::move(from), a, 0, warn, on}); A::sfx("charge"); }
  void lasersUpdate(float dt) {
    if (dying) { lines.clear(); return; }
    Player& p = player;
    for (auto& l : lines) {
      l.t += dt;
      if (l.t > l.warn && !l.fired) { l.fired = true; A::sfx("beam"); Fx::shake = std::max(Fx::shake, 6.f); }
      if (l.fired && l.t < l.warn + l.on && !p.dead) {
        Pt o = l.from();
        float dx = p.x - o.x, dy = p.y - o.y;
        float along = dx * std::cos(l.a) + dy * std::sin(l.a), perp = std::fabs(-dx * std::sin(l.a) + dy * std::cos(l.a));
        if (along > 0 && perp < 18) hurt(HEAVY());
      }
    }
    lines.erase(std::remove_if(lines.begin(), lines.end(), [](const Line& l) { return l.t >= l.warn + l.on; }), lines.end());
  }
  void lasersDraw(Canvas& ctx, Rgb rgb) {
    ctx.comp(Comp::Lighter);
    for (auto& l : lines) {
      Pt o = l.from();
      float ex = o.x + std::cos(l.a) * 1700, ey = o.y + std::sin(l.a) * 1700;
      if (!l.fired) {
        ctx.strokeStyle(rgba(rgb, 0.25f + 0.35f * std::fabs(std::sin(l.t * 24)))); ctx.lineWidth(2);
        ctx.lineDash({14, 10}); ctx.beginPath(); ctx.moveTo(o.x, o.y); ctx.lineTo(ex, ey); ctx.stroke(); ctx.lineDash({});
        Gfx::glowAt(ctx, rgb, o.x, o.y, 16 + (l.t / l.warn) * 30, 0.8f, true);
      } else {
        float k = 1 - (l.t - l.warn) / l.on;
        const std::pair<float, float> WA[3] = {{46, 0.25f}, {20, 0.6f}, {7, 1}};
        for (auto& [w, a] : WA) {
          ctx.strokeStyle(w == 7 ? rgba(255, 255, 255, a * k + 0.2f) : rgba(rgb, a * k + 0.1f));
          ctx.lineWidth(w * (0.9f + U::random() * 0.2f)); ctx.beginPath(); ctx.moveTo(o.x, o.y); ctx.lineTo(ex, ey); ctx.stroke();
        }
        Gfx::glowAt(ctx, rgb, o.x, o.y, 70, 0.9f, true);
      }
    }
    ctx.comp(Comp::SourceOver);
  }
  float vClamp(float yy, float m) { float top = std::max(40.f, ceilAt(x)) + m, bot = std::min(H - 20, floorAt(x)) - m; return top > bot ? (top + bot) / 2 : U::clamp(yy, top, bot); }
  bool cycle(float dt, const std::vector<int>& seq, bool P2) {
    if (atk < 0) { cool -= dt * (P2 ? 1.25f : 1); if (cool <= 0) { atk = seq[step++ % seq.size()]; atkT = 0; n = 0; nt = 0; } return false; }
    atkT += dt; nt -= dt;
    return true;
  }
};

/* ---------- boss 5: the Iron Leviathan – a war submarine; its reactor shows only when the jaw opens ---------- */
struct Leviathan : DeepBoss {
  float hatch = 0, hatchT = 0;
  Leviathan() { name = "IRON LEVIATHAN"; call = "Warning! The Iron Leviathan is approaching!"; hp = maxHp = 5200; x = W + 380; cx = W - 250; bonus = 80000; }
  Circ core() override { return {x - 118, y + 28, 30}; }
  Pt mouth() { return {x - 175, y + 28}; }
  Bounds bounds() override { return {x + 40, y, 200, 90}; }
  Hit test(float px, float py, float r) override {
    Circ c = core();
    if (hatch > 0.6f) { if (circHit(c, px, py, r)) return weak(); if (px < c.x && std::fabs(py - c.y) < 36) return Hit(); }  // open jaw: shots fly in
    if (ellHit({x + 40, y, 215, 98}, px, py, r)) return armor();
    return Hit();
  }
  bool touch(const Player& p) override { return ellHit({x + 40, y, 205, 92}, p.x, p.y, 8); }
  void update(float dt) override {
    t += dt;
    hatch = U::lerp(hatch, hatchT, std::min(1.f, dt * 6));
    lasersUpdate(dt);
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 1.0f); y = vClamp(H / 2, 110); if (x < cx + 8) { entered = true; A::sfx("roar"); } return; }
    x = sway(*this, 0.3f, 40);
    y += (vClamp(H / 2 + std::sin(t * 0.5f) * 90, 110) - y) * std::min(1.f, dt * 2);
    if (U::chance(0.5f)) Fx::bubbles(x + 250, y + U::rand(-30, 30), 1, 8);
    if (dying) return;
    bool P2 = hp < maxHp * 0.5f;
    if (!cycle(dt, P2 ? std::vector<int>{0, 1, 3, 2, 1, 3} : std::vector<int>{0, 1, 2, 1}, P2)) return;
    Player& p = player;
    if (atk == 0) {
      hatchT = 0;
      if (nt <= 0) {
        nt = 0.32f; n++;
        for (Pt g : {Pt{x + 22, y - 58}, Pt{x + 100, y + 94}}) bolt(g.x, g.y, std::atan2(p.y - g.y, p.x - g.x) + U::rand(-0.08f, 0.08f), 430);
        A::sfx("eshot2");
        if (n >= 9) endAtk(*this, 1.0f);
      }
    } else if (atk == 1) {
      hatchT = 1;
      if (atkT > 0.5f && nt <= 0) {
        nt = 0.6f; n++;
        Pt m = mouth(); fan(plasma, m.x, m.y, std::atan2(p.y - m.y, p.x - m.x), 9, 1.2f, 250, plasmaO());
        A::sfx("eshot2");
        if (n >= 3) { endAtk(*this, 1.6f); if (P2) fromLeft("raptor", U::rand(120, H - 140), 0); }
      }
    } else if (atk == 2) {
      hatchT = 0;
      if (nt <= 0) {
        nt = 0.3f; n++;
        spawn("seeker", SO(x - 60 + n * 30, y - 90).ns().set(vel(-120, -280)));
        A::sfx("torpedo");
        if (n >= 6) endAtk(*this, 1.2f);
      }
    } else if (atk == 3) {
      hatchT = 1;
      if (n < 2 && nt <= 0) {
        nt = 1.5f; n++;
        Pt m = mouth();
        float a = std::atan2(p.y - m.y, p.x - m.x);
        for (float o : {-0.3f, 0.f, 0.3f}) laser([this] { return mouth(); }, a + o + (n == 2 ? 0.15f : 0), 0.85f, 0.5f);
      }
      if (atkT > 3.2f) endAtk(*this, 1.6f);
    }
  }
  void draw(Canvas& ctx) override {
    Circ c = core();
    float op = hatch;
    // reactor behind the hatch
    ctx.fillStyle("#08090c"); ctx.fillRect(c.x - 42, c.y - 32, 84, 64);
    ctx.fillStyle(radial(c.x - 6, c.y - 6, 2, c.x, c.y, c.r).stop(0, flash > 0 ? "#fff" : "#fff2c0").stop(0.4, flash > 0 ? "#fff" : "#ff8a20").stop(1, "#4a1000"));
    ctx.beginPath(); ctx.arc(c.x, c.y, c.r * (0.9f + 0.08f * std::sin(t * 8)), 0, U::TAU); ctx.fill();
    Gfx::boss(ctx, "bossLev", c.x, c.y, 0.17f, 0.58f, 1, flash);
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 140, 40), c.x, c.y, 70, 0.25f + 0.5f * op); ctx.comp(Comp::SourceOver);
    // jaw doors: they meet in the middle of the hatch and slide apart when it opens
    float off = op * 36, dw = 92, dh = 33;
    ctx.save(); ctx.smoothing(false);
    const Img* top = Gfx::get("levDoorTop"), *bot = Gfx::get("levDoorBot");
    if (top && bot) {
      ctx.drawImage(*top, c.x - dw / 2, c.y - dh - off + 3, dw, dh);
      ctx.drawImage(*bot, c.x - dw / 2, c.y + off - 3, dw, dh);
      if (flash > 0) { ctx.globalAlpha(0.22); ctx.drawImage(*Gfx::get("levDoorTop", true), c.x - dw / 2, c.y - dh - off + 3, dw, dh); ctx.drawImage(*Gfx::get("levDoorBot", true), c.x - dw / 2, c.y + off - 3, dw, dh); ctx.globalAlpha(1); }
    }
    ctx.restore();
    // turrets on the back and the belly follow the player
    const float G3[2][3] = {{x + 28, y - 43, 1}, {x + 106, y + 79, -1}};
    for (auto& g : G3) {
      float a = std::atan2(player.y - g[1], player.x - g[0]);
      ctx.save(); ctx.translate(g[0], g[1]); ctx.scale(1, g[2]);
      float aa = g[2] > 0 ? a : -a;
      float sg = aa > 0 ? 1.f : aa < 0 ? -1.f : 1.f;
      Gfx::drawAt(ctx, "levTurret", 0, 0, 0.72f, 0.9f, 1, flash > 0, U::clamp(aa - U::PI * sg, -1.2f, 1.2f));
      ctx.restore();
    }
    lasersDraw(ctx, Rgb(255, 120, 40));
  }
};

/* ---------- boss 6: the Prism Colossus – shielded by orbiting prisms, fires shard spirals and laser fans ---------- */
struct Prism : DeepBoss {
  std::vector<EP> prisms;
  bool respawned = false;
  Prism() { name = "PRISM COLOSSUS"; call = "Warning! Prism Colossus detected!"; hp = maxHp = 5800; x = W + 300; cx = W - 300; bonus = 100000; }
  Circ core() override { return {x - 62, y, 30}; }
  Bounds bounds() override { return {x, y, 90, 140}; }
  Hit test(float px, float py, float r) override {
    if (circHit(core(), px, py, r)) return weak();
    if (ellHit({x + 8, y + 13, 100, 150}, px, py, r)) return armor();
    return Hit();
  }
  bool touch(const Player& p) override { return ellHit({x + 8, y + 13, 92, 142}, p.x, p.y, 8); }
  void addPrisms(int nn) { for (int i = 0; i < nn; i++) prisms.push_back(spawn("prism", SO(x, y).ns().set([i, nn](Enemy& e) { e.gi = i; e.gn = nn; }))); }
  void update(float dt) override {
    t += dt;
    lasersUpdate(dt);
    y += (vClamp(H / 2 + std::sin(t * 0.6f) * 90, 150) - y) * std::min(1.f, dt * 2);
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 1.0f); if (x < cx + 8) { entered = true; addPrisms(6); A::sfx("roar"); } }
    else x = sway(*this, 0.4f, 30);
    prisms.erase(std::remove_if(prisms.begin(), prisms.end(), [](const EP& e) { return !e || e->dead; }), prisms.end());
    for (auto& e : prisms) { float a = t * 0.7f + (e->gi * U::TAU) / e->gn; e->x = x - 20 + std::cos(a) * 185; e->y = y + std::sin(a) * 180; }
    vulnMul = prisms.size() >= 3 ? 0.2f : 1;
    if (dying || !entered) return;
    bool P2 = hp < maxHp * 0.5f;
    if (P2 && !respawned) { respawned = true; addPrisms(4); A::sfx("roar"); }
    if (!cycle(dt, P2 ? std::vector<int>{0, 2, 1, 3, 2} : std::vector<int>{0, 2, 1}, P2)) return;
    Circ c = core();
    Player& p = player;
    if (atk == 0) {
      if (nt <= 0) { nt = P2 ? 0.065f : 0.08f; float a = atkT * 2.2f; for (int k = 0; k < 4; k++) shard(c.x, c.y, a + (k * U::TAU) / 4, 210); A::sfx("eshot"); }
      if (atkT > 3) endAtk(*this, 1.2f);
    } else if (atk == 1) {
      if (nt <= 0 && !prisms.empty()) { nt = 0.16f; EP e = prisms[n % prisms.size()]; shard(e->x, e->y, aim(*e), 380); A::sfx("eshot2"); n++; }
      if (n >= 12 || prisms.empty()) endAtk(*this, 1.2f);
    } else if (atk == 2) {
      auto from = [this] { Circ cc = core(); return Pt{cc.x, cc.y}; };
      if (n == 0) { n = 1; float a = std::atan2(p.y - c.y, p.x - c.x); for (float o : {-0.32f, 0.f, 0.32f}) laser(from, a + o, 0.9f, 0.55f); }
      if (n == 1 && atkT > 1.6f) { n = 2; float a = std::atan2(p.y - c.y, p.x - c.x); for (float o : {-0.48f, -0.16f, 0.16f, 0.48f}) laser(from, a + o, 0.9f, 0.55f); }
      if (atkT > 3.2f) endAtk(*this, 1.2f);
    } else if (atk == 3) {
      if (n == 0) { n = 1; for (int i = 0; i < 4; i++) fromEdge("seeker", U::rand(W * 0.25f, W * 0.6f), i % 2 == 0, i * 0.3f, vel(-40, i % 2 == 0 ? 200 : -200), true); }
      if (nt <= 0 && atkT > 1 && n < 3) { nt = 0.6f; n++; ring(c.x, c.y, 20, 190 * spf(), n * 0.15f, EO().K("e_shard").Rot().D(DMG())); A::sfx("eshot2"); }
      if (atkT > 2.6f) endAtk(*this, 1.2f);
    }
  }
  void draw(Canvas& ctx) override {
    Circ c = core();
    ctx.comp(Comp::Lighter);
    ctx.strokeStyle(rgba(120, 240, 255, 0.18f + 0.1f * std::sin(t * 4))); ctx.lineWidth(2);
    for (auto& e : prisms) { ctx.beginPath(); ctx.moveTo(c.x, c.y); ctx.lineTo(e->x, e->y); ctx.stroke(); }
    ctx.comp(Comp::SourceOver);
    Gfx::boss(ctx, "bossPrism", c.x, c.y, 0.21f, 0.46f, 1, flash);
    drawEye(ctx, *this, c, "#ffffff", "#9af8ff", "#0a4a70", Rgb(120, 240, 255), Rgb(200, 255, 255));
    lasersDraw(ctx, Rgb(120, 240, 255));
  }
};

/* ---------- boss 7: the Cryo Kraken – ice shard rain and tentacles that slam in from the screen edges ---------- */
struct Kraken : DeepBoss {
  struct Slam { float x; bool top; float t = 0, ext = 0, len; bool hit = false; };
  std::vector<Slam> slams;
  Kraken() { name = "CRYO KRAKEN"; call = "Warning! The Cryo Kraken is rising!"; hp = maxHp = 6400; x = W + 320; cx = W - 230; bonus = 120000; }
  Circ core() override { return {x - 52, y + 6, 26}; }
  Pt beak() { return {x - 92, y + 62}; }
  Bounds bounds() override { return {x + 30, y, 110, 130}; }
  Hit test(float px, float py, float r) override {
    if (circHit(core(), px, py, r)) return weak();
    if (ellHit({x + 30, y - 10, 115, 135}, px, py, r)) return armor();
    return Hit();
  }
  bool touch(const Player& p) override {
    if (ellHit({x + 30, y - 10, 108, 128}, p.x, p.y, 8)) return true;
    for (auto& s : slams) if (s.ext > 0.3f && std::fabs(p.x - s.x) < 30 && (s.top ? p.y < s.ext * s.len : p.y > H - s.ext * s.len)) return true;
    return false;
  }
  void slam(bool top) { slams.push_back({U::clamp(player.x + U::rand(-20, 20), 70, W - 400), top, 0, 0, H * 0.7f}); A::sfx("charge"); }
  void update(float dt) override {
    t += dt;
    for (auto& s : slams) {
      s.t += dt;
      if (s.t < 0.8f) s.ext = 0;
      else if (s.t < 0.95f) { s.ext = (s.t - 0.8f) / 0.15f; if (!s.hit) { s.hit = true; A::sfx("dart"); Fx::shake = std::max(Fx::shake, 10.f); } }
      else if (s.t < 1.45f) s.ext = 1;
      else s.ext = std::max(0.f, 1 - (s.t - 1.45f) / 0.5f);
    }
    slams.erase(std::remove_if(slams.begin(), slams.end(), [](const Slam& s) { return s.t >= 2; }), slams.end());
    if (dying) slams.clear();
    y += (vClamp(H / 2 + std::sin(t * 0.5f) * 60, 140) - y) * std::min(1.f, dt * 2);
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 1.0f); if (x < cx + 8) { entered = true; A::sfx("roar"); } return; }
    x = sway(*this, 0.35f, 30);
    if (dying) return;
    bool P2 = hp < maxHp * 0.5f;
    if (!cycle(dt, P2 ? std::vector<int>{0, 1, 2, 3, 1, 2} : std::vector<int>{0, 1, 2}, P2)) return;
    Player& p = player;
    if (atk == 0) {
      if (nt <= 0) {
        nt = P2 ? 0.085f : 0.11f;
        float sx = U::rand(40, W - 320), sy = std::max(0.f, ceilAt(sx)) + 10;
        shard(sx, sy, U::PI / 2 + U::rand(-0.15f, 0.05f), U::rand(300, 400), shardO().D(DMG() - 4));
        if (U::random() < 0.3f) A::sfx("ping");
      }
      if (atkT > 2.6f) endAtk(*this, 1.2f);
    } else if (atk == 1) {
      if (nt <= 0) { nt = 0.7f; slam(n % 2 == 0); n++; if (n >= (P2 ? 4 : 3)) endAtk(*this, 1.8f); }
    } else if (atk == 2) {
      if (nt <= 0) { nt = 0.55f; n++; Pt m = beak(); fan(shard, m.x, m.y, std::atan2(p.y - m.y, p.x - m.x), 13, 1.2f, 250, shardO()); A::sfx("eshot2"); if (n >= 3) endAtk(*this, 1.2f); }
    } else if (atk == 3) {
      if (n == 0) { n = 1; fromEdge("diver", U::rand(W * 0.35f, W * 0.55f), true, 0, nullptr, true); fromEdge("diver", U::rand(W * 0.35f, W * 0.55f), false, 0.4f, nullptr, true); }
      if (nt <= 0 && atkT > 1 && n < 4) { nt = 0.4f; n++; Circ c = core(); fan(plasma, c.x, c.y, std::atan2(p.y - c.y, p.x - c.x), 3, 0.3f, 260, plasmaO()); A::sfx("eshot2"); }
      if (atkT > 2.6f) endAtk(*this, 1.2f);
    }
  }
  static void tentacle(Canvas& ctx, const std::vector<Pt>& pts, float w0, const char* col, const char* tip) {
    ctx.strokeStyle(col);
    for (size_t i = 0; i + 1 < pts.size(); i++) {
      float k = (float)i / (pts.size() - 1);
      ctx.lineWidth(w0 * (1 - k * 0.8f));
      ctx.beginPath(); ctx.moveTo(pts[i].x, pts[i].y); ctx.lineTo(pts[i + 1].x, pts[i + 1].y); ctx.stroke();
    }
    ctx.fillStyle(tip);
    for (size_t i = 1; i + 1 < pts.size(); i += 2) { ctx.beginPath(); ctx.arc(pts[i].x, pts[i].y, 3.5f * (1 - (float)i / pts.size()) + 1.5f, 0, U::TAU); ctx.fill(); }
  }
  void draw(Canvas& ctx) override {
    ctx.lineCap(BL_STROKE_CAP_ROUND);
    for (auto& s : slams) {
      if (s.ext <= 0) {
        float a = 0.2f + 0.3f * std::fabs(std::sin(s.t * 20));
        ctx.fillStyle(rgba(200, 240, 255, a * 0.35f)); ctx.fillRect(s.x - 26, s.top ? 0 : H - s.len, 52, s.len);
        ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(200, 240, 255), s.x, s.top ? 10 : H - 10, 40, a); ctx.comp(Comp::SourceOver);
        continue;
      }
      float Ln = s.ext * s.len;
      std::vector<Pt> pts;
      for (int i = 0; i <= 10; i++) { float k = i / 10.f; pts.push_back({s.x + std::sin(k * 6 + t * 6) * 8 * k, s.top ? -20 + k * (Ln + 20) : H + 20 - k * (Ln + 20)}); }
      tentacle(ctx, pts, 64, "#101a2c", "#101a2c");
      tentacle(ctx, pts, 56, "#6a8ab0", "#f0f8ff");
      ctx.strokeStyle("rgba(230,245,255,0.55)"); ctx.lineWidth(6);
      ctx.beginPath(); ctx.moveTo(pts[0].x - 12, pts[0].y); for (auto& q2 : pts) ctx.lineTo(q2.x - 12, q2.y); ctx.stroke();
    }
    for (int i = 0; i < 6; i++) {
      std::vector<Pt> pts;
      float bx = x - 30 + i * 20, by = y + 80;
      for (int k = 0; k <= 9; k++) {
        float kk = k / 9.f, a = 1.2f + i * 0.28f + std::sin(t * 1.6f + i + kk * 3) * 0.45f * kk;
        pts.push_back({bx + std::cos(a) * kk * 220 + kk * 20, by + std::sin(a) * kk * 200});
      }
      tentacle(ctx, pts, 26, "#1a2a44", "#1a2a44");
      tentacle(ctx, pts, 20, i % 2 ? "#7a9cc4" : "#9ab8dc", "#f0f8ff");
    }
    ctx.lineCap(BL_STROKE_CAP_BUTT);
    Circ c = core();
    Gfx::boss(ctx, "bossKraken", c.x, c.y, 0.21f, 0.45f, 1, flash);
    drawEye(ctx, *this, c, "#fffbd0", "#40e0ff", "#0a3050", Rgb(120, 230, 255), Rgb(200, 240, 255), true);
  }
};

/* ---------- boss 8: the Omega Heart – the core of the alien machine, behind shield generators ---------- */
struct Omega : DeepBoss {
  std::vector<EP> gens;
  bool respawned = false;
  Omega() { name = "OMEGA HEART"; call = "Warning! The Omega Heart has awakened!"; hp = maxHp = 8000; x = W + 320; cx = W - 270; bonus = 150000; }
  float beatK() { return 1 + 0.07f * std::pow(std::max(0.f, std::sin(t * (hp < maxHp * 0.3f ? 9 : 6))), 6.f); }
  Circ core() override { return {x - 20, y, 38 * beatK()}; }
  Bounds bounds() override { return {x, y, 120, 150}; }
  Hit test(float px, float py, float r) override {
    if (circHit(core(), px, py, r)) return weak();
    if (ellHit({x + 54, y + 26, 112, 162}, px, py, r)) return armor();
    return Hit();
  }
  bool touch(const Player& p) override { return ellHit({x + 54, y + 26, 108, 155}, p.x, p.y, 8); }
  void addGens(int nn, float off = 0) { for (int i = 0; i < nn; i++) gens.push_back(spawn("gen", SO(x, y).ns().set([i, nn, off](Enemy& e) { e.gi = i; e.gn = nn; e.off = off; }))); }
  void update(float dt) override {
    t += dt;
    lasersUpdate(dt);
    y += (vClamp(H / 2 + std::sin(t * 0.45f) * 80, 150) - y) * std::min(1.f, dt * 2);
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.9f); if (x < cx + 8) { entered = true; addGens(4); A::sfx("roar"); } }
    else x = sway(*this, 0.3f, 30);
    gens.erase(std::remove_if(gens.begin(), gens.end(), [](const EP& e) { return !e || e->dead; }), gens.end());
    for (auto& e : gens) { float a = t * 0.3f + e->off + (e->gi * U::TAU) / e->gn + U::PI / 4; e->x = x + std::cos(a) * 210; e->y = y + std::sin(a) * 190; }
    vulnMul = gens.empty() ? 1 : 0.15f;
    if (dying || !entered) return;
    bool P2 = hp < maxHp * 0.5f, rage = hp < maxHp * 0.3f;
    if (P2 && !respawned) { respawned = true; addGens(2, 0.8f); A::sfx("roar"); A::say("Shield generators restored!"); }
    if (!cycle(dt, P2 ? std::vector<int>{0, 1, 2, 3, 4, 1} : std::vector<int>{0, 1, 2, 3}, rage)) return;
    Circ c = core();
    Player& p = player;
    if (atk == 0) {
      if (nt <= 0) {
        nt = rage ? 0.07f : 0.09f;
        float a = atkT * 2;
        for (int k = 0; k < 3; k++) bolt(c.x, c.y, a + (k * U::TAU) / 3, 220);
        if (P2) bolt(c.x, c.y, -a * 1.3f, 200);
        A::sfx("eshot");
      }
      if (atkT > 3.4f) endAtk(*this, 1.1f);
    } else if (atk == 1) {
      auto from = [this] { Circ cc = core(); return Pt{cc.x, cc.y}; };
      auto set = [&](std::vector<float> o) { float a = std::atan2(p.y - c.y, p.x - c.x); for (float d : o) laser(from, a + d, 0.85f, 0.5f); };
      if (n == 0) { n = 1; set({-0.42f, 0, 0.42f, U::rand(0.7f, 0.9f) * (U::random() < 0.5f ? -1 : 1)}); }
      if (n == 1 && atkT > 1.55f) { n = 2; set({-0.2f, 0.2f, -0.62f, 0.62f}); }
      if (atkT > 3.1f) endAtk(*this, 1.2f);
    } else if (atk == 2) {
      if (n == 0) {
        n = 1;
        fromLeft("raptor", U::rand(120, H / 2 - 40), 0, true); fromLeft("raptor", U::rand(H / 2 + 40, H - 120), 0.4f, true);
        fromEdge("diver", U::rand(W * 0.3f, W * 0.5f), true, 0.8f, nullptr, true); fromEdge("diver", U::rand(W * 0.3f, W * 0.5f), false, 1.1f, nullptr, true);
        if (P2) swarmPack("top", 1.6f);
      }
      if (atkT > 2.6f) endAtk(*this, 1.4f);
    } else if (atk == 3) {
      if (nt <= 0) {
        nt = 0.7f; n++;
        float gapA = std::atan2(p.y - c.y, p.x - c.x) + U::rand(-0.4f, 0.4f);
        const int N = 26;
        for (int i = 0; i < N; i++) { float a = (i * U::TAU) / N; if (std::fabs(U::angDiff(a, gapA)) < 0.36f) continue; plasma(c.x, c.y, a, 200, plasmaO().R(8)); }
        A::sfx("eshot2");
        if (n >= 3) endAtk(*this, 1.2f);
      }
    } else if (atk == 4) {
      if (nt <= 0) { nt = 0.25f; n++; plasma(c.x, c.y, std::atan2(p.y - c.y, p.x - c.x) + U::rand(-1.2f, 1.2f), 190, plasmaO().Home(1.6f)); A::sfx("eshot"); if (n >= 6) endAtk(*this, 1.2f); }
    }
  }
  void draw(Canvas& ctx) override {
    Circ c = core();
    float s = beatK();
    ctx.lineCap(BL_STROKE_CAP_ROUND);
    for (auto& e : gens) {
      ctx.beginPath(); ctx.moveTo(x + 20, y); ctx.quadraticCurveTo((x + e->x) / 2, (y + e->y) / 2 + 40, e->x, e->y);
      ctx.strokeStyle("#2a0e16"); ctx.lineWidth(9); ctx.stroke();
      ctx.comp(Comp::Lighter);
      ctx.strokeStyle(rgba(255, 40, 90, 0.3f + 0.3f * std::sin(t * 6))); ctx.lineWidth(2); ctx.stroke();
      ctx.comp(Comp::SourceOver);
    }
    ctx.strokeStyle("#1e0a10"); ctx.lineWidth(26);
    for (float a : {-0.8f, -0.3f, 0.3f, 0.8f}) { ctx.beginPath(); ctx.moveTo(x + 120, y + a * 90); ctx.quadraticCurveTo(x + 240, y + a * 150, x + 380, y + a * 260); ctx.stroke(); }
    ctx.lineCap(BL_STROKE_CAP_BUTT);
    Gfx::boss(ctx, "bossOmega", c.x, c.y, 0.2f, 0.42f, s, flash);
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(255, 40, 90), c.x, c.y, 140, 0.15f + (s - 1) * 4);
    ctx.comp(Comp::SourceOver);
    drawEye(ctx, *this, c, "#ffffff", "#ff6a8a", "#2a0008", Rgb(255, 40, 90), Rgb(255, 120, 160));
    lasersDraw(ctx, Rgb(255, 50, 100));
  }
};

/* ---------- fixed obstacles: each one is drawn once into its own picture; only the lights move ---------- */
static void glowInto(BLContext& g, Rgb rgb, float gx, float gy, float r, float a, bool hot) {
  const Img& gi = Gfx::glow(rgb, hot);
  g.set_global_alpha(a);
  g.blit_image(BLRect(gx - r, gy - r, r * 2, r * 2), gi.img);
  g.set_global_alpha(1);
}
// what the original draws inside ctx.clip() of a shape: painted into a layer, cut to the shape, then laid on
static void clipped(BLImage& target, float sc, const BLPath& shape, BLCompOp op, const std::function<void(BLContext&)>& paint) {
  BLImage layer(target.width(), target.height(), BL_FORMAT_PRGB32);
  BLContext l(layer);
  l.clear_all();
  l.scale(sc);
  paint(l);
  l.set_comp_op(BL_COMP_OP_DST_IN);
  l.fill_path(shape, BLRgba32(255, 255, 255, 255));
  l.end();
  BLContext g(target);
  g.set_comp_op(op);
  g.blit_image(BLPointI(0, 0), layer);
  g.end();
}
static void drawObstacleRaw(BLImage& target, float sc, const Obstacle& o, float x, float y0, float y1) {
  float w = o.w, h = y1 - y0;
  BLContext g(target);
  g.scale(sc);
  auto glowAt = [&](Rgb rgb, float gx, float gy, float r, float a, bool hot) { glowInto(g, rgb, gx, gy, r, a, hot); };
  if (o.kind == "girder") {
    bool vertical = h > w;
    Grad gr = vertical ? linear(x, 0, x + w, 0) : linear(0, y0, 0, y1);
    gr.stop(0, "#2a2e34").stop(0.35, "#8a929c").stop(0.6, "#4a5058").stop(1, "#16181c");
    g.fill_rect(BLRect(x, y0, w, h), gr.g);
    if (vertical) { g.fill_rect(BLRect(x + w * 0.3f, y0, w * 0.4f, h), css("rgba(0,0,0,0.45)")); for (float y = y0 + 24; y < y1; y += 48) g.fill_rect(BLRect(x + w * 0.3f, y, w * 0.4f, 6), css("#3a3f46")); }
    else { g.fill_rect(BLRect(x, y0 + h * 0.3f, w, h * 0.4f), css("rgba(0,0,0,0.45)")); for (float xx = x + 24; xx < x + w; xx += 48) g.fill_rect(BLRect(xx, y0 + h * 0.3f, 6, h * 0.4f), css("#3a3f46")); }
    for (int k = 0; k < (vertical ? h : w) / 22; k++) {
      float p = 10 + k * 22.f;
      BLRgba32 c = css("rgba(255,255,255,0.35)");
      if (vertical) { g.fill_rect(BLRect(x + 3, y0 + p, 3, 3), c); g.fill_rect(BLRect(x + w - 6, y0 + p, 3, 3), c); }
      else { g.fill_rect(BLRect(x + p, y0 + 3, 3, 3), c); g.fill_rect(BLRect(x + p, y1 - 6, 3, 3), c); }
    }
    // hazard caps at the free ends
    auto cap = [&](float cx, float cy, float cw, float ch) {
      g.save(); g.clip_to_rect(BLRect(cx, cy, cw, ch));
      g.fill_rect(BLRect(cx, cy, cw, ch), css("#f0b020"));
      for (float s = -ch; s < cw + ch; s += 12) {
        BLPath p; p.move_to(cx + s, cy + ch); p.line_to(cx + s + ch, cy); p.line_to(cx + s + ch + 6, cy); p.line_to(cx + s + 6, cy + ch); p.close();
        g.fill_path(p, css("#141414"));
      }
      g.restore();
    };
    if (vertical) { if (o.from != "floor") cap(x, y1 - 12, w, 12); if (o.from != "ceil") cap(x, y0, w, 12); }
    else { cap(x, y0, 12, h); cap(x + w - 12, y0, 12, h); }
    float lx = x + w / 2, ly = vertical ? (o.from == "ceil" ? y1 - 20 : y0 + 20) : y0 + h / 2;
    g.set_comp_op(BL_COMP_OP_PLUS); glowAt(Rgb(255, 90, 40), lx, ly, 10, 0.9f, true);
  } else if (o.kind == "crystal" || o.kind == "ice") {
    BLPath p;
    if (o.kind == "crystal") {
      float tip = std::min(w * 0.9f, 40.f);
      if (o.from == "floor") { p.move_to(x, y1); p.line_to(x, y0 + tip); p.line_to(x + w / 2, y0); p.line_to(x + w, y0 + tip); p.line_to(x + w, y1); }
      else if (o.from == "ceil") { p.move_to(x, y0); p.line_to(x, y1 - tip); p.line_to(x + w / 2, y1); p.line_to(x + w, y1 - tip); p.line_to(x + w, y0); }
      else { p.move_to(x, y0 + h / 2); p.line_to(x + tip, y0); p.line_to(x + w - tip, y0); p.line_to(x + w, y0 + h / 2); p.line_to(x + w - tip, y1); p.line_to(x + tip, y1); }
    } else {
      if (o.from == "floor") { p.move_to(x, y1); p.line_to(x + 2, y0 + 16); p.line_to(x + w * 0.3f, y0); p.line_to(x + w * 0.7f, y0 + 8); p.line_to(x + w - 2, y0 + 20); p.line_to(x + w, y1); }
      else if (o.from == "ceil") { p.move_to(x, y0); p.line_to(x, y1 - 30); p.line_to(x + w * 0.2f, y1 - 12); p.line_to(x + w * 0.4f, y1); p.line_to(x + w * 0.6f, y1 - 18); p.line_to(x + w * 0.8f, y1 - 6); p.line_to(x + w, y1 - 28); p.line_to(x + w, y0); }
      else { p.move_to(x + 6, y0 + 4); p.line_to(x + w * 0.4f, y0); p.line_to(x + w - 4, y0 + 6); p.line_to(x + w, y1 - 8); p.line_to(x + w * 0.6f, y1); p.line_to(x, y1 - 4); }
    }
    p.close();
    Grad gr = linear(x, 0, x + w, 0);
    if (o.kind == "crystal") gr.stop(0, "rgba(20,90,120,0.95)").stop(0.45, "rgba(150,250,255,0.95)").stop(0.5, "rgba(40,160,200,0.95)").stop(1, "rgba(10,60,90,0.95)");
    else gr.stop(0, "#7a9cc0").stop(0.35, "#f4faff").stop(0.7, "#b0cce6").stop(1, "#5a7ca0");
    g.fill_path(p, gr.g);
    g.set_stroke_width(o.kind == "crystal" ? 1.5 : 1.2);
    g.stroke_path(p, css(o.kind == "crystal" ? "rgba(200,255,255,0.8)" : "rgba(255,255,255,0.9)"));
    g.end();
    if (o.kind == "crystal") {
      // facet lines and the inner light, added inside the crystal (drawn once, at the time 0 of the original's bake)
      clipped(target, sc, p, BL_COMP_OP_PLUS, [&](BLContext& l) {
        BLPath ln;
        for (float y = y0 + 20; y < y1; y += 46) { ln.move_to(x, y); ln.line_to(x + w, y + 24); }
        l.set_stroke_width(2); l.stroke_path(ln, rgba(160, 255, 255, 0.25f + 0.2f * std::sin(x * 0.01f)));
        glowInto(l, Rgb(80, 240, 255), x + w / 2, o.from == "ceil" ? y1 - 20 : o.from == "floor" ? y0 + 20 : y0 + h / 2, 40, 0.4f, false);
      });
    } else {
      clipped(target, sc, p, BL_COMP_OP_SRC_OVER, [&](BLContext& l) {
        BLPath ln;
        for (int k = 0; k < h / 40; k++) { float yy = y0 + 18 + k * 40 + U::hash(k, (int)w) * 10; ln.move_to(x + w * 0.2f, yy); ln.line_to(x + w * 0.5f, yy + 14); ln.line_to(x + w * 0.45f, yy + 30); }
        l.set_stroke_width(1.2); l.stroke_path(ln, css("rgba(90,130,180,0.55)"));
      });
    }
    return;
  } else if (o.kind == "pylon") {
    bool vertical = h > w;
    Grad gr = vertical ? linear(x, 0, x + w, 0) : linear(0, y0, 0, y1);
    gr.stop(0, "#14060a").stop(0.4, "#4a2430").stop(1, "#0a0204");
    g.fill_rect(BLRect(x, y0, w, h), gr.g);
    g.set_stroke_width(1.5); g.stroke_rect(BLRect(x + 1, y0 + 1, w - 2, h - 2), css("rgba(255,90,120,0.45)"));
    g.set_comp_op(BL_COMP_OP_PLUS);
    float pul = 0.5f + 0.5f * std::sin(x * 0.02f);  // the original bakes it at time 0
    BLRgba32 c = rgba(255, 40, 80, 0.35f + 0.45f * pul);
    if (vertical) { g.fill_rect(BLRect(x + w / 2 - 3, y0 + 6, 6, h - 12), c); for (float y = y0 + 30; y < y1 - 20; y += 60) glowAt(Rgb(255, 40, 80), x + w / 2, y, 18, 0.4f + 0.4f * pul, true); }
    else { g.fill_rect(BLRect(x + 6, y0 + h / 2 - 3, w - 12, 6), c); for (float xx = x + 30; xx < x + w - 20; xx += 60) glowAt(Rgb(255, 40, 80), xx, y0 + h / 2, 18, 0.4f + 0.4f * pul, true); }
  }
  g.end();
}
void drawObstacle(Canvas& ctx, Obstacle& o, float x) {
  if (!o.pic) {
    float pad = o.pad;
    int w = (int)std::ceil(o.w) + 2 * (int)pad, h = (int)std::ceil(o.y1 - o.y0) + 2 * (int)pad;
    // drawn at the screen's pixel density, so that it stays sharp when the picture is scaled up
    float sc = (float)ctx.scale();
    auto im = std::make_shared<Img>();
    im->w = (float)w; im->h = (float)h;
    im->img.create((int)std::ceil(w * sc), (int)std::ceil(h * sc), BL_FORMAT_PRGB32);
    { BLContext g(im->img); g.clear_all(); g.end(); }
    drawObstacleRaw(im->img, sc, o, pad, pad, pad + (o.y1 - o.y0));
    o.pic = im;
  }
  ctx.drawImage(*o.pic, std::round(x - o.pad), std::round(o.y0 - o.pad), o.pic->w, o.pic->h);
  // only the lights move
  float pul = 0.5f + 0.5f * std::sin(t * 5 + x * 0.02f);
  bool vertical = o.y1 - o.y0 > o.w;
  float lx = x + o.w / 2, ly = vertical ? (o.from == "ceil" ? o.y1 - 20 : o.from == "floor" ? o.y0 + 20 : (o.y0 + o.y1) / 2) : (o.y0 + o.y1) / 2;
  Rgb rgb;
  bool has = true;
  if (o.kind == "girder") rgb = Rgb(255, 90, 40);
  else if (o.kind == "crystal") rgb = Rgb(80, 240, 255);
  else if (o.kind == "pylon") rgb = Rgb(255, 40, 80);
  else has = false;
  if (has) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, rgb, lx, ly, 14 + 10 * pul, 0.35f + 0.4f * pul, true); ctx.comp(Comp::SourceOver); }
}

/* ---------- edge warnings for enemies coming from the side, top or bottom ---------- */
void drawWarn(Canvas& ctx, const Warn& w) {
  float a = 0.5f + 0.5f * std::sin(w.t * 18);
  ctx.save(); ctx.translate(w.x, w.y); ctx.rotate(w.a);
  ctx.comp(Comp::Lighter);
  Gfx::glowAt(ctx, Rgb(255, 60, 40), 0, 0, 34, 0.35f * a);
  ctx.fillStyle(rgba(255, 90 + (int)(100 * a), 60, 0.6f + 0.4f * a));
  for (float o : {0.f, 14.f}) {
    ctx.beginPath(); ctx.moveTo(o + 12, 0); ctx.lineTo(o - 4, -12); ctx.lineTo(o - 4, -5); ctx.lineTo(o + 3, 0); ctx.lineTo(o - 4, 5); ctx.lineTo(o - 4, 12); ctx.closePath(); ctx.fill();
  }
  ctx.comp(Comp::SourceOver);
  ctx.restore();
}

void initDeep() {
  defineEnemies();
  patterns();
  BOSSES["leviathan"] = [] { return std::make_unique<Leviathan>(); };
  BOSSES["prism"] = [] { return std::make_unique<Prism>(); };
  BOSSES["kraken"] = [] { return std::make_unique<Kraken>(); };
  BOSSES["omega"] = [] { return std::make_unique<Omega>(); };
  auto lv = [](const char* name, const char* song, const char* theme, float scroll, int seed, const char* boss, Shape fl, Shape ce, std::vector<std::string> seq) {
    Level L;
    L.name = name; L.sub = "DEEP ZONE"; L.song = song; L.bossSong = "boss2"; L.theme = theme; L.scroll = scroll; L.seed = seed; L.boss = boss;
    L.floor = fl; L.ceil = ce; L.hasCeil = true; L.seq = std::move(seq);
    LEVELS.push_back(L);
  };
  lv("Trench Gate", "level5", "foundry", 90, 71, "leviathan", {630, 80, 360}, {80, 60, 320},
     {"lancers", "raptors", "gate", "divers", "sentinels", "pillars", "freighter", "raptors", "blades", "lancers2", "beams", "warden",
      "divers", "seekers", "gate", "swarmL", "sentinels", "raptors", "pillars", "freighter", "divers", "blades", "warden", "lancers2", "swarmAll"});
  lv("Crystal Caverns", "level6", "crystal", 95, 83, "prism", {615, 100, 300}, {100, 90, 280},
     {"swarmAll", "pillars", "divers", "lancers2", "gate", "raptors", "seekers", "warden", "beams", "blades", "freighter", "sentinels",
      "maze", "divers", "raptors", "swarmL", "pillars", "seekers", "lancers2", "warden", "gate", "divers", "raptors", "freighter", "swarmAll"});
  lv("Frozen Rift", "level7", "ice", 100, 97, "kraken", {620, 110, 280}, {95, 100, 260},
     {"raptors", "divers", "pillars", "blades", "warden", "swarmAll", "maze", "seekers", "lancers2", "sentinels", "gate", "raptors", "freighter",
      "divers", "beams", "swarmL", "warden", "pillars", "seekers", "blades", "maze", "raptors", "divers", "lancers2", "freighter", "swarmAll"});
  lv("Abyss Core", "level8", "core", 105, 113, "omega", {620, 90, 240}, {100, 90, 240},
     {"swarmAll", "raptors", "maze", "warden", "divers", "seekers", "gate", "sentinels", "lancers2", "freighter", "pillars", "raptors", "blades",
      "warden", "swarmL", "maze", "divers", "seekers", "beams", "raptors", "warden", "gate", "divers", "lancers2", "freighter", "swarmAll", "raptors"});
}
}  // namespace G
