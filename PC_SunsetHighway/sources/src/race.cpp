// SUNSET HIGHWAY (native): pseudo-3D road, route with forks, traffic, driving physics and the animated convertible
// (counterpart of race.js). The track is built with the same seeded generator as in the browser, so every stage
// has the same curves, hills, scenery and traffic.
#include "race.h"
#include <algorithm>
#include <cmath>
#include <regex>
#include "audio.h"
#include "input.h"
#include "states.h"

namespace A = Audio;
namespace I = Input;
using Gfx::LW;
using Gfx::LH;

namespace G {
bool cheat = false, mouseMode = false;
int lastStage = 0;
std::function<Drive()> autopilot;
}  // namespace G

namespace R {
const float DEPTH = 1.f / std::tan((100.f / 2) * U::PI / 180);
const float PZ = CAMH * DEPTH;
const float MAXV = SEG * 60;  // 290 km/h
const float SPRK = 0.45f;     // scenery world size factor
const float CARW = 480 / RW;  // player car width in road units

std::deque<Seg> segs;
std::vector<std::unique_ptr<Car>> cars;
std::vector<Part> parts;
std::vector<Critter> critters;
std::vector<Checkpoint> checkpoints;
std::optional<Bubble> bubble;
std::optional<Msg> msg;
std::optional<ForkAt> forkAt;
float speed = 0, x = 0, pos = 0, time = 0, score = 0, steer = 0, accel = 0, brake = 0, phaseT = 0, skyX = 0, t = 0, crash = 0, crashT = 1, bump = 0, slap = 0,
      whee = 0, themeMix = 1;
int gear = 0, row = 0, col = 0, side = 0, goalSeg = 0, scene = -1;
bool locked = false, cheated = false, crashSoft = false;
std::string phase = "countdown";
std::vector<int> route;
const Node* curNode = nullptr;
const Node* prevNode = nullptr;
static int gateStart = 0, lastCount = 0, nextCol = 0;
static float offT = 0, prevCenter = 0, lastSlope = 0;
static bool prevMerge = false, hasLastSlope = false;
static std::vector<std::tuple<float, float, float, Rgb>> glows;

/* ---------- route: five rows of stages, a fork at the end of each ---------- */
const std::vector<std::vector<Node>> NODES = {
  {{"Palm Beach", "beach", 0}},
  {{"Cactus Flats", "desert", 0}, {"Pine Valley", "forest", 0}},
  {{"Red Canyon", "canyon", 0}, {"Windmill Fields", "farm", 0}, {"Glacier Pass", "alps", 0}},
  {{"Lava Ridge", "volcano", 1}, {"Neon City", "city", 2}, {"Maple Lake", "autumn", 1}, {"Sunset Coast", "coast", 1}},
  {{"Ember Desert", "desert", 2}, {"Midnight Boulevard", "city", 2}, {"Harvest Moon", "farm", 2}, {"Summit Lodge", "alps", 1}, {"Paradise Bay", "beach", 1}},
};
static const int EXTEND[5] = {0, 60, 58, 57, 56};

/* ---------- track building ---------- */
static float lastY = 0;
struct Extra { float fork = 0, merge = 0; int side = 0; };
using ExtraFn = std::function<Extra(int i, int total)>;
static void addSeg(float curve, float y, const Node& node, const Extra& e) {
  int n = (int)segs.size();
  Seg s;
  s.index = n; s.curve = curve; s.node = &node; s.theme = &Gfx::THEMES.at(node.theme); s.color = (n / RUMBLE) % 2;
  s.p1.wy = lastY; s.p1.wz = n * SEG;
  s.p2.wy = y; s.p2.wz = (n + 1) * SEG;
  s.fork = e.fork; s.merge = e.merge; s.side = e.side;
  segs.push_back(std::move(s));
  lastY = y;
}
static float easeIn(float a, float b, float p) { return a + (b - a) * p * p; }
static float easeInOut(float a, float b, float p) { return a + (b - a) * (-std::cos(p * U::PI) / 2 + 0.5f); }
static void addRoad(const Node& node, int enter, int hold, int leave, float curve, float hill, const ExtraFn& extra = nullptr) {
  float y0 = lastY, y1 = y0 + hill * SEG;
  int total = enter + hold + leave;
  auto ex = [&](int i) { return extra ? extra(i, total) : Extra(); };
  for (int i = 0; i < enter; i++) addSeg(easeIn(0, curve, (float)i / enter), easeInOut(y0, y1, (float)i / total), node, ex(i));
  for (int i = 0; i < hold; i++) addSeg(curve, easeInOut(y0, y1, (float)(enter + i) / total), node, ex(enter + i));
  for (int i = 0; i < leave; i++) addSeg(easeInOut(curve, 0, (float)i / leave), easeInOut(y0, y1, (float)(enter + hold + i) / total), node, ex(enter + hold + i));
}
static void sprite(int i, const std::string& key, float offset, bool nocol = false, bool flip = false) {
  if (i < 0 || i >= (int)segs.size()) return;
  Gfx::Spr* s = Gfx::S(key);
  if (!s) return;
  segs[i].sprites.push_back({s, offset, U::rand() * 5, nocol, flip});
}

static void buildStage(int r, int c, int sd) {
  const Node& node = NODES[r][c];
  U::Rng rng((uint32_t)(r * 31 + c * 7 + 5));
  const Gfx::Theme& th = Gfx::THEMES.at(node.theme);
  int start = (int)segs.size();
  float hard = 2 + r * 0.6f;
  // entry: merge after a fork, start line or checkpoint gate
  if (sd) addRoad(node, 0, 150, 0, 0, 0, [sd](int i, int t) { Extra e; e.merge = 1 - (float)i / t; e.side = sd; return e; });
  addRoad(node, 0, 60, 0, 0, 0);
  int gate = start + (sd ? 170 : 20);
  if (r == 0) {
    gateStart = gate;
    sprite(gate, "startgate", 0, true); sprite(gate - 2, "flagman", -1.25f, true);
    for (int s : {-1, 1}) sprite(gate + 3, "crowd", s * 2.1f, true);
  } else {
    checkpoints.push_back({gate, r, false});
    sprite(gate, "cpgate", 0, true);
    for (int s : {-1, 1}) { sprite(gate - 4, "crowd", s * 2.0f, true); sprite(gate + 6, "crowd", s * 2.4f, true); }
  }
  for (int s : {-1, 1}) sprite(gate, "post", s * 1.14f);
  // body: random sequence of curves and hills
  int bodyStart = (int)segs.size();
  int target = 2300 + r * 220;
  auto signs = [&](float cv) {
    if (std::fabs(cv) < 3.2f) return;
    int i = (int)segs.size();
    for (int k = 0; k < 4; k++) sprite(i - 30 + k * 8, cv < 0 ? "curveL" : "curveR", cv < 0 ? 1.15f : -1.15f);  // the arrow points into the bend (swapped in the browser version)
  };
  while ((int)segs.size() - bodyStart < target) {
    float k = rng();
    int len = 40 + (int)std::floor(rng() * 60);
    float dir = rng() < 0.5f ? -1.f : 1.f;
    float hill = (rng() - 0.45f) * (20 + r * 12);
    if (k < 0.18f) addRoad(node, 20, len, 20, 0, hill * 0.6f);
    else if (k < 0.48f) { float cv = dir * (2 + rng() * hard); signs(cv); addRoad(node, 25, len, 25, cv, hill); }
    else if (k < 0.66f) {
      float cv = 2 + rng() * hard;
      signs(dir * cv); addRoad(node, 20, (int)(len * 0.6f), 20, dir * cv, hill * 0.5f);
      signs(-dir * cv); addRoad(node, 20, (int)(len * 0.6f), 20, -dir * cv, -hill * 0.5f);
    } else if (k < 0.82f) { float s = rng() < 0.5f ? 1.f : -1.f; addRoad(node, 30, len, 30, dir * 1.5f, s * (30 + r * 10)); }
    else { for (int j = 0; j < 3; j++) addRoad(node, 12, 16, 12, 0, (j % 2 ? -1 : 1) * (14.f + r * 5)); }
  }
  int bodyEnd = (int)segs.size();
  // scenery (the calls of the generator in the same order as in the browser)
  const auto& list = th.sprites;
  float tot = 0;
  for (auto& e : list) tot += e.second;
  auto pick = [&]() -> std::string { float rr = rng() * tot; for (auto& [key, w] : list) { if ((rr -= w) < 0) return key; } return list[0].first; };
  for (int i = bodyStart; i < bodyEnd; i += 2 + (int)std::floor(rng() * 4)) {
    for (int s : {-1, 1}) {
      if (rng() < 0.65f) {
        std::string key = pick();
        Gfx::Spr* sp = Gfx::S(key);
        bool big = sp->def.ww > 1800;
        float off = s * (1.35f + rng() * (big ? 2.5f : 1.6f) + (big ? 0.6f : 0));
        bool flip = sp->flipOk && rng() < 0.5f;
        sprite(i, key, off, false, flip);
      }
    }
    if (rng() < 0.03f) { std::string key = pick(); for (int j = 0; j < 8; j++) for (int s : {-1, 1}) sprite(i + j * 4, key, s * 1.4f); }
  }
  // traffic
  int nCars = 34 + r * 10;
  static const char* CK[] = {"car_blue", "car_yellow", "car_white", "car_green", "truck", "van"};
  for (int n = 0; n < nCars; n++) {
    int seg = bodyStart + 40 + (int)std::floor(rng() * (bodyEnd - bodyStart - 60));
    static const float LANES[4] = {-0.72f, -0.24f, 0.24f, 0.72f};
    float lane = LANES[(int)std::floor(rng() * 4)];
    std::string key = CK[(int)std::floor(rng() * 6)];
    float sp = MAXV * (0.25f + rng() * 0.3f) * (key == "truck" ? 0.8f : 1);
    Gfx::Spr* s = Gfx::S(key);
    auto car = std::make_unique<Car>(Car{s, lane, seg * SEG, (bodyEnd - 2) * SEG, sp, s->def.ww * SPRK / RW});
    segs[seg].cars.push_back(car.get());
    cars.push_back(std::move(car));
  }
  // end: fork or goal
  if (r < 4) {
    const Node& a = NODES[r + 1][c];
    const Node& b = NODES[r + 1][c + 1];
    int forkStart = (int)segs.size();
    addRoad(node, 0, 380, 0, 0, 0, [](int i, int) { Extra e; e.fork = std::min(1.f, i / 110.f); return e; });
    ForkAt f{forkStart, forkStart + 112, forkStart + 380, r, c, {a.name, b.name}};
    forkAt = f;
    std::string key = "fork_" + std::to_string(r) + "_" + std::to_string(c);
    Gfx::forkSign(key, a.name, b.name);
    sprite(forkStart + 30, key, 0, true);
    sprite(forkStart + 140, key, 0);
    for (int i = forkStart + 20; i < forkStart + 380; i += 6)
      for (int s : {-1, 1})
        if (rng() < 0.6f) { std::string k2 = pick(); float off = s * (3.1f + rng() * 1.5f); sprite(i, k2, off); }
  } else {
    addRoad(node, 0, 120, 0, 0, 0);
    goalSeg = (int)segs.size() - 40;
    sprite(goalSeg, "goalgate", 0, true);
    for (int s : {-1, 1}) { sprite(goalSeg, "post", s * 1.14f); sprite(goalSeg + 4, "crowd", s * 2.0f, true); sprite(goalSeg - 6, "crowd", s * 2.3f, true); }
    addRoad(node, 0, 300, 0, 0, 0);
  }
}

/* ---------- race setup ---------- */
void newRace() {
  segs.clear(); cars.clear(); parts.clear(); critters.clear(); checkpoints.clear(); lastY = 0;
  forkAt.reset(); goalSeg = 0;
  row = 0; col = 0; route = {0}; side = 0;
  buildStage(0, 0, 0);
  pos = (gateStart - 6) * SEG - PZ; x = -0.36f; speed = 0; gear = 0; steer = 0;
  time = 75; score = 0; cheated = G::cheat; phase = "countdown"; phaseT = 0;
  skyX = 0; t = 0; crash = 0; bump = 0; bubble.reset(); prevCenter = 0; locked = false; msg.reset();
  prevNode = &NODES[0][0]; curNode = &NODES[0][0]; themeMix = 1;
  slap = 0; whee = 0; offT = 0; lastCount = 0; hasLastSlope = false; prevMerge = false;
}

Seg& findSeg(float z) { return segs[std::min((int)segs.size() - 1, std::max(0, (int)std::floor(z / SEG)))]; }

struct Road { float c, w; };
struct Roads { Road r[2]; int n = 0; };
static Roads roadsOf(const Seg& s) {
  Roads o;
  if (s.fork > 0) { float sep = 1.3f * s.fork, w = 1 - 0.42f * s.fork; o.r[0] = {-sep, w}; o.r[1] = {sep, w}; o.n = 2; return o; }
  if (s.merge > 0) {
    float w = 1 - 0.42f * s.merge, c = s.side * 1.3f * s.merge;
    o.r[0] = {c, w}; o.n = 1;
    if (s.merge > 0.35f) { o.r[1] = {-s.side * 1.3f * (1 + (1 - s.merge) * 5), 0.58f}; o.n = 2; }
    return o;
  }
  o.r[0] = {0, 1}; o.n = 1;
  return o;
}
static bool onRoad(const Seg& s, float px) {
  Roads rs = roadsOf(s);
  for (int i = 0; i < rs.n; i++) if (std::fabs(px - rs.r[i].c) < rs.r[i].w + 0.02f) return true;
  return false;
}

/* ---------- speech bubbles and gags ---------- */
void say(const std::string& text, int who, float dur, bool quiet) {
  bubble = Bubble{text, who, dur};
  if (!quiet) A::line(text);
}

static void crashFn(bool soft) {
  crash = soft ? 1.4f : 2.8f; crashSoft = soft; crashT = crash;
  A::sfx("crash");
  if (!soft) Main::later(0.35f, [] { A::sfx("boing"); });
  say(soft ? "WHOA!" : "AAAAH!", 1, 1);
  for (int i = 0; i < 24; i++) parts.push_back({2, LW / 2 + U::rand(-40, 40), LH - 40.f, U::rand(-160, 160), U::rand(-200, -40), U::rand(0.4f, 0.9f), 400});
}

static void updateCritters(float dt, const Seg& seg) {
  const std::string& kind = seg.theme->critter;
  if (kind == "gull" && U::random() < dt * 0.25f) { critters.push_back({0, -20, U::rand(20, 90), U::rand(30, 60), 0, 0}); if (U::random() < 0.5f) A::sfx("gull"); }
  if (kind == "tumble" && U::random() < dt * 0.15f) critters.push_back({1, -3, 0, U::rand(0.8f, 1.4f), 0, pos + PZ + SEG * U::rand(30, 60)});
  if (kind == "cowmoo" && U::random() < dt * 0.1f) A::sfx("moo");
  for (int i = (int)critters.size() - 1; i >= 0; i--) {
    Critter& c = critters[i];
    c.t += dt;
    c.x += c.vx * dt;
    if (c.k == 0) { if (c.x > LW + 30) critters.erase(critters.begin() + i); }
    else if (c.x > 3.5f || c.z < pos) critters.erase(critters.begin() + i);
  }
}

/* ---------- update ---------- */
void update(float dt) {
  t += dt; phaseT += dt;
  if (G::cheat) cheated = true;
  if (bubble && (bubble->t -= dt) <= 0) bubble.reset();
  slap = std::max(0.f, slap - dt); whee = std::max(0.f, whee - dt); bump = std::max(0.f, bump - dt);
  if (msg && (msg->t -= dt) <= 0) msg.reset();
  themeMix = std::min(1.f, themeMix + dt / 3);

  // input
  float acc_ = 0, brk = 0, st = 0;
  bool racing = phase == "race";
  if (G::autopilot && racing) { G::Drive d = G::autopilot(); acc_ = d.accel; brk = d.brake; st = d.steer; }
  else if (racing) {
    if (I::held("accel")) acc_ = 1;
    if (I::held("brake")) brk = 1;
    if (I::held("left")) st -= 1;
    if (I::held("right")) st += 1;
    const auto& pad = I::pad;
    if (pad.connected) {
      if (std::fabs(pad.axes[0]) > 0.15f) st += pad.axes[0];
      acc_ = std::max({acc_, pad.values[7], pad.buttons[0] ? 1.f : 0.f});
      brk = std::max({brk, pad.values[6], pad.buttons[1] ? 1.f : 0.f});
    }
    if (st != 0 || acc_ != 0 || brk != 0) G::mouseMode = I::mouse.buttons != 0 && G::mouseMode;
    if (I::mouse.moved && I::mouse.inside) G::mouseMode = true;
    if (G::mouseMode) {
      st = U::clamp((I::mouse.x - U::W / 2) / (U::W * 0.3f), -1, 1);
      if (I::mouse.buttons & 1) acc_ = 1;
      if (I::mouse.buttons & 4) brk = 1;  // right button, as the controls screen says
    }
    st = U::clamp(st, -1, 1);
  }
  accel = acc_; brake = brk;
  steer = U::lerp(steer, st, std::min(1.f, dt * 10));

  Seg& pseg = findSeg(pos + PZ);
  float sp = speed / MAXV;

  if (crash > 0) {
    crash -= dt;
    speed = std::max(0.f, speed - MAXV * 2 * dt);
    if (crash <= 0) {
      x = roadsOf(pseg).r[0].c;
      say(U::pick(std::vector<std::string>{"OUCH!", "MY HAIR!", "NICE ONE...", "WHO PUT THAT THERE?"}), 1, 1.8f);
      slap = 0.9f; A::sfx("slap");
    }
  } else {
    // gears: low up to 190 km/h, high up to 290 km/h
    if (Main::autoGear) {
      if (gear == 0 && sp > 0.6f) { gear = 1; A::sfx("shift"); }
      else if (gear == 1 && sp < 0.38f) { gear = 0; A::sfx("shift"); }
    }
    float top = gear ? MAXV : MAXV * 0.66f;
    float acc = gear ? (sp < 0.35f ? 0.22f : 0.62f) : 1.1f;
    bool onr = onRoad(pseg, x);
    if (accel > 0 && racing) speed += (MAXV / 5.2f) * acc * accel * dt;
    else speed -= (MAXV / 6) * dt;
    if (brake > 0) speed -= MAXV * 1.1f * brake * dt;
    if (speed > top) speed = std::max(top, speed - MAXV * 0.6f * dt);
    if (!onr) {
      offT += dt;
      if (speed > MAXV * 0.3f) speed -= MAXV * 0.6f * dt;
      if (U::chance(sp * 2)) parts.push_back({0, LW / 2 + U::rand(-60, 60), LH - 20.f, U::rand(-40, 40), U::rand(-60, -20), 0.6f, 0, pseg.theme->ground[0]});
      if (offT > 0.6f && !bubble && U::chance(0.02f)) say(U::pick(std::vector<std::string>{"EYES ON THE ROAD!", "THIS IS NOT A ROAD!", "MY SHOES!"}), 1);
    } else offT = 0;
    speed = U::clamp(speed, 0, MAXV);
    // steering and centrifugal force
    float dx = dt * 2.2f * std::min(1.f, sp * 1.6f + 0.05f);
    if (racing || phase == "goal" || phase == "timeup") x += dx * steer;
    x -= dx * sp * pseg.curve * 0.28f;
    x = U::clamp(x, -4.5f, 4.5f);
  }

  // merging road after a fork: carry the car with its road
  if (pseg.merge > 0) { float c = roadsOf(pseg).r[0].c; if (prevMerge) x += c - prevCenter; prevCenter = c; prevMerge = true; }
  else prevMerge = false;

  pos += speed * dt;
  skyX += pseg.curve * sp * dt * 60 * 3;
  Seg& npseg = findSeg(pos + PZ);

  // collisions with scenery
  if (crash <= 0 && !G::cheat) {
    for (auto& s : npseg.sprites) {
      if (s.nocol) continue;
      float w = (s.s->def.ww * SPRK) / RW;
      float sx = s.offset < 0 ? s.offset - w / 2 : s.offset + w / 2;
      if (std::fabs(x - sx) < (w * 0.7f + CARW) / 2) {
        if (speed > MAXV * 0.15f) crashFn(false);
        else { speed = 0; x += x < sx ? -0.05f : 0.05f; }
        break;
      }
    }
  }
  // traffic
  for (int ci = (int)cars.size() - 1; ci >= 0; ci--) {
    Car* c = cars[ci].get();
    Seg& old = findSeg(c->z);
    c->z += c->speed * dt;
    auto unlink = [&](Seg& s) { auto it = std::find(s.cars.begin(), s.cars.end(), c); if (it != s.cars.end()) s.cars.erase(it); };
    // traffic never drives into a fork or a merge: at the end of its stage it turns off and is gone
    if (c->z >= c->zEnd) { unlink(old); cars.erase(cars.begin() + ci); continue; }
    Seg& ns = findSeg(c->z);
    if (&ns != &old) { unlink(old); ns.cars.push_back(c); }
    // gentle lane keeping away from the player
    float dz = c->z - (pos + PZ);
    if (dz > 0 && dz < SEG * 20 && std::fabs(c->x - x) < 0.3f && speed > c->speed) c->x += (c->x > x ? 1 : -1) * 0.25f * dt;
    c->x = U::clamp(c->x, -0.8f, 0.8f);
    if (crash <= 0 && !G::cheat && c->zEnd - c->z > SEG * 12 && dz > -SEG * 0.3f && dz < SEG * 0.9f && std::fabs(c->x - x) < (c->w + CARW) * 0.45f && speed > c->speed) {
      float diff = (speed - c->speed) / MAXV;
      if (diff > 0.45f) crashFn(true);
      else {
        speed = c->speed * 0.7f; pos = c->z - PZ - SEG * 0.9f; bump = 0.3f; A::sfx("bump");
        say(U::pick(std::vector<std::string>{"HEY!", "ROAD HOG!", "BEEP BEEP!"}), 0, 1.2f);
      }
    }
    if (dz < 0 && dz > -SEG && !c->passed) c->passed = true;
  }

  // fork: lock the chosen road and build the next stage
  if (forkAt && !locked && npseg.index >= forkAt->lock) {
    locked = true;
    Roads roads = roadsOf(npseg);
    side = x < 0 ? -1 : 1;
    float rc = roads.r[side < 0 ? 0 : std::min(1, roads.n - 1)].c;
    if (std::fabs(x - rc) > 0.8f) x = rc * 0.9f;
    ForkAt f = *forkAt;
    int ncol = f.col + (side > 0 ? 1 : 0);
    nextCol = ncol;
    forkAt.reset();
    buildStage(f.row + 1, ncol, side);
  }
  // checkpoints
  for (auto& cp : checkpoints) {
    if (!cp.done && npseg.index >= cp.seg) {
      cp.done = true;
      row = cp.row; col = nextCol; route.push_back(col);
      prevNode = curNode; curNode = &NODES[row][col]; themeMix = 0;
      time += EXTEND[cp.row]; locked = false;
      msg = Msg{"CHECKPOINT!", "EXTENDED TIME +" + std::to_string(EXTEND[cp.row]), 3};
      A::sfx("checkpoint"); A::sfx("cheer"); Main::later(0.45f, [] { A::sfx("extend"); });
      A::line("checkpoint"); Main::later(0.95f, [] { A::line("extended"); });
      std::string nm = curNode->name;
      for (auto& ch : nm) ch = (char)std::toupper((unsigned char)ch);
      std::string cheer = U::pick(std::vector<std::string>{"WOO-HOO!", "WE MADE IT!", "TO " + nm + "!"});
      say(cheer, 1, 2, true);
      Main::later(2.0f, [cheer] { if (bubble && bubble->text == cheer) A::line(cheer); });
    }
  }
  // goal
  if (phase == "race" && goalSeg && npseg.index >= goalSeg) { phase = "goal"; phaseT = 0; A::sfx("goal"); A::sfx("cheer"); say("WE DID IT!!", 1, 3); }

  // phases
  if (phase == "countdown") {
    int n = (int)std::ceil(3 - phaseT);
    if (n != lastCount && n > 0) { lastCount = n; A::sfx("beep"); if (n == 3) A::line("ready"); }
    if (phaseT >= 3) { phase = "race"; phaseT = 0; A::sfx("beepHi"); say("LET'S GO!", 1, 1.4f); }
  } else if (phase == "race") {
    time -= dt;
    if (time <= 10 && std::floor(time + dt) != std::floor(time) && time > 0) A::sfx("tick");
    if (time <= 0) { time = 0; phase = "timeup"; phaseT = 0; say("OH NO...", 1, 3); }
    if (!G::cheat) score += sp * sp * 1600 * dt;
  } else if (phase == "timeup") {
    speed = std::max(0.f, speed - MAXV * 0.35f * dt);
  } else if (phase == "goal") {
    speed = std::max(MAXV * 0.15f, speed - MAXV * 0.25f * dt);
    x = U::lerp(x, 0, dt);
  }

  // funny bits
  if (racing && crash <= 0) {
    float crest = npseg.p2.wy - npseg.p1.wy;
    if (hasLastSlope && lastSlope > 15 && crest < -15 && sp > 0.7f && whee <= 0) { whee = 1.2f; A::sfx("whee"); say("WHEEEE!", 1, 1.1f); }
    lastSlope = crest; hasLastSlope = true;
    if (sp > 0.97f && U::chance(0.002f) && !bubble) {
      std::vector<std::string> l = {"FASTER!", "I LOVE THIS SONG!", "TOO FAST!"};
      if (npseg.theme->key == "beach" || npseg.theme->key == "coast") l.push_back("LOOK, THE SEA!");
      say(U::pick(l), 1);
    }
    if (std::fabs(pseg.curve) > 4 && sp > 0.8f && U::chance(0.004f) && !bubble) say("HOLD ON!", 1);
  }
  updateCritters(dt, npseg);
  // particles
  for (int i = (int)parts.size() - 1; i >= 0; i--) {
    Part& p = parts[i];
    p.life -= dt; p.x += p.vx * dt; p.y += p.vy * dt;
    if (p.g) p.vy += p.g * dt;
    if (p.life <= 0) parts.erase(parts.begin() + i);
  }
  if (accel > 0 && sp < 0.3f && racing && U::chance(0.5f)) parts.push_back({1, LW / 2 + (U::random() < 0.5f ? -34.f : 34.f), LH - 18.f, U::rand(-10, 10), U::rand(-30, -10), 0.8f});
  int squeal = crash <= 0 && std::fabs(steer) > 0.6f && sp > 0.6f && std::fabs(pseg.curve) > 2 ? 1 : 0;
  if (squeal && U::chance(0.6f)) parts.push_back({1, LW / 2 + (U::random() < 0.5f ? -50.f : 50.f), LH - 12.f, U::rand(-20, 20), -10, 0.6f});
  // engine sound
  float rpm = gear ? std::max(0.f, (sp - 0.25f) / 0.75f) : sp / 0.66f;
  A::engineSet(U::clamp(rpm, 0, 1.05f), accel, squeal * 0.8f, onRoad(pseg, x) ? 0 : std::min(1.f, sp * 2), sp);
}

/* ---------- autopilot for test drives: keeps to the road, passes traffic, takes the forks as choices says ("LRRL") ---------- */
G::Drive autoDrive(const std::string& choices) {
  Seg& p = findSeg(pos + PZ);
  Seg& s = findSeg(pos + PZ + SEG * 10);
  Roads rs = roadsOf(s);
  int fr = forkAt ? forkAt->row : row;
  char ch = fr < (int)choices.size() ? choices[fr] : 'L';
  Road road = rs.n == 2 && s.fork > 0 ? rs.r[ch == 'R' ? 1 : 0] : rs.r[0];
  if (locked && side) { Roads pr = roadsOf(p); road = pr.n == 2 && p.fork > 0 ? pr.r[side > 0 ? 1 : 0] : pr.r[0]; }
  float target = road.c;
  for (auto& c : cars) {
    float dz = c->z - (pos + PZ);
    if (dz > -SEG && dz < SEG * 30 && std::fabs(c->x - target) < 0.45f) target = c->x > road.c ? c->x - 0.6f * road.w : c->x + 0.6f * road.w;
  }
  target = U::clamp(target, road.c - road.w * 0.8f, road.c + road.w * 0.8f);
  float sp = speed / MAXV;
  float hold = sp * p.curve * 0.28f;
  G::Drive d{1, 0, U::clamp(hold + (target - x) * 4, -1, 1)};
  // the car drifts out of a curve when the steering cannot hold it: lift, and brake only in the sharpest bends
  float need = sp * std::max(std::fabs(p.curve), std::fabs(s.curve)) * 0.28f + std::fabs(target - x) * 0.5f;
  if (need > 0.95f) d.accel = 0;
  if (need > 1.35f) d.brake = 0.3f;
  return d;
}

/* ---------- rendering ---------- */
static inline float jsRound(float v) { return std::floor(v + 0.5f); }
static void project(Pt& p, float cx, float cy, float cz) {
  float camx = -cx, camy = p.wy - cy;
  p.camz = p.wz - cz;
  p.scale = DEPTH / p.camz;
  p.sx = jsRound(LW / 2 + p.scale * camx * LW / 2);
  p.sy = LH / 2 - p.scale * camy * LH / 2;  // not rounded: far segments are thinner than a pixel
  p.sw = jsRound(p.scale * RW * LW / 2);
}
static void quad(Canvas& g, BLRgba32 c, float x1, float y1, float w1, float x2, float y2, float w2) {
  g.fillStyle(c);
  g.beginPath(); g.moveTo(x1 - w1, y1); g.lineTo(x2 - w2, y2); g.lineTo(x2 + w2, y2); g.lineTo(x1 + w1, y1); g.closePath(); g.fill();
}
// Segments are painted from back to front: first all ground strips, then all road surfaces.
static void drawGround(Canvas& g, const Seg& s) {
  g.fillStyle(s.theme->ground[s.color]);
  g.fillRect(0, s.p2.sy, LW, std::min(s.p1.sy, s.clip) - s.p2.sy + 1);
}
// layer 0: rumble strips, 1: asphalt, 2: lane markings – each layer for all segments
static void drawRoad(Canvas& g, const Seg& s, int layer) {
  const Gfx::Theme& th = *s.theme;
  int c = s.color;
  const Pt &p1 = s.p1, &p2 = s.p2;
  bool hidden = p1.sy > s.clip + 0.5f;  // partly behind a hill crest
  if (hidden) { g.save(); g.clipRect(0, 0, LW, s.clip); }
  float y1 = p1.sy + 0.75f;
  Roads rs = roadsOf(s);
  for (int k = 0; k < rs.n; k++) {
    const Road& r = rs.r[k];
    float x1 = p1.sx + r.c * p1.sw, x2 = p2.sx + r.c * p2.sw, w1 = p1.sw * r.w, w2 = p2.sw * r.w;
    if (layer == 0) quad(g, th.rumble[c], x1, y1, w1 * 1.12f, x2, p2.sy, w2 * 1.12f);
    else if (layer == 1) quad(g, th.road[c], x1, y1, w1, x2, p2.sy, w2);
    else if (c == 0) {
      static const float L3[3] = {-0.5f, 0, 0.5f}, L1[1] = {0};
      const float* lanes = r.w > 0.8f ? L3 : L1;
      int nl = r.w > 0.8f ? 3 : 1;
      for (int i = 0; i < nl; i++) quad(g, th.lane, x1 + lanes[i] * w1, p1.sy, std::max(0.35f, w1 / 50), x2 + lanes[i] * w2, p2.sy, std::max(0.35f, w2 / 50));
    }
  }
  if (hidden) g.restore();
}

struct Rect { float x, y, w, h; };
// a sprite standing on the road at (x, y); clipY hides what is below a hill crest
static std::optional<Rect> drawSprite(Canvas& g, const Img& img, float scale, float x, float y, float ww, float alignX, float clipY, bool flip) {
  float w = ww * SPRK * scale * LW / 2, h = w * img.h / img.w;
  float dx = x + w * alignX, dy = y - h;
  float clipH = clipY ? std::max(0.f, dy + h - clipY) : 0;
  if (clipH >= h || w < 0.5f) return std::nullopt;
  g.save();
  if (clipH > 0) g.clipRect(dx, dy, w, h - clipH);
  if (flip) { g.translate(dx + w, dy); g.scale(-1, 1); g.drawImage(img, 0, 0, w, h); }
  else g.drawImage(img, dx, dy, w, h);
  g.restore();
  return Rect{dx, dy, w, h};
}

static void drawPlayer(Canvas& g, Seg& pseg);

void render(Canvas& g) {
  Seg& base = findSeg(pos);
  float bp = std::fmod(pos, SEG) / SEG;
  Seg& pseg = findSeg(pos + PZ);
  float pp = std::fmod(pos + PZ, SEG) / SEG;
  float py = U::lerp(pseg.p1.wy, pseg.p2.wy, pp);
  const Node* node = curNode;
  const Node* prev = prevNode;
  // sky with a cross-fade after a checkpoint
  float horizon = LH / 2 + 10;
  if (themeMix < 1) Gfx::drawSky(g, prev->theme, prev->tod, horizon, skyX, t);
  Gfx::drawSky(g, node->theme, node->tod, horizon, skyX, t, themeMix);
  // gulls
  for (auto& c : critters)
    if (c.k == 0) {
      const Img* gs = Gfx::B(std::sin(c.t * 10) > 0 ? "gullA" : "gullB");
      if (gs) g.drawImage(*gs, c.x - gs->w / 2, c.y - gs->h / 2);
    }
  // road
  float maxy = LH, xx = 0, dx = -(base.curve * bp);
  std::vector<Seg*> visible, painted;
  visible.reserve(DRAW); painted.reserve(DRAW);
  for (int n = 0; n < DRAW; n++) {
    int i = base.index + n;
    if (i >= (int)segs.size()) break;
    Seg& s = segs[i];
    s.clip = maxy;
    project(s.p1, x * RW - xx, py + CAMH, pos);
    project(s.p2, x * RW - xx - dx, py + CAMH, pos);
    xx += dx; dx += s.curve;
    visible.push_back(&s);
    if (s.p1.camz <= DEPTH || s.p2.sy > s.p1.sy || s.p2.sy >= maxy) continue;
    painted.push_back(&s);
    maxy = s.p2.sy;
  }
  // behind a crest on a steep downhill the road ends below the horizon; nothing else paints the rows between
  // the panorama and the crest, so fill them with the ground colour (the browser version leaves old frames there)
  if (maxy > horizon + 2) {
    const Gfx::Theme* th = painted.empty() ? &Gfx::THEMES.at(node->theme) : painted.back()->theme;
    g.fillStyle(th->ground[0]);
    g.fillRect(0, horizon + 2, LW, maxy - horizon - 1);
  }
  for (int i = (int)painted.size() - 1; i >= 0; i--) drawGround(g, *painted[i]);
  for (int layer = 0; layer < 3; layer++)
    for (int i = (int)painted.size() - 1; i >= 0; i--) drawRoad(g, *painted[i], layer);
  // sprites, traffic and critters from back to front
  glows.clear();
  bool playerDrawn = false;
  for (int n = (int)visible.size() - 1; n > 0; n--) {
    Seg& s = *visible[n];
    if (s.p1.camz <= DEPTH) continue;
    for (Car* c : s.cars) {
      float pct = std::fmod(c->z, SEG) / SEG;
      float sc = U::lerp(s.p1.scale, s.p2.scale, pct);
      float sx = U::lerp(s.p1.sx, s.p2.sx, pct) + sc * c->x * RW * LW / 2;
      float sy = U::lerp(s.p1.sy, s.p2.sy, pct);
      const Img* img = c->s->img;
      bool flip = false;
      if (c->s->frames[0]) {
        // turn with the road and show the flank that faces the middle of the screen
        float nc = s.index + 6 < (int)segs.size() ? segs[s.index + 6].curve : s.curve;
        float v = (sx - LW / 2) / (LW / 2) * 0.35f - U::lerp(s.curve, nc, 0.5f) * 0.16f;
        float a = std::fabs(v);
        int f = a < 0.22f ? 0 : a < 0.6f ? 1 : 2;
        img = c->s->frames[f]; flip = f > 0 && v < 0;
      }
      if (!img) continue;
      float fade = U::clamp((c->zEnd - c->z) / (SEG * 25), 0, 1);  // fades out before the fork
      g.globalAlpha(fade);
      float w0 = c->s->frames[0] ? c->s->frames[0]->w : img->w;
      auto r = drawSprite(g, *img, sc, sx, sy, c->s->def.ww * img->w / w0, -0.5f, s.clip, flip);
      g.globalAlpha(1);
      if (r && node->tod) {
        glows.emplace_back(r->x + r->w * 0.15f, r->y + r->h * 0.57f, r->w * 0.2f, Rgb(255, 60, 40));
        glows.emplace_back(r->x + r->w * 0.85f, r->y + r->h * 0.57f, r->w * 0.2f, Rgb(255, 60, 40));
      }
    }
    for (auto& sp : s.sprites) {
      const Gfx::Spr& S = *sp.s;
      if (!S.img) continue;
      float sc = s.p1.scale, sx = s.p1.sx + sc * sp.offset * RW * LW / 2, sy = s.p1.sy;
      float align = sp.offset == 0 || (std::fabs(sp.offset) < 1.25f && S.def.ww > 3000) ? -0.5f : sp.offset < 0 ? -1.f : 0.f;
      float yy = sy;
      const std::string& an = S.def.anim;
      if (an == "crowd") yy -= std::fabs(std::sin(t * 8 + sp.offset)) * sc * 220 * LW / 2 * 0.02f * 10;
      std::optional<Rect> r;
      if (S.hidden) continue;  // only there for the collisions
      r = drawSprite(g, *S.img, sc, sx, yy, S.def.ww, align, s.clip, sp.flip);
      if (!r) continue;
      if (an == "mill") {
        if (const Img* sl = Gfx::B("sails")) {
          float hx = r->x + r->w * 0.5f, hy = r->y + r->h * 0.2f, L = r->w * 1.05f;
          g.save(); g.translate(hx, hy); g.rotate(t * 2); g.drawImage(*sl, -L / 2, -L / 2 * sl->h / sl->w, L, L * sl->h / sl->w); g.restore();
        }
      } else if (an == "flag") {
        if (const Img* fl = Gfx::B("flag")) {
          float fw = r->w * 0.9f;
          g.save(); g.translate(r->x + r->w * 0.62f, r->y + r->h * 0.05f); g.rotate(std::sin(t * 10) * 0.35f - 0.2f);
          g.drawImage(*fl, -fw * 0.1f, -fw * fl->h / fl->w * 0.9f, fw, fw * fl->h / fl->w); g.restore();
        }
      } else if (an == "cow" && std::sin(t * 3 + sp.t) > 0.8f) {
        g.fillStyle("#fff"); g.font(400, (int)std::max(6.f, r->w * 0.3f), Family::Mono); g.textAlign(Align::Left); g.textBaseline(Baseline::Alphabetic);
        g.fillText("MOO", r->x, r->y - 2);
      }
      if (!S.def.glow.empty() && node->tod)
        for (auto& gl : S.def.glow) glows.emplace_back(r->x + r->w * gl.gx, r->y + r->h * gl.gy, r->w * 0.8f * gl.a, gl.col);
    }
    for (auto& c : critters)
      if (c.k == 1 && &findSeg(c.z) == &s) {
        float sc = s.p1.scale, sx = s.p1.sx + sc * c.x * RW * LW / 2, rr = sc * 260 * LW / 2;
        if (const Img* tw = Gfx::B("tumble")) { g.save(); g.translate(sx, s.p1.sy - rr); g.rotate(c.t * 6); g.drawImage(*tw, -rr, -rr, rr * 2, rr * 2); g.restore(); }
      }
    if (&s == &pseg) { drawPlayer(g, pseg); playerDrawn = true; }
  }
  if (std::find(visible.begin(), visible.end(), &pseg) == visible.end() && !playerDrawn) drawPlayer(g, pseg);
  // particles
  for (auto& p : parts) {
    float a = std::min(1.f, p.life * 2);
    if (p.k == 0) { g.fillStyle(p.col); g.globalAlpha(a); g.fillRect(p.x, p.y, 4, 4); }
    else if (p.k == 1) { g.fillStyle(BLRgba32(220, 220, 220, 128)); g.globalAlpha(a * 0.6f); g.beginPath(); g.arc(p.x, p.y, 6 + (1 - p.life) * 10, 0, U::TAU); g.fill(); }
    else if (p.k == 2) { g.fillStyle("#ffd040"); g.globalAlpha(a); g.fillRect(p.x, p.y, 2, 2); }
    else { g.fillStyle(p.col); g.globalAlpha(1); g.fillRect(p.x, p.y, 3, 2); }
  }
  g.globalAlpha(1);
  // time of day overlay and lights
  if (node->tod) {
    g.comp(Comp::Multiply);
    g.fillStyle(node->tod == 2 ? "#4a4a90" : "#ffc8a0");
    g.globalAlpha(themeMix); g.fillRect(0, 0, LW, LH);
    g.globalAlpha(1);
    g.comp(Comp::Lighter);
    for (auto& [gx, gy, r, col] : glows) { g.globalAlpha(0.7f); g.drawImage(Gfx::tint(col), gx - r, gy - r, r * 2, r * 2); }
    if (node->tod == 2) { g.globalAlpha(0.25f); g.drawImage(Gfx::tint(Rgb(255, 240, 200)), LW / 2 - 200, LH / 2 + 10, 400, 140); }
    g.globalAlpha(1);
    g.comp(Comp::SourceOver);
  }
  if (Gfx::THEMES.at(node->theme).ash) {
    g.fillStyle(BLRgba32(255, 140, 60, 179));
    for (int i = 0; i < 30; i++) g.fillRect(std::fmod(i * 97 + t * 40 * (1 + i % 3), (float)LW), std::fmod(i * 53 + t * 30, (float)LH), 1.5f, 1.5f);
  }
}

/* ---------- the convertible and its two passengers ---------- */
static void drawPlayer(Canvas& g, Seg& pseg) {
  float sp = speed / MAXV;
  bool off = !onRoad(pseg, x);
  float bounce = (off ? std::sin(t * 40) * 2 * sp : 0) + (bump > 0 ? std::sin(bump * 40) * 3 : 0) + std::sin(t * 30) * sp * 0.6f;
  float slope = U::clamp((pseg.p2.wy - pseg.p1.wy) / 60, -1, 1);
  float cx = LW / 2, cy = LH - 10 + bounce;
  if (crash > 0) {
    float k = 1 - crash / crashT;
    if (crashSoft) {
      g.save(); g.translate(cx, cy - 25); g.rotate(k * U::TAU * 1.5f); g.translate(-cx, -(cy - 25));
      drawCar(g, cx, cy, 0, 0, true); g.restore();
      return;
    }
    // flip into the air, land, occupants fly out and sit dazed on the road
    float m = std::min(1.f, k * 1.8f);
    float jump = std::sin(m * U::PI) * 70;
    g.save(); g.translate(cx, cy - 30 - jump); g.scale(1, std::cos(m * U::TAU)); g.translate(-cx, -(cy - 30));
    drawCar(g, cx, cy, 0, 0, false, true);
    g.restore();
    for (int who : {0, 1}) {
      float s = who ? 1.f : -1.f, tt = std::min(1.f, k * 1.4f);
      float px = cx + s * (30 + tt * 110), pyy = cy - 40 - std::sin(tt * U::PI) * 110 + (tt >= 1 ? 26 : 0);
      drawPerson(g, px, pyy, who, tt >= 1 ? "dazed" : "fly", k);
    }
    if (k > 0.55f && (int)std::floor(t * 8) % 2) {
      g.fillStyle("#ffe040");
      for (int s : {-1, 1})
        for (int i = 0; i < 3; i++) { float a = t * 6 + i * 2.1f; g.fillRect(cx + s * 140 + std::cos(a) * 12, cy - 54 + std::sin(a) * 4, 3, 3); }
    }
    return;
  }
  auto cf = drawCar(g, cx, cy, steer, slope, false);
  // occupants
  float hair = std::sin(t * 25) * sp;
  bool wave = phase == "goal" || whee > 0;
  std::string pose = "sit";
  bool gull = std::any_of(critters.begin(), critters.end(), [](const Critter& c) { return c.k == 0; });
  if (wave) pose = "cheer"; else if (slap > 0) pose = "slap"; else if (off && sp > 0.3f) pose = "scared"; else if (gull) pose = "point";
  std::string dpose = slap > 0 ? "slapped" : sp > 0.95f && gear ? "fist" : "drive";
  if (cf) {
    // bitmap car: the two sit in the cockpit, hidden below the rear deck
    g.save(); g.clipRect(0, 0, LW, cf->deck + 1);
    g.translate(cx, cf->deck); g.scale(cf->S, cf->S); g.translate(-cx, -cf->deck);
    float ddx = (cf->w / cf->S) * 0.17f, sh = -steer * 7;
    drawPerson(g, cx - ddx + sh, cf->deck + 9, 0, dpose, hair, true);
    drawPerson(g, cx + ddx + sh, cf->deck + 9, 1, pose, hair, true);
    g.restore();
  }
  // speech bubble
  if (bubble) {
    const Bubble& b = *bubble;
    float bx = cx + (b.who ? 50 : -50), by = cy - 92;
    g.font(700, 9, Family::Mono);
    float w = (float)g.measureText(b.text) + 10;
    g.fillStyle("#ffffff"); g.beginPath(); g.roundRect(bx - w / 2, by - 9, w, 16, 4); g.fill();
    g.beginPath(); g.moveTo(bx + (b.who ? -10 : 10), by + 6); g.lineTo(bx + (b.who ? -20 : 20), by + 16); g.lineTo(bx + (b.who ? -2 : 2), by + 6); g.fill();
    g.fillStyle("#111"); g.textAlign(Align::Center); g.textBaseline(Baseline::Middle); g.fillText(b.text, bx, by);
    g.textAlign(Align::Left); g.textBaseline(Baseline::Alphabetic);
  }
}

// The convertible as a bitmap: three frames for steering (mirrored for the other way), brake lights as a glow
static const float CARS = 0.84f;  // size of the convertible bitmap
std::optional<CarFrame> drawCar(Canvas& g, float cx, float cy, float st, float slope, bool, bool) {
  const Img* fr[3] = {Gfx::B("player0"), Gfx::B("player1"), Gfx::B("player2")};
  if (!fr[0] || !fr[1] || !fr[2]) return std::nullopt;
  float a = std::fabs(st);
  int f = a < 0.25f ? 0 : a < 0.65f ? 1 : 2;
  const Img& img = *fr[f];
  bool flip = f > 0 && st > 0;
  float S = CARS, w = img.w * S, h = img.h * S, top = cy - h - slope * 2;
  g.fillStyle(BLRgba32(0, 0, 0, 89)); g.beginPath(); g.ellipse(cx, cy - 2, w * 0.55f, 8, 0, 0, U::TAU); g.fill();
  g.save(); g.translate(cx, top); if (flip) g.scale(-1, 1);
  g.drawImage(img, -w / 2, 0, w, h);
  g.restore();
  bool braking = brake > 0 || phase == "timeup";
  if (braking) {
    g.comp(Comp::Lighter); g.globalAlpha(curNode && curNode->tod ? 0.75f : 0.45f);
    for (int s : {-1, 1}) g.drawImage(Gfx::tint(Rgb(255, 50, 30)), cx + s * w * 0.3f - 18 + (flip ? -1 : 1) * f * 6, top + h * 0.5f - 14, 36, 28);
    g.globalAlpha(1); g.comp(Comp::SourceOver);
  }
  float deck = Gfx::deck[f] * S + top;
  return CarFrame{deck, w, top, S};
}

// who: 0 driver, 1 passenger; bitmap poses
static const std::map<std::string, std::string> POSE[2] = {
  {{"drive", "drv_drive"}, {"fist", "drv_fist"}, {"slapped", "drv_slapped"}, {"cheer", "drv_cheer"}, {"fly", "drv_fly"}, {"dazed", "drv_dazed"}},
  {{"sit", "pas_sit"}, {"cheer", "pas_cheer"}, {"slap", "pas_slap"}, {"point", "pas_point"}, {"scared", "pas_scared"}, {"fly", "pas_fly"}, {"dazed", "pas_dazed"}, {"wave", "pas_wave"}},
};
// full bodies for the little ending scenes (scene = number of the scene while it is drawn)
static const std::map<std::string, std::string> SCENE[2] = {
  {{"drive", "drv_sit"}, {"sit", "drv_sit"}, {"point", "drv_point"}, {"cheer", "drv_cheer2"}, {"slapped", "drv_hit"}},
  {{"sit", "pas_sit2"}, {"drive", "pas_sit2"}, {"cheer", "pas_cheer2"}, {"point", "pas_throw"}},
};
void drawPerson(Canvas& g, float px, float py, int who, const std::string& pose, float anim, bool inCar) {
  if (scene >= 0 && scene < 4) {
    auto it = SCENE[who].find(pose);
    std::string k = it == SCENE[who].end() ? "" : it->second;
    if (scene != 0 && (k == "drv_sit" || k == "pas_sit2")) k = who ? "pas_wave2" : "drv_point";
    const Img* im = k.empty() ? nullptr : Gfx::B(k);
    if (im) { g.drawImage(*im, px - im->w / 2, py + (k.find("sit") != std::string::npos ? 30 : 38) - im->h); return; }
  }
  auto it = POSE[who].find(pose);
  std::string key = it != POSE[who].end() ? it->second : (who ? "pas_sit" : "drv_drive");
  const Img* img = Gfx::B(key);
  if (!img) return;
  float w = img->w, h = img->h;
  if (pose == "fly" || pose == "dazed") {
    g.save(); g.translate(px, py + 4); if (pose == "fly") g.rotate(anim * 20);
    g.drawImage(*img, -w / 2, -h / 2, w, h); g.restore();
    return;
  }
  // the bottom edge of the bitmap is the waist; hair flutters a little in the wind
  float by = inCar ? py : py + 16, sway = who ? anim * 1.2f : 0;
  g.save(); g.translate(px, by); if (sway != 0) g.transform(1, 0, -sway * 0.04f, 1, 0, 0);
  g.drawImage(*img, -w / 2, -h, w, h); g.restore();
}
}  // namespace R
