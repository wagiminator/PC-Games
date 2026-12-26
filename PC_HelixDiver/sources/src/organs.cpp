// HELIX DIVER (native): stages 2-4 – the heart, the lungs and the liver (organs.js).
// Valves that close the vessel in rhythm, the creatures of each organ and their bosses: the Pacemaker (drives the heart
// faster and faster), the Bellows (breathes in and out) and the Scar Weaver (spins walls of scar).
#include "audio.h"
#include "states.h"
#include "world.h"

namespace A = Audio;

namespace G {
static void zap(float x, float y, float size = 10) {
  Fx::glow(x, y, size, size * 3, Rgb(140, 240, 255), 0.25f, true);
  Fx::hitSpark(x, y, Rgb(160, 240, 255), 4);
  A::sfx("zap");
}
static void sp(float x, float y, float size, Rgb rgb) { splat(x, y, size, rgb, Rgb(255, 200, 200)); }
// a jagged electric line
static void bolt(Canvas& ctx, float x1, float y1, float x2, float y2, float w, float a, int seed) {
  int n = std::max(4, (int)std::floor(std::hypot(x2 - x1, y2 - y1) / 22));
  float nx = -(y2 - y1), ny = x2 - x1, l = std::hypot(nx, ny);
  if (l == 0) l = 1;
  ctx.beginPath(); ctx.moveTo(x1, y1);
  for (int i = 1; i < n; i++) {
    float u = (float)i / n, j = (U::hash(i, seed) - 0.5f) * 26;
    ctx.lineTo(x1 + (x2 - x1) * u + nx / l * j, y1 + (y2 - y1) * u + ny / l * j);
  }
  ctx.lineTo(x2, y2);
  ctx.comp(Comp::Lighter);
  ctx.strokeStyle(rgba(90, 200, 255, 0.5f * a)); ctx.lineWidth(w * 3); ctx.stroke();
  ctx.strokeStyle(rgba(230, 250, 255, a)); ctx.lineWidth(w); ctx.stroke();
  ctx.comp(Comp::SourceOver);
}
static std::function<void()> glue(float s) { return [s] { player.glue = std::max(player.glue, s); }; }
static Side sideOf(int i) { return i % 2 && terr.ceil ? CEIL : FLOOR; }

/* ---------- valves: two leaflets that close the whole vessel in rhythm ----------
   Heart valves and vein valves; closed leaflets stop the sub and its shots, between beats they fold open with the flow. */
struct Valve { bool heart; float wx, off, o = 1, hitT = 0; };
static std::vector<Valve> valves;
float beatPh = 0;
static void addValve(bool heart, float off) { valves.push_back({heart, camX + W + 90, off}); }
void valvesReset() { valves.clear(); beatPh = 0; }
static float valveOpen(const Valve& v) {
  // once the boss is near, the valves stay open and scroll away
  if (phase != INTRO && phase != FIGHT) return std::min(1.f, v.o + 0.04f);
  float u = std::fmod(beatPh / 3 + v.off, 1.f);
  // every third beat: closed, opening, open (a good while), closing
  float c0 = v.heart ? 0.18f : 0.15f, c1 = v.heart ? 0.28f : 0.25f, c2 = v.heart ? 0.86f : 0.88f;
  if (u < c0) return 0;
  if (u < c1) return (u - c0) / (c1 - c0);
  if (u < c2) return 1;
  return 1 - (u - c2) / (1 - c2);
}
// the two leaflets as segments from the hinge in the wall to the tip
struct Leaf { float x1, y1, x2, y2, len, a; bool flip; };
static int leaflets(const Valve& v, Leaf out[2]) {
  float x = v.wx - camX, fy = floorAt(x), cy = ceilAt(x), mid = (fy + std::max(cy, 0.f)) / 2;
  float a = v.o * 1.2f;
  float lb = fy - mid + 16, lt = mid - std::max(cy, -20.f) + 16;
  int n = 0;
  out[n++] = {x, fy + 8, x + std::sin(a) * lb, fy + 8 - std::cos(a) * lb, lb, a, false};
  if (cy > -20) out[n++] = {x, cy - 8, x + std::sin(a) * lt, cy - 8 + std::cos(a) * lt, lt, a, true};
  return n;
}
struct SegHit { float d, qx, qy; };
static SegHit segHit(float px, float py, const Leaf& s) {
  float dx = s.x2 - s.x1, dy = s.y2 - s.y1, l2 = dx * dx + dy * dy;
  if (l2 == 0) l2 = 1;
  float u = U::clamp(((px - s.x1) * dx + (py - s.y1) * dy) / l2, 0, 1), qx = s.x1 + dx * u, qy = s.y1 + dy * u;
  return {std::hypot(px - qx, py - qy), qx, qy};
}
bool valveHit(float x, float y, float r) {
  for (auto& v : valves) {
    if (std::fabs(v.wx - camX - x) > 330) continue;
    Leaf ls[2];
    int n = leaflets(v, ls);
    for (int i = 0; i < n; i++) if (segHit(x, y, ls[i]).d < r + 9) { v.hitT = 0.08f; return true; }
  }
  return false;
}
void valvesUpdate(float dt) {
  Player& p = player;
  for (auto& v : valves) {
    float o = valveOpen(v);
    if (v.o > 0.6f && o <= 0.6f && std::fabs(v.wx - camX - W / 2) < W / 2 + 60) A::sfx(v.heart ? "heartvalve" : "veinvalve");
    v.o = o; v.hitT = std::max(0.f, v.hitT - dt);
    if (p.dead || p.entering) continue;
    Leaf ls[2];
    int n = leaflets(v, ls);
    for (int i = 0; i < n; i++) {
      SegHit h = segHit(p.x, p.y, ls[i]);
      float m = p.r + 13;
      if (h.d >= m) continue;
      // pushed out of the leaflet; a closing leaflet hurts
      float nx = (p.x - h.qx) / (h.d != 0 ? h.d : 1), ny = (p.y - h.qy) / (h.d != 0 ? h.d : 1);
      p.x = h.qx + (h.d != 0 ? nx : -1) * m; p.y = h.qy + (h.d != 0 ? ny : 0) * m;
      p.vx = std::min(p.vx, -80.f);
      if (o < 0.9f) hurt(v.heart ? 20 : 12);
    }
  }
  valves.erase(std::remove_if(valves.begin(), valves.end(), [](const Valve& v) { return v.wx - camX <= -200; }), valves.end());
}
void drawRooted(Canvas& ctx) {
  for (auto& v : valves) {
    float x = v.wx - camX;
    if (x < -200 || x > W + 200) continue;
    const char* key = v.heart ? "valveH" : "valveV";
    const Img* im = Gfx::get(key);
    // where the leaflet pictures have their root and their tip (fraction of the width)
    float base = v.heart ? 0.27f : 0.416f, tip = v.heart ? 0.946f : 0.936f;
    Leaf ls[2];
    int n = leaflets(v, ls);
    for (int i = 0; i < n; i++) {
      const Leaf& s = ls[i];
      ctx.save(); ctx.translate(s.x1, s.y1);
      if (s.flip) ctx.scale(1, -1);
      ctx.rotate(s.a);
      if (im) {
        // the leaflet leans in its picture: turn it so that its root-to-tip line lies on the hinge-to-tip line
        float dx = (tip - base) * im->w, lean = std::atan2(dx, im->h), k = (s.len + 26) / std::hypot(dx, im->h);
        ctx.rotate(-lean);
        ctx.smoothing(false);
        ctx.drawImage(*im, -base * im->w * k, -im->h * k + 16, im->w * k, im->h * k);
        if (v.hitT > 0) { ctx.globalAlpha(0.3); ctx.drawImage(*Gfx::get(key, true), -base * im->w * k, -im->h * k + 16, im->w * k, im->h * k); ctx.globalAlpha(1); }
      }
      ctx.restore();
    }
  }
}

/* ---------- the heart ---------- */
static void heart() {
  // crawls along the wall, stops, and sends a bolt straight across the vessel
  {
    auto& d = def("hcrawler", 34, 28, 14, 450, "h_crawler");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 50; if (e.side == NOSIDE) e.side = FLOOR; place(e, 14); e.cool = U::rand(0.8f, 1.6f); e.st = 0; };
    d.update = [](Enemy& e, float dt) {
      if (e.st == 0) { e.x -= (flow + 70) * dt; place(e, 14); e.cool -= dt; if (e.cool <= 0 && e.x < W - 60 && e.x > 160) { e.st = 1; e.ct = 0; A::sfx("charge"); } }
      else {
        e.x -= flow * dt; place(e, 14); e.ct += dt;
        Player& p = player;
        if (e.ct > 0.75f && e.ct < 1.25f && !p.dead && std::fabs(p.x - e.x) < 12 + p.r) hurt(24);
        if (e.ct > 0.75f && !e.fired) { e.fired = true; A::sfx("laser"); }
        if (e.ct > 1.4f) { e.st = 0; e.fired = false; e.cool = U::rand(1.8f, 2.6f) / bmul(); }
      }
    };
    d.burst = [](Enemy& e) { zap(e.x, e.y, 20); sp(e.x, e.y, 16, Rgb(120, 220, 255)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      if (e.st == 1) {
        float top = std::max(0.f, ceilAt(e.x)), bot = std::min(H, floorAt(e.x));
        if (e.ct < 0.75f) {
          ctx.strokeStyle(rgba(140, 230, 255, 0.15f + 0.3f * std::fabs(std::sin(e.ct * 30)))); ctx.lineWidth(2); ctx.lineDash({6, 8});
          ctx.beginPath(); ctx.moveTo(e.x, top); ctx.lineTo(e.x, bot); ctx.stroke(); ctx.lineDash({});
        } else if (e.ct < 1.25f) bolt(ctx, e.x, e.flip ? top : bot, e.x, e.flip ? bot : top, 3, 1 - (e.ct - 0.75f) * 1.6f, (int)std::floor(e.ct * 30));
      }
      ctx.save(); ctx.translate(e.x, e.y); if (e.flip) ctx.scale(1, -1);
      Gfx::draw(ctx, "h_crawler", 0, 0, 0, 1, white);
      ctx.restore();
    };
  }
  // charges with the heartbeat and lets go every fourth beat
  {
    auto& d = def("hmine", 30, 24, 24, 350, "h_mine");
    d.init = [](Enemy& e) { e.vx = -scroll * 0.6f - 30; e.baseY = e.y; e.beats = 0; e.last = -1; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.4f) * 18; e.ang = std::sin(e.t * 0.9f) * 0.3f;
      int b = (int)std::floor(t * Gfx::bpm / 60);
      if (b != e.last) {
        if (e.last >= 0) { e.beats++; if (e.beats % 4 == 0 && canShoot(e)) { ring(e.x, e.y, 10 + lvl(), 170 * bmul(), e.t, EO().K("h_spark").Solid(0.9f).R(9)); A::sfx("zap"); } }
        e.last = b;
      }
    };
    d.burst = [](Enemy& e) { zap(e.x, e.y, 26); sp(e.x, e.y, 20, Rgb(120, 220, 255)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      Gfx::draw(ctx, "h_mine", e.x, e.y, e.ang, 1, white);
      ctx.comp(Comp::Lighter);
      Gfx::glowAt(ctx, Rgb(120, 230, 255), e.x, e.y, 20 + (e.beats % 4) * 8.f, 0.3f + 0.15f * (e.beats % 4) + 0.3f * Gfx::beat(t));
      ctx.comp(Comp::SourceOver);
    };
  }
  // keeps a shield of clotted membrane towards the sub; it only drops it to fire
  {
    auto& d = def("hshield", 60, 30, 28, 700, "h_shield");
    d.init = [](Enemy& e) { e.vx = -90; e.baseY = e.y; e.face = U::PI; e.fireT = 1.6f; e.open = 0; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; if (e.x < W * 0.72f && e.t < 8) e.vx = U::lerp(e.vx, -15, dt); else if (e.t >= 8) e.vx -= 60 * dt;
      e.y = safeY(e.baseY + std::sin(e.t * 0.8f) * 50, 30, e.x);
      e.face += U::clamp(U::angDiff(aim(e), e.face), -1.2f * dt, 1.2f * dt);
      e.open = std::max(0.f, e.open - dt);
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) { e.fireT = 2.4f / bmul(); e.open = 0.9f; for (int k = -1; k <= 1; k++) eshot(e.x - 20, e.y, e.face + k * 0.18f, 260 * bmul()); A::sfx("eshot2"); }
    };
    // shots from the front bounce off the shield
    d.blocks = [](Enemy& e, float x, float y) { return e.open <= 0 && std::fabs(U::angDiff(std::atan2(y - e.y, x - e.x), e.face)) < 1.1f; };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 24, Rgb(220, 80, 90)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      Gfx::draw(ctx, "h_shield", e.x, e.y, 0, 1, white && e.open > 0);
      if (e.open <= 0) {
        ctx.comp(Comp::Lighter);
        ctx.strokeStyle("rgba(255,170,170,0.35)"); ctx.lineWidth(3);
        ctx.beginPath(); ctx.arc(e.x, e.y, 38, e.face - 0.9f, e.face + 0.9f); ctx.stroke();
        ctx.comp(Comp::SourceOver);
      }
    };
  }
  // a sac on the wall full of clot shards: it bursts when the sub comes near or when it is shot
  {
    auto& d = def("hcyst", 40, 26, 26, 400);
    d.rooted = true; d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 60; if (e.side == NOSIDE) e.side = FLOOR; place(e, 22); };
    d.update = [](Enemy& e, float dt) {
      e.x -= flow * dt; place(e, 22);
      Player& p = player;
      if (!p.dead && std::fabs(p.x - e.x) < 150 && e.x < W - 40) { e.popped = true; killEnemy(e, false); }
    };
    d.onDeath = [](Enemy& e) {
      if (phase == BOSSDEATH) return;
      int n = 6 + lvl() * 2;
      for (int i = 0; i < n; i++) {
        float a = (e.flip ? 0.2f : -0.2f - U::PI * 0.6f) + (float)i / n * U::PI * 0.6f + (e.flip ? U::PI * 0.2f : 0);
        float vx = std::cos(a) * 160, vy = (e.flip ? 1 : -1) * std::fabs(std::sin(a)) * 160;
        spawn("hshard", SO(e.x, e.y).ns().set([vx, vy](Enemy& s) { s.vx = vx; s.vy = vy; }));
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 24, Rgb(180, 30, 50)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      float w = floorAt(e.x), c = ceilAt(e.x), base = e.flip ? c : w, s = 1 + std::sin(e.t * 6) * 0.05f + Gfx::beat(t) * 0.08f;
      ctx.save(); ctx.translate(e.x, base); if (e.flip) ctx.scale(1, -1);
      ctx.scale(s, s); Gfx::draw(ctx, "h_cyst", 0, -26, 0, 1, white); ctx.restore();
    };
  }
  // clot shards: they all dart forward on the heartbeat
  {
    auto& d = def("hshard", 4, 11, 8, 40, "h_shard");
    d.noDrop = true;
    d.init = [](Enemy& e) { e.last = -1; e.rot = U::rand(U::TAU); };
    d.update = [](Enemy& e, float dt) {
      int b = (int)std::floor(t * Gfx::bpm / 60);
      if (b != e.last && e.t > 0.3f) { e.last = b; if (!player.dead) { float a = aim(e) + U::rand(-0.3f, 0.3f); e.vx = std::cos(a) * 330; e.vy = std::sin(a) * 330; } }
      e.vx *= std::max(0.f, 1 - dt * 2.2f); e.vy *= std::max(0.f, 1 - dt * 2.2f);
      e.x += (e.vx - flow * 0.3f) * dt; e.y += e.vy * dt; e.rot += dt * 5;
      if (e.t > 9) e.vx -= 200 * dt;
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 8, Rgb(200, 30, 40)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "h_shard", e.x, e.y, e.rot, 1.1f, white); };
  }
  // fibrillation: twitches and jumps a short way on every beat, sparking
  {
    auto& d = def("hjelly", 36, 26, 24, 450, "h_jelly");
    d.init = [](Enemy& e) { e.vx = -70; e.last = -1; e.jx = 0; e.jy = 0; };
    d.update = [](Enemy& e, float dt) {
      int b = (int)std::floor(t * Gfx::bpm / 60);
      if (b != e.last) {
        e.last = b; float a = U::rand(U::TAU); e.jx = std::cos(a) * 520; e.jy = std::sin(a) * 520; A::sfx("zap");
        if (canShoot(e) && b % 2 == 0) for (int k = 0; k < 3; k++) eshot(e.x, e.y, aim(e) + (k - 1) * 0.25f, 200 * bmul(), EO().K("h_spark").Solid(0.8f).R(8));
      }
      e.jx *= std::max(0.f, 1 - dt * 9); e.jy *= std::max(0.f, 1 - dt * 9);
      e.x += (e.vx + e.jx) * dt; e.y = safeY(e.y + e.jy * dt, 28, e.x);
    };
    d.burst = [](Enemy& e) { zap(e.x, e.y, 20); sp(e.x, e.y, 22, Rgb(255, 80, 100)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      Gfx::draw(ctx, "h_jelly", e.x + (U::random() - 0.5f) * 3, e.y, 0, 1 + std::sin(e.t * 25) * 0.03f, white);
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(140, 230, 255), e.x, e.y, 30, 0.2f + 0.4f * Gfx::beat(t)); ctx.comp(Comp::SourceOver);
    };
  }
  // lancets cross the vessel diagonally in a pack, one after the other
  {
    auto& d = def("hlancet", 14, 34, 9, 200, "h_lancet");
    d.init = [](Enemy& e) { e.vx = -U::rand(420, 480) * bmul(); e.ang = std::atan2(e.vy, -e.vx) * -1; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y += e.vy * dt;
      float top = std::max(0.f, ceilAt(e.x)) + 16, bot = floorAt(e.x) - 16;
      if (e.y < top) { e.y = top; e.vy = std::fabs(e.vy); }
      if (e.y > bot) { e.y = bot; e.vy = -std::fabs(e.vy); }
      e.ang = std::atan2(e.vy, e.vx) - U::PI;
      if (U::random() < 0.5f) Fx::spark(e.x + 30, e.y, 60, 0, 0.2f, 3, Rgb(255, 160, 160), 1.2f);
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 14, Rgb(220, 200, 220)); };
  }
  PAT["crawlersH"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.2f, [i] { spawn("hcrawler", SO().set([i](Enemy& e) { e.side = sideOf(i); })); }); }};
  PAT["mines"] = {4.5f, [] { for (int i = 0; i < more(3); i++) q(i * 0.8f, [] { spawn("hmine", SO().Y(U::rand(150, H - 190))); }); }};
  PAT["shields"] = {6, [] { for (int i = 0; i < more(2); i++) q(i * 1.4f, [] { spawn("hshield", SO().Y(U::rand(180, H - 220))); }); }};
  PAT["cysts"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.5f, [i] { spawn("hcyst", SO().set([i](Enemy& e) { e.side = sideOf(i); })); }); }};
  PAT["jellies"] = {5, [] { for (int i = 0; i < more(2); i++) q(i * 1.1f, [] { spawn("hjelly", SO().Y(U::rand(170, H - 210))); }); }};
  PAT["lancets"] = {4, [] {
    bool down = U::random() < 0.5f;
    float y0 = down ? 140 : H - 180;
    for (int i = 0; i < more(5); i++) q(i * 0.22f, [down, y0] { spawn("hlancet", SO().Y(y0).set([down](Enemy& e) { e.vy = (down ? 1 : -1) * 150.f; })); });
  }};
  PAT["valvesH"] = {5, [] { addValve(true, 0); }};
  PAT["valvesV"] = {9, [] { addValve(false, 0); q(6.5f, [] { addValve(false, 0.45f); }); }};
}

/* ---------- the lungs ---------- */
static void lungs() {
  // a chain of cocci: shoot a link in the middle and it splits into two chains
  {
    auto& d = def("coccus", 9, 13, 13, 90, "l_coccus");
    d.free = true;
    d.init = [](Enemy& e) { e.hist.clear(); e.vx = -170 * bmul(); if (std::isnan(e.amp) || e.amp == 0) e.amp = 90; e.baseY = e.y; };
    d.update = [](Enemy& e, float dt) {
      if (e.t < 0) { e.hidden = true; return; }
      e.hidden = false;
      Enemy* lead = e.lead && !e.lead->dead ? e.lead.get() : nullptr;
      if (lead) {
        // follow the link in front, a fixed distance behind
        int k = std::min((int)lead->hist.size() - 1, 4);
        if (k >= 0) { e.x += (lead->hist[k].x - e.x) * std::min(1.f, dt * 14); e.y += (lead->hist[k].y - e.y) * std::min(1.f, dt * 14); }
        else e.x += e.vx * dt;
      } else {
        if (!e.head) { e.head = true; e.baseY = e.y; e.t0 = e.t; e.ph = U::rand(U::TAU); e.amp = U::rand(60, 110); }
        e.x += e.vx * dt;
        e.y = safeY(e.baseY + std::sin((e.t - e.t0) * 2.4f + e.ph) * e.amp, 16, e.x);
      }
      e.hist.insert(e.hist.begin(), {e.x + 2, e.y});
      if (e.hist.size() > 6) e.hist.pop_back();
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 11, Rgb(170, 90, 220)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "l_coccus", e.x, e.y, 0, e.head ? 1.15f : 1, white); };
  }
  // crawls along the wall and lets tar drip; tar sticks to the hull
  {
    auto& d = def("tarslug", 40, 34, 15, 450, "l_tarslug");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 60; if (e.side == NOSIDE) e.side = CEIL; place(e, 14); e.dripT = 0.6f; };
    d.update = [](Enemy& e, float dt) {
      e.x -= (flow + 35) * dt; place(e, 14);
      e.dripT -= dt;
      if (e.dripT <= 0 && canShoot(e)) {
        e.dripT = U::rand(0.5f, 0.9f) / bmul();
        eshotV(e.x + U::rand(-20, 20), e.y + (e.flip ? 10 : -10), -20, e.flip ? 40 : -260, EO().K("l_tar").Solid(0.8f).R(9).Gr(420).D(10).Hit(glue(1.2f)));
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(40, 20, 30)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { ctx.save(); ctx.translate(e.x, e.y); if (e.flip) ctx.scale(1, -1); Gfx::draw(ctx, "l_tarslug", 0, 0, 0, 1, white); ctx.restore(); };
  }
  // a puffball: shot or touched it bursts into a cloud of spores that hangs in the air
  {
    auto& d = def("puff", 24, 28, 28, 350, "l_puff");
    d.init = [](Enemy& e) { e.vx = -70; e.baseY = e.y; };
    d.update = [](Enemy& e, float dt) { e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t * 1.2f) * 30; e.ang = std::sin(e.t) * 0.2f; };
    d.onDeath = [](Enemy& e) { if (phase != BOSSDEATH) spawn("cloud", SO(e.x, e.y).ns()); };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 24, Rgb(200, 190, 150)); };
  }
  {
    auto& d = def("cloud", 1, 70, 60, 0);
    d.hazard = true; d.free = true;
    d.init = [](Enemy& e) { e.life = 5; };
    d.update = [](Enemy& e, float dt) {
      e.x -= (flow * 0.8f + 20) * dt; e.life -= dt;
      Player& p = player;
      if (!p.dead && hitE(e, p.x, p.y, 0)) { p.glue = std::max(p.glue, 0.25f); if (!cheat && !god) { run.energy -= 9 * dt; if (run.energy <= 0) { p.inv = 0; hurt(1); } } }
      if (e.life <= 0) e.dead = true;
    };
    d.draw = [](Canvas& ctx, Enemy& e, bool) {
      // soft puffs of spores
      float a = std::min({1.f, e.life, e.t * 3}) * 0.55f;
      for (int i = 0; i < 7; i++) {
        float ang = i * 0.9f + e.t * 0.3f, r = 46 + 12 * std::sin(e.t * 2 + i);
        Gfx::glowAt(ctx, Rgb(190, 180, 110), e.x + std::cos(ang) * 34, e.y + std::sin(ang) * 24, r, a);
      }
      for (int i = 0; i < 5; i++) {
        float ang = e.t * (0.5f + i * 0.1f) + i;
        ctx.fillStyle("rgba(230,220,150,0.7)"); ctx.fillRect(e.x + std::cos(ang) * (20 + i * 9), e.y + std::sin(ang * 1.3f) * (14 + i * 6), 3, 3);
      }
    };
  }
  // pollen: spiky, bounces from wall to wall and gets faster with every bounce
  {
    auto& d = def("pollen", 30, 20, 20, 400, "l_pollen");
    d.init = [](Enemy& e) { e.vx = -160; e.vy = (U::random() < 0.5f ? -1 : 1) * 200.f; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y += e.vy * dt; e.ang += dt * 4;
      float top = std::max(26.f, ceilAt(e.x)) + 20, bot = std::min(H - 26, floorAt(e.x)) - 20;
      if (e.y < top || e.y > bot) { e.y = U::clamp(e.y, top, bot); e.vy = -e.vy * 1.12f; e.vx *= 1.08f; A::sfx("bounce"); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 18, Rgb(255, 200, 60)); };
  }
  // dust mites walk upside down under the airway roof and drop onto the sub
  {
    auto& d = def("mite", 28, 26, 18, 400, "l_mite");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 50; e.side = CEIL; place(e, 18); e.st = 0; };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) {
        e.x -= (flow + 50) * dt; place(e, 18);
        if (!p.dead && std::fabs(p.x + p.vx * 0.35f - e.x) < 40 && e.x < W - 30) { e.st = 1; e.vy = 60; A::sfx("dart"); }
      } else {
        e.vy += 900 * dt; e.y += e.vy * dt; e.x -= flow * dt;
        if (e.y > floorAt(e.x) - 18) { e.y = floorAt(e.x) - 18; e.st = 2; e.side = FLOOR; Fx::hitSpark(e.x, e.y + 14, Rgb(220, 220, 200), 5); }
      }
      if (e.st == 2) { e.x -= (flow + 90) * dt; place(e, 18); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 16, Rgb(230, 220, 210)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { ctx.save(); ctx.translate(e.x, e.y); if (e.st == 0) ctx.scale(1, -1); Gfx::draw(ctx, "l_mite", 0, 0, 0, 1, white); ctx.restore(); };
  }
  // a wraith of soot: it fades in and out and can only be hit while it is there
  {
    auto& d = def("smoke", 26, 30, 22, 500, "l_smoke");
    d.init = [](Enemy& e) { e.vx = -90; e.fade = 0; };
    d.update = [](Enemy& e, float dt) {
      e.fade = 0.5f + 0.5f * std::sin(e.t * 1.6f);
      e.hidden = e.fade < 0.25f;
      if (!player.dead) e.y += (player.y - e.y) * std::min(1.f, dt * 0.8f);
      e.x += e.vx * dt;
      if (e.fade > 0.95f && !e.fired && canShoot(e)) { e.fired = true; for (int k = -2; k <= 2; k++) eshot(e.x - 20, e.y, aim(e) + k * 0.16f, 230 * bmul(), EO().K("e_fire")); A::sfx("eshot"); }
      if (e.fade < 0.5f) e.fired = false;
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(110, 100, 90)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { ctx.globalAlpha(std::max(0.12f, e.fade)); Gfx::draw(ctx, "l_smoke", e.x, e.y, 0, 1, white); ctx.globalAlpha(1); };
  }
  // a sheet of mucus across the airway: the sub has to shoot its way through
  {
    auto& d = def("mucus", 22, 22, 40, 60, "l_mucus");
    d.anchored = true; d.noDrop = true; d.noTouch = true;
    d.init = [](Enemy& e) { e.x = W + 40 + e.col * 26.f; };
    d.update = [](Enemy& e, float dt) {
      e.x -= flow * dt;
      Player& p = player;
      if (!p.dead && std::fabs(p.x - e.x) < e.rx + p.r && std::fabs(p.y - e.y) < e.ry + p.r) { p.x = e.x - e.rx - p.r; p.vx = std::min(p.vx, 0.f); p.glue = std::max(p.glue, 0.3f); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 14, Rgb(200, 220, 120)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "l_mucus", e.x, e.y, 0, 0.45f, white, 0.9f); };
  }
  PAT["strep"] = {4.5f, [] {
    int n = 8 + lvl() * 2;
    float y = U::rand(220, 460);
    EP prev;
    for (int i = 0; i < n; i++) {
      EP e = spawn("coccus", SO(W + 40, y).set([i](Enemy& c) { c.t = -i * 0.08f; }));
      e->lead = prev; prev = e; e->head = i == 0; e->t0 = 0;
    }
  }};
  PAT["tar"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.3f, [i] { spawn("tarslug", SO().set([i](Enemy& e) { e.side = i % 2 ? FLOOR : CEIL; })); }); }};
  PAT["puffs"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.2f, [] { spawn("puff", SO().Y(U::rand(180, H - 220))); }); }};
  PAT["pollen"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.0f, [] { spawn("pollen", SO().Y(U::rand(200, 450))); }); }};
  PAT["mites"] = {4.5f, [] { for (int i = 0; i < more(3); i++) q(i * 1.0f, [] { spawn("mite"); }); }};
  PAT["smoke"] = {5, [] { for (int i = 0; i < more(2); i++) q(i * 1.4f, [] { spawn("smoke", SO().Y(U::rand(180, H - 220))); }); }};
  PAT["mucus"] = {5, [] {
    // a wall of mucus from roof to floor, two layers thick
    float x = W + 40, top = std::max(0.f, ceilAt(x)) + 30, bot = floorAt(x) - 30;
    for (int c = 0; c < 2; c++) for (float y = top; y < bot; y += 74) spawn("mucus", SO().Y(y + 37).ns().set([c](Enemy& e) { e.col = c; }));
    q(1.5f, [] { PAT["strep"].run(); });
  }};
}

/* ---------- the liver ---------- */
static void liver() {
  // Kupffer cells sit in the wall and lash out with their tendrils when the sub passes
  {
    auto& d = def("kupffer", 50, 30, 26, 600, "v_kupffer");
    d.rooted = true; d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 60; if (e.side == NOSIDE) e.side = FLOOR; place(e, 26); e.cool = 0.5f; e.lash = false; };
    d.update = [](Enemy& e, float dt) {
      e.x -= flow * dt; place(e, 26);
      Player& p = player;
      e.cool -= dt;
      if (!e.lash && e.cool <= 0 && !p.dead && U::dist2(p.x, p.y, e.x, e.y) < 330 * 330 && e.x < W - 30) { e.lash = true; e.lashA = aim(e); e.lashT = 0; e.lashHit = false; }
      if (e.lash) {
        e.lashT += dt;
        if (e.lashT > 0.55f && e.lashT < 0.9f && !e.lashHit && !p.dead) {
          float dx = std::cos(e.lashA) * 340, dy = std::sin(e.lashA) * 340;
          float u = U::clamp(((p.x - e.x) * dx + (p.y - e.y) * dy) / (dx * dx + dy * dy), 0, 1);
          if (std::hypot(p.x - (e.x + dx * u), p.y - (e.y + dy * u)) < 12 + p.r) { e.lashHit = true; hurt(22); p.glue = std::max(p.glue, 0.8f); }
        }
        if (e.lashT > 1.0f) { e.lash = false; e.cool = 1.6f / bmul(); }
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 26, Rgb(200, 170, 240)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      float base = e.flip ? ceilAt(e.x) : floorAt(e.x);
      ctx.save(); ctx.translate(e.x, base); if (e.flip) ctx.scale(1, -1);
      Gfx::draw(ctx, "v_kupffer", 0, -30, std::sin(e.t * 1.5f) * 0.05f, 1, white); ctx.restore();
      if (e.lash) {
        float lt = e.lashT, k = lt < 0.55f ? lt / 0.55f * 0.25f : lt < 0.9f ? 1 : 1 - (lt - 0.9f) * 10;
        float len = 340 * k, ex = e.x + std::cos(e.lashA) * len, ey = e.y + std::sin(e.lashA) * len;
        ctx.lineCap(BL_STROKE_CAP_ROUND);
        ctx.strokeStyle("rgba(60,30,80,0.9)"); ctx.lineWidth(9); ctx.beginPath(); ctx.moveTo(e.x, e.y); ctx.quadraticCurveTo((e.x + ex) / 2 + std::sin(lt * 30) * 12, (e.y + ey) / 2, ex, ey); ctx.stroke();
        ctx.strokeStyle("rgba(220,190,255,0.95)"); ctx.lineWidth(4); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT);
        if (lt < 0.55f) {
          ctx.strokeStyle("rgba(220,190,255,0.25)"); ctx.lineWidth(2); ctx.lineDash({8, 8});
          ctx.beginPath(); ctx.moveTo(e.x, e.y); ctx.lineTo(e.x + std::cos(e.lashA) * 340, e.y + std::sin(e.lashA) * 340); ctx.stroke(); ctx.lineDash({});
        }
      }
    };
  }
  // flukes come in pairs: kill one and the other goes berserk
  {
    auto& d = def("fluke", 34, 30, 15, 500, "v_fluke");
    d.init = [](Enemy& e) { e.vx = -120; e.baseY = e.y; e.fireT = 1.5f; };
    d.update = [](Enemy& e, float dt) {
      bool rage = e.mate && e.mate->dead;
      if (rage && !e.raged) { e.raged = true; Fx::text(e.x, e.y - 30, "ENRAGED", Rgb(255, 120, 120), 14); A::sfx("roar"); }
      float spd = rage ? 2.2f : 1;
      e.x += e.vx * spd * dt;
      e.y = safeY(e.baseY + std::sin(e.t * 2 * spd + (e.side2 ? U::PI : 0)) * 90, 18, e.x);
      e.ang = std::sin(e.t * 2 * spd) * 0.25f;
      e.fireT -= dt;
      if (e.fireT <= 0 && canShoot(e)) { e.fireT = (rage ? 0.5f : 1.8f) / bmul(); eshot(e.x - 24, e.y, aim(e), 260 * bmul()); A::sfx("eshot"); }
      if (rage && e.x < W * 0.4f) e.vx = std::fabs(e.vx) * 0.3f; else if (rage && e.x > W * 0.85f) e.vx = -std::fabs(e.vx);
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 18, Rgb(230, 180, 170)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      Gfx::draw(ctx, "v_fluke", e.x, e.y, e.ang, 1, white);
      if (e.raged) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 60, 60), e.x, e.y, 36, 0.35f); ctx.comp(Comp::SourceOver); }
    };
  }
  // gallstones roll along the floor, hard to break; broken, they burst into splinters
  {
    auto& d = def("gallstone", 90, 26, 24, 600, "v_gallstone");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 50; e.vy = 0; e.y = floorAt(e.x) - 24; e.rot = 0; e.fired = false; };
    d.update = [](Enemy& e, float dt) {
      e.x -= (flow + 120 * bmul()) * dt; e.rot -= dt * 5;
      float fy = floorAt(e.x) - 24;
      // (fired = in the air)
      if (e.fired) { e.vy += 900 * dt; e.y += e.vy * dt; if (e.y >= fy) { e.y = fy; e.fired = false; e.vy = 0; Fx::shake = std::max(Fx::shake, 3.f); A::sfx("bounce"); } }
      else { e.y = fy; if (U::random() < dt * 0.9f) { e.fired = true; e.vy = -U::rand(220, 380); } }
    };
    d.onDeath = [](Enemy& e) { if (phase != BOSSDEATH && e.byPlayer) for (int i = 0; i < 7; i++) eshot(e.x, e.y, -U::PI + i / 6.f * U::PI, U::rand(180, 260), EO().K("w_stone").Solid(1).R(8).Gr(300).Spin(6)); };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 22, Rgb(220, 190, 90)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "v_gallstone", e.x, e.y, e.rot, 1, white); };
  }
  // toxin droplets split in three when they are shot – twice
  {
    auto& d = def("toxin", 16, 18, 20, 150, "v_toxin");
    d.init = [](Enemy& e) {
      static const float SC[3] = {1, 0.7f, 0.48f}, HP[3] = {1, 0.6f, 0.35f};
      e.sc = SC[e.gen]; e.rx *= e.sc; e.ry *= e.sc; e.hp *= HP[e.gen];
      if (e.vx == 0) e.vx = -110;
      e.baseY = e.y;
    };
    d.update = [](Enemy& e, float dt) {
      e.vy *= std::max(0.f, 1 - dt * 2); e.baseY += e.vy * dt;
      e.x += e.vx * dt; e.y = safeY(e.baseY + std::sin(e.t * 3) * 14, 14, e.x);
      if (!player.dead && e.t > 0.6f) e.baseY += U::clamp(player.y - e.baseY, -40, 40) * dt;
    };
    d.onDeath = [](Enemy& e) {
      if (!e.byPlayer || e.gen >= 2 || phase == BOSSDEATH) return;
      for (int i = 0; i < 3; i++) { int g = e.gen + 1; spawn("toxin", SO(e.x, e.y).ns().set([g, i](Enemy& c) { c.gen = g; c.vx = -110.f - i * 30; c.vy = (i - 1) * 260.f; })); }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 14 * e.sc, Rgb(170, 230, 60)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) {
      Gfx::draw(ctx, "v_toxin", e.x, e.y, 0, e.sc, white);
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(170, 255, 60), e.x, e.y, 30 * e.sc, 0.3f); ctx.comp(Comp::SourceOver);
    };
  }
  // fat globules drift with the flow: harmless, but they push the sub and swallow shots
  {
    auto& d = def("fat", 40, 30, 30, 0, "v_fat");
    d.noDrop = true; d.noTouch = true; d.free = true;
    d.init = [](Enemy& e) { e.vx = -scroll - U::rand(30, 60); e.baseY = e.y; e.sc = U::rand(0.8f, 1.15f); e.rx = e.ry = 30 * e.sc; };
    d.update = [](Enemy& e, float dt) {
      e.x += e.vx * dt; e.y = e.baseY + std::sin(e.t + e.baseY) * 10;
      Player& p = player;
      if (!p.dead && !p.entering) { float dx = p.x - e.x, dy = p.y - e.y, dd = std::hypot(dx, dy), m = e.rx + p.r + 6; if (dd < m && dd > 0.1f) { p.x += dx / dd * (m - dd) * 0.6f; p.y += dy / dd * (m - dd) * 0.6f; } }
      for (int j = (int)eb.size() - 1; j >= 0; j--) { EShot& b = eb[j]; if (U::dist2(b.x, b.y, e.x, e.y) < (b.o.r + e.rx) * (b.o.r + e.rx)) { eb.erase(eb.begin() + j); e.flash = 0.06f; } }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 26, Rgb(255, 230, 120)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "v_fat", e.x, e.y, 0, e.sc, white); };
  }
  // nanite leeches tunnel through the wall and burst out across the vessel at the sub
  {
    auto& d = def("leech", 30, 30, 11, 500, "v_leech");
    d.anchored = true;
    d.init = [](Enemy& e) { e.x = W + 40; if (e.side == NOSIDE) e.side = FLOOR; e.st = 0; e.hidden = true; place(e, -10); };
    d.update = [](Enemy& e, float dt) {
      Player& p = player;
      if (e.st == 0) {
        e.x -= (flow + 160) * dt; place(e, -10); e.hidden = true;
        if (U::random() < dt * 30) Fx::bubble(e.x, e.flip ? ceilAt(e.x) + 4 : floorAt(e.x) - 4, 0, e.flip ? 40 : -40, 2, 0.5f, 2, 0);
        if (!p.dead && e.x - p.x < 170 && e.x < W - 40) {
          e.st = 1; e.hidden = false; place(e, 10);
          float a = std::atan2(p.y - e.y, p.x - e.x);
          e.vx = std::cos(a) * 560; e.vy = std::sin(a) * 560; A::sfx("dart"); Fx::hitSpark(e.x, e.y, Rgb(255, 180, 120), 6);
        }
      } else {
        e.x += e.vx * dt; e.y += e.vy * dt; e.ang = std::atan2(e.vy, e.vx) - U::PI;
        if (e.t > 6 || e.y > floorAt(e.x) + 10 || e.y < ceilAt(e.x) - 10) killEnemy(e, false);
      }
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 16, Rgb(120, 40, 40)); };
    d.draw = [](Canvas& ctx, Enemy& e, bool white) { if (e.st) Gfx::draw(ctx, "v_leech", e.x, e.y, e.ang, 1, white); };
  }
  // spiderlings of the Scar Weaver
  {
    auto& d = def("spiderling", 8, 13, 10, 80, "w_spiderling");
    d.noDrop = true;
    d.init = [](Enemy& e) { e.vx = -60; e.vy = 80; };
    d.update = [](Enemy& e, float dt) {
      if (!player.dead && e.t > 0.6f) { float a = aim(e); e.vx += std::cos(a) * 380 * dt; e.vy += std::sin(a) * 380 * dt; }
      float s = std::hypot(e.vx, e.vy); if (s > 230) { e.vx *= 230 / s; e.vy *= 230 / s; }
      e.x += e.vx * dt; e.y = safeY(e.y + e.vy * dt, 10, e.x); e.ang = std::atan2(e.vy, e.vx) - U::PI;
    };
    d.burst = [](Enemy& e) { sp(e.x, e.y, 9, Rgb(40, 30, 30)); };
  }
  PAT["kupffer"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.4f, [i] { spawn("kupffer", SO().set([i](Enemy& e) { e.side = sideOf(i); })); }); }};
  PAT["flukes"] = {5, [] {
    for (int i = 0; i < std::max(1, more(1) - 1); i++) q(i * 2.2f, [] {
      float y = U::rand(250, 430);
      EP a = spawn("fluke", SO().Y(y)), b = spawn("fluke", SO(W + 110, y).set([](Enemy& e) { e.side2 = true; }));
      a->mate = b; b->mate = a;
    });
  }};
  PAT["stones"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.3f, [] { spawn("gallstone"); }); }};
  PAT["toxins"] = {4.5f, [] { for (int i = 0; i < more(2); i++) q(i * 1.1f, [] { spawn("toxin", SO().Y(U::rand(180, H - 220))); }); }};
  PAT["fat"] = {4, [] { for (int i = 0; i < 6; i++) q(i * 0.4f, [] { spawn("fat", SO(W + 60, U::rand(170, H - 210))); }); q(1.0f, [] { PAT["toxins"].run(); }); }};
  PAT["leeches"] = {4.5f, [] { for (int i = 0; i < more(3); i++) q(i * 0.9f, [i] { spawn("leech", SO().set([i](Enemy& e) { e.side = sideOf(i); })); }); }};
}

/* ---------- the Pacemaker ----------
   It hangs from the roof of the heart and sets the beat: faster and faster. Every few beats its core opens for a moment –
   the only time it can be hurt. On the beat it sends out a ring of current with a gap to slip through,
   and its electrode tentacles throw sparks; shot off, a tentacle hangs limp. */
struct Pacemaker : Boss {
  struct Arm { int i; float hp = 160, max = 160, a = 0, cool, fire = 0, flash = 0; bool dead = false; };
  struct Ring { float x, y, r, v, gap, gw; bool hit = false; };
  std::vector<Arm> arms;
  std::vector<Ring> rings;
  float swing = 0, openT = 0;
  int lastBeat = -1, beats = 0;
  Pacemaker() {
    name = "THE PACEMAKER"; call = "Warning! The Pacemaker has seized the heart!"; hp = maxHp = 2400; x = W + 400; cx = W - 300; bonus = 35000; rooted = true;
    y = 0;
    for (int i = 0; i < 3; i++) { Arm a; a.i = i; a.cool = 1 + i * 0.7f; arms.push_back(a); }
  }
  float top() { return std::max(0.f, ceilAt(x)); }
  Circ core() override { float s = std::sin(swing); return {x + s * 300 * 0.9f, top() + 300 + 6 * std::cos(t * 2), 52}; }
  Pt armBase(const Arm& k) { Circ c = core(); return {c.x + (k.i - 1) * 46.f, c.y + 30}; }
  Circ armTip(const Arm& k) { Pt o = armBase(k); float len = k.dead ? 120.f : 190.f; return {o.x + std::cos(k.a) * len, o.y + std::sin(k.a) * len, 22}; }
  Bounds bounds() override { Circ c = core(); return {c.x, c.y - 100, 140, 180}; }
  Hit test(float px, float py, float r) override {
    if (dying) return Hit();
    Circ c = core();
    for (auto& k : arms) if (!k.dead && circHit(armTip(k), px, py, r)) return part(&k);
    if (circHit(c, px, py, r)) return openT > 0 ? weak() : armor();
    if (std::fabs(px - c.x) < 120 && py < c.y - 20) return armor();
    return Hit();
  }
  void hitPart(void* pp, float dmg, float hx, float hy) override {
    if (!entered) return;
    Arm& k = *(Arm*)pp;
    k.hp -= dmg; k.flash = 0.06f; Fx::hitSpark(hx, hy, Rgb(160, 240, 255), 2); A::sfx("hit");
    if (k.hp <= 0 && !k.dead) { k.dead = true; Circ tp = armTip(k); zap(tp.x, tp.y, 40); sp(tp.x, tp.y, 26, Rgb(120, 220, 255)); addScore(1500, tp.x, tp.y); }
  }
  bool touch(const Player& p) override { Circ c = core(); return U::dist2(p.x, p.y, c.x, c.y) < (c.r + p.r) * (c.r + p.r) || (std::fabs(p.x - c.x) < 110 && p.y < c.y - 40); }
  void update(float dt) override {
    t += dt;
    bool P2 = hp < maxHp * 0.5f;
    // it drives the heart: the beat speeds up
    float want = dying ? 80.f : P2 ? 116.f : 92.f;
    Gfx::bpm += (want - Gfx::bpm) * std::min(1.f, dt * 0.5f);
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.9f); if (x < cx + 6) entered = true; }
    swing = std::sin(t * 0.7f) * 0.18f;
    for (auto& rg : rings) rg.r += rg.v * dt;
    rings.erase(std::remove_if(rings.begin(), rings.end(), [](const Ring& r) { return r.r >= 1500; }), rings.end());
    Player& p = player;
    for (auto& rg : rings) {
      if (p.dead || rg.hit) continue;
      float d = std::hypot(p.x - rg.x, p.y - rg.y);
      if (std::fabs(d - rg.r) < 10 + p.r) {
        float a = std::atan2(p.y - rg.y, p.x - rg.x);
        if (std::fabs(U::angDiff(a, rg.gap)) > rg.gw) { rg.hit = true; hurt(18); }
      }
    }
    for (auto& k : arms) {
      if (k.flash > 0) k.flash -= dt;
      Pt o = armBase(k);
      if (k.dead) { k.a += (U::PI / 2 + std::sin(t * 2 + k.i) * 0.2f - k.a) * std::min(1.f, dt * 3); continue; }
      // swing, then aim at the sub and fire a burst of sparks
      k.cool -= dt;
      float rest = U::PI / 2 + (k.i - 1) * 0.6f + std::sin(t * 1.3f + k.i) * 0.35f;
      if (k.fire > 0) {
        k.a += (std::atan2(p.y - o.y, p.x - o.x) - k.a) * std::min(1.f, dt * 3); k.fire -= dt;
        if (k.fire <= 0) { Circ tp = armTip(k); for (int s = -1; s <= 1; s++) eshot(tp.x, tp.y, k.a + s * 0.2f, 280 * bmul(), EO().K("h_spark").Solid(0.9f).R(9)); A::sfx("zap"); k.cool = (P2 ? 1.4f : 2.2f) + k.i * 0.3f; }
      } else { k.a += (rest - k.a) * std::min(1.f, dt * 2); if (k.cool <= 0 && entered && !dying) k.fire = 0.7f; }
    }
    if (dying || !entered) return;
    openT = std::max(0.f, openT - dt);
    int bt = (int)std::floor(G::t * Gfx::bpm / 60);
    if (bt != lastBeat) {
      lastBeat = bt; beats++;
      Circ c = core();
      // a new ring only when the screen has room for it: never more than one (two when hurt) on the way
      int live = 0;
      for (auto& rg : rings) if (rg.r < 1100) live++;
      if (beats % 2 == 0 && live < (P2 ? 2 : 1)) { rings.push_back({c.x, c.y, 50, P2 ? 360.f : 320.f, U::PI + U::rand(-0.8f, 0.8f), P2 ? 0.46f : 0.52f}); A::sfx("charge"); }
      if (beats % (P2 ? 3 : 4) == 0) { openT = P2 ? 1.2f : 1.5f; A::sfx("power"); }
    }
  }
  void draw(Canvas& ctx) override {
    float tp = top();
    // the organ hangs from the roof of the heart and swings
    ctx.save(); ctx.translate(x, tp - 30); ctx.rotate(-swing * 0.9f);
    Gfx::boss(ctx, "pace_body", 0, 0, 0.5f, 0.06f, 1, flash);
    ctx.restore();
  }
  void drawFront(Canvas& ctx) override {
    Circ c = core();
    float bt = Gfx::beat(G::t);
    for (auto& k : arms) {
      Pt o = armBase(k);
      Circ tp = armTip(k);
      Gfx::segment(ctx, "pace_arm", o.x, o.y, tp.x, tp.y, 30, 0.02f, 0.98f, k.flash, k.dead);
      if (!k.dead) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(130, 230, 255), tp.x, tp.y, k.fire > 0 ? 34 : 18, 0.5f + 0.3f * std::sin(t * 20)); ctx.comp(Comp::SourceOver); }
      else if (U::random() < 0.05f) zap(tp.x, tp.y, 6);
    }
    Gfx::boss(ctx, openT > 0 ? "pace_open" : "pace_shut", c.x, c.y, 0.5f, 0.5f, 1 + bt * 0.06f, flash);
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(120, 230, 255), c.x, c.y, openT > 0 ? 110 : 60, (openT > 0 ? 0.55f : 0.2f) + 0.25f * bt);
    ctx.comp(Comp::SourceOver);
    for (auto& rg : rings) {
      float a = std::max(0.f, 1 - rg.r / 1500);
      ctx.comp(Comp::Lighter);
      for (int pass = 0; pass < 2; pass++) {
        ctx.strokeStyle(pass == 0 ? rgba(80, 190, 255, 0.35f * a) : rgba(220, 250, 255, 0.9f * a)); ctx.lineWidth(pass == 0 ? 16 : 4);
        ctx.beginPath(); ctx.arc(rg.x, rg.y, rg.r, rg.gap + rg.gw, rg.gap - rg.gw + U::TAU); ctx.stroke();
      }
      ctx.comp(Comp::SourceOver);
    }
  }
};

/* ---------- the Bellows ----------
   A parasite balloon in the airway. Breathing in it swells and sucks the sub towards it; breathing out it shrinks,
   blows the sub back and spits mucus from three blowholes – which are open, and can be hurt, only while it breathes out. */
struct Bellows : Boss {
  struct Hole { int i; float dx, dy, hp = 800, max = 800, flash = 0; bool dead = false; };
  std::vector<Hole> holes;
  float phaseT = 0, sc = 1;
  bool exhale = false;
  Bellows() {
    name = "THE BELLOWS"; call = "Warning! The Bellows is drawing breath!"; hp = maxHp = 2400; x = W + 360; cx = W - 250; bonus = 45000;
    y = H / 2;
    const float P[3][2] = {{-0.22f, -0.36f}, {-0.19f, -0.06f}, {-0.22f, 0.34f}};
    for (int i = 0; i < 3; i++) { Hole h; h.i = i; h.dx = P[i][0]; h.dy = P[i][1]; holes.push_back(h); }
  }
  float iw() { const Img* im = Gfx::get("bel_body"); return im ? im->w : 420; }
  float ih() { const Img* im = Gfx::get("bel_body"); return im ? im->h : 380; }
  Circ holeAt(const Hole& h) { return {x + h.dx * iw() * sc, y + h.dy * ih() * sc, 34}; }
  Pt mouth() { return {x - 0.46f * iw() * sc, y - 0.02f * ih() * sc}; }
  Circ core() override { for (auto& h : holes) if (!h.dead) return holeAt(h); Pt m = mouth(); return {m.x, m.y, 0}; }
  Bounds bounds() override { return {x, y, 0.45f * iw() * sc, 0.45f * ih() * sc}; }
  Hit test(float px, float py, float r) override {
    if (dying) return Hit();
    for (auto& h : holes) if (!h.dead && circHit(holeAt(h), px, py, r)) return exhale ? part(&h) : armor();
    // shots fly on in front of a blowhole that is still open and only hit the balloon behind it
    for (auto& h : holes) { if (h.dead) continue; Circ P = holeAt(h); if (px < P.x && std::fabs(py - P.y) < P.r + r) return Hit(); }
    Bounds B = bounds();
    float dx = (px - B.x) / (B.rx + r), dy = (py - B.y) / (B.ry + r);
    return dx * dx + dy * dy < 1 ? armor() : Hit();
  }
  void hitPart(void* pp, float dmg, float hx, float hy) override {
    if (!entered || dying) return;
    Hole& h = *(Hole*)pp;
    h.hp = std::max(0.f, h.hp - dmg); h.flash = 0.06f; flash = 0.06f; Fx::hitSpark(hx, hy, Rgb(255, 200, 220), 2); A::sfx("hit");
    if (h.hp <= 0 && !h.dead) { h.dead = true; Circ P = holeAt(h); sp(P.x, P.y, 40, Rgb(230, 160, 180)); Fx::explode(P.x, P.y, 30, Fx::tinted(Rgb(255, 190, 200))); }
  }
  bool touch(const Player& p) override { Bounds B = bounds(); float dx = (p.x - B.x) / (B.rx + p.r), dy = (p.y - B.y) / (B.ry + p.r); return dx * dx + dy * dy < 1; }
  void update(float dt) override {
    t += dt;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.9f); if (x < cx + 6) entered = true; }
    for (auto& h : holes) if (h.flash > 0) h.flash -= dt;
    bool P2 = hp < maxHp * 0.5f;
    float cyc = P2 ? 4.6f : 6, inT = cyc * 0.56f;
    phaseT += dt; if (phaseT > cyc) phaseT -= cyc;
    bool wasEx = exhale;
    exhale = phaseT >= inT;
    float u = exhale ? (phaseT - inT) / (cyc - inT) : phaseT / inT;
    sc = exhale ? 1.22f - 0.36f * std::sin(u * U::PI / 2) : 0.86f + 0.36f * std::sin(u * U::PI / 2);
    y = H / 2 + std::sin(t * 0.6f) * 20;
    if (dying || !entered) return;
    Player& p = player;
    int alive = 0;
    float sum = 0;
    for (auto& h : holes) { if (!h.dead) alive++; sum += h.hp; }
    hp = sum;
    if (!alive) { hp = 1; bossDamage(1, true); return; }
    if (!p.dead && !p.entering) {
      // breathing in pulls, breathing out blows: weaker with every blowhole lost
      float f = exhale ? -(140 + 40.f * alive) * std::sin(u * U::PI) : (60 + 30 * u) * (P2 ? 1.3f : 1);
      p.x += f * dt;
      if (touch(p)) p.x -= 30;
      if (U::random() < dt * 30) { Pt m = mouth(); Fx::bubble(exhale ? m.x : U::rand(60, m.x - 40), m.y + U::rand(-120, 120), exhale ? -420 : 260, U::rand(-30, 30), U::rand(1.5f, 4), 1.2f, 0.5f, 0); }
    }
    if (!wasEx && exhale) {
      A::sfx("roar");
      Pt m = mouth();
      for (int k = 0; k < 9 + (P2 ? 4 : 0); k++) eshot(m.x, m.y, U::PI + U::rand(-0.55f, 0.55f), U::rand(260, 420), EO().K("l_bubble").Solid(U::rand(0.6f, 1.1f)).R(10).D(12));
    }
    if (exhale) {
      nt -= dt;
      if (nt <= 0) {
        nt = P2 ? 0.45f : 0.6f;
        for (auto& h : holes) if (!h.dead && canShoot(x - 200)) { Circ P = holeAt(h); eshot(P.x, P.y, std::atan2(p.y - P.y, p.x - P.x) + U::rand(-0.1f, 0.1f), 230 * bmul(), EO().K("l_mucus").Solid(0.18f).R(12).D(14).Hit(glue(1.2f))); }
        A::sfx("eshot2");
      }
    } else if (P2 && U::random() < dt * 0.5f) spawn(U::random() < 0.5f ? "pollen" : "puff", SO(W + 40, U::rand(160, H - 200)).ns());
  }
  void draw(Canvas& ctx) override {
    Bounds B = bounds();
    // tethers of membrane to the airway walls
    for (float s : {-1.f, 1.f}) {
      float wx = x + 40, wy = s < 0 ? std::max(0.f, ceilAt(wx)) : floorAt(wx);
      Gfx::segment(ctx, "bel_strand", x + 30, y + s * B.ry * 0.8f, wx + 60, wy, 34, 0.05f, 0.95f, 0);
    }
    ctx.save(); ctx.translate(x, y); ctx.scale(sc * (1 + std::sin(t * 9) * 0.01f), sc);
    Gfx::boss(ctx, "bel_body", 0, 0, 0.5f, 0.5f, 1, flash);
    ctx.restore();
    for (auto& h : holes) {
      Circ P = holeAt(h);
      const char* key = exhale && !h.dead ? "bel_open" : "bel_shut";
      Gfx::draw(ctx, key, P.x, P.y, 0, 0.7f * sc);
      // a hit only lightens it a little, as on the body
      if (h.flash > 0) Gfx::draw(ctx, key, P.x, P.y, 0, 0.7f * sc, true, 0.3f);
      if (h.dead) { if (U::random() < (float)(18 * Main::drawTime)) Fx::smokePuff(P.x, P.y, U::rand(-30, 30), -30, 6, 22, 0.8f); }
      else if (exhale) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 200, 220), P.x, P.y, 34, 0.35f); ctx.comp(Comp::SourceOver); }
    }
  }
};

/* ---------- the Scar Weaver ----------
   A nanite spider that turns the liver to scar: it climbs a thread from roof to floor and spins walls of scar fibre
   across the vessel, which the sub has to cut through. Its weak spot is the glowing sac under its body. */
struct Weaver : Boss {
  struct Seg { float y0, y1, hp, grow = 0; };
  struct Web { float x; std::vector<Seg> segs; float t = 0; };
  std::vector<Web> webs;
  float ty = H / 2;
  Weaver() { name = "THE SCAR WEAVER"; call = "Warning! The Scar Weaver is spinning!"; hp = maxHp = 3400; x = W + 300; cx = W - 230; bonus = 55000; y = H / 2; }
  Circ core() override { return {x + 10, y + 52, 34}; }
  Bounds bounds() override { return {x, y, 150, 110}; }
  Hit test(float px, float py, float r) override {
    if (dying) return Hit();
    for (auto& w : webs) for (auto& s : w.segs) if (s.hp > 0 && std::fabs(px - w.x) < 12 + r && py > s.y0 && py < s.y1) return part(&s);
    Circ c = core();
    if (circHit(c, px, py, r)) return weak();
    // the space under the head is open: shots there reach the sac
    if (std::fabs(py - c.y) < c.r + r && px < c.x) return Hit();
    float dx = (px - x) / (140 + r), dy = (py - y + 10) / (80 + r);
    return dx * dx + dy * dy < 1 ? armor() : Hit();
  }
  void hitPart(void* pp, float dmg, float hx, float hy) override {
    Seg& s = *(Seg*)pp;
    s.hp -= dmg; Fx::hitSpark(hx, hy, Rgb(255, 250, 230), 2); A::sfx("hit");
    if (s.hp <= 0) sp(hx, (s.y0 + s.y1) / 2, 14, Rgb(255, 250, 230));
  }
  bool touch(const Player& p) override { float dx = (p.x - x) / (140 + p.r), dy = (p.y - y) / (90 + p.r); return dx * dx + dy * dy < 1; }
  void spin(float wx) {
    float tp = std::max(0.f, ceilAt(wx)), bt = floorAt(wx), h = (bt - tp) / 6;
    Web w; w.x = wx;
    for (int i = 0; i < 6; i++) w.segs.push_back({tp + i * h, tp + (i + 1) * h, 34 * std::min(1.8f, hpMul())});
    webs.push_back(w);
    A::sfx("laser");
  }
  void update(float dt) override {
    t += dt;
    if (!entered) { x += (cx - x) * std::min(1.f, dt * 0.9f); if (x < cx + 6) entered = true; }
    // climbs along its thread after the sub
    Player& p = player;
    float top = std::max(0.f, ceilAt(x)) + 110, bot = floorAt(x) - 110;
    if (!p.dead && U::random() < dt * 0.8f) ty = U::clamp(p.y + U::rand(-80, 80), top, bot);
    y += U::clamp(ty - y, -160 * dt, 160 * dt);
    for (auto& w : webs) { w.t += dt; w.x -= (flow + 25) * dt; for (auto& s : w.segs) s.grow = std::min(1.f, s.grow + dt * 3); }
    webs.erase(std::remove_if(webs.begin(), webs.end(), [](const Web& w) {
      bool any = false; for (auto& s : w.segs) if (s.hp > 0) any = true;
      return !(w.x > -40 && any);
    }), webs.end());
    // the sub cannot pass a web where it is whole
    if (!p.dead && !p.entering) for (auto& w : webs) for (auto& s : w.segs)
      if (s.hp > 0 && s.grow > 0.6f && std::fabs(p.x - w.x) < 12 + p.r && p.y > s.y0 - p.r * 0.5f && p.y < s.y1 + p.r * 0.5f) { p.x = w.x - 12 - p.r; p.vx = std::min(0.f, p.vx); p.glue = std::max(p.glue, 0.3f); }
    if (dying || !entered) return;
    bool P2 = hp < maxHp * 0.5f;
    if (atk < 0) { cool -= dt; if (cool <= 0) { atk = step++ % (P2 ? 4 : 3); atkT = 0; n = 0; nt = 0; } return; }
    atkT += dt; nt -= dt;
    float hx = x - 120, hy = y - 10;
    if (atk == 0) {
      // a wall of scar fibre between itself and the sub
      if (n == 0) { n = 1; spin(std::max(p.x + 220, W * 0.5f)); }
      if (atkT > 0.8f) endAtk(*this, 1.2f);
    } else if (atk == 1) {
      // sticky nets
      if (nt <= 0) { nt = 0.5f; n++; eshot(hx, hy, aimFrom(hx, hy), 300 * bmul(), EO().K("w_web").Solid(0.6f).R(16).D(10).Spin(3).Hit(glue(2))); A::sfx("eshot2"); if (n >= (P2 ? 4 : 3)) endAtk(*this, 1.2f); }
    } else if (atk == 2) {
      // spiderlings let down on threads
      if (nt <= 0) { nt = 0.35f; n++; spawn("spiderling", SO(x - 60, y).ns()); if (n >= (P2 ? 6 : 4)) endAtk(*this, 1.3f); }
    } else if (atk == 3) {
      // a fan of bile that arcs down
      if (nt <= 0) { nt = 0.25f; n++; for (int k = 0; k < 3; k++) eshot(hx, hy, U::PI + U::rand(-0.7f, 0.2f), U::rand(240, 360), EO().K("w_bile").Solid(1).R(9).Gr(380).D(14)); A::sfx("eshot"); if (n >= 8) endAtk(*this, 1.2f); }
    }
  }
  void draw(Canvas& ctx) override {
    // its thread from roof to floor
    float tp = std::max(0.f, ceilAt(x)), bt = floorAt(x);
    ctx.strokeStyle("rgba(245,240,220,0.8)"); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(x + 20, tp); ctx.lineTo(x + 20, bt); ctx.stroke();
    // legs: hip to foot on the thread or the walls
    for (int i = 0; i < 6; i++) {
      float side = i < 3 ? -1.f : 1.f;
      int k = i % 3;
      float hx = x - 50 + k * 50, hy = y + side * 20;
      float fx = x - 140 + k * 120 + std::sin(t * 3 + i) * 12, fy = side < 0 ? std::max(tp, y - 190) : std::min(bt, y + 190);
      Gfx::segment(ctx, "sw_leg", hx, hy, fx, fy, 30, 0.02f, 0.98f, flash);
    }
    Gfx::boss(ctx, "sw_body", x + 20, y, 0.5f, 0.5f, 1, flash);
    Gfx::boss(ctx, "sw_head", x - 120, y - 10, 0.5f, 0.5f, 1, flash);
    Circ s = core();
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(160, 255, 70), s.x, s.y, 60, 0.35f + 0.2f * std::sin(t * 5)); ctx.comp(Comp::SourceOver);
  }
  void drawFront(Canvas& ctx) override {
    for (auto& w : webs) {
      for (auto& s : w.segs) {
        if (s.hp <= 0) continue;
        float y0 = s.y0, y1 = s.y0 + (s.y1 - s.y0) * s.grow;
        ctx.strokeStyle("rgba(60,50,40,0.7)"); ctx.lineWidth(9); ctx.beginPath(); ctx.moveTo(w.x, y0); ctx.lineTo(w.x + std::sin(y0) * 6, y1); ctx.stroke();
        ctx.strokeStyle("rgba(250,245,225,0.95)"); ctx.lineWidth(4); ctx.stroke();
        ctx.strokeStyle("rgba(250,245,225,0.5)"); ctx.lineWidth(1.5);
        ctx.beginPath(); ctx.moveTo(w.x - 16, y0 + 8); ctx.lineTo(w.x + 16, y1 - 8); ctx.moveTo(w.x + 16, y0 + 8); ctx.lineTo(w.x - 16, y1 - 8); ctx.stroke();
        Gfx::draw(ctx, "sw_knot", w.x, y0, w.t, 0.5f);
      }
    }
  }
};

void initOrgans() {
  heart();
  lungs();
  liver();
  BOSSES["pacemaker"] = [] { return std::unique_ptr<Boss>(new Pacemaker()); };
  BOSSES["bellows"] = [] { return std::unique_ptr<Boss>(new Bellows()); };
  BOSSES["weaver"] = [] { return std::unique_ptr<Boss>(new Weaver()); };
  Level h;
  // through the great vein into the heart: venous valves, then the heart's own valves slamming shut
  h.name = "The Heart"; h.song = "level2"; h.theme = "heart"; h.scroll = 80; h.seed = 23; h.boss = "pacemaker"; h.bossSong = "boss2"; h.pulse = 1.5f; h.bpm = 80;
  h.floor = {655, 60, 380}; h.ceil = {82, 50, 360};
  h.seq = {"valvesV", "lancets", "crawlersH", "bacilliAB", "mines", "valvesH", "shields", "cysts", "phages", "jellies", "antibodies", "valvesH",
           "lancets", "crawlersH", "macrophage", "cells", "mines", "valvesH", "shields", "cysts", "valvesH", "infected", "jellies", "lancets", "polyps"};
  LEVELS.push_back(h);
  Level l;
  // the airways: they breathe, and so does the wind in them
  l.name = "The Lungs"; l.song = "level3"; l.theme = "lung"; l.scroll = 84; l.seed = 37; l.boss = "bellows"; l.bossSong = "boss2"; l.breath = 26; l.breathT = 5;
  l.floor = {640, 80, 300}; l.ceil = {96, 70, 280};
  l.seq = {"strep", "puffs", "tar", "pollen", "mucus", "mites", "smoke", "strep", "bacilliAB", "valvesV", "puffs", "antibodies", "mucus", "tar",
           "pollen", "shields", "strep", "mites", "smoke", "phages", "mucus", "puffs", "lancets", "strep", "crawlersH", "jellies"};
  LEVELS.push_back(l);
  Level v;
  // the liver's sinusoids: narrow, winding, full of the body's waste and its cleaners
  v.name = "The Liver"; v.song = "level4"; v.theme = "liver"; v.scroll = 90; v.seed = 53; v.boss = "weaver"; v.bossSong = "boss2"; v.pulse = 0.7f; v.bpm = 72;
  v.floor = {645, 90, 260}; v.ceil = {92, 80, 250};
  v.seq = {"kupffer", "flukes", "stones", "toxins", "strep", "fat", "leeches", "flukes", "valvesV", "stones", "shields", "toxins", "kupffer", "leeches",
           "macrophage", "flukes", "pollen", "stones", "cysts", "toxins", "fat", "leeches", "kupffer", "smoke", "mines", "flukes"};
  LEVELS.push_back(v);
}
}  // namespace G
