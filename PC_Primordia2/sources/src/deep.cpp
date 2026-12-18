// PRIMORDIA 2 (native): the four later ages (stages 5-8) – new enemies from every side, fixed obstacles and
// four new bosses (counterpart of deep.js and the drawing parts of deepgfx.js)
#include "audio.h"
#include "world.h"

namespace A = Audio;

namespace G {
using U::PI;
using U::TAU;

/* ---------- helpers ---------- */
static int deep() { return std::max(0, run.level - 4); }
static float sp() { return 1 + 0.06f * deep(); }
static float DMG() { return 32.f + 3 * deep(); }  // the first four stages do 20
static float HEAVY() { return 42.f + 3 * deep(); }
static bool cs(const Enemy& e) { return canShoot(e) && e.x > 10 && e.x < PW - 10; }
static Player& P() { return player; }
static EShotOpt opt(const char* k, float r, float dmg, bool rot) { EShotOpt o; o.k = k; o.r = r; o.dmg = dmg; o.rot = rot; return o; }
using ShotFn = void (*)(float, float, float, float, EShotOpt*);
static void bolt(float x, float y, float a, float s, EShotOpt* o = nullptr) { EShotOpt d = o ? *o : opt("e_bolt", 6, DMG(), true); eshot(x, y, a, s * sp(), d); }
static void plasma(float x, float y, float a, float s, EShotOpt* o = nullptr) { EShotOpt d = o ? *o : opt("e_plasma", 9, HEAVY(), false); eshot(x, y, a, s * sp(), d); }
static void shard(float x, float y, float a, float s, EShotOpt* o = nullptr) { EShotOpt d = o ? *o : opt("e_shard", 6, DMG(), true); eshot(x, y, a, s * sp(), d); }
static void ember(float x, float y, float a, float s, EShotOpt* o = nullptr) { EShotOpt d = o ? *o : opt("e_ember", 8, DMG(), false); eshot(x, y, a, s * sp(), d); }
static void fan(ShotFn fn, float x, float y, float a, int n, float spread, float s, EShotOpt* o = nullptr) {
  for (int i = 0; i < n; i++) fn(x, y, a - spread / 2 + (n > 1 ? spread * i / (n - 1) : spread / 2), s, o);
}
static const float DOWN = PI / 2;
static std::string OBST() {
  const std::string& th = L->theme;
  return th == "ice" || th == "ember" || th == "machine" || th == "star" ? th : "machine";
}
static std::pair<float, float> corridor(float y = -30) { return {leftAt(y), rightAt(y)}; }
static float toP(float x, float y) { return std::atan2(P().y - y, P().x - x); }

/* ---------- new enemies ---------- */
static void initEnemies() {
  EDef d;
  // fast jet crossing the screen from the left or right
  d = EDef(); d.hp = 20; d.rx = 20; d.ry = 18; d.score = 400; d.spr = "skimmer"; d.free = true; d.touch = 40;
  d.init = [](Enemy& e) { e.dir = e.x < PW / 2 ? 1 : -1; e.vx = e.dir * 560 * sp(); e.y0 = e.y; e.shots = {0.35f, 0.95f}; };
  d.update = [](Enemy& e, float dt) {
    e.x += e.vx * dt; e.y = e.y0 + std::sin(e.t * 3) * 22;
    e.ang = e.dir > 0 ? -PI / 2 : PI / 2;
    if (!e.shots.empty() && e.t > e.shots[0]) { e.shots.erase(e.shots.begin()); if (cs(e)) { bolt(e.x, e.y + 10, aim(e), 420); A::sfx("eshot"); } }
    if (U::chance(0.5f)) Fx::glow(e.x - e.dir * 28, e.y, 3, 9, Rgb(255, 90, 40), 0.4f);
  };
  ED["skimmer"] = d;

  // rises from behind (bottom), brakes above the ship, fires and flies on
  d = EDef(); d.hp = 26; d.rx = 18; d.ry = 22; d.score = 450; d.spr = "stalker"; d.free = true; d.touch = 40;
  d.init = [](Enemy& e) { e.vy = -540 * sp(); e.state = 0; e.ang = PI; };
  d.update = [](Enemy& e, float dt) {
    if (e.state == 0) {
      e.y += e.vy * dt;
      if (!P().dead) e.x += (P().x - e.x) * std::min(1.f, dt * 0.6f);
      if (e.y < std::max(110.f, P().y - 230)) { e.state = 1; e.st = 0; }
    } else if (e.state == 1) {
      e.st += dt; e.vy *= std::pow(0.03f, dt); e.y += e.vy * dt;
      if (e.st > 0.25f && !e.shot) { e.shot = true; if (cs(e)) { fan(bolt, e.x, e.y + 20, aim(e), 5, 0.7f, 380); A::sfx("eshot2"); } }
      if (e.st > 0.8f) e.state = 2;
    } else { e.vy = std::max(-520.f, e.vy - 900 * dt); e.y += e.vy * dt; }
    float want = e.state == 1 ? aim(e) - PI / 2 : PI;
    e.ang += U::angDiff(want, e.ang) * std::min(1.f, dt * 8);
    if (U::chance(0.4f)) Fx::glow(e.x, e.y + (e.state == 1 ? -26 : 26), 3, 8, Rgb(120, 255, 160), 0.35f);
  };
  ED["stalker"] = d;

  // needle ships in a fast weaving chain from the top
  d = EDef(); d.hp = 16; d.rx = 9; d.ry = 24; d.score = 300; d.spr = "needle";
  d.init = [](Enemy& e) { e.x0 = e.x; e.amp = std::min(110.f, (rightAt(0) - leftAt(0)) / 2 - 60); e.fireT = 0.6f + e.idx * 0.12f; };
  d.update = [](Enemy& e, float dt) {
    if (e.t < 0) { e.hidden = true; return; }
    e.hidden = false;
    float ph = e.t * 3.6f + e.idx * 0.5f;
    e.y = -40 + 400 * sp() * e.t; e.x = e.x0 + std::sin(ph) * e.amp;
    e.ang = -std::cos(ph) * 0.5f;
    e.fireT -= dt;
    if (e.fireT <= 0) { e.fireT = 1.2f; if (e.idx % 2 == 0 && cs(e)) { bolt(e.x, e.y + 26, aim(e), 430); A::sfx("eshot"); } }
  };
  ED["needle"] = d;

  // small fast hornets in packs from any edge
  d = EDef(); d.hp = 8; d.rx = 11; d.ry = 11; d.score = 150; d.spr = "hornet"; d.free = true; d.touch = 30;
  d.init = [](Enemy& e) { e.fireAt = U::rand(0.6f, 1.2f); };
  d.update = [](Enemy& e, float dt) {
    if (e.t < 1.5f && !P().dead) { float a = aim(e); e.vx += std::cos(a) * 520 * dt; e.vy += std::sin(a) * 520 * dt; }
    float s = std::hypot(e.vx, e.vy), max = 340 * sp();
    if (s > max) { e.vx *= max / s; e.vy *= max / s; }
    e.x += e.vx * dt; e.y += e.vy * dt;
    e.ang = std::atan2(e.vy, e.vx) - PI / 2;
    if (!e.shot && e.t > e.fireAt) { e.shot = true; if (cs(e)) { bolt(e.x, e.y, aim(e), 400); A::sfx("eshot"); } }
  };
  ED["hornet"] = d;

  // homing spike mine: bursts into a ring unless it is shot down in time
  d = EDef(); d.hp = 12; d.rx = 13; d.ry = 13; d.score = 250; d.spr = "seeker"; d.free = true; d.fragile = true; d.touch = 38;
  d.init = [](Enemy& e) { e.life = 6.5f; };
  d.update = [](Enemy& e, float dt) {
    if (!P().dead) { float a = aim(e); e.vx += std::cos(a) * 420 * dt; e.vy += std::sin(a) * 420 * dt; }
    float s = std::hypot(e.vx, e.vy), max = 240 * sp();
    if (s > max) { e.vx *= max / s; e.vy *= max / s; }
    e.x += e.vx * dt; e.y += e.vy * dt; e.ang += dt * 5;
    if (e.t > e.life) { e.timeout = true; killEnemy(e, false); }
  };
  d.onDeath = [](Enemy& e) {
    if (e.timeout && phase != Phase::BossDeath) { ring(e.x, e.y, 10, 230 * sp(), e.ang, opt("e_bolt", 6, DMG(), true)); A::sfx("eshot2"); }
  };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) {
    Gfx::draw(ctx, "seeker", e.x, e.y, e.ang, 1, white);
    if (e.t > e.life - 1.5f && (int)std::floor(e.t * 12) % 2) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 40, 60), e.x, e.y, 28, 0.9f, true); ctx.comp(Comp::SourceOver); }
  };
  ED["seeker"] = d;

  // heavy gunship: plasma fans, bolt bursts and seeker launches
  d = EDef(); d.hp = 240; d.rx = 52; d.ry = 44; d.score = 3000; d.spr = "warden"; d.drop = "power"; d.coins = 8; d.touch = 50;
  d.init = [](Enemy& e) { e.ty = U::rand(120, 180); e.fireT = 1.4f; e.mode = 0; e.x0 = e.x; };
  d.update = [](Enemy& e, float dt) {
    if (e.t < 12) { e.y += (e.ty - e.y) * std::min(1.f, dt * 1.3f); e.x = safeX(e.x0 + std::sin(e.t * 0.7f) * 140, 60, e.y); }
    else e.y += 130 * dt;
    e.fireT -= dt;
    if (e.fireT <= 0 && cs(e)) {
      e.fireT = 1.5f;
      int m = e.mode++ % 3;
      if (m == 0) { fan(plasma, e.x, e.y + 44, aim(e), 7, 1.0f, 250); A::sfx("eshot2"); }
      else if (m == 1) {
        // the bursts follow the warden: find it again by pointer while it lives
        for (int i = 0; i < 5; i++) {
          std::weak_ptr<Enemy> wp;
          for (auto& x : enemies) if (x.get() == &e) wp = x;
          q(i * 0.08f, [wp] { if (auto w = wp.lock()) if (!w->dead) { bolt(w->x - 28, w->y + 46, aim(*w), 480); bolt(w->x + 28, w->y + 46, aim(*w), 480); A::sfx("eshot"); } });
        }
      } else {
        SpawnOpt a; a.x = e.x - 50; a.y = e.y; a.vx = -260; a.vy = -60; a.noStat = true;
        SpawnOpt b = a; b.x = e.x + 50; b.vx = 260;
        spawn("seeker", a); spawn("seeker", b); A::sfx("missile");
      }
    }
  };
  ED["warden"] = d;

  // saw disc that races along a wall, from the top or from behind
  d = EDef(); d.hp = 50; d.rx = 20; d.ry = 20; d.score = 400; d.spr = "crawler"; d.free = true; d.touch = 45;
  d.init = [](Enemy& e) { if (!e.dir) e.dir = 1; e.y = e.dir > 0 ? -30.f : PH + 30; e.spd = (e.dir > 0 ? 300 : 360) * sp(); };
  d.update = [](Enemy& e, float dt) {
    e.y += e.dir * e.spd * dt; e.ang += e.dir * (e.spd / 21) * dt;
    e.x = e.sideLR == "R" ? rightAt(e.y) - 21 : leftAt(e.y) + 21;
    if (U::chance(0.6f) && e.y > 0 && e.y < PH) Fx::hitSpark(e.x + (e.sideLR == "R" ? 20 : -20), e.y, Rgb(255, 210, 120), 1);
  };
  ED["crawler"] = d;

  // wall-mounted lance emitter: charges and fires three fast lances
  d = EDef(); d.hp = 70; d.rx = 20; d.ry = 20; d.score = 800; d.anchored = true;
  static auto placeS = [](Enemy& e) { e.y = PH - (e.w0 - dist); e.x = e.sideLR == "R" ? std::min(PW - 22, rightAt(e.y) + 4) : std::max(22.f, leftAt(e.y) - 4); };
  d.init = [](Enemy& e) { e.w0 = dist + PH + 40; e.fireT = 1.5f; e.burst = 0; e.ang = e.sideLR == "R" ? PI : 0; placeS(e); };
  d.update = [](Enemy& e, float dt) {
    placeS(e);
    if (e.burst <= 0) e.ang += U::angDiff(aim(e), e.ang) * std::min(1.f, dt * 5);
    e.fireT -= dt;
    if (e.fireT <= 0) {
      if (e.burst <= 0) { e.burst = 3; e.bt = 0; }
      e.bt -= dt;
      if (e.bt <= 0) {
        e.bt = 0.12f; e.burst--;
        if (cs(e)) { EShotOpt o = opt("e_bolt", 7, DMG() + 4, true); bolt(e.x + std::cos(e.ang) * 26, e.y + std::sin(e.ang) * 26, e.ang, 640, &o); A::sfx("eshot2"); }
        if (e.burst <= 0) e.fireT = 2.3f;
      }
    }
  };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) {
    float charge = e.fireT < 0.7f ? 1 - e.fireT / 0.7f : 0;
    Gfx::drawAt(ctx, "sentinel", e.x, e.y, 0.3f, 0.5f, 1, white, e.ang);
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 80, 60), e.x + std::cos(e.ang) * 34, e.y + std::sin(e.ang) * 34, 10 + charge * 24, 0.4f + charge * 0.6f, true); ctx.comp(Comp::SourceOver);
  };
  ED["sentinel"] = d;

  // armoured ark carrying an item
  d = EDef(); d.hp = 90; d.rx = 34; d.ry = 38; d.score = 1200; d.spr = "ark"; d.drop = "item"; d.coins = 6;
  d.init = [](Enemy& e) { e.x0 = e.x; e.fireT = 1.4f; };
  d.update = [](Enemy& e, float dt) {
    e.y += 70 * dt; e.x = e.x0 + std::sin(e.t * 1.1f) * 30;
    e.fireT -= dt;
    if (e.fireT <= 0) { e.fireT = 2.2f; if (cs(e)) { ring(e.x, e.y, 10, 170 * sp(), e.t, opt("e_plasma", 8, HEAVY(), false)); A::sfx("eshot2"); } }
  };
  ED["ark"] = d;

  // boss parts
  d = EDef(); d.hp = 170; d.rx = 20; d.ry = 20; d.score = 1500; d.noScale = true; d.free = true; d.touch = 40;
  d.update = [](Enemy& e, float) { e.ang += 0.05f; };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) {
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 110, 30), e.x, e.y, 40, 0.6f + 0.2f * std::sin(e.t * 8)); ctx.comp(Comp::SourceOver);
    Gfx::draw(ctx, "cinder", e.x, e.y, e.ang, 1, white);
  };
  ED["cinder"] = d;

  d = EDef(); d.hp = 300; d.rx = 26; d.ry = 26; d.score = 3000; d.noScale = true; d.free = true; d.touch = 45;
  d.init = [](Enemy& e) { e.fireT = 1.5f + e.gi * 0.6f; };
  d.update = [](Enemy& e, float dt) { e.ang += dt * 1.5f; e.fireT -= dt; if (e.fireT <= 0) { e.fireT = 2.6f; if (cs(e)) { bolt(e.x, e.y, aim(e), 380); A::sfx("eshot"); } } };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) {
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(170, 120, 255), e.x, e.y, 50, 0.4f + 0.25f * std::sin(e.t * 6)); ctx.comp(Comp::SourceOver);
    Gfx::draw(ctx, "gen", e.x, e.y, e.ang * 0.25f, 1, white);
  };
  ED["gen"] = d;
}

/* ---------- attack patterns (arrows warn of enemies from the sides and from behind) ---------- */
static void fromEdge(const std::string& type, float x, float y, float delay, SpawnOpt o = {}) {
  q(delay, [x, y] { edgeWarn(x, y); });
  q(delay + 0.75f, [type, x, y, o]() mutable { o.x = x; o.y = y; spawn(type, o); });
}
static void hornetPack(const std::string& edge, float delay) {
  int n = 5 + std::min(2, deep());
  auto [l, r] = corridor(PH / 2);
  float x, y, vx, vy;
  if (edge == "left") { x = -30; y = U::rand(120, 360); vx = 260; vy = 40; }
  else if (edge == "right") { x = PW + 30; y = U::rand(120, 360); vx = -260; vy = 40; }
  else if (edge == "bottom") { x = U::rand(l + 60, r - 60); y = PH + 30; vx = 0; vy = -280; }
  else { x = U::rand(l + 60, r - 60); y = -30; vx = 0; vy = 260; }
  q(delay, [x, y] { edgeWarn(x, y); });
  for (int i = 0; i < n; i++)
    q(delay + 0.75f + i * 0.12f, [x, y, vx, vy] { SpawnOpt o; o.x = x + U::rand(-20, 20); o.y = y + U::rand(-20, 20); o.vx = vx; o.vy = vy; spawn("hornet", o); });
}
static float rxc(float m = 70) { auto [l, r] = corridor(); return U::rand(l + m, r - m); }
static SpawnOpt V(float vx, float vy) { SpawnOpt o; o.vx = vx; o.vy = vy; return o; }
static SpawnOpt NS() { SpawnOpt o; o.noStat = true; return o; }

static void initPatterns() {
  PAT["skimmers"] = {4, [] { int n = 3 + std::min(2, deep()); for (int i = 0; i < n; i++) { bool left = i % 2 == 0; fromEdge("skimmer", left ? -40.f : PW + 40, U::rand(90, 330), i * 0.65f); } }};
  PAT["stalkers"] = {4.5f, [] { int n = 3 + std::min(2, deep()); for (int i = 0; i < n; i++) { auto [l, r] = corridor(PH - 40); fromEdge("stalker", U::rand(l + 60, r - 60), PH + 30, i * 0.7f); } }};
  PAT["needles"] = {3.5f, [] { int id = group(6); float x = PW / 2 + U::rand(-60, 60); for (int i = 0; i < 6; i++) { SpawnOpt o; o.x = x; o.t = -i * 0.13f; o.group = id; o.idx = i; spawn("needle", o); } }};
  PAT["needles2"] = {4.5f, [] { PAT["needles"].run(); q(1.4f, [] { PAT["needles"].run(); }); }};
  PAT["hornetsSide"] = {3.5f, [] { hornetPack("left", 0); hornetPack("right", 1.2f); }};
  PAT["hornetsAll"] = {5, [] { hornetPack("top", 0); hornetPack("bottom", 0.9f); hornetPack(U::random() < 0.5f ? "left" : "right", 1.8f); if (deep() >= 2) hornetPack("left", 2.6f); }};
  PAT["seekers"] = {4.5f, [] {
    for (int i = 0; i < 5 + deep(); i++) {
      int side = i % 3;
      float y = U::rand(80, 300);
      fromEdge("seeker", side == 0 ? -30.f : side == 1 ? PW + 30 : rxc(), side == 2 ? -30.f : y, i * 0.45f, V(side == 0 ? 200.f : side == 1 ? -200.f : 0, side == 2 ? 200.f : 0));
    }
  }};
  PAT["warden"] = {8, [] {
    SpawnOpt o; o.x = PW / 2; spawn("warden", o);
    q(3, [] { fromEdge("stalker", rxc(), PH + 30, 0); });
    q(4.5f, [] { fromEdge("skimmer", U::random() < 0.5f ? -40.f : PW + 40, U::rand(100, 300), 0); });
  }};
  PAT["crawlers"] = {4.5f, [] {
    for (int i = 0; i < 3; i++) q(i * 0.9f, [i] { SpawnOpt o; o.sideLR = i % 2 ? "R" : "L"; o.dir = 1; spawn("crawler", o); });
    if (deep() >= 1) { q(1.5f, [] { edgeWarn(leftAt(PH - 40) + 30, PH + 30); }); q(2.3f, [] { SpawnOpt o; o.sideLR = "L"; o.dir = -1; spawn("crawler", o); }); }
  }};
  PAT["sentinels"] = {5, [] {
    for (int i = 0; i < 4; i++) q(i * 1.0f, [i] { SpawnOpt o; o.sideLR = i % 2 ? "R" : "L"; spawn("sentinel", o); });
    q(1.5f, [] { hornetPack("top", 0); });
  }};
  PAT["ark"] = {5, [] { SpawnOpt o; o.x = rxc(90); spawn("ark", o); q(0.8f, [] { PAT["needles"].run(); }); }};
  // fixed obstacles
  PAT["gate"] = {5, [] {
    auto [l, r] = corridor();
    float gap = 200.f - deep() * 6, gx = U::rand(l + 60 + gap / 2, r - 60 - gap / 2);
    ObstacleOpt a; a.kind = OBST(); a.from = "L"; a.h = 44; a.x1 = gx - gap / 2; a.gap = 0; addObstacle(a);
    ObstacleOpt b; b.kind = OBST(); b.from = "R"; b.h = 44; b.x0 = gx + gap / 2; b.gap = 0; addObstacle(b);
    q(1.6f, [gx] { fromEdge("stalker", gx, PH + 30, 0); });
    q(2.6f, [] { PAT["needles"].run(); });
  }};
  PAT["spurs"] = {6, [] {
    for (int i = 0; i < 3; i++) q(i * 2.1f, [i] { auto [l, r] = corridor(); ObstacleOpt o; o.kind = OBST(); o.from = i % 2 ? "R" : "L"; o.h = 40; o.len = (r - l) * 0.55f; o.gap = 170; addObstacle(o); });
    q(1.2f, [] { fromEdge("skimmer", -40, U::rand(100, 300), 0); });
    q(3.4f, [] { fromEdge("skimmer", PW + 40, U::rand(100, 300), 0); });
  }};
  PAT["blocks"] = {6, [] {
    auto [l, r] = corridor();
    ObstacleOpt o; o.kind = OBST(); o.from = "free"; o.h = 46; o.w = 170; o.cx = U::lerp(l, r, 0.3f); o.gap = 130; addObstacle(o);
    q(2.6f, [] { auto [l2, r2] = corridor(); ObstacleOpt o2; o2.kind = OBST(); o2.from = "free"; o2.h = 46; o2.w = 170; o2.cx = U::lerp(l2, r2, 0.7f); o2.gap = 130; addObstacle(o2); });
    q(1, [] { hornetPack(U::random() < 0.5f ? "left" : "right", 0); });
    q(3.2f, [] { PAT["needles"].run(); });
  }};
  PAT["maze"] = {7, [] {
    auto [l, r] = corridor();
    ObstacleOpt o; o.kind = OBST(); o.from = "L"; o.h = 40; o.len = (r - l) * 0.5f; o.gap = 170; addObstacle(o);
    q(2.2f, [] { auto [l2, r2] = corridor(); ObstacleOpt o2; o2.kind = OBST(); o2.from = "free"; o2.h = 44; o2.w = 150; o2.cx = (l2 + r2) / 2; o2.gap = 130; addObstacle(o2); });
    q(4.4f, [] { auto [l3, r3] = corridor(); ObstacleOpt o3; o3.kind = OBST(); o3.from = "R"; o3.h = 40; o3.len = (r3 - l3) * 0.5f; o3.gap = 170; addObstacle(o3); });
    q(1.4f, [] { fromEdge("stalker", rxc(), PH + 30, 0); });
    q(3.4f, [] { SpawnOpt so; so.sideLR = U::random() < 0.5f ? "L" : "R"; spawn("sentinel", so); });
    q(5, [] { fromEdge("seeker", -30, U::rand(100, 260), 0, V(200, 0)); });
  }};
}

/* ---------- laser lines: warning, then a short deadly beam ---------- */
struct Line { std::function<Pt()> from; float a, t, warn, on; bool fired; };
struct DeepBoss : Boss {
  std::vector<Line> lines;
  bool started = false, respawned = false;
  void laser(std::function<Pt()> from, float a, float warn = 0.9f, float on = 0.5f) { lines.push_back({std::move(from), a, 0, warn, on, false}); A::sfx("charge"); }
  void lasersUpdate(float dt) {
    if (dying) { lines.clear(); return; }
    Player& p = P();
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
      float ex = o.x + std::cos(l.a) * 1200, ey = o.y + std::sin(l.a) * 1200;
      if (!l.fired) {
        ctx.strokeStyle(rgba(rgb, 0.25f + 0.35f * std::fabs(std::sin(l.t * 24)))); ctx.lineWidth(2);
        ctx.lineDash({14, 10}); ctx.beginPath(); ctx.moveTo(o.x, o.y); ctx.lineTo(ex, ey); ctx.stroke(); ctx.lineDash({});
        Gfx::glowAt(ctx, rgb, o.x, o.y, 16 + l.t / l.warn * 30, 0.8f, true);
      } else {
        float k = 1 - (l.t - l.warn) / l.on;
        const float WA[3][2] = {{44, 0.25f}, {20, 0.6f}, {7, 1}};
        for (auto& wa : WA) {
          ctx.strokeStyle(wa[0] == 7 ? rgba(255, 255, 255, wa[1] * k + 0.2f) : rgba(rgb, wa[1] * k + 0.1f));
          ctx.lineWidth(wa[0] * (0.9f + U::random() * 0.2f)); ctx.beginPath(); ctx.moveTo(o.x, o.y); ctx.lineTo(ex, ey); ctx.stroke();
        }
        Gfx::glowAt(ctx, rgb, o.x, o.y, 60, 0.9f, true);
      }
    }
    ctx.comp(Comp::SourceOver);
  }
  bool cycle(float dt, const std::vector<int>& seqv, bool fast) {
    if (atk < 0) { cool -= dt * (fast ? 1.25f : 1); if (cool <= 0) { atk = seqv[step++ % seqv.size()]; atkT = 0; n = 0; nt = 0; } return false; }
    atkT += dt; nt -= dt;
    return true;
  }
};

// a core with a radial gradient, cut to an ellipse (the browser clips; here the gradient ends in the mouth colour)
static void coreInEllipse(Canvas& ctx, Pt c, float ex, float ey, const char* mid, const char* outer, const char* mouth) {
  ctx.fillStyle(mouth); ctx.beginPath(); ctx.ellipse(c.x, c.y, ex, ey, 0, 0, TAU); ctx.fill();
  float R = std::max(ex, ey);
  if (R <= c.r) { ctx.fillStyle(radial(c.x - 6, c.y - 6, 2, c.x, c.y, c.r).stop(0, "#ffffff").stop(0.4, mid).stop(1, outer)); }
  else {
    float k = c.r / R;
    ctx.fillStyle(radial(c.x - 6 * k, c.y - 6 * k, 2 * k, c.x, c.y, R).stop(0, "#ffffff").stop(0.4 * k, mid).stop(k, outer).stop(std::min(1.f, k + 0.001f), mouth).stop(1, mouth));
  }
  ctx.beginPath(); ctx.ellipse(c.x, c.y, ex, ey, 0, 0, TAU); ctx.fill();
}

/* ---------- boss 5: Mammothrax (Ice Age) ---------- */
struct Mammothrax : DeepBoss {
  float mouth = 0, mouthT = 0;
  Mammothrax() { name = "MAMMOTHRAX"; call = "Warning! Mammothrax has awoken from the ice!"; hp = maxHp = 5200; bonus = 80000; }
  Pt core() { return {x, y + 72, 30}; }
  std::array<Pt, 2> tusks() { return {Pt{x - 92, y + 118, 0}, Pt{x + 92, y + 118, 0}}; }
  Pt target() override { return core(); }
  Ell bounds() override { return {x, y, 140, 100}; }
  Hit test(float px, float py, float r) override {
    Pt c = core();
    if (mouth > 0.6f) { if (circHit(c, px, py, r)) return HIT_WEAK; if (py > c.y && std::fabs(px - c.x) < 34) return HIT_NONE; }  // open mouth: shots fly in
    return ellHit({x, y + 5, 135, 92}, px, py, r) ? HIT_ARMOR : HIT_NONE;
  }
  bool touch(const Player& p) override { return ellHit({x, y, 130, 90}, p.x, p.y, 6); }
  void update(float dt) override {
    t += dt; enter(*this, dt, 130);
    mouth = U::lerp(mouth, mouthT, std::min(1.f, dt * 6));
    lasersUpdate(dt);
    if (entered) x = PW / 2 + std::sin(swayT(*this) * 0.45f) * 120;
    if (dying || !entered) return;
    bool P2 = hp < maxHp / 2;
    if (!cycle(dt, P2 ? std::vector<int>{0, 1, 2, 3, 1} : std::vector<int>{0, 1, 2, 1}, P2)) return;
    if (atk == 0) {
      mouthT = 0;
      if (nt <= 0) {
        nt = P2 ? 0.085f : 0.11f;
        auto [l, r] = corridor(0);
        EShotOpt o = opt("e_shard", 6, DMG() - 4, true);
        shard(U::rand(l + 10, r - 10), -8, DOWN + U::rand(-0.12f, 0.12f), U::rand(300, 400), &o);
        if (U::random() < 0.3f) A::sfx("ping");
      }
      if (atkT > 2.6f) endAtk(*this, 1.3f);
    } else if (atk == 1) {
      mouthT = 1;
      if (atkT > 0.4f && nt <= 0) { nt = 0.55f; n++; Pt c = core(); fan(shard, c.x, c.y + 20, toP(c.x, c.y), 13, 1.2f, 250); A::sfx("eshot2"); if (n >= 3) endAtk(*this, 1.6f); }
    } else if (atk == 2) {
      mouthT = 0;
      if (n == 0) {
        n = 1;
        auto tk = tusks();
        for (int i = 0; i < 2; i++) {
          auto from = [this, i] { return tusks()[i]; };
          float a = toP(tk[i].x, tk[i].y);
          laser(from, a - 0.18f, 0.9f, 0.5f); laser(from, a + 0.18f, 0.9f, 0.5f);
        }
      }
      if (atkT > 1.8f) endAtk(*this, 1.2f);
    } else if (atk == 3) {
      mouthT = 1;
      if (n == 0) {
        n = 1;
        auto [l, r] = corridor(PH - 40);
        fromEdge("stalker", U::rand(l + 60, (l + r) / 2), PH + 30, 0, NS());
        fromEdge("stalker", U::rand((l + r) / 2, r - 60), PH + 30, 0.4f, NS());
        fromEdge("skimmer", U::random() < 0.5f ? -40.f : PW + 40, U::rand(220, 360), 0.8f, NS());
      }
      if (nt <= 0 && atkT > 1 && n < 4) { nt = 0.4f; n++; Pt c = core(); fan(plasma, c.x, c.y, toP(c.x, c.y), 3, 0.3f, 260); A::sfx("eshot2"); }
      if (atkT > 2.6f) endAtk(*this, 1.6f);
    }
  }
  void draw(Canvas& ctx) override {
    Pt c = core();
    Gfx::boss(ctx, "bossMammoth", x, y + 11, 0.5f, 0.5f, 1.2f, flash, std::sin(t * 1.2f) * 0.02f);
    float m = mouth;
    coreInEllipse(ctx, c, 24 + m * 10, 12 + m * 20, flash > 0 ? "#fff" : "#60e0ff", "#0a3a60", "#06101a");
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(120, 230, 255), c.x, c.y, 70, 0.2f + 0.5f * m); ctx.comp(Comp::SourceOver);
    for (int s : {-1, 1}) Gfx::drawAt(ctx, "tusk", x + s * 45, y + 40, 0.25f, 0.06f, 1.42f, flash > 0, s * 0.236f, s < 0);
    lasersDraw(ctx, Rgb(140, 220, 255));
  }
};

/* ---------- boss 6: Pyrodrake (Ember Age) ---------- */
struct Slam { float y; bool left; float t, ext, len; bool hit; };
struct Pyrodrake : DeepBoss {
  std::vector<EP> cinders;
  std::vector<Slam> slams;
  Pyrodrake() { name = "PYRODRAKE"; call = "Warning! Pyrodrake rises from the magma!"; hp = maxHp = 6000; bonus = 100000; }
  Pt core() { return {x, y + 66, 34}; }
  Pt target() override { return core(); }
  Ell bounds() override { return {x, y, 150, 90}; }
  Hit test(float px, float py, float r) override { return circHit(core(), px, py, r) ? HIT_WEAK : ellHit({x, y - 10, 80, 70}, px, py, r) ? HIT_ARMOR : HIT_NONE; }
  bool touch(const Player& p) override {
    if (ellHit({x, y, 80, 90}, p.x, p.y, 6)) return true;
    for (auto& s : slams) if (s.ext > 0.3f && std::fabs(p.y - s.y) < 28 && (s.left ? p.x < s.ext * s.len : p.x > PW - s.ext * s.len)) return true;
    return false;
  }
  void makeCinders(int k) { for (int i = 0; i < k; i++) { SpawnOpt o; o.x = x; o.y = y; o.ci = i; o.cn = k; o.noStat = true; cinders.push_back(spawn("cinder", o)); } }
  void slam(bool left) { slams.push_back({U::clamp(P().y + U::rand(-20, 20), 300, PH - 60), left, 0, 0, PW * 0.72f, false}); A::sfx("charge"); }
  void update(float dt) override {
    t += dt; enter(*this, dt, 130);
    for (auto& s : slams) {
      s.t += dt;
      if (s.t < 0.8f) s.ext = 0;
      else if (s.t < 0.95f) { s.ext = (s.t - 0.8f) / 0.15f; if (!s.hit) { s.hit = true; A::sfx("roar"); Fx::shake = std::max(Fx::shake, 10.f); } }
      else if (s.t < 1.45f) s.ext = 1;
      else s.ext = std::max(0.f, 1 - (s.t - 1.45f) / 0.5f);
    }
    slams.erase(std::remove_if(slams.begin(), slams.end(), [](const Slam& s) { return s.t >= 2; }), slams.end());
    if (dying) slams.clear();
    if (entered && !started) { started = true; makeCinders(5); }
    if (entered) x = PW / 2 + std::sin(swayT(*this) * 0.4f) * 110;
    cinders.erase(std::remove_if(cinders.begin(), cinders.end(), [](const EP& e) { return e->dead; }), cinders.end());
    for (auto& e : cinders) { float a = t * 0.8f + e->ci * TAU / e->cn; e->x = x + std::cos(a) * 165; e->y = y + 20 + std::sin(a) * 110; }
    vulnMul = cinders.size() >= 2 ? 0.25f : 1;
    if (dying || !entered) return;
    bool P2 = hp < maxHp / 2;
    if (P2 && !respawned) { respawned = true; makeCinders(4); A::sfx("roar"); }
    if (!cycle(dt, P2 ? std::vector<int>{0, 1, 3, 2, 1} : std::vector<int>{0, 1, 2}, P2)) return;
    Pt c = core();
    if (atk == 0) {
      if (nt <= 0) { nt = P2 ? 0.065f : 0.08f; float a = atkT * 2.3f; for (int k = 0; k < 4; k++) ember(c.x, c.y, a + k * TAU / 4, 200); A::sfx("eshot"); }
      if (atkT > 3) endAtk(*this, 1.2f);
    } else if (atk == 1) {
      if (nt <= 0) { nt = 0.7f; slam(n % 2 == 0); n++; if (n >= (P2 ? 4 : 3)) endAtk(*this, 1.8f); }
    } else if (atk == 2) {
      if (nt <= 0) { nt = P2 ? 0.13f : 0.16f; auto [l, r] = corridor(0); EShotOpt o = opt("e_ember", 10, DMG(), false); ember(U::rand(l + 10, r - 10), -10, DOWN + U::rand(-0.35f, 0.35f), U::rand(240, 320), &o); }
      if (atkT > 2.6f) endAtk(*this, 1.2f);
    } else if (atk == 3) {
      if (nt <= 0 && !cinders.empty()) { nt = 0.16f; auto& e = cinders[n % cinders.size()]; bolt(e->x, e->y, aim(*e), 400); A::sfx("eshot2"); n++; }
      if (n >= 10 || cinders.empty()) { ring(c.x, c.y, 20, 190 * sp(), t, opt("e_ember", 8, DMG(), false)); endAtk(*this, 1.2f); }
    }
  }
  void draw(Canvas& ctx) override {
    Pt c = core();
    float flap = std::sin(t * 2.2f);
    // magma slams from the walls
    for (auto& s : slams) {
      float x0 = s.left ? 0 : PW;
      if (s.ext <= 0) {
        float a = 0.2f + 0.3f * std::fabs(std::sin(s.t * 20));
        ctx.fillStyle(rgba(255, 120, 40, a * 0.35f)); ctx.fillRect(s.left ? 0 : PW - s.len, s.y - 26, s.len, 52);
        continue;
      }
      float Lx = s.ext * s.len, xs = s.left ? 0 : PW - Lx;
      ctx.fillStyle(linear(0, s.y - 26, 0, s.y + 26).stop(0, "#3a1408").stop(0.5, "#ff7a20").stop(1, "#3a1408"));
      ctx.beginPath(); ctx.roundRect(xs, s.y - 24, Lx, 48, 20); ctx.fill();
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 140, 40), s.left ? Lx : PW - Lx, s.y, 50, 0.8f, true); ctx.comp(Comp::SourceOver);
      for (int i = 0; i < 3; i++) Fx::glow(x0 + (s.left ? 1 : -1) * U::rand(0, Lx), s.y + U::rand(-20, 20), 4, 12, Rgb(255, 160, 60), 0.3f, false, 1, 0, -40);
    }
    Gfx::boss(ctx, "bossDrake", x, c.y + 3, 0.5f, 0.5f, 1.15f, flash);
    ctx.fillStyle("#0c0402"); ctx.beginPath(); ctx.arc(c.x, c.y, c.r + 4, 0, TAU); ctx.fill();
    ctx.fillStyle(radial(c.x - 6, c.y - 6, 2, c.x, c.y, c.r).stop(0, "#ffffff").stop(0.4, flash > 0 ? "#fff" : "#ffb030").stop(1, "#5a1000"));
    ctx.beginPath(); ctx.arc(c.x, c.y, c.r, 0, TAU); ctx.fill();
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(255, 140, 40), c.x, c.y, 90, 0.35f + 0.1f * flap);
    if (vulnMul < 1) { ctx.strokeStyle(rgba(255, 200, 120, 0.45f + 0.2f * std::sin(t * 8))); ctx.lineWidth(4); ctx.beginPath(); ctx.arc(c.x, c.y, c.r + 16, 0, TAU); ctx.stroke(); }
    ctx.comp(Comp::SourceOver);
  }
};

/* ---------- boss 7: Iron Colossus (Machine Age) ---------- */
struct Colossus : DeepBoss {
  float hatch = 0, hatchT = 0;
  Colossus() { name = "IRON COLOSSUS"; call = "Warning! The Iron Colossus is online!"; hp = maxHp = 6600; bonus = 120000; }
  Pt core() { return {x, y + 70, 30}; }
  std::array<Pt, 2> guns() { return {Pt{x - 121, y + 2, 0}, Pt{x + 121, y + 2, 0}}; }
  Pt target() override { return core(); }
  Ell bounds() override { return {x, y, 160, 90}; }
  Hit test(float px, float py, float r) override {
    Pt c = core();
    if (hatch > 0.6f) { if (circHit(c, px, py, r)) return HIT_WEAK; if (py > c.y && std::fabs(px - c.x) < 36) return HIT_NONE; }
    return ellHit({x, y, 165, 100}, px, py, r) ? HIT_ARMOR : HIT_NONE;
  }
  bool touch(const Player& p) override { return ellHit({x, y, 160, 95}, p.x, p.y, 6); }
  void update(float dt) override {
    t += dt; enter(*this, dt, 140);
    hatch = U::lerp(hatch, hatchT, std::min(1.f, dt * 6));
    lasersUpdate(dt);
    if (entered) x = PW / 2 + std::sin(swayT(*this) * 0.35f) * 90;
    if (dying || !entered) return;
    bool P2 = hp < maxHp / 2;
    if (!cycle(dt, P2 ? std::vector<int>{0, 1, 3, 2, 1, 3} : std::vector<int>{0, 1, 2, 1}, P2)) return;
    if (atk == 0) {
      hatchT = 0;
      if (nt <= 0) { nt = 0.32f; n++; for (auto& g : guns()) bolt(g.x, g.y + 20, toP(g.x, g.y) + U::rand(-0.08f, 0.08f), 430); A::sfx("eshot2"); if (n >= 9) endAtk(*this, 1.0f); }
    } else if (atk == 1) {
      hatchT = 1;
      if (atkT > 0.5f && nt <= 0) {
        nt = 0.6f; n++;
        Pt c = core();
        fan(plasma, c.x, c.y + 20, toP(c.x, c.y), 9, 1.2f, 250); A::sfx("eshot2");
        if (n >= 3) { endAtk(*this, 1.6f); if (P2) fromEdge("skimmer", U::random() < 0.5f ? -40.f : PW + 40, U::rand(220, 360), 0, NS()); }
      }
    } else if (atk == 2) {
      hatchT = 0;
      if (nt <= 0) {
        nt = 0.3f; n++;
        int s = n % 2 ? -1 : 1;
        SpawnOpt o; o.x = x + s * 100; o.y = y - 40; o.vx = s * 240.f; o.vy = -200; o.noStat = true;
        spawn("seeker", o); A::sfx("missile");
        if (n >= 6) endAtk(*this, 1.2f);
      }
    } else if (atk == 3) {
      hatchT = 1;
      if (n < 2 && nt <= 0) {
        nt = 1.5f; n++;
        Pt c = core();
        float a = toP(c.x, c.y);
        for (float o : {-0.32f, 0.f, 0.32f}) laser([this] { return core(); }, a + o + (n == 2 ? 0.16f : 0), 0.85f, 0.5f);
      }
      if (atkT > 3.2f) endAtk(*this, 1.6f);
    }
  }
  void draw(Canvas& ctx) override {
    Pt c = core();
    Gfx::boss(ctx, "bossColossus", x, y + 22, 0.5f, 0.5f, 1.2f, flash);
    // reactor behind the hatch doors
    ctx.fillStyle("#08090c"); ctx.fillRect(c.x - 30, c.y - 28, 60, 56);
    ctx.fillStyle(radial(c.x - 6, c.y - 6, 2, c.x, c.y, c.r).stop(0, "#fff").stop(0.4, flash > 0 ? "#fff" : "#ff8a20").stop(1, "#4a1000"));
    ctx.beginPath(); ctx.arc(c.x, c.y, c.r * (0.8f + 0.06f * std::sin(t * 8)), 0, TAU); ctx.fill();
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 140, 40), c.x, c.y, 70, 0.25f + 0.5f * hatch); ctx.comp(Comp::SourceOver);
    float off = hatch * 30;
    ctx.save(); ctx.clipRect(c.x - 31, c.y - 30, 62, 60);
    Gfx::drawAt(ctx, "hatchL", c.x - off, c.y, 1, 0.5f, 1, flash > 0);
    Gfx::drawAt(ctx, "hatchR", c.x + off, c.y, 0, 0.5f, 1, flash > 0);
    ctx.restore();
    for (auto& g : guns()) Gfx::drawAt(ctx, "gunTurret", g.x, g.y, 0.5f, 0.32f, 0.75f, flash > 0, toP(g.x, g.y) - PI / 2);
    lasersDraw(ctx, Rgb(255, 120, 40));
  }
};

/* ---------- boss 8: Astral Seed (Star Seed) ---------- */
struct Astral : DeepBoss {
  std::vector<EP> gens;
  Astral() { name = "ASTRAL SEED"; call = "Warning! The Astral Seed has awakened!"; hp = maxHp = 8400; bonus = 150000; }
  float beat() { return 1 + 0.07f * std::pow(std::max(0.f, std::sin(t * (hp < maxHp * 0.3f ? 9 : 6))), 6.f); }
  Pt core() { return {x, y + 42, 46 * beat()}; }
  Pt target() override { return core(); }
  Ell bounds() override { return {x, y, 120, 120}; }
  Hit test(float px, float py, float r) override { return circHit(core(), px, py, r) ? HIT_WEAK : ellHit({x, y - 40, 115, 90}, px, py, r) ? HIT_ARMOR : HIT_NONE; }
  bool touch(const Player& p) override { return ellHit({x, y, 110, 120}, p.x, p.y, 6); }
  void makeGens(int k, float off = 0) { for (int i = 0; i < k; i++) { SpawnOpt o; o.x = x; o.y = y; o.gi = i; o.gn = k; o.off = off; o.noStat = true; gens.push_back(spawn("gen", o)); } }
  void update(float dt) override {
    t += dt; enter(*this, dt, 150);
    lasersUpdate(dt);
    if (entered && !started) { started = true; makeGens(4); }
    if (entered) x = PW / 2 + std::sin(swayT(*this) * 0.3f) * 80;
    gens.erase(std::remove_if(gens.begin(), gens.end(), [](const EP& e) { return e->dead; }), gens.end());
    for (auto& e : gens) { float a = t * 0.35f + e->off + e->gi * TAU / e->gn; e->x = x + std::cos(a) * 200; e->y = y + 20 + std::sin(a) * 120; }
    vulnMul = gens.empty() ? 1 : 0.15f;
    if (dying || !entered) return;
    bool P2 = hp < maxHp / 2, rage = hp < maxHp * 0.3f;
    if (P2 && !respawned) { respawned = true; makeGens(2, 0.8f); A::sfx("roar"); A::say("Shield generators restored!"); }
    if (!cycle(dt, P2 ? std::vector<int>{0, 1, 2, 3, 4, 1} : std::vector<int>{0, 1, 2, 3}, rage)) return;
    Pt c = core();
    if (atk == 0) {
      if (nt <= 0) { nt = rage ? 0.07f : 0.09f; float a = atkT * 2; for (int k = 0; k < 3; k++) bolt(c.x, c.y, a + k * TAU / 3, 220); if (P2) bolt(c.x, c.y, -a * 1.3f, 200); A::sfx("eshot"); }
      if (atkT > 3.4f) endAtk(*this, 1.1f);
    } else if (atk == 1) {
      auto set = [&](std::vector<float> o) { float a = toP(c.x, c.y); for (float d : o) laser([this] { return core(); }, a + d, 0.85f, 0.5f); };
      if (n == 0) { n = 1; set({-0.42f, 0, 0.42f, U::rand(0.7f, 0.9f) * (U::random() < 0.5f ? -1 : 1)}); }
      if (n == 1 && atkT > 1.55f) { n = 2; set({-0.2f, 0.2f, -0.62f, 0.62f}); }
      if (atkT > 3.1f) endAtk(*this, 1.2f);
    } else if (atk == 2) {
      if (n == 0) {
        n = 1;
        fromEdge("skimmer", -40, U::rand(200, 340), 0, NS()); fromEdge("skimmer", PW + 40, U::rand(200, 340), 0.4f, NS());
        auto [l, r] = corridor(PH - 40);
        fromEdge("stalker", U::rand(l + 60, (l + r) / 2), PH + 30, 0.8f, NS()); fromEdge("stalker", U::rand((l + r) / 2, r - 60), PH + 30, 1.1f, NS());
        if (P2) hornetPack("bottom", 1.6f);
      }
      if (atkT > 2.6f) endAtk(*this, 1.4f);
    } else if (atk == 3) {
      if (nt <= 0) {
        nt = 0.7f; n++;
        float gapA = toP(c.x, c.y) + U::rand(-0.4f, 0.4f);
        const int k = 26;
        EShotOpt o = opt("e_plasma", 8, HEAVY(), false);
        for (int i = 0; i < k; i++) { float a = i * TAU / k; if (std::fabs(U::angDiff(a, gapA)) < 0.36f) continue; plasma(c.x, c.y, a, 200, &o); }
        A::sfx("eshot2");
        if (n >= 3) endAtk(*this, 1.2f);
      }
    } else if (atk == 4) {
      if (nt <= 0) { nt = 0.25f; n++; EShotOpt o = opt("e_plasma", 9, HEAVY(), false); o.home = 1.6f; plasma(c.x, c.y, toP(c.x, c.y) + U::rand(-1.2f, 1.2f), 190, &o); A::sfx("eshot"); if (n >= 6) endAtk(*this, 1.2f); }
    }
  }
  void draw(Canvas& ctx) override {
    Pt c = core();
    float s = beat();
    // tethers to the generators
    for (auto& e : gens) {
      ctx.strokeStyle("#1a1240"); ctx.lineWidth(8); ctx.beginPath(); ctx.moveTo(x, y); ctx.quadraticCurveTo((x + e->x) / 2, (y + e->y) / 2 - 40, e->x, e->y); ctx.stroke();
      ctx.comp(Comp::Lighter); ctx.strokeStyle(rgba(190, 150, 255, 0.3f + 0.3f * std::sin(t * 6))); ctx.lineWidth(2); ctx.stroke(); ctx.comp(Comp::SourceOver);
    }
    Gfx::boss(ctx, "bossAstral", x, c.y + 47 * s, 0.5f, 0.5f, s, flash, std::sin(t * 0.4f) * 0.05f);
    ctx.comp(Comp::Lighter);
    for (int i = 0; i < 10; i++) { float a = t * 0.3f + i * 0.63f; Gfx::glowAt(ctx, Rgb(220, 200, 255), x + std::cos(a) * 110, c.y + 40 + std::sin(a * 1.3f) * 70, 3, 0.8f, true); }
    ctx.comp(Comp::SourceOver);
    // core
    ctx.fillStyle("#06020e"); ctx.beginPath(); ctx.arc(c.x, c.y, c.r + 12, 0, TAU); ctx.fill();
    ctx.fillStyle(radial(c.x - 10, c.y - 10, 4, c.x, c.y, c.r).stop(0, "#ffffff").stop(0.3, flash > 0 ? "#fff" : "#c0a0ff").stop(0.8, "#4a1a9a").stop(1, "#14062a"));
    ctx.beginPath(); ctx.arc(c.x, c.y, c.r, 0, TAU); ctx.fill();
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(180, 140, 255), c.x, c.y, 130, 0.25f + (s - 1) * 4);
    if (vulnMul < 1) { ctx.strokeStyle(rgba(200, 180, 255, 0.45f + 0.2f * std::sin(t * 8))); ctx.lineWidth(4); ctx.beginPath(); ctx.arc(c.x, c.y, c.r + 22, 0, TAU); ctx.stroke(); }
    ctx.comp(Comp::SourceOver);
    lasersDraw(ctx, Rgb(200, 150, 255));
  }
};

/* ---------- obstacles and edge warnings (deepgfx.js) ---------- */
// bitmap beam cut into three: both ends keep their shape, the middle repeats
static void beam(Canvas& ctx, const Img& c, float x, float y, float w, float h) {
  float sh = (float)c.ph(), sw = (float)c.pw();
  float cap = std::round(sw * 0.14f), mid0 = std::round(sw * 0.3f), midW = std::round(sw * 0.4f);
  float k = h / sh, cw = std::min(cap * k, w / 2);
  ctx.drawImage(c, 0, 0, cap, sh, x, y, cw, h);
  ctx.drawImage(c, sw - cap, 0, cap, sh, x + w - cw, y, cw, h);
  float step = midW * k;
  for (float xx = x + cw; xx < x + w - cw; xx += step) {
    float dw = std::min(step, x + w - cw - xx);
    ctx.drawImage(c, mid0, 0, std::max(1.f, dw / k), sh, std::floor(xx), y, std::ceil(dw), h);
  }
}
void drawObstacle(Canvas& ctx, const Obstacle& o, float x, float y, float w, float h, float t) {
  static const std::map<std::string, std::string> OBK = {{"ice", "obIce"}, {"ember", "obEmber"}, {"machine", "obMachine"}, {"star", "obStar"}};
  auto it = OBK.find(o.kind);
  const Img* c = it != OBK.end() ? Gfx::get(it->second) : nullptr;
  if (!c) return;
  beam(ctx, *c, x, y, w, h);
  if (o.kind == "machine") { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 90, 40), o.from == "R" ? x + 22 : x + w - 22, y + h / 2, 10 + 4 * std::sin(t * 6), 0.7f, true); ctx.comp(Comp::SourceOver); }
  if (o.kind == "ember") { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 90, 20), x + w / 2, y + h, std::min(80.f, w), 0.25f * (0.5f + 0.5f * std::sin(t * 3 + x * 0.02f))); ctx.comp(Comp::SourceOver); }
}
void drawWarn(Canvas& ctx, const Warn& w) {
  float a = 0.5f + 0.5f * std::sin(w.t * 18);
  ctx.save(); ctx.translate(w.x, w.y); ctx.rotate(w.a);
  ctx.comp(Comp::Lighter);
  Gfx::glowAt(ctx, Rgb(255, 60, 40), 0, 0, 34, 0.35f * a);
  ctx.fillStyle(rgba(255, 90 + (int)(100 * a), 60, 0.6f + 0.4f * a));
  for (float o : {0.f, 14.f}) {
    ctx.beginPath(); ctx.moveTo(o + 12, 0); ctx.lineTo(o - 4, -12); ctx.lineTo(o - 4, -5); ctx.lineTo(o + 3, 0); ctx.lineTo(o - 4, 5); ctx.lineTo(o - 4, 12); ctx.closePath(); ctx.fill();
  }
  ctx.restore();
}

/* ---------- themes of the later ages: foreground particles and the ember glow ---------- */
struct ForeP { float x, y, z, s, p; };
static std::vector<ForeP> foreP;
static void fore(Canvas& ctx, float dist_, float t_, Rgb rgb, int kind) {  // 0 snow, 1 ember, 2 spark, 3 twinkle
  if (foreP.empty()) for (int i = 0; i < 40; i++) foreP.push_back({U::random() * PW, U::random() * PH, 1.2f + U::random() * 0.9f, 1 + U::random() * 2.2f, U::random() * TAU});
  ctx.comp(kind == 0 ? Comp::SourceOver : Comp::Lighter);
  auto mod = [](float a, float m) { return std::fmod(std::fmod(a, m) + m, m); };
  for (auto& p : foreP) {
    float x = p.x, y = mod(p.y + dist_ * p.z, PH);
    if (kind == 0) { x = mod(x + std::sin(t_ + p.p) * 24 + t_ * 14 * p.z, PW); y = std::fmod(y + t_ * 30 * p.z, PH); }
    else if (kind == 1) { x = std::fmod(x + std::sin(t_ * 2 + p.p) * 10 + PW, PW); y = mod(y - t_ * 90 * p.z, PH); }
    float a = kind == 3 ? 0.3f + 0.6f * std::max(0.f, std::sin(t_ * 3 + p.p * 5)) : 0.6f;
    ctx.fillStyle(rgba(rgb, a));
    if (kind == 2) ctx.fillRect(x, y, 1.5f, p.s * p.z * 3);
    else ctx.fillRect(x, y, p.s * p.z, p.s * p.z);
  }
  ctx.comp(Comp::SourceOver);
}

static void initThemes() {
  auto th = [](const char* d, Rgb edge, int seed, Rgb spark) { Gfx::Theme t; t.deco = d; t.edge = edge; t.seed = seed; t.spark = spark; t.par = {0.3f, 0.62f}; return t; };
  Gfx::THEMES["ice"] = th("ice", Rgb(225, 248, 255), 13, Rgb(235, 245, 255));
  Gfx::THEMES["ice"].fore = [](Canvas& c, float d, float t) { fore(c, d, t, Rgb(240, 248, 255), 0); };
  Gfx::THEMES["ember"] = th("ember", Rgb(255, 120, 40), 15, Rgb(255, 170, 90));
  Gfx::THEMES["ember"].fore = [](Canvas& c, float d, float t) { fore(c, d, t, Rgb(255, 140, 50), 1); };
  Gfx::THEMES["ember"].under = [](Canvas& c, float, float t) { c.fillStyle(rgba(255, 70, 10, 0.05f + 0.04f * std::sin(t * 1.7f))); c.fillRect(0, 0, PW, PH); };
  Gfx::THEMES["machine"] = th("machine", Rgb(255, 170, 60), 17, Rgb(255, 200, 120));
  Gfx::THEMES["machine"].fore = [](Canvas& c, float d, float t) { fore(c, d, t, Rgb(255, 190, 90), 2); };
  Gfx::THEMES["star"] = th("star", Rgb(190, 150, 255), 19, Rgb(220, 200, 255));
  Gfx::THEMES["star"].fore = [](Canvas& c, float d, float t) { fore(c, d, t, Rgb(230, 220, 255), 3); };
}

void initDeep() {
  LEVELS.push_back({"Ice Age", "ice", "age5", "boss2", "mammothrax", "THE LATER AGES", 90, 71, {60, 120, 440},
    {{"needles", "skimmers", "gate", "stalkers", "sentinels", "spurs", "hornetsSide", "ark", "skimmers", "crawlers", "needles2", "warden", "stalkers"},
     {"hornetsAll", "blocks", "skimmers", "seekers", "stalkers", "gate", "needles2", "sentinels", "ark", "crawlers", "spurs", "warden", "skimmers", "hornetsAll"}}});
  LEVELS.push_back({"Ember Age", "ember", "age6", "boss2", "pyrodrake", "THE LATER AGES", 95, 83, {70, 130, 400},
    {{"skimmers", "spurs", "stalkers", "needles2", "seekers", "gate", "warden", "hornetsAll", "crawlers", "maze", "skimmers", "ark", "stalkers"},
     {"stalkers", "blocks", "hornetsSide", "sentinels", "skimmers", "maze", "warden", "needles2", "seekers", "gate", "stalkers", "ark", "crawlers", "hornetsAll"}}});
  LEVELS.push_back({"Machine Age", "machine", "age7", "boss2", "colossus", "THE LATER AGES", 100, 97, {70, 130, 360},
    {{"hornetsAll", "maze", "skimmers", "stalkers", "warden", "sentinels", "spurs", "seekers", "needles2", "ark", "crawlers", "gate", "skimmers", "stalkers"},
     {"skimmers", "stalkers", "blocks", "warden", "hornetsSide", "maze", "seekers", "crawlers", "needles2", "gate", "warden", "ark", "stalkers", "hornetsAll"}}});
  LEVELS.push_back({"Star Seed", "star", "age8", "boss2", "astral", "THE LATER AGES", 105, 113, {60, 120, 340},
    {{"hornetsAll", "skimmers", "maze", "stalkers", "warden", "seekers", "gate", "needles2", "sentinels", "skimmers", "ark", "spurs", "stalkers", "hornetsAll"},
     {"warden", "stalkers", "maze", "skimmers", "seekers", "blocks", "hornetsAll", "warden", "needles2", "gate", "stalkers", "crawlers", "ark", "skimmers", "hornetsAll"}}});
  initEnemies();
  initPatterns();
  initThemes();
  BOSSES["mammothrax"] = [] { return std::unique_ptr<Boss>(new Mammothrax()); };
  BOSSES["pyrodrake"] = [] { return std::unique_ptr<Boss>(new Pyrodrake()); };
  BOSSES["colossus"] = [] { return std::unique_ptr<Boss>(new Colossus()); };
  BOSSES["astral"] = [] { return std::unique_ptr<Boss>(new Astral()); };
}
}  // namespace G
