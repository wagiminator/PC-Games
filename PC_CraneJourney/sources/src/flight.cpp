// CRANE JOURNEY: the way south – the legs, the ground, the wind, things along the way – and the flight of the two
// cranes the players steer and of the flock that follows them.
// Leading is hard work: the crane at the front gets tired, the one behind it rests in its slipstream. So the two
// take turns at the front. Rising warm air lifts for free; storms push down; wind turbines and power lines must be
// passed above or below. Lonely cranes along the way join the flock when the two fly close or call them.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include "game.h"

namespace CJ {
Flight flight;
Setup setup;
Journey journey;

const char* PACE_NAME[3] = {"gentle", "steady", "hardy"};

const LegDef LEG[LEGS] = {
  {"Off from Rügen", "the ponds of Linum", "In October tens of thousands of cranes gather on the lagoons of Rügen before they set off to the south.",
   "leg1", "leg1", 18000, 600, 12, 0, 10, 30, 0.35f, 0, 0.12f, 0, 0.35f, 0, 0, Rgb(255, 236, 214), Rgb(222, 188, 170)},
  {"Over the Heath", "a stubble field in Hesse", "Cranes fly in long lines and V's. The one at the front works hardest – so they take turns.",
   "leg2", "leg2", 24000, 590, 35, 0, -10, 25, 0.7f, 0.32f, 0.2f, 0.05f, 0.05f, 0, 1, Rgb(255, 250, 240), Rgb(150, 172, 160)},
  {"Lac du Der", "Lac du Der in Champagne", "Lac du Der in Champagne is the great resting place on the way: up to 200,000 cranes stop here.",
   "leg3", "leg3", 22000, 600, 15, 0, -20, 15, 0.25f, 0.1f, 0.1f, 0.32f, 0.4f, 0, 2, Rgb(226, 230, 236), Rgb(168, 176, 184)},
  {"The Pyrenees", "a valley south of the mountains", "To cross the Pyrenees the cranes circle up in rising warm air and glide over the passes.",
   "leg4", "leg4", 24000, 600, 40, 1, -30, 30, 0.32f, 0, 0, 0.1f, 0, 0.002f, 3, Rgb(232, 238, 248), Rgb(140, 160, 190)},
  {"Gallocanta", "the lagoon of Gallocanta", "On the lagoon of Gallocanta, high on the plateau of Aragon, the cranes rest once more.",
   "leg5", "leg5", 20000, 610, 18, 0, -10, 20, 0.4f, 0.22f, 0.22f, 0.05f, 0.3f, 0, 4, Rgb(255, 212, 180), Rgb(196, 140, 122)},
  {"Extremadura", "the dehesa of Extremadura", "Many cranes spend the winter in the dehesa of Extremadura and eat acorns under the holm oaks.",
   "leg6", "leg6", 18000, 600, 30, 0, 0, 25, 0.6f, 0.05f, 0.1f, 0.04f, 0.05f, 0, 5, Rgb(255, 248, 232), Rgb(170, 182, 192)},
};

/* ---------- the ground ---------- */
static float hash1(uint32_t s, int i) { uint32_t a = s * 2654435761u ^ (uint32_t)i * 2246822519u; a ^= a >> 15; a *= 0x2c1b3c6d; a ^= a >> 12; a *= 0x297a2d39; a ^= a >> 15; return (a >> 8) / 16777216.f; }
static float noise1(uint32_t s, float x) {
  int i = (int)std::floor(x);
  float f = x - i;
  f = f * f * (3 - 2 * f);
  return U::lerp(hash1(s, i), hash1(s, i + 1), f);
}
float Flight::groundAt(float wx) const {
  const LegDef& L = LEG[leg];
  for (size_t i = 0; i + 1 < waterSpans.size(); i += 2)
    if (wx >= waterSpans[i] && wx <= waterSpans[i + 1]) return L.ground + 6;
  float y = L.ground - L.hills * (noise1(seed, wx / 900) * 1.2f + noise1(seed + 7, wx / 320) * 0.4f - 0.8f);
  // shores: the land slopes down to the water
  for (size_t i = 0; i + 1 < waterSpans.size(); i += 2) {
    float d = std::min(std::fabs(wx - waterSpans[i]), std::fabs(wx - waterSpans[i + 1]));
    if (d < 200) y = U::lerp(L.ground + 6, y, d / 200);
  }
  for (float rx : ridgeX) {
    float d = (wx - rx) / 900;
    if (std::fabs(d) < 3) y -= L.mountains * 250 * std::exp(-d * d) * (0.75f + 0.25f * noise1(seed + 3, rx / 500));
  }
  return std::max(y, 300.f);
}
bool Flight::waterAt(float wx) const {
  for (size_t i = 0; i + 1 < waterSpans.size(); i += 2)
    if (wx >= waterSpans[i] && wx <= waterSpans[i + 1]) return true;
  return false;
}
float Flight::windAt(float y, float wx) const {
  const LegDef& L = LEG[leg];
  float h = U::clamp((groundAt(wx) - y) / 420, 0, 1);
  return U::lerp(L.windLow, L.windHigh, h);
}

/* ---------- making a leg ---------- */
void Flight::make(int li, int flockSize, int pace) {
  *this = Flight{};
  leg = li;
  const LegDef& L = LEG[li];
  seed = 1000 + li * 77;
  uint32_t r = seed * 7919u + 13;
  auto rnd = [&] { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (r >> 8) / 16777216.f; };
  auto rr = [&](float a, float b) { return a + (b - a) * rnd(); };
  // lakes and lagoons
  for (float x = 2500; x < L.length - 3000;) {
    if (rnd() < L.water * 1.4f) { float w = rr(700, 2200); waterSpans.push_back(x); waterSpans.push_back(x + w); x += w + rr(900, 2500); }
    else x += rr(1200, 2600);
  }
  // mountain ridges
  if (L.mountains > 0)
    for (float x = 3500; x < L.length - 4500; x += rr(2200, 3200)) ridgeX.push_back(x);
  float hz = pace == GENTLE ? 0.6f : pace == HARDY ? 1.3f : 1.f;
  auto every = [&](float perK) { return perK > 0 ? 1000 / perK : 1e9f; };
  // rising warm air (not over water: the sun warms the land)
  for (float x = 1600 + rr(0, 600); x < L.length - 1200; x += every(L.thermals) * rr(0.7f, 1.3f)) {
    if (waterAt(x)) continue;
    Thing t; t.kind = T_THERMAL; t.x = x; t.w = rr(150, 220); t.y = 110;
    things.push_back(t);
  }
  // the slopes of the mountains lift the air on the side the wind comes from
  for (float rx : ridgeX) { Thing t; t.kind = T_RIDGE; t.x = rx; things.push_back(t); }
  // wind turbines in small rows
  for (float x = 2400 + rr(0, 900); x < L.length - 2000; x += every(L.turbines * hz) * rr(2.2f, 3.4f)) {
    int n = 2 + (int)(rnd() * 3);
    for (int k = 0; k < n; k++) {
      float tx = x + k * rr(230, 290);
      if (waterAt(tx)) continue;
      Thing t; t.kind = T_TURBINE; t.x = tx; t.w = 78; t.h = rr(210, 250); t.t = rr(0, 6.28f);
      things.push_back(t);
    }
    x += n * 260;
  }
  // power lines: pylons and their wires
  for (float x = 2000 + rr(0, 900); x < L.length - 2000; x += every(L.lines * hz) * rr(2.5f, 3.5f)) {
    int n = 2 + (int)(rnd() * 3);
    for (int k = 0; k < n; k++) {
      Thing t; t.kind = T_LINE; t.x = x + k * 330; t.w = 330; t.h = rr(120, 150);
      if (waterAt(t.x) || waterAt(t.x + t.w)) continue;
      things.push_back(t);
    }
    x += n * 330;
  }
  // storms with rain beneath them
  for (float x = 3000 + rr(0, 1500); x < L.length - 2500; x += every(L.storms * hz) * rr(0.8f, 1.3f)) {
    Thing t; t.kind = T_STORM; t.x = x; t.y = rr(250, 340); t.w = rr(150, 200);
    if (L.mountains > 0) t.y = rr(170, 230);
    things.push_back(t);
  }
  // lonely cranes waiting along the way: on the ground or circling in the air
  for (float x = 1500 + rr(0, 500); x < L.length - 1500; x += rr(1300, 2200)) {
    Thing t; t.kind = T_STRAGGLER; t.x = x; t.var = rnd() < 0.5f ? 1 : 0;  // 1: on the ground
    if (waterAt(x)) t.var = 0;
    t.y = t.var ? 0 : rr(200, 430);
    things.push_back(t);
  }
  // trees and houses on the ground
  for (float x = 100; x < L.length + 1400; x += rr(90, 340)) {
    bool w = waterAt(x);
    Thing t; t.kind = T_PROP; t.x = x; t.var = (int)(rnd() * 8);
    if (w) { if (L.props == 0 || L.props == 2 || L.props == 4) { if (rnd() < 0.15f) { t.var = 7; t.h = 1; } else continue; } else continue; }
    things.push_back(t);
  }
  std::sort(things.begin(), things.end(), [](const Thing& a, const Thing& b) { return a.x < b.x; });
  // the flock
  for (int i = 0; i < flockSize; i++) { Member m; m.slot = i; m.join = 1; m.phase = hash1(seed + 99, i); flock.push_back(m); }
  c[0] = Crane(); c[1] = Crane();
  c[0].x = 420; c[0].y = 330; c[1].x = 330; c[1].y = 360;
  c[1].phase = 0.4f;
  speed = 135;
}

/* ---------- saving the journey ---------- */
std::string Journey::save() const {
  std::ostringstream o;
  o << "cj1 " << leg << ' ' << flock << ' ' << joined << ' ' << lost << ' ' << time << ' ' << setup.players << ' ' << setup.pace;
  return o.str();
}
bool Journey::load(const std::string& s) {
  std::istringstream in(s);
  std::string tag;
  Journey j;
  int pl = 2, pa = 0;
  in >> tag >> j.leg >> j.flock >> j.joined >> j.lost >> j.time >> pl >> pa;
  if (!in || tag != "cj1" || j.leg < 0 || j.leg >= LEGS) return false;
  j.active = true;
  *this = j;
  setup.players = pl == 1 ? 1 : 2;
  setup.pace = std::clamp(pa, 0, 2);
  return true;
}
}  // namespace CJ

namespace CJ {
/* ---------- flying ---------- */
static const float DRAIN_LEAD[3] = {0.014f, 0.018f, 0.023f};
static const float REST = 0.03f, DRAIN_FREE = 0.004f;
static const float XMIN = 150, XMAX = 980;

// the places of the flock behind the leader: two arms of the V, the far one a little higher and smaller
static void slotOf(int s, float& dx, float& dy, float& depth) {
  int r = s / 2 + 1, a = s % 2;
  dx = -r * 68.f - (a ? 16 : 0);
  dy = a == 0 ? -r * 15.f : r * 17.f;
  depth = a == 0 ? 0.8f : 1.f;
}

void Flight::callOut(int who) {
  Crane& k = c[who];
  if (k.callCool > 0) return;
  bool unison = c[1 - who].callT > 0.25f;
  k.callCool = 2.0f; k.callT = 0.8f;
  notes.push_back({unison ? N_UNISON : N_CALL, who, k.x, k.y});
  // lonely cranes within hearing come to the flock (a call in unison carries twice as far)
  float rad = unison ? 560.f : 280.f;
  for (auto& t : things) {
    if (t.kind != T_STRAGGLER || t.done) continue;
    float sx = t.x - cam, sy = t.var ? groundAt(t.x) - 6 : t.y;
    if (std::hypot(sx - k.x, sy - k.y) < rad) {
      t.done = true; joined++;
      Member m; m.x = sx; m.y = sy; m.join = 0; m.slot = (int)flock.size(); m.phase = hash1(seed, (int)t.x);
      flock.push_back(m);
      notes.push_back({N_JOIN, who, sx, sy});
    }
  }
}

void Flight::step(float dt, const Ctrl in[2], int pace, bool steer) {
  const LegDef& L = LEG[leg];
  time += dt;
  int li = leader();
  // the flock flies at the pace of its leader, helped or held back by the wind at its height
  float want = 135 + windAt(c[li].y, cam + c[li].x);
  if (c[li].energy < 0.02f) want *= 0.8f;
  speed += (want - speed) * std::min(1.f, dt * 0.8f);
  cam += speed * dt;
  for (int i = 0; i < 2; i++) {
    Crane& k = c[i];
    k.lead = i == li;
    k.callCool = std::max(0.f, k.callCool - dt);
    k.callT = std::max(0.f, k.callT - dt);
    k.stun = std::max(0.f, k.stun - dt);
    float wx = cam + k.x, g = groundAt(wx);
    // the air around: rising warm air, storms, the slopes of mountains
    float lift = 0;
    bool wasThermal = k.thermal, wasStorm = k.storm;
    k.thermal = k.storm = false;
    for (const auto& t : things) {
      if (t.x < wx - 700) continue;
      if (t.x > wx + 700) break;
      if (t.kind == T_THERMAL && std::fabs(wx - t.x) < t.w / 2 && k.y > t.y) {
        float c2 = 1 - std::pow(std::fabs(wx - t.x) / (t.w / 2), 2.f);
        lift -= 95 * c2; k.thermal = true;
      } else if (t.kind == T_STORM) {
        float dx = (wx - t.x) / (t.w * 1.25f), dy = (k.y - t.y) / (t.w * 0.6f);
        bool inCloud = dx * dx + dy * dy < 1;
        bool inRain = std::fabs(wx - t.x) < t.w * 0.85f && k.y > t.y;
        if (inCloud || inRain) { k.storm = true; lift += 70 + 50 * std::sin(time * 7 + i); }
      }
    }
    if (L.mountains > 0) {
      float slope = (groundAt(wx + 60) - groundAt(wx - 60)) / 120;  // < 0: the ground rises ahead
      float closeness = U::clamp(1 - (g - k.y) / 260, 0, 1);
      if (slope < -0.15f) lift -= 70 * closeness * std::min(1.f, -slope * 1.5f);
      else if (slope > 0.15f) lift += 35 * closeness * std::min(1.f, slope * 1.5f);
    }
    if (k.thermal && !wasThermal) notes.push_back({N_THERMAL, i, k.x, k.y});
    if (k.storm && !wasStorm) notes.push_back({N_STORM, i, k.x, k.y});
    // steering
    float ax = steer ? in[i].ax : 0, ay = steer ? in[i].ay : 0;
    if (k.stun > 0) { ax = 0; ay = 0.3f; }
    bool tired = k.energy <= 0.01f;
    // a tired crane can only climb slowly
    float tv = ay < -0.2f ? (tired ? -35.f : -110.f) * std::min(1.f, -ay) : ay > 0.2f ? 135.f * std::min(1.f, ay) : 0.f;
    tv += lift;
    k.vy += (tv - k.vy) * std::min(1.f, dt * 3);
    if (k.stun > 0) k.vy += 90 * dt;
    k.y += k.vy * dt;
    k.vx += ((ax > 0 && tired ? 0.3f : 1.f) * ax * 85 - k.vx) * std::min(1.f, dt * 4);
    k.x = U::clamp(k.x + k.vx * dt, XMIN, XMAX);
    if (k.y < 74) { k.y = 74; k.vy = std::max(k.vy, 0.f); }
    if (steer && k.y > g - 16) {
      k.y = g - 16; k.vy = -90;
      if (k.stun <= 0) { k.stun = 0.5f; k.energy = std::max(0.f, k.energy - 0.04f); notes.push_back({N_BUMP, i, k.x, k.y}); }
    }
    float wantGlide = (k.thermal && ay > -0.2f) || ay > 0.2f || (lift < -40 && ay > -0.2f) ? 1.f : 0.f;
    k.glide += (wantGlide - k.glide) * std::min(1.f, dt * 3);
    k.phase = std::fmod(k.phase + dt * (ay < -0.2f ? 1.6f : 1.15f) * (1 - 0.8f * k.glide), 1.f);
    if (!steer) continue;
    // tiredness: the leader works, the one behind rests in its slipstream
    float drain = k.lead ? DRAIN_LEAD[pace] : k.draft ? -REST : DRAIN_FREE;
    if (ay < -0.2f) drain += 0.02f;
    if (ax > 0.2f) drain += 0.012f;
    if (k.thermal) drain -= 0.05f;
    if (k.storm) drain += 0.03f;
    drain += L.cold;
    float e0 = k.energy;
    k.energy = U::clamp(k.energy - drain * dt, 0, 1);
    if (e0 > 0.3f && k.energy <= 0.3f && k.lead) notes.push_back({N_TIRED, i, k.x, k.y});
  }
  // the slipstream: right behind the leader, not too far above or below
  int fo = 1 - li;
  float ddx = c[li].x - c[fo].x, ddy = std::fabs(c[li].y - c[fo].y);
  c[fo].draft = ddx > 25 && ddx < 210 && ddy < 110;
  c[li].draft = false;
  static int lastLead = -1;
  if (lastLead >= 0 && li != lastLead && steer) notes.push_back({N_SWAP, li, c[li].x, c[li].y});
  lastLead = li;
  // obstacles: only the two cranes the players steer can bump into them (the flock follows their path)
  if (steer)
    for (int i = 0; i < 2; i++) {
      Crane& k = c[i];
      if (k.stun > 0) continue;
      float wx = cam + k.x;
      for (auto& t : things) {
        if (t.x < wx - 400) continue;
        if (t.x > wx + 400) break;
        bool hit = false;
        if (t.kind == T_TURBINE) {
          float hubY = groundAt(t.x) - t.h;
          float d = std::hypot(wx - t.x, k.y - hubY);
          if (d < t.w && d > 8) hit = true;
          if (std::fabs(wx - t.x) < 7 && k.y > hubY) hit = true;
        } else if (t.kind == T_LINE && wx > t.x && wx < t.x + t.w) {
          float u = (wx - t.x) / t.w;
          float y0 = groundAt(t.x) - t.h, y1 = groundAt(t.x + t.w) - t.h;
          float wy = U::lerp(y0, y1, u) + 22 * 4 * u * (1 - u);
          for (int w2 = 0; w2 < 2; w2++) if (std::fabs(k.y - (wy + w2 * 14)) < 6) hit = true;
        }
        if (hit) {
          k.stun = 1.1f; k.vy = 110; k.energy = std::max(0.f, k.energy - 0.12f); k.bumps++;
          notes.push_back({N_BUMP, i, k.x, k.y});
          if (pace != GENTLE && !flock.empty()) {
            // one of the flock takes fright and turns back
            for (int m = (int)flock.size() - 1; m >= 0; m--) if (!flock[m].leaving) { flock[m].leaving = true; lost++; notes.push_back({N_LOST, i, flock[m].x, flock[m].y}); break; }
          }
          break;
        }
      }
    }
  // lonely cranes join when one of the two flies close
  if (steer)
    for (auto& t : things) {
      if (t.kind != T_STRAGGLER || t.done) continue;
      float sx = t.x - cam;
      if (sx < -100) continue;
      if (sx > W + 100) break;
      float sy = t.var ? groundAt(t.x) - 6 : t.y;
      for (int i = 0; i < 2; i++)
        if (!t.done && std::hypot(sx - c[i].x, sy - c[i].y) < 90) {
          t.done = true; joined++;
          Member m; m.x = sx; m.y = sy; m.join = 0; m.slot = (int)flock.size(); m.phase = hash1(seed, (int)t.x);
          flock.push_back(m);
          notes.push_back({N_JOIN, i, sx, sy});
        }
    }
  for (int i = 0; i < 2; i++) if (steer && in[i].call) callOut(i);
  // the flock follows the leader in its places
  int slot = 0;
  for (auto& m : flock) {
    if (m.leaving) {
      m.vx -= 60 * dt; m.vy -= 20 * dt;
      m.x += m.vx * dt; m.y += m.vy * dt;
      m.phase = std::fmod(m.phase + dt * 1.5f, 1.f);
      continue;
    }
    float dx, dy, dp;
    slotOf(slot++, dx, dy, dp);
    float tx = c[li].x + dx, ty = c[li].y + dy;
    float gy = groundAt(cam + tx) - 20;
    ty = std::min(ty, gy);
    float k1 = m.join < 1 ? 2.f : 5.f;
    m.join = std::min(1.f, m.join + dt * 0.5f);
    m.vx += ((tx - m.x) * k1 - m.vx * 3.5f) * dt;
    m.vy += ((ty - m.y) * k1 - m.vy * 3.5f) * dt;
    m.x += m.vx * dt; m.y += m.vy * dt;
    m.depth += (dp - m.depth) * std::min(1.f, dt * 2);
    // wing beats roughly with the leader, a little later the further back
    float lp = std::fmod(c[li].phase - slot * 0.06f + 4, 1.f);
    float d = lp - m.phase;
    if (d > 0.5f) d -= 1;
    if (d < -0.5f) d += 1;
    m.phase = std::fmod(m.phase + dt * 1.15f * (1 - 0.8f * c[li].glide) + d * dt * 1.5f + 1, 1.f);
  }
  flock.erase(std::remove_if(flock.begin(), flock.end(), [](const Member& m) { return m.leaving && m.x < -150; }), flock.end());
  for (auto& t : things) if (t.kind == T_TURBINE) t.t += dt * 1.6f;
  if (cam + 420 >= L.length) done = true;
}

/* ---------- the partner of one player (and both in the test mode) ---------- */
Ctrl Flight::autopilot(int who) const {
  Ctrl o;
  const Crane& k = c[who];
  const Crane& other = c[1 - who];
  float wx = cam + k.x;
  // the height to fly at: high enough over the ground ahead, above obstacles and storms, in the rising air
  float g = groundAt(wx);
  for (float a = 100; a <= 500; a += 100) g = std::min(g, groundAt(wx + a));
  float ty = g - 230;
  for (const auto& t : things) {
    if (t.x < wx - 120) continue;
    if (t.x > wx + 520) break;
    if (t.kind == T_TURBINE) ty = std::min(ty, groundAt(t.x) - t.h - t.w - 40);
    if (t.kind == T_LINE) ty = std::min(ty, groundAt(t.x) - t.h - 50);
    if (t.kind == T_STORM) ty = std::min(ty, t.y - t.w * 0.6f - 50);
    if (t.kind == T_THERMAL && k.energy < 0.9f && std::fabs(t.x - wx) < 200) ty = std::min(ty, 150.f);
    if (t.kind == T_STRAGGLER && !t.done && t.var == 0 && t.x > wx + 150) ty = U::lerp(ty, t.y, 0.5f);
  }
  ty = U::clamp(ty, 110, g - 60);
  if (k.y > ty + 14) o.ay = -1;
  else if (k.y < ty - 24) o.ay = 0.6f;
  // taking turns at the front
  int li = leader();
  if (li == who) {
    if (k.energy < 0.35f && other.energy > k.energy + 0.25f) o.ax = k.x > 380 ? -1.f : 0.f;
    else if (k.x < 560) o.ax = 0.5f;
    else if (k.x > 660) o.ax = -0.5f;
  } else {
    float lead = c[li].x;
    if (c[li].energy < 0.35f && k.energy > c[li].energy + 0.25f) o.ax = 1;
    else { float want = lead - 90; o.ax = U::clamp((want - k.x) / 40, -1, 1); }
    // stay in the slipstream height
    if (std::fabs(k.y - c[li].y) > 80 && k.energy > 0.2f) o.ay = k.y > c[li].y ? -1.f : 0.6f;
  }
  // call lonely cranes on the ground, and join a call of the other in unison
  for (const auto& t : things) {
    if (t.kind != T_STRAGGLER || t.done) continue;
    float sx = t.x - cam;
    if (sx < k.x - 100 || sx > k.x + 260) continue;
    float sy = t.var ? groundAt(t.x) : t.y;
    if (std::hypot(sx - k.x, sy - k.y) < 270) o.call = true;
  }
  if (other.callT > 0.3f && k.callCool <= 0) o.call = true;
  return o;
}
}  // namespace CJ
