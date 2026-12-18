// HELIX DIVER (native): the creatures of the bloodstream (body.js) – bacilli that divide, phages that cling to the hull,
// macrophages that swallow it, infected cells that burst, antibodies that stick, polyps that grow out of the vessel wall,
// streams of red blood cells as cover, and the Clotmother: a clot that plugs the vessel and grows its armour back.
#include "audio.h"
#include "world.h"

namespace A = Audio;

namespace G {
// stick something to the hull at its side of the sub
static void cling(Enemy& e, const Player& p, float r) {
  float a = std::atan2(e.y - p.y, e.x - p.x);
  e.ox = std::cos(a) * r; e.oy = std::sin(a) * r * 0.8f; e.over = true;
}
static Rgb rgbv(int r, int g, int b) { return Rgb(r, g, b); }

static void creatures() {
  // divides in two when it is shot; the halves divide no further
  {
    auto& d = def("bacillus", 12, 22, 11, 100, "fish");
    d.init = [](Enemy& e) {
      if (e.sc == 0) e.sc = 1;
      e.rx *= e.sc; e.ry *= e.sc;
      if (e.gen) { e.hp *= 0.35f; e.score = 50; }
      e.baseY = e.y; if (std::isnan(e.amp)) e.amp = U::rand(30, 55); e.freq = U::rand(2.2f, 3);
      if (e.vx == 0) e.vx = -U::rand(170, 210);
    };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt;
      e.baseY += e.vy * dt; e.vy *= std::max(0.f, 1 - dt * 3);
      float ph = e.t * e.freq + e.ph;
      e.y = safeY(e.baseY + std::sin(ph) * e.amp, 14, e.x);
      e.ang = -std::atan2(std::cos(ph) * e.amp * e.freq, -e.vx) * 0.6f;
    };
    d.onDeath = [](Enemy& e) {
      if (!e.byPlayer || e.gen || phase == BOSSDEATH) return;
      for (float s : {-1.f, 1.f}) {
        float vx = e.vx * 1.3f;
        spawn("bacillus", SO(e.x, e.y + s * 6).ns().set([=](Enemy& n) { n.gen = 1; n.sc = 0.62f; n.vy = s * 300; n.amp = 14; n.vx = vx; }));
      }
    };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 14 * e.sc, rgbv(120, 200, 40)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "fish", e.x, e.y, e.ang, e.sc, white); };
  }
  // drifts towards the sub and clings to the hull, draining it, until it is shaken off
  {
    auto& d = def("phage", 22, 22, 22, 300, "jelly");
    d.noTouch = true;
    d.init = [](Enemy& e) { e.vx = -110; e.vy = 0; e.st = 0; e.shake = 0; e.lastS = 0; };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) {
        if (!p.dead && e.x < W) { float a = aim(e); e.vx += std::cos(a) * 90 * dt; e.vy += std::sin(a) * 90 * dt; }
        float sp = std::hypot(e.vx, e.vy); if (sp > 150) { e.vx *= 150 / sp; e.vy *= 150 / sp; }
        e.x += e.vx * dt; e.y += e.vy * dt;
        e.y = safeY(e.y, 26, e.x);
        if (!p.dead && !p.entering && p.inv <= 0 && hitE(e, p.x, p.y, p.r + 4)) {
          e.st = 1; cling(e, p, 30); e.lastS = p.vy != 0 ? U::sign(p.vy) : 1;
          p.latched++;
          A::sfx("hit"); Fx::text(p.x, p.y - 46, "SHAKE IT OFF!", Rgb(255, 210, 120), 16);
        }
      } else {
        if (p.dead) { killEnemy(e, false); return; }
        e.x = p.x + e.ox; e.y = p.y + e.oy;
        // it injects: the energy drains while it clings
        if (!cheat && !god) { run.energy -= 7 * dt; if (run.energy <= 0) { p.inv = 0; hurt(1); } }
        // up and down hard: every reversal of a fast vertical move loosens it
        float s = U::sign(p.vy);
        if (std::fabs(p.vy) > 160 && s != 0 && s != e.lastS) { e.lastS = s; e.shake++; Fx::hitSpark(e.x, e.y, Rgb(255, 200, 230), 2); }
        if (e.shake >= 5) killEnemy(e, true);
      }
    };
    d.onDeath = [](Enemy& e) { if (e.st == 1) player.latched = std::max(0, player.latched - 1); };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 20, rgbv(220, 140, 255)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      float pul = 1 + std::sin(e.t * (e.st ? 11 : 5)) * (e.st ? 0.1f : 0.06f);
      ctx.save(); ctx.translate(e.x, e.y); if (e.st) ctx.rotate(std::atan2(e.oy, e.ox) + U::PI / 2 + U::PI);
      ctx.scale(1 / pul, pul);
      Gfx::draw(ctx, "jelly", 0, 0, 0, e.st ? 0.85f : 1, white);
      ctx.restore();
    };
  }
  // stalks the sub, lunges and swallows it; from inside the sub fires into it until it spits the sub out
  {
    auto& d = def("macrophage", 170, 56, 30, 1500, "sub");
    d.drop = 1; d.noTouch = true;
    d.init = [](Enemy& e) { e.x = W + 100; e.st = 0; e.lungeT = 2.5f; e.leaveT = 13; e.sw = 0; };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) {
        bool leave = e.t > e.leaveT || p.dead;
        float tx = leave ? -400 : std::min(W - 90, p.x + 230), ty = p.dead ? e.y : p.y;
        e.x += U::clamp(tx - e.x, -150 * dt, 150 * dt);
        e.y += (ty - e.y) * std::min(1.f, dt * 1.1f); e.y = safeY(e.y, 34, e.x);
        e.sw = std::max(0.f, e.sw - dt * 2);
        e.lungeT -= dt;
        if (!leave && e.lungeT <= 0 && e.x < W - 40) { e.st = 2; e.lt = 0; A::sfx("charge"); }
      } else if (e.st == 2) {
        // swells, then shoots forward with its mouth open
        e.lt += dt;
        if (e.lt < 0.5f) { e.sw = e.lt / 0.5f; e.y += ((p.dead ? e.y : p.y) - e.y) * std::min(1.f, dt * 3); }
        else if (e.lt < 1.15f) {
          e.x -= 620 * dt;
          if (!p.dead && !p.entering && p.inv <= 0 && hitE(e, p.x, p.y, p.r + 6)) {
            e.st = 1; e.ht = 0; e.over = true; hurt(26); p.inv = 1.3f;
            A::sfx("roar"); Fx::text(p.x, p.y - 50, "ENGULFED!", Rgb(255, 160, 160), 18);
          }
        } else { e.st = 0; e.lungeT = U::rand(2.6f, 3.6f); }
      } else {
        // the sub sits inside: its own shots hit the cell from within
        e.ht += dt; e.sw = 0.6f + std::sin(e.ht * 14) * 0.15f;
        if (p.dead) { e.st = 0; e.over = false; return; }
        p.x = e.x - 6; p.y = e.y; p.vx = p.vy = 0; p.inv = std::max(p.inv, 0.3f);
        if (e.ht > 1.3f) {
          e.st = 0; e.over = false; e.lungeT = 3.4f;
          p.x = std::max(60.f, e.x - 110); p.inv = 1.2f; A::sfx("bounce");
          splat(e.x - 60, e.y, 18);
        }
      }
    };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 46, rgbv(255, 220, 220)); Fx::explode(e.x, e.y, 34, Fx::tinted(Rgb(255, 200, 210))); A::sfx("boomBig"); };
    d.onDeath = [](Enemy& e) { if (e.st == 1) player.inv = 1; };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      float s = 1 + e.sw * 0.18f;
      ctx.save(); ctx.translate(e.x, e.y); ctx.scale(s, 1 + e.sw * 0.1f);
      if (e.st == 1) ctx.globalAlpha(0.82);
      Gfx::draw(ctx, "sub", 0, 0, 0, 1, white);
      ctx.restore();
    };
  }
  // swells as the viruses ripen inside; shot early it dies clean, too late it bursts into virions
  {
    auto& d = def("infected", 40, 32, 26, 500, "carrier");
    d.drop = 2;
    d.init = [](Enemy& e) { e.vx = -75; e.baseY = e.y; e.ripe = 5; e.sw = 0; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.4f) * 22;
      e.sw = std::min(1.f, e.t / e.ripe);
      e.rx = 32 * (1 + e.sw * 0.35f); e.ry = 26 * (1 + e.sw * 0.35f);
      if (e.sw >= 1 && e.x < W - 20) { e.ripened = true; killEnemy(e, false); }
    };
    d.onDeath = [](Enemy& e) {
      if (phase == BOSSDEATH) return;
      int n = e.ripened ? 8 : e.sw > 0.55f ? 4 : 0;
      for (int i = 0; i < n; i++) { float a = (float)i / n * U::TAU; spawn("virion", SO(e.x, e.y).ns().set([a](Enemy& v) { v.vx = std::cos(a) * 220; v.vy = std::sin(a) * 220; })); }
      if (e.byPlayer && !n) { Fx::text(e.x, e.y - 30, "CLEAN KILL", Rgb(140, 255, 160), 15); addScore(500, e.x, e.y); }
    };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 30, rgbv(160, 230, 80)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      float s = 1 + e.sw * 0.35f + (e.sw > 0.7f ? std::sin(e.t * 30) * 0.03f : 0);
      Gfx::draw(ctx, "carrier", e.x, e.y, std::sin(e.t * 1.4f) * 0.08f, s, white);
      ctx.comp(Comp::Lighter);
      Gfx::glowAt(ctx, Rgb(150, 255, 80), e.x, e.y, 30 + 30 * e.sw, 0.15f + 0.45f * e.sw * (0.7f + 0.3f * std::sin(e.t * 9)));
      ctx.comp(Comp::SourceOver);
    };
  }
  {
    auto& d = def("virion", 5, 12, 10, 60, "drone");
    d.init = [](Enemy& e) { if (e.vx == 0) e.vx = -200; };
    d.update = [](Enemy& e, float dt) {
      if (e.t > 0.5f && e.t < 5 && !player.dead) { float a = aim(e); e.vx += std::cos(a) * 300 * dt; e.vy += std::sin(a) * 300 * dt; }
      else if (e.t >= 5) e.vx -= 300 * dt;
      float sp = std::hypot(e.vx, e.vy), max = 230;
      if (sp > max) { e.vx *= max / sp; e.vy *= max / sp; }
      e.x += e.vx * dt; e.y += e.vy * dt;
      e.ang = std::atan2(e.vy, e.vx) - U::PI;
    };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 9, rgbv(200, 140, 255)); };
  }
  // Y-shaped proteins: they home in and stick to the hull, each one slows the sub until it falls off
  {
    auto& d = def("antibody", 6, 15, 15, 120, "antibody");
    d.noTouch = true;
    d.init = [](Enemy& e) { e.vx = -160; e.vy = 0; e.rot = U::rand(U::TAU); e.st = 0; };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) {
        if (!p.dead && e.t > 0.4f) { float a = aim(e); e.vx += std::cos(a) * 170 * dt; e.vy += std::sin(a) * 170 * dt; }
        float sp = std::hypot(e.vx, e.vy); if (sp > 210) { e.vx *= 210 / sp; e.vy *= 210 / sp; }
        e.x += e.vx * dt; e.y += e.vy * dt; e.rot += dt * 2.5f;
        if (e.t > 7) e.vx -= 200 * dt;
        if (!p.dead && !p.entering && p.inv <= 0 && hitE(e, p.x, p.y, p.r)) {
          e.st = 1; cling(e, p, 24); e.hold = 4.5f; p.anti++; A::sfx("hit");
          if (p.anti == 1) Fx::text(p.x, p.y - 46, "ANTIBODIES!", Rgb(220, 190, 255), 15);
        }
      } else if (e.st == 1) {
        if (p.dead) { e.dead = true; return; }
        e.x = p.x + e.ox; e.y = p.y + e.oy; e.rot = std::atan2(e.oy, e.ox) - U::PI / 2;
        e.hold -= dt;
        if (e.hold <= 0) { e.st = 2; e.over = false; p.anti = std::max(0, p.anti - 1); e.vx = -120; e.vy = U::rand(-60, 60); }
      } else { e.x += e.vx * dt; e.y += e.vy * dt; e.rot += dt * 4; }
    };
    d.onDeath = [](Enemy& e) { if (e.st == 1) player.anti = std::max(0, player.anti - 1); };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 8, rgbv(220, 200, 255)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "antibody", e.x, e.y, e.rot, 0.9f, white); };
  }
  // grows out of the vessel wall, opens and spits a fan of spores that drift with the blood
  {
    auto& d = def("polyp", 40, 20, 24, 400);
    d.rooted = true; d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 70; e.grow = 0; e.cyc = U::rand(0.4f, 1.0f); e.fr = 0; e.fired = false; e.wall = 0; place(e, 0); };
    d.update = [](Enemy& e, float dt) {
      e.x -= flow * dt;
      e.grow = std::min(1.f, e.grow + dt * 1.2f);
      // the bulb sits above the root: the hit box follows it out of the wall
      place(e, 52 * e.grow); e.wall = e.flip ? ceilAt(e.x) : floorAt(e.x);
      e.cyc += dt;
      float c = std::fmod(e.cyc, 3.2f);
      e.fr = c < 1.7f ? 0 : c < 2.15f ? 1 : c < 2.9f ? 2 : 1;
      if (c >= 2.15f && !e.fired && e.grow >= 1) {
        e.fired = true;
        if (canShoot(e)) {
          float mouthY = e.flip ? e.wall + 66 : e.wall - 66, base = e.flip ? U::PI / 2 : -U::PI / 2;
          float lean = U::clamp(U::angDiff(aimFrom(e.x, mouthY), base), -0.9f, 0.9f) * 0.5f;
          for (int k = -2; k <= 2; k++) eshot(e.x, mouthY, base + lean + k * 0.3f, U::rand(150, 190) * bmul(), EO().K("spore").Solid(0.9f).R(10).D(16).Drift(30));
          A::sfx("eshot2");
        }
      }
      if (c < 0.1f) e.fired = false;
    };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 22, rgbv(220, 90, 120)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      ctx.save(); ctx.translate(e.x, e.wall); if (e.flip) ctx.scale(1, -1);
      // rises out of the wall; the root stays buried
      std::string key = "polyp" + std::to_string(e.fr);
      const Img* im = Gfx::get(key);
      float h = im ? im->h : 126;
      ctx.translate(0, 12 + (1 - e.grow) * 100);
      Gfx::draw(ctx, key, 0, -h / 2, std::sin(e.t * 1.3f) * 0.04f, 1, white);
      if (e.fr > 0) {
        ctx.comp(Comp::Lighter);
        Gfx::glowAt(ctx, Rgb(170, 255, 90), 0, -h + 34, e.fr == 2 ? 34 : 20, 0.55f + 0.2f * std::sin(e.t * 12));
        ctx.comp(Comp::SourceOver);
      }
      ctx.restore();
    };
  }
  // red blood cells: harmless, they push the sub aside and soak up shots from both sides
  {
    auto& d = def("rbc", 5, 20, 20, 0);
    d.noDrop = true; d.noTouch = true; d.free = true;
    d.init = [](Enemy& e) {
      e.spr = U::pick(std::vector<std::string>{"rbc0", "rbc0", "rbc1", "rbc2"}); e.sc = U::rand(0.95f, 1.25f); e.rx = e.ry = 19 * e.sc;
      e.vx = -scroll - U::rand(50, 110); e.rot = U::rand(U::TAU); e.vr = U::rand(-1.5f, 1.5f); e.baseY = e.y; e.ph = U::rand(U::TAU); e.hp = 5;
    };
    d.update = [](Enemy& e, float dt) {
      e.x += (e.vx - dil * 120) * dt; e.y = e.baseY + std::sin(e.t * 1.3f + e.ph) * 12; e.rot += e.vr * dt;
      Player& p = player;
      if (!p.dead && !p.entering) {
        float dx = p.x - e.x, dy = p.y - e.y, dd = std::hypot(dx, dy), m = e.rx + p.r + 8;
        if (dd < m && dd > 0.1f) { p.x += dx / dd * (m - dd) * 0.6f; p.y += dy / dd * (m - dd) * 0.6f; }
      }
      for (int j = (int)eb.size() - 1; j >= 0; j--) {
        EShot& b = eb[j];
        if (U::dist2(b.x, b.y, e.x, e.y) < (b.o.r + e.rx) * (b.o.r + e.rx)) {
          Fx::hitSpark(b.x, b.y, Rgb(255, 140, 150), 2); eb.erase(eb.begin() + j);
          e.hp -= 2; e.flash = 0.06f; if (e.hp <= 0) killEnemy(e, false);
        }
      }
    };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 14); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, e.spr, e.x, e.y, e.rot, e.sc, white); };
  }
  // plaque crawlers creep along the wall and leap at the sub when it passes over them
  {
    auto& d = def("crawler", 26, 26, 15, 350, "crab");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 50; e.st = 0; if (e.side == NOSIDE) e.side = FLOOR; place(e, 16); e.cool = 0.6f; };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) {
        e.x -= (flow + 40) * dt; place(e, 16 + std::fabs(std::sin(e.t * 12)) * 2);
        e.cool -= dt;
        // the sub above (or below): jump at where it will be
        if (e.cool <= 0 && !p.dead && std::fabs(p.x - e.x) < 170 && e.x < W - 30) {
          const float T = 0.55f;
          float tx = p.x + p.vx * T, ty = p.y + p.vy * T;
          e.vx = (tx - e.x) / T - flow * 0.3f; e.vy = (ty - e.y) / T; e.st = 1; e.flipped = e.flip;
          A::sfx("dart");
        }
      } else {
        e.x += e.vx * dt; e.y += e.vy * dt; e.ang += dt * 9 * (e.vx < 0 ? -1 : 1);
        if (e.y > floorAt(e.x) - 8 || e.y < ceilAt(e.x) + 8 || e.t > 4) killEnemy(e, false);
      }
    };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 16, rgbv(230, 190, 80)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      ctx.save(); ctx.translate(e.x, e.y); if (e.flipped >= 0 ? e.flipped == 1 : e.flip) ctx.scale(1, -1);
      Gfx::draw(ctx, "crab", 0, 0, e.st ? e.ang : 0, 1, white);
      ctx.restore();
    };
  }
  // swims against the flow in a corkscrew and leaves clouds of toxin behind
  {
    auto& d = def("flagellate", 18, 20, 14, 250, "squid");
    d.init = [](Enemy& e) { e.vx = -140; e.baseY = e.y; e.dropT = 0.6f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = safeY(e.baseY + std::sin(e.t * 2.6f) * 70, 20, e.x);
      e.ang = U::PI + std::cos(e.t * 2.6f) * 0.5f;
      e.dropT -= dt;
      if (e.dropT <= 0 && canShoot(e)) { e.dropT = 0.55f; eshot(e.x + 20, e.y, 0, 30, EO().K("spore").Solid(0.75f).R(9).D(12).Drift(-10).Spin(1.5f)); }
    };
    d.burst = [](Enemy& e) { splat(e.x, e.y, 14, rgbv(120, 220, 200)); };
  }
}

/* ---------- the Clotmother ----------
   A clot that plugs the vessel from wall to wall. Its nanite core sits in a hollow, shielded by five plates of clotted
   blood. Shot away, a plate grows back – faster when the clot is hurt – and platelets fly in to mend it.
   The core is the only weak point. When hurt the clot grows into the vessel with every heartbeat. */
struct Clot : Boss {
  struct Plate { int i; float a, hp = 70, max = 70, grow = 1, regrow = 0, rot, flash = 0; std::string spr; bool called = false; };
  struct Lash { float x, y, a, t = 0; bool hit = false; };
  std::vector<Plate> plates;
  std::vector<Lash> lashes;
  Clot() {
    name = "THE CLOTMOTHER"; call = "Warning! The Clotmother is closing in!"; hp = maxHp = 1700; x = W + 470; cx = W - 140; bonus = 25000; rooted = true;
    y = H / 2;
    for (int i = 0; i < 5; i++) { Plate p; p.i = i; p.a = U::PI + (i - 2) * 0.4f; p.spr = "clotPlate" + std::to_string(i % 3); p.rot = (i - 2) * 0.3f; plates.push_back(p); }
  }
  Circ core() override { return {x - 92, y - 62 + std::sin(t * 0.9f) * 6, 38}; }
  Circ platePos(const Plate& pl) { Circ c = core(); float w = 1 + Gfx::beat(G::t) * 0.04f; return {c.x + std::cos(pl.a) * 128 * w, c.y + std::sin(pl.a) * 112 * w, 44}; }
  Bounds bounds() override { return {x - 40, y, 150, 260}; }
  Hit test(float px, float py, float r) override {
    if (dying) return Hit();
    for (auto& pl : plates) if (pl.grow > 0.5f && circHit(platePos(pl), px, py, r)) return part(&pl);
    Circ c = core();
    if (circHit(c, px, py, r)) return weak();
    // the hollow in front of the core is open: shots there fly on to the core
    if (std::fabs(py - c.y) < c.r + r && px < c.x) return Hit();
    if (px > x - 175 + std::sin(py * 0.03f + t) * 10) return armor();
    return Hit();
  }
  void hitPart(void* pp, float dmg, float hx, float hy) override {
    Plate& pl = *(Plate*)pp;
    pl.hp -= dmg; pl.flash = 0.06f; Fx::hitSpark(hx, hy, Rgb(255, 170, 170), 2); A::sfx("hit");
    if (pl.hp <= 0) {
      Circ P = platePos(pl);
      pl.grow = 0; pl.hp = 0; pl.regrow = hp < maxHp * 0.5f ? 3.5f : 7; pl.called = false;
      splat(P.x, P.y, 36); Fx::explode(P.x, P.y, 16, Fx::tinted(Rgb(220, 40, 60)));
      addScore(200, P.x, P.y);
    }
  }
  bool touch(const Player& p) override {
    if (p.x > x - 185) return true;
    for (auto& pl : plates) if (pl.grow > 0.5f && circHit(platePos(pl), p.x, p.y, p.r)) return true;
    return false;
  }
  // fibrin lash: a pale line shows where it will strike, then a strand whips along it
  void lash(float ox, float oy, float ang) { lashes.push_back({ox, oy, ang}); A::sfx("charge"); }
  void lashUpdate(float dt) {
    Player& p = player;
    for (auto& l : lashes) {
      l.t += dt;
      if (l.t > 0.65f && l.t < 1.0f && !l.hit && !p.dead) {
        float dx = std::cos(l.a), dy = std::sin(l.a), px = p.x - l.x, py = p.y - l.y, along = px * dx + py * dy;
        if (along > 0 && std::fabs(px * dy - py * dx) < 12 + p.r) { l.hit = true; hurt(22); p.glue = std::max(p.glue, 1.0f); }
      }
      if (std::fabs(l.t - 0.65f) < dt) A::sfx("laser");
    }
    lashes.erase(std::remove_if(lashes.begin(), lashes.end(), [](const Lash& l) { return l.t >= 1.05f; }), lashes.end());
  }
  void glob(float fx, float fy) {
    Player& p = player;
    float T = U::rand(1.0f, 1.3f), g = 300;
    float tx = p.x + U::rand(-40, 40), ty = p.y + U::rand(-30, 30);
    float vx = (tx - fx) / T, vy = (ty - fy - 0.5f * g * T * T) / T;
    eshotV(fx, fy, vx, vy, EO().K("clotglob").Solid(1).R(13).Gr(g).Spin(3).D(14).Hit([] { player.glue = 1.8f; Fx::text(player.x, player.y - 44, "STUCK!", Rgb(255, 140, 140), 15); }));
  }
  void update(float dt) override {
    t += dt;
    for (auto& pl : plates) {
      if (pl.flash > 0) pl.flash -= dt;
      if (pl.grow < 1) {
        if (pl.grow > 0 || (pl.regrow -= dt) <= 0) {
          pl.grow = std::min(1.f, pl.grow + dt / 1.4f);
          if (pl.grow >= 0.5f && pl.hp < pl.max * 0.5f) pl.hp = pl.max * 0.5f;
          if (pl.grow >= 1) pl.hp = pl.max;
        }
      }
    }
    bool P2 = hp < maxHp * 0.5f;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.9f); if (x < cx + 6) entered = true; }
    else {
      // when hurt it grows into the vessel with each heartbeat, up to a limit
      if (P2) cx = std::max(W - 300, cx - dil * 14 * dt);
      x += (cx + dil * 8 - x) * std::min(1.f, dt * 4);
    }
    lashUpdate(dt);
    if (dying || !entered) return;
    // the heartbeat drives the sub towards the clot
    Player& p = player;
    if (!p.dead) {
      p.x += dil * (P2 ? 110 : 60) * dt;
      if (touch(p)) p.x -= 40;
    }
    if (atk < 0) { cool -= dt; if (cool <= 0) { atk = step++ % (P2 ? 4 : 3); atkT = 0; n = 0; nt = 0; } return; }
    atkT += dt; nt -= dt;
    Circ c = core();
    if (atk == 0) {
      // clot spit: lobbed globs that stick to the hull
      if (nt <= 0) {
        nt = P2 ? 0.45f : 0.6f; n++;
        if (canShoot(x - 200)) { glob(x - 170, U::rand(150, 260)); glob(x - 170, U::rand(420, 560)); A::sfx("eshot2"); }
        if (n >= (P2 ? 4 : 3)) endAtk(*this, 1.3f);
      }
    } else if (atk == 1) {
      // fibrin lashes aimed where the sub is heading
      if (nt <= 0) {
        nt = P2 ? 0.45f : 0.65f; n++;
        float ox = x - 180, oy = U::random() < 0.5f ? U::rand(140, 240) : U::rand(440, 560), T = 0.6f;
        float tx = p.x + p.vx * T * 0.5f, ty = p.y + p.vy * T * 0.5f;
        lash(ox, oy, std::atan2(ty - oy, tx - ox));
        if (n >= (P2 ? 4 : 3)) endAtk(*this, 1.4f);
      }
    } else if (atk == 2) {
      // calls platelets: they mend broken plates or ram the sub
      if (nt <= 0) {
        nt = 0.3f; n++;
        spawn("platelet", SO(x - 150, U::random() < 0.5f ? U::rand(120, 220) : U::rand(480, 580)).ns());
        if (n >= (P2 ? 6 : 4)) endAtk(*this, 1.5f);
      }
    } else if (atk == 3) {
      // spore burst from the core: slow spores that drift with the blood
      if (nt <= 0) {
        nt = 0.7f; n++;
        for (int k = 0; k < 10; k++) eshot(c.x - 20, c.y, U::PI / 2 + k / 9.f * U::PI + n * 0.12f, 150, EO().K("spore").Solid(0.85f).R(10).D(16).Drift(20));
        A::sfx("eshot2");
        if (n >= 2) endAtk(*this, 1.3f);
      }
    }
  }
  void draw(Canvas& ctx) override {
    float bt = Gfx::beat(G::t);
    Circ c = core();
    // the clot: swells a little with every beat
    ctx.save(); ctx.translate(x, y); ctx.scale(1 + bt * 0.025f, 1);
    Gfx::boss(ctx, "clotMass", 0, 0, 0.5f, 0.5f, 1, flash);
    ctx.restore();
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(160, 255, 80), c.x, c.y, 90, 0.25f + 0.15f * bt);
    ctx.comp(Comp::SourceOver);
    Gfx::boss(ctx, "clotCore", c.x, c.y, 0.5f, 0.5f, 0.82f + bt * 0.05f, flash);
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(200, 255, 120), c.x + 2, c.y + 2, 18, 0.7f + 0.3f * std::sin(t * 7), true);
    ctx.comp(Comp::SourceOver);
    for (auto& pl : plates) {
      if (pl.grow <= 0) continue;
      Circ P = platePos(pl);
      float s = 0.3f + 0.62f * pl.grow;
      float ga = std::min(1.f, 0.4f + pl.grow);
      ctx.globalAlpha(ga);
      float rot = pl.rot + std::sin(t * 1.5f + pl.i) * 0.05f;
      const Img* sh = Gfx::dark(pl.spr, 0.85f);
      // a dark shadow and a pale rim lift the plates off the clot behind them
      if (sh) {
        ctx.save(); ctx.globalAlpha(ga * 0.45f); ctx.translate(P.x + 6, P.y + 8); ctx.rotate(rot); ctx.smoothing(false);
        ctx.drawImage(*sh, -sh->w * s / 2 * 1.08f, -sh->h * s / 2 * 1.08f, sh->w * s * 1.08f, sh->h * s * 1.08f);
        ctx.restore();
      }
      ctx.comp(Comp::Lighter);
      Gfx::glowAt(ctx, Rgb(255, 200, 170), P.x, P.y, 52 * s, 0.12f + 0.08f * std::sin(t * 3 + pl.i));
      ctx.comp(Comp::SourceOver);
      // (glowAt leaves the alpha at 1, as in the original: the plate itself is drawn opaque)
      Gfx::draw(ctx, pl.spr, P.x, P.y, rot, s);
      if (pl.flash > 0) Gfx::draw(ctx, pl.spr, P.x, P.y, rot, s, true, 0.3f);
      // a hurt plate glows from inside where it is torn
      if (pl.grow >= 1 && pl.hp < pl.max * 0.7f) {
        float k = 1 - pl.hp / pl.max;
        ctx.comp(Comp::Lighter);
        Gfx::glowAt(ctx, Rgb(255, 90, 60), P.x - 10, P.y, 30 * s, 0.25f + 0.4f * k * (0.7f + 0.3f * std::sin(t * 14)));
        ctx.comp(Comp::SourceOver);
      }
      ctx.globalAlpha(1);
    }
  }
  // drawn in front of the vessel wall: the lashes
  void drawFront(Canvas& ctx) override {
    for (auto& l : lashes) {
      const float len = 1400;
      float ex = l.x + std::cos(l.a) * len, ey = l.y + std::sin(l.a) * len;
      if (l.t < 0.65f) {
        ctx.strokeStyle(rgba(255, 230, 200, 0.12f + 0.25f * std::fabs(std::sin(l.t * 24)))); ctx.lineWidth(2); ctx.lineDash({10, 8});
        ctx.beginPath(); ctx.moveTo(l.x, l.y); ctx.lineTo(ex, ey); ctx.stroke(); ctx.lineDash({});
      } else {
        float k = 1 - (l.t - 0.65f) / 0.4f, nx = -std::sin(l.a), ny = std::cos(l.a);
        ctx.lineCap(BL_STROKE_CAP_ROUND);
        for (int pass = 0; pass < 2; pass++) {
          ctx.strokeStyle(pass == 0 ? "rgba(70,10,20,0.9)" : "rgba(240,215,180,0.95)");
          ctx.lineWidth(pass == 0 ? 14 * k + 4 : 7 * k + 2);
          ctx.beginPath();
          for (int i = 0; i <= 28; i++) {
            float u = i / 28.f, wob = std::sin(u * 22 - l.t * 40) * 6 * k * u;
            float px = l.x + std::cos(l.a) * len * u + nx * wob, py = l.y + std::sin(l.a) * len * u + ny * wob;
            if (i) ctx.lineTo(px, py); else ctx.moveTo(px, py);
          }
          ctx.stroke();
        }
        ctx.lineCap(BL_STROKE_CAP_BUTT);
      }
    }
  }
};

// a platelet called by the Clotmother (or shed by a megakaryocyte): it mends a broken plate, or rams the sub
static void platelet() {
  auto& d = def("platelet", 8, 15, 13, 80, "platelet");
  d.noDrop = true;
  d.init = [](Enemy& e) { e.vx = -40; e.vy = U::rand(-120, 120); e.rot = U::rand(U::TAU); };
  d.update = [](Enemy& e, float dt) {
    Clot* b = dynamic_cast<Clot*>(boss.get());
    Clot::Plate* pl = nullptr;
    if (b && !b->dying) {
      for (auto& k : b->plates) if (k.grow < 0.5f && !k.called) { pl = &k; break; }
      if (!pl) for (auto& k : b->plates) if (k.grow < 0.5f) { pl = &k; break; }
    }
    float tx, ty;
    if (pl) { Circ c = b->platePos(*pl); tx = c.x; ty = c.y; }
    else if (player.dead) { tx = -100; ty = e.y; }
    else { tx = player.x; ty = player.y; }
    float a = std::atan2(ty - e.y, tx - e.x);
    e.vx += std::cos(a) * 420 * dt; e.vy += std::sin(a) * 420 * dt;
    float sp = std::hypot(e.vx, e.vy); if (sp > 210) { e.vx *= 210 / sp; e.vy *= 210 / sp; }
    e.x += e.vx * dt; e.y += e.vy * dt; e.rot += dt * 3;
    if (pl && U::dist2(e.x, e.y, tx, ty) < 30 * 30) {
      pl->grow = std::max(pl->grow, 0.5f); pl->hp = std::max(pl->hp, pl->max * 0.5f); pl->regrow = 0;
      e.dead = true; Fx::glow(tx, ty, 20, 46, Rgb(255, 220, 230), 0.3f); A::sfx("bounce");
    }
  };
  d.burst = [](Enemy& e) { splat(e.x, e.y, 10, Rgb(240, 220, 230)); };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "platelet", e.x, e.y, e.rot, 0.8f, white); };
}

static void patterns() {
  PAT["bacilliA"] = {4, [] { float y = U::rand(130, 300); for (int i = 0; i < 5; i++) q(i * 0.3f, [y] { spawn("bacillus", SO().Y(y).set([](Enemy& e) { e.amp = 40; })); }); }};
  PAT["bacilliB"] = {4, [] { float y = U::rand(400, 540); for (int i = 0; i < 5; i++) q(i * 0.3f, [y] { spawn("bacillus", SO().Y(y).set([](Enemy& e) { e.amp = 40; e.ph = U::PI; })); }); }};
  PAT["bacilliAB"] = {4.5f, [] { PAT["bacilliA"].run(); PAT["bacilliB"].run(); }};
  PAT["phages"] = {4.5f, [] { for (int i = 0; i < 2; i++) q(i * 1.2f, [] { spawn("phage", SO().Y(U::rand(160, H - 200))); }); }};
  PAT["cells"] = {5, [] {
    float y0 = U::rand(200, 460);
    for (int i = 0; i < 16; i++) q(i * 0.16f, [y0] { spawn("rbc", SO(W + 40, y0 + U::rand(-70, 70))); });
    q(1.2f, [y0] {
      spawn("bacillus", SO().Y(y0 - 20).set([](Enemy& e) { e.amp = 20; }));
      spawn("bacillus", SO().Y(y0 + 30).set([](Enemy& e) { e.amp = 20; }));
    });
  }};
  PAT["polyps"] = {5.5f, [] { for (int i = 0; i < 3; i++) q(i * 1.5f, [i] { spawn("polyp", SO().set([i](Enemy& e) { e.side = i % 2 && terr.ceil ? CEIL : FLOOR; })); }); }};
  PAT["infected"] = {6, [] { spawn("infected", SO().Y(U::rand(200, 330))); q(2.2f, [] { spawn("infected", SO().Y(U::rand(380, 500))); }); }};
  PAT["antibodies"] = {4.5f, [] {
    float y = U::rand(220, 480);
    for (int i = 0; i < 6; i++) q(i * 0.22f, [y, i] { spawn("antibody", SO(W + 30 + (i % 2) * 30, y + (i % 2 ? -1 : 1) * (20 + i * 12))); });
  }};
  PAT["crawlers"] = {4.5f, [] { for (int i = 0; i < 4; i++) q(i * 0.9f, [i] { spawn("crawler", SO().set([i](Enemy& e) { e.side = i % 2 && terr.ceil ? CEIL : FLOOR; })); }); }};
  PAT["macrophage"] = {8, [] { spawn("macrophage", SO().Y(U::rand(260, 420))); q(3, [] { PAT["darts"].run(); }); }};
  PAT["flagellates"] = {4.5f, [] { for (int i = 0; i < 3; i++) q(i * 0.8f, [] { spawn("flagellate", SO().Y(U::rand(170, H - 210))); }); }};
}

void initBody() {
  creatures();
  platelet();
  patterns();
  BOSSES["clot"] = [] { return std::unique_ptr<Boss>(new Clot()); };
  // the femoral artery and on up the aorta: a tube of vessel wall above and below, the heart beating in the walls
  Level lv;
  lv.name = "Bloodstream"; lv.song = "level1"; lv.theme = "blood"; lv.scroll = 72; lv.seed = 11; lv.boss = "clot"; lv.pulse = 1;
  lv.floor = {650, 70, 460}; lv.ceil = {88, 55, 420};
  lv.seq = {"bacilliA", "cells", "darts", "phages", "bacilliB", "polyps", "infected", "antibodies", "cells", "crawlers", "flagellates", "macrophage",
            "bacilliAB", "cells", "phages", "polyps", "antibodies", "infected", "crawlers", "darts", "cells", "flagellates", "macrophage", "bacilliA", "polyps"};
  LEVELS.push_back(lv);
}
}  // namespace G
