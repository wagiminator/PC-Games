// HELIX DIVER (native): stages 5-8 – the gut, the lymph node, the bone marrow and the brain (organs2.js).
// Peristaltic waves, swelling walls, bone struts and nerve impulses; the Biofilm (a colony that grows back),
// the Tribunal (three judges, one at a time), the Forge (vents only open when it overheats)
// and the Transmitter of Patch Zero (destroy it before the upload completes).
#include "audio.h"
#include "world.h"

namespace A = Audio;

namespace G {
static void sp(float x, float y, float size, Rgb rgb) { splat(x, y, size, rgb, Rgb(255, 220, 200)); }
static std::function<void()> glue(float s) { return [s] { player.glue = std::max(player.glue, s); }; }
static Side sideOf(int i) { return i % 2 && terr.ceil ? CEIL : FLOOR; }
// a whip-like strand: telegraphed by a dashed line, then it strikes
static void drawLash(Canvas& ctx, float x, float y, float a, float t, float len, Rgb col) {
  float ex = x + std::cos(a) * len, ey = y + std::sin(a) * len;
  if (t < 0.6f) {
    ctx.strokeStyle(rgba(col, 0.15f + 0.3f * std::fabs(std::sin(t * 24)))); ctx.lineWidth(2); ctx.lineDash({9, 8});
    ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(ex, ey); ctx.stroke(); ctx.lineDash({});
  } else {
    float k = std::max(0.f, 1 - (t - 0.6f) / 0.4f), nx = -std::sin(a), ny = std::cos(a);
    ctx.lineCap(BL_STROKE_CAP_ROUND);
    for (int pass = 0; pass < 2; pass++) {
      ctx.strokeStyle(pass == 0 ? rgba(40, 30, 10, 0.9f) : rgba(col, 0.95f)); ctx.lineWidth(pass == 0 ? 14 * k + 4 : 7 * k + 2); ctx.beginPath();
      for (int i = 0; i <= 24; i++) {
        float u = i / 24.f, wob = std::sin(u * 20 - t * 40) * 6 * k * u;
        float px = x + (ex - x) * u + nx * wob, py = y + (ey - y) * u + ny * wob;
        if (i) ctx.lineTo(px, py); else ctx.moveTo(px, py);
      }
      ctx.stroke();
    }
    ctx.lineCap(BL_STROKE_CAP_BUTT);
  }
}

/* ---------- narrowing walls: the gut squeezes in waves that travel towards the sub; the lymph node swells ---------- */
float periX = 0, swell = 0, glitch = 0;
float narrow(float wx) {
  if (!L) return 0;
  float n = 0;
  if (L->peri != 0) { float d = (wx - periX) / 170; n += std::exp(-d * d) * L->peri; }
  if (L->swell != 0) n += swell * L->swell;
  return n;
}

/* ---------- the gut ---------- */
static void gut() {
  // a tapeworm: its head hides behind its segments – shoot them away first
  {
    auto& d = def("tapehead", 90, 26, 18, 1200, "g_tapehead");
    d.free = true;
    d.init = [](Enemy& e) { e.vx = -120 * bmul(); e.baseY = e.y; e.hist.clear(); e.segs.clear(); };
    d.update = [](Enemy& e, float dt) {
      if (e.t < 0) { e.hidden = true; return; }
      e.hidden = false;
      e.x += e.vx * dt;
      if (e.x < W * 0.35f && e.t < 9) e.vx = std::fabs(e.vx) * 0.6f;
      if (e.x > W - 60 && e.vx > 0) e.vx = -std::fabs(e.vx);
      if (e.t > 12) e.vx = -260;
      float py = e.y;
      e.y = safeY(e.baseY + std::sin(e.t * 1.8f) * 140, 24, e.x);
      // the heading of the head, smoothed: it always looks where it is going
      float hd = std::atan2((e.y - py) / std::max(dt, 1e-3f), e.vx);
      e.hdg = std::isnan(e.hdg) ? hd : e.hdg + U::angDiff(hd, e.hdg) * std::min(1.f, dt * 8);
      e.hist.insert(e.hist.begin(), {e.x, e.y});
      if (e.hist.size() > 120) e.hist.pop_back();
      int alive = 0;
      for (auto& s : e.segs) if (!s->dead) alive++;
      e.armored = alive > 2;
    };
    d.blocks = [](Enemy& e, float, float) { return e.armored; };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 30, Rgb(240, 225, 200)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      // the picture looks left: going left it is turned, going right it is mirrored
      float h = std::isnan(e.hdg) || e.hdg == 0 ? U::PI : e.hdg;
      ctx.save(); ctx.translate(e.x, e.y);
      if (std::cos(h) < 0) ctx.rotate(h - U::PI); else { ctx.rotate(h); ctx.scale(-1, 1); }
      Gfx::draw(ctx, "g_tapehead", 0, 0, 0, 1, white && !e.armored);
      ctx.restore();
      if (e.armored) { ctx.strokeStyle("rgba(255,240,200,0.35)"); ctx.lineWidth(2); ctx.beginPath(); ctx.arc(e.x, e.y, 30, 0, U::TAU); ctx.stroke(); }
    };
  }
  {
    auto& d = def("tapeseg", 22, 20, 14, 120, "g_tapeseg");
    d.free = true;
    d.update = [](Enemy& e, float dt) {
      Enemy* h = e.headE.get();
      if (!h || h->dead) { if (e.vx == 0) e.vx = -60; e.vx -= 40 * dt; e.x += e.vx * dt; e.y += std::sin(e.t * 4) * 30 * dt; e.ang += dt; return; }
      int k = std::min((int)h->hist.size() - 1, (e.idx + 1) * 7);
      if (k >= 0) { Pt p = h->hist[k]; e.ang = std::atan2(p.y - e.y, p.x - e.x); e.x = p.x; e.y = p.y; }
      e.hidden = h->hidden;
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 16, Rgb(240, 225, 200)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "g_tapeseg", e.x, e.y, e.ang, 0.8f, white); };
  }
  // salmonella: run and tumble – it dashes, stops, turns towards the sub and dashes again
  {
    auto& d = def("salmo", 16, 22, 10, 220, "g_salmo");
    d.init = [](Enemy& e) { e.vx = -300; e.vy = 0; e.runT = 0.6f; e.runs = 0; };
    d.update = [](Enemy& e, float dt) {
      e.runT -= dt;
      if (e.runT <= 0) {
        if (e.runs < 3 && !player.dead) { e.runs++; float a = aim(e) + U::rand(-0.25f, 0.25f); e.vx = std::cos(a) * 420 * bmul(); e.vy = std::sin(a) * 420 * bmul(); e.runT = 0.7f; }
        else { e.vx = -350; e.vy = 0; e.runT = 99; }
      }
      if (e.runT < 0.3f && e.runs < 3) { e.vx *= 0.9f; e.vy *= 0.9f; }
      e.x += e.vx * dt; e.y = safeY(e.y + e.vy * dt, 12, e.x); e.ang = std::atan2(e.vy, e.vx) - U::PI;
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 14, Rgb(255, 140, 60)); };
  }
  // rotavirus: rolls along the wall and throws a ring of shots
  {
    auto& d = def("rota", 30, 22, 22, 400, "g_rota");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 40; if (e.side == NOSIDE) e.side = FLOOR; place(e, 22); e.fireT = U::rand(1, 2); };
    d.update = [](Enemy& e, float dt) {
      e.x -= (flow + 170 * bmul()) * dt; place(e, 22); e.ang -= dt * 8 * (e.flip ? -1 : 1);
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) { e.fireT = 2.2f / bmul(); ring(e.x, e.y, 6 + lvl(), 190 * bmul(), e.t, EO().K("e_violet")); A::sfx("eshot"); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 20, Rgb(120, 200, 200)); };
  }
  // goblet cells spray arcs of mucus that glue the sub
  {
    auto& d = def("goblet", 40, 22, 24, 450, "g_goblet");
    d.rooted = true; d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 60; if (e.side == NOSIDE) e.side = FLOOR; place(e, 30); e.fireT = 0.8f; };
    d.update = [](Enemy& e, float dt) {
      e.x -= flow * dt; place(e, 30);
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) {
        e.fireT = 1.8f / bmul();
        Player& p = player;
        float up = e.flip ? 1.f : -1.f;
        for (int k = 0; k < 4; k++) {
          float T = U::rand(0.9f, 1.3f), g = 360 * -up * -1;
          float vx = (p.x - e.x) / T + U::rand(-60, 60), vy = (p.y - e.y - 0.5f * g * T * T) / T;
          eshotV(e.x, e.y + up * 20, vx, vy, EO().K("g_mucus").Solid(0.5f).R(10).Gr(g).D(8).Hit(glue(1.4f)));
        }
        A::sfx("eshot2");
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(230, 200, 120)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { float base = e.flip ? ceilAt(e.x) : floorAt(e.x); ctx.save(); ctx.translate(e.x, base); if (e.flip) ctx.scale(1, -1); Gfx::draw(ctx, "g_goblet", 0, -34, 0, 1, white); ctx.restore(); };
  }
  // a dormant spore: if it is not destroyed in time it germinates into three fast bacteria
  {
    auto& d = def("gspore", 26, 22, 16, 300, "g_spore");
    d.init = [](Enemy& e) { e.vx = -80; e.baseY = e.y; e.germ = 4; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 2) * 10; e.ang = std::sin(e.t * 3) * 0.2f;
      if (e.t > e.germ - 1) e.ang = std::sin(e.t * 40) * 0.15f;
      if (e.t > e.germ && e.x < W) { e.germed = true; killEnemy(e, false); }
    };
    d.onDeath = [](Enemy& e) { if (e.germed && phase != BOSSDEATH) for (int i = -1; i <= 1; i++) spawn("salmo", SO(e.x, e.y + i * 20).ns()); };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 18, Rgb(200, 120, 40)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      Gfx::draw(ctx, "g_spore", e.x, e.y, e.ang, 1, white);
      float k = std::min(1.f, e.t / e.germ);
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 150, 40), e.x, e.y, 24 + 20 * k, 0.2f + 0.5f * k); ctx.comp(Comp::SourceOver);
    };
  }
  // friendly gut flora: they eat enemy shots – shooting them costs points
  {
    auto& d = def("lacto", 6, 20, 9, 0, "g_lacto");
    d.noDrop = true; d.noTouch = true; d.free = true;
    d.init = [](Enemy& e) { e.vx = -scroll - U::rand(20, 60); e.baseY = e.y; e.ph = U::rand(U::TAU); };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.5f + e.ph) * 20; e.ang = std::sin(e.t * 2 + e.ph) * 0.3f;
      for (int j = (int)eb.size() - 1; j >= 0; j--) { EShot& b = eb[j]; if (U::dist2(b.x, b.y, e.x, e.y) < (b.o.r + 24) * (b.o.r + 24)) { Fx::glow(b.x, b.y, 8, 20, Rgb(140, 255, 120), 0.25f); eb.erase(eb.begin() + j); } }
    };
    d.onDeath = [](Enemy& e) { if (e.byPlayer) { run.score = std::max(0.0, run.score - 300); Fx::text(e.x, e.y - 24, "FRIENDLY FIRE -300", Rgb(255, 120, 120), 14); A::sfx("deny"); } };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 12, Rgb(140, 230, 90)); };
  }
  PAT["tapeworm"] = {7, [] {
    float y = U::rand(220, 460);
    EP h = spawn("tapehead", SO(W + 60, y));
    for (int i = 0; i < 8 + lvl(); i++) { EP s = spawn("tapeseg", SO(W + 60 + i * 30.f, y).ns().set([i, h](Enemy& c) { c.idx = i; c.headE = h; })); h->segs.push_back(s); }
  }};
  PAT["salmonella"] = {4, [] { for (int i = 0; i < more(3); i++) q(i * 0.5f, [] { spawn("salmo", SO().Y(U::rand(150, H - 190))); }); }};
  PAT["rotavirus"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.1f, [i] { spawn("rota", SO().set([i](Enemy& e) { e.side = sideOf(i); })); }); }};
  PAT["goblets"] = {5, [] { for (int i = 0; i < more(2); i++) q(i * 1.4f, [i] { spawn("goblet", SO().set([i](Enemy& e) { e.side = sideOf(i); })); }); }};
  PAT["spores"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 0.9f, [] { spawn("gspore", SO().Y(U::rand(170, H - 210))); }); }};
  PAT["flora"] = {5, [] {
    for (int i = 0; i < 8; i++) q(i * 0.3f, [] { spawn("lacto", SO(W + 40, U::rand(160, H - 200))); });
    q(1.2f, [] { PAT["salmonella"].run(); });
  }};
}

/* ---------- the lymph node ---------- */
static void lymph() {
  // killer T cell: locks on with a red line, then charges along it
  {
    auto& d = def("tcell", 40, 26, 26, 500, "y_tcell");
    d.init = [](Enemy& e) { e.vx = -100; e.st = 0; e.lockT = U::rand(0.6f, 1.2f); };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) { e.x += e.vx * dt; e.y += std::sin(e.t * 2) * 30 * dt; e.lockT -= dt; if (e.lockT <= 0 && e.x < W - 40 && !p.dead) { e.st = 1; e.lt = 0; A::sfx("charge"); } }
      else if (e.st == 1) { e.lt += dt; e.a = aim(e); if (e.lt > 0.9f) { e.st = 2; e.vx = std::cos(e.a) * 620 * bmul(); e.vy = std::sin(e.a) * 620 * bmul(); A::sfx("dart"); } }
      else { e.x += e.vx * dt; e.y += e.vy * dt; if (e.y > floorAt(e.x) - 10 || e.y < ceilAt(e.x) + 10) { e.st = 0; e.lockT = 1.4f; e.vx = -100; e.y = safeY(e.y, 30, e.x); } }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(240, 240, 250)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      if (e.st == 1) { ctx.strokeStyle(rgba(255, 40, 40, 0.3f + 0.5f * std::fabs(std::sin(e.lt * 20)))); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(e.x, e.y); ctx.lineTo(e.x + std::cos(e.a) * 1400, e.y + std::sin(e.a) * 1400); ctx.stroke(); }
      Gfx::draw(ctx, "y_tcell", e.x, e.y, e.t * 2, 1, white);
    };
  }
  // B cell: a factory of antibodies
  {
    auto& d = def("bcell", 70, 32, 26, 700, "y_bcell");
    d.init = [](Enemy& e) { e.vx = -70; e.baseY = e.y; e.fireT = 1.4f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; if (e.x < W * 0.7f && e.t < 9) e.vx = U::lerp(e.vx, -10, dt); else if (e.t >= 9) e.vx -= 50 * dt;
      e.y = e.baseY + std::sin(e.t) * 30;
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) { e.fireT = 2.8f / bmul(); for (int k = 0; k < 3; k++) spawn("antibody", SO(e.x - 30, e.y + (k - 1) * 30.f).ns()); A::sfx("eshot2"); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 28, Rgb(220, 200, 240)); };
  }
  // dendritic cell: its long arms sweep round like blades
  {
    auto& d = def("dendrite", 50, 22, 22, 600, "y_dendrite");
    d.init = [](Enemy& e) { e.vx = -90; e.baseY = e.y; e.spin = (U::random() < 0.5f ? -1 : 1) * 1.6f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 0.8f) * 60; e.ang += e.spin * dt;
      Player& p = player;
      if (!p.dead) for (int k = 0; k < 4; k++) { float a = e.ang + k * U::PI / 2; if (segDist(p.x, p.y, e.x, e.y, e.x + std::cos(a) * 80, e.y + std::sin(a) * 80) < 8 + p.r) { hurt(18); break; } }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 24, Rgb(230, 210, 250)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      ctx.lineCap(BL_STROKE_CAP_ROUND);
      for (int k = 0; k < 4; k++) {
        float a = e.ang + k * U::PI / 2;
        ctx.strokeStyle("rgba(90,60,110,0.9)"); ctx.lineWidth(8); ctx.beginPath(); ctx.moveTo(e.x, e.y);
        ctx.quadraticCurveTo(e.x + std::cos(a + 0.3f) * 50, e.y + std::sin(a + 0.3f) * 50, e.x + std::cos(a) * 80, e.y + std::sin(a) * 80); ctx.stroke();
        ctx.strokeStyle("rgba(235,215,250,0.95)"); ctx.lineWidth(3); ctx.stroke();
      }
      ctx.lineCap(BL_STROKE_CAP_BUTT);
      Gfx::draw(ctx, "y_dendrite", e.x, e.y, e.ang, 0.8f, white);
    };
  }
  // natural killer: creeps up invisible, appears next to the sub and lets go a ring of perforin
  {
    auto& d = def("nk", 34, 24, 24, 600, "y_nk");
    d.init = [](Enemy& e) { e.vx = -140; e.st = 0; e.hidden = true; };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) {
        e.hidden = true;
        if (!p.dead) { e.x += (p.x + 150 - e.x) * std::min(1.f, dt * 0.9f); e.y += (p.y - e.y) * std::min(1.f, dt * 1.2f); }
        if (U::random() < dt * 8) Fx::spark(e.x + U::rand(-20, 20), e.y + U::rand(-20, 20), 0, 0, 0.3f, 1, Rgb(180, 180, 200), 1);
        if (e.t > 1.6f) { e.st = 1; e.hidden = false; e.st1 = 0; Fx::glow(e.x, e.y, 20, 60, Rgb(255, 255, 255), 0.3f); A::sfx("charge"); }
      } else {
        e.st1 += dt;
        if (e.st1 > 0.5f && !e.fired) { e.fired = true; if (canShoot(e)) { for (int k = 0; k < 10; k++) eshot(e.x, e.y, k / 10.f * U::TAU, 240 * bmul(), EO().K("y_perf").Solid(0.8f).R(7).Rot()); A::sfx("eshot2"); } }
        if (e.st1 > 2.4f) e.vx -= 200 * dt;
        e.x += std::min(0.f, e.vx) * dt * (e.st1 > 2.4f ? 1 : 0);
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(200, 200, 220)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { if (!e.hidden) Gfx::draw(ctx, "y_nk", e.x, e.y, 0, 1, white); };
  }
  // mast cell: bursts in a cloud of histamine – the walls swell up for a while
  {
    auto& d = def("mast", 30, 26, 26, 400, "y_mast");
    d.init = [](Enemy& e) { e.vx = -90; e.baseY = e.y; };
    d.update = [](Enemy& e, float dt) { e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.3f) * 25; if (!player.dead && U::dist2(e.x, e.y, player.x, player.y) < 120 * 120) killEnemy(e, false); };
    d.onDeath = [](Enemy& e) {
      if (phase == BOSSDEATH) return;
      swell = 1; Fx::text(W / 2, 120, "HISTAMINE!", Rgb(220, 160, 255), 18);
      for (int k = 0; k < 8; k++) eshot(e.x, e.y, k / 8.f * U::TAU + 0.2f, 150, EO().K("y_hist").Solid(0.7f).R(9).D(12).Drift(30));
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 26, Rgb(190, 120, 240)); };
  }
  // neutrophil: casts nets of DNA that hang in the lymph and trap the sub
  {
    auto& d = def("neutro", 40, 26, 26, 500, "y_neutro");
    d.init = [](Enemy& e) { e.vx = -110; e.baseY = e.y; e.fireT = 1.2f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.6f) * 40;
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) {
        e.fireT = 2.6f / bmul();
        float a = aim(e);
        eshotV(e.x, e.y, std::cos(a) * 200, std::sin(a) * 200, EO().K("y_net").Solid(0.5f).R(14).Spin(2).D(6).Hit([] { spawn("netTrap", SO(player.x, player.y).ns()); }));
        A::sfx("eshot");
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 24, Rgb(230, 220, 250)); };
  }
  {
    auto& d = def("netTrap", 1, 60, 60, 0);
    d.hazard = true; d.free = true;
    d.init = [](Enemy& e) { e.life = 3; };
    d.update = [](Enemy& e, float dt) { e.x -= flow * 0.5f * dt; e.life -= dt; Player& p = player; if (!p.dead && hitE(e, p.x, p.y, 0)) p.glue = std::max(p.glue, 0.3f); if (e.life <= 0) e.dead = true; };
    d.draw = [](Canvas& ctx, Enemy& e, bool) { ctx.globalAlpha(std::min(1.f, e.life) * 0.8f); Gfx::draw(ctx, "y_net", e.x, e.y, e.t * 0.3f, 1.5f); ctx.globalAlpha(1); };
  }
  PAT["tcells"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 0.8f, [] { spawn("tcell", SO().Y(U::rand(170, H - 210))); }); }};
  PAT["bcells"] = {6, [] { for (int i = 0; i < std::max(1, more(1) - 1); i++) q(i * 1.6f, [] { spawn("bcell", SO().Y(U::rand(200, H - 240))); }); }};
  PAT["dendrites"] = {5, [] { for (int i = 0; i < more(1); i++) q(i * 1.5f, [] { spawn("dendrite", SO().Y(U::rand(200, H - 240))); }); }};
  PAT["nks"] = {5, [] { for (int i = 0; i < more(1); i++) q(i * 1.8f, [] { spawn("nk", SO(W + 80, U::rand(200, H - 240))); }); }};
  PAT["masts"] = {4.5f, [] { for (int i = 0; i < 2; i++) q(i * 1.4f, [] { spawn("mast", SO().Y(U::rand(200, H - 240))); }); }};
  PAT["neutros"] = {4.5f, [] { for (int i = 0; i < more(1); i++) q(i * 1.2f, [] { spawn("neutro", SO().Y(U::rand(180, H - 220))); }); }};
}

/* ---------- the bone marrow ---------- */
// bone struts: solid beams from the floor or the roof that block the way and the shots
static void addStrut(const std::string& from, float len) { addObstacle(from, len, 46, 190); }
void drawObstacle(Canvas& ctx, const Obstacle& o, float x) {
  const Img* im = Gfx::get("m_strut");
  if (!im) { ctx.fillStyle("#e8dcc0"); ctx.fillRect(x, o.y0, o.w, o.y1 - o.y0); return; }
  // the strut stretched from end to end, its root in the wall; a dark shadow sets it off the bone behind
  ctx.smoothing(false);
  const Img* sh = Gfx::dark("m_strut", 0.8f);
  if (sh) { ctx.globalAlpha(0.6); ctx.drawImage(*sh, x - 10, o.y0 - 2, o.w + 36, o.y1 - o.y0 + 20); ctx.globalAlpha(1); }
  ctx.drawImage(*im, x - 18, o.y0 - 10, o.w + 36, o.y1 - o.y0 + 20);
  ctx.smoothing(true);
}
static void marrow() {
  // stem cells: kill them before they become nanite soldiers
  {
    auto& d = def("stem", 18, 20, 20, 250, "m_stem");
    d.init = [](Enemy& e) { e.vx = -100; e.baseY = e.y; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 2) * 20;
      if (e.t > 3 && e.x < W - 20) {
        e.dead = true; spawn("soldier", SO(e.x, e.y).ns()); Fx::glow(e.x, e.y, 30, 70, Rgb(255, 80, 80), 0.4f, true); A::sfx("power");
        Fx::text(e.x, e.y - 30, "DIFFERENTIATED", Rgb(255, 140, 140), 13);
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 16, Rgb(250, 220, 220)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      float k = std::min(1.f, e.t / 3);
      Gfx::draw(ctx, "m_stem", e.x, e.y, 0, 1 + std::sin(e.t * 8) * 0.04f * k, white);
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 80, 80), e.x, e.y, 26, 0.2f + 0.5f * k); ctx.comp(Comp::SourceOver);
    };
  }
  // nanite soldiers: armoured, they take position and fire bursts
  {
    auto& d = def("soldier", 80, 28, 26, 800, "m_soldier");
    d.init = [](Enemy& e) { e.tx = U::rand(W * 0.55f, W * 0.8f); e.fireT = 1.0f; e.burst = 0; };
    d.update = [](Enemy& e, float dt) {
      e.x += (e.tx - e.x) * std::min(1.f, dt * 1.5f);
      if (!player.dead) e.y += U::clamp(player.y - e.y, -90 * dt, 90 * dt);
      e.y = safeY(e.y, 30, e.x);
      if (e.t > 10) e.tx = -200;
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) { e.burst++; e.fireT = e.burst % 3 ? 0.14f : 1.6f / bmul(); eshot(e.x - 24, e.y, aim(e), 380 * bmul()); A::sfx("eshot"); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 24, Rgb(200, 200, 210)); Fx::explode(e.x, e.y, 20, Fx::tinted(Rgb(255, 180, 120))); };
  }
  // osteoclasts eat bone: they chew through the struts – and spit acid
  {
    auto& d = def("osteo", 60, 34, 22, 700, "m_osteo");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 60; e.side = FLOOR; place(e, 22); e.fireT = 1.5f; };
    d.update = [](Enemy& e, float dt) {
      e.x -= (flow + 50) * dt; place(e, 22);
      for (auto& o : obstacles) {
        float ox = o.wx - camX;
        if (std::fabs(ox + o.w / 2 - e.x) < 40 && !o.eaten) { o.eaten = true; o.y0 = o.y1 = -999; Fx::explode(ox + 20, e.y - 60, 30, Fx::tinted(Rgb(240, 230, 200))); A::sfx("boom"); }
      }
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) { e.fireT = 2 / bmul(); for (int k = 0; k < 3; k++) eshot(e.x - 10, e.y - 20, -U::PI / 2 - 0.6f - k * 0.3f, U::rand(260, 340), EO().K("m_slag").Solid(0.8f).R(9).Gr(380).D(14)); A::sfx("eshot2"); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 26, Rgb(230, 200, 180)); };
  }
  // megakaryocytes: big slow cells that shed platelets which hunt the sub
  {
    auto& d = def("mega", 130, 42, 40, 1200, "m_mega");
    d.drop = 1;
    d.init = [](Enemy& e) { e.vx = -55; e.baseY = e.y; e.shedT = 1.2f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 0.7f) * 30;
      e.shedT -= dt;
      if (e.shedT <= 0 && canShoot(e)) { e.shedT = 1.4f / bmul(); spawn("platelet", SO(e.x - 30, e.y + U::rand(-30, 30)).ns()); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 40, Rgb(240, 200, 220)); };
  }
  // bone spur launchers in the wall fire splinters
  {
    auto& d = def("launcher", 45, 22, 22, 450, "m_launcher");
    d.rooted = true; d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 60; if (e.side == NOSIDE) e.side = FLOOR; place(e, 26); e.fireT = 0.8f; };
    d.update = [](Enemy& e, float dt) {
      e.x -= flow * dt; place(e, 26);
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) { e.fireT = 1.5f / bmul(); float a = aim(e); for (int k = -1; k <= 1; k++) eshot(e.x, e.y, a + k * 0.15f, 330 * bmul(), EO().K("m_splinter").Solid(0.9f).R(7).Rot()); A::sfx("eshot"); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(240, 230, 210)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { float base = e.flip ? ceilAt(e.x) : floorAt(e.x); ctx.save(); ctx.translate(e.x, base); if (e.flip) ctx.scale(1, -1); Gfx::draw(ctx, "m_launcher", 0, -30, 0, 1, white); ctx.restore(); };
  }
  // chrome blood cells made by the swarm: they fly in formation and fire together
  {
    auto& d = def("chrome", 14, 18, 18, 200, "m_chrome");
    d.init = [](Enemy& e) { e.vx = -220; e.y0 = e.y; e.fireT = 1.2f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; if (e.x < W * 0.6f && e.t < 6) e.vx = U::lerp(e.vx, -40, dt * 2); else if (e.t >= 6) e.vx -= 200 * dt;
      e.y = e.y0 + std::sin(t * 2) * 40; e.ang += dt * 2;
      e.fireT -= dt; if (e.fireT <= 0 && canShoot(e)) { e.fireT = 2; eshot(e.x, e.y, U::PI, 300 * bmul()); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 14, Rgb(220, 220, 230)); };
  }
  PAT["struts"] = {4.5f, [] { for (int i = 0; i < 3; i++) q(i * 1.4f, [i] { addStrut(i % 2 ? "ceil" : "floor", U::rand(240, 330)); }); }};
  PAT["stems"] = {4.5f, [] { for (int i = 0; i < more(3); i++) q(i * 0.5f, [] { spawn("stem", SO().Y(U::rand(170, H - 210))); }); }};
  PAT["soldiers"] = {5, [] { for (int i = 0; i < more(1); i++) q(i * 1.2f, [] { spawn("soldier", SO(W + 60, U::rand(200, H - 240))); }); }};
  PAT["osteos"] = {5, [] { addStrut("floor", 260); q(0.8f, [] { spawn("osteo"); }); q(2.4f, [] { addStrut("ceil", 280); }); }};
  PAT["megas"] = {6, [] { spawn("mega", SO().Y(U::rand(240, H - 280))); }};
  PAT["launchers"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.2f, [i] { spawn("launcher", SO().set([i](Enemy& e) { e.side = sideOf(i); })); }); }};
  PAT["chromes"] = {4.5f, [] {
    float y = U::rand(220, H - 260);
    for (int i = 0; i < 6 + lvl() - 5; i++) q(i * 0.12f, [i, y] { spawn("chrome", SO(W + 40 + (i % 3) * 30.f, y + (i - 2.5f) * 34)); });
  }};
}

/* ---------- the brain ---------- */
// nerve impulses: an axon lights up, then a pulse races along it
struct Axon { float x1, y1, x2, y2, t = 0; bool hit = false; };
static std::vector<Axon> axons;
void addAxon() {
  float x1 = U::rand(W * 0.2f, W * 0.9f), x2 = x1 + U::rand(-300, 300);
  axons.push_back({x1, std::max(0.f, ceilAt(x1)) - 10, x2, floorAt(x2) + 10});
  A::sfx("charge");
}
void axonsReset() { axons.clear(); swell = 0; glitch = 0; periX = W + 900; }
void axonsUpdate(float dt) {
  Player& p = player;
  for (auto& a : axons) {
    a.t += dt; a.x1 -= flow * dt; a.x2 -= flow * dt;
    if (a.t > 0.9f && a.t < 1.4f && !p.dead && !a.hit && segDist(p.x, p.y, a.x1, a.y1, a.x2, a.y2) < 10 + p.r) { a.hit = true; hurt(22); }
    if (std::fabs(a.t - 0.9f) < dt) A::sfx("laser");
  }
  axons.erase(std::remove_if(axons.begin(), axons.end(), [](const Axon& a) { return a.t >= 1.6f; }), axons.end());
}
void drawAxons(Canvas& ctx) {
  for (auto& a : axons) {
    if (a.t < 0.9f) {
      ctx.strokeStyle(rgba(255, 240, 170, 0.12f + 0.3f * std::fabs(std::sin(a.t * 20)))); ctx.lineWidth(3); ctx.lineDash({12, 10});
      ctx.beginPath(); ctx.moveTo(a.x1, a.y1); ctx.lineTo(a.x2, a.y2); ctx.stroke(); ctx.lineDash({});
    } else {
      float k = 1 - (a.t - 0.9f) / 0.7f;
      ctx.comp(Comp::Lighter);
      ctx.strokeStyle(rgba(255, 220, 120, 0.4f * k)); ctx.lineWidth(18); ctx.beginPath(); ctx.moveTo(a.x1, a.y1); ctx.lineTo(a.x2, a.y2); ctx.stroke();
      ctx.strokeStyle(rgba(255, 255, 230, k)); ctx.lineWidth(4); ctx.stroke();
      float u = std::min(1.f, (a.t - 0.9f) / 0.3f);
      Gfx::glowAt(ctx, Rgb(255, 240, 180), a.x1 + (a.x2 - a.x1) * u, a.y1 + (a.y2 - a.y1) * u, 40, k, true);
      ctx.comp(Comp::SourceOver);
    }
  }
}
// the code of Patch Zero shows: strips of the screen slip sideways
void drawGlitch(Canvas& ctx) {
  if (glitch <= 0) return;
  int n = (int)std::ceil(glitch * 8);
  for (int i = 0; i < n; i++) {
    float y = std::floor(U::random() * H), h = 4 + U::random() * 24, dx = (U::random() - 0.5f) * 60 * glitch;
    ctx.copyStrip(y, h, dx);
  }
  ctx.comp(Comp::Lighter); ctx.fillStyle(rgba(80, 255, 240, 0.05f * glitch)); ctx.fillRect(0, 0, W, H); ctx.comp(Comp::SourceOver);
}
static void brain() {
  {
    auto& d = def("astro", 50, 26, 26, 500, "n_astro");
    d.rooted = true; d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 60; if (e.side == NOSIDE) e.side = FLOOR; place(e, 36); e.fireT = 1; };
    d.update = [](Enemy& e, float dt) {
      e.x -= flow * dt; place(e, 36);
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) { e.fireT = 2.2f / bmul(); ring(e.x, e.y, 10 + lvl(), 150 * bmul(), e.t, EO().K("n_vesicle").Solid(0.7f).R(8)); A::sfx("eshot"); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 24, Rgb(200, 190, 230)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { float base = e.flip ? ceilAt(e.x) : floorAt(e.x); ctx.save(); ctx.translate(e.x, base); if (e.flip) ctx.scale(1, -1); Gfx::draw(ctx, "n_astro", 0, -40, std::sin(e.t) * 0.05f, 1, white); ctx.restore(); };
  }
  {
    auto& d = def("synapse", 36, 24, 24, 450, "n_synapse");
    d.init = [](Enemy& e) { e.vx = -90; e.baseY = e.y; e.last = -1; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.5f) * 30;
      int b = (int)std::floor(t * 1.6f);
      if (b != e.last) { e.last = b; if (canShoot(e) && b % 2 == 0) { float a = aim(e); for (int k = -2; k <= 2; k++) eshot(e.x, e.y, a + k * 0.16f, 260 * bmul(), EO().K("n_vesicle").Solid(0.6f).R(7)); A::sfx("eshot2"); } }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(255, 220, 150)); };
  }
  // a fragment of Patch Zero: it glitches from place to place and fires code
  {
    auto& d = def("corrupt", 34, 22, 22, 600, "n_corrupt");
    d.init = [](Enemy& e) { e.jumpT = 0.8f; e.vx = -120; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.jumpT -= dt;
      if (e.jumpT <= 0) {
        e.jumpT = U::rand(1.0f, 1.5f) / bmul(); e.vx = -40;
        Player& p = player;
        e.x = U::clamp(p.dead ? U::rand(W * 0.4f, W - 60) : p.x + U::rand(180, 380), 200, W - 40);
        e.y = safeY(p.dead ? U::rand(160, H - 200) : p.y + U::rand(-180, 180), 24, e.x);
        glitch = std::max(glitch, 0.25f); A::sfx("zap");
        if (canShoot(e)) for (int k = 0; k < 4; k++) eshot(e.x, e.y, k * U::PI / 2 + U::PI / 4, 230 * bmul(), EO().K("n_code").Solid(0.8f).R(8).Spin(6));
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 20, Rgb(80, 255, 240)); glitch = 0.4f; };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      if (!Gfx::get("n_corrupt")) return;
      // the cube drawn in slices that slip sideways
      for (int i = 0; i < 4; i++) {
        float off = U::random() < 0.3f ? U::rand(-6, 6) : 0;
        ctx.save(); ctx.clipRect(e.x - 40, e.y - 30 + i * 15, 80, 15); Gfx::draw(ctx, "n_corrupt", e.x + off, e.y, 0, 1, white); ctx.restore();
      }
    };
  }
  {
    auto& d = def("microglia", 30, 22, 18, 400, "n_microglia");
    d.init = [](Enemy& e) { e.vx = -150; e.vy = 0; e.back = 0; };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      e.back = std::max(0.f, e.back - dt);
      if (!p.dead) { float a = aim(e) + (e.back > 0 ? U::PI : 0); e.vx += std::cos(a) * 520 * dt; e.vy += std::sin(a) * 520 * dt; }
      float s = std::hypot(e.vx, e.vy), mx = 280 * bmul(); if (s > mx) { e.vx *= mx / s; e.vy *= mx / s; }
      e.x += e.vx * dt; e.y = safeY(e.y + e.vy * dt, 20, e.x); e.ang = std::atan2(e.vy, e.vx) - U::PI;
      if (e.flash > 0.05f) e.back = 0.6f;
      if (e.t > 9) e.vx -= 300 * dt;
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 18, Rgb(220, 210, 200)); };
  }
  // a misfolded protein: it only unfolds – and can be hurt – every other second
  {
    auto& d = def("prion", 40, 24, 24, 500, "n_prion");
    d.init = [](Enemy& e) { e.vx = -110; e.baseY = e.y; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 2) * 40;
      e.folded = std::sin(e.t * U::PI / 1.2f) > 0;
      e.ang += dt * (e.folded ? 12 : 1);
      if (!e.folded && !e.fired && canShoot(e)) { e.fired = true; ring(e.x, e.y, 8, 200 * bmul(), e.ang, EO().K("e_violet")); A::sfx("eshot"); }
      if (e.folded) e.fired = false;
    };
    d.blocks = [](Enemy& e, float, float) { return e.folded; };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(220, 120, 200)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "n_prion", e.x, e.y, e.ang, e.folded ? 0.85f : 1.1f, white && !e.folded); };
  }
  // nanite wasps circle the sub, then dive at it one by one
  {
    auto& d = def("wasp", 8, 14, 10, 120, "n_wasp");
    d.init = [](Enemy& e) { e.ph = e.idx * 0.7f; e.st = 0; };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) {
        float cx = p.dead ? W * 0.6f : p.x + 120, cy = p.dead ? H / 2 : p.y, a = e.t * 2.2f + e.ph;
        e.x += (cx + std::cos(a) * 150 - e.x) * std::min(1.f, dt * 2.5f); e.y += (cy + std::sin(a) * 120 - e.y) * std::min(1.f, dt * 2.5f);
        e.ang = a + U::PI / 2;
        if (e.t > 2 + e.idx * 0.4f && !p.dead) { e.st = 1; float dd = aim(e); e.vx = std::cos(dd) * 560; e.vy = std::sin(dd) * 560; A::sfx("dart"); }
      } else { e.x += e.vx * dt; e.y += e.vy * dt; e.ang = std::atan2(e.vy, e.vx) - U::PI; }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 9, Rgb(255, 220, 120)); };
  }
  PAT["impulses"] = {3.5f, [] { addAxon(); if (lvl() >= 7) q(0.8f, addAxon); }};
  PAT["astros"] = {4.5f, [] { for (int i = 0; i < more(1); i++) q(i * 1.3f, [i] { spawn("astro", SO().set([i](Enemy& e) { e.side = sideOf(i); })); }); }};
  PAT["synapses"] = {4.5f, [] { for (int i = 0; i < more(1); i++) q(i * 1.1f, [] { spawn("synapse", SO().Y(U::rand(180, H - 220))); }); }};
  PAT["corrupts"] = {5, [] { for (int i = 0; i < more(1); i++) q(i * 1.5f, [] { spawn("corrupt", SO(W + 40, U::rand(180, H - 220))); }); }};
  PAT["microglias"] = {4, [] { for (int i = 0; i < more(2); i++) q(i * 0.6f, [] { spawn("microglia", SO().Y(U::rand(180, H - 220))); }); }};
  PAT["prions"] = {4.5f, [] { for (int i = 0; i < more(1); i++) q(i * 1.2f, [] { spawn("prion", SO().Y(U::rand(200, H - 240))); }); }};
  PAT["wasps"] = {5, [] { for (int i = 0; i < 6 + lvl() - 6; i++) spawn("wasp", SO(W + 40, U::rand(150, H - 190)).set([i](Enemy& e) { e.idx = i; })); }};
}

/* ---------- the Biofilm ----------
   A colony that fills the vessel like a wall. Its tiles grow back into every gap next to them; the quorum core
   sits deep inside – carve a tunnel and shoot it before the slime closes again. */
struct Biofilm : Boss {
  static constexpr float CS = 46, Y0 = 60;
  static constexpr int COLS = 7, ROWS = 13;
  struct Cell { float hp, g, v, fl = 0; int r, c; };
  struct Lash { float x, y, a, t = 0; bool hit = false; };
  std::unique_ptr<Cell> grid[ROWS][COLS];
  std::vector<Lash> lashes;
  int coreRow = 6;
  float growT = 0;
  Biofilm() {
    name = "THE BIOFILM"; call = "Warning! The Biofilm is spreading!"; hp = maxHp = 2800; x = W + 400; cx = W + 6; bonus = 65000; rooted = true; y = H / 2;
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) grid[r][c] = mk(r, c, 1);
  }
  std::unique_ptr<Cell> mk(int r, int c, float g) { auto k = std::make_unique<Cell>(); k->hp = 16 * std::min(1.8f, hpMul()); k->g = g; k->r = r; k->c = c; k->v = U::rand(U::TAU); return k; }
  float x0() const { return x - COLS * CS; }
  Cell* cell(int r, int c) { return r >= 0 && r < ROWS && c >= 0 && c < COLS ? grid[r][c].get() : nullptr; }
  Circ core() override { return {x0() + 5.5f * CS, Y0 + (coreRow + 0.5f) * CS, 30}; }
  bool isCore(int r, int c) const { return std::fabs(r + 0.5f - (coreRow + 0.5f)) < 1.2f && (c == 5 || c == 6); }
  Bounds bounds() override { return {x0() + COLS * CS / 2, H / 2, COLS * CS / 2, 260}; }
  Hit test(float px, float py, float r) override {
    if (dying) return Hit();
    int c = (int)std::floor((px - x0()) / CS), rr = (int)std::floor((py - Y0) / CS);
    Cell* k = cell(rr, c);
    if (k && k->g > 0.5f) return part(k);
    if (circHit(core(), px, py, r)) return weak();
    return px > x0() + COLS * CS - 8 ? armor() : Hit();
  }
  void hitPart(void* pp, float dmg, float hx, float hy) override {
    Cell* k = (Cell*)pp;
    k->hp -= dmg; k->fl = 0.06f; Fx::hitSpark(hx, hy, Rgb(200, 230, 120), 2);
    if (k->hp <= 0) { int r = k->r, c = k->c; sp(x0() + (c + 0.5f) * CS, Y0 + (r + 0.5f) * CS, 12, Rgb(160, 190, 60)); grid[r][c].reset(); addScore(20); }
    else A::sfx("hit");
  }
  bool touch(const Player& p) override {
    if (p.x > x0() + COLS * CS) return true;
    int c = (int)std::floor((p.x + p.r - x0()) / CS), rr = (int)std::floor((p.y - Y0) / CS);
    Cell* k = cell(rr, c);
    return k && k->g > 0.5f;
  }
  void update(float dt) override {
    t += dt;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.9f); if (x < cx + 6) entered = true; }
    for (auto& row : grid) for (auto& k : row) if (k) { k->g = std::min(1.f, k->g + dt * 1.2f); if (k->fl > 0) k->fl -= dt; }
    for (auto& l : lashes) l.t += dt;
    lashes.erase(std::remove_if(lashes.begin(), lashes.end(), [](const Lash& l) { return l.t >= 1; }), lashes.end());
    Player& p = player;
    for (auto& l : lashes) if (l.t > 0.6f && l.t < 0.95f && !l.hit && !p.dead) {
      float ex = l.x + std::cos(l.a) * 900, ey = l.y + std::sin(l.a) * 900;
      if (segDist(p.x, p.y, l.x, l.y, ex, ey) < 12 + p.r) { l.hit = true; hurt(20); p.glue = std::max(p.glue, 1.f); }
    }
    if (!p.dead && touch(p)) { p.x -= 40; hurt(20); }
    if (dying || !entered) return;
    bool P2 = hp < maxHp * 0.5f;
    // the colony grows into the gaps next to it
    growT -= dt;
    while (growT <= 0) {
      growT += P2 ? 0.12f : 0.2f;
      int r = (int)std::floor(U::random() * ROWS) % ROWS, c = (int)std::floor(U::random() * COLS) % COLS;
      if (grid[r][c] || isCore(r, c)) continue;
      if (cell(r - 1, c) || cell(r + 1, c) || cell(r, c - 1) || cell(r, c + 1)) grid[r][c] = mk(r, c, 0);
    }
    // the core drifts to another row now and then; its own cells make room
    if (std::floor(t / 6) != std::floor((t - dt) / 6)) {
      static const int D[4] = {-3, -2, 2, 3};
      coreRow = (int)U::clamp((float)(coreRow + D[U::randi(0, 3)]), 2, ROWS - 3);
      for (int r = 0; r < ROWS; r++) for (int c : {5, 6}) if (isCore(r, c)) grid[r][c].reset();
    }
    if (atk < 0) { cool -= dt; if (cool <= 0) { atk = step++ % (P2 ? 4 : 3); atkT = 0; n = 0; nt = 0; } return; }
    atkT += dt; nt -= dt;
    auto front = [this]() {
      std::vector<Pt> rows;
      for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) if (grid[r][c]) { rows.push_back({x0() + c * CS, Y0 + (r + 0.5f) * CS}); break; }
      return rows;
    };
    if (atk == 0) {
      if (nt <= 0) {
        nt = P2 ? 0.5f : 0.7f; n++;
        auto f = front();
        for (int k = 0; k < 3 && !f.empty(); k++) { Pt o = U::pick(f); eshot(o.x, o.y, aimFrom(o.x, o.y) + U::rand(-0.2f, 0.2f), 170 * bmul(), EO().K("spore").Solid(0.9f).R(10).D(14).Drift(20)); }
        A::sfx("eshot2");
        if (n >= 4) endAtk(*this, 1.2f);
      }
    } else if (atk == 1) {
      if (nt <= 0) { nt = 0.6f; n++; auto f = front(); if (!f.empty()) { Pt o = U::pick(f); lashes.push_back({o.x, o.y, aimFrom(o.x, o.y)}); A::sfx("charge"); } if (n >= (P2 ? 4 : 3)) endAtk(*this, 1.3f); }
    } else if (atk == 2) {
      if (nt <= 0) { nt = 0.4f; n++; spawn("salmo", SO(x0(), U::rand(150, H - 190)).ns()); if (n >= 4) endAtk(*this, 1.4f); }
    } else if (atk == 3) {
      // quorum: the whole colony swells at once
      for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) if (!grid[r][c] && !isCore(r, c) && U::random() < 0.4f) grid[r][c] = mk(r, c, 0);
      A::sfx("roar"); Fx::text(W / 2, 140, "QUORUM!", Rgb(200, 255, 120), 20); endAtk(*this, 1.6f);
    }
  }
  void draw(Canvas& ctx) override {
    // the mound and its spires behind the colony
    Gfx::boss(ctx, "bio_mound", x0() + COLS * CS * 0.6f, floorAt(x0() + 160) - 70, 0.5f, 0.5f, 1, flash);
    for (int i = 0; i < 3; i++) Gfx::draw(ctx, "bio_spire", x0() + 70 + i * 110, 120 + std::sin(i * 2.f) * 30, 0, 1);
    Circ c = core();
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(200, 255, 90), c.x, c.y, 70, 0.4f + 0.2f * std::sin(t * 5)); ctx.comp(Comp::SourceOver);
    Gfx::boss(ctx, "g_core", c.x, c.y, 0.5f, 0.5f, 0.8f + std::sin(t * 6) * 0.04f, flash);
    const Img* im = Gfx::get("g_tile");
    float s = im ? (CS + 14) / im->w : 1;
    for (auto& row : grid) for (auto& k : row) if (k) {
      float kx = x0() + (k->c + 0.5f) * CS, ky = Y0 + (k->r + 0.5f) * CS;
      Gfx::draw(ctx, "g_tile", kx, ky, k->v * 0.2f + std::sin(t + k->v) * 0.05f, s * (0.3f + 0.7f * k->g));
      if (k->fl > 0) Gfx::draw(ctx, "g_tile", kx, ky, k->v * 0.2f, s * (0.3f + 0.7f * k->g), true, 0.3f);
    }
  }
  void drawFront(Canvas& ctx) override { for (auto& l : lashes) drawLash(ctx, l.x, l.y, l.a, l.t, 900, Rgb(190, 220, 90)); }
};

/* ---------- the Tribunal ----------
   Three judges of the immune system, joined in a slowly turning ring. Only the one in front is open to attack –
   the others sit behind their membranes. Each judges in its own way. */
struct Tribunal : Boss {
  struct Judge { int i; std::string spr; char k; float hp = 1200, max = 1200, fl = 0, fireT; bool dead = false; };
  std::vector<Judge> judges;
  float rot = 0;
  Tribunal() {
    name = "THE TRIBUNAL"; call = "Warning! The Tribunal is in session!"; hp = maxHp = 3600; x = W + 400; cx = W - 250; bonus = 75000; y = H / 2;
    const char* S[3] = {"tri_t", "tri_b", "tri_m"};
    const char K[3] = {'t', 'b', 'm'};
    for (int i = 0; i < 3; i++) { Judge j; j.i = i; j.spr = S[i]; j.k = K[i]; j.fireT = 1.f + i; judges.push_back(j); }
  }
  Circ pos(const Judge& j) { float a = rot + j.i * U::TAU / 3; return {x + std::cos(a) * 150, y + std::sin(a) * 170, 62}; }
  Judge* front() { Judge* best = nullptr; float bx = 1e9f; for (auto& j : judges) if (!j.dead) { Circ P = pos(j); if (P.x < bx) { bx = P.x; best = &j; } } return best; }
  Circ core() override { Judge* f = front(); return f ? pos(*f) : Circ{x, y, 0}; }
  Bounds bounds() override { return {x, y, 200, 220}; }
  Hit test(float px, float py, float r) override {
    if (dying) return Hit();
    Judge* f = front();
    for (auto& j : judges) if (!j.dead && circHit(pos(j), px, py, r)) return &j == f ? part(&j) : armor();
    return Hit();
  }
  void hitPart(void* pp, float dmg, float hx, float hy) override {
    if (!entered || dying) return;
    Judge& j = *(Judge*)pp;
    j.hp = std::max(0.f, j.hp - dmg); j.fl = 0.06f; flash = 0.06f; Fx::hitSpark(hx, hy, Rgb(255, 220, 240), 2); A::sfx("hit");
    if (j.hp <= 0 && !j.dead) { j.dead = true; Circ P = pos(j); sp(P.x, P.y, 50, Rgb(230, 210, 250)); Fx::explode(P.x, P.y, 40, Fx::tinted(Rgb(240, 200, 255))); A::sfx("roar"); }
  }
  bool touch(const Player& p) override { for (auto& j : judges) if (!j.dead && circHit(pos(j), p.x, p.y, p.r)) return true; return false; }
  void update(float dt) override {
    t += dt;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.9f); if (x < cx + 6) entered = true; }
    int alive = 0;
    float sum = 0;
    for (auto& j : judges) { if (!j.dead) alive++; sum += j.hp; }
    bool P2 = alive <= 2;
    // its health is what its judges have left: when the last one falls, so does the Tribunal
    if (entered && !dying) { hp = sum; if (!alive) { hp = 1; bossDamage(1, true); } }
    rot += dt * (P2 ? 0.55f : 0.35f);
    y = H / 2 + std::sin(t * 0.5f) * 30;
    if (dying || !entered) return;
    Player& p = player;
    Judge* f = front();
    for (auto& j : judges) {
      if (j.dead) continue;
      if (j.fl > 0) j.fl -= dt;
      j.fireT -= dt * (&j == f ? 1 : 0.4f);
      if (j.fireT > 0 || !canShoot(W - 100)) continue;
      Circ P = pos(j);
      float a = std::atan2(p.y - P.y, p.x - P.x);
      if (j.k == 't') { j.fireT = P2 ? 1.1f : 1.5f; for (int k = -2; k <= 2; k++) eshot(P.x - 40, P.y, a + k * 0.13f, 320 * bmul(), EO().K("y_perf").Solid(0.9f).R(7).Rot()); A::sfx("eshot2"); }
      else if (j.k == 'b') { j.fireT = P2 ? 2.2f : 3; for (int k = 0; k < 3; k++) spawn("antibody", SO(P.x - 50, P.y + (k - 1) * 40.f).ns()); A::sfx("eshot"); }
      else { j.fireT = P2 ? 1.6f : 2.2f; eshotV(P.x - 40, P.y, std::cos(a) * 230, std::sin(a) * 230, EO().K("y_net").Solid(0.5f).R(14).Spin(2).D(10).Hit(glue(1.6f))); A::sfx("eshot"); }
    }
  }
  void draw(Canvas& ctx) override {
    Judge* f = front();
    // the bonds between the judges
    ctx.strokeStyle("rgba(220,200,240,0.4)"); ctx.lineWidth(4); ctx.beginPath();
    for (auto& j : judges) if (!j.dead) { Circ P = pos(j); ctx.moveTo(x, y); ctx.lineTo(P.x, P.y); }
    ctx.stroke();
    for (auto& j : judges) {
      if (j.dead) continue;
      Circ P = pos(j);
      Gfx::boss(ctx, j.spr, P.x, P.y, 0.5f, 0.5f, 1 + std::sin(t * 3 + j.i) * 0.03f, j.fl);
      if (&j != f) Gfx::draw(ctx, "tri_shield", P.x, P.y, t * 0.5f, 1.05f, false, 0.7f);
      else { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 120, 160), P.x, P.y, 90, 0.25f + 0.1f * std::sin(t * 6)); ctx.comp(Comp::SourceOver); }
    }
  }
};

/* ---------- the Forge ----------
   The swarm's factory, grown into the floor of the marrow cavity. Its three chimneys turn out nanite cells;
   the furnace core sits in the round port at its front, shut behind a grille – it only opens when the factory
   overheats and has to vent: then the core can be hurt, and the chimneys spew slag. */
struct Forge : Boss {
  static constexpr float S = 1.4f;
  struct Stack { int i; float fx, fy, hp = 420, fl = 0, spawnT; bool dead = false; };
  std::vector<Stack> stacks;
  float heat = 0, vent = 0, slagT = 0, fireT = 1;
  Forge() {
    name = "THE FORGE"; call = "Warning! The Forge is running hot!"; hp = maxHp = 3000; x = W + 420; cx = W - 250; bonus = 85000; rooted = true;
    const float P[3][2] = {{0.533f, 0.16f}, {0.622f, 0.23f}, {0.69f, 0.23f}};
    for (int i = 0; i < 3; i++) { Stack s; s.i = i; s.fx = P[i][0]; s.fy = P[i][1]; s.spawnT = 1.2f + i * 0.9f; stacks.push_back(s); }
  }
  float iw() { const Img* im = Gfx::get("forge_body"); return im ? im->w : 450; }
  float ih() { const Img* im = Gfx::get("forge_body"); return im ? im->h : 220; }
  // the picture's own landmarks, as fractions of its size
  struct Box { float l, t, w, h; };
  Box box() { float w = iw() * S, h = ih() * S, fy = floorAt(x); return {x - w / 2, fy - h + 30, w, h}; }
  Pt at(float fx, float fy) { Box B = box(); return {B.l + fx * B.w, B.t + fy * B.h}; }
  Circ core() override { Pt P = at(0.233f, 0.7f); return {P.x, P.y, 46}; }
  Circ stackAt(const Stack& k) { Pt P = at(k.fx, k.fy); return {P.x, P.y + 8, 26}; }
  Bounds bounds() override { Box B = box(); return {B.l + B.w / 2, B.t + B.h / 2, B.w / 2, B.h / 2}; }
  bool inBody(float px, float py, float r) { Box B = box(); return px > B.l + 0.1f * B.w - r && py > B.t + 0.3f * B.h - r && px < B.l + B.w; }
  Hit test(float px, float py, float r) override {
    if (dying) return Hit();
    for (auto& k : stacks) if (!k.dead && circHit(stackAt(k), px, py, r)) return part(&k);
    Circ c = core();
    if (circHit(c, px, py, r)) return vent > 0 ? weak() : armor();
    // the port in front of the core is open: shots there fly on to the core (or its grille)
    if (std::fabs(py - c.y) < c.r + r && px < c.x) return Hit();
    return inBody(px, py, r) ? armor() : Hit();
  }
  void hitPart(void* pp, float dmg, float hx, float hy) override {
    if (!entered) return;
    Stack& k = *(Stack*)pp;
    k.hp -= dmg; k.fl = 0.06f; Fx::hitSpark(hx, hy, Rgb(255, 200, 140), 2); A::sfx("hit");
    if (k.hp <= 0 && !k.dead) { k.dead = true; Circ P = stackAt(k); Fx::explode(P.x, P.y, 36, Fx::tinted(Rgb(255, 170, 90))); A::sfx("boomBig"); addScore(2000, P.x, P.y); }
  }
  bool touch(const Player& p) override { return inBody(p.x, p.y, p.r); }
  void update(float dt) override {
    t += dt;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.9f); if (x < cx + 6) entered = true; }
    for (auto& k : stacks) if (k.fl > 0) k.fl -= dt;
    // smoke from the chimneys: thicker and redder as the heat rises; fire from a broken one
    for (auto& k : stacks) {
      if (U::random() > dt * (k.dead ? 14 : 6 + 14 * heat)) continue;
      Circ P = stackAt(k);
      if (k.dead) Fx::glow(P.x + U::rand(-6, 6), P.y, 10, 26, Rgb(255, 140, 50), 0.6f, true, 1, U::rand(-20, 20), -U::rand(60, 120));
      else Fx::smokePuff(P.x, P.y - 14, -30 - flow * 0.3f, -U::rand(40, 80), 8, 30 + 20 * heat, 1.4f);
    }
    Player& p = player;
    if (!p.dead && touch(p)) { p.x -= 40; hurt(20); }
    if (dying || !entered) return;
    bool P2 = hp < maxHp * 0.5f;
    if (vent > 0) {
      vent -= dt;
      // venting: the chimneys spew slag that rains down in front of the factory
      slagT -= dt;
      if (slagT <= 0) {
        slagT = 0.22f;
        std::vector<Stack*> live;
        for (auto& s : stacks) if (!s.dead) live.push_back(&s);
        Stack* k = live.empty() ? &stacks[0] : live[(size_t)U::randi(0, (int)live.size() - 1)];
        Circ P = stackAt(*k);
        eshot(P.x, P.y - 10, -U::PI / 2 - U::rand(0.4f, 1.2f), U::rand(260, 380), EO().K("m_slag").Solid(1).R(9).Gr(330).D(14));
      }
    } else {
      heat += dt * (P2 ? 0.14f : 0.1f);
      if (heat >= 1) { heat = 0; vent = 3.4f; A::sfx("alarm"); Fx::text(W / 2, 130, "VENTING – THE CORE IS OPEN", Rgb(255, 180, 100), 20); }
    }
    for (auto& k : stacks) {
      if (k.dead) continue;
      k.spawnT -= dt;
      if (k.spawnT <= 0) {
        k.spawnT = (P2 ? 2.3f : 3.1f) + k.i * 0.4f;
        Circ P = stackAt(k);
        spawn(U::pick(std::vector<std::string>{"chrome", "stem", "chrome"}), SO(P.x, P.y - 30).ns());
        Fx::glow(P.x, P.y - 10, 16, 40, Rgb(255, 160, 80), 0.3f); A::sfx("eshot2");
      }
    }
    // the furnace spits glowing slag through its grille
    fireT -= dt;
    if (fireT <= 0 && canShoot(W - 100)) {
      fireT = P2 ? 1.1f : 1.6f;
      Circ c = core();
      for (int k = 0; k < 4; k++) eshot(c.x - 30, c.y, U::PI + U::rand(-0.15f, 0.7f) * -1, U::rand(240, 330), EO().K("m_slag").Solid(0.9f).R(9).Gr(260).D(14));
      A::sfx("eshot");
    }
  }
  void draw(Canvas& ctx) override {
    Box B = box();
    Circ c = core();
    float h = vent > 0 ? 1 : heat;
    // the core behind the port: glowing more as the heat rises
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, (int)std::lround(200 - 120 * h), 60), c.x, c.y, 50 + 50 * h, 0.25f + 0.5f * h); ctx.comp(Comp::SourceOver);
    Gfx::boss(ctx, "forge_core", c.x, c.y, 0.5f, 0.5f, vent > 0 ? 1.5f : 1.25f, vent > 0 ? flash : 0);
    // the factory on its bed of bone; the floor of the cavity covers its foot
    Gfx::boss(ctx, "forge_body", B.l + B.w / 2, B.t + B.h / 2, 0.5f, 0.5f, S, flash);
    // the grille in front of the port (clipped to the round port), shut until it vents
    float open = vent > 0 ? std::min({1.f, (3.4f - vent) * 4, vent * 4}) : 0;
    ctx.strokeStyle("#2a1c18"); ctx.lineWidth(7);
    for (int i = -3; i <= 3; i++) {
      float yy = c.y + i * 13 - open * 60 * U::sign((float)(i ? i : 1)), dy = yy - c.y;
      if (std::fabs(dy) >= 44) continue;
      float hw = std::sqrt(44 * 44 - dy * dy);
      ctx.beginPath(); ctx.moveTo(c.x - hw, yy); ctx.lineTo(c.x + hw, yy); ctx.stroke();
    }
    // the vents on its roof glow with the heat
    for (Pt f : {Pt{0.4f, 0.4f}, Pt{0.82f, 0.55f}}) { Pt P = at(f.x, f.y); Gfx::draw(ctx, "forge_vent", P.x, P.y, 0, 0.9f, false, 0.4f + 0.6f * h); }
    for (auto& k : stacks) {
      Circ P = stackAt(k);
      if (k.fl > 0) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 255, 255), P.x, P.y, 24, 0.5f); ctx.comp(Comp::SourceOver); }
      if (!k.dead) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 140, 60), P.x, P.y - 6, 20, 0.3f + 0.2f * std::sin(t * 6 + k.i)); ctx.comp(Comp::SourceOver); }
    }
  }
};

/* ---------- final boss: the Transmitter of Patch Zero ----------
   Grown into Ada's brain stem: an array with four emitter nodes and the eye of Patch Zero in front of it.
   The upload bar fills all the time – when it is full, the transmitter fires a pulse through everything and the nodes heal.
   With the nodes gone, the eye itself can be hit; near the end it splits into decoys. */
struct Transmitter : Boss {
  struct Node { int i; float f, hp = 700, max = 700, fl = 0; bool dead = false; };
  std::vector<Node> nodes;
  std::vector<Pt> decoys;
  float up = 0, eyeHp = 2400, fireT = 1, ex = W - 330, ey = H / 2, etx = W - 330, ety = H / 2;
  int eyePart = 0;
  Transmitter() {
    name = "PATCH ZERO"; call = "Warning! Patch Zero is uploading!"; hp = maxHp = 5200; x = W + 300; cx = W - 110; bonus = 150000; rooted = true; y = H / 2;
    const float F[4] = {0.2f, 0.4f, 0.6f, 0.8f};
    for (int i = 0; i < 4; i++) { Node n_; n_.i = i; n_.f = F[i]; nodes.push_back(n_); }
  }
  float top() { return std::max(0.f, ceilAt(x)); }
  float bot() { return floorAt(x); }
  Circ nodeAt(const Node& nd) { return {x - 60, top() + (bot() - top()) * nd.f, 34}; }
  int nodesLeft() { int k = 0; for (auto& nd : nodes) if (!nd.dead) k++; return k; }
  Circ core() override { for (auto& nd : nodes) if (!nd.dead) return nodeAt(nd); return {ex, ey, 46}; }
  Bounds bounds() override { return {x - 100, H / 2, 160, 240}; }
  Hit test(float px, float py, float r) override {
    if (dying) return Hit();
    for (auto& nd : nodes) if (!nd.dead && circHit(nodeAt(nd), px, py, r)) return part(&nd);
    if (circHit({ex, ey, 46}, px, py, r)) return nodesLeft() ? armor() : part(&eyePart);
    return px > x - 40 ? armor() : Hit();
  }
  void hitPart(void* pp, float dmg, float hx, float hy) override {
    if (!entered || dying) return;
    flash = 0.06f;
    if (pp == &eyePart) { eyeHp = std::max(0.f, eyeHp - dmg); Fx::hitSpark(hx, hy, Rgb(255, 120, 120), 3); A::sfx("hit"); return; }
    Node& nd = *(Node*)pp;
    nd.hp = std::max(0.f, nd.hp - dmg); nd.fl = 0.06f; Fx::hitSpark(hx, hy, Rgb(120, 255, 240), 2); A::sfx("hit");
    if (nd.hp <= 0 && !nd.dead) {
      nd.dead = true; Circ P = nodeAt(nd); Fx::explode(P.x, P.y, 40, Fx::tinted(Rgb(120, 255, 240))); A::sfx("boomBig"); glitch = 0.6f;
      if (!nodesLeft()) Fx::text(W / 2, 150, "THE EYE IS OPEN", Rgb(120, 255, 240), 22);
    }
  }
  bool touch(const Player& p) override { return p.x > x - 40 || U::dist2(p.x, p.y, ex, ey) < (46 + p.r) * (46 + p.r); }
  void update(float dt) override {
    t += dt;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.8f); if (x < cx + 6) entered = true; }
    for (auto& nd : nodes) if (nd.fl > 0) nd.fl -= dt;
    Player& p = player;
    bool open = !nodesLeft(), P3 = open && hp < maxHp * 0.25f;
    if (entered && !dying) { float s = eyeHp; for (auto& nd : nodes) s += nd.hp; hp = s; if (hp <= 0) { hp = 1; bossDamage(1, true); } }
    // the eye drifts – and once open, it jumps
    ex += (etx - ex) * std::min(1.f, dt * (open ? 6 : 1.5f)); ey += (ety - ey) * std::min(1.f, dt * (open ? 6 : 1.5f));
    if (!p.dead && touch(p)) { p.x -= 40; hurt(22); }
    if (dying || !entered) return;
    float per = P3 ? 1.6f : 2.4f;
    if (!open) { etx = W - 330; ety = H / 2 + std::sin(t * 0.8f) * 150; }
    else if (std::floor(t / per) != std::floor((t - dt) / per)) {
      etx = U::rand(W * 0.45f, W - 300); ety = safeY(U::rand(160, H - 200), 50, etx); glitch = 0.35f; A::sfx("zap");
      decoys.clear();
      if (P3) for (int i = 0; i < 2; i++) decoys.push_back({U::rand(W * 0.45f, W - 300), U::rand(160, H - 200)});
    }
    // the upload: when it completes, a pulse through everything
    up += dt / (open ? 30 : 38);
    if (up >= 1) {
      up = 0; Fx::flash = 1; Fx::flashRGB = Rgb(120, 255, 240); glitch = 1; A::sfx("boomHuge");
      if (!p.dead) { p.inv = 0; hurt(35); }
      for (auto& nd : nodes) if (!nd.dead) nd.hp = std::min(nd.max, nd.hp + 200);
      Fx::text(W / 2, 170, "TRANSMISSION – NODES REPAIRED", Rgb(120, 255, 240), 18);
    }
    fireT -= dt;
    if (fireT <= 0 && canShoot(W - 100)) {
      fireT = open ? (P3 ? 0.4f : 0.55f) : 0.8f;
      int cnt = 6 + (open ? 4 : 0);
      for (int k = 0; k < cnt; k++) eshot(ex, ey, t * 1.3f + (float)k / cnt * U::TAU, 200 * bmul(), EO().K("n_code").Solid(0.8f).R(8).Spin(6));
      A::sfx("eshot");
    }
    if (std::floor(t / 4) != std::floor((t - dt) / 4)) addAxon();
  }
  void draw(Canvas& ctx) override {
    // the cable from the roof down into the array, which grows out of the floor of the brain stem
    float tp = top(), bt = bot();
    const Img* im = Gfx::get("tx_array");
    float h = im ? std::min(bt - tp - 40, 400.f) : 300, w = im ? im->w * h / im->h : 200;
    Gfx::segment(ctx, "tx_cable", x - 30, tp - 30, x - 40, bt - h + 60, 64, 0.02f, 0.98f, flash);
    if (im) {
      ctx.smoothing(false);
      ctx.drawImage(*im, x - 40 - w * 0.5f, bt - h + 24, w, h);
      if (flash > 0) { ctx.globalAlpha(0.22); ctx.drawImage(*Gfx::get("tx_array", true), x - 40 - w * 0.5f, bt - h + 24, w, h); ctx.globalAlpha(1); }
      ctx.smoothing(true);
    }
    for (auto& nd : nodes) {
      Circ P = nodeAt(nd);
      Gfx::draw(ctx, "tx_node", P.x, P.y, 0, 0.9f, false, nd.dead ? 0.35f : 1);
      if (nd.fl > 0 && !nd.dead) Gfx::draw(ctx, "tx_node", P.x, P.y, 0, 0.9f, true, 0.3f);
      if (!nd.dead) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(120, 255, 240), P.x, P.y, 50, 0.3f + 0.3f * up + 0.1f * std::sin(t * 8 + nd.i)); ctx.comp(Comp::SourceOver); }
    }
  }
  void drawFront(Canvas& ctx) override {
    bool open = !nodesLeft();
    for (auto& d : decoys) Gfx::draw(ctx, "tx_eye", d.x + (U::random() - 0.5f) * 6, d.y, 0, 0.9f, false, 0.55f + 0.3f * U::random());
    if (!open) { ctx.strokeStyle(rgba(120, 255, 240, 0.4f + 0.2f * std::sin(t * 6))); ctx.lineWidth(3); ctx.beginPath(); ctx.arc(ex, ey, 58, 0, U::TAU); ctx.stroke(); }
    Gfx::boss(ctx, "tx_eye", ex, ey, 0.5f, 0.5f, 0.9f + std::sin(t * 4) * 0.03f, flash);
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(120, 255, 240), ex, ey, 80, open ? 0.5f : 0.25f); ctx.comp(Comp::SourceOver);
    // the upload bar
    float bx = W / 2 - 200, by = 64;
    ctx.fillStyle("rgba(0,10,20,0.6)"); ctx.fillRect(bx - 2, by - 2, 404, 14);
    ctx.fillStyle(up > 0.8f ? ((int)std::floor(t * 8) % 2 ? "#ff5050" : "#ffe0e0") : "#60ffe8"); ctx.fillRect(bx, by, 400 * up, 10);
    ctx.font(700, 12); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle); ctx.fillStyle("#c8fff8");
    ctx.fillText("PATCH ZERO UPLOAD " + std::to_string((int)std::floor(up * 100)) + " %", W / 2, by + 22);
  }
};

void initOrgans2() {
  gut();
  lymph();
  marrow();
  brain();
  BOSSES["biofilm"] = [] { return std::unique_ptr<Boss>(new Biofilm()); };
  BOSSES["tribunal"] = [] { return std::unique_ptr<Boss>(new Tribunal()); };
  BOSSES["forge"] = [] { return std::unique_ptr<Boss>(new Forge()); };
  BOSSES["transmitter"] = [] { return std::unique_ptr<Boss>(new Transmitter()); };
  Level g;
  // the small intestine: its walls squeeze in waves
  g.name = "The Gut"; g.song = "level5"; g.theme = "gut"; g.scroll = 92; g.seed = 61; g.boss = "biofilm"; g.bossSong = "boss2"; g.peri = 150; g.pulse = 0.5f; g.bpm = 70;
  g.floor = {650, 70, 300}; g.ceil = {80, 60, 280};
  g.seq = {"flora", "salmonella", "goblets", "tapeworm", "spores", "rotavirus", "flora", "valvesV", "salmonella", "toxins", "goblets", "tapeworm", "spores",
           "strep", "rotavirus", "flora", "macrophage", "spores", "goblets", "salmonella", "tapeworm", "pollen", "rotavirus", "flora", "kupffer", "salmonella"};
  LEVELS.push_back(g);
  Level y;
  // a lymph node: the immune system in full force – and the walls swell when a mast cell bursts
  y.name = "The Lymph Node"; y.song = "level6"; y.theme = "lymph"; y.scroll = 96; y.seed = 71; y.boss = "tribunal"; y.bossSong = "boss2"; y.swell = 80; y.pulse = 0.4f; y.bpm = 70;
  y.floor = {645, 80, 320}; y.ceil = {85, 70, 300};
  y.seq = {"tcells", "antibodies", "bcells", "dendrites", "masts", "nks", "tcells", "neutros", "valvesV", "phages", "dendrites", "bcells", "masts", "tcells",
           "nks", "macrophage", "neutros", "antibodies", "dendrites", "masts", "tcells", "bcells", "valvesV", "nks", "neutros", "tcells"};
  LEVELS.push_back(y);
  Level m;
  // the bone marrow: struts of bone, and the swarm's factory
  m.name = "The Marrow"; m.song = "level7"; m.theme = "marrow"; m.scroll = 100; m.seed = 83; m.boss = "forge"; m.bossSong = "boss2"; m.pulse = 0.6f; m.bpm = 74;
  m.floor = {650, 60, 340}; m.ceil = {80, 55, 320};
  m.seq = {"struts", "stems", "chromes", "launchers", "osteos", "soldiers", "megas", "struts", "stems", "chromes", "shields", "launchers", "osteos",
           "soldiers", "struts", "megas", "chromes", "stems", "lancets", "launchers", "struts", "soldiers", "chromes", "osteos", "megas", "stems"};
  LEVELS.push_back(m);
  Level b;
  // the brain: nerve impulses, the code of Patch Zero – and its transmitter in the brain stem
  b.name = "The Brain"; b.song = "level8"; b.theme = "brain"; b.scroll = 104; b.seed = 97; b.boss = "transmitter"; b.bossSong = "boss3"; b.pulse = 0.4f; b.bpm = 66;
  b.floor = {650, 70, 300}; b.ceil = {80, 65, 290};
  b.seq = {"impulses", "synapses", "corrupts", "astros", "wasps", "impulses", "microglias", "prions", "corrupts", "synapses", "impulses", "tcells", "wasps",
           "astros", "corrupts", "impulses", "prions", "microglias", "soldiers", "synapses", "impulses", "corrupts", "wasps", "prions", "astros", "impulses"};
  LEVELS.push_back(b);
}
}  // namespace G
